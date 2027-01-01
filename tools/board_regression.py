#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The regression run for real boards: the same list on every one of them, side
by side, over the cable, and the figures beside those of the last version.

    python tools/board_regression.py --ports COM8,COM9
    python tools/board_regression.py --ports COM8,COM9 --run 123456789
    python tools/board_regression.py --ports COM8 --only start,bluetooth
    python tools/board_regression.py --ports COM8,COM9 --keep
    python tools/board_regression.py --ports COM8,COM9 --pin-file <a file outside the repository>
    python tools/board_regression.py --compare <results.json> [--beside <results.json>]
    python tools/board_regression.py --ports COM8 --put-back

Run it before every tag, and after a change to the platform: the radios,
memory, sleep, or what plays a game from a card. No emulator has a radio, a
card slot or a battery, so what is proved here is proved nowhere else.

--ports is asked for on purpose: a board somebody else is using is not to be
found and taken. --run puts that CI run's build on each board first (all four
parts, as the web installer writes them; players and settings stay), after
each has been asked again what it is. Without it the boards keep what they
have.

What is done on each board:

    start       it answers, and says which build it runs
    settings    a setting is changed, read back, and put back
    idle        free memory with the console left alone
    bluetooth   the beacon off and on ten times: no restart, no memory gone
    wifi        a card game opened and closed five times: Wi-Fi goes away for
                it, and the console is on its network again within a minute.
                On a board with extra memory Wi-Fi stays on: then the console
                must be on its network at every opening
    fifty       the card game opened and closed fifty times: no memory gone
    sleep       the panel sleeps by itself, and a game opened over the cable
                wakes it
    long-sleep  asleep for six minutes, so that Wi-Fi is put away, and back

With no card in the slot the last two still see the console go to sleep, and
Wi-Fi put away. Then they are "not tried", and say so: over the cable only a
card's game wakes a console (`notice` does not), and a find from another board
is sent by a press on its glass, which no cable can make. It is left asleep.

THE PORT ITSELF CAN HOLD A LINE BACK. The ESP32-S3's built-in USB port was
seen to keep one reply in 120 until the board wrote its next line, 20 seconds
later. So a command with no answer in two seconds is followed by `identify`,
up to three times, before a step is called broken: an empty line would not do,
because the console says nothing to one, and it is the board's own next line
that lets the held one go. How often that was needed is in the report.

A restart at any moment fails the step it happened in. Every setting that was
changed is put back and the console is left locked, also when a step fails,
when the cable is lost and comes back, and on Ctrl+C: that stops the steps, and
the run ends by itself once each board is as it was. Where a board no longer
answers, the report names the settings that stayed changed and what they were.
They are in build/board-regression/left-<board>.json from before the first
change until they are back, for a window that was closed or a computer that
went off: the next run on that board refuses to start until --put-back has
been run.

WHO PLAYS. A card's game opens for a player it was given to, so leave such a
player chosen. The administrator will not do: the console makes them Guest as
it goes idle or starts again, and Guest is given no game. The lock after sleep
is switched off for the steps that open a game, or the saver would bring it.

A STEP THAT COULD NOT BE TRIED IS NOT A STEP THAT PASSED. No card in the slot,
no network set up, a game the player at the console may not open: it says
"not tried" with the reason, and the run ends without a clean result. What no
cable can do at all is listed at the end, for a person to do (BY_HAND).

The PIN is asked for, or read from BRAINO_ADMIN_PIN, or from --pin-file where
boards have different ones: a line a port, `COM8 0000`, and `* 0000` for any
other. That file may not be in the repository, and a PIN is never an argument.
A board that refuses its PIN is asked no second time: three lock it.

Reading boards takes a lock for each port and no more, so a build elsewhere
does not hold it up, and two runs on different boards may go on at once. Only
while a build is written is the board lock taken as well. What a run leaves is
in build/board-regression/<its ports>/.

Nothing is printed or written that names a console, a network or a person:
boards go by the name of their model and the port they are on. The figures of
the last version are kept in tools/board_regression_kept.json, by --keep.
tools/check_board_regression.py tries all of this on boards that are not
there.
"""

import argparse
import contextlib
import glob
import json
import os
import re
import signal
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import ESP32_boardUtil as bench          # noqa: E402  (path set just above)
from check_identifiers import mask_log   # noqa: E402

KEPT = os.path.join(HERE, "board_regression_kept.json")
OUT = os.path.join(ROOT, "build", "board-regression")
STOP = threading.Event()                 # Ctrl+C: every board is put back, and the run ends
STOPPED = "the run was stopped"

JOIN_S = 60            # a console is on its network again by then
SETTLED = 10           # openings after which the memory has settled
CHANCE = 512           # bytes: what may be missing after a step and be chance
GONE = 2048            # bytes: more than this gone is a fault, whatever was before
QUIET_S = 2            # a console answers well within this
REOPEN = 5             # times a lost port is tried again, and
REOPEN_S = 3           # the seconds before each
ASK_AGAIN = 3          # times it is asked for another line before it is called silent

# What a figure is, for a reader: words, unit, whether more is better, and how
# much it may move by chance.
FIGURES = {
    "idle_free": ("free memory, left alone", "KB", True, 1024),
    "least_free": ("the least free memory at any moment", "KB", True, 2048),
    "bluetooth_lost": ("memory gone after the beacon off and on", "KB", False, CHANCE),
    "game_free": ("free memory just before a game loads", "KB", True, 1024),
    "game_largest": ("its largest piece then", "KB", True, 2048),
    "game_free_away": ("free memory once Wi-Fi is away for the game", "KB", True, 1024),
    "game_largest_away": ("its largest piece then", "KB", True, 2048),
    "game_open_ms": ("time to open the game", "ms", False, 150),
    "fifty_lost": ("memory gone after fifty openings", "KB", False, CHANCE),
    "join_ms": ("the longest wait for the network", "ms", False, 3000),
    "wifi_gives": ("memory Wi-Fi gives back", "KB", True, 2048),
    "slowest_ms": ("the slowest frame since the board started", "ms", False, 150),
    "stalls": ("times the loop stood still", "", False, 0),
}

BY_HAND = (
    "every screen opened, and pressed: a product build takes no press over the cable",
    "the picture, its colours and the sound",
    "a card pulled out while its game is open, and put back",
    "a card with a damaged file, one that is full, and one from an older version",
    "consoles seeing and playing each other: the cable is told nothing of the neighbours",
    "a night asleep, with the battery's figure before and after",
)

RESTART = re.compile(r"^\[boot\] board=|^rst:0x|Guru Meditation|^abort\(\) was called|Task watchdog got")
STALL = re.compile(r"^\[wdt\] STALL")
HEAP = re.compile(r"\bheap=(\d+) min=(\d+)")
WORST = re.compile(r"^\[wdt\] up=.* worst=(\d+)ms")
LOADING = re.compile(r"heap before load: free=(\d+) .*largest=(\d+)")
AWAY_FOR_IT = re.compile(r"heap wifi away: free=(\d+) .*largest=(\d+)")      # from 5.17 on
UNLOADED = re.compile(r"heap after unload: free=(\d+) .*largest=(\d+)")
# The second form of each is 5.16's.
GAVE = re.compile(r"^\[wifi\] put away, heap (\d+) -> (\d+)|wifi: station stopped for the app, heap (\d+) -> (\d+)")
JOINED = re.compile(r"^\[wifi\] joined|^\[time\] wifi up|^\[time\] already connected")
# A board with extra memory: Wi-Fi stays while the game is open.
WIFI_KEPT = re.compile(r"^\[wifi\] kept on for the game, joined=([01])")
LEFT = re.compile(r"^\[wifi\] (station stopped|put away|not joined)|^\[time\] connect timeout")
AWAY = re.compile(r"^\[wifi\] station stopped|^\[sleep\] wifi station stopped")


class Broken(Exception):
    """The board did not do what it must."""


class NotTried(Exception):
    """The step needs something this board has not got just now."""


class Stopped(Exception):
    """Somebody pressed Ctrl+C."""


# ---- one board -------------------------------------------------------------

class Port:
    """The cable. DTR and RTS are held low before it is opened: opening one
    the ordinary way resets the board, and an E32R40T may not come back."""

    def __init__(self, name):
        import serial
        self.s = serial.Serial()
        self.s.port, self.s.baudrate, self.s.timeout = name, 115200, 0.1
        self.s.write_timeout = 5         # a board that takes nothing in is a lost cable, not a wait without end
        self.s.dtr = self.s.rts = False
        self.s.open()
        self.held = b""

    def write(self, text):
        self.s.write(text.encode())

    def readline(self):
        """A whole line, or None when there is none yet."""
        if b"\n" not in self.held:
            self.held += self.s.read(512)
        if b"\n" not in self.held:
            return None
        line, self.held = self.held.split(b"\n", 1)
        return line.decode("utf-8", "replace").rstrip("\r")

    def close(self):
        self.s.close()


class Board:
    def __init__(self, port, name, pin, log, clock=time, again=None, note=None):
        self.port, self.name, self.pin, self.log, self.clock = port, name, pin, log, clock
        self.again = again               # opens its port anew
        self.note = note or (lambda changed: None)      # writes down what is to be put back
        self.tidying = False             # putting things back: not to be stopped
        self.playing = False             # a card game was opened and not closed
        self.lines, self.changed, self.figures = [], {}, {}
        self.stalls, self.least, self.slowest = 0, None, None
        self.held = 0                    # lines the port held back
        self.stays = False               # Wi-Fi stays on while a card game is open
        self.refused = False             # the PIN was not taken: never sent again
        self.dark_at = None              # the line that said the panel sleeps
        self.starting = False            # its banner is no fault then

    def next(self):
        """One line of the board, looked at on its way past, so that a restart
        is found whatever the step is waiting for."""
        if STOP.is_set() and not self.tidying:
            raise Stopped()
        line = self.port.readline()
        if line is None:
            self.clock.sleep(0.01)
            return None
        self.log.write(re.sub(r"\bip=\S+", "ip=(masked)", mask_log(line)) + "\n")
        self.lines.append(line)
        heap = HEAP.search(line)
        if heap:
            low = int(heap.group(2))
            self.least = low if self.least is None else min(self.least, low)
        worst = WORST.search(line)
        if worst:
            self.slowest = max(self.slowest or 0, int(worst.group(1)))
        if line.startswith("[display] sleep #"):
            self.dark_at = len(self.lines) - 1
        elif line.startswith("[display] wake #"):
            self.dark_at = None
        elif line.startswith("[boot] board="):
            self.dark_at, self.playing = None, False      # it starts awake, with nothing open
        if STALL.search(line):
            self.stalls += 1
        if RESTART.search(line) and not self.starting:
            raise Broken("the board restarted")
        return line

    def wait(self, pattern, seconds, since=None):
        """The first line that matches, from `since` on; None in time."""
        at = len(self.lines) if since is None else since
        end = self.clock.time() + seconds
        while True:
            while at < len(self.lines):
                found = re.search(pattern, self.lines[at])
                if found:
                    return found
                at += 1
            if self.clock.time() >= end:
                return None
            self.next()

    def sure(self, pattern, seconds, since):
        """wait(), and then once more with the board made to write: its port
        may be holding the line back."""
        found, stalls = self.wait(pattern, seconds, since), self.stalls
        for _ in range(ASK_AGAIN):
            if found:
                break
            self.port.write("identify\n")
            found = self.wait(pattern, QUIET_S, since)
            if found and self.stalls == stalls:
                self.held += 1
                self.log.write("# the port held a line back\n")
        return found

    def rest(self, seconds):
        """Time passed with the cable read meanwhile."""
        end = self.clock.time() + seconds
        while self.clock.time() < end:
            self.next()

    def ask(self, line, seconds=QUIET_S):
        since = len(self.lines)
        self.port.write(line + "\n")
        # An answer to `identify` is nobody else's.
        said = self.sure(r'^(ok v="|err\b).*' if line == "identify" else r'^(ok\b(?! v=")|err\b).*', seconds, since)
        if said is None:
            raise Broken("no answer to `%s`%s" % (line.split()[0], ", though it answers `identify`" if any(
                said.startswith('ok v="') for said in self.lines[since:]) else ""))
        return said.group(0)

    def must(self, line, seconds=QUIET_S):
        said = self.ask(line, seconds)
        if not said.startswith("ok"):
            raise Broken("`%s` was answered: %s" % (line.split()[0], said))
        return said

    def unlock(self):
        if not self.refused:
            self.refused = not self.ask("unlock " + self.pin).startswith("ok")
        if self.refused:
            raise NotTried("the PIN was not taken")

    def get(self, key):
        found = re.search(r'value="([^"]*)"', self.must("get " + key))
        if not found:
            raise Broken("`get %s` says no value" % key)
        return found.group(1)

    def set(self, key, value):
        """Changed for a step. What it was is kept, for put_back()."""
        was = self.get(key)
        if was == value:
            return
        self.switch(key, value)
        if self.get(key) != value:
            raise Broken("%s was set and reads as it was" % key)

    def switch(self, key, value):
        """The one way a step sends a setting: what it was is known first, also
        where the value is the one it had."""
        self.unlock()
        if key not in self.changed:
            self.changed[key] = self.get(key)
            self.note(self.changed)      # before it is changed, for a run that is ended outright
        self.must("set %s %s" % (key, value))

    def put_back(self):
        """Every setting as it was, and nothing stops it half way."""
        was, self.tidying = self.tidying, True
        try:
            for key in sorted(self.changed):
                self.unlock()
                self.must("set %s %s" % (key, self.changed[key]))
                del self.changed[key]
                self.note(self.changed)
        finally:
            self.tidying = was

    def reopen(self):
        """The port opened anew after the cable was lost."""
        for _ in range(REOPEN if self.again else 0):
            try:
                self.port.close()
            except Exception:            # it is gone already
                pass
            self.clock.sleep(REOPEN_S)
            try:
                self.port = self.again()
                return
            except OSError:
                pass
        raise Broken("its port did not come back")


# ---- the steps -------------------------------------------------------------

def start(b, opts):
    fields = dict(re.findall(r'(\w+)="([^"]*)"', b.must("identify")))
    if fields.get("board") != b.name:
        raise Broken("it says it is a %s" % fields.get("board"))
    if opts.commit and opts.commit not in fields.get("build", ""):
        raise Broken("it runs %s, not %s" % (fields.get("build"), opts.commit))
    return {"version": fields.get("version", "?"), "build": fields.get("build", "?")}


def settings(b, opts):
    was = b.get("brightness")
    b.set("brightness", "50" if was != "50" else "75")
    b.put_back()
    if b.get("brightness") != was:
        raise Broken("the brightness is not what it was before")
    return {}


def free_now(b):
    """The log says it every half a minute."""
    said = b.wait(HEAP, 75)
    if said is None:
        raise Broken("the board did not say how much memory is free")
    return int(said.group(1))


def idle(b, opts):
    return {"idle_free": free_now(b)}


def bluetooth(b, opts):
    b.set("beacon", "on")                    # Nearby's own choice stays as it is stored
    b.rest(3)
    first = free_now(b)
    for _ in range(opts.radio_times):
        for value, words in (("off", r"^\[ble\] advertising stopped"), ("on", r"^\[ble\] advertising started as ")):
            since = len(b.lines)
            b.switch("beacon", value)
            if b.sure(words, 10, since) is None:
                raise Broken("the beacon did not go %s" % value)
            b.rest(0.5)
    b.rest(3)
    lost = max(0, first - free_now(b))
    if lost > GONE:
        raise Broken("%.1f KB are gone after the beacon went off and on %d times" % (lost / 1024, opts.radio_times))
    return {"bluetooth_lost": lost}


def no_card(b, opts):
    """Why no game can be opened, or None. The bare `wasm` says a line a game
    and then how many."""
    b.unlock()
    since = len(b.lines)
    b.port.write("wasm\n")
    if b.sure(r"^ok apps=|^err ", 20, since) is None:
        raise Broken("no answer to `wasm`")
    if not any(line.startswith('ok app="%s"' % opts.game) for line in b.lines[since:]):
        return "no card with %s in the slot" % opts.game
    return None


def has_card(b, opts):
    why = no_card(b, opts)
    if why:
        raise NotTried(why)
    b.set("wakelock", "off")                 # or the lock screen is up where the saver was


def opened(b, opts):
    """The card game open; how long it took, in ms."""
    b.unlock()
    began = b.clock.time()
    b.playing = True                         # from the asking on: it may be stopped before the answer
    said = b.ask("wasm " + opts.game, 20)
    b.playing = said.startswith("ok running")
    if said.startswith("err hidden"):
        raise NotTried("the player at the console may not open %s: give it to a player, and leave that player "
                       "chosen. The administrator is made Guest when the console goes idle or starts again"
                       % opts.game)
    if said.startswith("err lockscreen"):
        raise NotTried("the lock screen is up: hold its button")
    if not said.startswith("ok running"):
        raise Broken("%s did not open: %s" % (opts.game, said))
    return int((b.clock.time() - began) * 1000)


def closed(b):
    b.unlock()
    b.must("wasm stop", 10)
    b.playing = False


def joined(b, since, began):
    """How long until the console says it is on its network again, in ms."""
    end, found = began + JOIN_S, None
    while found is None and b.clock.time() < end:      # asked on, so that no port holds the line back
        found = b.wait(JOINED, QUIET_S, since)
        if found is None:
            b.port.write("identify\n")
    if found is None:
        if any("station stopped for the app" in line or "[sleep] wifi station" in line for line in b.lines):
            raise NotTried("up to 5.16 a board does not always say when it is on its network again")
        raise Broken("not on its network %d seconds after Wi-Fi could come back" % JOIN_S)
    return int((b.clock.time() - began) * 1000)


def wifi(b, opts):
    has_card(b, opts)
    if b.get("ntp") != "on":
        raise NotTried("the time is off, so the console asks for no network")
    longest, gives = 0, None
    for n in range(1, opts.wifi_times + 1):
        since = len(b.lines)
        opened(b, opts)
        gave = b.sure(GAVE.pattern + "|" + WIFI_KEPT.pattern, QUIET_S, since)
        if gave and gave.group(0).startswith("[wifi] kept"):
            if n > 1:
                raise Broken("Wi-Fi was put away for the game before, and not at time %d" % n)
            return stays(b, opts, since)
        if gave is None and n == 1:
            closed(b)
            raise NotTried("Wi-Fi was not on: no network is set up on this board")
        if gave is None:
            raise Broken("Wi-Fi was not put away for the game, time %d" % n)
        before, after = [int(v) for v in gave.groups() if v is not None]
        gives = after - before if gives is None else min(gives, after - before)
        since, began = len(b.lines), b.clock.time()
        closed(b)
        longest = max(longest, joined(b, since, began))
        b.rest(1)
    return {"join_ms": longest, "wifi_gives": gives}


def stays(b, opts, since):
    """wifi() on a board that keeps Wi-Fi on, with the first game open. There is
    no return to time. The console says at each opening whether it is on its
    network, so one opening more than was asked for looks at the last game."""
    b.stays = True
    for n in range(1, opts.wifi_times + 2):
        if n > 1:
            since = len(b.lines)
            opened(b, opts)
        kept = b.sure(WIFI_KEPT, QUIET_S, since)
        if kept is None:
            raise Broken("Wi-Fi was kept on for the game before, and the board did not say so at time %d" % n)
        if kept.group(1) == "0" and n == 1:
            closed(b)
            raise NotTried("a network is set up, but the console was not on it before the game")
        if kept.group(1) == "0":
            raise Broken("Wi-Fi is kept on for the game, and the console was off its network at time %d" % n)
        b.rest(2)
        closed(b)
        b.rest(1)
        for line in b.lines[since:]:
            if LEFT.search(line):
                raise Broken("Wi-Fi is kept on for the game, and the board said at time %d: %s" % (n, line))
    return {}


def fifty(b, opts):
    has_card(b, opts)
    took, room, away, freed = [], [], [], []
    for n in range(1, opts.times + 1):
        since = len(b.lines)
        took.append(opened(b, opts))
        loading = b.wait(LOADING, 1, since)
        if loading:
            room.append(tuple(int(v) for v in loading.groups()))
        away += [tuple(int(v) for v in found.groups()) for found in map(AWAY_FOR_IT.search, b.lines[since:]) if found]
        b.rest(0.3)
        closed(b)
        left = b.sure(UNLOADED, 3, since)
        if left is None:
            raise Broken("the board did not say what it had free, time %d" % n)
        freed.append(int(left.group(1)))
    # The most of three on each side: Wi-Fi takes and gives memory at moments
    # of its own.
    settled = min(SETTLED, max(1, len(freed) // 2))
    lost = max(0, max(freed[settled - 1:settled + 2]) - max(freed[-3:]))
    if lost > GONE:
        raise Broken("%.1f KB are gone after %d openings" % (lost / 1024, opts.times))
    figures = {"fifty_lost": lost, "game_open_ms": sorted(took)[len(took) // 2]}
    if room:
        figures["game_free"] = min(free for free, _ in room)
        figures["game_largest"] = min(piece for _, piece in room)
    if away:
        figures["game_free_away"] = min(free for free, _ in away)
        figures["game_largest_away"] = min(piece for _, piece in away)
    return figures


def asleep(b, opts, until_wifi):
    """The console put to sleep by its own clock. Why it cannot be woken again
    over the cable, or None."""
    why = no_card(b, opts)
    since = len(b.lines)
    b.set("wakelock", "off")                 # before any waking: a game does not open over the lock screen
    if 'state="Asleep' in b.must("power"):
        if why is None:
            woken(b, opts, None)
            since = len(b.lines)
        elif b.dark_at is None:
            raise NotTried("it was asleep before the run, and %s to wake it: touch it first" % why)
    if b.dark_at is None:
        # Through the saver, because it may be up already, and one that is up
        # sleeps only by this rule. It may then sleep at once, among the
        # answers here: so what is said is looked at from before the first.
        b.set("sleep", "15")
        b.set("saver", "30")
        b.set("idle", "saver-then-sleep")
        if b.sure(r"^\[display\] sleep #", 100, since) is None:
            raise Broken("the panel did not go to sleep by itself")
    b.rest(1)
    if until_wifi and b.wait(AWAY, until_wifi, b.dark_at) is None:
        raise NotTried("Wi-Fi was not put away in the sleep: no network is set up on this board")
    return why


CANNOT_WAKE = "waking was not tried: %s, and nothing else sent over the cable wakes a console. It is left asleep"


def woken(b, opts, pattern=r"^\[display\] wake #"):
    """A game opened over the cable wakes the console, as a touch does."""
    since, began = len(b.lines), b.clock.time()
    opened(b, opts)
    if pattern and b.sure(pattern, 5, since) is None:
        raise Broken("the panel did not wake for the game")
    # Where Wi-Fi stays on for a game, waking brings it back under this one.
    if b.wait(WIFI_KEPT, 1, since) is None:
        began, since = b.clock.time(), len(b.lines)
    closed(b)
    return since, began


def sleep(b, opts):
    why = asleep(b, opts, 0)
    if why:
        raise NotTried("it went to sleep by itself; " + CANNOT_WAKE % why)
    woken(b, opts)
    return {}


def long_sleep(b, opts):
    why = asleep(b, opts, 6 * 60)
    if why:
        raise NotTried("it went to sleep and put Wi-Fi away; " + CANNOT_WAKE % why)
    joined(b, *woken(b, opts))
    return {}


STEPS = (("start", start), ("settings", settings), ("idle", idle), ("bluetooth", bluetooth),
         ("wifi", wifi), ("fifty", fifty), ("sleep", sleep), ("long-sleep", long_sleep))


def back_again(b, lost_cable):
    """After a fault: the board is given the time to start, and must answer.
    Whether it did, and is as it was."""
    b.starting = b.tidying = True
    try:
        if lost_cable:
            b.reopen()
        b.rest(12)
        b.must("identify", 20)
        b.put_back()
        return True
    except (Broken, NotTried, OSError):
        return False
    finally:
        b.starting = b.tidying = False


def let_go(b):
    """Ctrl+C: the game closed and the settings put back, at once. Whether it
    could be done."""
    b.tidying = True
    try:
        # After its answer, none still on its way is taken for a later one's. Any
        # other is passed over, an `err` too: it may be a game that was refused.
        since = len(b.lines)
        b.port.write("identify\n")
        if b.sure(r'^ok v="', QUIET_S, since) is None:
            return False
        if b.playing:
            closed(b)
        b.put_back()
        return True
    except (Broken, NotTried, OSError):
        return False
    finally:
        b.tidying = False


def were(changed):
    return ", ".join("%s (was %s)" % pair for pair in sorted(changed.items()))


def run_board(b, opts, say=print):
    """{"steps": {name: "ok" or why not}, "figures": {...}} for one board."""
    steps, facts = {}, {}
    wanted = [(name, step) for name, step in STEPS if not opts.only or name in opts.only]
    for name, step in wanted:
        lost = False
        try:
            try:
                got = step(b, opts)
            except NotTried:
                b.put_back()
                raise
            b.put_back()
            facts.update({k: got.pop(k) for k in ("version", "build") if k in got})
            b.figures.update(got)
            steps[name] = "ok"
        except NotTried as why:
            steps[name] = "not tried: %s" % why
        except Stopped:
            steps[name] = "not tried: " + STOPPED
            lost = True
            let_go(b)
        except Exception as why:             # pyserial's are OSErrors: the cable. Any other is this program's
            steps[name] = "broken: %s" % (why if isinstance(why, Broken) else "%s (%s)" % (
                "the cable" if isinstance(why, OSError) else "this program", type(why).__name__))
            if not back_again(b, isinstance(why, OSError)):
                lost = True
                steps[name] += "; it did not answer afterwards"
        if lost and b.changed:
            steps[name] += "; not put back: " + were(b.changed)
        say("%-20s %-10s %s" % (b.name, name, steps[name]), flush=True)
        if lost:
            break
    for name, _ in wanted:
        steps.setdefault(name, "not tried: %s" % (
            STOPPED if STOP.is_set() else "the board stopped answering before it"))
    if b.least is not None:
        b.figures["least_free"] = b.least
    if b.slowest is not None:
        b.figures["slowest_ms"] = b.slowest
    b.figures["stalls"] = b.stalls
    b.tidying = True
    try:
        b.ask("lock")
    except (Broken, OSError):                # it locks itself two minutes after the last command
        pass
    return dict(facts, steps=steps, figures=b.figures, held=b.held, stays=b.stays, left=dict(b.changed),
                stopped=STOP.is_set())


# ---- beside the last version -------------------------------------------------

def shown(value, unit):
    return "%.1f KB" % (value / 1024) if unit == "KB" else ("%d %s" % (value, unit)).strip()


def compare(now, kept):
    """[(board, what, verdict, words)] and whether the result is a clean one.
    A verdict is same, better, worse, broken, new or not tried."""
    rows = []
    for board, result in sorted(now.items()):
        before = kept.get(board, {})
        for step, said in result["steps"].items():
            if said == "ok":
                rows.append((board, step, "same" if before.get("steps", {}).get(step) == "ok" else "new", "works"))
            else:
                rows.append((board, step) + tuple(said.split(": ", 1)))
        for name, value in sorted(result["figures"].items()):
            words, unit, more, chance = FIGURES[name]
            was = before.get("figures", {}).get(name)
            if was is None:
                rows.append((board, words, "new", shown(value, unit)))
                continue
            gain = (value - was) * (1 if more else -1)
            verdict = "same" if abs(gain) <= chance else "better" if gain > 0 else "worse"
            rows.append((board, words, verdict, "%s, was %s" % (shown(value, unit), shown(was, unit))))
        for name in sorted(set(before.get("figures", {})) - set(result["figures"])):
            if result.get("stays") and name in ("join_ms", "wifi_gives", "game_free_away", "game_largest_away"):
                rows.append((board, FIGURES[name][0], "new", "Wi-Fi stays on while a card game is open"))
                continue
            rows.append((board, FIGURES[name][0], "not tried", "measured last time"))
        for step in sorted(set(before.get("steps", {})) - set(result["steps"])):
            rows.append((board, step, "not tried", "it was tried last time"))
    for board in sorted(set(kept) - set(now)):
        rows.append((board, "the whole board", "not tried", "it was tried last time"))
    clean = bool(rows) and not any(row[2] in ("worse", "broken", "not tried") for row in rows)
    return rows, clean


def report(now, kept):
    rows, clean = compare(now, kept)
    out = ["# The run on real boards", ""]
    for board, result in sorted(now.items()):
        was = kept.get(board, {}).get("version")
        out += ["**%s**: %s, %s" % (board, result.get("version", "?"),
                                    "beside %s" % was if was else "with nothing kept to compare it with"), ""]
        if result.get("left"):
            out += ["**SETTINGS LEFT CHANGED on it: %s.** Once it answers again, `--ports <its port> --put-back` "
                    "puts them back." % were(result["left"]), ""]
        if result.get("held"):
            out += ["Its USB port held a line back, times: %d. The board ran on meanwhile and was asked again: "
                    "this is no fault of Braino's." % result["held"], ""]
        if any("no card" in said for said in result["steps"].values()) and "slowest_ms" in result["figures"]:
            out += ["There was no card. The run's own question for one then holds the loop for about 1.4 seconds, "
                    "so the slowest frame may be that: compare it only with another run without a card.", ""]
    order = ("broken", "worse", "not tried", "better", "new", "same")
    out += ["| Board | What | Verdict | |", "|---|---|---|---|"]
    for row in sorted(rows, key=lambda r: (order.index(r[2]), r[0])):
        out.append("| %s |" % " | ".join(cell.replace("|", "/") for cell in row))
    counts = [(verdict, sum(row[2] == verdict for row in rows)) for verdict in order]
    out += ["", "%s: %s." % ("CLEAN" if clean else "NOT CLEAN",
                             ", ".join("%d %s" % (n, verdict) for verdict, n in counts if n)),
            "", "For a person to do, because no cable can:", ""]
    out += ["- %s" % what for what in BY_HAND]
    return "\n".join(out) + "\n", clean


# ---- the bench -----------------------------------------------------------------

def flash_command(py, esptool, folder, env, port):
    """esptool writing the four parts tools/pack_release.py packed for one
    environment, as ESP32_boardUtil.upload_command() does with a build."""
    import pack_release
    parts = {}
    for name in pack_release.PART_NAMES:
        found = glob.glob(os.path.join(folder, "**", "*-%s-%s" % (env, name)), recursive=True)
        if len(found) != 1:
            sys.exit("%s holds %d files for %s's %s, not one" % (folder, len(found), env, name))
        parts[name] = found[0]
    chip, offset = pack_release.chip_of(parts["bootloader.bin"])
    cmd = [py, esptool, "--chip", chip, "--port", port, "--baud", "460800", "--before", "default_reset",
           "--after", "hard_reset", "write_flash", "-z", "--flash_mode", "keep", "--flash_freq", "keep",
           "--flash_size", "keep"]
    for name, at in pack_release.flash_parts(offset):
        cmd += [at, parts[name]]
    return cmd


def found_boards(py, ports):
    """[{port, board, env, device}] for the ports asked for, none reset."""
    registry, rows = bench.load_registry(), []
    there = {device for device, _, _ in bench.list_ports(py)}
    for port in ports:
        if port not in there:
            sys.exit("%s is not connected" % port)
        said = bench.query_board(py, port) or bench.query_board(py, port)
        if not said:
            sys.exit("%s did not say what it is. It is not reset to find out: look at it first." % port)
        rows.append({"port": port, "board": said["board"], "device": said.get("device"),
                     "env": bench.env_for_board_name(registry, said["board"])})
    return rows


def put_build(py, rows, folder):
    """The build on every board, side by side. The board lock and the ports'
    are held already. {board: why} for one that has it and does not start."""
    esptool = bench.esptool_py()
    commands = [flash_command(py, esptool, folder, r["env"], r["port"]) for r in rows]
    for r in rows:
        if bench.reconfirm(py, r):
            sys.exit("%s is not the board it was a moment ago: nothing is flashed" % r["port"])
    running = []
    for r, command in zip(rows, commands):
        print("%-20s writing the build (%s)" % (r["board"], r["port"]), flush=True)
        running.append(subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                        errors="replace"))
    # esptool says the chip's address, so what it said is read and not kept.
    failed = [r["port"] for r, p in zip(rows, running)
              if "Hash of data verified" not in p.communicate()[0] or p.returncode != 0]
    if failed:
        sys.exit("the build was not written on %s" % ", ".join(failed))
    time.sleep(bench.BOOT_WAIT_S + 5)
    stuck = {}
    for r in rows:
        if (bench.query_board(py, r["port"], 3.0) or bench.query_board(py, r["port"], 3.0)
                or not bench.ROM_LOOP_RE.search(bench.listen(py, r["port"]))):
            continue
        print("%-20s is in its boot loop after the write, as an E32R40T can be: bringing it back" % r["board"],
              flush=True)
        if not bench.recover_rom_loop(py, esptool, r["port"]):
            stuck[r["board"]] = ("it is in its boot loop and dark. The build is in it whole: unplug its USB and its "
                                 "battery, plug them in again, and run this once more without --run")
            print("%-20s %s" % (r["board"], stuck[r["board"]]), flush=True)
    return stuck


@contextlib.contextmanager
def board_lock():
    """The lock for building and flashing, for as long as a build is written."""
    lock = bench.lock_path()
    try:
        with open(lock, "x", encoding="utf-8") as f:
            f.write("%d|board-regression|%s|%s\n" % (os.getpid(), ROOT, time.strftime("%Y-%m-%dT%H:%M:%S")))
    except FileExistsError:
        sys.exit("no build is written while somebody has the board lock: %s\n  %s" % (lock, bench.lock_holder(lock)))
    try:
        yield
    finally:
        os.remove(lock)


def pins(path, ports):
    """{port: its PIN} out of a file with a line a port. What is in it is
    never printed, the bad line included."""
    home = [os.path.realpath(ROOT), os.path.realpath(os.path.dirname(os.path.dirname(bench.lock_path() or KEPT)))]
    where = os.path.realpath(path)
    for folder in home:
        if os.path.normcase(where).startswith(os.path.normcase(folder) + os.sep):
            sys.exit("the PIN file is inside the repository: keep it somewhere else")
    known = {}
    with open(where, encoding="utf-8-sig") as f:
        for number, line in enumerate(f, 1):
            line = line.split("#")[0].strip()
            if not line:
                continue
            found = re.fullmatch(r"(\S+)[\s=]+(\d{4})", line)
            if not found:
                sys.exit("line %d of the PIN file is not a port and four digits" % number)
            known[found.group(1).upper()] = found.group(2)
    missing = [port for port in ports if port.upper() not in known and "*" not in known]
    if missing:
        sys.exit("the PIN file says nothing for %s" % ", ".join(missing))
    return {port: known.get(port.upper(), known.get("*")) for port in ports}


def left_path(board):
    return os.path.join(OUT, "left-%s.json" % re.sub(r"[^A-Za-z0-9-]+", "_", board))


def note_left(r, changed):
    """What is to be put back on this board, on the disk before it is changed;
    gone once there is nothing. Settings and their values, and no more."""
    path = left_path(r["board"])
    if changed:
        write_json(path + ".new", {"board": r["board"], "port": r["port"], "settings": changed})
        for again in range(20):
            try:
                os.replace(path + ".new", path)
                break
            except PermissionError:      # Windows: something is reading the old one just now
                if again == 19:
                    raise
                time.sleep(0.05)
    elif os.path.exists(path):
        os.remove(path)


def left_over(rows):
    """{board: {setting: what it was}} that an earlier run did not put back."""
    left = {}
    for r in rows:
        if os.path.exists(left_path(r["board"])):
            with open(left_path(r["board"]), encoding="utf-8") as f:
                left[r["board"]] = json.load(f)["settings"]
    return left


def downloaded(run, rows):
    folder = os.path.join(OUT, "build-%s" % run)
    for env in sorted({r["env"] for r in rows}):
        into = os.path.join(folder, env)
        if not os.path.isdir(into):
            subprocess.run(["gh", "run", "download", run, "--name", "braino-" + env, "--dir", into], check=True)
    return folder


def arguments(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--ports", help="the boards to use, by port, with commas")
    ap.add_argument("--run", help="a CI run whose build is put on each board first")
    ap.add_argument("--build", help="a folder with such a build, downloaded already")
    ap.add_argument("--commit", help="fail unless each board runs a build of this commit")
    ap.add_argument("--only", type=lambda text: text.split(","), help="some of the steps, with commas")
    ap.add_argument("--game", default="tapsquare", help="the card game that is opened")
    ap.add_argument("--times", type=int, default=50)
    ap.add_argument("--wifi-times", type=int, default=5)
    ap.add_argument("--radio-times", type=int, default=10)
    ap.add_argument("--keep", action="store_true", help="the next run is compared with this one")
    ap.add_argument("--compare", metavar="RESULTS", help="no board: a run's results beside what is kept")
    ap.add_argument("--beside", metavar="RESULTS", help="compare with this run's results, not with what is kept")
    ap.add_argument("--pin-file", help="a line a port, `COM8 0000`; outside the repository")
    ap.add_argument("--put-back", action="store_true",
                    help="no step: only the settings a run that was ended outright left changed")
    args = ap.parse_args(argv)
    unknown = set(args.only or ()) - {name for name, _ in STEPS}
    if unknown:
        ap.error("no such step: %s" % ", ".join(sorted(unknown)))
    if args.put_back and (args.run or args.build or args.only or args.keep or args.compare):
        ap.error("--put-back goes with --ports alone")
    if not args.ports and not args.compare:
        ap.error("--ports: say which boards, once nobody else is using them")
    return args


def on_boards(args, ports, out):
    """{board: its result} for the ports asked for, whose locks are held."""
    from wasm_bench import admin_pin
    py = bench.pio_python()
    if args.pin_file:
        pin = pins(args.pin_file, ports)
    rows = found_boards(py, ports)
    if len({r["board"] for r in rows}) != len(rows):
        sys.exit("two boards of one model: figures are kept by model, so run one at a time")
    left = left_over(rows)
    if left and not args.put_back:
        sys.exit("\n".join(["an earlier run was ended before it put everything back:"] + [
            "  %s: %s" % (board, were(changed)) for board, changed in sorted(left.items())] + [
            "Run this with --put-back first. If it was another board of that model, delete %s." % ", ".join(
                left_path(board) for board in sorted(left))]))
    if args.put_back:
        rows = [r for r in rows if r["board"] in left]
        if not rows:
            return {}
    if not args.pin_file:
        pin = dict.fromkeys(ports, admin_pin())
    folder = downloaded(args.run, rows) if args.run else args.build
    if folder:
        with board_lock():
            stuck = put_build(py, rows, folder)
        rows = [r for r in rows if r["board"] not in stuck]
        now = {board: {"steps": {"start": "broken: " + why}, "figures": {}} for board, why in stuck.items()}
    else:
        now = {}

    def one(r):
        b = None
        try:
            with open(os.path.join(out, r["board"] + ".log"), "w", encoding="utf-8") as log:
                b = Board(Port(r["port"]), r["board"], pin[r["port"]], log, again=lambda: Port(r["port"]),
                          note=lambda changed: note_left(r, changed))
                if args.put_back:
                    b.changed = dict(left[r["board"]])
                    now[r["board"]] = {"back": let_go(b), "left": dict(b.changed)}
                    b.tidying = True
                    b.ask("lock")
                else:
                    now[r["board"]] = run_board(b, args)
        except Exception as why:   # one board must not end the others' run
            now.setdefault(r["board"], {"steps": {"start": "broken: the cable (%s)" % type(why).__name__},
                                        "figures": {}})
        finally:
            if b is not None:
                b.port.close()

    side_by_side([threading.Thread(target=one, args=(r,)) for r in rows])
    return now


def side_by_side(threads):
    """All of them to their end. Ctrl+C only asks them to end: each puts its
    board back first, and the ports stay locked until the last one has.

    It is taken by a handler, because a KeyboardInterrupt is raised wherever
    this thread is: pressed twice, the second came out of the answer to the
    first, and the locks went while the boards were still being put back. It
    stays until main() has let the ports go and written what was found."""
    signal.signal(signal.SIGINT, lambda *_: STOP.set())
    said = False
    for t in threads:
        t.start()
    while any(t.is_alive() for t in threads):
        for t in threads:
            t.join(0.2)                  # a wait without an end is deaf to Ctrl+C on Windows
        if STOP.is_set() and not said:
            said = True
            print("\nStopping. Every setting is being put back: keep the boards plugged in and this window open.",
                  flush=True)


def write_json(path, what):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(what, f, indent=2, sort_keys=True)
        f.write("\n")


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    args = arguments()
    STOP.clear()
    kept = {}
    if args.beside or os.path.exists(KEPT):
        with open(args.beside or KEPT, encoding="utf-8") as f:
            kept = json.load(f)
    if args.compare:
        with open(args.compare, encoding="utf-8") as f:
            now = json.load(f)
    else:
        ports = [port.strip() for port in args.ports.split(",")]
        out = os.path.join(OUT, "-".join(re.sub(r"[^A-Za-z0-9]+", "_", port).strip("_") for port in ports))
        os.makedirs(out, exist_ok=True)
        ctrl_c = signal.getsignal(signal.SIGINT)
        try:
            with bench.port_locks(ports, "board-regression"):
                now = on_boards(args, ports, out)
            if not args.put_back:
                write_json(os.path.join(out, "results.json"), now)
        finally:
            signal.signal(signal.SIGINT, ctrl_c)
        if args.put_back:
            for board, result in sorted(now.items()):
                print("%s: %s" % (board, "everything is as it was" if result.get("back") else
                                  "not put back: %s" % (were(result.get("left", {})) or "the cable")))
            if not now:
                print("No earlier run left a setting changed on these boards.")
            return 0 if all(result.get("back") for result in now.values()) else 1
    text, clean = report(now, kept)
    if not args.compare:
        with open(os.path.join(out, "report.md"), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    print("\n" + text)
    if args.keep:
        if any(r.get("stopped") for r in now.values()):
            print("Not kept: " + STOPPED + ".")
            return 1
        if args.only or any(said.startswith("broken") for r in now.values() for said in r["steps"].values()):
            print("Not kept: only a whole run with nothing broken in it is something to compare with.")
            return 1
        if args.beside:
            print("Not kept: --beside compares with another run than the kept one.")
            return 1
        write_json(KEPT, dict(kept, **now))
        print("Kept in tools/board_regression_kept.json.")
    return 0 if clean else 1


if __name__ == "__main__":
    sys.exit(main())
