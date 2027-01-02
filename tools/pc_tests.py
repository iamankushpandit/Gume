# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Run every test of the PC build with the sanitizers, several at once.

    python3 tools/pc_tests.py build/walk/braino                      # the desktop program
    python3 tools/pc_tests.py build/walk/braino --apps out/apps      # built with card games on
    python3 tools/pc_tests.py --list

walk.yml calls it, twice: once for each of the two builds. The two took 77 and
69 minutes one test after another, and nearly all of that is waiting -- for a
splash, a saver, a key held as long as a finger holds it -- so side by side on
one computer they take a fraction of it, on no more runners than before.

TESTS is the list, and the only one. Each test starts consoles of its own, in
folders of its own and on ports of its own, and nothing here waits a fixed
time for a program to catch up (tools/walk_test.py), so a busy computer makes
a test slower, not wrong. Every test runs whatever the others did. What each
prints comes out as it is said, under the test's name; the end says how long
each took and repeats the last lines of those that failed.

check_release_gate.py holds the list to every test a release rests on, and to
every section of the walk and every scenario of the phones (problems()).
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PLAIN, CARDS = "plain", "cards"
AT_ONCE = 4                 # a runner of GitHub's has four processors
LONGEST = 60 * 60           # seconds; no test takes a quarter of it
WALK = "tools/walk_test.py"
# With a motion sensor, so the header's rotation lock is walked too.
POSE, APPS = " --pose landscape", " --apps {apps}"
PHONES = "tools/phone_guard_test.py"


def only(*names):
    return "{braino} " + " ".join("--only " + name for name in names)


# (name, build, minutes it takes by itself, script, what it is given). The
# longest start first.
# {braino} is the program, {apps} the folder of card games, {out} a folder of
# the test's own.
TESTS = [test for build, extra in ((PLAIN, POSE), (CARDS, APPS)) for test in (
    # Every screen, with a remote's keys, as Guest, a player and the
    # administrator; the sections are walk_test.SECTIONS.
    ("guest", build, 10, WALK, only("setup", "guest") + extra),
    ("admin-games", build, 11, WALK, only("admin-games") + extra),
    ("player-games", build, 11, WALK, only("player-games") + extra),
    ("admin", build, 12, WALK, only("admin") + extra),
    ("splash", build, 9, WALK, only("splash") + extra),
    ("small", build, 7, WALK, only("small") + extra),
    ("party", build, 6, WALK, only("party") + extra),
)] + [
    # The consoles that are not like this PC: the Raspberry Pi, whose only
    # screen is a television, and, with card games on, the Meta Portal+,
    # which takes no cards; and one with no profile to compare them with
    # (issue 96).
    ("consoles", PLAIN, 4, "tools/walk_consoles_test.py", "{braino}"),
    ("consoles", CARDS, 8, "tools/walk_consoles_test.py", "{braino}" + APPS),
    # Every variable a test sets, set on this test build: each must do its
    # job, or the same check on ci.yml's product build would pass because it
    # looks for the wrong thing (issue 69).
    ("switches", PLAIN, 1, "tools/test_switches_test.py", "{braino} --expect honoured"),
    # A Braino that dies on a Raspberry Pi card fails the card's tests: this
    # program, started again by a stand-in for the card's init as it is there.
    ("pi-crash", PLAIN, 1, "tools/pi_crash_test.py", "{braino}"),
    # What a phone may do (issue 72): one that never typed the television's
    # code changes nothing outside a game, and three wrong PINs from phones
    # start a wait nothing a phone sends gets round. How one gets there (issue
    # 82), what a room playing does to the idle time (issue 83), and that what
    # a phone sends arrives whole on a slow console (issue 85). The phones'
    # code is the same with card games on, so it runs once.
    ("phones-code", PLAIN, 8, PHONES, only("unpaired", "three", "batch", "early", "gate", "queued", "late")),
    ("phones-slow", PLAIN, 8, PHONES, only("slow", "codes", "seat", "gone", "editing")),
    # The console's network taken from the phones on it: it asks first, and
    # they are told (issue 413).
    ("phones-asked", PLAIN, 3, PHONES, only("asked")),
    ("phones-idle", PLAIN, 9, PHONES, only("card", "moved", "forgotten", "session", "dark")),
    # Progress is the administrator's alone (issue 329): every way in as a
    # player, and every word a phone, the cable and the log are given.
    ("progress", PLAIN, 3, PHONES, only("progress")),
    # About in every language at the 2.8-inch and the 4-inch board's sizes,
    # with the boards' fonts (issue 58). In the card build alone: it has the
    # page about games from a card, and every other page is the same in both.
    ("about", CARDS, 4, "tools/about_fit_test.py", "{braino}"),
    # Every quiz that keeps a level, with a tablet's text in every language:
    # nothing is drawn over a line of words (issue 436).
    ("quiz-fit", CARDS, 3, "tools/quiz_fit_test.py", "{braino}"),
    # Games that try to reach past their own area and their own folder: the
    # promise that a card game's data comes and goes with its card is proved
    # here (docs/TESTS.md), and so is who may open one.
    ("sandbox", CARDS, 3, "wasm/sandbox/check.py", "{braino} {out}"),
    # One game in two folders, as two cards that both hold it (issue 81).
    ("two-folders", CARDS, 1, "wasm/sandbox/two_folders.py", "{braino} {out}"),
    # A game's screen after the lock and the saver, and a card that takes four
    # seconds over a save, which must not end the game (issue 107).
    ("wake", CARDS, 2, "wasm/sandbox/wake.py", "{braino} {out} {apps}/tapsquare"),
    # The card game a release ships, opened and closed fifty times: the same
    # picture, no memory kept, nothing lost as the program leaves.
    ("fifty", CARDS, 1, "wasm/sandbox/fifty.py", "{braino} {out} {apps}/tapsquare"),
    # A game that does all it may, left every way there is: nothing of it is in
    # the next game's memory, on the air or in the console (issue 441).
    ("room", CARDS, 3, "wasm/sandbox/room.py", "{braino} {out}"),
    # Games that try to keep the console. Each must be stopped at three
    # seconds and the console go home and still answer. This is the one test
    # that wasm3 was really patched (tools/wasm3_patch.py).
    ("stuck", CARDS, 1, "wasm/stuck/check.py", "{braino} {out}"),
    # Whether a card game's signature holds, asked of the console's own code
    # and its own Mbed TLS: every way of spoiling a signed listing.
    ("signatures", CARDS, 1, "tools/check_card_sign.py", "--against {braino_dir}/sign_check"),
    # A game that runs out of memory at any point of loading: the PC build has
    # memory for every game, so wasm3 is built again with one that can fail.
    ("no-memory", CARDS, 1, "wasm/stuck/no_memory.py", "{braino} {out}"),
]

# What runs in their place when a change is to some games and nothing else
# (tools/choose_tests.py): those games, opened as Guest and as the
# administrator and started from their splash, and the screens every game
# shares. {games} is their ids.
GAME_TESTS = [test for build, extra in ((PLAIN, POSE), (CARDS, APPS)) for test in (
    ("games", build, 5, WALK, only("setup", "guest", "admin-games") + " --games {games}" + extra),
    ("splash", build, 1, WALK, only("splash") + " --games {games}" + extra),
    ("small", build, 7, WALK, only("small") + extra),
)] + [
    ("quiz-fit", CARDS, 2, "tools/quiz_fit_test.py", "{braino} --games {games}"),
]

# The tests beside those that play one game: what is left out when that game
# changed would be a test of it. check_choose_tests.py finds the games each
# test names and fails when one is missing here.
ALSO = {
    # Practice, by a player and by Guest, who must leave nothing behind; and
    # the sums Progress counts, and the game it suggests to a player stuck at
    # Fractions.
    "math": ("admin", "progress"),
    "fractions": ("progress",),
    "percent": ("progress",),
    # The quiz a room plays on its phones.
    "space": ("phones-code", "phones-slow", "phones-idle"),
    # What the Anbernic RG40XX V does not play, on the start with its profile;
    # and the hand a player said once, kept for both tracing games.
    "trace": ("consoles", "player-games"),
    "cursive": ("consoles", "player-games"),
    "crossword": ("consoles",),
    # Up while a card is changed, since nobody looks at the card from a game.
    "maze": ("sandbox",),
}


def for_games(games):
    """The tests of a change to these games and nothing else."""
    also = {name for game in games for name in ALSO.get(game, ())}
    return GAME_TESTS + [test for test in TESTS if test[0] in also]


def problems():
    """What this list leaves out: a section of the walk, or a scenario of the
    phones, that no test of a build runs. For check_release_gate.py."""
    import phone_guard_test
    import walk_test
    out = []
    for build, script, names in ((PLAIN, WALK, walk_test.SECTIONS), (CARDS, WALK, walk_test.SECTIONS),
                                 (PLAIN, PHONES, phone_guard_test.SCENARIOS)):
        run = [name for _, of, _, ran, given in TESTS if of == build and ran == script
               for name in re.findall(r"--only (\S+)", given)]
        for name in names:
            if run.count(name) != 1:
                out.append("%s runs %r %d times in the %s build, not once"
                           % (script, name, run.count(name), build))
    return out


class Test:
    def __init__(self, name, command):
        self.name, self.command = name, command
        self.lines, self.code, self.seconds = [], None, 0.0

    def run(self, say):
        began = time.monotonic()
        # -u, so that a line is seen when it is said.
        process = subprocess.Popen([sys.executable, "-u"] + self.command, cwd=ROOT, stdin=subprocess.DEVNULL,
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        stopper = threading.Timer(LONGEST, process.kill)
        stopper.start()
        for line in process.stdout:
            line = line.decode("utf-8", "replace").rstrip()
            self.lines.append(line)
            say("%-12s | %s" % (self.name, line))
        self.code = process.wait()
        stopper.cancel()
        self.seconds = time.monotonic() - began
        say("%-12s | %s after %.0f s" % (self.name, "passed" if self.code == 0 else
                                         "FAILED (exit status %d)" % self.code, self.seconds))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("binary", nargs="?", help="the PC build, configured with -DBRAINO_TEST_HOOKS=ON")
    parser.add_argument("--apps", help="a folder of card games: the build has card games on")
    parser.add_argument("--at-once", type=int, default=AT_ONCE)
    parser.add_argument("--games", help="only the tests of these games, by their ids and commas (GAME_TESTS, ALSO)")
    parser.add_argument("--repeat", type=int, default=1, metavar="N",
                        help="run each test N times, and list those that did not pass every time")
    parser.add_argument("--test", action="append", metavar="NAME", help="one test; may be given again")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    tests_of = for_games(args.games.split(",")) if args.games else TESTS
    if args.list:
        for name, build, minutes, script, given in tests_of:
            print("%-6s %-12s %3d min  %s %s" % (build, name, minutes, script, given))
        return 0
    if not args.binary:
        parser.error("name the program to test")
    build = CARDS if args.apps else PLAIN
    wanted = [test for test in tests_of if test[1] == build and (not args.test or test[0] in args.test)]
    missing = set(args.test or ()) - {test[0] for test in wanted}
    if missing:
        parser.error("the %s build has no test called %s" % (build, ", ".join(sorted(missing))))

    began, lock = time.monotonic(), threading.Lock()

    def say(line):
        with lock:
            print(line, flush=True)

    with tempfile.TemporaryDirectory(prefix="braino-tests-") as out:
        tests = [Test(name, [script] + [word.format(braino=os.path.abspath(args.binary), braino_dir=os.path.dirname(os.path.abspath(args.binary)), games=args.games,
                                                    out=os.path.join(out, name + str(turn)),
                                                    apps=os.path.abspath(args.apps or "")) for word in given.split()])
                 for turn in range(args.repeat)
                 for name, _, _, script, given in sorted(wanted, key=lambda test: -test[2])]
        waiting = list(tests)

        def work():
            while True:
                with lock:
                    if not waiting:
                        return
                    test = waiting.pop(0)
                say("%-12s | starts: %s" % (test.name, " ".join(test.command)))
                test.run(say)

        workers = [threading.Thread(target=work) for _ in range(args.at_once)]
        for worker in workers:
            worker.start()
        for worker in workers:
            worker.join()

    failed = [test for test in tests if test.code != 0]
    for test in failed:
        print("\n== %s FAILED; its last lines:" % test.name)
        print("\n".join("    " + line for line in test.lines[-60:]))
    print("\n%d tests of the %s build in %.0f minutes, %d at once:"
          % (len(tests), build, (time.monotonic() - began) / 60, args.at_once))
    for test in tests:
        print("  %-12s %6.0f s  %s" % (test.name, test.seconds, "passed" if test.code == 0 else "FAILED"))
    if args.repeat > 1:
        print("\nOf %d times each:" % args.repeat)
        for name in dict.fromkeys(test.name for test in tests):
            passed = sum(test.code == 0 for test in tests if test.name == name)
            print("  %-12s passed %d%s" % (name, passed, "" if passed == args.repeat else "  <-- not every time"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
