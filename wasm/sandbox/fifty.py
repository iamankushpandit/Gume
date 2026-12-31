#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""One card game opened and closed fifty times.

    python3 wasm/sandbox/fifty.py <braino built with -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON> <work folder> <apps/a game>

The game is one a release ships, as the release packs it. It fails unless

  * it opens every time, draws, and closes, and the console answers;
  * its first picture below the top bar is the same the last time as the first;
  * the program holds about as much memory after the last time as after the
    tenth (Linux: what the kernel says it holds). Only a large loss shows
    here, because the sanitizers' own lists grow with every opening; a small
    one is for their search as the program leaves.

The console's own figure for free memory is a fixed number on a PC, so this
reads the program's. Whether a board gets its memory back is
wasm/stuck/on_chip.py's, in the emulator, and tools/board_regression.py's, on
a real one.
"""

import os
import shutil
import sys

import check

TIMES = 50
SETTLED = 10           # caches and the like are filled by then
GROWN_KB = 12 * 1024   # measured with nothing lost: 4.3 MB, and less each time


def holds_kb(pid):
    """What the program holds, in KB, or None where nobody says."""
    try:
        with open("/proc/%d/status" % pid, encoding="ascii") as f:
            for line in f:
                if line.startswith("RssAnon:"):
                    return int(line.split()[1])
    except OSError:
        pass
    return None


def below_the_bar(shot):
    """The picture without the top bar, which has the time in it."""
    _, high, rows = check.pixels(shot)
    return rows[high // 6:]


def open_and_close(c, gid, shot=None):
    """What went wrong with one opening, or None."""
    mark = c.mark()
    said = c.ask("wasm " + gid, 30)
    if not said or not said.startswith("ok running"):
        return "did not open: %s" % said
    c.turn()                           # a frame of the game has been drawn
    if shot:
        c.host("@shot " + shot)
    said = c.ask("wasm stop", 30)
    if not said or not said.startswith("ok"):
        return "did not close: %s" % said
    wrong = c.said("[wasm] error", mark) + c.said("going home", mark)
    return "ended by itself: %s" % wrong[0] if wrong else None


def main():
    if len(sys.argv) != 4:
        sys.stderr.write(__doc__)
        return 2
    program, work, game = (os.path.abspath(a) for a in sys.argv[1:])
    gid = os.path.basename(game)
    shutil.rmtree(work, ignore_errors=True)
    shutil.copytree(game, os.path.join(work, "apps", gid))
    check.seed(work, ["Admin", "Tester"], 1, {1: [gid]},
               check.approved(os.path.join(work, "apps"), [gid]))
    problems = []
    # The sanitizer keeps what was given back, to catch a late use of it. With
    # its usual 256 MB of that, a program that loses nothing grows as well.
    c = check.Console(program, work, ASAN_OPTIONS="quarantine_size_mb=1")
    if not (c.ask("unlock 0000", 90) or "").startswith("ok"):
        problems.append("the console did not start")
    c.host("@open fifty-none")         # reads the apps folder; no such game
    c.turn()
    held = {}
    for n in range(1, TIMES + 1):
        if problems:
            break
        c.ask("unlock 0000")
        wrong = open_and_close(c, gid, "first" if n == 1 else "last" if n == TIMES else None)
        if wrong:
            problems.append("time %d: %s %s" % (n, gid, wrong))
        held[n] = holds_kb(c.proc.pid)
    if not problems:
        shots = [os.path.join(work, name + ".bmp") for name in ("first", "last")]
        if not all(os.path.isfile(s) for s in shots):
            problems.append("no picture was taken")
        elif below_the_bar(shots[0]) != below_the_bar(shots[1]):
            problems.append("its first picture is another the last time (first.bmp, last.bmp)")
        if held[TIMES] is None:
            print("not measured here: what the program holds (only Linux says)")
        else:
            grown = held[TIMES] - held[SETTLED]
            print("the program holds %d KB after %d times and %d KB after %d"
                  % (held[SETTLED], SETTLED, held[TIMES], TIMES))
            if grown > GROWN_KB:
                problems.append("it holds %d KB more after %d times than after %d" % (grown, TIMES, SETTLED))
    problems += c.quit(os.path.join(work, "log.txt"))
    if c.said("LeakSanitizer", 0):
        problems.append("memory is lost: %s" % c.said("SUMMARY", 0))
    for p in problems:
        print("PROBLEM:", p)
    print("%s opened %d times, %d problems; log and pictures in %s" % (gid, len(held), len(problems), work))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
