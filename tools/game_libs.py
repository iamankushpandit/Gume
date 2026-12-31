# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which files make up each game: the one definition of a game's library.

Each of the catalogue's games is a library inside this repository (the
owner's decision, 2026-12-21): a build may leave a game's code out and still
list the game, because every listing is in src/catalog/ and belongs to no
game. This module says which files a game's code is, so that nothing else
keeps a list:

    python tools/game_libs.py                    every game and its files
    python tools/game_libs.py --shared           the files several games share
    python tools/game_libs.py --check            fail on a file nobody owns
    python tools/game_libs.py --out flag,states  the .cpp files to leave out
    python tools/game_libs.py --defines flag     the -D flags that go with it

It is worked out from the source, not typed in. A game's main file is the
one its listing names (`/* 12: WhackAMoleGame */` in GameListings.cpp). From
there:

  - a .cpp that includes a game's main header is part of that game: the
    class is written across several files (ChessDraw.cpp, ChessNet.cpp);
  - any other file in src/games/ belongs to whoever includes its header,
    followed through includes -- one game, or several (LetterTracer is
    Trace's, Cursive's and Likho's), and a file several games share is left out only
    when every one of them is;
  - a file that something outside the games includes -- a system screen, the
    engine, the catalogue -- is in every build.

Only .cpp files are ever left out. Headers stay in the tree: the arenas need
every game's size, and a pure header costs a build nothing.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import app_registry_parser  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
GAMES = ROOT / "src" / "games"
ALWAYS = "(every build)"

INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def macro(game_id: str) -> str:
    """The build flag that leaves a game out: GUME_NO_GAME_CHESS."""
    return "GUME_NO_GAME_" + re.sub(r"[^A-Za-z0-9]", "_", game_id).upper()


def _includes(path: Path) -> set[str]:
    """The src/games stems a file includes."""
    out = set()
    for inc in INCLUDE.findall(path.read_text(encoding="utf-8", errors="replace")):
        name = inc.split("/")[-1]
        if inc.startswith("games/") or "/" not in inc:
            stem = name.rsplit(".", 1)[0]
            if (GAMES / (stem + ".h")).exists():
                out.add(stem)
    return out


def libraries() -> tuple[dict[str, list[str]], dict[str, set[str]]]:
    """(each game's own files, each shared stem's users).

    The first maps a game id to the stems only it uses; the second maps
    every other stem in src/games to the ids that use it, with ALWAYS for a
    file that is in every build.
    """
    apps = app_registry_parser.playable_apps_in_registry_order()
    main = {Path(a.source_file).stem: a.id for a in apps}

    stems = sorted({p.stem for p in GAMES.iterdir() if p.suffix in (".h", ".cpp")})
    incs: dict[str, set[str]] = {}
    for stem in stems:
        found: set[str] = set()
        for suffix in (".h", ".cpp"):
            path = GAMES / (stem + suffix)
            if path.exists():
                found |= _includes(path)
        found.discard(stem)
        incs[stem] = found

    # What is in every build: the screens GameInstances.h names that are not
    # games, and whatever a file outside src/games includes. Naming a game is
    # not using its parts -- the registry and the arenas name every game, and
    # so does a build that leaves one out -- so a game's main file is never
    # a root here.
    roots = {s for s in incs["GameInstances"] if s not in main}
    for folder in ("src", "host", "include"):
        for path in (ROOT / folder).rglob("*"):
            if path.suffix not in (".h", ".cpp") or path.parent == GAMES:
                continue
            for inc in INCLUDE.findall(path.read_text(encoding="utf-8", errors="replace")):
                if inc.startswith("games/"):
                    stem = inc.split("/")[-1].rsplit(".", 1)[0]
                    if stem in incs and stem not in main and stem != "GameInstances":
                        roots.add(stem)

    users: dict[str, set[str]] = {s: set() for s in stems}
    for stem, game in main.items():
        users[stem].add(game)
    for stem in roots:
        users[stem].add(ALWAYS)
    users["GameInstances"].add(ALWAYS)

    def reaches(stem: str) -> set[str]:
        """What a file includes, followed until a game or a root is met."""
        seen: set[str] = set()
        todo = list(incs[stem])
        while todo:
            at = todo.pop()
            if at in seen or at == "GameInstances":
                continue
            seen.add(at)
            if at not in main and at not in roots:
                todo.extend(incs.get(at, ()))
        return seen

    # A .cpp is part of whatever class it is written against: ChessDraw.cpp
    # of Chess, SettingsPanels.cpp of Settings. One written against a screen
    # that is in every build is in every build, whatever else it includes.
    for stem in stems:
        if stem in main or stem in roots or not (GAMES / (stem + ".cpp")).exists():
            continue
        met = reaches(stem)
        if met & roots and not (GAMES / (stem + ".h")).exists():
            users[stem].add(ALWAYS)
        users[stem] |= {main[m] for m in met if m in main}

    # Then until nothing changes: what a file includes is used by everybody
    # who uses the file; and a file nobody has claimed yet belongs to whoever
    # includes it, or, with no header of its own, to what it is the body of.
    changed = True
    while changed:
        changed = False
        for stem in stems:
            if stem == "GameInstances":
                continue
            for inc in incs[stem]:
                if inc in main or inc == "GameInstances":
                    continue
                add = users[stem] - users[inc]
                if add:
                    users[inc] |= add
                    changed = True
        for stem in stems:
            if users[stem]:
                continue
            if not (GAMES / (stem + ".h")).exists():
                # A .cpp with no header of its own is the body of the
                # headers it includes: BackgammonAi.cpp of BackgammonRules.h,
                # a generated table of the header that declares it.
                for inc in incs[stem]:
                    if inc not in main and users[inc]:
                        users[stem] |= users[inc]
                        changed = True
            for other in stems:
                if stem in incs[other] and users[other]:
                    users[stem] |= users[other]
                    changed = True

    own: dict[str, list[str]] = {a.id: [] for a in apps}
    shared: dict[str, set[str]] = {}
    for stem in stems:
        who = users[stem]
        if len(who) == 1 and ALWAYS not in who:
            own[next(iter(who))].append(stem)
        else:
            shared[stem] = who
    return own, shared


def left_out(out_ids: list[str]) -> list[str]:
    """The .cpp files, as repository paths, a build without these games omits."""
    own, shared = libraries()
    unknown = [g for g in out_ids if g not in own]
    if unknown:
        raise SystemExit(f"game_libs: no such game id: {', '.join(unknown)} "
                         f"(python tools/game_libs.py lists them)")
    gone = set(out_ids)
    stems = [s for g in out_ids for s in own[g]]
    stems += [s for s, who in shared.items() if who and ALWAYS not in who and who <= gone]
    return sorted(f"src/games/{s}.cpp" for s in stems if (GAMES / (s + ".cpp")).exists())


def parse_ids(text: str) -> list[str]:
    return [g for g in re.split(r"[,;\s]+", text.strip()) if g]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--shared", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out", metavar="IDS")
    ap.add_argument("--defines", metavar="IDS")
    args = ap.parse_args()

    if args.out is not None:
        print("\n".join(left_out(parse_ids(args.out))))
        return 0
    if args.defines is not None:
        ids = parse_ids(args.defines)
        left_out(ids)   # refuses an unknown id
        print(" ".join(f"-D{macro(g)}=1" for g in ids))
        return 0

    own, shared = libraries()
    if args.check:
        nobody = sorted(s for s, who in shared.items() if not who)
        empty = sorted(g for g, files in own.items() if not files)
        for stem in nobody:
            print(f"game_libs: src/games/{stem} belongs to no game and no screen")
        for game in empty:
            print(f"game_libs: the game '{game}' has no file of its own")
        if nobody or empty:
            return 1
        print(f"game_libs: {len(own)} games, {sum(len(f) for f in own.values())} files of their own, "
              f"{len(shared)} shared or in every build")
        return 0
    if args.shared:
        for stem, who in sorted(shared.items()):
            print(f"{stem:24} {', '.join(sorted(who))}")
        return 0
    for game, files in own.items():
        print(f"{game:14} {' '.join(files)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
