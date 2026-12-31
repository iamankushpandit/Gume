#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Turn every About page in every language and fail on text drawn where it
should not be.

About is the one screen most owners read, and a translation is longer than
its English: Hindi stands taller than its cell as well. Twice a page ran its
last line onto Prev and Next, under the panel's outline, or so close to the
line above that the ground of one took the feet off the other, and every
picture of the English looked right. This starts the PC build with the
board's own fonts (BRAINO_TEXT=board), at the 2.8-inch board's 320x240 and
the 4-inch board's 480x320, switches it to each language, opens About and
presses Next to the last screen. The program logs every text that does not
fit where it is drawn (BRAINO_FIT_LOG=1, host/src/HostFit.h), and this fails
on any of these kinds:

  edge     past the panel or the viewport
  box      wider than its button
  over     drawn over other words
  under    a button, or the next line's ground, drawn over part of it
  outline  across the panel's outline

`cut` and `short` -- a text shortened to fit, with or without a mark -- fail
when what was shortened is words: a game's sentence beside its name, or any
other line of words, is drawn on two lines or said in fewer words, never cut
(issue 199: on a 320 panel "Timed runs, or Practice with n." was what was left
of a sentence). A text with no space in it -- a commit, an address, a
network's code -- is fitted on purpose, and is listed without failing.

Consoles do not all show the same About, so it is turned three times over:

  linux    as a Linux console with phones: the phones page, the card page,
           and the password page as it reads where the password is sealed
  board    as an ESP32 board (BRAINO_ANSWER_AS=board, a test build's): no
           phones page, the card page with the board's words about Wi-Fi,
           the password page as it reads for plain flash
  tablet   as the Meta Portal+ (its console profile, `cards = none`): no
           card page and no phones page, and the password page as it reads
           where there is no key

The program says each page counter it draws, so this knows it has reached the
last screen, and that a console without a page counts one page fewer.

Run it in Linux or WSL after building host/ with games from a card and the
test hooks (-DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON), the only build that
reads the variables this sets (host/src/HostTestEnv.h):

    python3 tools/about_fit_test.py build/walk/braino
    python3 tools/about_fit_test.py build/walk/braino --languages Hindi --shots out/
"""

import argparse
import os
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time

LANGUAGES = ["English", "Spanish", "French", "Hindi", "Russian", "Portuguese"]
PANELS = ["320x240", "480x320"]
FAILING = {"edge", "box", "over", "under", "outline"}
MAX_SCREENS = 60   # About's pages, each on up to eight screens, are far fewer
PORTAL = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                      "host", "android", "consoles", "meta-portal-plus.conf")
# Which console it answers as (above), and what the program is started with.
CONSOLES = {
    "linux": {"BRAINO_PHONES": "1", "BRAINO_PHONE_CODE": "5307"},
    "board": {"BRAINO_PHONES": "0", "BRAINO_ANSWER_AS": "board"},
    "tablet": {"BRAINO_PHONES": "0", "BRAINO_ANSWER_AS": "keyless",
               "BRAINO_CONSOLE_PROFILE": PORTAL},
}
COUNTER = re.compile(r"^\[fit\] counter (\d+)/(\d+)")


class Program:
    """One run of braino, its standard input a console and the host's `@`
    commands, its output read on a thread."""

    def __init__(self, binary, panel, data, console, **more):
        env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                   BRAINO_DATA_DIR=data, BRAINO_PANEL=panel, BRAINO_TEXT="board",
                   BRAINO_FIT_LOG="1", BRAINO_HOST_COMMANDS="1", BRAINO_SEED="7",
                   ASAN_OPTIONS=env.get("ASAN_OPTIONS", "detect_leaks=0"))
        env.update(CONSOLES[console])
        env.update(more)
        self.proc = subprocess.Popen([binary], env=env, stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                     text=True, errors="replace")
        self.lines = []
        self.queue = queue.Queue()
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in self.proc.stdout:
            self.lines.append(line)
            self.queue.put(line)

    def send(self, command, want, limit=40.0):
        self.proc.stdin.write(command + "\n")
        self.proc.stdin.flush()
        end = time.time() + limit
        while time.time() < end:
            try:
                line = self.queue.get(timeout=0.5)
            except queue.Empty:
                if self.proc.poll() is not None:
                    break
                continue
            if want in line:
                return line
        tail = "".join(self.lines[-20:])
        raise RuntimeError(f"no {want!r} after {command!r}; the program said:\n{tail}")

    def settle(self):
        """Two console replies: the frames between them have been drawn."""
        self.send("get sound", 'key="sound"')
        self.send("get sound", 'key="sound"')

    def stop(self):
        try:
            self.send("@quit", "@quit", 5)
        except Exception:
            pass
        self.proc.kill()
        self.proc.wait()


def counter(lines):
    """The last page counter in these lines, (screen, screens), or None."""
    for line in reversed(lines):
        m = COUNTER.match(line)
        if m:
            return int(m.group(1)), int(m.group(2))
    return None


def walk(binary, panel, language, console, shots):
    """Every screen of About in one language at one size on one console:
    returns the [fit] lines logged while it was up, the last screen reached
    and how many the counter says there are."""
    width, height = (int(n) for n in panel.split("x"))
    data = tempfile.mkdtemp(prefix="about-fit-")
    program = Program(binary, panel, data, console)
    found = []
    at = total = 0
    try:
        program.send("get sound", 'key="sound"', 120)
        for command in ("unlock 0000", "set language " + language, "lock"):
            program.send(command, "ok")
        mark = len(program.lines)
        program.send("@open about", "[host] @open")
        time.sleep(1.0)
        program.settle()
        now = counter(program.lines[mark:])
        if now is None:
            raise RuntimeError(f"About drew no page counter in {language} at {panel}")
        at, total = now
        while at <= MAX_SCREENS:
            name = f"{console}-{panel}-{language}-{at:02d}"
            program.send(f"@shot {name}", "[host] @shot")
            for line in program.lines[mark:]:
                if line.startswith("[fit]") and not COUNTER.match(line):
                    found.append(f"{name} {line.rstrip()}")
            mark = len(program.lines)
            if shots:
                shutil.copy(os.path.join(data, name + ".bmp"), shots)
            if at >= total:
                break
            # Next is the right-hand pager button, h-34 to h-6 at UI scale 1.
            # A press that did not land is made again: the counter says so,
            # where a picture that did not change once passed for the end.
            for _ in range(4):
                program.send(f"@tap {width - 58} {height - 20} 150", "[host] @tap")
                time.sleep(0.3)
                program.settle()
                now = counter(program.lines[mark:])
                if now is not None and now[0] != at:
                    break
            else:
                break
            at, total = now
        if program.proc.poll() is not None:
            raise RuntimeError(f"braino stopped in {language} at {panel}")
    finally:
        program.stop()
        shutil.rmtree(data, ignore_errors=True)
    return found, at, total


def kind(line):
    words = line.split()
    return words[2] if len(words) > 2 and words[1] == "[fit]" else ""


SHORTENED = ("cut", "short")
WHAT = re.compile(r'\[fit\] \w+ font=\d+ by=-?\d+ "([^"]*)"')


def cut_words(line):
    """A line of words shortened to fit: issue 199. A text with no space in
    it is a commit, an address or a code, which is fitted on purpose."""
    if kind(line) not in SHORTENED:
        return False
    m = WHAT.search(line)
    return bool(m) and " " in m.group(1).strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("binary", help="the PC build's braino")
    parser.add_argument("--panels", default=",".join(PANELS))
    parser.add_argument("--languages", default=",".join(LANGUAGES))
    parser.add_argument("--consoles", default=",".join(CONSOLES))
    parser.add_argument("--shots", help="keep a picture of every screen here")
    args = parser.parse_args()
    if args.shots:
        os.makedirs(args.shots, exist_ok=True)

    failed = []
    totals = {}
    for console in args.consoles.split(","):
        for panel in args.panels.split(","):
            for language in args.languages.split(","):
                found, at, total = walk(args.binary, panel, language, console, args.shots)
                totals[console, panel, language] = total
                bad = [line for line in found if kind(line) in FAILING or cut_words(line)]
                cut = sum(1 for line in bad if cut_words(line))
                noted = len(found) - len(bad)
                print(f"{console} {panel} {language}: {at} of {total} screens, "
                      f"{len(bad) - cut} misplaced, {cut} sentences cut, "
                      f"{noted} fitted on purpose", flush=True)
                for line in bad:
                    print("  " + line)
                failed += bad
                # A run that stopped early looked at nothing after it.
                if at != total:
                    print(f"  Next stopped turning the page at {at} of {total}")
                    failed.append(f"{console} {panel} {language}: {at} of {total}")
    # Fewer pages where there is nothing to say: no phones page on a board,
    # and no card page either on a tablet that takes no cards. Compared at
    # one size in English, where each of those pages is one screen and the
    # password page is one whichever words it has.
    many = {c: totals.get((c, "480x320", "English")) for c in CONSOLES}
    if None not in many.values():
        want = {"linux": many["linux"], "board": many["linux"] - 1, "tablet": many["linux"] - 2}
        if many != want:
            print(f"  About's screens in English at 480x320 are {many}, not {want}: is a page shown "
                  "where it is not true, or was this built without games from a card or the test hooks?")
            failed.append("page counts")
    if failed:
        print(f"FAIL: {len(failed)} problems: texts drawn where they should not be, sentences cut, "
              "or pages not turned")
        return 1
    print("ok: no About text on a control, under an outline or over other words, and no sentence cut")
    return 0


if __name__ == "__main__":
    sys.exit(main())
