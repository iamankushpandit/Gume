# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What the compiler may see of this computer: the game, braino.h, and nothing.

A game's source can come from a coding model or from somebody else, and a C
compiler reads whatever file the source names. compile() is the only way a
source reaches it:

  1. problems() lets a SMALL C through and refuses everything else before any
     program is started: plain letters, one header, #define and #if, and no
     word the compiler answers with something of this computer. It does not try
     to read every C as a compiler would -- two readers always disagree
     somewhere -- so what two of them could read differently is refused:
     joined lines, raw strings, trigraphs, letters outside ASCII, quote marks
     left open.
  2. The preprocessor runs in a temporary folder on files with names of their
     own (game.c, ../braino.h, ../inc/stdint.h), in a file system that holds
     those three and has no way through to the real one (-ivfsoverlay). Nothing
     of where the maker lives is in any name it is given.
  3. What came out is read again, with every macro opened up: only those three
     names may be in it, and no assembler. Names are compared as text, and no
     file is ever asked after because a source named it.
  4. That text alone is compiled, in a file system with nothing in it and by a
     compiler told to take no assembler, and linked from the object it made.

Each step may take so much time, memory and disk, and is ended past that. The
lines the compiler talks about are still those of the source.
"""

import functools
import itertools
import json
import os
import re
import subprocess
import tempfile
import time
from pathlib import Path

import local

DIRECTIVES = ("include", "define", "undef", "if", "ifdef", "ifndef", "elif", "else", "endif")
HEADER = '"../braino.h"'
NAMES = {"game.c", "../braino.h", "../inc/stdint.h", "<built-in>", "<command line>", "<scratch space>"}
ASSEMBLER = {"asm", "__asm", "__asm__", "_Pragma", "__pragma"}
# Words with two underscores in front are the compiler's own, and some of them
# tell the builder's folders and files. These do not.
KNOWN = re.compile(r"__(?:attribute__|attribute|func__|LINE__|inline__|inline|restrict__|restrict|wasm__|"
                   r"wasm32__|heap_base|data_end|[A-Z0-9_]+_(?:MAX|MIN|TYPE|WIDTH)__|"
                   r"builtin_(?!source_location)[a-z0-9_]+)")
TRIGRAPH = re.compile(r"\?\?[=/'()!<>-]")
# No part of it can be matched in two ways, so nothing is ever read twice; and
# reading ends at the first mark left open, so a failed match is the last one.
TOKEN = re.compile(r"""
    (?P<space>[ \t]+|//[^\n]*|/\*[\s\S]*?\*/) | (?P<line>\n+)
  | (?P<text>"[^"\\\n]*(?:\\[^\n][^"\\\n]*)*"|'[^'\\\n]*(?:\\[^\n][^'\\\n]*)*')
  | (?P<word>[A-Za-z_][A-Za-z0-9_]*) | (?P<number>\.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.])*)
  | (?P<open>["']|/\*) | (?P<glue>\#\#) | (?P<hash>\#|%:) | (?P<other>[\s\S])
""", re.X)
LANGUAGE = ["-std=c17"]         # strict: no raw strings, whichever clang it is

SOURCE_MOST = 256 * 1024
TEXT_MOST = 1024 * 1024         # a game's source with braino.h opened up is some 30 KB
FOLDER_MOST = 8 * 1024 * 1024   # all that one build may have on the disk at once
MEMORY_MOST = 1024 * 1024 * 1024
SECONDS_MOST = 60
SAID_MOST = 8                   # nobody mends more at a time


def cleaned(source):
    """The source as it is read and as it is compiled: no byte-order mark
    (Notepad's), and one kind of line end."""
    if isinstance(source, bytes):
        source = source.decode("utf-8", "replace")
    return source.removeprefix("\ufeff").replace("\r\n", "\n")


def _tokens(text):
    """(kind, the token), once through from the first letter to the last, and
    no further than a quote mark or a comment that is left open."""
    for m in TOKEN.finditer(text):
        kind = m.lastgroup
        if kind == "open":
            yield kind, text[m.start():m.start() + 40].split("\n")[0]
            return
        if kind != "space":
            yield kind, m.group()


def _lines(tokens):
    line = []
    for t in tokens:
        if t[0] != "line":
            line.append(t)
        elif line:
            yield line
            line = []
    if line:
        yield line


def _letters(text):
    """What is wrong with the letters themselves, before any is given a meaning."""
    if len(text) > SOURCE_MOST:
        yield "The file is too big to be a game."
        return
    for n, line in enumerate(text.split("\n"), 1):
        strange = re.search(r"[^\t\x20-\x7e]", line)
        if strange:
            yield ("Line %d holds a character that is not a plain letter, digit or sign (%s). Write it "
                   "with plain ones, in comments too." % (n, ascii(strange.group())))
        if line.rstrip(" \t").endswith("\\"):
            yield "Line %d ends in a \\. Write the whole of it on one line." % n
        if TRIGRAPH.search(line):
            yield "Line %d holds ??%s, which C reads as another sign. Write one question mark." \
                % (n, TRIGRAPH.search(line).group()[2])


def _words(text):
    for line in _lines(_tokens(text)):
        at = 0
        if line[0][0] == "hash":
            word = line[1][1] if len(line) > 1 else ""
            at = len(line) if word == "define" else 1
            if word == "include":
                if [t for _k, t in line[2:]] != [HEADER]:
                    yield ("`#include %s`: the only header there is on the console is %s. There is no "
                           "C library." % ("".join(t for _k, t in line[2:])[:60], HEADER))
            elif word not in DIRECTIVES:
                yield ("`#%s` cannot be used in a card game. Only #define and #if and their like can."
                       % word[:40])
        for i, (kind, t) in enumerate(line):
            if kind == "open":
                yield ("A quote mark or a comment is opened and not closed: `%s`. Close it on the same "
                       "line, or leave the mark out." % t)
            elif kind == "glue":
                yield "`##` cannot be used in a card game. Write the whole name out."
            elif t == "%:" or (kind == "hash" and i >= at and i):
                yield "There is a # in the middle of a line. It belongs at the start of one."
            elif kind == "other" and t in "\\$@`":
                yield "`%s` has no meaning in a card game's C. Leave it out." % t
            elif t in ASSEMBLER:
                yield "A card game is written in C alone: it cannot hold assembler or a _Pragma."
            elif kind == "word" and t.startswith("__") and not KNOWN.fullmatch(t):
                yield ("`%s` is the compiler's own word, or looks like one. Leave it out, and begin no "
                       "name with two underscores." % t[:60])
            elif kind == "word" and t in ("R", "LR", "uR", "UR", "u8R") and line[i + 1:i + 2] and \
                    line[i + 1][0] == "text":
                yield '`%s"` cannot be used in a card game. Write an ordinary string.' % t


def problems(source):
    """What a source may not hold, each as a sentence that says what to
    change; empty when the compiler may be shown it."""
    text = cleaned(source)
    out = list(itertools.islice(_letters(text), SAID_MOST))
    if out:
        return list(dict.fromkeys(out))
    return list(dict.fromkeys(itertools.islice(_words(text), SAID_MOST)))


def problems_after(text):
    """The same question of what the preprocessor made of it. Every line it
    writes about where it is names one of the files it was given."""
    out, code = [], []
    for line in text.split("\n"):
        m = re.fullmatch(r'# [0-9]+ "([^"]*)"[ 0-9]*', line)
        if not m:
            code.append(line)
            continue
        name = re.sub(r"[\\/]+", "/", m.group(1)).removeprefix("./")
        if name not in NAMES:
            out.append("The game reads a file that is not its own: %s" % name.rsplit("/", 1)[-1][:60])
    code = "\n".join(code)
    if re.search(r"[^\t\n\x20-\x7e]", code):
        out.append("There is a character in it that is not text.")
    before = None
    for kind, t in _tokens(code):
        if t in ASSEMBLER or kind in ("hash", "glue"):
            out.append("A card game is written in C alone: it cannot hold assembler or a _Pragma.")
        elif kind == "open" or (kind == "text" and before in ("R", "LR", "uR", "UR", "u8R")):
            out.append("A quote mark is opened and not closed.")
        before = t
        if len(out) >= SAID_MOST:
            break
    return list(dict.fromkeys(out))


# ---- starting the compiler --------------------------------------------------

@functools.lru_cache(maxsize=4)
def _stdint(clang):
    """The one header braino.h asks for, as this compiler has it."""
    done = subprocess.run([clang, "-print-resource-dir"], capture_output=True, text=True, timeout=60,
                          **local.no_window())
    return (Path(done.stdout.strip()) / "include" / "stdint.h").read_bytes()


@functools.lru_cache(maxsize=4)
def leaves_functions_apart(clang):
    """["--no-wasm-opt"] for a compiler that knows it. Emscripten's has the
    program wasm-opt beside it and runs it unasked, which puts functions into
    one another: no game is then shallow enough for an ESP32 (-fno-inline). It
    is asked, not told by its version; -### starts nothing."""
    done = subprocess.run([clang, "--target=wasm32", "--no-wasm-opt", "-###", "-x", "c", "-c", "-"],
                          stdin=subprocess.DEVNULL, capture_output=True, timeout=60, **local.no_window())
    known = done.returncode == 0 and b"unknown argument" not in done.stderr
    return ["--no-wasm-opt"] if known else []


def _clean_env(folder):
    """Without the variables that give a compiler more folders to look in or
    more to do, and with its own scraps in the folder that is watched."""
    env = {k: v for k, v in os.environ.items() if k.upper() not in (
        "CPATH", "C_INCLUDE_PATH", "INCLUDE", "CCC_OVERRIDE_OPTIONS", "CCC_ADD_ARGS", "LIBRARY_PATH")
        and not k.upper().startswith("CLANG_CONFIG")}
    return dict(env, TMP=str(folder), TEMP=str(folder), TMPDIR=str(folder))


class TooMuch(Exception):
    pass


def _size(folder):
    total = 0
    for top, _dirs, names in os.walk(folder):
        for name in names:
            try:
                total += os.stat(os.path.join(top, name)).st_size
            except OSError:
                pass
    return total


def run(argv, folder, stdin=None):
    """(exit code, what it said), or TooMuch: it is ended when it takes more
    than a game could need of the time, the memory or the disk."""
    folder = Path(folder)
    said, group = folder.parent / "said.txt", {}
    argv = [str(a) for a in argv]
    if not local.IS_WINDOWS:
        # The clock below ends it and says so. The kernel's own limit is for a
        # maker that died meanwhile, and at the same second it sometimes won,
        # which left an end with no reason given.
        argv = ["/bin/sh", "-c", 'ulimit -c 0; ulimit -t %d; ulimit -v %d 2>/dev/null; exec "$@"'
                % (SECONDS_MOST + 5, 4 * MEMORY_MOST // 1024), "sh"] + argv
        group = {"start_new_session": True}
    with open(said, "wb") as out, open(stdin or os.devnull, "rb") as given:
        proc = subprocess.Popen(argv, stdin=given, stdout=out, stderr=out, cwd=str(folder),
                                env=_clean_env(folder), **group, **local.no_window())
        job = local.limited(proc, MEMORY_MOST, SECONDS_MOST)
        ends, why = time.monotonic() + SECONDS_MOST, None
        try:
            while why is None:
                try:
                    proc.wait(timeout=.02)
                    break
                except subprocess.TimeoutExpired:
                    pass
                if time.monotonic() > ends:
                    why = "takes too long to build"
                elif _size(folder.parent) > FOLDER_MOST:
                    why = "is far too big for a console"
        finally:
            local.end_all(proc, job)
    if why is None and _size(folder.parent) > FOLDER_MOST:
        why = "is far too big for a console"
    if why:
        raise TooMuch("The game %s, so building it was stopped. Make its tables and its #defines "
                      "smaller." % why)
    return proc.returncode, said.read_bytes()[:200000].decode("utf-8", "replace").replace("\r\n", "\n").strip()


def _view(folder, names):
    """A file system for the compiler that holds these files of the folder and
    nothing else."""
    real = lambda n: (Path(os.path.realpath(folder.parent)) / n).as_posix()     # noqa: E731
    roots = [{"type": "file", "name": real(n), "external-contents": real(n)} for n in names]
    if not roots:
        roots = [{"type": "directory", "name": real("nothing"), "contents": []}]
    path = folder.parent / "sees.json"
    path.write_text(json.dumps({"version": 0, "case-sensitive": "false" if local.IS_WINDOWS else "true",
                                "fallthrough": "false", "use-external-names": "false",
                                "roots": roots}), encoding="utf-8")
    # Handed to the compiler proper: the driver keeps it to itself, with no more
    # than a warning, when what is compiled has been through the preprocessor.
    return ["-Xclang", "-ivfsoverlay", "-Xclang", str(path)]


def lay_out(clang, text, top):
    """The three files a build is made of, in a folder of their own; the one
    the compiler is started in."""
    folder = Path(os.path.realpath(top)) / "g"
    folder.mkdir()
    (folder.parent / "inc").mkdir()
    (folder / "game.c").write_text(text, encoding="utf-8", newline="\n")
    (folder.parent / "braino.h").write_bytes((local.ROOT / "wasm" / "braino.h").read_bytes())
    (folder.parent / "inc" / "stdint.h").write_bytes(_stdint(str(clang)))
    return folder


def preprocess(clang, folder, target):
    """(what the compiler would compile, or None; what it said)."""
    code, said = run([clang, target, *LANGUAGE, "-nostdinc", "-isystem", "../inc",
                      "-ffile-prefix-map=%s=." % folder.parent,
                      *_view(folder, ["g/game.c", "braino.h", "inc/stdint.h"]),
                      "-E", "game.c", "-o", "game.i"], folder)
    made = folder / "game.i"
    if code or not made.exists():
        return None, said or "error: The game could not be read."
    if made.stat().st_size > TEXT_MOST:
        raise TooMuch("The game is far too big for a console once its #defines are opened up. "
                      "Make them smaller.")
    return made.read_bytes().decode("utf-8", "replace").replace("\r\n", "\n"), said


def make(clang, folder, text, flags, warnings):
    """The text, which is all the compiler sees, into game.wasm beside it."""
    (folder / "game.i").write_text(text, encoding="utf-8", newline="\n")
    compiling = [f for f in flags if not f.startswith("-Wl,")]
    code, said = run([clang, *compiling, *warnings, *LANGUAGE, "-fno-gnu-inline-asm", "-fintegrated-as",
                      "-ffile-prefix-map=%s=." % folder.parent, *_view(folder, []),
                      "-c", "-o", "game.o", "-x", "cpp-output", "-"], folder, stdin=folder / "game.i")
    if code:
        return False, said
    linking = [f for f in flags if f.startswith(("-Wl,", "--target", "-O", "-nostdlib"))]
    code, more = run([clang, *linking, *leaves_functions_apart(str(clang)), "-o", "game.wasm", "game.o"],
                     folder)
    return code == 0 and (folder / "game.wasm").exists(), "\n".join(x for x in (said, more) if x)


def compile(clang, source, out, flags, warnings):        # noqa: A001
    """source -> out (.wasm): (ok, what the compiler said)."""
    source, out = Path(source), Path(out)
    with open(source, "rb") as f:
        text = cleaned(f.read(SOURCE_MOST + 10))

    def refused(wrong):
        return False, "\n".join("%s: error: %s" % (source.name, w) for w in wrong)
    wrong = problems(text)
    if wrong:
        return refused(wrong)
    with tempfile.TemporaryDirectory(prefix="braino-", ignore_cleanup_errors=True) as top:
        folder = lay_out(clang, text, top)
        try:
            seen, said = preprocess(clang, folder, flags[0])
            wrong = problems_after(seen) if seen is not None else []
            if wrong:
                return refused(wrong)
            ok = False
            if seen is not None:
                ok, more = make(clang, folder, seen, flags, warnings)
                said = "\n".join(x for x in (said, more) if x)
        except TooMuch as e:
            return refused([str(e)])
        if ok:
            local.write_bytes(out, (folder / "game.wasm").read_bytes())
        if not ok and re.search(r"PLEASE submit a bug report|Stack dump:", said):
            # What it says then is its command line, with this computer's folders in it.
            return refused(["The compiler gave up on this source. Make its longest line or deepest "
                            "brackets shorter."])
        return ok, re.sub(r"(?:\.[\\/])?\bgame\.c\b", lambda _m: source.name, said)
