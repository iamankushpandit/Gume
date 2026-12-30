#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Play every quiz that keeps a level as an Android tablet draws it, and fail
on a line of words that something drawn after it covers.

A game is laid out for text of the boards' sizes. A tablet's text is grown
with its panel and Hindi stands taller than its line, so a prompt that clears
the box under it on a board may run under that box there, as Fractions' did
(issue 436). This starts the PC build with the tablets' text zoom
(BRAINO_TYPE_ZOOM=tablet) on a panel of 1024x768, opens each game, answers a
few questions, and reads what the program says of every text
(BRAINO_FIT_LOG=1, host/src/HostFit.h):

  under    a box, a button, a picture or another line's ground is drawn over
           part of it, and it is still so when the frame is over

Each game's covers are its own: one the same as an earlier game's, or as an
earlier one of this game but of more rows, is said again. Words are allowed
SLACK rows, and Spanish's marked letters MARK_ROWS (allowed(), below); nothing
else is.

Run it in Linux or WSL after building host/ with the test hooks
(-DBRAINO_TEST_HOOKS=ON):

    python3 tools/quiz_fit_test.py build/walk/braino
    python3 tools/quiz_fit_test.py build/walk/braino --games fractions --every-level --shots out/

Hindi, whose letters are the tallest, has every game at every one of LEVELS.
The other languages share them out, a level a game each, so that a run is
minutes: a fault of one of those at a level it does not get here is found with
--every-level. It plays lying down, on one size of panel (--panel for others).

It does not see: words drawn over something (a line that runs onto a button
drawn before it), words cut short or past the panel's edge, a level other than
those four, or a question that did not come up in PRESSES presses.
"""

import argparse
import os
import re
import shutil
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from about_fit_test import LANGUAGES, Program

ROOT = Path(__file__).resolve().parent.parent
LEVELS = (1, 3, 5, 9)      # a game with fewer opens at its highest
PRESSES = 3
AT_ONCE = 3               # programs; this runs beside others in CI
SLACK = 2                  # panel rows, under one of the canvas (3.2 here)

def spanish_marks():
    """The Spanish words with a mark on a letter, without it, as the log says
    them. Spanish draws "manana", paints the top of the letter and draws the
    mark there itself (drawWord()), so what the log says of these is right."""
    course = (ROOT / "src/games/SpanishCourse.h").read_text(encoding="utf-8")
    plain = str.maketrans("áéíóúñü", "aeiounu")
    return {word.translate(plain) for word in re.findall(r'\{\d+, "([^"]*[áéíóúñü][^"]*)"', course)}


# The only words that may have more than SLACK painted over them, by game: the
# words, and how many of their rows. Said of any other words of that game, or
# of more rows of these, it is a fault.
MARKED = spanish_marks()
MARK_ROWS = 6


def allowed(game, text):
    """How many rows of `text` may be painted over, in `game`."""
    if game == "spanish" and text.split(" = ")[0] in MARKED:
        return MARK_ROWS
    return SLACK


UNDER = re.compile(r'^\[fit\] under font=\d+ by=(\d+) "([^"]*)"')


def shared(games):
    """What is played: for each run of the program, its language and the games
    at each level. Hindi at every level, in two halves; the others a level a
    game, moved on by one from language to language and game to game."""
    runs = [("Hindi", [(level, games) for level in half]) for half in (LEVELS[:2], LEVELS[2:])]
    for n, language in enumerate(name for name in LANGUAGES if name != "Hindi"):
        runs.append((language, [(level, [game for i, game in enumerate(games) if (i + n) % len(LEVELS) == at])
                                for at, level in enumerate(LEVELS)]))
    return runs


def courses():
    """The ids of the games that hold a Course::Ladder, from their listings."""
    listings = (ROOT / "src/catalog/GameListings.cpp").read_text(encoding="utf-8")
    ids = []
    for name, body in re.findall(r"/\* \d+: (\w+) \*/(.*?)(?=/\* \d+: \w+ \*/|\Z)", listings, re.S):
        header = ROOT / "src/games" / (name + ".h")
        if header.exists() and "Course::Ladder" in header.read_text(encoding="utf-8"):
            ids.append(re.search(r'AppMetadata[^"]*"([a-z0-9]+)"', body).group(1))
    return ids


# Games that show a question happening before its answers are up, and how many
# controls there are once they are.
ANSWERS = {"shapearith": 4}


def press(program, step, least):
    """Tap one of the last four controls on the screen, each in its turn: in
    a quiz those are its answers, and once one is given any press goes on."""
    end = time.time() + 12
    while True:
        line = program.send("@stops", "[host] @stops")
        stops = [s.split(",") for s in line.split()[3:] if s.endswith(",s")]
        if len(stops) >= least:
            break
        if time.time() > end:
            return 0
        time.sleep(0.3)
    program.settle()
    x0, y0, x1, y1 = (int(n) for n in stops[-1 - step % min(4, len(stops))][:4])
    program.send(f"@tap {(x0 + x1) // 2} {(y0 + y1) // 2} 80", "[host] @tap")
    time.sleep(0.2)
    program.settle()
    return 1


def play(binary, panel, language, rounds, shots):
    data = tempfile.mkdtemp(prefix="quiz-fit-")
    program = Program(binary, panel, data, "tablet", BRAINO_TEXT="", BRAINO_TYPE_ZOOM="tablet",
                      BRAINO_WIFI_IFACE="no-radio")
    width, height = (int(n) for n in panel.split("x"))
    found = []
    try:
        program.send("get sound", 'key="sound"', 120)
        for command in ("unlock 0000", "set setup done", "unlock 0000", "set language " + language):
            program.send(command, "ok")
        pressed = dict.fromkeys((game for _, games in rounds for game in games), 0)
        last = ""
        # Every game at one level, then at the next: a game that was left is
        # kept, and asked about, only until another is opened.
        for level, games in rounds:
            for game in games:
                if game == last:
                    program.send("@open maze", "[host] @open")
                    program.settle()
                last = game
                program.send("unlock 0000", "ok unlocked")
                program.send(f"level {game} {level}", "ok ")
                line = program.send(f"@open {game}", "[host] @open")
                if "ok" not in line:
                    raise RuntimeError(f"{game} did not open: {line.strip()}")
                mark = len(program.lines)       # what is said from here is this game's
                program.settle()
                program.send(f"@tap {width // 2} {height // 2} 80", "[host] @tap")   # past its opening card
                time.sleep(0.2)
                program.settle()
                for step in range(PRESSES + 1):
                    if step:
                        pressed[game] += press(program, step, ANSWERS.get(game, 1))
                    if shots:
                        name = f"{game}-{level:02d}-{language}-{step}"
                        program.send(f"@shot {name}", "[host] @shot")
                        shutil.move(os.path.join(data, name + ".bmp"), os.path.join(shots, name + ".bmp"))
                for text in program.lines[mark:]:
                    m = UNDER.match(text)
                    if m and int(m.group(1)) > allowed(game, m.group(2)):
                        found.append(f"{language} {game} level {level}: {text.strip()}")
        for game in pressed:
            if not pressed[game]:
                found.append(f"{language} {game}: nothing on it could be pressed, so nothing was tested")
        if program.proc.poll() is not None:
            raise RuntimeError(f"braino stopped in {language}")
    finally:
        program.stop()
        shutil.rmtree(data, ignore_errors=True)
    print(f"{language}: {len(pressed)} games at levels {', '.join(str(n) for n, _ in rounds)}, {len(found)} lines covered", flush=True)
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("binary", help="the PC build's braino")
    parser.add_argument("--panel", default="1024x768")
    parser.add_argument("--every-level", action="store_true", help="every language at every level")
    parser.add_argument("--games", help="these ids alone; otherwise every game that keeps a level")
    parser.add_argument("--shots", help="keep a picture after every press here")
    args = parser.parse_args()
    if args.shots:
        os.makedirs(args.shots, exist_ok=True)
    games = courses()
    if args.games:
        wanted = args.games.split(",")
        for game in wanted:
            if game not in games:
                print(f"{game}: keeps no level, so it is not played here")
        games = [game for game in games if game in wanted]
        if not games:
            return 0
    print(f"{len(games)} games: {' '.join(games)}", flush=True)
    plan = [(language, [(level, games) for level in LEVELS]) for language in LANGUAGES] \
        if args.every_level else shared(games)
    with ThreadPoolExecutor(AT_ONCE) as pool:
        runs = [pool.submit(play, args.binary, args.panel, language, rounds, args.shots)
                for language, rounds in plan]
        failed = [line for run in runs for line in run.result()]
    for line in failed:
        print("  " + line)
    if failed:
        print(f"FAIL: {len(failed)} lines of words with something drawn over them")
        return 1
    print("ok: nothing is drawn over a line of words in any quiz")
    return 0


if __name__ == "__main__":
    sys.exit(main())
