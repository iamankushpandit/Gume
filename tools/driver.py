# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.
"""What a test asks of a platform's emulator, in Braino's words.

A test is written once: open Chess, choose Easy, press this square, expect
that. What it presses and reads goes through a `Driver`, and there is one for
each place Braino can be started without a device. So the tests know nothing
of a remote page, a serial port or an emulator, and a new platform brings one
file, its driver, and is given the tests there are. How to write one is
docs/TESTING-A-PLATFORM.md.

    phone()           another phone on the console's page
    ground()          the colour the theme on the screen is drawn on
    press(key)        a key of the remote, down and up again
    touch(x, y)       a finger, as a share of the screen across and down
    tap(x, y)         a finger, at a pixel of the frame
    state, size       what is on the screen, in the program's own words
    glass(), shot()   the picture on the screen, to compare or to keep
    ask(text)         a command to the serial console, and its answer
    turn(), settle()  wait for the program, by its own turns and never by a clock
    restarts(act)     do `act`, which makes the program start itself again
    stop()            end it, and say what went wrong with it, if anything; a
                      Console made again from the same has what this one stored

`state` is the last line the program said about its screen, one JSON object a
change: {"screen": its name, "boxes": [{"n": words, "b": [x0, y0, x1, y1],
"h": in the header, "to": the control each arrow leads to}], "sel": the one
the selector is on, "placing": the program is still putting it where a person
goes on, "stage": a group game is up, "back": ..., "more": ...}.

Not every platform can do everything. ABILITIES names what a test may need;
a driver says in `cannot` which of them it lacks and why, in words a reader
of the run understands, and has all the others. The cable it may not lack:
turn() and settle() wait for the program by asking its console. tools/walk_parts.py leaves a
test out by that, and says so.
"""

from __future__ import annotations

import json
import re
import shutil
import struct
import time
from collections import deque
from pathlib import Path

ARROWS = ("up", "down", "left", "right")

# What a test may need of a platform, and what that is.
ABILITIES = {
    "keys": "arrows, OK, Back and Home, as a remote or a d-pad has them",
    "touch": "a finger on the screen",
    "controls": "the program says which controls are on the screen, and where",
    "picture": "the picture on the screen can be read",
    "cable": "the serial console answers",
    "restart": "the program can be started again on what it has stored",
    "stored": "the test can read what the program has stored",
    "phones": "phones join, as remotes and as players in a group game",
    "theme": "the test can ask which theme the screen is in",
    "panels": "the test chooses the panel's size and which way up it is",
    "second": "a second console can be started within earshot of the first",
    "radios": "Wi-Fi and Bluetooth can be switched on",
    "sound": "a speaker, so a volume to set",
    "unlock": "the lock screen opens by a key held down, as well as by a finger",
}

# How long a screen may take to arrive. A wait on a condition ends as soon as
# it is met, so a generous limit costs nothing when the program keeps up; it
# matters only on a machine busy enough to stretch a frame to a second.
SCREEN_WAIT = 30.0
# The frame budget the firmware paces to: a pause for the screen to settle is
# at least this many seconds and at least as many turns of the program's loop
# as fit in it at this rate, so a busy machine stretches it rather than cuts
# it short.
FRAME = 0.02
# Longest the program may take to answer one round trip, or to start.
ANSWER_WAIT = 60.0
START_WAIT = 300.0
# A console read that changes nothing, needs no PIN and is answered in one
# line: what Console.turn() asks to know the firmware's loop has run.
TURN = "get sound"
IDLE_VIEWS = ("ScreenSaver", "Asleep", "Locked")   # the screens going idle leads to
# The panel going on or off, and when by the program's own clock
# (src/hal/BoardPower.cpp); and for how many seconds a console that is looked
# for rings (ALERT_MS in src/engine/NearbyPlay.h).
PANEL = re.compile(r"^\[display\] (?:wake|sleep) #\d+ at (\d+)ms")
RINGING = 20
# The console's answer: a line of its own, because every line on the port is
# one write (src/engine/ConsoleReply.h, src/hal/PowerLogLine.h), and every
# tool that talks to a console reads it that way.
REPLY = re.compile(r'^((?:ok|err) .*)$')
# An answer inside a log line, straight after one of its closing quotes: a
# line went to the port in pieces again. The answer is still taken, so the
# walk goes on, and the walk fails for it.
JOINED = re.compile(r'^\[.*[^=]"((?:ok|err) .*)$')

# What ends a run wherever it is said: a sanitizer's report, a C++ program's
# last words, a chip's.
TROUBLE = ("THE CHECK DOES NOT WORK", "ERROR: AddressSanitizer", "runtime error:", "pure virtual", "terminate called",
           "Guru Meditation", "abort() was called")


def until(test, limit: float = SCREEN_WAIT) -> bool:
    """Whether `test()` came true within `limit` seconds."""
    end = time.monotonic() + limit
    while not test():
        if time.monotonic() > end:
            return False
        time.sleep(0.02)
    return True


def picture(path: Path) -> tuple[int, int, list[bytes]]:
    """A photograph of the program's frame: its size, and its rows from the
    top, three bytes a pixel, blue first. It is a BMP, or the PPM an emulator
    writes, whose red comes first."""
    raw = path.read_bytes()
    if raw.startswith(b"P6"):
        _, w, h, _ = raw[:40].split(maxsplit=4)[:4]
        w, h = int(w), int(h)
        dots = bytearray(raw[len(raw) - 3 * w * h:])
        dots[0::3], dots[2::3] = dots[2::3], dots[0::3]
        return w, h, [bytes(dots[3 * w * y:3 * w * (y + 1)]) for y in range(h)]
    start, = struct.unpack_from("<I", raw, 10)
    w, h, _, bits = struct.unpack_from("<iiHH", raw, 18)
    step = bits // 8
    pitch = (w * step + 3) & ~3
    rows = []
    for y in range(abs(h)):
        row = raw[start + y * pitch:start + y * pitch + w * step]
        if step == 4:
            three = bytearray(3 * w)
            for at in range(3):
                three[at::3] = row[at::4]
            row = bytes(three)
        rows.append(row)
    return w, abs(h), rows if h < 0 else rows[::-1]


class Driver:
    """One running Braino. A platform's driver starts it, presses, and hands
    every line it says to hear(); the waiting and the asking are the same
    everywhere and are here."""

    platform = ""                    # its name in a run's log and in docs/TESTS.md
    cannot: dict[str, str] = {}      # an ability it lacks: why
    patience = 1                     # how many times longer than on a PC a play may take
    tilts = False                    # it knows which way up it is held, so its header has the rotation lock
    tablet = False                   # the setup asks whether to keep it on Braino (ScreenPin::available())

    dimmed: frozenset[str] = frozenset()   # the games its launcher shows and does not play, by id

    def __init__(self):
        self.state: dict = {"screen": "", "boxes": [], "sel": -1, "placing": 0, "stage": 0, "back": 0, "more": [0, 0]}
        self.size = (320, 240)       # what the screens are laid out on, as the program says
        self.changed = time.monotonic()
        self.turns = 0               # how often the program's loop was waited for: turn()
        self.changes = 0             # walk lines read: a screen that changed and changed back still counts
        self.lines: deque[str] = deque(maxlen=4000)
        self.reply = ""
        self.turning = False
        self.bad: list[str] = []
        self.log = None              # a file every line goes to as well

    @classmethod
    def can(cls, ability: str) -> bool:
        if ability not in ABILITIES:
            raise ValueError(f"no such ability: {ability!r} (tools/driver.py, ABILITIES)")
        return ability not in cls.cannot

    # ------------------------------------------------- what each platform does
    def press(self, key: str, hold: float = 0.07):
        """A key down until the program has read it held, then up until it has
        read it let go, and the screen settled."""
        raise NotImplementedError

    def touch(self, x: float, y: float, hold: float = 0.12):
        """A finger at (x, y), each 0..1 across and down the screen."""
        raise NotImplementedError

    def tap(self, x: int, y: int, hold: float = 0.4):
        """A finger on the glass at pixel (x, y) of the frame."""
        raise NotImplementedError

    def command(self, text: str):
        """A line to the serial console."""
        raise NotImplementedError

    def snap(self) -> Path | None:
        """Photograph the screen now: a file picture() reads, the caller's to
        delete, or None if none came."""
        raise NotImplementedError

    def snap_again(self) -> Path | None:
        """snap(), for a caller that takes one after another and reads each."""
        return self.snap()

    def phone(self):
        """Another phone on the console's page, not paired and with no seat:
        driver_pc.py's Remote, or one that does what it does."""
        raise NotImplementedError

    def ground(self) -> str:
        """What the theme on the screen is drawn on, to compare with another
        answer of this."""
        raise NotImplementedError

    def stopped(self) -> str | None:
        """How the program ended, or None while it runs."""
        raise NotImplementedError

    def restarts(self, act):
        """Do `act`, which makes the program start itself again, and wait
        until it can be pressed once more."""
        raise NotImplementedError

    def kill(self):
        """End the program now, whatever it is doing."""
        raise NotImplementedError

    def stop(self) -> tuple[str | None, list[str]]:
        """End the program as it should be ended: what was wrong with how it
        did, or None, and its last lines."""
        raise NotImplementedError

    # ---------------------------------------------------- the same everywhere
    def hear(self, line: str) -> bool:
        """One line the program said. False when it was only for this file:
        the screen in words, or the answer turn() waits for."""
        at = line.find("[walk] {")
        if at >= 0:
            try:
                self.state = json.loads(line[at + 7:])
                self.changed = time.monotonic()
                self.changes += 1
            except ValueError:
                self.bad.append("unreadable walk line: " + line[:200])
            return False
        answer = REPLY.search(line)
        if not answer:
            answer = JOINED.search(line)
            if answer:
                self.bad.append("a console reply inside a log line: " + line[:200])
        if answer:
            self.reply = answer.group(1)   # the serial console's one-line answer, for ask()
            if self.turning:
                # turn()'s, one a frame: not worth a line of the program's log
                line = line[:answer.start(1)]
                if not line:
                    return False
        self.lines.append(line)
        if self.log:
            self.log.write(line + "\n")
            self.log.flush()
        if any(w in line for w in TROUBLE):
            self.bad.append(line)
        return True

    def settle(self, quiet: float = 0.18, limit: float = 1.5):
        """Until nothing about the screen has changed for `quiet` seconds and
        for as many turns of the program's loop as fit in them at full speed.

        In seconds alone, a busy machine read a screen before it had been
        drawn: the program had not turned once in the pause. The limit, for
        a screen that never stops changing, stretches the same way."""
        turns = max(3, round(quiet / FRAME))
        most = max(1, round(limit / FRAME))
        start = time.monotonic()
        seen, still, done = self.changes, 0, 0
        while True:
            self.turn()
            done += 1
            if self.changes != seen:
                seen, still = self.changes, 0
            else:
                still += 1
                if still >= turns and time.monotonic() - self.changed >= quiet:
                    return
            if done >= most and time.monotonic() - start >= limit:
                return

    def turn(self, times: int = 1):
        """Until the firmware's loop has run once more, `times` over.

        The remote's sync says the host has read a key; the firmware reads
        what the host holds once a loop, at its top (BrainoApp::loop() polls
        the touch first), and the host reads the phone from inside the
        firmware's delay() as well, several times a slow frame. So a key
        down and up within one firmware loop is no press to the firmware,
        even though the host saw both: OK on a tile opened nothing. The
        serial console is answered from that loop, one command a turn, so
        the second of two answers comes from a loop that began after the
        first was asked for -- a whole turn with the key as it was left. A
        walk line is printed before the loop that answers, so by then every
        screen the earlier turn drew has been read too."""
        self.turning = True
        self.turns += times
        try:
            for _ in range(times):
                if not self.ask(TURN).startswith(("ok ", "err ")):
                    raise RuntimeError("the program stopped answering its console")
        finally:
            self.turning = False

    def ask(self, text: str) -> str:
        """A console command, and the reply line it gave (or "")."""
        self.reply = ""
        self.command(text)
        end = time.monotonic() + ANSWER_WAIT
        while time.monotonic() < end and not self.reply and self.stopped() is None:
            time.sleep(0.005)
        return self.reply

    def panel_changes(self) -> list[int]:
        """Every time the panel went on or off, in the program's own ms."""
        return [int(m.group(1)) for m in map(PANEL.match, list(self.lines)) if m]

    def glass(self) -> tuple[int, int, list[bytes]]:
        """The picture on the screen: its size and its rows, as picture()'s."""
        path = self.snap()
        if path is None:
            raise RuntimeError("the program gave no picture of its screen")
        try:
            return picture(path)
        finally:
            path.unlink(missing_ok=True)

    def shot(self, name: str, folder: Path | None):
        """Keep the picture on the screen in `folder`, by the screen's name."""
        if not folder:
            return
        path = self.snap()
        if path is None:
            return
        safe = "".join(c if c.isalnum() else "-" for c in name)
        try:
            shutil.move(path, folder / f"{safe}{path.suffix}")
        except OSError:
            pass
