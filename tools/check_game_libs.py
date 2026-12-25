# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every file in src/games belongs to a game or to every build, and the
registry reads which games an image carries in one place.

A build may leave a game's code out (include/GameBuild.h). That only works
while three things hold, and each fails silently otherwise:

  - every file in src/games/ is some game's, several games', or every
    build's -- tools/game_libs.py works it out from the source, and a file
    it cannot place would be compiled into an image that has no use for it,
    or left out of one that needs it;
  - every game has a file of its own to leave out;
  - every game takes its place in the arena through Seat<>, keyed by its own
    id, so a game left out names no constructor. An accessor written the old
    way links the whole game into an image that was told to do without it.

And one thing about how the games look, checked here because it is the same
reading of the same folder: a game that keeps a level (a Course::Ladder in
its header) shows how far the next one is, with the shared row of dots in
src/games/LevelGoal.h. A new course that forgot it would look finished.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import app_registry_parser  # noqa: E402
import game_libs  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def main() -> int:
    problems: list[str] = []
    own, shared = game_libs.libraries()
    for stem, who in sorted(shared.items()):
        if not who:
            problems.append(f"src/games/{stem} belongs to no game and no screen")
    for game, files in own.items():
        if not files:
            problems.append(f"the game '{game}' has no file of its own")

    apps = app_registry_parser.playable_apps_in_registry_order()
    ids = {Path(a.source_file).stem: a.id for a in apps}
    registry = (ROOT / "src" / "engine" / "AppRegistry.cpp").read_text(encoding="utf-8")
    for cls in re.findall(r"games\.playable\.use<(\w+)>", registry):
        if cls != "T":
            problems.append(f"AppRegistry.cpp seats {cls} with playable.use<> directly; use Seat<>")
    seated = dict(re.findall(r'Seat<(\w+), GameBuild::has\("([^"]+)"\)>', registry))
    for cls, game in ids.items():
        if cls not in seated:
            problems.append(f"AppRegistry.cpp has no Seat<{cls}, ...> for the game '{game}'")
        elif seated[cls] != game:
            problems.append(f"AppRegistry.cpp seats {cls} under '{seated[cls]}', and its id is '{game}'")

    for folder in ("src/games",):
        for path in sorted((ROOT / folder).glob("*")):
            if path.suffix in (".h", ".cpp") and "GUME_GAMES_OUT" in path.read_text(encoding="utf-8", errors="replace"):
                problems.append(f"{folder}/{path.name} reads GUME_GAMES_OUT; only the registry does")

    levelled = 0
    games = ROOT / "src" / "games"
    for header in sorted(games.glob("*Game.h")):
        if not re.search(r"^\s*Course::Ladder\s+\w+(\[[^\]]*\])?\s*=?\s*(\{[^}]*\})?;", header.read_text(encoding="utf-8"), re.M):
            continue
        levelled += 1
        cls = header.stem
        code = "".join(re.sub(r"//[^\n]*|/\*.*?\*/", "", path.read_text(encoding="utf-8"), flags=re.S)
                       for path in sorted(games.glob("*.cpp"))
                       if f"{cls}::" in path.read_text(encoding="utf-8"))
        if not re.search(r"\bgoal_\.(draw|between|beside|row)\(|\bLevelGoal::drawDots\(", code):
            problems.append(f"{header.name} keeps a level and never shows how far the next one is; "
                            "draw it with LevelGoal (src/games/LevelGoal.h)")
    if levelled == 0:
        problems.append("no game in src/games keeps a Course::Ladder; the reading above has gone stale")

    for line in problems:
        print(f"check_game_libs: {line}")
    if problems:
        return 1
    print(f"check_game_libs: {len(own)} games, each with files of its own and a seat keyed by its id; "
          f"{len(shared)} files shared or in every build; "
          f"{levelled} games with levels, each showing how far the next one is")
    return 0


if __name__ == "__main__":
    sys.exit(main())
