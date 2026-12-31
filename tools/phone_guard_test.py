#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What a phone may do to the console, and how one gets there, tried on the
PC build (issues 72, 82, 83 and 85), that a player whose phone comes back has
the place it left, and that a network forgotten is a network left (issue 136).

    python3 tools/phone_guard_test.py <braino>
    python3 tools/phone_guard_test.py <braino> --only batch

A phone on the console's network can open its page. Three promises say how
far that goes, and this is the run that proves them (docs/TESTS.md):

  * a phone that has not typed the code the television shows changes nothing
    outside a game: not with a key, a letter, a finger on the touch pad or an
    answer to a quiz, on any screen this visits;
  * three wrong PINs from phones start a 30-second wait in which no phone
    enters or judges a PIN, however the digits are sent. The console's own
    controls are never held up by it;
  * a room playing on its phones keeps the screen saver, sleep and the lock
    screen away, and does not keep an administrator's session open: that ends
    when nobody has been at the console's controls for the idle time.

Another says that there is a way in at all: the card with the code a phone
joins by is on the television for as long as somebody needs it, comes back
when the network it was for has gone, and is worked with whatever the
console has to press. And what a phone may do arrives whole, on a console
too slow to have looked while it was sent: every letter, tap and answer.

The last is about the network itself, and is here because the stand-ins for
a television's radio are. Wi-Fi's Forget and Settings' Reset device leave it,
with nothing of it kept by the program that joins it; and the setup says of
its Wi-Fi what is so.

It starts the program as tools/walk_test.py does -- a test build
(-DBRAINO_TEST_HOOKS=ON), which takes the pairing code it is given -- and
speaks to it as a phone does, over the page's own WebSocket. Every scenario
has a program and a data folder of its own, so none waits for another's 30
seconds. It exits 1 and lists what failed, a sanitizer's report included.
"""
from __future__ import annotations

import argparse
import datetime
import json
import random
import re
import shutil
import socket
import struct
import sys
import tempfile
import time
import traceback
from pathlib import Path
from typing import BinaryIO

sys.path.insert(0, str(Path(__file__).resolve().parent))
import walk_test as wt  # noqa: E402

PANEL = "1280x720"
KEYS = ("up", "down", "left", "right", "ok", "home", "tab", "prev", "next", "back")
WRONG, RIGHT = "1111", "0000"        # 0000 is the PIN every new console has
SYSTEM_APPS = ("about", "nearby", "profiles", "progress", "scores", "settings", "systeminfo", "wifi")
# Things no page sends, which once meant one thing to the check and another to
# the key: refused where it was looked at, pressed where it was used.
MALFORMED = ("key ok 1x", "key ok 10", "key ok 1 ", "key ok  1", "key ok 01", "key ok 2", "key ok +1",
             "key ok", "key okk 1", "key  1", "t d", "t d 500", "t d 500 x", "t d 500 500 9", "t x 5 5", "t")


class Phone(wt.Remote):
    """A phone that keeps what the console last told it, of each kind."""

    def __init__(self, port: int):
        self.told: dict[str, dict] = {}
        self.raw: list[str] = []         # every message, as it came
        super().__init__(port)

    def _read(self):
        buf = b""
        try:
            while True:
                more = self.sock.recv(65536)
                if not more:
                    return
                buf += more
                while len(buf) >= 2:
                    size, at = buf[1] & 0x7F, 2
                    if size == 126:
                        size, at = int.from_bytes(buf[2:4], "big"), 4
                    elif size == 127:
                        size, at = int.from_bytes(buf[2:10], "big"), 10
                    if len(buf) < at + size:
                        break
                    asked = buf[0] & 0x0F == 0x9
                    body, buf = buf[at:at + size], buf[at + size:]
                    if asked:
                        self.answer_ping()
                    if not body.startswith(b"{"):
                        continue
                    msg = json.loads(body)
                    with self.heard:
                        self.told[msg.get("t", "")] = msg
                        self.raw.append(body.decode("utf-8", "replace"))
                        if msg.get("t") == "state":
                            self.stage = msg.get("stage") or {}
                        elif msg.get("t") == "paired":
                            self.paired = True
                        elif msg.get("t") == "you":
                            self.paired = self.paired or bool(msg.get("paired"))
                            self.answers += 1
                        self.heard.notify_all()
        except (OSError, ValueError):
            pass
        finally:
            with self.heard:
                self.open = False
                self.heard.notify_all()

    def state(self, key: str, default=None):
        return self.told.get("state", {}).get(key, default)

    @property
    def seat(self) -> int:
        return self.told.get("you", {}).get("seat", -1)

    def sync(self):
        """As wt.Remote.sync(), and for a phone with a seat too: its hello
        carries the token of the seat it has."""
        with self.heard:
            want = self.answers + 1
        self.send(f"hello {self.told.get('you', {}).get('token', 0)} 0")
        end = time.monotonic() + wt.ANSWER_WAIT
        with self.heard:
            while self.answers < want:
                left = end - time.monotonic()
                if left <= 0 or not self.open:
                    raise RuntimeError("the program stopped answering a phone")
                self.heard.wait(left)


def look(console: wt.Console) -> tuple:
    """What is on the screen: its name, the join card or group game over it,
    which control is selected, and every control with where it is."""
    s = console.state
    return (s["screen"], s["stage"], s["sel"],
            tuple((b["n"], tuple(b["b"])) for b in s["boxes"]))


def told_apart(before: tuple, after: tuple) -> str:
    """How two looks differ, in a line."""
    if before[0] != after[0]:
        return f"the screen went from {before[0]!r} to {after[0]!r}"
    if before[1] != after[1]:
        return f"what covers the screen went from {before[1]} to {after[1]}"
    old, new = [n for n, _ in before[3]], [n for n, _ in after[3]]
    if old != new:
        return f"the controls went from {old[:12]} to {new[:12]}"
    for (name, was), (_, now) in zip(before[3], after[3]):
        if was != now:
            return f"the control {name!r} went from {was} to {now}"
    return f"the selection went from {before[2]} to {after[2]}"


def clocks_own(before: tuple, after: tuple) -> bool:
    """Whether all that changed is a clock drawn on the screen, which turns by
    itself: its cards are boxes with no name. Settings plays the flip clock on
    its Power tab."""
    named = [[b for b in looked[3] if b[0] not in ("", "AM", "PM")] for looked in (before, after)]
    return before[:3] == after[:3] and named[0] == named[1]


def try_everything(console: wt.Console, phone: Phone):
    """All the remote's messages, held long enough for the firmware to read
    them, then what no page would send, then a buzz and every answer. Remove
    is the third control of a player's menu, so the third answer goes first:
    only one answer is taken a round."""
    for key in KEYS:
        phone.send(f"key {key} 1")
    phone.send("t d 500 500")
    phone.sync()
    console.turn(2)
    for key in KEYS:
        phone.send(f"key {key} 0")
    phone.send("t u")
    for line in ("text 0000\n", "del", "enter", *MALFORMED):
        phone.send(line)
    phone.sync()
    console.turn(2)
    phone.send("buzz")
    if phone.state("phase") == "buzz":
        wt.until(lambda: phone.state("phase") == "answering", 3)
    for k in (2, 0, 1, 3):
        phone.send(f"answer {k}")
    phone.send("answer 9")
    phone.send("answer")
    phone.sync()
    console.turn(3)
    console.settle()


class Watched(wt.Walk):
    """The walk's own way round the console, with a phone that has never typed
    the code trying everything on each screen it checks."""

    stranger: Phone | None = None

    def check(self, name: str, header: set[str] | None = None):
        self.where = name
        self.checked += 1
        self.c.settle()
        if self.stranger is None:
            return
        self.c.turn(15)              # the console looks for a quiz every 150 ms
        if self.stranger.state("phase") != "wait":
            self.fail(f"a buzzer round is open ({self.stranger.state('phase')}): its answers press this screen")
        for _ in range(5):
            before = look(self.c)
            try_everything(self.c, self.stranger)
            after = look(self.c)
            if after == before or not clocks_own(before, after):
                break
        if after != before:
            self.fail(f"a phone that never typed the code changed it: {told_apart(before, after)}")
        if self.c.proc.poll() is not None:
            raise RuntimeError(f"the program stopped on {name} (status {self.c.proc.returncode})")


# ---------------------------------------------------------------- the pieces

def ask(walk: wt.Walk, *lines: str):
    for line in lines:
        if not walk.c.ask(line).startswith("ok"):
            walk.fail(f"the cable's {line.split()[0]!r} answered {walk.c.reply!r}")


def on_pad(walk: wt.Walk) -> bool:
    """A PIN pad on a screen that has one: the picker, the setup, Settings."""
    return walk.s["screen"] in ("Profiles", "Setup", "Settings") and \
        all(walk.find(d) >= 0 for d in "0123456789")


def open_pad(walk: wt.Walk) -> bool:
    """The administrator's PIN pad, from the player picker."""
    if walk.s["screen"] != "Profiles":
        walk.home()
        walk.picker()
    walk.choose("Admin")
    if walk.wait(lambda: on_pad(walk), 5.0):
        return True
    walk.fail(f"the administrator's PIN pad did not open (on {walk.s['screen']!r}: {walk.names()[:12]})")
    return False


def centre(box: dict) -> tuple[int, int]:
    b = box["b"]
    return (b[0] + b[2]) // 2, (b[1] + b[3]) // 2


def middle(walk: wt.Walk, name: str, header: bool = False) -> tuple[int, int]:
    at = walk.find(name, header)
    if at < 0:
        raise RuntimeError(f"nothing on {walk.s['screen']!r} is called {name!r}")
    return centre(walk.boxes[at])


def laid_out(console: wt.Console) -> tuple[int, int]:
    """The size the screens are laid out on, which is what a box is in."""
    for line in console.lines:
        m = re.search(r"laid out on (\d+)x(\d+)", line)
        if m:
            return int(m.group(1)), int(m.group(2))
    raise RuntimeError("the program did not say what its screens are laid out on")


def by_touch(walk: wt.Walk, digits: str):
    """A PIN put in with a finger on the phone's touch pad."""
    w, h = laid_out(walk.c)
    for name in (*digits, "OK"):
        if walk.find(name) < 0:
            return
        x, y = middle(walk, name)
        walk.c.touch(x / w, y / h)


def on_the_glass(walk: wt.Walk, digits: str):
    """A PIN put in at the console itself."""
    for name in (*digits, "OK"):
        if walk.find(name) < 0:
            return
        x, y = middle(walk, name)
        walk.c.command(f"@tap {x} {y} 120")
        time.sleep(0.3)
        walk.c.turn(8)
        walk.c.settle()


def typed_out(walk: wt.Walk, keys: int):
    """Until the program has had time to press `keys` characters a phone
    typed, or has left the pad: a key is down for 150 ms and up for 120, and
    for a whole frame of each where one is longer."""
    end = time.monotonic() + keys * 0.3
    turns = 0
    while (time.monotonic() < end or turns < keys * 12) and on_pad(walk):
        walk.c.turn(4)
        turns += 4
    walk.c.settle()


def waiting(phone: Phone) -> int:
    """The seconds left of the wait after three wrong PINs. A phone is told
    them while the pad they are for is up."""
    return int(phone.state("pinWait", 0) or 0)


def start(binary: str, folder: Path, extra: dict | None = None, kind=wt.Walk):
    """The program on `folder`, driven by a paired phone that keeps what it
    is told."""
    console = wt.Console(binary, folder, PANEL, extra={"BRAINO_HOST_COMMANDS": "1", **(extra or {})})
    phone = Phone(console.port)
    phone.sync()
    phone.pair()
    console.remote = phone
    return console, kind(console, None), phone


class Visitor(Phone):
    """A phone that has opened the page and not typed the code."""

    def pair(self):
        pass


def start_unjoined(binary: str, folder: Path):
    """The program on `folder`, with one phone on its page that has not typed
    the code. start()'s types it at once, and the card a console raises at
    start goes with that."""
    console = wt.Console(binary, folder, PANEL, extra={"BRAINO_HOST_COMMANDS": "1"}, phone=Visitor)
    return console, wt.Walk(console, None), console.remote


def stop(console: wt.Console, walk: wt.Walk):
    """End the program. One that does not end cleanly shows its last lines,
    and the sanitizer's word on where it stood if it had to be killed."""
    failed = len(walk.failures)
    tail = wt.stop(console, walk)
    if len(walk.failures) > failed:
        print("\n".join("    " + line[:200] for line in tail), flush=True)


def said(console: wt.Console, words: str) -> bool:
    """Whether the program's log has these words in it."""
    return any(words in line for line in list(console.lines))


def own_key(console: wt.Console, key: str, hold: int = 90):
    """A key of the console's own, not a phone's: a TV remote's, a keyboard's
    or a gamepad's."""
    console.command(f"@key {key} {hold}")
    time.sleep(hold / 1000)
    console.turn(4)
    console.settle()


# ------------------------------------------------------------- the scenarios

def unpaired(binary: str, tmp: Path) -> list[str]:
    """A phone that never types the code: the first-time setup, the player
    picker, the PIN pads, a player's menu and what it opens, every tab of
    Settings, every system app, every launcher page, Carry on? -- and a real
    quiz, where its answer still counts."""
    console, walk, _ = start(binary, tmp / "new", kind=Watched)
    try:
        stranger = Phone(console.port)
        stranger.sync()
        stranger.send("party 1")
        wt.until(lambda: stranger.state("party"), 10)
        wt.until(lambda: console.state["stage"] == 1, 5)      # the join card it brings up
        stranger.send("name Zoe")
        wt.until(lambda: stranger.seat >= 0, 10)
        if stranger.seat < 0 or not stranger.state("party"):
            walk.fail(f"the phone could not join the group (told {stranger.told.get('you')})")
        for _ in range(3):
            if console.state["stage"] == 0:
                break
            console.press("back")
            walk.wait(lambda: console.state["stage"] == 0, 2)
        walk.stranger = stranger
        walk.setup()
        walk.home()
        walk.check("Launcher as Guest")
        walk.be("Admin", admin=True)
        walk.settings()
        walk.players()
        walk.at("Every system app")
        for app in SYSTEM_APPS:
            console.command(f"@open {app}")
            if not walk.wait(lambda: walk.s["screen"] != "Launcher", 10):
                walk.fail(f"@open {app} opened nothing")
                continue
            for tab in range(max(1, sum(n == "tab" for n in walk.names()))):
                walk.check(f"{app}, tab {tab + 1}")
                if walk.find("tab") >= 0:
                    console.press("tab")
            walk.home()
        walk.at("Every launcher page")
        for page, _ in walk.pages():
            walk.check(f"Launcher page {page}")
        a_quiz(walk, stranger)
        walk.where = "The players at the end"
        ask(walk, "unlock 0000")
        if 'Ann"' not in console.ask("profiles"):
            walk.fail(f"the player added on the way is gone: {console.reply!r}")
        ask(walk, "lock")
    except Exception as error:      # said, and the rest still runs
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    stop(console, walk)
    return walk.failures


def buzz_and_answer(walk: Watched, stranger: Phone) -> bool:
    """Once a round is open: a buzz, which makes it the phone's to answer,
    and an answer."""
    console = walk.c
    if not walk.wait(lambda: stranger.state("phase") == "buzz", 20):
        walk.fail(f"no buzzer round opened in a quiz (phase {stranger.state('phase')!r}, on {walk.s['screen']!r})")
        return False
    before = look(console)
    stranger.send("buzz")
    if not walk.wait(lambda: stranger.state("phase") == "answering" and stranger.state("mine"), 10):
        walk.fail(f"a buzz did not make it the phone's to answer (phase {stranger.state('phase')!r})")
        return False
    if look(console) != before:
        walk.fail(f"a buzz changed the screen: {told_apart(before, look(console))}")
    stranger.send("answer 1")
    if not walk.wait(lambda: stranger.state("phase") == "answered", 10):
        walk.fail(f"the phone's answer was not taken (phase {stranger.state('phase')!r})")
        return False
    return True


def a_quiz(walk: Watched, stranger: Phone):
    """The one place an unpaired phone's answer is a press: a quiz a group is
    playing. And not on Carry on?, which stands in front of the same game."""
    console = walk.c
    walk.at("A quiz a group plays")
    walk.home()
    console.command("@open space")
    walk.wait_screen("Space")
    walk.wait(lambda: stranger.state("phase") == "buzz", 20)
    # An answer is marked, with every button where it was, and the next moves
    # on to another question: other words on them.
    question = [name for name, _ in look(console)[3]]
    for _ in range(5):
        if not buzz_and_answer(walk, stranger):
            return
        if walk.wait(lambda: [name for name, _ in look(console)[3]] != question, 3):
            break
    else:
        walk.fail("five answers in a quiz pressed nothing")
        return
    # Home with an answer on show, and the way back in: Carry on? is the
    # runtime's, not the game's.
    for _ in range(3):
        if not buzz_and_answer(walk, stranger):
            return
        console.turn(10)
        console.press("home")
        walk.wait_screen("Launcher")
        console.command("@open space")
        if walk.wait(lambda: walk.find("New game") >= 0, 5):
            walk.wait(lambda: stranger.state("phase") == "wait", 5)
            walk.check("Carry on?")
            break
    else:
        walk.fail(f"the game was not asked about on the way back ({walk.names()[:12]})")
    walk.home()


def three(binary: str, tmp: Path) -> list[str]:
    """Three wrong PINs, each put in another way: the wait starts, for the
    cable too; the right PIN is refused in it by keys, by touch and by keys no
    page sends; the console's own controls are not held up; and once it is
    over the phone's right PIN is taken."""
    console, walk, phone = start(binary, tmp / "three")
    try:
        walk.at("Three wrong PINs from a phone")
        open_pad(walk)
        walk.pin(WRONG)
        by_touch(walk, WRONG)
        if waiting(phone):
            walk.fail("two wrong PINs started the wait")
        phone.send(f"text {WRONG}\n")
        if not walk.wait(lambda: waiting(phone) > 0, 15):
            walk.fail("three wrong PINs from a phone did not start the wait")
        if not console.ask("unlock 0000").startswith("err lockout"):
            walk.fail(f"the cable took a PIN in the phones' wait: {console.reply!r}")
        walk.pin(RIGHT)
        by_touch(walk, RIGHT)
        phone.send(f"text {RIGHT}\n")
        typed_out(walk, 5)
        if not on_pad(walk):
            walk.fail(f"the right PIN was taken from a phone during the wait (on {walk.s['screen']!r})")
        for ok in MALFORMED[:4]:
            if not on_pad(walk):
                break
            walk.go("0")
            for _ in range(4):
                press_oddly(console, phone, ok)
            walk.go("OK")
            press_oddly(console, phone, ok)
            walk.wait(lambda: not on_pad(walk), 1.0)
            if not on_pad(walk):
                walk.fail(f"{ok!r} pressed the pad's keys during the wait: the PIN was taken")
        if not waiting(phone):
            walk.fail("the wait was over before the console's own keys were tried")
        walk.where = "The console's own controls, during the wait"
        if on_pad(walk) or open_pad(walk):
            on_the_glass(walk, RIGHT)
            if not walk.wait_screen("Launcher", limit=5):
                walk.fail("the right PIN at the console itself was refused in the phones' wait")
        walk.where = "After the wait"
        open_pad(walk)
        walk.wait(lambda: waiting(phone) == 0, 45)
        walk.pin(RIGHT)
        if not walk.wait_screen("Launcher", limit=10):
            walk.fail("the right PIN from a phone was refused after the wait")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    stop(console, walk)
    return walk.failures


def press_oddly(console: wt.Console, phone: Phone, message: str):
    """A key message no page sends, held as a press is and let go properly."""
    phone.send(message)
    phone.sync()
    console.turn(2)
    phone.send("key ok 0")
    phone.sync()
    console.turn(2)


def batch(binary: str, tmp: Path) -> list[str]:
    """Six PINs in one message, the right one last: the first is judged and
    counted, and the rest are never typed."""
    console, walk, phone = start(binary, tmp / "batch")
    try:
        walk.at("Many PINs in one message")
        open_pad(walk)
        pins = "".join(f"{d * 4}\n" for d in "12345") + RIGHT + "\n"
        phone.send("text " + pins)
        typed_out(walk, len(pins))
        if not on_pad(walk):
            walk.fail(f"the sixth PIN of one message was judged, and right (on {walk.s['screen']!r})")
            return walk.failures
        walk.pin(WRONG)
        walk.pin(WRONG)
        if not walk.wait(lambda: waiting(phone) > 0, 5):
            walk.fail("the PINs of one message were not counted")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def early(binary: str, tmp: Path) -> list[str]:
    """PINs sent in the same breath as the OK that opens the pad, behind
    spaces the picker drops one at a time: nothing sent before the pad was up
    is typed on it."""
    console, walk, phone = start(binary, tmp / "early")
    try:
        walk.at("PINs sent before the pad is up")
        if walk.s["screen"] != "Profiles":
            walk.home()
            walk.picker()
        walk.go("Admin")
        pins = "1111\n2222\n3333\n" + RIGHT + "\n"
        phone.send("key ok 1")
        phone.send("text " + " " * (64 - len(pins)) + pins)
        phone.sync()
        console.turn(2)
        phone.send("key ok 0")
        if not walk.wait(lambda: on_pad(walk), 5):
            walk.fail(f"the pad did not open (on {walk.s['screen']!r})")
        typed_out(walk, len(pins))
        if not on_pad(walk):
            walk.fail(f"PINs sent before the pad was up were typed on it, the right one too (on {walk.s['screen']!r})")
            return walk.failures
        # And none of them uncounted: two wrong ones do not make three.
        walk.pin(WRONG)
        walk.pin(WRONG)
        walk.pin(WRONG)
        if not walk.wait(lambda: waiting(phone) > 0, 5):
            walk.fail("three wrong PINs after them did not start the wait")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def gate(binary: str, tmp: Path) -> list[str]:
    """The other pad that asks for the administrator's PIN: the first-time
    setup, started again after a PIN was chosen. The same rules hold on it."""
    chosen = "".join(random.sample("23456789", 4))       # never the wrong ones, never printed
    folder = tmp / "gate"
    shutil.rmtree(folder)               # a console nobody has set up
    console, walk, phone = start(binary, folder)
    try:
        walk.at("A PIN chosen in the setup")
        walk.wait_screen("Setup", limit=wt.START_WAIT)
        for _ in range(12):
            if walk.find("Choose a PIN") >= 0:
                break
            if not walk.choose(next((n for n in ("Start", "Next", "Skip") if walk.find(n) >= 0), "Next")):
                break
        walk.choose("Choose a PIN")
        for _ in range(2):              # once, and once more to be sure of it
            walk.wait(lambda: on_pad(walk), 5)
            walk.pin(chosen)
        if not walk.wait(lambda: walk.s["screen"] == "Setup" and not on_pad(walk), 5):
            walk.fail(f"the setup did not take a PIN and go on (on {walk.s['screen']!r}: {walk.names()[:12]})")
        stop(console, walk)
        found = walk.failures

        console, walk, phone = start(binary, folder)
        walk.failures = found
        walk.at("The setup asks for the PIN to carry on")
        walk.wait_screen("Setup", limit=wt.START_WAIT)
        if not walk.wait(lambda: on_pad(walk), 10):
            walk.fail(f"the setup carried on without the PIN ({walk.names()[:12]})")
            return walk.failures
        stranger = Phone(console.port)
        stranger.sync()
        before = look(console)
        try_everything(console, stranger)
        if look(console) != before:
            walk.fail(f"a phone that never typed the code changed it: {told_apart(before, look(console))}")
        pins = f"{WRONG}\n" * 5 + chosen + "\n"
        phone.send("text " + pins)
        typed_out(walk, len(pins))
        if not on_pad(walk):
            walk.fail("the sixth PIN of one message was judged, and right")
            return walk.failures
        walk.pin(WRONG)
        by_touch(walk, WRONG)
        if not walk.wait(lambda: waiting(phone) > 0, 5):
            walk.fail("three wrong PINs on the setup's pad did not start the wait")
        walk.pin(chosen)
        phone.send(f"text {chosen}\n")
        typed_out(walk, 5)
        if not on_pad(walk):
            walk.fail("the right PIN was taken from a phone during the wait")
            return walk.failures
        on_the_glass(walk, chosen)
        if not walk.wait(lambda: walk.s["screen"] == "Setup" and not on_pad(walk), 5):
            walk.fail("the right PIN at the console itself did not carry the setup on in the phones' wait")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def queued(binary: str, tmp: Path) -> list[str]:
    """Presses sent before the third wrong PIN is judged and still waiting for
    a frame when it is, every frame slowed: one that judges it, then an arrow
    to 0, four OKs, the arrow back and OK, all at once and in order."""
    return still_waiting(binary, tmp / "queued", at_once=True)


def late(binary: str, tmp: Path) -> list[str]:
    """The same, with the OKs sent before the wait and the arrows during it. A
    press is down for a frame and up for one, and eight can wait: one judges,
    four are 0000 and the next is OK."""
    return still_waiting(binary, tmp / "late", at_once=False)


def still_waiting(binary: str, folder: Path, at_once: bool) -> list[str]:
    console, walk, phone = start(binary, folder, extra={"BRAINO_SLOW_FRAME_MS": "250"})

    def tap(key: str, times: int = 1):
        for _ in range(times):
            phone.send(f"key {key} 1")
            phone.send(f"key {key} 0")

    try:
        walk.at("Presses still queued when the wait starts")
        for _ in range(2):              # two of the three from the cable: one count
            if not console.ask(f"unlock {WRONG}").startswith("err"):
                walk.fail(f"the cable took a wrong PIN: {console.reply!r}")
        open_pad(walk)
        walk.go(WRONG[0])
        for _ in WRONG:
            console.press("ok")
        walk.go("OK")
        if at_once:
            for key, times in (("ok", 1), ("left", 1), ("ok", 4), ("right", 1), ("ok", 1)):
                tap(key, times)
        else:
            tap("ok", 8)
        if not wt.until(lambda: waiting(phone) > 0, 15):
            walk.fail("the third wrong PIN did not start the wait")
        if at_once:
            console.turn(24)
        else:
            for key, turns in (("left", 9), ("right", 8)):
                tap(key)
                console.turn(turns)
        console.settle()
        if not on_pad(walk):
            walk.fail(f"presses queued before the wait put in the right PIN during it (on {walk.s['screen']!r})")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    stop(console, walk)
    return walk.failures


def slow(binary: str, tmp: Path) -> list[str]:
    """A console with frames 300 ms longer, so that 150 ms by the clock falls
    between two of them. A PIN typed on a phone in one go, the same PIN tapped
    on its touch pad in one go, a name typed with the join card over the
    screen's keyboard, and a group's answers to a quiz all arrive whole."""
    console, walk, phone = start(binary, tmp / "slow", extra={"BRAINO_SLOW_FRAME_MS": "300"})

    def taken(how: str):
        if not walk.wait(lambda: walk.s["screen"] == "Launcher", 25):
            walk.fail(f"the right PIN did not come out right, {how} (on {walk.s['screen']!r})")
        elif not is_admin(walk):
            walk.fail(f"the right PIN, {how}, did not make it the administrator's")

    try:
        walk.at("A PIN typed on a phone")
        if open_pad(walk):
            for digit in RIGHT:
                phone.send(f"text {digit}")
            phone.send("enter")
            taken("typed")

        walk.be("Guest")
        walk.at("A PIN tapped on the touch pad")
        if open_pad(walk):
            w, h = laid_out(console)
            for name in (*RIGHT, "OK"):
                x, y = middle(walk, name)
                there = f"t d {round(x * 1000 / w)} {round(y * 1000 / h)}"
                for line in (there, there, "t u"):      # as the page sends a quick tap
                    phone.send(line)
            taken("tapped")

        walk.at("A name typed on a phone")
        walk.home()
        walk.picker()
        player = next(n for n in walk.names(False) if n and n not in ("Admin", "Guest", "Add Player", "Done"))
        pencil = walk.pencil(player)
        if not pencil:
            walk.fail(f"no pencil beside {player} ({walk.names()})")
            return walk.failures
        walk.go(pencil)
        console.press("ok", 0.12)
        if walk.find("Cancel") < 0:                      # the PIN is asked for every time
            walk.pin(RIGHT)
        walk.choose("Rename")
        # Asked for by any phone, the card is over the keys: none of what is
        # typed is a press on it.
        for line in ("show", *["del"] * 3, *(f"text {letter}" for letter in "Balloon"), "enter"):
            phone.send(line)
        if not walk.wait(lambda: walk.find("Add Player") >= 0, 40):
            walk.fail(f"the name was never entered (on {walk.names()[:12]})")
        ask(walk, "unlock 0000")
        if '"Balloon"' not in console.ask("profiles"):
            walk.fail(f"'Balloon' came out as something else: {console.reply!r}")
        ask(walk, "lock")

        walk.at("A quiz a group plays")
        walk.home()
        player = seated(walk, 1)[0]
        player.send("party 1")
        walk.wait(lambda: player.state("party") and walk.s["stage"] == 1, 10)
        own_key(console, "back")                         # the join card that comes with it
        console.command("@open space")
        walk.wait_screen("Space")
        # An answer is marked, and the next moves on to another question: four
        # that arrive show three of them, and one lost shows two.
        questions: list[list[str]] = []
        for _ in range(4):
            if not buzz_and_answer(walk, player):
                break
            walk.wait(lambda: player.state("phase") != "answered", 10)
            if walk.names(False) not in questions:
                questions.append(walk.names(False))
        if len(questions) != 3:
            walk.fail(f"four answers in a quiz went through {len(questions)} questions, not 3")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    stop(console, walk)
    return walk.failures


def editing(binary: str, tmp: Path) -> list[str]:
    """Issue 188: a phone's remote edits nobody without the PIN, and neither
    Set up again nor Change admin PIN opens without it. With the
    administrator in use, a pencil pressed from a phone by key or by touch
    brings the PIN pad, never a player's menu; with a player in use the
    picker has no pencil and no Add Player, and a touch where they stood, or
    a letter typed, change nothing the cable can see."""
    console, walk, phone = start(binary, tmp / "editing")
    try:
        walk.at("The administrator's picker, from a phone")
        if not open_pad(walk):
            return walk.failures
        walk.pin(RIGHT)
        walk.wait_screen("Launcher")
        walk.home()
        walk.picker()
        spots = [walk.pencil("Ben"), walk.pencil("Admin")]
        add = walk.find("Add Player")
        if None in spots or add < 0:
            walk.fail(f"the administrator has no pencils or no Add Player ({walk.names()})")
            return walk.failures
        spots.append(walk.boxes[add]["b"])
        w, h = laid_out(console)
        for way in ("keys", "touch"):
            for spot in spots:
                walk.press_box(way, spot)
                if not on_pad(walk) or walk.find("Remove") >= 0 or walk.find("Q") >= 0:
                    walk.fail(f"a pencil or Add Player by the phone's {way} opened "
                              f"{walk.names()[:12]} without the PIN")
                    return walk.failures
                walk.c.press("back")
                walk.wait(lambda: walk.find("Guest") >= 0, 3.0)
        walk.at("A player's picker, from a phone")
        walk.choose("Ben")
        walk.wait_screen("Launcher")
        walk.home()
        walk.picker()
        if walk.find("Add Player") >= 0 or walk.pencil("Ben") or walk.pencil("Admin"):
            walk.fail(f"Ben's picker has a pencil or Add Player ({walk.names()})")
        for spot in spots:
            walk.press_box("touch", spot)
            phone.send("text Z")         # a letter typed; Enter would choose the bubble the ring is on
            walk.c.settle(0.4)
            # Now a player's own cell may reach there (issue 187): choosing a player,
            # or the pad that asks for the administrator's PIN, is all it may do.
            if walk.find("Remove") >= 0 or walk.find("Q") >= 0 or "gear" in walk.names(True):
                walk.fail(f"a phone's touch where a pencil stood opened {walk.names()[:12]} for Ben")
                break
            if on_pad(walk):
                walk.c.press("back")
                walk.wait(lambda: walk.find("Guest") >= 0, 3.0)
            elif walk.s["screen"] != "Profiles":
                walk.home()
                walk.picker()
        walk.at("Settings' PINs, from a phone")
        walk.be("Admin", admin=True)
        if walk.admin_tab("Set up again"):
            walk.choose("Set up again")
            if not walk.wait_screen("Setup") or not on_pad(walk):
                walk.fail(f"Set up again from a phone opened with no PIN ({walk.names()[:12]})")
            walk.choose("Close")
            walk.wait_screen("Settings")
            walk.choose("Change admin PIN")
            for _ in range(2):          # the new PIN's pad would store this
                for line in ("text 2", "text 4", "text 6", "text 8", "enter"):
                    phone.send(line)
                walk.c.settle(1.5)
            walk.c.press("back")
            if not console.ask("unlock 0000").startswith("ok"):
                walk.fail(f"a phone changed the PIN without the present one: {console.reply!r}")
            ask(walk, "lock")
        ask(walk, "unlock 0000")
        names = re.findall(r'\bp\d="([^"]*)"', console.ask("profiles"))
        ask(walk, "lock")
        if any(n not in ("Admin", "Ben") for n in names):
            walk.fail(f"a phone changed the players: {console.reply!r}")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    stop(console, walk)
    return walk.failures


def codes(binary: str, tmp: Path) -> list[str]:
    """The television's code: three wrong ones, from two phones between them,
    and even the right one waits; and a phone that never got it right still
    presses nothing."""
    console, walk, _ = start(binary, tmp / "codes")
    try:
        walk.at("Three wrong pairing codes")
        first, second = Phone(console.port), Phone(console.port)
        wrong = [c for c in ("0000", "1111", "2222", "3333") if c != wt.PAIRING_CODE]
        first.send(f"pair {wrong[0]}")
        first.sync()
        second.send(f"pair {wrong[1]}")
        second.sync()
        first.send(f"pair {wrong[2]}")
        first.sync()
        if not walk.wait(lambda: first.state("pairWait", 0) and second.state("pairWait", 0), 5):
            walk.fail("three wrong codes started no wait")
        for phone in (first, second):
            phone.send(f"pair {wt.PAIRING_CODE}")
            phone.sync()
            if phone.paired:
                walk.fail("the right code was taken during the wait for wrong ones")
        before = look(console)
        try_everything(console, second)
        if look(console) != before:
            walk.fail(f"a phone still waiting changed the screen: {told_apart(before, look(console))}")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    stop(console, walk)
    return walk.failures


def seat(binary: str, tmp: Path) -> list[str]:
    """A player whose phone is back on a new connection while the console
    still holds the old one, as when the phone fell asleep or its Wi-Fi went:
    the old one closing takes neither the seat nor the lead from it. Once the
    new one closes too, the next player leads."""
    console, walk, _ = start(binary, tmp / "seat")
    try:
        walk.at("A phone back before its old connection closes")
        first, other = seated(walk, 2)
        back = Phone(console.port)
        back.sync()
        back.send(f"hello {first.told['you']['token']} 0")      # its page kept the token
        if not walk.wait(lambda: back.seat == first.seat >= 0, 10):
            walk.fail(f"it came back on seat {back.seat}, and had {first.seat}")
        back.send("pick map")
        if not walk.wait(lambda: back.stage.get("mode") == "lobby" and back.stage.get("leader"), 10):
            walk.fail(f"it does not lead the game it picked: {json.dumps(back.stage)[:200]}")
        first.sock.shutdown(socket.SHUT_RDWR)       # close() leaves it open while it is read
        if wt.until(lambda: not back.stage.get("leader"), 5):
            walk.fail(f"the lead went to {back.stage.get('leaderName')} as the old connection closed")
        back.sock.shutdown(socket.SHUT_RDWR)
        if not walk.wait(lambda: other.stage.get("leader"), 10):
            walk.fail(f"the lead stayed with {other.stage.get('leaderName')}, who has no phone here now")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def gone(binary: str, tmp: Path) -> list[str]:
    """The leading phone runs out of battery: its connection stays open and
    nobody answers on it. Within half a minute the next player leads. When it
    is back it has its seat and the lead again; a phone that answers keeps
    its place all along."""
    console, walk, _ = start(binary, tmp / "gone")
    try:
        walk.at("The leading phone is gone without a word")
        first, other = seated(walk, 2)
        first.send("pick map")
        if not walk.wait(lambda: first.stage.get("leader"), 10):
            walk.fail("the first phone seated does not lead")
        first.deaf = True
        since = time.monotonic()
        if not wt.until(lambda: other.stage.get("leader"), 40):
            walk.fail(f"after 40 s the lead is still {other.stage.get('leaderName')}'s, whose phone is gone")
        elif time.monotonic() - since < 12:
            walk.fail("a phone that was silent for a moment lost the lead")
        print(f"   the lead went on after {time.monotonic() - since:.0f} s", flush=True)
        if not other.open or other.seat != 1:
            walk.fail("the phone that answers lost its place")
        back = Phone(console.port)
        back.sync()
        back.send(f"hello {first.told['you']['token']} 0")
        if not walk.wait(lambda: back.seat == first.seat >= 0 and back.stage.get("leader"), 10):
            walk.fail(f"back, it is on seat {back.seat} and had {first.seat}: {json.dumps(back.stage)[:200]}")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def card(binary: str, tmp: Path) -> list[str]:
    """The join card. One the console raises at start, where a phone may be
    all there is to press with, is up until a phone uses the console, and the
    console stays awake for it: past the idle time and past the time to sleep
    after that, since a console that sleeps shows no card. A phone that has not
    typed the code does not end it. Once one has, the card goes and the console
    goes idle as any other. One asked for is worked with the console's own
    keys: an arrow leaves it up, OK on Group games opens them, and a key that
    is not the card's puts it away and does nothing else."""
    console, walk, phone = start_unjoined(binary, tmp / "card")
    try:
        walk.at("The card a console raises at start")
        ask(walk, "unlock 0000", "set saver 30", "set sleep 15", "lock")
        if not walk.wait(lambda: console.state["stage"] == 1, 15):
            walk.fail("no card came up")
        began = time.monotonic()
        if wt.until(lambda: console.state["stage"] == 0 or console.state["screen"] in wt.IDLE_VIEWS, 60):
            what = "the card went" if console.state["stage"] == 0 else f"the console went idle ({console.state['screen']})"
            walk.fail(f"{what} after {time.monotonic() - began:.0f} s, before a phone had used the console")
        else:
            phone.send(f"pair {next(c for c in ('1111', '2222') if c != wt.PAIRING_CODE)}")
            phone.sync()
            console.turn(10)
            if console.state["stage"] == 0:
                walk.fail("a wrong code put it away")
        wt.Remote.pair(phone)
        if not walk.wait(lambda: console.state["stage"] == 0, 5):
            walk.fail("it stayed once a phone had typed the code")
        if not walk.wait(lambda: console.state["screen"] in wt.IDLE_VIEWS, 45):
            walk.fail("the console was kept awake with no card to be awake for")
        walk.unlock()
        ask(walk, "unlock 0000", "set saver 300", "set sleep 60", "lock")

        walk.at("A card asked for, and the console's own keys")
        walk.home()
        walk.go("phone", True)
        own_key(console, "a", 120)
        if not walk.wait(lambda: console.state["stage"] == 1, 5):
            walk.fail("OK on the phone control brought up no card")
            return walk.failures
        for key in ("left", "right", "left", "left"):
            own_key(console, key)
            if console.state["stage"] == 0:
                walk.fail(f"{key} put it away, so its own buttons cannot be reached")
                return walk.failures
        left = min(range(len(walk.boxes)), key=lambda i: walk.boxes[i]["b"][0])
        if walk.s["sel"] != left:
            walk.fail(f"the arrows did not reach its first button (on {walk.s['sel']} of {len(walk.boxes)})")
        own_key(console, "a", 120)
        if not walk.wait(lambda: phone.state("party") and console.state["stage"] == 1, 5):
            walk.fail("OK on Group games did not open them")
        for _ in range(3):
            if console.state["stage"] == 0:
                break
            own_key(console, "back")

        sound = console.ask("get sound")
        walk.go("phone", True)
        own_key(console, "a", 120)
        walk.wait(lambda: console.state["stage"] == 1, 5)
        own_key(console, "mute")
        if not walk.wait(lambda: console.state["stage"] == 0, 5):
            walk.fail("Mute left the card up")
        if console.ask("get sound") != sound:
            walk.fail("the key that put the card away also did its own job")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


# A console on a television that may make a network of its own, and a radio
# that only pretends (as in test/host/own_network_join_test.cpp): its station
# is on a network while the file `joined` is there, and what stands in for the
# image's braino-hotspot takes the password it is handed and does nothing.
TV_PROFILE = """name = Television console (phone_guard_test)
match = braino,phone-guard-test
display = hdmi
controls = attached
hotspot = yes
"""
PRETEND = {
    "wpa_cli": """#!/bin/sh
cd "${0%/*}" || exit 1
case "$3" in
ping) echo PONG ;;
status) if [ -e joined ]; then echo wpa_state=COMPLETED; echo ssid=home; else echo wpa_state=DISCONNECTED; fi ;;
*) echo OK ;;
esac
""",
    "ip": "#!/bin/sh\nexit 0\n",
    "iw": "#!/bin/sh\nexit 0\n",
    "braino-hotspot": '#!/bin/sh\n[ "$1" = start ] && IFS= read -r PASS\nexit 0\n',
}


def pretend_radio(folder: Path, **instead: str) -> dict:
    """The stand-ins in `folder`, the station on a network, and what the
    program is told so that it uses them."""
    folder.mkdir()
    for name, text in {**PRETEND, **instead}.items():
        (folder / name).write_text(text, encoding="utf-8")
        (folder / name).chmod(0o755)
    (folder / "joined").touch()
    (folder / "console.conf").write_text(TV_PROFILE, encoding="utf-8")
    return {"PATH": str(folder), "BRAINO_WIFI_IFACE": "lo", "BRAINO_CONSOLE_PROFILE": str(folder / "console.conf"),
            "BRAINO_HOTSPOT_SCRIPT": str(folder / "braino-hotspot")}


def moved(binary: str, tmp: Path) -> list[str]:
    """The network phones use goes while the console is on. The station is on
    none, and its address stays, as a lease does when a router is switched
    off: the console looks again, makes a network of its own and puts the card
    up with the new code. A key of the console's own then only puts the card
    away, though the selector is on a game under it."""
    radio = tmp / "radio"
    console, walk, _ = start(binary, tmp / "moved", extra=pretend_radio(radio))
    try:
        walk.at("The network phones use, gone")
        if not wt.until(lambda: said(console, "[hotspot] none needed"), 30):
            walk.fail("the console did not take the network it is on")
            return walk.failures
        walk.home()
        tile = next(b["b"] for b in walk.boxes if not b["h"])
        walk.go(tile)
        console.turn(200)               # looked at while the station was on it
        time.sleep(4)
        (radio / "joined").unlink()
        if not wt.until(lambda: said(console, "[phones] the network changed"), 40):
            walk.fail("the console went on giving phones a network it is no longer on")
            return walk.failures
        if not wt.until(lambda: said(console, "[hotspot] up"), 20):
            walk.fail("it made no network of its own")
        if not walk.wait(lambda: console.state["stage"] == 1, 10):
            walk.fail("no card came up with the new code")
            return walk.failures
        own_key(console, "a", 120)
        if not walk.wait(lambda: console.state["stage"] == 0, 5):
            walk.fail("OK on the console itself left the card up")
        console.turn(20)
        console.settle()
        if walk.s["screen"] != "Launcher":
            walk.fail(f"the OK that put the card away opened what was under it ({walk.s['screen']!r})")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


# wpa_supplicant as it is: what it was told of a network (`known`) stays with
# it when the program that told it starts again, and it is on that network
# (`joined`) from then on, unless the network is `far`. It finds four: beside
# buttons the selector takes three rows or fewer for something to look at.
KEEPS = """#!/bin/sh
cd "${0%/*}" || exit 1
case "$3" in
ping) echo PONG ;;
status)
    if [ -e joined ]; then
        name=
        read -r name < joined
        case "$name" in 73686f70|73686F70) name=shop ;; *) name=attic ;; esac
        echo wpa_state=COMPLETED
        echo "ssid=$name"
    elif [ -e known ] && [ -e wrong ]; then echo wpa_state=4WAY_HANDSHAKE
    else echo wpa_state=SCANNING
    fi ;;
list_networks) echo "network id / ssid / bssid / flags"; [ ! -e known ] || printf '0\\tattic\\tany\\t[CURRENT]\\n' ;;
scan_results)
    echo "bssid / frequency / signal level / flags / ssid"
    for name in attic shop cafe hall; do printf 'any\\t2412\\t-40\\t[ESS]\\t%s\\n' "$name"; done ;;
add_network) echo 0 ;;
set_network) [ "$5" != ssid ] || echo "$6" > wanted; echo OK ;;
select_network)
    name=
    : > known
    read -r name < wanted
    [ -e far ] || [ -e wrong ] || echo "$name" > joined
    echo OK ;;
remove_network) /bin/rm -f known joined; echo OK ;;
disconnect) /bin/rm -f joined; echo OK ;;
*) echo OK ;;
esac
"""


def in_settings(walk: wt.Walk, name: str) -> bool:
    """Settings, as the administrator, on the tab that has the control `name`."""
    walk.home()
    walk.choose("gear", True)
    if not walk.wait_screen("Settings"):
        return False
    for _ in range(sum(n == "tab" for n in walk.names())):
        if walk.find(name) >= 0:
            return True
        walk.c.press("tab")
    walk.fail(f"no tab of Settings has {name!r}")
    return False


def asked_first(walk: wt.Walk, limit: float = 3) -> bool:
    """The console asks before it takes a network from the phones on it."""
    return walk.wait(lambda: walk.find("Not now") >= 0, limit)


def join_attic(walk: wt.Walk, answer: str = "JOIN") -> bool:
    """From Wi-Fi's first page: the scan, the network `attic`, which asks for
    no password, and JOIN. Then, where a phone is on the network that goes for
    it, the `answer` to the question; "" leaves that up."""
    walk.choose("Scan Wi-Fi")
    if not walk.wait(lambda: walk.find("attic") >= 0, 30):
        walk.fail(f"the scan does not list the network ({walk.names()})")
        return False
    if not (walk.choose("attic") and walk.choose("JOIN")):
        return False
    return not asked_first(walk) or not answer or walk.choose(answer)


def forgotten(binary: str, tmp: Path) -> list[str]:
    """Forget, then Reset device, each on a television that is on a Wi-Fi
    network. What joined it for Braino goes on running and has to be off it,
    with nothing of it kept; the setup says there is none, and the console
    makes its own for phones. A network chosen in the setup and left before it
    is joined is set up and not connected, and then, by itself, connected and
    saved. What the settings and a practice file held before is overwritten each
    time: a file kept open can be read when its name has gone."""
    radio, data = tmp / "radio-kept", tmp / "forgotten"
    extra = {**pretend_radio(radio, wpa_cli=KEEPS), "BRAINO_WORDS_LOG": "1"}
    joined, known, far = (radio / name for name in ("joined", "known", "far"))
    joined.unlink()
    console, walk, _ = start(binary, data, extra=extra)

    def saved() -> bool:
        return "\twifiSsid\t" in (data / "nvs.txt").read_text(encoding="utf-8")

    def on_it() -> bool:
        return walk.wait(lambda: joined.exists() and saved(), 30)

    def off_it() -> bool:
        return wt.until(lambda: not joined.exists() and not known.exists(), 15)

    def kept_open() -> list[BinaryIO]:
        return [path.open("rb") for path in (data / "nvs.txt", *(data / "files").glob("*"))]

    def overwritten(files: list[BinaryIO]) -> bool:
        return not any(any(file.read()) for file in files)

    def says(words: str, limit: float) -> bool:
        return walk.wait(lambda: words in console.words, limit)

    def found() -> int:
        return sum("[hotspot] none needed" in line for line in list(console.lines))

    def card_away(before: int) -> bool:
        """The console has said where phones find it on the network it joined
        (`before`: how often it had said so), and the card it then puts up by
        itself has gone again, to a phone's use of the console.

        The network phones use is looked at every three seconds, so the card
        comes up some time after the network is joined and saved, over
        whatever is up by then, and a paired phone's next word puts it away.
        Gone on from at once, the walk met it by chance: on the launcher there
        was no gear, only the card's two buttons, or the selector started
        again under an arrow. It may have come and gone already, under the
        release of the press that joined; then nothing is waited for long."""
        if not wt.until(lambda: found() > before, 30):
            walk.fail("the console never said where phones find it on the network it joined")
            return False
        walk.wait(lambda: console.state["stage"] == 1, 3)
        console.remote.sync()
        if not walk.wait(lambda: console.state["stage"] == 0, 5):
            walk.fail("a phone's use of the console left the card up")
            return False
        return True

    try:
        walk.be("Admin", admin=True)
        walk.at("Forget")
        told = found()
        if not (in_settings(walk, "Network") and walk.choose("Network") and join_attic(walk) and on_it()):
            walk.fail("the network was not joined and saved, so this proves nothing")
            return walk.failures
        if not card_away(told):
            return walk.failures
        if not (in_settings(walk, "Network") and walk.choose("Network")):
            return walk.failures
        held = kept_open()
        if not (walk.choose("Forget") and asked_first(walk) and walk.choose("Forget")):
            walk.fail(f"Forget did not ask, with a phone on the network ({walk.names()[:12]})")
            return walk.failures
        left = off_it()
        if not left:
            walk.fail("the console is still on the network")
        if saved():
            walk.fail("the network is still saved")
        if not overwritten(held):
            walk.fail("the settings from before can still be read off the card")

        walk.at("Reset device")
        if left and not (join_attic(walk) and on_it()):
            walk.fail("the network was not joined and saved again, so this proves nothing")
            return walk.failures
        if not in_settings(walk, "Reset device"):
            return walk.failures
        # By way of the control above it, the language, rather than the brightness's minus and plus.
        if not (walk.go("< English >") and walk.choose("Reset device") and walk.go("Tap to ERASE")):
            return walk.failures
        practice = data / "files" / "p1-math"
        practice.parent.mkdir(exist_ok=True)
        practice.write_bytes(b"a week of sums")
        held = kept_open()
        console.lines.clear()
        console.press("ok")
        if not walk.wait(lambda: on_pad(walk), 5.0):
            walk.fail(f"Tap to ERASE asks for no PIN ({walk.names()[:12]})")
            return walk.failures
        for d in "0000":
            walk.choose(d)
        console.restarts(lambda: walk.choose("OK"))
        walk.admin = False
        if practice.exists() or not overwritten(held):
            walk.fail("what the console held before can still be read off the card")
        if not off_it():
            walk.fail("the console is still on the network it was reset on")
        if not walk.wait(lambda: said(console, "[hotspot] up"), 30):
            walk.fail("a new console makes no network of its own for phones")
        if not walk.wait_screen("Setup", limit=wt.START_WAIT):
            return walk.failures

        walk.at("The setup's Wi-Fi step")
        for _ in range(12):
            if walk.step() == 6:
                break
            console.words.clear()
            go_on = next((n for n in ("Start", "Next", "Keep 0000", "Skip") if walk.find(n) >= 0), None)
            if not go_on or not walk.choose(go_on):
                break
        if not says("No network yet", 5):
            walk.fail(f"with no network it says {console.words[-12:]}")
        far.touch()
        walk.choose("Choose a network")
        if not walk.wait_screen("Wi-Fi") or not join_attic(walk):
            return walk.failures
        console.words.clear()
        console.press("home")
        if not walk.wait_screen("Setup"):
            return walk.failures
        if not says("Set up, not connected", 5):
            walk.fail(f"with the network being joined it says {console.words[-12:]}")
        walk.asking(6, answered=True)
        console.words.clear()
        far.unlink()
        joined.touch()
        if not says("Connected", 15):
            walk.fail(f"with the network joined it says {console.words[-12:]}")
        if not wt.until(saved, 5):
            walk.fail("the network it is on was not saved")
        # The card with the code for phones on that network comes up over it.
        if walk.wait(lambda: console.state["stage"] == 1, 15):
            own_key(console, "a", 120)
        walk.asking(6, answered=True)

        # Forgotten from the cable while the step is up. Then on a network that
        # Braino did not join, as a computer is: connected, and none set up,
        # which is enough to go on with (issue 137).
        console.words.clear()
        for line in ("unlock 0000", "wifi clear", "lock"):
            console.ask(line)
        if not (off_it() and says("No network yet", 5)):
            walk.fail(f"with the network forgotten from the cable it says {console.words[-12:]}")
        walk.asking(6, answered=False)
        console.words.clear()
        joined.touch()
        if not says("Connected", 15):
            walk.fail(f"on a network that is not Braino's it says {console.words[-12:]}")
        if walk.wait(lambda: console.state["stage"] == 1, 3):
            own_key(console, "a", 120)
        walk.asking(6, answered=True)
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def seated(walk: wt.Walk, count: int) -> list[Phone]:
    """Phones that never type the code, each in a seat, for which a name is
    enough. The first one seated leads the group games."""
    phones = []
    for n in range(count):
        phone = Phone(walk.c.port)
        phone.sync()
        phone.send(f"name Player{n + 1}")
        if not wt.until(lambda: phone.seat >= 0, 10):
            raise RuntimeError(f"Player{n + 1} was never seated (told {phone.told.get('you')})")
        phones.append(phone)
    return phones


def lobby(walk: wt.Walk, lead: Phone):
    """Number race, picked and not started."""
    lead.send("pick race")
    if not walk.wait(lambda: lead.stage.get("mode") == "lobby" and lead.stage.get("game") == "race", 10):
        raise RuntimeError(f"picking a group game did not open its lobby (the phone says {lead.stage})")


def leave_party(walk: wt.Walk, lead: Phone) -> None:
    """Out of the group games: End shows the scores of a game being played,
    and from there it leaves."""
    for _ in range(2):
        lead.send("end")
        walk.wait(lambda: walk.s["stage"] == 0 or lead.stage.get("mode") == "scores", 5)
        if walk.s["stage"] == 0:
            return


def end_button(walk: wt.Walk) -> tuple[int, int]:
    """The middle of a group game's End. What a group game draws has no names in
    the log; End is the button furthest right, whatever the game is at."""
    if not walk.wait(lambda: walk.s["stage"] == 1 and walk.boxes, 5):
        raise RuntimeError("no group game is on the screen")
    return centre(max(walk.boxes, key=lambda box: box["b"][2]))


def room_plays(walk: wt.Walk, phones: list[Phone], seconds: float, until: str = "") -> dict[str, float]:
    """The phones play Number race from its lobby for `seconds`, round after
    round, and nobody is at the console -- and on, a minute more at the most,
    until the console is on the screen `until` names. What comes back is every
    screen it was on under the game, and how long it took to get there."""
    lead, acted, seen = phones[0], {}, {}
    began = time.monotonic()
    while True:
        gone = time.monotonic() - began
        if gone >= seconds and (not until or until in seen or gone >= seconds + 60):
            return seen
        seen.setdefault(walk.s["screen"], gone)
        mode = lead.stage.get("mode")
        if mode in ("lobby", "scores"):
            lead.send("start")
            wt.until(lambda: lead.stage.get("mode") == "play", 5)
        elif mode != "play":
            raise RuntimeError(f"the group game is gone (the phone says {lead.stage})")
        for n, phone in enumerate(phones):
            move = wt.Walk.party_move("race", phone.stage, phones, n)
            asked = (phone.stage.get("q"), phone.stage.get("n"))
            if move and acted.get(n) != asked:
                acted[n] = asked
                phone.send(move)
        time.sleep(0.2)


def went_idle(seen: dict[str, float]) -> str:
    """The first of the idle screens in what room_plays() saw, or nothing."""
    return next((f"{name} after {seen[name]:.0f} s" for name in wt.IDLE_VIEWS if name in seen), "")


def is_admin(walk: wt.Walk) -> bool:
    """Whether the console is the administrator's, as its cable says."""
    ask(walk, "unlock 0000")
    told = dict(re.findall(r'(\w+)="([^"]*)"', walk.c.ask("profiles")))
    ask(walk, "lock")
    if "active" not in told:
        raise RuntimeError(f"the cable did not say who is playing ({walk.c.reply!r})")
    return told["active"] == told["admin"]


def buzzing(phone: Phone, seconds: float) -> int:
    """One phone buzzes in on every question of the quiz that is up, for
    `seconds`, and answers it. How many of its answers were taken."""
    began, taken, was = time.monotonic(), 0, ""
    while time.monotonic() - began < seconds:
        phase = phone.state("phase")
        if phase == "buzz":
            phone.send("buzz")
        elif phase == "answering" and phone.state("mine"):
            phone.send("answer 1")
        if phase == "answered" and was != phase:
            taken += 1
        was = phase
        time.sleep(0.2)
    return taken


def session(binary: str, tmp: Path) -> list[str]:
    """A room plays on phones that never typed the code, for longer than the
    idle time, and nobody is at the console. No idle screen comes over it, and
    the administrator's session ends on time all the same: under a group game
    Settings gives way to the launcher as Guest sees it, and a quiz the room
    is buzzing in on goes on, as Guest's."""
    console, walk, _ = start(binary, tmp / "session")
    try:
        ask(walk, "unlock 0000", "set saver 30", "set sleep 15", "lock")
        phones = seated(walk, 2)
        walk.be("Admin", admin=True)
        since = time.monotonic()             # the last key anybody pressed was before this
        walk.at("A group game over the administrator's Settings")
        console.command("@open settings")
        walk.wait_screen("Settings")
        lobby(walk, phones[0])
        before = time.monotonic() - since
        seen = room_plays(walk, phones, 40, until="Launcher")
        if went_idle(seen):
            walk.fail(f"the console went idle on a room playing: {went_idle(seen)}")
        if "Launcher" not in seen:
            walk.fail(f"the administrator's session never ended (on {walk.s['screen']!r})")
        elif before + seen["Launcher"] < 20:
            walk.fail(f"the administrator's session ended after {before + seen['Launcher']:.0f} s, before its 30")
        leave_party(walk, phones[0])
        if is_admin(walk):
            walk.fail("whoever picks the console up is the administrator")
            walk.be("Guest")
        else:
            walk.admin = False
            walk.check("The launcher after it", walk.launcher_header)

        walk.be("Admin", admin=True)
        walk.at("A quiz of the administrator's, and the room buzzing in")
        if not phones[0].state("party"):
            phones[0].send("party 1")
            walk.wait(lambda: phones[0].state("party") and walk.s["stage"] == 1, 5)
        if walk.s["stage"]:
            own_key(console, "back")         # the join card that comes with it
        console.command("@open space")
        walk.wait_screen("Space")
        taken = buzzing(phones[0], 40)
        if taken < 3:
            walk.fail(f"only {taken} of the room's answers were taken in 40 s, so this proves nothing")
        for _ in range(4):                   # a busy machine may be late with it
            if not is_admin(walk):
                break
            buzzing(phones[0], 15)
        if walk.s["screen"] != "Space":
            walk.fail(f"the quiz was taken from the room playing it (on {walk.s['screen']!r})")
        elif is_admin(walk):
            walk.fail("a phone's answers kept the administrator's session open")
        elif walk.find("gear", True) >= 0:
            walk.fail("the gear is still in the game's header")
        elif not buzzing(phones[0], 15):
            walk.fail("the quiz did not go on once the session had ended")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def only_arrows(console: wt.Console, walk: wt.Walk, keys: tuple[str, str]):
    """Somebody moving the selector there and back with the console's own
    arrows, and pressing nothing else, for longer than an idle time of 30 s."""
    began, key, at = time.monotonic(), 0, set()
    while time.monotonic() - began < 34:
        own_key(console, keys[key % 2])
        key += 1
        if walk.wait(lambda: walk.s["screen"] in wt.IDLE_VIEWS, 3):
            walk.fail(f"the console went idle on somebody using it ({walk.s['screen']} after "
                      f"{time.monotonic() - began:.0f} s)")
            walk.unlock()
            return
        at.add(walk.s["sel"])
    if len(at) < 2:
        walk.fail(f"the arrows moved nothing (the selector was on {at}), so this proves nothing")


def dark(binary: str, tmp: Path) -> list[str]:
    """A console that goes idle, and one that must not. Somebody who only
    moves the selector about with the console's own arrows is somebody there,
    on the launcher and under a group game. Left alone in a lobby, the screen
    saver starts under the game, and does not go on to sleep once the room
    plays. A finger on the glass of a sleeping console wakes it and presses
    nothing, though End is what it landed on; and the lock screen it wakes to
    stays lit while the room plays over it."""
    console, walk, _ = start(binary, tmp / "dark")
    try:
        ask(walk, "unlock 0000", "set saver 30", "set sleep 15", "lock")
        walk.home()
        walk.at("The launcher, and somebody at the console's own arrows")
        only_arrows(console, walk, ("down", "up"))
        phones = seated(walk, 2)
        walk.at("A lobby, and somebody at the console's own keys")
        lobby(walk, phones[0])
        end = end_button(walk)
        only_arrows(console, walk, ("left", "right"))

        walk.at("A lobby nobody starts")
        if not walk.wait(lambda: walk.s["screen"] == "ScreenSaver", 40):
            walk.fail(f"no screen saver came (on {walk.s['screen']!r})")
        seen = room_plays(walk, phones, 22)
        if "Asleep" in seen:
            walk.fail(f"it went dark on a room playing, {seen['Asleep']:.0f} s on")
        leave_party(walk, phones[0])
        walk.unlock()

        walk.at("A finger on a sleeping console")
        own_key(console, "lock")
        if not walk.wait(lambda: walk.s["screen"] == "Asleep", 10):
            walk.fail(f"Lock did not put it to sleep (on {walk.s['screen']!r})")
        lobby(walk, phones[0])
        console.tap(*end, hold=0.8)          # still down once the picture is back
        if not walk.wait(lambda: walk.s["screen"] == "Locked", 5):
            walk.fail("it did not wake it")
            own_key(console, "up")
        if phones[0].stage.get("mode") != "lobby":
            walk.fail("it pressed End, which nobody could see")
            lobby(walk, phones[0])
        seen = room_plays(walk, phones, 18)
        if "Asleep" in seen:
            walk.fail(f"the lock screen went dark on a room playing, {seen['Asleep']:.0f} s on")
        was = phones[0].stage.get("mode")    # a game being played shows its scores, and scores go
        console.tap(*end)
        if not walk.wait(lambda: phones[0].stage.get("mode") != was, 5):
            walk.fail("End was not where the finger landed, so this proved nothing")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


def key_of(app: str) -> int:
    """The number an app or a game is kept under (hal/GameVisibility.h)."""
    h = 2166136261
    for c in app.encode():
        h = (h ^ c) * 16777619 & 0xFFFFFFFF
    return (h >> 16 ^ h) & 0x3FFF


def stuck_record() -> bytes:
    """A record of Numbers (engine/PlayRecord.h): 60 answers at Fractions'
    fourth level over three weeks, half of them right."""
    today = datetime.date.today().toordinal() - datetime.date(2024, 1, 1).toordinal() + 1     # Practice::dateKey()
    weeks = b"".join(struct.pack("<BBHBB", 20, 10, 130, 0, 0) if i < 3 else bytes(6) for i in range(8))
    game = struct.pack("<HHHBBHH", key_of("fractions"), today, today - 20, 4, 12, 60, 30) + weeks
    return struct.pack("<IBBH", 0x31475250, 1, 0, (today - 1) // 7 + 1) + game + bytes(16 * len(game))


def progress(binary: str, tmp: Path) -> list[str]:
    """Progress is the administrator's by every door, whatever is stored, and
    nothing of it reaches a phone or the cable. Ben has been given Scores, and
    a tick for Progress no screen can make; Cleo has been given neither."""
    folder = tmp / "progress"
    console, walk, _ = start(binary, folder)
    try:
        ask(walk, "unlock 0000", 'profile-add "Cleo"', "game 1 chess off", "game 2 chess off")
        for line in ("game 1 progress on", "game all progress on", "game 1 settings on"):
            if not console.ask(line).startswith("err refused") or "administrator" not in console.reply:
                walk.fail(f"the cable's {line!r} was answered {console.reply!r}")
        ask(walk, "lock")
    finally:
        stop(console, walk)
    failures = walk.failures
    # The ticks, written where the console keeps them (hal/GameVisibility.h).
    nvs = folder / "nvs.txt"
    lines = nvs.read_text(encoding="utf-8").splitlines()
    ticked = 0
    for i, line in enumerate(lines):
        ns, key, kind, value = (line.split("\t") + [""] * 4)[:4]
        if key != "p1_gvis":
            continue
        table = bytearray.fromhex(value)
        for app in ("scores", "progress"):
            tick = key_of(app) | 0x8000
            at = next(k for k in range(0, len(table), 2) if table[k:k + 2] == b"\0\0")
            table[at:at + 2] = tick.to_bytes(2, "little")
        lines[i] = "\t".join((ns, key, kind, table.hex()))
        ticked += 1
    if ticked != 1:
        return failures + [f"Ben's games list was found {ticked} times in what the console keeps"]
    nvs.write_text("\n".join(lines) + "\n", encoding="utf-8")
    (folder / "files").mkdir(exist_ok=True)
    (folder / "files" / "p2-prog0").write_bytes(stuck_record())      # Cleo's

    console, walk, phone = start(binary, folder, {"BRAINO_WORDS_LOG": "1"})
    try:
        walk.be("Ben")
        walk.at("Three sums, as Ben")
        asked = 0
        if wt.open_by_keys(walk, "Math"):
            if walk.find("Play") >= 0:
                walk.choose("Play")
            sums = lambda: [b["b"] for b in walk.boxes if not b["h"] and b["n"].isdigit()]
            # A press answers, and the one after it deals the next sum.
            for press in range(5):
                if not walk.wait(lambda: len(sums()) >= 4, 8) or not walk.choose(sums()[0]):
                    break
                asked += press % 2 == 0
                console.settle(0.6)
        for player, scores in (("Ben", True), ("Cleo", False), ("Guest", False)):
            walk.be(player)
            walk.at(f"Scores and Progress, as {player}")
            tiles = {name for _, page in walk.pages() for name, _ in page}
            if ("Scores" in tiles) != scores:
                walk.fail(f"Scores is {'missing' if scores else 'there'} on the launcher")
            if "Progress" in tiles:
                walk.fail("Progress is on the launcher")
            walk.home()
            rail = [b["b"] for b in walk.boxes if not b["h"] and not b["n"] and b["b"][0] > console.size[0] * 0.8]
            if not walk.choose(min(rail, key=lambda box: (box[0], box[1]))) or not walk.wait_screen("Search"):
                walk.fail("no search to try")
            else:
                wt.search_type(walk, "prog")
                console.settle(0.4)
                if any(name.startswith("Progress") for name in walk.names(False)):
                    walk.fail("the search finds Progress")
            walk.home()
            console.command("@open progress")          # openApp(), and launch() behind it
            console.turn(20)
            if walk.s["screen"] == "Progress":
                walk.fail("it opens")

        walk.be("Admin", admin=True)
        walk.at("Progress, and a phone that is the remote")
        phone.sync()
        with phone.heard:
            phone.raw.clear()
        console.words.clear()
        console.command("@open progress")
        if not walk.wait_screen("Progress"):
            return failures + walk.failures
        walk.wait(lambda: wt.progress_row(walk, "Numbers"))
        said = set(walk.names(False))
        if walk.find("?") >= 0:
            walk.choose("?")                           # a small screen says it there
            console.settle(0.4)
        if not walk.wait(lambda: wt.progress_row(walk, "Numbers")):
            walk.fail(f"no line for Numbers (has {walk.names(False)})")
            return failures + walk.failures
        walk.choose(wt.progress_row(walk, "Numbers")["b"])
        if not walk.wait(lambda: walk.find("Back") >= 0):
            walk.fail("Numbers does not open")
        shown = set(console.words)
        said |= set(walk.names(False)) | shown
        if asked != 3 or not any(re.fullmatch(r"[0-3] of 3", w) for w in shown):
            walk.fail(f"Ben answered {asked} sums and Progress says {sorted(shown)}")
        for words in ("Only for the administrator.", "Progress is only for you."):
            if not any(words in " ".join(w.split()) for w in [" ".join(console.words)]):
                walk.fail(f"it does not say {words!r}")
        for line in ("identify", "get", "unlock 0000", "profiles", "lock"):
            console.ask(line)
            console.reply = re.sub(r'build="[^"]*"', "", console.reply)   # a branch may be named after it
            if "rogress" in console.reply or "Numbers" in console.reply:
                walk.fail(f"the cable's {line!r} tells of Progress: {console.reply!r}")
        phone.sync()
        with phone.heard:
            told = list(phone.raw)
        if len(said) < 6 or not told:
            walk.fail(f"{len(said)} words on the screen and {len(told)} messages prove nothing")
        words = {w.strip() for w in said if len(w.strip()) > 3} | {"Progress", "administrator", "Ben", "Cleo"}
        for body in told:
            for word in sorted(words):
                if word in body:
                    walk.fail(f"the phone was told {word!r}: {body[:120]!r}")
        # What only a test build logs (the walk's own lines) is not the log.
        for line in list(console.lines):
            if not line.startswith(("[walk]", "[host]", "[words]")) and re.search(r"Numbers|World and science|Getting better", line):
                walk.fail(f"the log tells of Progress: {line!r}")

        walk.at("Progress, and what it suggests, by the keys")
        walk.choose("Back")
        walk.wait(lambda: walk.find(">") >= 0)
        walk.choose(">")
        console.settle(0.4)
        # The game to play is a control on both pages, and the ring is put on it.
        on = lambda: walk.boxes[walk.s["sel"]]["n"] if walk.s["sel"] >= 0 else None
        if walk.find("Percent") < 0:
            walk.fail(f"Cleo is stuck in Fractions and no Percent is suggested (has {walk.names(False)})")
        elif walk.choose("Percent") and walk.wait(lambda: walk.find("Back") >= 0):
            console.settle(0.4)
            if on() != "Percent":
                walk.fail(f"Numbers opens with the ring on {on()!r}, not on the game to play")
            console.words.clear()
            own_key(console, "a", 120)
            console.settle(0.6)
            if "A to Z" not in " ".join(console.words):
                walk.fail(f"OK on the game does not say where it is: {console.words}")
            if walk.s["screen"] != "Progress":
                walk.fail(f"OK on the game left for {walk.s['screen']!r}")
        else:
            walk.fail("the game to play does not open its subject")

        walk.at("Progress, and the session's end")
        walk.choose("lock", True)
        walk.wait_screen("Asleep")
        time.sleep(1.5)                                # the press that locked it must not wake it
        walk.unlock()
        walk.admin = False
        if walk.s["screen"] == "Progress":
            walk.fail("it came back by itself on waking")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return failures + walk.failures


def asked(binary: str, tmp: Path) -> list[str]:
    """The administrator joins a network, and then forgets it, with phones on
    the one that goes for it (issue 413). The console asks, on its screen and
    on the phone that is the remote and on no other; Not now changes nothing;
    every phone is told what to do before the network goes; a join that fails
    says the true reason and leaves the phones a network; the way back is on
    the television until the phones are, though the dead connections of phones
    whose Wi-Fi went look alive for twenty seconds; no group game or card covers
    the question, nor does the cable change the network under a game; and what
    the cable does change is told to the phones first."""
    radio, data = tmp / "radio-asked", tmp / "asked"
    env = pretend_radio(radio, wpa_cli=KEEPS)
    joined, far, wrong = (radio / name for name in ("joined", "far", "wrong"))
    joined.unlink()     # on no network from the start: one taken away before the console's first look is never missed
    console, walk, _ = start(binary, data, extra={**env, "BRAINO_WORDS_LOG": "1", "BRAINO_FIT_LOG": "1"})

    def ups() -> int:
        return sum("[hotspot] up" in line for line in list(console.lines))

    def wifi() -> bool:
        return in_settings(walk, "Network") and walk.choose("Network") and walk.wait_screen("Wi-Fi")

    def card() -> str:
        """What the join card is headed, asked for by the remote."""
        console.words.clear()
        boss.send("show")
        titles = ("Bring the phones back", "Use a phone as the controller", "Join the group games")
        if not walk.wait(lambda: any(w in titles for w in console.words), 10):
            return f"nothing ({console.words[-6:]})"
        title = [w for w in console.words if w in titles][-1]
        lines = list(console.words)
        console.press("back")           # puts the card away
        if not walk.wait(lambda: console.state["stage"] == 0, 5):
            walk.fail("Back leaves the card up")
        console.words[:] = lines
        return title

    def nothing_changed(how: str):
        if not walk.wait(lambda: walk.find("Scan Wi-Fi") >= 0, 5):
            walk.fail(f"{how}: the question is still up ({walk.names()[:12]})")
        boss.sync()
        if boss.state("ask"):
            walk.fail(f"{how}: the remote still shows it")
        time.sleep(3)
        if joined.exists() or ups() != 1:
            walk.fail(f"{how}: the network changed all the same")

    try:
        if not wt.until(lambda: ups() == 1, 40):
            walk.fail("the console made no network of its own")
            return walk.failures
        walk.be("Admin", admin=True)
        phones = seated(walk, 3)
        boss = Phone(console.port)
        boss.sync()
        boss.send(f"pair {wt.PAIRING_CODE}")
        if not wt.until(lambda: boss.paired, 5):
            walk.fail("the remote was not taken")

        walk.at("Asked before a join")
        if not (wifi() and join_attic(walk, "")):
            return walk.failures
        if walk.find("Not now") < 0 or joined.exists() or ups() != 1:
            walk.fail("it did not ask before it took the phones' network")
            return walk.failures
        if not wt.until(lambda: "attic" in (boss.state("ask") or {}).get("text", ""), 5):
            walk.fail(f"the remote is not asked ({console.remote.last.get('ask')})")
        console.ask("unlock 0000")
        console.ask("set language Spanish")
        if not walk.wait(lambda: walk.find("ENTRAR") >= 0 and walk.find("Ahora no") >= 0, 5):
            walk.fail(f"the question's buttons are not in the console's language ({walk.names()[:12]})")
        if not wt.until(lambda: (boss.state("ask") or {}).get("yes") == "ENTRAR" and
                        "phone" not in boss.state("ask")["text"].lower(), 5):
            walk.fail(f"the question kept the words of the language before ({boss.state('ask')})")
        for language, heading in (("Spanish", "Se desconectarán teléfonos"), ("French", "Des téléphones seront déconnectés"),
                                  ("Hindi", "* * *"), ("Russian", "Телефоны отключатся"),
                                  ("Portuguese", "Os celulares vão se desconectar")):
            console.words.clear()       # Hindi's shapes are logged as stars, so its heading is three words of them
            console.ask(f"set language {language}")
            if not walk.wait(lambda: any(re.sub(r"[*]+", "*", w) == heading for w in console.words), 5):
                walk.fail(f"the question has no whole heading in {language} ({console.words[-12:]})")
        console.ask("set language English")
        console.ask("lock")
        if not walk.wait(lambda: walk.find("Not now") >= 0, 5):
            walk.fail("the question did not come back in English")
        phones[0].send("say yes")       # a player's phone, which never typed the code
        phones[0].sync()
        time.sleep(1)
        if phones[0].state("ask") or walk.find("Not now") < 0:
            walk.fail("a phone that never typed the code is asked, or its answer was taken")
        for words in ("show", "party 1"):
            phones[0].send(words)
            phones[0].sync()
            time.sleep(1)
            if console.state["stage"] or walk.find("Not now") < 0:
                walk.fail(f"the join card covered the question ({words!r})")
        phones[0].send("party 0")
        walk.choose("Not now")
        nothing_changed("Not now on the screen")
        join_attic(walk, "")
        boss.send("say no")
        nothing_changed("Not now on the remote")

        walk.at("A join that fails: the password")
        wrong.touch()
        console.words.clear()
        join_attic(walk)
        if not walk.wait(lambda: "Connection failed" in console.words, 45):
            walk.fail("the join did not fail")
        if not walk.wait(lambda: "Check the password, then try again." in console.words, 5):
            walk.fail(f"it does not say why ({console.words[-12:]})")
        wrong.unlink()
        if not wt.until(lambda: ups() == 2, 40):
            walk.fail("the phones have no network to come back to")
            return walk.failures

        walk.at("A join that fails: the network")
        far.touch()
        if not (wifi() and join_attic(walk, "")):
            return walk.failures
        phones[0].told.pop("moving", None)
        console.words.clear()
        boss.send("say yes")
        if not wt.until(lambda: "moving" in phones[0].told, 5):
            walk.fail("the phones were not told before the network went")
        elif "attic" not in phones[0].told["moving"]["steps"][0]:
            walk.fail(f"they were told {phones[0].told['moving']}")
        time.sleep(6)                   # past the time the network is given to go
        console.ask("unlock 0000")
        console.words.clear()
        console.ask("set theme Dark")   # has the screen drawn again: nothing on it moves by itself
        console.ask("lock")
        if not walk.wait(lambda: any(w.startswith("The phones can come back") for w in console.words), 3):
            walk.fail(f"the screen stopped saying that the phones can come back ({console.words[-12:]})")
        if not walk.wait(lambda: "Connection failed" in console.words, 45):
            walk.fail("the join did not fail")
        if not walk.wait(lambda: "That network was not found." in console.words, 5):
            walk.fail(f"it does not say why ({console.words[-12:]})")
        if not wt.until(lambda: ups() == 3, 40):
            walk.fail("the phones have no network to come back to")

        walk.at("A group game with the question up")
        far.unlink()
        if not (wifi() and join_attic(walk, "")):
            return walk.failures
        phones[0].send("pick race")
        phones[0].sync()
        time.sleep(1)
        if console.state["stage"] or walk.find("Not now") < 0:
            walk.fail("a group game covered the question")
        if phones[0].told.get("note", {}).get("text") != "The console is changing its Wi-Fi":
            walk.fail(f"the phone that picked one is not told why it did not open ({phones[0].told.get('note')})")
        # As a phone whose Wi-Fi has gone: nothing is closed, and nothing is said.
        for phone in phones:
            phone.deaf = True
        boss.send("say yes")
        went = time.monotonic()
        if not wt.until(joined.exists, 40):
            walk.fail("the network was not joined")
        if not any(w.startswith("The phones can come back") for w in console.words):
            walk.fail("the screen does not say that the phones can come back")
        for line in [l for l in list(console.lines) if "[fit] edge" in l and "come back in a moment" in l]:
            walk.fail(f"it does not fit: {line.strip()}")
        time.sleep(max(0.0, went + 8 - time.monotonic()))
        if not all(phone.open for phone in phones):
            walk.fail("the silent connections are closed already, so this proves nothing")
        if (told := card()) != "Bring the phones back" or "1. Join this phone to attic." not in console.words:
            walk.fail(f"with the phones not back, the card says {told!r} ({console.words[-6:]})")
        for phone in phones:
            phone.sock.close()

        walk.at("The cable, with a group game up")
        back = seated(walk, 3)
        # The console opens none for a few seconds after it has told phones to move, and says so; these came
        # back at once. Each pick is either refused in words or opens the lobby: one that does neither is lost.
        def refused() -> int:
            return sum("[phones] no group game" in line for line in list(console.lines))

        def in_lobby() -> bool:
            return back[0].stage.get("mode") == "lobby"

        for _ in range(12):
            before = refused()
            back[0].send("pick race")
            if not walk.wait(lambda: in_lobby() or refused() > before, 10):
                walk.fail(f"a pick was neither taken nor refused (the phone says {back[0].stage})")
                break
            if in_lobby():
                break
            time.sleep(1)
        else:
            walk.fail("the console still refuses a group game twelve picks after its network changed")
        console.ask("unlock 0000")
        for line in ("wifi clear", 'wifi "attic" ""'):
            if not console.ask(line).startswith("err refused"):
                walk.fail(f"{line!r} with a group game up: {console.reply!r}")
        console.ask("lock")
        time.sleep(3)
        if not joined.exists():
            walk.fail("the network went under a group game")
        leave_party(walk, back[0])
        # As many as there were: the walk opened the page once before its remote did, and says nothing on that.
        console.remote.sync()
        Phone(console.port).sync()
        if (told := card()) != "Join the group games":
            moves = [l.strip() for l in list(console.lines) if "changes its network" in l]
            walk.fail(f"with the phones back, the card says {told!r} ({moves})")

        walk.at("Another network from the cable")
        walk.home()
        tile = next(walk.pages())[1][0][1]
        if not walk.go(tile):
            return walk.failures
        for phone in back:
            phone.told.pop("moving", None)
        console.ask("unlock 0000")
        console.ask('wifi "shop" ""')
        before = refused()
        console.press("ok")             # the group games' tile, while the phones are being told
        if not walk.wait(lambda: refused() > before, 5) or console.state["stage"]:
            walk.fail("the tile opened the group games while the console was changing its network")
        console.ask("lock")
        for phone in back:
            if not wt.until(lambda: "shop" in phone.told.get("moving", {}).get("steps", [""])[0], 5):
                walk.fail(f"a phone was not told of the network ({phone.told.get('moving')})")
        if not wt.until(lambda: joined.exists() and joined.read_text().strip().lower() == "73686f70", 20):
            walk.fail("told, and the console did not go to it")

        walk.at("Asked before Forget")
        if not (wifi() and walk.choose("Forget") and asked_first(walk)):
            walk.fail(f"Forget did not ask ({walk.names()[:12]})")
            return walk.failures
        walk.choose("Not now")
        time.sleep(3)
        if not joined.exists():
            walk.fail("Not now forgot the network")
        for phone in back:
            phone.sock.close()
        walk.choose("Forget")
        if not asked_first(walk):
            walk.fail("the remote is a phone too, and Forget did not ask")
        boss.send("say yes")
        if not (wt.until(lambda: not joined.exists(), 15) and wt.until(lambda: ups() == 4, 40)):
            walk.fail("forgotten, and there is no network for phones")
    except Exception as error:
        walk.fail(f"{type(error).__name__}: {error}")
        traceback.print_exc()
    finally:
        stop(console, walk)
    return walk.failures


SCENARIOS = {"unpaired": unpaired, "three": three, "batch": batch, "early": early, "gate": gate, "queued": queued,
             "late": late, "slow": slow, "codes": codes, "seat": seat, "gone": gone, "card": card, "moved": moved,
             "forgotten": forgotten, "session": session, "dark": dark, "editing": editing, "progress": progress,
             "asked": asked}


def prepare(binary: str, folder: Path) -> list[str]:
    """A console somebody has set up, with a player: the data folder every
    scenario but the first starts from."""
    console, walk, _ = start(binary, folder)
    walk.at("A console set up")
    try:
        ask(walk, "unlock 0000", "set setup done", 'profile-add "Ben"', "lock")
    finally:
        stop(console, walk)
    return walk.failures


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("binary", help="the PC build, configured with -DBRAINO_TEST_HOOKS=ON")
    ap.add_argument("--only", choices=SCENARIOS, action="append", help="one scenario; may be given again")
    args = ap.parse_args()
    failures: dict[str, list[str]] = {}
    with tempfile.TemporaryDirectory(prefix="braino-phones-") as tmp:
        folder = Path(tmp)
        ready = folder / "ready"
        failures["preparing"] = prepare(args.binary, ready)
        for name in args.only or SCENARIOS:
            print(f"\n== {name}: {' '.join((SCENARIOS[name].__doc__ or '').split())}", flush=True)
            if name != "unpaired":
                shutil.copytree(ready, folder / name)
            began = time.monotonic()
            failures[name] = SCENARIOS[name](args.binary, folder)
            print(f"== {name}: {len(failures[name])} failure(s) in {time.monotonic() - began:.0f} s", flush=True)
    bad = [(name, what) for name, found in failures.items() for what in found]
    for name, what in bad:
        print(f"FAIL {name}: {what}")
    print("phone_guard_test: " + (f"{len(bad)} failure(s)" if bad else "a phone did only what it may"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
