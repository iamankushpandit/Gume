#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""tools/board_regression.py calls a good board good and finds each fault.

    python tools/check_board_regression.py

The run needs boards, so nothing in CI can do it, and a run that calls every
board good would be worse than none. `Pretend` below stands in for a board: it
answers the console and says what the firmware logs, on a clock of its own.
A good one must come out clean with every setting as it was; and one that
loses memory, restarts, stays off its network, stays awake, takes no setting,
has no card or stops answering must each be named for what it is. What stands
beside the last version is tried too, and that nothing a console says of
itself, its network or its PIN gets into the log or the report.

The lines it waits for must be the firmware's own: each is looked for in the
source here, so a line put into other words fails this and not a board.
"""

import io
import os
import re
import sys
from types import SimpleNamespace

import board_regression as run

ROOT = run.ROOT
PIN = "4711"
TAG = "7E09"
ADDRESS = "192.168.44.55"
# (the words the run waits for, the file that says them)
SAID = (
    ("[display] sleep #", "src/hal/BoardPower.cpp"),
    ("[display] wake #", "src/hal/BoardPower.cpp"),
    ("[ble] advertising stopped", "src/hal/BleBeacon.cpp"),
    ("[ble] advertising %s as %s", "src/hal/BleBeacon.cpp"),
    ("[time] wifi up", "src/hal/BoardNetwork.cpp"),
    ("[wdt] up=%lus frames=%lu worst=%lums heap=%lu min=%lu", "src/hal/Watchdog.cpp"),
    ("[wdt] STALL", "src/hal/Watchdog.cpp"),
    ("heap %s: free=%u min=%u largest=%u", "src/wasm/WasmApp.cpp"),
    ('logHeap("before load")', "src/wasm/WasmApp.cpp"),
    ('logHeap("after unload")', "src/wasm/WasmApp.cpp"),
    ('ok apps=\\"%u\\"', "src/engine/AppRuntimeWasm.cpp"),
    ('ok running=\\"%s\\"', "src/engine/AppRuntimeWasm.cpp"),
    ("err hidden %s", "src/engine/AppRuntimeWasm.cpp"),
    ("err lockscreen %s", "src/engine/AppRuntimeWasm.cpp"),
)
# A line that has two forms while the change is on its way: one must be there.
EITHER = (
    (("[wifi] put away, heap %lu -> %lu", "src/hal/BoardNetwork.cpp"),
     ("wifi: station stopped for the app, heap %u -> %u", "src/wasm/WasmApp.cpp")),
    (("[wifi] station stopped", "src/hal/BoardNetwork.cpp"),
     ("[sleep] wifi station stopped", "src/hal/BoardNetwork.cpp")),
)


class Clock:
    def __init__(self):
        self.now = 1000.0

    def time(self):
        return self.now

    def sleep(self, seconds):
        self.now += seconds


class Pretend:
    """A board as the cable sees it. `fault` is what is wrong with it."""

    def __init__(self, fault=None):
        self.fault, self.clock = fault, Clock()
        self.out, self.later = [], []
        self.was = {"brightness": "80", "beacon": "off", "nearby": "off", "ntp": "on", "wakelock": "on",
                    "idle": "saver-then-sleep", "saver": "120", "theme": "dark"}
        self.is_ = dict(self.was)
        self.free, self.opened, self.open = 120000, 0, False
        self.asleep, self.touched, self.logged = False, self.clock.now, self.clock.now
        self.locked, self.dead, self.slept = True, False, 0.0
        self.offs = 0

    def say(self, line, after=0.0):
        self.later.append((self.clock.now + after, line))

    def tick(self):
        now = self.clock.now
        if self.dead:
            return
        if now - self.logged >= 30:
            self.logged = now
            self.out.append("[wdt] up=99s frames=9 worst=21ms heap=%d min=%d ctx='Launcher'"
                            % (self.free, self.free - 30000))
        if (not self.asleep and self.is_["idle"] == "sleep" and self.fault != "awake"
                and now - self.touched > float(self.is_["saver"])):
            self.asleep, self.slept = True, now
            self.out.append("[display] sleep #1 at 5ms")
            if self.fault != "no network":
                self.say("[wifi] station stopped", 300)
        self.out += [line for at, line in self.later if at <= now]
        self.later = [(at, line) for at, line in self.later if at > now]

    def readline(self):
        self.tick()
        return self.out.pop(0) if self.out else None

    def restart(self):
        self.later = []
        self.say("rst:0x1 (POWERON_RESET)", 0.2)
        self.say("[boot] board=E32R28T-1 rot=1", 0.4)
        self.open = False

    def write(self, text):
        words = text.split()
        if self.dead:
            return
        if words[0] == "unlock":
            self.locked = words[1] != PIN
            self.say("err pin wrong" if self.locked else 'ok unlocked="120"')
        elif words[0] == "lock":
            self.locked = True
            self.say('ok locked="1"')
        elif words[0] == "identify":
            self.say('ok v="1" device="R28T-9F3A2C71" board="E32R28T-1" version="5.17.0+e32r28t1" build="dev @ 1a2b3c4"')
        elif words[0] == "get":
            self.say('ok key="%s" value="%s" values="..."' % (words[1], self.is_[words[1]]))
        elif self.locked:
            self.say("err locked")
        elif words[0] == "set":
            self.set(*words[1:])
        elif words[0] == "wasm":
            self.wasm(words[1:])

    def set(self, key, value):
        self.say('ok %s="%s"' % (key, value))
        if self.fault == "deaf" and key == "brightness":
            return
        self.is_[key] = value
        if key == "saver":
            self.touched = self.clock.now
        if key == "beacon" and value == "off":
            self.is_["nearby"] = "off"
            self.offs += 1
            self.say("[ble] advertising stopped", 0.1)
            if self.fault == "panic" and self.offs == 4:
                self.restart()
            if self.fault == "beacon leak":
                self.free -= 700
        if key == "beacon" and value == "on":
            self.say("[ble] advertising started as Braino-%s (31 byte payload)" % TAG, 0.1)

    def wasm(self, words):
        self.touched = self.clock.now
        if not words:
            if self.fault != "no card":
                self.say('ok app="tapsquare" bytes="2670"')
            self.say('ok apps="1" where="/sd/apps"')
        elif words == ["stop"]:
            self.open = False
            if self.fault == "leak":
                self.free -= 120
            self.say("[wasm] heap after unload: free=%d min=9 largest=90000 stack_left=9" % self.free)
            self.say('ok stopped="yes"')
            if self.fault not in ("off the network", "no network"):
                self.say("[time] wifi up, ip=%s rssi=-50" % ADDRESS, 2.0)
        elif self.fault == "not given":
            self.say("err hidden tapsquare was not opened for the player using the console")
        else:
            self.opened += 1
            if self.asleep:
                self.asleep = False
                self.say("[display] wake #1 at 9ms after 9ms, panel delay 120ms")
            if self.fault == "hangs" and self.opened == 20:
                self.dead = True
                return
            if self.fault == "stalls" and self.opened == 9:
                self.say("[wdt] STALL 900ms in 'wasm' (frames=9 heap=9), reboot at 12000ms")
            if self.fault != "no network":
                self.say("[wifi] put away, heap %d -> %d" % (self.free, self.free + 34000))
            self.say("[wasm] heap before load: free=%d min=9 largest=91000 stack_left=9" % (self.free + 34000))
            self.say('ok running="tapsquare"', 0.2)


def tried(fault, only=None):
    """(the board, its result, its log) of a run on a board with this fault."""
    pretend, log = Pretend(fault), io.StringIO()
    opts = SimpleNamespace(only=only, commit=None, game="tapsquare", times=50, wifi_times=5, radio_times=10)
    board = run.Board(pretend, "E32R28T-1", PIN, log, pretend.clock)
    return pretend, run.run_board(board, opts, say=lambda *a, **k: None), log.getvalue()


# A fault, the steps it must show in and the word it is called there.
FAULTS = (
    ("leak", "fifty", "broken: 4"),
    ("beacon leak", "bluetooth", "broken: "),
    ("panic", "bluetooth", "broken: the board restarted"),
    ("off the network", "wifi", "broken: not on its network"),
    ("hangs", "fifty", "broken: no answer"),
    ("deaf", "settings", "broken: brightness"),
    ("awake", "sleep", "broken: the panel did not go to sleep"),
    ("no card", "wifi", "not tried: no card"),
    ("no card", "fifty", "not tried: no card"),
    ("no card", "sleep", "not tried: no card"),
    ("no network", "wifi", "not tried: Wi-Fi was not on"),
    ("no network", "long-sleep", "not tried: Wi-Fi was not put away"),
    ("not given", "fifty", "not tried: the player"),
)


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def main():
    wrong = []
    for words, path in SAID:
        if words not in read(path):
            wrong.append("%s no longer says %r, which the run waits for" % (path, words))
    for forms in EITHER:
        if not any(words in read(path) for words, path in forms):
            wrong.append("no file says any of %s" % ", ".join(repr(words) for words, _ in forms))

    pretend, good, log = tried(None)
    if any(said != "ok" for said in good["steps"].values()) or len(good["steps"]) != len(run.STEPS):
        wrong.append("a good board is not good: %s" % good["steps"])
    if set(good["figures"]) != set(run.FIGURES):
        wrong.append("a good board's figures are not those of FIGURES: %s"
                     % sorted(set(good["figures"]) ^ set(run.FIGURES)))
    text, clean = run.report({"E32R28T-1": good}, {"E32R28T-1": good})
    if not clean or "CLEAN: " not in text or "NOT CLEAN" in text:
        wrong.append("the same board twice is not clean")
    for what, secret in (("the PIN", PIN), ("a device id", "9F3A2C71"), ("an on-air tag", TAG), ("an address", ADDRESS)):
        if secret in log or secret in text:
            wrong.append("%s gets into the log or the report" % what)

    for fault, step, begins in FAULTS:
        pretend, result, _ = tried(fault)
        said = result["steps"][step]
        if not said.startswith(begins):
            wrong.append("a board with %r: %s says %r, not %r" % (fault, step, said, begins))
        if run.report({"E32R28T-1": result}, {})[1]:
            wrong.append("a board with %r comes out clean" % fault)
        if not pretend.dead and fault != "deaf" and pretend.is_ != pretend.was:
            wrong.append("a board with %r keeps a setting of the run: %s"
                         % (fault, {k: v for k, v in pretend.is_.items() if v != pretend.was[k]}))
        if not pretend.dead and not pretend.locked:
            wrong.append("a board with %r is left unlocked" % fault)
    _, stalls, _ = tried("stalls")
    if run.report({"b": stalls}, {"b": good})[1]:
        wrong.append("a loop that stood still, and did not before, is not worse")

    def beside(**figures):
        return run.report({"b": dict(good, figures=dict(good["figures"], **figures))}, {"b": good})
    free = good["figures"]["idle_free"]
    if beside(idle_free=free - 5000)[1] or "worse" not in beside(idle_free=free - 5000)[0]:
        wrong.append("5 KB less free memory than the last version is not worse")
    if not beside(idle_free=free + 5000)[1] or "| better |" not in beside(idle_free=free + 5000)[0]:
        wrong.append("5 KB more free memory than the last version is not better")
    if not beside(idle_free=free - 200)[1]:
        wrong.append("200 bytes less is called worse")
    if run.report({"b": good}, {"b": good, "c": good})[1]:
        wrong.append("a board that was tried last time and not now is not missed")
    if run.report({"b": dict(good, steps={"start": "ok"})}, {"b": good})[1]:
        wrong.append("steps left out are not missed")
    if run.report({}, {})[1]:
        wrong.append("no board at all is clean")

    if wrong:
        print("check_board_regression: %d problem(s)" % len(wrong))
        for line in wrong:
            print("  - " + line)
        return 1
    print("check_board_regression: OK -- a good board is clean, and %d faults are each called what they are" % len(FAULTS))
    return 0


if __name__ == "__main__":
    sys.exit(main())
