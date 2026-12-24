#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What a phone may do to the console, tried on the PC build (issue 72).

    python3 tools/phone_guard_test.py <braino>
    python3 tools/phone_guard_test.py <braino> --only batch

A phone on the console's network can open its page. Two promises say how far
that goes, and this is the run that proves them (docs/TESTS.md):

  * a phone that has not typed the code the television shows changes nothing
    outside a game: not with a key, a letter, a finger on the touch pad or an
    answer to a quiz, on any screen this visits;
  * three wrong PINs from phones start a 30-second wait in which no phone
    enters or judges a PIN, however the digits are sent. The console's own
    controls are never held up by it.

It starts the program as tools/walk_test.py does -- a test build
(-DBRAINO_TEST_HOOKS=ON), which takes the pairing code it is given -- and
speaks to it as a phone does, over the page's own WebSocket. Every scenario
has a program and a data folder of its own, so none waits for another's 30
seconds. It exits 1 and lists what failed, a sanitizer's report included.
"""
from __future__ import annotations

import argparse
import json
import random
import re
import shutil
import sys
import tempfile
import time
import traceback
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import walk_test as wt  # noqa: E402

PANEL = "1280x720"
KEYS = ("up", "down", "left", "right", "ok", "home", "tab", "prev", "next", "back")
WRONG, RIGHT = "1111", "0000"        # 0000 is the PIN every new console has
SYSTEM_APPS = ("about", "nearby", "profiles", "scores", "settings", "systeminfo", "wifi")
# Things no page sends, which once meant one thing to the check and another to
# the key: refused where it was looked at, pressed where it was used.
MALFORMED = ("key ok 1x", "key ok 10", "key ok 1 ", "key ok  1", "key ok 01", "key ok 2", "key ok +1",
             "key ok", "key okk 1", "key  1", "t d", "t d 500", "t d 500 x", "t d 500 500 9", "t x 5 5", "t")


class Phone(wt.Remote):
    """A phone that keeps what the console last told it, of each kind."""

    def __init__(self, port: int):
        self.told: dict[str, dict] = {}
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
                    body, buf = buf[at:at + size], buf[at + size:]
                    if not body.startswith(b"{"):
                        continue
                    msg = json.loads(body)
                    with self.heard:
                        self.told[msg.get("t", "")] = msg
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
    return (s["screen"], s["stage"], s["sel"], s.get("slide", 0),
            tuple((b["n"], tuple(b["b"])) for b in s["boxes"]))


def told_apart(before: tuple, after: tuple) -> str:
    """How two looks differ, in a line."""
    if before[0] != after[0]:
        return f"the screen went from {before[0]!r} to {after[0]!r}"
    if before[1] != after[1]:
        return f"what covers the screen went from {before[1]} to {after[1]}"
    old, new = [n for n, _ in before[4]], [n for n, _ in after[4]]
    if old != new:
        return f"the controls went from {old[:12]} to {new[:12]}"
    for (name, was), (_, now) in zip(before[4], after[4]):
        if was != now:
            return f"the control {name!r} went from {was} to {now}"
    return f"the selection went from {before[2]} to {after[2]}, or the slider from {before[3]} to {after[3]}"


def clocks_own(before: tuple, after: tuple) -> bool:
    """Whether all that changed is a clock drawn on the screen, which turns by
    itself: its cards are boxes with no name. Settings plays the flip clock on
    its Power tab."""
    named = [[b for b in looked[4] if b[0] not in ("", "AM", "PM")] for looked in (before, after)]
    return before[:4] == after[:4] and named[0] == named[1]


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
    return walk.s["screen"] in ("Profiles", "Setup") and all(walk.find(d) >= 0 for d in "0123456789")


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


def middle(walk: wt.Walk, name: str) -> tuple[int, int]:
    b = walk.boxes[walk.find(name)]["b"]
    return (b[0] + b[2]) // 2, (b[1] + b[3]) // 2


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
    typed, or has left the pad: a key is pressed for 150 ms with a gap after
    it, and the screen's keys are looked for every 300."""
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
    wt.stop(console, walk)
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
    question = [name for name, _ in look(console)[4]]
    for _ in range(5):
        if not buzz_and_answer(walk, stranger):
            return
        if walk.wait(lambda: [name for name, _ in look(console)[4]] != question, 3):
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
    wt.stop(console, walk)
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
        wt.stop(console, walk)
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
        wt.stop(console, walk)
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
        wt.stop(console, walk)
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
        wt.stop(console, walk)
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
    wt.stop(console, walk)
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
    wt.stop(console, walk)
    return walk.failures


SCENARIOS = {"unpaired": unpaired, "three": three, "batch": batch, "early": early, "gate": gate, "queued": queued,
             "late": late, "codes": codes}


def prepare(binary: str, folder: Path) -> list[str]:
    """A console somebody has set up, with a player: the data folder every
    scenario but the first starts from."""
    console, walk, _ = start(binary, folder)
    walk.at("A console set up")
    try:
        ask(walk, "unlock 0000", "set setup done", 'profile-add "Ben"', "lock")
    finally:
        wt.stop(console, walk)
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
