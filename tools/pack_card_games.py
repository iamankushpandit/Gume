# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Build every game under wasm/ from source and pack the ones a release ships.

    python tools/pack_card_games.py --out dist-cards

A game from a card is C under wasm/<id>/, compiled to WebAssembly. Nothing
compiled is kept in the repository for a game a release ships: this builds
each one from its source, every time, with the flags every card game is
built with (tools/game_maker/card.py's FLAGS, which its tests hold to
wasm/duel/build.sh), looks inside the file for anything a console would
refuse (card.problems_in), and packs it.

What it writes under --out:

    apps/<id>/game.txt          the listing, its notice kept, with the
    apps/<id>/game.wasm         game's memory and the file's SHA-256 added
    braino-<version>-card-games.zip    apps/ and nothing else: unzip it at
                                       the top of a card
    braino-<version>-card-games.zip.sha256

A folder under wasm/ is SHIPPED when it holds a game.txt: that file is the
decision, and today Tap Square is the one. Every other folder with a .c named
after it is an example or a test app (hello, the stress test, the watchdog's runaways, the
two-console bench game) and is compiled too but not packed, so a change to
wasm/braino.h that breaks any of them fails here rather than on a bench.
wasm/stuck/ is a generator, not a game, and has no such .c.

The zip is made the same way each time -- entries in name order, every
timestamp 1980-01-01 -- so the same source and the same compiler give the
same bytes, and its checksum means something.

Exit status 1 on any failure, with every problem printed. It needs a clang
that can make wasm32, and lld (on Ubuntu: apt install clang lld). The game
maker's setup provides one on Windows and macOS; CLANG names another.
"""

import argparse
import hashlib
import os
import re
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE / "game_maker"))
import card            # noqa: E402  tools/game_maker/card.py
import card_sign       # noqa: E402
import check_licenses  # noqa: E402
import release_ready   # noqa: E402
import wasm_depth      # noqa: E402

WASM = ROOT / "wasm"
ZIP_TIME = (1980, 1, 1, 0, 0, 0)


def version():
    text = (ROOT / "include" / "AppVersion.h").read_text(encoding="utf-8")
    return re.search(r'BRAINO_VERSION\s+"([^"]+)"', text).group(1)


def samples():
    """(folder, its .c, shipped?) for every game folder under wasm/."""
    out = []
    for folder in sorted(p for p in WASM.iterdir() if p.is_dir()):
        source = folder / (folder.name + ".c")
        if source.exists():
            out.append((folder, source, (folder / "game.txt").exists()))
    return out


def read_listing(path):
    """game.txt as a spec for card.listing_text(), comments left out."""
    got = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.lstrip().startswith("#"):
            continue
        key, eq, value = line.partition("=")
        if eq:
            got[key.strip()] = value.strip()
    return {"id": got.get("id", ""), "title": got.get("title", ""),
            "subtitle": got.get("subtitle", ""), "blurb": got.get("blurb", ""),
            "needs": got.get("needs", "").split(), "better_with": got.get("better-with", "").split(),
            "format": got.get("format"), "api": got.get("api"),
            "memory": got.get("memory"), "sha256": got.get("sha256")}


def listing_problems(folder, spec, api):
    lim, found = card.limits(), []
    if spec["id"] != folder.name:
        found.append("its id is '%s', not the folder's name '%s'" % (spec["id"], folder.name))
    if not re.fullmatch(r"[a-z0-9_-]{1,%d}" % lim["id_max"], spec["id"] or ""):
        found.append("its id must be 1-%d of a-z, 0-9, - and _" % lim["id_max"])
    for field in ("title", "subtitle", "blurb"):
        if not spec[field]:
            found.append("it has no %s" % field)
        elif len(spec[field]) > lim[field + "_max"]:
            found.append("its %s is longer than %d characters" % (field, lim[field + "_max"]))
    if spec["format"] != str(lim["format"]) or spec["api"] != str(api):
        found.append("it says format %s, api %s; it is format %d and needs api %d"
                     % (spec["format"], spec["api"], lim["format"], api))
    if spec["memory"] or spec["sha256"]:
        found.append("the copy kept beside the source names no memory or sha256: "
                     "they are the built file's, and this tool adds them")
    return found


def build_all(out, log=print):
    """Compile every sample into out/build/; pack the shipped ones into
    out/apps/. Returns (problems, [packed folder])."""
    problems, packed = [], []
    clang = card.find_clang()
    if not clang:
        return ["no clang that can make wasm32 was found (apt install clang lld, "
                "or the game maker's setup, or name one in CLANG)"], []
    log("compiler: %s" % clang)
    notice = check_licenses.header_for(check_licenses.style_ext("game.txt"))
    for folder, source, shipped in samples():
        rel = folder.relative_to(ROOT).as_posix()
        built = out / "build" / (folder.name + ".wasm")
        ok, said = card.compile_game(source, built)
        if not ok:
            problems.append("%s: does not compile:\n%s" % (rel, said))
            continue
        try:
            files = card.data_files(folder)
            card.attach_files(built, files)
        except card.CardError as why:
            problems.append("%s: %s" % (rel, why))
            continue
        info = card.inspect(built)
        # Its size and its depth are what a small board is short of: the file
        # and the memory come out of its heap, the depth out of its stack.
        log("%-16s %6d bytes, %2s KB of memory, %5s of %d bytes of stack, %3d%% of a small board  %s  %s"
            % (folder.name, info["bytes"], card.memory_kb(info) if info["heap_base"] is not None else "?",
               info["depth"] or "MORE", wasm_depth.GAME_DEPTH, info["budget"]["percent"], info["sha256"][:12],
               "packed" if shipped else "test app, built only"))
        if not shipped:
            continue
        spec = read_listing(folder / "game.txt")
        found = listing_problems(folder, spec, card.api_for(info)) + card.problems_in(info)
        # A release's games are for every console, so for the smallest.
        if info["too_big"]:
            found.append(info["too_big"])
        if found:
            problems.extend("%s: %s" % (rel, f) for f in found)
            continue
        dest = out / "apps" / spec["id"]
        dest.mkdir(parents=True, exist_ok=True)
        (dest / "game.wasm").write_bytes(built.read_bytes())
        card.copy_files(files, dest)
        listing = notice + "\n" + card.listing_text(spec, card.memory_kb(info), info["sha256"],
                                                      card.api_for(info))
        if len(listing.encode("utf-8")) > card.limits()["listing_max"]:
            problems.append("%s: game.txt with its notice is longer than a console reads" % rel)
            continue
        (dest / "game.txt").write_text(listing, encoding="utf-8", newline="\n")
        why = sign(folder, dest)
        if why and release_ready.REQUIRE_SIGNED_CARD_GAMES:
            problems.append("%s: %s" % (rel, why))
            continue
        log("%-16s %s" % (folder.name, "not signed: " + why if why else "signed by Braino"))
        packed.append(dest)
    return problems, packed


def sign(folder, dest):
    """Put the signed listing kept beside the source in the packed one's
    place, where its signature holds for the file just built; or say why not."""
    kept = folder / "game.signed.txt"
    if not kept.exists():
        return "there is no %s/game.signed.txt" % folder.name
    plain = (dest / "game.txt").read_bytes()
    (dest / "game.txt").write_bytes(kept.read_bytes())
    mark, why = card_sign.check_folder(dest)
    if mark != "signed":
        (dest / "game.txt").write_bytes(plain)
        return "game.signed.txt: " + why
    return None


def zip_apps(out, packed, name):
    path = out / name
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for dest in sorted(packed):
            for part in ["game.txt", "game.wasm"] + sorted(p.name for p in dest.glob("data*.bin")):
                entry = zipfile.ZipInfo("apps/%s/%s" % (dest.name, part), ZIP_TIME)
                entry.compress_type = zipfile.ZIP_DEFLATED
                entry.external_attr = 0o644 << 16
                z.writestr(entry, (dest / part).read_bytes())
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    (out / (name + ".sha256")).write_text("%s  %s\n" % (digest, name), encoding="utf-8",
                                          newline="\n")
    return path, digest


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", required=True, help="where to write apps/ and the zip")
    ap.add_argument("--version", help="for the zip's name (default: BRAINO_VERSION)")
    args = ap.parse_args()
    out = Path(args.out).resolve()
    if (out / "apps").exists() or any(out.glob("*-card-games.zip")):
        print("%s already holds a pack; give an empty folder" % out)
        return 1
    out.mkdir(parents=True, exist_ok=True)
    problems, packed = build_all(out)
    if not packed and not problems:
        problems.append("no folder under wasm/ has a game.txt, so there is nothing to ship")
    if problems:
        print("pack_card_games: %d problem(s)" % len(problems))
        for p in problems:
            print("  - " + p.replace("\n", "\n    "))
        return 1
    name = "braino-%s-card-games.zip" % (args.version or version())
    path, digest = zip_apps(out, packed, name)
    print("%s  %s (%d bytes): %s" % (digest, path.name, path.stat().st_size,
                                     ", ".join(d.name for d in packed)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
