# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A game's C file into a card folder: compile, look inside, pack.

A game from a card is one WebAssembly file the console runs shut in
(README, "Games from a card"). This compiles the game the way every
wasm/*/build.sh does -- clang for wasm32, no C library, no WASI -- then reads
the file it made, before any console is asked to, for what a console would
refuse or trip over:

  * it calls only what wasm/braino.h offers, and exports init and frame;
  * it is no bigger than the console will read, and its memory fits what the
    console will give it (both limits are read from src/wasm/WasmBudget.h);
  * it goes no deeper than the smallest console's stack (tools/wasm_depth.py,
    src/wasm/WasmDepth.h);

and packs the folder a card holds, exactly as src/wasm/CardGame.h lays it
out, with the file's SHA-256 in the listing so a console checks it got the
file that was made:

    apps/<id>/game.txt
    apps/<id>/game.wasm
    apps/<id>/saves/

Copy the `apps` folder onto a microSD card and that is the whole install.
Nothing here reads a number or a word from a list of its own where the
firmware states it: test_card.py holds the flags to wasm/duel/build.sh.
"""

import functools
import hashlib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import local

ROOT = local.ROOT
sys.path.append(str(ROOT / "tools"))
import wasm_budget     # noqa: E402
import wasm_depth  # noqa: E402  (tools/wasm_depth.py; path set just above)

import walls       # noqa: E402

CARD = local.WORK / "card"          # .game-maker/card/apps/<id>/: copy `apps` to a card

# What every game from a card is compiled with; wasm/duel/build.sh says why
# each is there (the 1 KB stack at the bottom of memory, -fno-inline for the
# interpreter's native stack on an ESP32, one 64 KB page declared).
FLAGS = [
    "--target=wasm32", "-Os", "-fno-inline", "-nostdlib", "-fno-builtin",
    "-Wl,--no-entry", "-Wl,--strip-all", "-Wl,--allow-undefined",
    "-Wl,--stack-first", "-Wl,-z,stack-size=1024",
    "-Wl,--initial-memory=65536", "-Wl,--max-memory=65536",
    "-Wl,--export=__heap_base",
]
# Asked of the compiler as well, so a mistake is a line number, not a trap.
WARNINGS = ["-Wall", "-Wextra", "-Werror=implicit-function-declaration",
            "-Werror=return-type", "-Werror=int-conversion", "-Werror=incompatible-pointer-types"]


class CardError(Exception):
    pass


# ---- what the firmware says ------------------------------------------------

def _const(rel, name, pattern=r"(\d+)(?:\s*\*\s*(\d+))?"):
    text = (ROOT / rel).read_text(encoding="utf-8")
    m = re.search(r"constexpr\s+\w+\s+%s\s*=\s*%s\s*;" % (re.escape(name), pattern), text)
    if not m:
        raise CardError("%s: %s was not found" % (rel, name))
    return int(m.group(1)) * int(m.group(2) or 1)


def limits():
    """The numbers a game is held to, each from the file that enforces it."""
    listing = (ROOT / "src" / "wasm" / "CardGame.h").read_text(encoding="utf-8")
    sizes = {k: int(v) for k, v in re.findall(r"char (title|subtitle|blurb)\[(\d+)\]", listing)}
    return {
        "file_bytes": _const("src/wasm/WasmBudget.h", "FILE_MAX"),
        "memory_bytes": _const("src/wasm/WasmBudget.h", "MEMORY_MAX"),
        "call_ms": _const("src/wasm/WasmGuard.h", "LIMIT_MS"),
        "format": _const("src/wasm/CardGame.h", "FORMAT"),
        "api": _const("src/wasm/CardGame.h", "API"),
        "files_most": _const("src/wasm/CardFiles.h", "MOST"),
        "files_bytes": _const("src/wasm/CardFiles.h", "TOTAL_MAX"),
        "id_max": _const("src/wasm/CardGame.h", "ID_MAX"),
        "listing_max": _const("src/wasm/CardGame.h", "LISTING_MAX"),
        # A field of N chars holds N-1 letters.
        "title_max": sizes["title"] - 1,
        "subtitle_max": sizes["subtitle"] - 1,
        "blurb_max": sizes["blurb"] - 1,
    }


def host_calls():
    """Every call wasm/braino.h offers a game, by its import name."""
    text = (ROOT / "wasm" / "braino.h").read_text(encoding="utf-8")
    return sorted(set(re.findall(r'BRAINO_IMPORT\("([a-z_0-9]+)"\)', text)))


# ---- the compiler ----------------------------------------------------------

def _targets_wasm(clang):
    try:
        out = subprocess.run([str(clang), "--print-targets"], capture_output=True, text=True,
                             timeout=30, **local.no_window())
    except (OSError, subprocess.SubprocessError):
        return False
    return "wasm32" in out.stdout


_clang = {}                         # what $CLANG was -> the compiler found with it


def find_clang():
    """A clang that can make wasm32, or None: $CLANG, the one the maker's
    setup fetched with Emscripten (its LLVM), then the system's. One that was
    found is not looked for again; one that was not is, since setup may have
    fetched it meanwhile."""
    named = os.environ.get("CLANG")
    if named not in _clang or not _clang[named].exists():
        found = _look_for_clang()
        if found is None:
            return None
        _clang[named] = Path(shutil.which(str(found)) or found)
    return _clang[named]


@functools.lru_cache(maxsize=1)
def _on_path():
    """The system's own, looked for once: a long PATH takes seconds to walk."""
    names = ("clang", "clang-19", "clang-18", "clang-17", "clang-16", "clang-15")
    return [Path(p) for p in map(shutil.which, names) if p]


def _look_for_clang():
    exe = "clang.exe" if local.IS_WINDOWS else "clang"
    tried = []
    if os.environ.get("CLANG"):
        tried.append(Path(os.environ["CLANG"]))
    tried.append(local.EMSDK / "upstream" / "bin" / exe)
    tried += _on_path()
    for c in tried:
        if (c.exists() or shutil.which(str(c))) and _targets_wasm(c):
            return c
    return None


def compile_game(source, out, log=lambda _l: None):
    """source (a .c beside ../braino.h) -> out (.wasm). (ok, compiler output).
    The compiler sees the source and braino.h and no other file (walls.py)."""
    clang = find_clang()
    if not clang:
        return False, ("No clang that can make WebAssembly was found. Run the game maker's "
                       "setup, or install clang 15 or later with the wasm32 target (and lld), "
                       "or name one in CLANG.")
    out = Path(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    log("$ %s %s -o %s %s" % (clang.name, " ".join(FLAGS + WARNINGS), out.name, Path(source).name))
    out.unlink(missing_ok=True)
    try:
        return walls.compile(clang, source, out, FLAGS, WARNINGS)
    except (OSError, subprocess.SubprocessError) as e:
        return False, "The compiler could not be run: %s" % e


def compiler_errors(output, name):
    """The lines of a failed compile worth showing a model: each error with
    the code line and caret under it, the game's own file first."""
    keep, lines = [], output.splitlines()
    for i, line in enumerate(lines):
        if re.search(r"\berror:|undefined symbol|fatal error", line):
            keep.extend(lines[i:i + 3])
    return "\n".join(dict.fromkeys(keep))[:5000]


# ---- reading the .wasm -----------------------------------------------------

def _leb(data, at, signed=False):
    result = shift = 0
    while True:
        byte = data[at]
        at += 1
        result |= (byte & 0x7F) << shift
        shift += 7
        if shift > 70:
            raise ValueError("a number that never ends")
        if not byte & 0x80:
            if signed and byte & 0x40:
                result -= 1 << shift
            return result, at


def _name(data, at):
    n, at = _leb(data, at)
    return data[at:at + n].decode("utf-8", "replace"), at + n


def _limits(data, at):
    flags = data[at]
    at += 1
    _lo, at = _leb(data, at)
    if flags & 1:
        _hi, at = _leb(data, at)
    return at


def inspect(path):
    """What a .wasm asks of a console: its imports, its exports, the pages of
    memory it declares, where its own data ends (__heap_base), and how much of
    the console's stack its longest way through takes. The file may be
    somebody else's, so one that is damaged is said to be, whatever is wrong
    with it."""
    data = Path(path).read_bytes()
    try:
        return _inspect(path, data)
    except (IndexError, ValueError, KeyError, RecursionError, MemoryError, OverflowError) as e:
        raise CardError("%s is damaged, or no console could run it" % Path(path).name) from e


# The order a file's parts come in, each once at the most; 0, a part with a
# name of its own, may be anywhere.
IN_ORDER = (1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 10, 11)


def _laid_out(data):
    """Refuses a file whose parts are repeated, out of order or longer than
    the file: read as they stand, a small one could take hours."""
    at, last = 8, -1
    while at < len(data):
        kind = data[at]
        size, at = _leb(data, at + 1)
        at += size
        if at > len(data):
            raise ValueError("a part longer than the file")
        if kind:
            place = IN_ORDER.index(kind)        # ValueError: no such part
            if place <= last:
                raise ValueError("a part twice, or out of order")
            last = place


def _inspect(path, data):
    if data[:8] != b"\0asm\x01\0\0\0":
        raise CardError("%s is not a WebAssembly file" % Path(path).name)
    if len(data) > limits()["file_bytes"]:      # no console reads it, so nor does this
        return {"bytes": len(data), "imports": [], "exports": {}, "pages": 0, "heap_base": None,
                "sha256": hashlib.sha256(data).hexdigest(), "depth": None, "too_deep": None,
                "budget": None, "too_big": None}
    _laid_out(data)
    info = {"bytes": len(data), "imports": [], "exports": {}, "pages": 0, "heap_base": None,
            "sha256": hashlib.sha256(data).hexdigest(), "depth": None,
            "too_deep": wasm_depth.problem(data)}
    if not info["too_deep"]:
        info["depth"] = wasm_depth.measure(data)["bytes"]
    globals_init, imported_globals = [], 0
    at = 8
    while at < len(data):
        section = data[at]
        size, at = _leb(data, at + 1)
        end = at + size
        if section == 2:                                   # imports
            count, p = _leb(data, at)
            for _ in range(count):
                module, p = _name(data, p)
                field, p = _name(data, p)
                kind = data[p]
                p += 1
                if kind == 0:
                    _t, p = _leb(data, p)
                elif kind == 1:
                    p = _limits(data, p + 1)
                elif kind == 2:
                    p = _limits(data, p)
                elif kind == 3:
                    p += 2
                    imported_globals += 1
                info["imports"].append((module, field))
        elif section == 5:                                 # memory
            count, p = _leb(data, at)
            if count:
                p += 1
                info["pages"], p = _leb(data, p)
        elif section == 6:                                 # globals
            count, p = _leb(data, at)
            for _ in range(count):
                p += 2                                     # type, mutability
                value = None
                if data[p] == 0x41:                        # i32.const
                    value, p = _leb(data, p + 1, signed=True)
                while data[p] != 0x0B:
                    p += 1
                p += 1
                if p > end:
                    raise ValueError("a part that reads past its end")
                globals_init.append(value)
        elif section == 7:                                 # exports
            count, p = _leb(data, at)
            for _ in range(count):
                field, p = _name(data, p)
                kind = data[p]
                index, p = _leb(data, p + 1)
                info["exports"][field] = (kind, index)
        at = end
    heap = info["exports"].get("__heap_base")
    if heap and heap[0] == 3 and 0 <= heap[1] - imported_globals < len(globals_init):
        info["heap_base"] = globals_init[heap[1] - imported_globals]
    info["budget"] = wasm_budget.measure(data, info["heap_base"])
    info["too_big"] = wasm_budget.problem(data, info["heap_base"])
    return info


def problems_in(info):
    """What a console would refuse or trip over, each as a sentence that says
    what to change. Empty when the file is fit to pack."""
    lim, offered, out = limits(), set(host_calls()), []
    if info["bytes"] > lim["file_bytes"]:
        return ["The game is %d bytes; a console reads at most %d. Make it smaller: fewer "
                "or smaller tables and pictures." % (info["bytes"], lim["file_bytes"])]
    for module, field in info["imports"]:
        if module == "braino" and field in offered:
            continue
        if module == "env" and field in ("memcpy", "memset", "memmove", "memcmp"):
            out.append("The compiler asked for %s(), and the console has no C library. This "
                       "comes from copying or zero-filling a whole struct or array at once "
                       "(`a = b;`, `= {0}` on a local array): do it with a loop instead." % field)
        elif module == "env":
            out.append("The game calls %s(), which does not exist on the console. Only the "
                       "braino_ calls in wasm/braino.h and your own functions exist: there is "
                       "no C library (no printf, malloc, rand, strlen, math.h)." % field)
        else:
            out.append("The game imports %s.%s, which the console does not offer." % (module, field))
    for name in ("init", "frame"):
        if info["exports"].get(name, (None,))[0] != 0:
            out.append('The game must define `BRAINO_EXPORT("%s") void %s(%s)`.'
                       % (name, name, "int32_t now" if name == "frame" else "void"))
    if info["pages"] != 1:
        out.append("The game must declare exactly one 64 KB page of memory (the build flags do).")
    if info["heap_base"] is None:
        out.append("The game does not export __heap_base, so a console cannot tell how much "
                   "memory it uses (the build flags export it).")
    elif info["heap_base"] > lim["memory_bytes"]:
        out.append("The game's own data needs %d bytes of memory and a console gives at most "
                   "%d. Make its `static` arrays smaller." % (info["heap_base"], lim["memory_bytes"]))
    if info["too_deep"]:
        out.append(info["too_deep"])
    return out


# The number of wasm/braino.h's calls that came after API 1. A listing says the
# lowest its game needs, so a game without them still plays on 5.16.
SINCE = {"file_read": 2}


def api_for(info):
    return max([1] + [SINCE.get(field, 1) for module, field in info["imports"] if module == "braino"])


def keep_api(source, api):
    """The listing kept beside the source, if there is one, says the API the
    game that was just built needs: tools/pack_card_games.py holds it to that."""
    listing = Path(source).parent / "game.txt"
    if listing.is_file():
        text = listing.read_text(encoding="utf-8")
        said = re.sub(r"(?m)^api = \d+$", "api = %d" % api, text)
        if said != text:
            listing.write_text(said, encoding="utf-8", newline="\n")


FILES_SECTION = b"braino.files"


def data_files(beside):
    """data1.bin, data2.bin ... in the folder of a game's source, in order."""
    lim, found = limits(), sorted(Path(beside).glob("data*.bin"))
    wanted = ["data%d.bin" % n for n in range(1, len(found) + 1)]
    if [p.name for p in found] != wanted or len(found) > lim["files_most"]:
        raise CardError("A game's data files are named data1.bin, data2.bin and so on, %d at the most, with "
                        "none left out; here are %s." % (lim["files_most"], ", ".join(p.name for p in found)))
    total = sum(p.stat().st_size for p in found)
    if total > lim["files_bytes"]:
        raise CardError("The game's data files are %d KB together; a console takes %d KB."
                        % ((total + 1023) // 1024, lim["files_bytes"] // 1024))
    return found


def without_list(data):
    """A .wasm less its list of files, and the SHA-256s that were in it. Every
    other section stays as it is, byte for byte."""
    out, listed, at = data[:8], [], 8
    while at < len(data):
        begins, size, shift = at, 0, 0
        at += 1
        while True:
            if at >= len(data) or shift > 28:
                raise CardError("The game.wasm is cut short; compile it again.")
            size |= (data[at] & 0x7F) << shift
            shift += 7
            at += 1
            if data[at - 1] < 0x80:
                break
        body = data[at:at + size]
        at += size
        if at > len(data):
            raise CardError("The game.wasm is cut short; compile it again.")
        name = bytes([len(FILES_SECTION)]) + FILES_SECTION
        if data[begins] == 0 and body.startswith(name):
            sums = body[len(name):]
            listed = [sums[i:i + 32] for i in range(0, len(sums), 32)]
        else:
            out += data[begins:at]
    return out, listed


def attach_files(wasm, files):
    """Write each file's SHA-256 into the .wasm, in the section that
    src/wasm/CardFiles.h reads, in place of any list it has. The administrator
    approves the .wasm, and so these files with it. Returns what is new since
    the last list, in words."""
    data, before = without_list(Path(wasm).read_bytes())
    if not files:
        return []
    body = bytes([len(FILES_SECTION)]) + FILES_SECTION
    sums = [hashlib.sha256(Path(f).read_bytes()).digest() for f in files]
    body += b"".join(sums)
    size, n = bytearray(), len(body)
    while True:
        size.append(n & 0x7F | (0x80 if n > 0x7F else 0))
        n >>= 7
        if not n:
            break
    Path(wasm).write_bytes(data + b"\0" + bytes(size) + body)
    news = ["%s is %s" % (Path(f).name, "new" if n >= len(before) else "changed")
            for n, f in enumerate(files) if n >= len(before) or before[n] != sums[n]]
    return news + ["data%d.bin is gone" % (n + 1) for n in range(len(files), len(before))]


def copy_files(files, dest):
    for old in Path(dest).glob("data*.bin"):
        old.unlink()
    for f in files:
        shutil.copyfile(f, Path(dest) / Path(f).name)


def memory_kb(info):
    """What the listing asks for: the game's own data, rounded up to 1 KB, as
    WasmApp::load() rounds it."""
    return (info["heap_base"] + 1023) // 1024


# ---- the listing and the folder --------------------------------------------

def listing_text(spec, memory=None, sha256=None, api=1):
    """game.txt, as src/wasm/CardGame.h reads it. Without `memory` and
    `sha256` it is the copy kept beside the source; with them, the card's."""
    lim = limits()
    lines = ["format = %d" % lim["format"], "api = %d" % api,
             "id = %s" % spec["id"], "title = %s" % spec["title"].strip(),
             "subtitle = %s" % spec["subtitle"].strip(), "blurb = %s" % spec["blurb"].strip()]
    if spec.get("needs"):
        lines.append("needs = %s" % " ".join(spec["needs"]))
    if spec.get("better_with"):
        lines.append("better-with = %s" % " ".join(spec["better_with"]))
    if memory:
        lines.append("memory = %d" % memory)
    if sha256:
        lines.append("sha256 = %s" % sha256)
    text = "\n".join(lines) + "\n"
    if len(text.encode("utf-8")) > lim["listing_max"]:
        raise CardError("The listing is longer than a console reads (%d bytes)." % lim["listing_max"])
    return text


def folder(game_id, base=None):
    return Path(base or CARD) / "apps" / game_id


def pack(spec, wasm, base=None, files=()):
    """Write apps/<id>/ under `base` (default .game-maker/card). Returns the
    folder. A saves/ folder that is already there is left alone: it is the
    players' scores."""
    info = inspect(wasm)
    found = problems_in(info)
    if found:
        raise CardError("\n".join(found))
    dest = folder(spec["id"], base)
    (dest / "saves").mkdir(parents=True, exist_ok=True)
    if Path(wasm).resolve() != (dest / "game.wasm").resolve():
        shutil.copyfile(wasm, dest / "game.wasm")
    copy_files(files, dest)
    (dest / "game.txt").write_text(listing_text(spec, memory_kb(info), info["sha256"], api_for(info)),
                                   encoding="utf-8", newline="\n")
    return dest


def build(spec, source, log=lambda _l: None, base=None):
    """Compile, look inside, pack. Returns (problems, folder or None)."""
    staging = local.WORK / "games" / spec["id"] / "game.wasm"
    ok, out = compile_game(source, staging, log)
    if not ok:
        errs = compiler_errors(out, Path(source).name)
        return ["The compiler said:\n" + (errs or out[-3000:])], None
    try:
        files = data_files(Path(source).parent)
        attach_files(staging, files)
    except CardError as why:
        return [str(why)], None
    info = inspect(staging)
    found = problems_in(info)
    if found:
        return found, None
    keep_api(source, api_for(info))
    dest = pack(spec, staging, base, files)
    log("  %d bytes of game, %d KB of memory -> %s" % (info["bytes"], memory_kb(info), dest))
    # Said, not refused: a console with more memory plays it.
    if info["too_big"]:
        log("  It may not start on the ESP32 boards without extra memory. " + info["too_big"])
    else:
        log("  It takes %d%% of the memory a small ESP32 board can give a game." % info["budget"]["percent"])
    return [], dest


def main():
    """`python tools/game_maker/card.py files <folder>`, for a game compiled by
    hand: names the folder's data1.bin and on in its game.wasm."""
    if len(sys.argv) != 3 or sys.argv[1] != "files":
        print(main.__doc__)
        return 2
    where = Path(sys.argv[2])
    try:
        files = data_files(where)
        if not files or not (where / "game.wasm").is_file():
            raise CardError("%s needs a game.wasm and a data1.bin." % where)
        news = attach_files(where / "game.wasm", files)
    except CardError as why:
        print(why)
        return 1
    print("; ".join(news) + "." if news else "No data file has changed.")
    print("game.wasm names %d data file(s). Its game.txt says `api = %d`; a `sha256` line there has to be made "
          "again." % (len(files), limits()["api"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
