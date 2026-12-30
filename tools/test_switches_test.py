#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A console ignores the variables a test sets; a test build honours them.

The variables drive the program or make it say what it shows, and two of them
log the words on the screen, players' names among them (issue 69). They are
read in a build configured with -DBRAINO_TEST_HOOKS=ON and in no other
(host/src/HostTestEnv.h). check_privacy.py holds the source to that; this sets
them all on a built program and looks at what it does:

  BRAINO_HOST_COMMANDS  is `@stops` the host's command, or the console's
                        unknown one
  BRAINO_TAPS           is the Mute key pressed: `get sound`. Back goes first,
                        because BRAINO_PHONES=listen opens the join card, which
                        takes every press until it is closed
  BRAINO_SHOTS          is a picture saved
  BRAINO_WALK_LOG       are there [walk] lines
  BRAINO_FIT_LOG        are there [fit] lines, for a notice too long to fit
  BRAINO_PHONES         does the phones' page listen from start-up
  BRAINO_BLE_LOOPBACK   is the folder made once the beacon is on
  BRAINO_HEAR           does a stand-in say whether Android lets it listen
  BRAINO_FAKE_SUSPEND   is Deep sleep offered on a computer

Run it in Linux or WSL, on the product build and on the test build:

    python3 tools/test_switches_test.py build/host/braino --expect ignored
    python3 tools/test_switches_test.py build/walk/braino --expect honoured
"""

import argparse
import glob
import os
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time

PLAYER = "Zebedee"        # a name to look for in the log
EVENT_MS = 6000           # when the script's key and its picture are due
AFTER = 8.0               # and how long after that a build that heeds them is given
SLOWEST = 90.0            # a sanitizer build on a busy machine


class Program:
    def __init__(self, binary, folder):
        self.data = os.path.join(folder, "data")
        self.radio = os.path.join(folder, "radio")
        self.hear = os.path.join(folder, "hear")
        os.mkdir(self.data)
        with open(self.hear, "w") as f:
            f.write("location")
        env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                   ASAN_OPTIONS=env.get("ASAN_OPTIONS", "detect_leaks=0"),
                   BRAINO_DATA_DIR=self.data, BRAINO_PANEL="320x240", BRAINO_TEXT="board",
                   BRAINO_PHONES_PORT="0",
                   BRAINO_HOST_COMMANDS="1", BRAINO_WALK_LOG="1", BRAINO_FIT_LOG="1",
                   BRAINO_TAPS="%d:back;%d:mute" % (EVENT_MS - 1500, EVENT_MS), BRAINO_SHOTS=str(EVENT_MS),
                   BRAINO_PHONES="listen", BRAINO_BLE_LOOPBACK=self.radio,
                   BRAINO_FAKE_SUSPEND="1", BRAINO_HEAR=self.hear)
        self.started = time.monotonic()
        self.proc = subprocess.Popen([binary], env=env, stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                     text=True, errors="replace")
        self.lines = []
        self.replies = queue.Queue()
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in self.proc.stdout:
            line = line.rstrip("\r\n")
            self.lines.append(line)
            if line.startswith(("ok", "err ", "[host] @")):
                self.replies.put(line)
        self.replies.put(None)

    def ask(self, command):
        """The one line that answers `command`."""
        self.proc.stdin.write(command + "\n")
        self.proc.stdin.flush()
        try:
            reply = self.replies.get(timeout=SLOWEST)
        except queue.Empty:
            reply = None
        if reply is None:
            raise RuntimeError("no answer to `%s`; the last lines were:\n%s"
                               % (command, "\n".join(self.lines[-20:])))
        print("  %-34s %s" % (command[:34], reply[:100]), flush=True)
        return reply

    def said(self, text):
        return any(text in line for line in self.lines)

    def stop(self):
        self.proc.kill()
        self.proc.wait()


def look(program):
    """{variable: whether the program did what it asks for}."""
    did = {}
    program.ask("identify")
    did["BRAINO_HOST_COMMANDS"] = program.ask("@stops").startswith("[host] @")
    if not program.ask("unlock 0000").startswith("ok"):
        raise RuntimeError("the console refused `unlock 0000`")
    if not program.ask("profile-add " + PLAYER).startswith("ok"):
        raise RuntimeError("the console refused a new player")
    did["BRAINO_FAKE_SUSPEND"] = program.ask("set deep_sleep on").startswith("ok")
    program.ask("set beacon on")
    program.ask("set nearby on")
    # One word: a notice breaks at a space, and its two lines hold all the
    # words the cable can send. A word without one has a single line and is cut.
    program.ask('notice "%s"' % (PLAYER + "-" * 90))

    # A new console's sound is on. It is not set here: on a slow machine that
    # would come after the key and undo it.
    def key_pressed():
        reply = program.ask("get sound")
        value = re.search(r'\bvalue="(on|off)"', reply)
        if not value:
            raise RuntimeError("`get sound` answered: " + reply)
        return value.group(1) == "off"

    def picture():
        return bool(glob.glob(os.path.join(program.data, "shot-*.bmp")))

    # A build that heeds them is asked until it has; one that ignores them is
    # given the same time, counted from when they were due.
    due = program.started + EVENT_MS / 1000.0 + AFTER
    end = program.started + SLOWEST
    while time.monotonic() < end:
        time.sleep(1.0)
        did["BRAINO_TAPS"] = key_pressed()
        did["BRAINO_SHOTS"] = picture()
        did["BRAINO_WALK_LOG"] = program.said("[walk]")
        did["BRAINO_FIT_LOG"] = program.said("[fit]")
        did["BRAINO_BLE_LOOPBACK"] = os.path.isdir(program.radio)
        did["BRAINO_HEAR"] = program.said("[hear] a stand-in for Android")
        did["BRAINO_PHONES"] = program.said("[phones] the page listens from start-up")
        if all(did.values()) or (time.monotonic() > due and not any(did.values())):
            break
    return did


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("binary", help="the PC build")
    ap.add_argument("--expect", choices=("ignored", "honoured"), required=True,
                    help="ignored for a product build, honoured for one with -DBRAINO_TEST_HOOKS=ON")
    args = ap.parse_args()
    want = args.expect == "honoured"

    folder = tempfile.mkdtemp(prefix="braino-switches-")
    program = Program(args.binary, folder)
    try:
        did = look(program)
    finally:
        program.stop()
        shutil.rmtree(folder, ignore_errors=True)

    wrong = 0
    for name in sorted(did):
        ok = did[name] == want
        wrong += not ok
        print("%s %-22s %s" % ("ok    " if ok else "FAILED", name, "honoured" if did[name] else "ignored"))
    if not want and program.said(PLAYER):
        lines = [line for line in program.lines if PLAYER in line]
        wrong += 1
        print("FAILED a player's name is in the log:\n  " + "\n  ".join(lines[:5]))
    print("test_switches_test: %d variables, expected %s, %d wrong" % (len(did), args.expect, wrong))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
