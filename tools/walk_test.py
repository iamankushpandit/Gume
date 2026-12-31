#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Walk every screen of the PC build with a phone's remote, and nothing else.

A console under a television has no touch panel: what the remote's arrows, OK,
Back and Home cannot reach cannot be used at all. This starts `braino` at a
television's size, connects to its remote page as a phone does, and presses
real keys through the first-time setup, every game, every system screen, the
PIN pads, the lock screen and the party games -- as Guest, as a player and as
the administrator. On every screen it checks that

  * each control can be reached from each other control with the arrows;
  * the selector goes where the program said the arrow leads;
  * the header offers its controls -- Home, or the player's name on the
    launcher; padlock, speaker and phone; the rotation lock where the
    program has a pose (--pose); the gear for the administrator alone;
  * Back and Home lead out;
  * and the program is still running, without a sanitizer's report.

It also proves, on the running program, promises the documents make
(docs/TESTS.md lists them): a new console's Bluetooth and Nearby are off;
the PIN is asked of the administrator every time; the cable's console names
nobody unasked, refuses every change and every read of a player without the
PIN, refuses what the screens refuse, and locks out after three wrong PINs;
Guest leaves no setting and no file behind; and started again on the same
data, the console is Guest's, not the administrator's. Left alone, the
screen saver ends an administrator's session; and Reset device, pressed
twice, erases every player, file and setting and starts the console as new.
A new one's sound and brightness are medium, and stay so when those questions
are passed by or the setup is left; Set up again shows what the console has.
Every step of the
first-time setup that can be passed by offers Skip, and Next beside it, which
keeps what the step shows; the two steps that show nothing yet, Wi-Fi and the
consoles nearby, offer no Next until there is something to keep; the
administrator's PIN has to be answered and offers no Skip; and the setup's one
button for a whole set of games and apps gives nobody a game from a card.

Last, on the smallest panel, the arrows go from the launcher's tiles to the
letters beside them, over every one and back, and a letter and the search are
pressed. Then, held upright, Flags is left with a flag answered and opened
again, and Carry on? has to stand upright in front of it, as Flags does.

A second console is started beside it, on a small panel held upright. Its
setup is left by Leave setup, and then it is the console in the room that the
first one's setup finds and names. Named, it goes to sleep, and is looked for
with Find: its panel has to come on once and stay on while it rings. The two
hear each other's beacons through a folder of this run's own
(BRAINO_BLE_LOOPBACK), so no Bluetooth of the machine's is used.

The program says what is on screen itself (BRAINO_WALK_LOG=1, one JSON line a
change: host/src/HostInput.cpp). It walks a test build, configured with
-DBRAINO_TEST_HOOKS=ON: only that build takes the pairing code the walk
types (BRAINO_PHONE_CODE), and the walk stops at once on any other. Run it
in Linux or WSL after building host/ that way:

    python3 tools/walk_test.py build/host/braino
    python3 tools/walk_test.py build/host/braino --only party --shots out/
    python3 tools/walk_test.py build/host/braino --only small --only splash
    python3 tools/walk_test.py build/host/braino --only guest --pose landscape
    python3 tools/walk_test.py build/host/braino --only guest --language Spanish --shots out/

--only takes a section of the walk (SECTIONS), and may be given again. Each
starts from a new console and stands by itself, so CI runs them side by side
(tools/pc_tests.py), and together they are the whole walk.

--language sets the console's language once the setup is done, which is how
every game is seen in a translation; only the Guest walk finds its way by
position rather than by a control's English name, so it is the one to use.

--apps names a folder of card games -- one folder a game, each holding
game.txt and game.rv or game.wasm, as on a card -- for a build with card games on
(BRAINO_CARD_GAMES). They are copied into the run's own data folder, where
the program looks for them, and the walk then fails unless the
administrator's launcher offered every one of them and each opened, and
unless Guest's and the player's did not: a card's games are the
administrator's until given to a player.

    python3 tools/walk_test.py build/cards/braino --apps out/apps

--fit draws in a board's own fonts and logs every text that does not fit
(host/src/HostFit.h), which is how a translation of the games is checked. An
option, because none of the shell's BRAINO_ variables reach the program:

    python3 tools/walk_test.py build/host/braino --panel 320x240 --only guest --language Hindi --fit --program-log fit.log

This walks a console that turns and, with --apps, takes cards. The ones that
do not, the Raspberry Pi and the Meta Portal+, are started by
tools/walk_consoles_test.py, which is built on this file's Console and Walk.

Several walks may run at once on one machine, and a walk may run on a busy
one. So each run takes what is its own: a free port for the remote page,
chosen here and checked against the port the program says it is serving
(it falls back to 8080 when the one asked for is taken, and a phone that
joined the asked-for port would then be pressing another program's keys),
a data folder of its own, and none of the BRAINO_ variables of the shell it
was started from. And nothing waits a fixed time for the program to catch
up: every key is held until the program has read it, and every pause for
the screen to settle is counted in the program's own turns of its loop as
well as in seconds, so a slow frame makes the walk slower, not wrong. The
taps the host makes up itself -- Back, Tab, Prev and Next -- are held for whole frames of the firmware's as well as their time
(host/src/HostFrameTaps.h), so a slow frame cannot miss them either.

Exit status 1 if anything failed; every failure is listed at the end.
"""

from __future__ import annotations

import argparse
import importlib
import queue
import re
import shutil
import sys
import tempfile
import threading
import time
from collections import deque
from pathlib import Path

# What a platform's emulator does for a test, and the PC's. Named here as well
# because the other tests of the PC build are written on this file.
from driver import (ANSWER_WAIT, ARROWS, FRAME, IDLE_VIEWS, RINGING, SCREEN_WAIT, START_WAIT,  # noqa: F401
                    Driver, picture, until)
from driver_pc import PAIRING_CODE, Console, Remote, free_port  # noqa: F401
from walk_parts import Runner, part

PARTY_GAMES = ("map", "draw", "bluff", "spell", "race", "more", "names", "quiz")
CONTENT = Path(__file__).resolve().parent.parent / "host" / "src" / "PartyContent.cpp"
# The second console's panel: a small board's, and upright it is 240 across,
# the narrowest screen there is.
SMALL_PANEL = (320, 240)
# The first-time setup's steps, by the number each is stored under, which it
# keeps for ever (src/engine/SetupFlow.h): the ones that ask something and can
# be passed by, which have a Skip beside their Next; the one that has to be
# answered, which has none; and the ones that ask nothing. On two of them Next
# is dimmed, and no stop for the selector, until there is something to go on
# with. test/host/setup_flow_test.cpp holds the rule, and the walk holds the
# screen to it.
SETUP_ASKS = {1: "the language", 3: "which way up", 4: "the administrator's name", 6: "Wi-Fi",
              7: "the time zone", 8: "the sound", 9: "light and colours", 10: "the players",
              11: "their games", 12: "Nearby", 16: "the consoles nearby",
              17: "keeping the tablet on Braino"}
KIOSK_STEP = 17                      # asked on an Android tablet alone (ScreenPin::available())
SETUP_MUST = {5: "the administrator's PIN"}
SETUP_TELLS = {2: "the welcome", 13: "privacy", 14: "the tour", 15: "the finish"}
SETUP_WAITS = (6, 16)

# Each game's and app's own play, beyond opening it. Every app the launcher
# offers is opened by `Walk.app()`, its controls reached by the arrows and OK
# pressed once; that proves it can be reached, not that it can be played. A
# play does the rest for one app: it answers, moves, traces or wins, and
# fails the walk on what it finds wrong. Each app has two, one by the
# remote's keys (`Console.press`) and one by the phone's touch pad
# (`Console.touch`), because a console is played one way or the other and a
# game that works by one can be broken by the other.
#
#     @plays("money", "keys")
#     @part(covers="game:money", needs="keys controls")
#     def money_by_keys(walk: "Walk"): ...
#
# The function is given the Walk with the app open and the selector on its
# own controls, and should leave it on the app (Back is pressed after it). It
# is a part like any other (tools/walk_parts.py), so a platform that lacks
# what it needs leaves it out and says so.
#
# tools/check_game_tests.py reads the @plays lines, one string id and one
# string way each: an app in APP_REGISTRY without both plays, and with no
# line in tools/game_tests_baseline.json, fails it, as an app with no host
# test does. The root CLAUDE.md's "Adding a game or an app", step 16.
PLAYS: dict[str, dict[str, object]] = {}
# The sections of the walk, for --only. The first six are on a console at a
# television's size and begin with the setup; the last two on a small one.
SECTIONS = {"setup": "the first-time setup, which the next five begin with",
            "guest": "every game and app, as Guest",
            "party": "the group games",
            "admin": "the administrator's screens, players, the cable, a restart and Reset device",
            "admin-games": "every game and app, as the administrator",
            "player-games": "every game and app, as a player given some of them",
            "small": "notices, letters and the ring on the smallest panel",
            "splash": "every game started from its splash"}
SMALL = {"small", "splash"}
PLAY_WAYS = ("keys", "touch")


# What each section cannot have been walked without: the part it is for, as the
# runner names it. A run asked for a section that ran none of it fails, because
# a walk that opened nothing has no failures either.
AT_LEAST = {"setup": "setup", "guest": "games Guest", "party": "party", "admin": "settings",
            "admin-games": "games Admin", "player-games": "games Ann", "small": "check_notices",
            "splash": "check_splash_by_keys"}


def plays(app_id: str, way: str):
    """Register the function below as `app_id`'s play by `way`."""
    if way not in PLAY_WAYS:
        raise ValueError(f"a play is by one of {PLAY_WAYS}, not {way!r}")

    def register(fn):
        if way not in fn.part.needs or not {f"game:{app_id}", f"app:{app_id}"} & set(fn.part.covers):
            raise ValueError(f"{fn.__name__} plays {app_id} by {way}, and its @part says otherwise")
        PLAYS.setdefault(app_id, {})[way] = fn
        return fn
    return register


def app_ids() -> dict[str, str]:
    """Each app's id by the name the walk log gives its screen (its title),
    read from the registry as check_catalog.py reads it."""
    try:
        from app_registry_parser import playable_apps, system_apps
    except ImportError:          # a copy of this file away from tools/
        return {}
    ids = {}
    for a in playable_apps() + system_apps():
        ids[a.title] = a.id
        for other in (getattr(a, "screen_title", None), getattr(a, "label", None)):
            if other:
                ids.setdefault(other, a.id)
    # A tile is named after the first words drawn on it, and these icons are
    # letters. One missing here fails Walk.games().
    ids.update({"A": "trace", "n": "spanish", "8": "elements", "Aa": "grewords", "i": "about"})
    return ids


def party_names(list_id: str, letter: str) -> list[str]:
    """Name one's answers for a list ("animals"), read from the console's own
    lists so the test asks nothing the game does not already know. The phone
    is told the list by its id, because the prompt is in the console's
    language."""
    import re

    text = CONTENT.read_text(encoding="utf-8")
    lists = dict(re.findall(r'\{"(\w+)", Lang::key\("[^"]+"\), (\w+), count', text))
    body = re.search(r"const char\* const " + lists[list_id] + r"\[\] = \{(.*?)\};", text, re.S).group(1)
    names = [w.split("|")[0] for w in re.findall(r'"([^"]+)"', body)]
    return [w for w in names if w[0].lower() == letter]


class Walk:
    def __init__(self, console: Driver, shots: Path | None, pose: bool = False):
        self.c = console
        self.pose = pose
        self.guest_told = False          # Profiles says what Guest means once after a start
        self.shots = shots
        self.failures: list[str] = []
        self.checked = 0
        self.admin = False
        self.where = "start"
        self.other: Driver | None = None       # the second console in the room, once there are two
        # who -> every tile that opened, by its words and by the name of the
        # screen it opened: About's icon is an i, and that is its first word
        self.opened: dict[str, set[str]] = {}
        self.do = Runner(console)
        self.ids = app_ids()                    # a screen's title -> its app's id, for PLAYS
        self.chosen: set[str] | None = None     # --games: the ids of the games to open, or all
        self.tile_names: set[str] = set()       # every tile there can be, or none to check no names

    # ------------------------------------------------------------ reporting
    def fail(self, what: str):
        entry = f"{self.where}: {what}"
        if entry not in self.failures:
            self.failures.append(entry)
            print("  FAIL", entry, flush=True)

    def at(self, where: str):
        self.where = where
        print("-", where, flush=True)

    # ------------------------------------------------------------ the screen
    @property
    def s(self) -> dict:
        return self.c.state

    @property
    def boxes(self) -> list[dict]:
        return self.s["boxes"]

    def names(self, header: bool | None = None) -> list[str]:
        return [b["n"] for b in self.boxes if header is None or bool(b["h"]) == header]

    def find(self, name: str, header: bool = False) -> int:
        for i, b in enumerate(self.boxes):
            if b["n"] == name and bool(b["h"]) == header:
                return i
        return -1

    def wait(self, test, limit: float = SCREEN_WAIT) -> bool:
        end = time.monotonic() + limit
        while time.monotonic() < end:
            if test():
                self.c.settle()
                return True
            if self.c.stopped() is not None:
                raise RuntimeError(f"the program stopped ({self.c.stopped()})")
            time.sleep(0.03)
        return False

    def wait_screen(self, *names: str, limit: float = SCREEN_WAIT) -> bool:
        ok = self.wait(lambda: self.s["screen"] in names, limit)
        if not ok:
            self.fail(f"expected {' or '.join(names)}, still on {self.s['screen']!r}")
        return ok

    # --------------------------------------------------------------- moving
    def path(self, start: int, goal: int) -> list[str] | None:
        seen = {start: None}
        todo = deque([start])
        while todo:
            i = todo.popleft()
            if i == goal:
                out = []
                while seen[i] is not None:
                    i, arrow = seen[i]
                    out.append(arrow)
                return out[::-1]
            for arrow, n in zip(ARROWS, self.boxes[i]["to"]):
                if n >= 0 and n not in seen:
                    seen[n] = (i, arrow)
                    todo.append(n)
        return None

    def wake(self) -> bool:
        """The first arrow only brings the selector up. One the screen is
        still placing is waited for: read before it stands, an arrow is judged
        from a control it has left (issue 368)."""
        if self.s.get("placing"):
            self.wait(lambda: not self.s.get("placing"), 1.5)
        for _ in range(3):
            if self.s["sel"] >= 0:
                return True
            self.c.press("down")
        return self.s["sel"] >= 0

    def go(self, name, header: bool = False) -> bool:
        """The selector onto a control, by its words or its box, with the arrows."""
        for _ in range(60):
            goal = (self.find(name, header) if isinstance(name, str)
                    else next((i for i, b in enumerate(self.boxes) if b["b"] == name), -1))
            if goal < 0:
                self.fail(f"no control {name!r} (has {self.names()})")
                return False
            if not self.wake():
                self.fail("the selector does not come up")
                return False
            sel = self.s["sel"]
            if sel == goal:
                return True
            way = self.path(sel, goal)
            if way is None:
                self.fail(f"cannot reach {name!r} from {self.boxes[sel]['n']!r}")
                return False
            before, want = self.boxes, self.boxes[sel]["to"][ARROWS.index(way[0])]
            self.c.press(way[0])
            # Not moving at all is a press that never arrived (see press()), and
            # moving on past `want` the same way is the host's repeat, when
            # the release reached it 350ms late on a busy machine: either
            # way the next time round works out the way again. Moving
            # anywhere else is wrong.
            if self.boxes is not before and [b["b"] for b in self.boxes] == [b["b"] for b in before]:
                now, on = self.s["sel"], [sel, want]
                while len(on) < 6 and on[-1] >= 0 and on[-1] != now:
                    on.append(before[on[-1]]["to"][ARROWS.index(way[0])])
                if now not in on:
                    self.fail(f"{way[0]} from {before[sel]['n']!r} led to "
                              f"{self.s['sel']}, not {want}")
        self.fail(f"never arrived at {name!r}")
        return False

    def choose(self, name, header: bool = False) -> bool:
        if not self.go(name, header):
            return False
        self.c.press("ok", 0.12)
        self.c.settle(0.25)
        return True

    # --------------------------------------------------------------- checks
    def check(self, name: str, header: set[str] | None = None):
        """Every control from every other, and the header as it should be."""
        self.where = name
        self.checked += 1
        self.c.settle()
        boxes = self.boxes
        n = len(boxes)
        if header is not None:
            have = set(self.names(True))
            if have != header:
                self.fail(f"header has {sorted(have)}, should have {sorted(header)}")
        for start in range(n):
            seen, todo = {start}, [start]
            while todo:
                for to in boxes[todo.pop()]["to"]:
                    if to >= 0 and to not in seen:
                        seen.add(to)
                        todo.append(to)
            lost = [boxes[i]["n"] or str(boxes[i]["b"]) for i in range(n) if i not in seen]
            if lost and not any(self.s["more"]):
                self.fail(f"from {boxes[start]['n'] or boxes[start]['b']!r} cannot reach {lost[:8]}")
                break
        self.c.shot(name, self.shots)
        if self.c.stopped() is not None:
            raise RuntimeError(f"the program stopped on {name} ({self.c.stopped()})")

    @property
    def controls(self) -> set[str]:
        """The header's controls every screen with one has."""
        return ({"lock"} | ({"speaker"} if self.c.can("sound") else set()) | ({"phone"} if self.c.can("phones") else set())
                | ({"rotate"} if self.pose else set()))

    @property
    def bar(self) -> set[str]:
        return {"home"} | self.controls | ({"gear"} if self.admin else set())

    @property
    def launcher_header(self) -> set[str]:
        return {"name"} | self.controls | ({"gear"} if self.admin else set())

    def hold_to_unlock(self):
        """The lock screen's one button, held: by OK, or by a finger where
        the platform's keys do not work it."""
        if self.c.can("unlock"):
            self.wake()
            self.c.press("ok", 3.5)
            return
        button = next((b["b"] for b in self.boxes if not b["h"]), None)
        if button is None:
            self.fail("the lock screen has no button to hold")
            return
        self.c.tap((button[0] + button[2]) // 2, (button[1] + button[3]) // 2, 2.0)

    def unlock(self) -> bool:
        """Out of the saver, sleep and the lock screen, to the screen under
        them. Going idle ends an administrator's session."""
        for _ in range(4):
            screen = self.s["screen"]
            if screen not in IDLE_VIEWS:
                return True
            self.admin = False
            if screen == "Locked":
                self.hold_to_unlock()
            else:
                self.c.press("ok")
            self.wait(lambda: self.s["screen"] != screen, 3.0)
        return self.s["screen"] not in IDLE_VIEWS

    def home(self):
        # The walk keeps the console busy, so idle here is the program's
        # doing: said once, and then got out of, or every later screen fails
        # behind the lock screen.
        if self.s["screen"] in IDLE_VIEWS:
            self.fail(f"the console went idle on its own (on {self.s['screen']!r})")
            self.unlock()
        for _ in range(4):
            if self.s["screen"] == "Launcher" and not self.s["stage"]:
                return
            self.c.press("home")
            self.wait(lambda: self.s["screen"] == "Launcher", 1.5)
        self.fail(f"Home does not lead to the launcher (on {self.s['screen']!r})")

    # --------------------------------------------------------------- the walk
    @part(covers="setup", needs="keys controls cable")
    def setup(self):
        self.at("First-time setup")
        self.wait_screen("Setup", limit=START_WAIT)   # the sanitizers make a slow start
        self.new_console_defaults()
        self.where = "First-time setup"
        self.check("Setup, first question")
        answer = {1: self.setup_language, 5: self.setup_pin, 6: self.setup_wifi, 8: self.setup_sound,
                  9: self.setup_look, 12: lambda: self.do(self.setup_nearby)}
        if self.pose:
            answer[3] = self.setup_turning
        met: set[int] = set()
        for screen in range(2, 61):
            step = self.step()
            if step not in met:
                met.add(step)
                self.asking(step, answered=step not in SETUP_WAITS)
                if step in answer:
                    answer[step]()
                    continue             # which may have gone on from it
            go_on = next((n for n in ("Start", "Next", "Keep 0000", "Yes", "Finish", "Done", "Skip") if self.find(n) >= 0), None)
            if not go_on or not self.choose(go_on):
                break
            if self.s["screen"] != "Setup":
                break
            self.check(f"Setup, screen {screen}")
            print("  ", go_on, "->", self.names(False)[:12], flush=True)
        self.where = "First-time setup"
        if self.s["screen"] == "Setup":
            self.fail(f"the setup does not end (controls {self.names()})")
        # The time zone is asked only with a network, so setup_network() is what
        # meets it, and setup_nearby() the step that names the consoles. Only a
        # tablet has a screen to pin, so anywhere else that question is a fault.
        for step, what in sorted((SETUP_ASKS | SETUP_MUST | SETUP_TELLS).items()):
            if step == 8 and not self.c.can("sound"):
                self.do.leave_out("setup_sound", self.c.cannot["sound"])
                continue
            if step not in met and step not in (7, 16, KIOSK_STEP):
                self.fail(f"never came to {what} (step {step})")
        if (KIOSK_STEP in met) != self.c.tablet:
            self.fail("never asks whether to keep this tablet on Braino" if self.c.tablet
                      else "asks about keeping a tablet on Braino, on a console that is not one")
        self.levels("after Next on both questions")

    def step(self) -> int:
        """The first-time setup's step: it is stored as it is reached, so the
        cable's console says it to anybody. 0 once the setup is over."""
        m = re.search(r'value="step-(\d+)"', self.c.ask("get setup"))
        return int(m.group(1)) if m else 0

    def asking(self, step: int, answered: bool = True):
        """The buttons a step goes on by. One that asks something and can be
        passed by has both, Skip and Next; one that has to be answered, and one
        that asks nothing, has no Skip. Next is there from the start, for the
        step shows what it keeps -- but on the steps in SETUP_WAITS, where it
        cannot be pressed until there is something to keep."""
        self.where = f"First-time setup, {(SETUP_ASKS | SETUP_MUST | SETUP_TELLS).get(step, step)}"
        shown = [n for n in ("Skip", "Next") if self.find(n) >= 0]
        if step in SETUP_ASKS:
            if shown != (["Skip", "Next"] if answered else ["Skip"]):
                self.fail(f"{'with something' if answered else 'with nothing yet'} to go on with, it offers "
                          f"{' and '.join(shown) or 'neither Skip nor Next'}")
        elif step not in SETUP_MUST and step not in SETUP_TELLS:
            self.fail("a step the walk does not know: say in SETUP_ASKS, SETUP_MUST or SETUP_TELLS which it is")
        elif "Skip" in shown:
            self.fail("it has to be answered, and shows Skip" if step in SETUP_MUST
                      else "it asks nothing, and shows Skip")

    def setup_language(self):
        """Next, Skip and the page key each go on from a step nobody has
        touched, and leave what it shows as it was."""
        for way in ("Next", "Skip", "the page key"):
            if way == "the page key":
                self.c.press("next")
            else:
                self.choose(way)
            if self.step() == 1:
                self.fail(f"{way} does not go on from a step that shows its answer")
            else:
                self.choose("Back")
            if 'value="english"' not in self.c.ask("get language").lower():
                self.fail(f"{way} changed the language: {self.c.reply!r}")
        self.choose("English")
        self.asking(1)

    def setup_turning(self):
        """Where the screen turns with the device, the header's rotation lock
        chooses for this step as its own cells do."""
        for want in ("off", "on"):       # and leaves it as it was
            self.choose("rotate", True)
            if f'value="{want}"' not in self.c.ask("get auto_rotate"):
                self.fail(f"the header's rotation lock did not turn Auto {want}: {self.c.reply!r}")
            self.asking(3)

    def setup_pin(self):
        """The step that has to be answered: going on with 0000 is not going
        on, it is being asked whether 0000 is meant."""
        self.choose("Next")
        if self.step() != 5 or self.find("Keep 0000") < 0:
            self.fail(f"Next goes on with 0000 and does not ask (on step {self.step()}, with {self.names(False)})")

    def setup_wifi(self):
        """With no network there is nothing for Next to go on with, and the page
        key does nothing either (walk_consoles_test.py has a console that is on
        one already, with none set up here)."""
        before = self.names()
        self.c.press("next")
        if self.step() != 6 or self.names() != before:
            self.fail(f"with no network, the page key goes on (to step {self.step()}, with {self.names(False)})")
            return
        self.do(self.setup_network)

    @part(covers="setup app:wifi", needs="keys controls cable radios")
    def setup_network(self):
        """Once a network is set up -- over the cable here, and nothing answers
        to its name -- Next goes on, to the time zone, which is asked only now.
        It is forgotten again, so that the rest of the walk has a console with
        no network, and only Skip goes on from here."""
        for line in ("unlock 0000", 'wifi "Example" "not a password"', "lock"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line.split()[0]}: {self.c.reply!r}")
        self.wait(lambda: self.find("Next") >= 0)
        self.asking(6)
        self.check("Setup, a network set up")
        self.choose("Next")
        if self.step() != 7:
            self.fail(f"with a network, Next does not lead to the time zone (on step {self.step()})")
        else:
            self.asking(7)
            self.check("Setup, the time zone")
            self.choose("Back")
        for line in ("unlock 0000", "wifi clear", "lock"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        self.wait(lambda: self.find("Next") < 0)
        self.asking(6, answered=False)

    def setup_sound(self):
        """The header's speaker chooses for this step as its own two cells do,
        and the minus and the plus step the volume."""
        for want in ("off", "on"):
            self.choose("speaker", True)
            if f'value="{want}"' not in self.c.ask("get sound"):
                self.fail(f"the header's speaker did not turn the sound {want}")
            self.asking(8)
        self.do(self.setup_volume)

    @part(covers="setup", needs="keys controls cable sound")
    def setup_volume(self):
        self.step_level("the sound step")

    def setup_look(self):
        """The minus and the plus step the brightness."""
        self.step_level("the light step")

    def level_values(self) -> list[int]:
        out = []
        for key in ("brightness", "volume"):
            m = re.search(r'value="(\d+)"', self.c.ask("get " + key))
            out.append(int(m.group(1)) if m else -1)
        return out

    def step_level(self, where: str, silent: bool = False) -> bool:
        """A level is a minus and a plus with a bar between them that is no
        stop (issue 185): one arrow goes from the minus to the plus and one
        back -- Right and Left lying down, whichever the frame turns them to
        upright -- and each press is one step of the level, at once. Whether
        one stepped; `silent` is a console with no speaker, whose volume does
        nothing, and whoever asks then says whether another level did."""
        less, more = self.find("-"), self.find("+")
        if less < 0 or more < 0:
            self.fail(f"{where}: no minus and plus beside the level (has {self.names()})")
            return False
        if more not in self.boxes[less]["to"] or less not in self.boxes[more]["to"]:
            self.fail(f"{where}: no arrow leads from the minus to the plus and back, past the bar")
        was = self.level_values()
        self.choose("-")
        low = self.level_values()
        self.choose("+")
        back = self.level_values()
        moved = [k for k in range(2) if back[k] > low[k] and low[k] <= was[k]]
        if not moved and not silent and 'value="off"' not in self.c.ask("get sound"):
            self.fail(f"{where}: the minus and the plus did not step a level ({was}, {low}, {back})")
        # A step is on the tens, so a level of 42 does not come back by its
        # buttons: put it back as it was, for the checks of what is kept.
        lines = ["unlock 0000"] + [f"set {key} {value}" for key, value, now in
                                   zip(("brightness", "volume"), was, back) if value >= 0 and value != now]
        if len(lines) > 1:
            for line in lines + ["lock"]:
                if not self.c.ask(line).startswith("ok"):
                    self.fail(f"{where}: the console refused {line!r}: {self.c.reply!r}")
        return bool(moved)

    @part(covers="setup app:nearby", needs="keys controls cable radios")
    def setup_nearby(self):
        """Nearby switched on brings the step that names the consoles in the
        room. It is switched off again before the setup goes on, so that the
        rest of the walk has a new console's radios."""
        self.choose("On")
        self.asking(12)
        self.choose("Next")
        if self.step() != 16:
            self.fail("with Nearby on, the setup does not come to the consoles nearby")
            return
        self.check("Setup, naming the consoles nearby")
        self.asking(16, answered=False)
        if self.other is None and self.c.can("second"):
            self.do.leave_out("setup_names", "no second console was started for this walk")
        else:
            self.do(self.setup_names)
        self.choose("Back")
        if self.step() != 12:
            self.fail(f"Back does not lead to the step about Nearby (on step {self.step()})")
            return
        self.choose("Off")
        self.asking(12)
        for key in ("beacon", "nearby"):
            if 'value="off"' not in self.c.ask("get " + key):
                self.fail(f"Off leaves {key} on: {self.c.reply!r}")

    def no_bar_over(self, page: str):
        """A page with no top bar gets none painted over its heading: a notice
        comes, goes, and leaves every pixel as it was."""
        self.at(f"Naming a console nearby, a notice over {page}")
        self.c.ask("unlock 0000")
        notice_here(self, Path(tempfile.gettempdir()))
        self.c.ask("lock")

    def name_a_console(self, chip: str):
        """The two pages a console is named on (issue 283), by keys: one press
        picks a ready-made name; the keyboard goes round its edges and has its
        digits behind 123; Cancel goes one step back, then to the list."""
        def named(what: str) -> str | None:
            again = next((n for n in self.names(False) if n.startswith("Rename ")), None)
            if again is None:
                self.fail(f"the console was given {what} and is not offered a new name ({self.names(False)})")
            return again

        def on() -> str:
            return self.boxes[self.s["sel"]]["n"] if self.s["sel"] >= 0 else ""

        self.check("Naming a console nearby, the ready-made names")
        if self.find("Fox") < 0 or self.find("School") < 0:
            self.fail(f"no ready-made names to pick ({self.names(False)})")
            return
        if on() != "Fox":
            self.fail(f"the ready-made names come up on {on()!r}, not on the first")
        self.no_bar_over("the ready-made names")
        self.c.press("ok")
        self.wait(lambda: self.find("Fox") < 0, 3)
        again = named("a ready-made name")
        if again is None or not self.choose(again):
            return
        self.choose("Type a name")
        self.check("Naming a console nearby, the keyboard")
        if on() != "Q":
            self.fail(f"the keyboard comes up on {on()!r}, not on its first key")
        self.no_bar_over("the keyboard")
        for key, expect in (("left", "P"), ("right", "Q"), ("up", "123"), ("down", "Q")):
            self.c.press(key)
            if not self.wait(lambda: on() == expect, 2):
                self.fail(f"{key} on the keyboard leads to {on()!r}, not {expect!r}")
        # The capitals turn small under the ring, and back: it stays on the key.
        for key, then in (("B", "b"), ("DEL", "DEL"), ("abc", "ABC"), ("ABC", "abc"), ("B", "b")):
            self.choose(key)
            self.c.settle(0.3)
            if on() != then:
                self.fail(f"{key!r} pressed on the keyboard leaves the ring on {on()!r}, not on {then!r}")
        for key in ("o", "123", "7", "qwe"):       # small letters after the first
            if not self.wait(lambda: self.find(key) >= 0, 2) or not self.choose(key):
                self.fail(f"no {key!r} on the keyboard ({self.names(False)})")
        self.choose("OK")
        again = named("a typed name")
        if again is None or not self.choose(again):
            return
        self.choose("Type a name")
        self.choose("Cancel")
        if self.find("Type a name") < 0:
            self.fail("Cancel on the keyboard does not lead back to the ready-made names")
        self.choose("Cancel")
        named("a name, and then left alone,")

    @part(covers="setup app:nearby idle", needs="keys controls cable second picture")
    def setup_names(self):
        """The second console comes into range: only then does Name them open
        Nearby's own screen, where the console is given a name, and Home comes
        back to the step. With Nearby switched off on that screen there is
        nobody to listen for, and Home comes back to a setup that has gone on."""
        self.choose("Name them")
        if self.s["screen"] != "Setup":
            self.fail("Name them opened a screen with nobody in the room")
            return
        self.tell_other("set beacon on", "set nearby on")
        if not self.name_them():
            return
        self.check("Nearby, opened from the setup")
        chip = None
        for _ in range(12):
            chip = next((n for n in self.names(False) if n.startswith("Name ")), None)
            if chip or not self.s["more"][1]:
                break
            self.c.press("down")
        if chip:
            self.choose(chip)
            self.name_a_console(chip)
            self.looked_for()
        else:
            self.fail(f"Nearby offers no Name for the console it hears ({self.names(False)})")
        self.c.press("home")
        if not self.wait_screen("Setup"):
            return
        if self.step() != 16:
            self.fail(f"Home from Nearby does not lead back to the step that opened it (on step {self.step()})")
            return
        self.asking(16)
        if not self.name_them():
            return
        self.choose("Sharing: On")
        if self.find("Sharing: Off") < 0:
            self.fail(f"Nearby could not be switched off on its own screen ({self.names(False)})")
        self.c.press("home")
        if self.wait_screen("Setup") and not self.wait(lambda: self.step() == 13, 5.0):
            self.fail(f"with Nearby switched off the setup still waits for a console (on step {self.step()})")

    def tell_other(self, *lines: str):
        """Commands for the second console, each of which it has to take."""
        for line in ("unlock 0000", *lines, "lock"):
            if not self.other.ask(line).startswith("ok"):
                self.fail(f"the other console refused {line!r}: {self.other.reply!r}")

    def looked_for(self):
        """The console just named is asleep, and Find looks for it: its panel
        comes on once and stays on for as long as it rings, and goes dark
        again when nobody picks it up. It comes to the lock screen, whose own
        time to go dark is shorter than the ringing, or with that switched off
        to the screen it was on. It used to go dark in the frame that woke it
        and be woken by the next, three or four times a second for all of it
        (issue 135).

        Muted, it rings all the same and is muted again when the ringing ends,
        which switching Nearby off does too: a console that went on ringing
        would be kept lit for ever."""
        self.at("A sleeping console that is looked for")
        # Nobody has touched it since its own setup, so it is soon asleep.
        self.tell_other("set idle sleep", "set saver 30")
        screen = self.find_other(RINGING)
        if screen != "Locked":
            self.fail(f"looked for, it does not come to the lock screen, but to {screen}")
        self.tell_other("set sound off", "set wakelock off")
        screen = self.find_other(5)
        if screen in IDLE_VIEWS:
            self.fail(f"with the lock screen off it does not come back to its own screen, but to {screen}")
        if 'value="on"' not in self.other.ask("get sound"):
            self.fail(f"muted, it does not ring: {self.other.reply!r}")
        self.tell_other("set nearby off")
        if 'value="off"' not in self.other.ask("get sound"):
            self.fail(f"Nearby switched off does not end the ringing and mute it again: {self.other.reply!r}")
        self.tell_other("set nearby on")   # the setup goes on only while it hears a console

    def find_other(self, seconds: int) -> str:
        """Press Find, watch the sleeping console's panel for `seconds` from
        when it comes on, and say which screen it is on then."""
        other = self.other

        def chip() -> str:                  # it reads "Finding ..." for a while after a press
            return next((n for n in self.names(False) if n.startswith("Find ")), "")

        if not self.wait(lambda: other.state["screen"] == "Asleep", 45.0):
            self.fail(f"the other console does not go to sleep (on {other.state['screen']!r})")
            return other.state["screen"]
        before = len(other.panel_changes())
        if not (self.wait(chip) and self.choose(chip()) and self.wait(lambda: len(other.panel_changes()) > before)):
            self.fail(f"Find does not light the console it looks for ({self.names(False)})")
            return other.state["screen"]
        time.sleep(seconds)
        lit, *more = other.panel_changes()[before:]
        more = [at for at in more if at <= lit + seconds * 1000]
        if more:
            self.fail(f"looked for, its panel comes on and then goes off or on {len(more)} times more "
                      f"in {seconds} seconds")
        return other.state["screen"]

    def name_them(self) -> bool:
        """Into Nearby's screen from the setup, as soon as a console is heard:
        until then its button is there and does nothing."""
        end = time.monotonic() + ANSWER_WAIT
        while self.s["screen"] == "Setup" and time.monotonic() < end:
            if not self.choose("Name them"):
                return False
        return self.wait_screen("Nearby")

    @part(covers="setup", needs="keys touch controls cable panels")
    def setup_upright(self):
        """A small console held upright, where the footer's four buttons are
        closer to each other than the room round a button that still counts as
        a press on it: just inside its edge, each is what is pressed. A Next
        that is dimmed is nobody's, and the gap beside it is Skip's. Then
        Leave setup is used, which asks first, and the setup is over."""
        self.at("The setup's buttons, on a small console held upright")
        if not self.wait_screen("Setup", limit=START_WAIT):
            return
        for line in ("unlock 0000", "set layout vertical", "lock"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        self.c.settle(0.4)
        for go_on in ("Next", "Start"):  # to a step that has all four
            self.choose(go_on)
        self.check("Setup, held upright")
        at = {n: self.find(n) for n in ("Back", "Leave setup", "Skip", "Next")}
        if self.step() != 3 or min(at.values()) < 0:
            self.fail(f"not four buttons under the step ({self.names(False)})")
            return
        box = {n: self.boxes[i]["b"] for n, i in at.items()}

        def inside(name, way, far):
            """The point just inside one edge: `way` 0 is across the frame, 1
            down it, and `far` the edge away from its corner."""
            b = box[name]
            p = [(b[0] + b[2]) // 2, (b[1] + b[3]) // 2]
            p[way] = b[way + 2] - 1 if far else b[way] + 1
            return tuple(p)

        # Where each leads from here, and what comes back from there.
        leads = {"Back": (2, "Start"), "Leave setup": (3, "Carry on"), "Skip": (4, "Back"), "Next": (4, "Back")}
        for name, (to, home) in leads.items():
            for way, far in ((0, False), (0, True), (1, False), (1, True)):
                point = inside(name, way, far)
                self.c.tap(*point)
                if self.step() != to or self.find(home) < 0:
                    self.fail(f"a press at {point}, inside {name} {tuple(box[name])}, pressed something else "
                              f"(on step {self.step()}, with {self.names(False)})")
                    return
                self.choose(home)
        for go_on in ("Next", "Next", "Next", "Keep 0000"):
            self.choose(go_on)
        self.check("Setup, Wi-Fi, held upright")
        self.asking(6, answered=False)
        # The frame lies on its side under a screen held upright, so the row
        # runs down it, and from which end is the way the screen was turned.
        row = 1 if box["Skip"][0] == box["Next"][0] else 0
        after = box["Skip"][row] > box["Next"][row]
        before, (x0, y0, x1, y1) = self.names(), box["Next"]
        beside = inside("Next", row, after)
        for point in (beside, ((x0 + x1) // 2, (y0 + y1) // 2)):
            self.c.tap(*point)
            if self.step() != 6 or self.names() != before:
                self.fail(f"a press at {point}, on a Next that is dimmed, does something "
                          f"(on step {self.step()}, with {self.names(False)})")
                return
        gap = list(beside)
        gap[row] = (beside[row] + inside("Skip", row, not after)[row]) // 2
        self.c.tap(*gap)
        if self.step() != 8:
            self.fail(f"a press between Skip and a dimmed Next is not Skip's (on step {self.step()})")
        for passed in (8, 9):            # the sound; the brightness, with the theme and the saver
            if self.step() == passed:
                self.choose("Skip")
        self.choose("Leave setup")
        self.check("Setup, leaving it")
        self.choose("Leave setup")
        if self.wait_screen("Profiles") and self.step() != 0:
            self.fail(f"it was left, and is not over: {self.c.reply!r}")
        self.levels("with both questions passed by and the setup left")

    @part(covers="setup app:settings cards", needs="keys controls cable")
    def set_up_again(self, titles: dict[str, str]):
        """Settings, the Admin tab, Set up again. Scores and other apps, one
        press, gives Ann those and no game from the card, whose tick would be
        the administrator's approval of a file nothing on the screen has
        named. Each is in the list where games go one by one. And it shows the
        sound and the brightness the console has by then, not a new one's."""
        self.at("Set up again")
        volume = ("set volume 30",) if self.c.can("sound") else ()
        for line in ("unlock 0000", *volume, "set brightness 80", "lock"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        if not self.again():
            return
        self.asking(1)
        self.where = "Set up again, a player's games"
        players: list = []
        for _ in range(20):              # the step whose rows say how many games each player has
            players = sorted((b["b"] for b in self.boxes if re.fullmatch(r"\d+ of \d+", b["n"])),
                             key=lambda b: b[1])
            go_on = next((n for n in ("Start", "Next", "Keep 0000", "Skip") if self.find(n) >= 0), None)
            if players or not go_on or not self.choose(go_on):
                break
        self.levels("set before it, and gone by in it", volume="30", brightness="80")
        if len(players) != 2:
            self.fail(f"not two players to choose games for ({self.names()})")
            return
        self.choose(players[1])
        self.check("Set up again, Ann's games")
        self.choose("Scores and other apps")
        reply = self.c.ask("unlock 0000") and self.c.ask("games 1")
        self.c.ask("lock")
        given = re.search(r'given="([^"]*)"', reply)
        if titles and not given:
            self.fail(f"the cable's console does not say which of the card's games Ann has: {reply!r}")
        elif given and given.group(1):
            self.fail(f"Scores and other apps gave Ann games from the card: {given.group(1)}")
        if titles:
            self.choose("One by one")
            self.check("Set up again, Ann's games one by one")
            listed: set[str] = set()
            for _ in range(30):
                page = self.names(False)
                listed.update(page)
                if self.find(">") < 0 or not self.choose(">") or self.names(False) == page:
                    break
            for folder, title in titles.items():
                if title not in listed:
                    self.fail(f"{title!r} (apps/{folder}) is not in the list to give one by one")
            self.choose("Back")
        self.choose("Back")
        self.choose("Close")
        if self.wait_screen("Profiles"):
            self.admin = False           # every way out of the setup is Guest's
            self.be("Admin", admin=True)

    def admin_tab(self, label: str) -> bool:
        """Settings, by the gear, on the tab with `label`."""
        self.home()
        self.choose("gear", True)
        if not self.wait_screen("Settings"):
            return False
        for _ in range(sum(n == "tab" for n in self.names())):
            if self.find(label) >= 0:
                return True
            self.c.press("tab")
        return self.find(label) >= 0

    def again(self) -> bool:
        """Into Set up again, by the gear, and past its PIN."""
        if not self.admin_tab("Set up again"):
            return False
        if not (self.choose("Set up again") and self.wait_screen("Setup")):
            return False
        if not self.pin_pad():
            self.fail(f"Set up again opened with no PIN ({self.names()[:12]})")
            return False
        self.pin("0000")
        return self.wait(lambda: not self.pin_pad(), 3.0)

    @part(covers="app:settings players", needs="keys touch controls cable")
    def admin_doors(self):
        """Issue 188's other two doors, by keys and by touch. Set up again
        asks the PIN as it opens, 0000 too, refuses a wrong one, and its Close
        goes back to Settings; Change admin PIN asks for the present PIN
        before a new one, so two wrong ones there change nothing. A right PIN
        stands between any three wrong ones: three start the 30-second wait."""
        def press(way: str, name: str):
            at = self.find(name)
            if at < 0:
                raise RuntimeError(f"no {name!r} on {self.s['screen']!r} ({self.names()[:12]})")
            self.press_box(way, self.boxes[at]["b"])

        def typed(way: str, digits: str):
            for d in digits:
                press(way, d)
            press(way, "OK")

        for way in ("keys", "touch"):
            self.at(f"Set up again's PIN, by {way}")
            for visit in ("closed", "typed"):
                if not self.admin_tab("Set up again"):
                    return
                press(way, "Set up again")
                if not self.wait_screen("Setup") or not self.pin_pad():
                    self.fail(f"Set up again, by {way}, opened with no PIN ({self.names()[:12]})")
                    return
                if visit == "closed":
                    press(way, "Close")
                    if not self.wait_screen("Settings") or self.find("Set up again") < 0:
                        self.fail(f"Close on Set up again's PIN, by {way}, does not lead back to Settings")
                        return
                    continue
                typed(way, "1111")
                if self.s["screen"] != "Setup" or not self.pin_pad():
                    self.fail(f"a wrong PIN, by {way}, passed Set up again's ({self.names()[:12]})")
                    return
                typed(way, "0000")
                if not self.wait(lambda: not self.pin_pad(), 3.0):
                    self.fail(f"0000, by {way}, did not open Set up again ({self.names()[:12]})")
                    return
                press(way, "Close")
                if self.wait_screen("Profiles"):
                    self.admin = False           # every way out of the setup is Guest's
                    self.be("Admin", admin=True)
            self.at(f"Change admin PIN asks the present one, by {way}")
            if not self.admin_tab("Change admin PIN"):
                return
            press(way, "Change admin PIN")
            for _ in range(2):          # were it the new PIN's pad, 1111 twice would be stored
                typed(way, "1111")
            self.c.press("back")
            self.wait_screen("Settings")
            if not self.c.ask("unlock 0000").startswith("ok"):
                self.fail(f"two wrong PINs on Change admin PIN, by {way}, changed the PIN: {self.c.reply!r}")
                return
            self.c.ask("lock")
        self.home()

    def ground(self) -> str:
        return self.c.ground()

    def shows(self, ground: str, where: str):
        if not until(lambda: self.ground() == ground):
            self.fail(f"{where}: in the wrong theme, on {self.ground()} and not {ground}")

    def another(self, ground: str, limit: float = SCREEN_WAIT) -> str:
        """The ground once it is no longer `ground`. The cable answers before
        the screen has been drawn again, and on a slow machine that is long
        enough to look twice at the old one."""
        until(lambda: self.ground() != ground, limit)
        return self.ground()

    def picker(self) -> bool:
        return self.choose("name", True) and self.wait_screen("Profiles")

    def pencil(self, player: str):
        """Where the pencil beside a player's bubble is: the nearest control
        with no words on it. None with no such player, or none beside it."""
        at = self.find(player)
        bare = [b["b"] for b in self.boxes if not b["n"] and not b["h"]]
        if at < 0 or not bare:
            return None
        x0, y0, x1, y1 = self.boxes[at]["b"]
        far = lambda b: abs(b[0] + b[2] - x0 - x1) + abs(b[1] + b[3] - y0 - y1)
        near = min(bare, key=far)
        return near if far(near) < 2 * (x1 - x0 + y1 - y0) else None

    def pin(self, digits: str):
        for d in digits:
            self.choose(d)
        self.choose("OK")

    def pin_pad(self) -> bool:
        """The administrator's PIN pad is up: the ten digits and no letters
        (the name field's keyboard has a row of digits too)."""
        self.c.settle(0.2)
        return all(self.find(d) >= 0 for d in "0123456789") and self.find("Q") < 0

    def edit_pin(self):
        """After a pencil or Add Player: the PIN, if this visit has not had it."""
        if self.pin_pad():
            self.pin("0000")

    def press_box(self, way: str, box: list):
        """A control's box pressed by the remote's keys, or by a finger on
        the phone's touch pad at its middle."""
        if way == "keys":
            self.choose(box)
        else:
            w, h = self.c.size
            self.c.touch((box[0] + box[2]) / 2 / w, (box[1] + box[3]) / 2 / h)
            self.c.settle(0.25)

    @part(covers="app:profiles players", needs="keys touch controls")
    def edit_is_admins(self):
        """Issue 188: a player is changed by the administrator alone, and
        only with the PIN given on this visit to the picker. The first pencil
        or Add Player asks for it, by keys and by touch; it is good for the
        rest of the visit; and it is asked again on the next. Keeps where the
        pencils and Add Player stand for no_edit()."""
        self.home()
        self.at("Editing players, the administrator's")
        if not self.picker():
            return
        spots = [self.pencil("Admin"), self.pencil("Ann")]
        add = self.find("Add Player")
        if None in spots or add < 0:
            self.fail(f"the administrator has no pencils or no Add Player ({self.names()})")
            return
        spots.append(self.boxes[add]["b"])
        self.edit_spots = spots
        for way in ("keys", "touch"):
            self.where = f"Ann's pencil, by {way}"
            self.press_box(way, spots[1])
            if not self.pin_pad():
                self.fail(f"Ann's pencil, by {way}, asked the administrator no PIN ({self.names()[:12]})")
                return
            self.pin("0000")
            if self.find("Remove") < 0:
                self.fail(f"the right PIN, by {way}, did not open Ann's menu ({self.names()[:12]})")
                return
            self.choose("Cancel")
            self.wait(lambda: self.find("Guest") >= 0, 3.0)
            self.where = f"Add Player after the PIN, by {way}"
            self.press_box(way, spots[2])
            if self.pin_pad() or self.find("Q") < 0:
                self.fail(f"Add Player, by {way}, after the PIN asked it again or opened no keyboard "
                          f"({self.names()[:12]})")
                return
            self.c.press("back")
            self.wait(lambda: self.find("Guest") >= 0, 3.0)
            self.where = f"The administrator's pencil after the PIN, by {way}"
            self.press_box(way, spots[0])
            if self.pin_pad() or self.find("Remove") < 0 and self.find("Rename") < 0:
                self.fail(f"the administrator's pencil, by {way}, asked the PIN twice in one visit "
                          f"({self.names()[:12]})")
                return
            self.choose("Cancel")
            # A new visit is a new PIN.
            self.home()
            if not self.picker():
                return
            self.where = f"Add Player on the next visit, by {way}"
            self.press_box(way, spots[2])
            if not self.pin_pad():
                self.fail(f"Add Player, by {way}, on a new visit asked no PIN ({self.names()[:12]})")
                return
            self.c.press("back")
            self.wait(lambda: self.find("Guest") >= 0, 3.0)
        self.home()

    @part(covers="app:profiles players", needs="keys touch controls")
    def no_edit(self, player: str):
        """Issue 188: for a player or Guest the picker has no pencil and no
        Add Player for the selector to stop on, and a finger where they stand
        for the administrator edits nobody."""
        self.home()
        self.at(f"No pencils for {player}")
        if not self.picker():
            return
        self.check(f"Choose your profile as {player}", self.controls)
        if self.find("Add Player") >= 0:
            self.fail(f"{player} is offered Add Player")
        for who in ("Admin", "Ann"):
            if self.pencil(who) is not None:
                self.fail(f"{player} has a pencil beside {who} ({self.names()})")
        for spot, what in zip(getattr(self, "edit_spots", []), ("the administrator's pencil",
                                                               "Ann's pencil", "Add Player")):
            self.press_box("touch", spot)
            # A player's own cell may reach there (issue 187): choosing a player, the
            # note about Guest or the pad that asks for the PIN is all it may do.
            if self.find("Remove") >= 0 or self.find("Q") >= 0 or "gear" in self.names(True):
                self.fail(f"a finger where {what} stands opened something for {player} "
                          f"(on {self.s['screen']!r}: {self.names()[:12]})")
                return
            if self.pin_pad():
                self.c.press("back")
                self.wait(lambda: self.find("Guest") >= 0, 3.0)
            elif self.find("OK") >= 0:
                self.guest_told = True
                self.choose("OK")
            if self.s["screen"] != "Profiles" or self.find("Guest") < 0:
                self.home()
                if not self.picker():
                    return
        self.home()

    def guest_note(self, player: str):
        """Guest's scores are not saved: said the first time Guest is chosen
        after a start, never again, and never for anybody else."""
        noted = self.s["screen"] == "Profiles" and self.find("OK") >= 0
        due = player == "Guest" and not self.guest_told
        if noted != due:
            self.fail(f"the note about Guest is {'up' if noted else 'missing'} after choosing {player}")
        if noted:
            self.guest_told = True
            self.check("The note about Guest", set())
            self.choose("OK")

    def be(self, player: str, admin: bool = False):
        self.home()
        self.at(f"Player: {player}")
        if not self.picker():
            return
        self.check(f"Choose your profile, choosing {player}", self.controls)
        if admin:
            if not self.admin:
                self.choose(player)
                self.check("Admin PIN pad", set())
                self.c.press("back")
                if self.s["screen"] != "Profiles" or self.find("Guest") < 0:
                    self.fail("Back on the PIN pad does not lead to the player list")
                    self.picker()
            # The PIN is asked every time, of the administrator too.
            self.choose(player)
            if not self.pin_pad():
                self.fail(f"choosing {player}, already the administrator: {self.admin}, asked no PIN")
            self.pin("0000")
        else:
            self.choose(player)
            self.guest_note(player)
        self.admin = admin
        self.wait_screen("Launcher")
        self.check(f"Launcher as {player}", self.launcher_header)

    def tiles(self) -> list[tuple]:
        """The launcher's tiles, each its words and its box: much taller than
        a button. In the order they stand, a row at a time: the program lists
        its controls in no order it promises, and the same page came back in
        another one on the emulated ESP32."""
        return sorted(((b["n"], b["b"]) for b in self.boxes if not b["h"] and b["b"][3] - b["b"][1] >= 36),
                      key=lambda tile: (tile[1][1], tile[1][0]))

    def pages(self):
        """Every launcher page, from the first, by the remote's own page key."""
        self.home()
        for _ in range(12):
            before = self.tiles()
            self.c.press("prev")
            self.c.settle(0.25)
            if self.tiles() == before:
                break
        for page in range(1, 16):
            yield page, self.tiles()
            before = self.tiles()
            for _ in range(2):
                self.home()
                self.c.press("next")
                self.c.settle(0.25)
                if self.tiles() != before:
                    break
            if self.tiles() == before:
                return

    @part(covers="games launcher selector", needs="keys controls")
    def games(self, who: str):
        seen = 0
        self.opened.setdefault(who, set())
        for page, tiles in self.pages():
            self.at(f"Launcher page {page} as {who}: {', '.join(n for n, _ in tiles)}")
            self.check(f"Launcher page {page} as {who}", self.launcher_header)
            for tile in tiles:
                if self.tile_names and tile[0] not in self.tile_names:
                    self.fail(f"the tile {tile[0]!r} is no app's name: add its icon's letters to app_ids()")
                if not self.wanted(tile[0]):
                    continue
                seen += 1
                if [t for t in self.tiles()] != tiles:
                    self.fail(f"coming back from an app turned the page ({[n for n, _ in self.tiles()]})")
                    break
                self.app(*tile, who)
        print(f"  opened {seen}", flush=True)
        if self.chosen and who == "Admin":      # who is shown every game
            missing = self.chosen - {self.ids.get(name) for name in self.opened[who]}
            if missing:
                self.fail(f"never opened {', '.join(sorted(missing))}")

    def wanted(self, tile: str) -> bool:
        """Whether this walk opens that tile: --games may name only some."""
        return self.chosen is None or self.ids.get(tile) in self.chosen

    def play_one(self, app_id: str):
        """Find one game's tile and give it everything games() gives it."""
        title = next((t for t, i in self.ids.items() if i == app_id), None)
        self.opened.setdefault("Guest", set())
        for _, tiles in self.pages():
            tile = next((t for t in tiles if title and t[0].startswith(title)), None)
            if tile:
                before = len(self.do.took)
                self.app(*tile, "Guest")
                ran = {name for name, _ in self.do.took[before:]}
                if not ran & {play.__name__ for play in PLAYS.get(app_id, {}).values()}:
                    self.fail(f"{app_id!r} was asked for by --play and only opened, not played")
                return
        self.fail(f"no tile for {app_id!r}")

    def app(self, tile: str, box: list, who: str):
        self.where = f"{tile} as {who}"
        if not self.choose(box):
            return
        if not self.wait(lambda: self.s["screen"] != "Launcher" or self.s["stage"]):
            self.fail("its tile does not open it")
            return
        self.opened.setdefault(who, set()).add(tile)
        if self.s["stage"]:          # the group games' tile: drawn over the launcher
            self.group_tile(f"{tile} as {who}")
            return
        time.sleep(1.9)              # the splash, which goes on by itself
        self.c.settle(0.3)
        title = self.s["screen"]
        self.opened[who].add(title)
        header = self.controls if title == "Profiles" else self.bar
        self.check(f"{tile} as {who}", header)
        print(f"   {tile} ({title}): {len(self.boxes)} controls", flush=True)
        body = [b for b in self.boxes if not b["h"]]
        if body and self.s["sel"] >= 0 and self.boxes[self.s["sel"]]["h"]:
            self.fail("it opens with the selector on the header")
        # Not on these two: OK there changes the player or a setting, and each has a walk of its own.
        if body and title not in ("Profiles", "Settings") and self.wake():
            self.c.press("ok", 0.12)
            self.c.settle(0.3)
            if self.s["screen"] not in ("Launcher", "Asleep", "Locked"):
                self.check(f"{tile} as {who}, after OK")
        for way, play in sorted(PLAYS.get(self.ids.get(title, ""), {}).items()):
            self.where = f"{tile} as {who}, played by {way}"
            self.do(play, self)
        self.where = f"{tile} as {who}"
        for _ in range(5):           # Back, as often as the screen is deep
            if self.s["screen"] == "Launcher":
                break
            self.c.press("back")
            self.wait(lambda: self.s["screen"] == "Launcher", 1.0)
        if self.s["screen"] != "Launcher":
            self.fail(f"Back does not lead out (on {self.s['screen']!r}: {self.names()})")
        self.home()

    def group_tile(self, name: str):
        """How to join the group games, with nobody in the room: every game can
        be reached, nothing underneath can, and Back leads home."""
        self.check(name)
        if len(self.boxes) < len(PARTY_GAMES) + 1:
            self.fail(f"it offers {len(self.boxes)} controls, not the games and End")
        self.dead_ends()
        self.c.press("back")
        if not self.wait(lambda: not self.s["stage"] and self.s["screen"] == "Launcher"):
            self.fail("Back does not lead home")

    @part(covers="party launcher", needs="keys controls phones")
    def party_tile(self):
        """The group games by their tile (issue 326): first on the launcher, on
        to the games by itself once somebody has joined, and straight to the
        games when they are still there."""
        self.at("The group games' tile")
        first = next(self.pages())[1][:1]
        if not first:
            self.fail("there is no tile")
            return
        self.where = f"The first tile, {first[0][0]}"
        self.choose(first[0][1])
        if not self.wait(lambda: self.s["stage"] == 1):
            self.fail("it does not open the group games")
            return
        self.c.settle(0.5)
        joining = [b["b"] for b in self.boxes]
        phone = self.c.phone()
        phone.sync()
        want = phone.answers + 1
        phone.send("name Player4")
        if not until(lambda: phone.answers >= want):
            self.fail("nobody could join")
        if not self.wait(lambda: self.s["stage"] and [b["b"] for b in self.boxes] != joining, 20):
            self.fail("it does not go on to the games once somebody has joined")
        self.check("The group games, after the first has joined")
        games = [b["b"] for b in self.boxes]
        self.c.press("back")
        self.wait(lambda: not self.s["stage"])
        self.choose(first[0][1])
        if not self.wait(lambda: self.s["stage"] == 1 and [b["b"] for b in self.boxes] == games):
            self.fail("opened again with somebody there, it does not start at the games")
        self.c.press("back")
        self.wait(lambda: not self.s["stage"])
        phone.sock.close()

    @part(covers="launcher idle", needs="keys controls cable")
    def header_controls(self):
        self.home()
        self.at("The header's own controls")
        self.do(self.header_speaker)
        if self.pose:
            for want in ("off", "on"):
                self.choose("rotate", True)
                if f'value="{want}"' not in self.c.ask("get auto_rotate"):
                    self.fail(f"the rotation lock did not turn Auto {want}")
                if "rotate" not in self.names(True):
                    self.fail("the rotation lock left the header when pressed")
        self.do(self.join_card)
        self.choose("lock", True)
        if self.wait_screen("Asleep"):
            time.sleep(1.5)             # the press that locked it must not wake it
            if self.s["screen"] != "Asleep":
                self.fail(f"it locked and then woke by itself, on {self.s['screen']!r}")
        self.c.press("ok")
        if self.wait_screen("Locked"):
            self.check("Lock screen")
            self.where = "Lock screen"
            self.hold_to_unlock()
            self.wait_screen("Launcher")
            self.admin = False           # going idle ends the administrator's session

    @part(covers="launcher", needs="keys controls cable sound")
    def header_speaker(self):
        was = self.c.ask("get sound")
        self.choose("speaker", True)
        if self.c.ask("get sound") == was:
            self.fail(f"the header's speaker changed nothing: {was!r}")
        self.choose("speaker", True)
        if self.c.ask("get sound") != was:
            self.fail(f"the header's speaker, pressed again, did not put the sound back: {self.c.reply!r}")

    @part(covers="launcher party", needs="keys controls phones")
    def join_card(self):
        self.choose("phone", True)
        if not self.wait(lambda: self.s["stage"] == 1):
            self.fail("the phone control shows no card")
        self.check("Join card")
        self.c.press("back")
        if not self.wait(lambda: self.s["stage"] == 0):
            self.fail("Back does not put the join card away")

    def dead_ends(self):
        """On a screen over the firmware's, an arrow that leads nowhere does
        nothing: what is underneath is neither seen nor pressed."""
        boxes = [b["b"] for b in self.boxes]
        for i, box in enumerate(boxes):
            for arrow, to in zip(ARROWS, self.boxes[i]["to"]):
                if to >= 0:
                    continue
                if not self.go(box):
                    return
                self.c.press(arrow)
                if not self.s["stage"] or [b["b"] for b in self.boxes] != boxes or self.s["sel"] != i:
                    self.fail(f"{arrow} from {box} leads nowhere and yet did something")
                    return

    @part(covers="party selector", needs="keys controls phones")
    def party(self):
        self.home()
        self.at("Group games")
        self.choose("phone", True)
        if not self.wait(lambda: self.s["stage"] == 1):
            self.fail("no card")
            return
        self.where = "Join card"
        self.dead_ends()
        self.choose(min(self.boxes, key=lambda b: b["b"][0])["b"])     # Party games, on the left
        self.check("Party, the list of games")
        self.dead_ends()
        count = len(self.boxes)
        end = max(range(count), key=lambda n: self.boxes[n]["b"][1])     # End, at the foot
        games = [n for n in range(count) if n != end]
        if len(games) < len(PARTY_GAMES):
            self.fail(f"the list offers {len(games)} games")
        for number, i in enumerate(games, 1):
            self.where = f"Party game {number}"
            if self.s["stage"] != 1 or len(self.boxes) != count or not self.wake():
                self.fail("the list of games is not there")
                break
            if not self.go(self.boxes[i]["b"]) or self.s["sel"] != i:
                self.fail("cannot be selected")
                continue
            self.c.press("ok", 0.12)
            self.c.settle(0.3)
            if not self.s["stage"]:
                self.fail("OK on it leaves the party games")
                break
            if len(self.boxes) == count:
                self.fail("OK on it does not open it")
                continue
            self.check(f"Party game {number}, lobby")
            self.dead_ends()
            self.c.press("back")
            # A 4K frame under the sanitizers takes longer than a fixed pause.
            self.wait(lambda: self.s["stage"] == 1 and len(self.boxes) == count)
        for _ in range(3):
            if self.s["stage"]:
                self.c.press("back")
                self.c.settle(0.3)
        if self.s["stage"]:
            self.fail("Back does not leave the party games")

    @part(covers="party", needs="keys controls phones")
    def party_play(self):
        """Three phones play every party game to its scores, with the remote's
        arrows pressed all the way through."""
        self.home()
        self.at("Party games, played")
        phones = []
        for n in range(3):
            # One at a time, each seated before the next: the first seated leads.
            phone = self.c.phone()
            phones.append(phone)
            phone.sync()
            want = phone.answers + 1
            phone.send(f"name Player{n + 1}")
            if not until(lambda: phone.answers >= want):
                self.fail(f"Player{n + 1} was never seated")
        lead = phones[0]
        for game in PARTY_GAMES:
            self.where = f"Party game {game}, played"
            lead.send(f"pick {game}")
            if not until(lambda: lead.stage.get("mode") == "lobby" and lead.stage.get("game") == game):
                self.fail(f"picking it does not open its lobby (phone says {lead.stage})")
            # A game with a choice first (the quiz: which, then how hard)
            # takes the first offered at each step.
            for _ in range(4):
                asked = lead.stage.get("ask")
                if not asked:
                    break
                lead.send("choose 0")
                until(lambda: lead.stage.get("ask") != asked or lead.stage.get("mode") != "lobby")
            lead.send("start")
            seen, acted, limit, arrow, drawn = set(), {}, time.monotonic() + 240, 0, 0
            while time.monotonic() < limit:
                stages = [p.stage for p in phones]
                if stages[0].get("mode") == "scores":
                    break
                if stages[0].get("mode") == "play" and stages[0].get("game") == game:
                    phase = stages[0].get("phase")
                    phase = "draw" if phase == "guess" else phase
                    if phase not in seen:
                        seen.add(phase)
                        self.c.settle()
                        self.c.shot(f"Party game {game}, {phase}", self.shots)
                    for n, p in enumerate(phones):
                        move = self.party_move(game, p.stage, phones, n)
                        key = (p.stage.get("prompt") or p.stage.get("q") or p.stage.get("drawer"), p.stage.get("phase"),
                               p.stage.get("typed"), p.stage.get("n"), len(p.stage.get("answers") or []), move)
                        if move and acted.get(n) != key:
                            acted[n] = key
                            p.send(move)
                    if phase == "reveal":
                        time.sleep(0.3)
                        drawn += 1
                        # Draw and guess goes on until it is ended: once more
                        # than one drawing each, the leader ends it.
                        lead.send("end" if game == "draw" and drawn > len(phones) else "next")
                        until(lambda: lead.stage.get("phase") != "reveal")
                self.c.press(ARROWS[arrow % 4])
                arrow += 1
                if not self.s["stage"]:
                    self.fail("an arrow on the remote ended it")
                    break
            else:
                self.fail(f"never reached the scores (phone says {lead.stage})")
            if seen and "ready" not in seen:
                self.fail("no question was announced before it was asked")
            if lead.stage.get("mode") == "scores":
                points = [p.stage.get("points", 0) for p in phones]
                print(f"   {game}: {sorted(seen)}, points {points}", flush=True)
                if not any(points):
                    self.fail("nobody scored")
                self.check(f"Party game {game}, scores")
                self.dead_ends()
            lead.send("pick list")
            until(lambda: lead.stage.get("mode") == "pick")
        for p in phones:
            p.sock.close()
        for _ in range(3):
            if self.s["stage"]:
                self.c.press("back")
                self.c.settle(0.3)
        if self.s["stage"]:
            self.fail("Back does not leave the party games")

    @staticmethod
    def party_move(game: str, told: dict, phones: list, n: int) -> str | None:
        """What player `n` does next, from what their phone shows."""
        phase = told.get("phase")
        if game == "map" and phase == "aim" and not told.get("placed"):
            return f"g pin {10 + n * 20} {20 + n * 5}"
        if game == "draw" and phase == "draw":
            return "g d 1 1 100 100 300 300 500 200"
        if game == "draw" and phase == "guess" and not told.get("got"):
            return next((f"g guess {p.stage['word']}" for p in phones if p.stage.get("word")), None)
        if game == "bluff" and phase == "write" and not told.get("done"):
            return f"g fake something odd {n}"
        if game == "bluff" and phase == "vote" and not told.get("done"):
            return next((f"g vote {i}" for i, a in enumerate(told.get("answers", [])) if not int(a[1])), None)
        if game == "spell" and told.get("myTurn") and told.get("say"):
            return f"g letter {told['say'][len(told.get('typed', ''))]}"
        if game == "race" and phase == "answer" and not told.get("done"):
            a, op, b = told["q"].split()[:3]
            want = int(a) + int(b) if op == "+" else int(a) - int(b) if op == "-" else int(a) * int(b)
            opts = told.get("opts", [])
            # The third phone always wrong, so every sum has a miss in it.
            pick = next((i for i, v in enumerate(opts) if v != want), 0) if n == 2 else opts.index(want)
            return f"g opt {pick}"
        if game == "quiz" and phase == "answer" and not told.get("done"):
            # The answer is not on the phone until the reveal, so each player
            # takes a different button: one of them is right most questions.
            return f"g opt {n % max(1, len(told.get('opts') or []))}"
        if game == "more" and phase == "pick" and not told.get("done"):
            return f"g side {n % 2}"
        if game == "names" and phase == "name" and not told.get("done"):
            # Each player takes the list from their own place in it, so some
            # answers are shared (1 point) and some are not (3).
            words = party_names(told["list"], told["letter"])
            given = len(told.get("found") or [])
            choice = (words[n + given:] or words)[0]
            return f"g name {choice}"
        return None

    @part(covers="app:settings", needs="keys controls cable")
    def settings(self):
        self.home()
        self.at("Settings, by the gear")
        self.choose("gear", True)
        if not self.wait(lambda: self.s["screen"] != "Launcher"):
            self.fail("the gear does not open Settings")
            return
        stepped = 0
        for i in range(sum(n == "tab" for n in self.names())):
            self.check(f"Settings, tab {i + 1}", self.bar)
            if self.find("+") >= 0:
                stepped += self.step_level(f"Settings, tab {i + 1}", silent=not self.c.can("sound"))
            for label in ("Change admin PIN",):
                if self.find(label) >= 0:
                    self.choose(label)
                    self.check("The present PIN's pad", set())
                    self.pin("0000")
                    self.check("New PIN pad", set())
                    self.c.press("back")
                    if self.find(label) < 0:
                        self.fail("Back on the new PIN pad does not lead to Settings")
            self.c.press("tab")
        if not stepped:
            self.fail("no level of Settings' steps by its minus and plus")
        self.home()


    @part(covers="app:settings", needs="keys controls cable sound")
    def sound_sets(self):
        """The set of sounds, on Settings' Sound tab: on goes round all of them
        and back to the first, back undoes it, the name plays a sample and
        changes nothing, and the console agrees. What a set sounds like is
        test/host/sound_sets_test.cpp's."""
        self.home()
        self.at("Settings, the sets of sounds")
        first = self.sound_set()
        self.choose("gear", True)
        if not self.wait_screen("Settings"):
            self.fail("the gear does not open Settings")
            return
        for _ in range(sum(n == "tab" for n in self.names())):
            if self.find("Say hello") >= 0:
                break
            self.c.press("tab")
        seen = []
        for _ in range(40):                     # more than there will be sets
            now = self.sound_set()
            self.check(f"Settings, sound set {now}", self.bar)
            if self.find(f"Sound set: {now}") < 0:
                self.fail(f"the tab does not name the set in use, {now}: {self.names()}")
                return
            seen.append(now)
            if not self.choose(">"):
                return                          # said by choose()
            if self.sound_set() == first:
                break
        if first != "Smooth" or "As the theme" not in seen or len(set(seen)) != len(seen) or self.sound_set() != first:
            self.fail(f"> does not go round the sets once ({first} first, then {seen})")
        self.choose("<")
        if self.sound_set() != seen[-1]:
            self.fail(f"< from {first} is {self.sound_set()}, not {seen[-1]}")
        self.choose(f"Sound set: {seen[-1]}")
        if self.sound_set() != seen[-1]:
            self.fail("playing a sample changed the set")
        for line in ("unlock 0000", 'set sound_set "as the theme"', f"set sound_set {seen[1].lower()}"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        if self.sound_set() != seen[1]:
            self.fail(f"the console did not take the set it was given: {self.c.reply!r}")
        if self.c.ask("set sound_set bagpipes").startswith("ok"):
            self.fail("the console took a set that is not there")
        self.c.ask(f"set sound_set {first}")
        self.c.ask("lock")
        self.home()

    @part(covers="app:settings", needs="keys touch controls cable sound")
    def sound_edges(self):
        """By touch: the volume's minus and plus and the set's < and > under
        them are nearer each other than a finger's slop, and a press inside
        one is that one's alone, down to its edge."""
        self.at("Settings, the volume beside the sets of sounds")
        if not self.admin_tab("Say hello"):
            return
        w, h = self.c.size

        def state() -> tuple:
            found = re.search(r'value="([^"]*)"', self.c.ask("get volume"))
            return found.group(1) if found else "", self.sound_set()

        first = state()
        for above, below in (("-", "<"), ("+", ">")):
            for name, foot in ((above, True), (below, False)):
                at = self.find(name)
                if at < 0:
                    self.fail(f"no {name!r} on the Sound tab ({self.names()})")
                    return
                x0, y0, x1, y1 = self.boxes[at]["b"]
                edge = (y1 - y0) / 16               # two of the firmware's 32 rows
                was = state()
                self.c.touch((x0 + x1) / 2 / w, (y1 - edge if foot else y0 + edge) / h)
                self.c.settle(0.25)
                now = state()
                if (was[0] != now[0], was[1] != now[1]) != (foot, not foot):
                    self.fail(f"a press on the {'foot' if foot else 'head'} of {name} made volume and set {was} into {now}")
        if state()[1] != first[1]:
            self.fail(f"> does not undo <: {first[1]} is now {state()[1]}")
        for line in ("unlock 0000", f"set volume {first[0]}"):    # a step is on the tens, 42 is not
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        self.c.ask("lock")
        self.home()

    def sound_set(self) -> str:
        found = re.search(r'value="([^"]*)"', self.c.ask("get sound_set"))
        return found.group(1) if found else ""

    @part(covers="app:profiles players", needs="keys controls")
    def players(self):
        """The administrator's screens in the player picker, and back out of each."""
        self.home()
        self.at("Adding and editing a player")
        if not self.picker():
            return
        self.choose("Add Player")
        if not self.pin_pad():                       # the first edit of a visit (issue 188)
            self.fail(f"Add Player asked the administrator no PIN ({self.names()[:12]})")
            return
        self.pin("0000")
        self.check("New player, the keyboard", set())
        self.c.press("back")
        if self.find("Add Player") < 0:
            self.fail("Back on the keyboard does not lead to the player list")
            return
        self.choose("Add Player")
        self.edit_pin()
        for letter in "Ann":
            self.choose(letter)
        self.choose("OK")
        self.check("Player list with a new player", self.controls)
        if not any(n.upper().startswith("ANN") for n in self.names()):
            self.fail(f"the new player is not listed ({self.names()})")
            return
        pencil = self.pencil("Ann")
        if not pencil or pencil == self.pencil("Admin"):
            self.fail(f"no pencil beside the new player ({self.names()})")
            return
        if not self.go(pencil):
            return
        self.c.press("ok", 0.12)
        self.edit_pin()                              # good for the visit once given
        self.check("A player's menu", set())
        for item in ("Games", "Theme and saver", "Rename"):
            self.where = "A player's menu"
            self.choose(item)
            self.check(f"A player's menu, {item}", set())
            self.c.press("back")
            if item == "Rename":     # its Cancel goes all the way to the list
                break
            if self.find(item) < 0:
                self.fail(f"Back from {item} does not lead to the player's menu ({self.names()})")
                return
        if self.find("Add Player") < 0:
            self.fail("Back from Rename does not lead to the player list")
        self.home()


    # ------------------------------------------- what the documents promise
    # Each step below proves a promise docs/TESTS.md lists, on the program
    # itself rather than on a piece of it.

    def new_console_defaults(self):
        """PRIVACY.md: Bluetooth is off until the administrator switches it
        on, and Nearby is a second switch on top of it. README: sound and
        brightness start in the middle. Asked before the setup answers
        anything, so it is what every new console has."""
        self.at("A new console's radios, sound and brightness")
        for key in ("beacon", "nearby"):
            reply = self.c.ask("get " + key)
            if 'value="off"' not in reply:
                self.fail(f"a new console has {key} {reply!r}, not off")
        self.levels("on a new console")

    def dimmed(self, title: str) -> bool:
        """A game shown and not played here: its tile opens what it needs."""
        return self.ids.get(title) in self.c.dimmed

    def levels(self, when: str, volume: str = "42", brightness: str = "62"):
        """The sound and the brightness the console has. Not told otherwise,
        those of a new one: the middles of 0 to 85 and of 25 to 100."""
        for key, value in (("volume", volume), ("brightness", brightness)):
            if key == "volume" and not self.c.can("sound"):
                self.do.leave_out("the volume " + when, self.c.cannot["sound"])
                continue
            if f'value="{value}"' not in self.c.ask("get " + key):
                self.fail(f"{when}, the {key} is not {value}: {self.c.reply!r}")

    @part(covers="players", needs="keys controls")
    def pin_every_time(self):
        """README: the PIN is asked every time, even straight after it was
        typed -- being the administrator is no evidence of who holds the
        console now."""
        self.home()
        self.at("The PIN, asked again of the administrator")
        if not self.picker():
            return
        self.choose("Admin")
        if self.s["screen"] != "Profiles" or not all(self.find(d) >= 0 for d in "0123456789"):
            self.fail(f"choosing the administrator again asked no PIN (on {self.s['screen']!r}: {self.names()[:12]})")
        self.c.press("back")
        self.wait(lambda: self.find("Guest") >= 0, 3.0)
        # The administrator's own pencil: behind it are the name and the
        # games of the one who may change everybody's.
        self.where = "The administrator's pencil"
        pencil = self.pencil("Admin")
        if not pencil or not self.go(pencil):
            self.fail(f"no pencil beside the administrator ({self.names()})")
            return
        self.c.press("ok", 0.12)
        if self.s["screen"] != "Profiles" or not all(self.find(d) >= 0 for d in "0123456789"):
            self.fail(f"it asked no PIN (on {self.s['screen']!r}: {self.names()[:12]})")
        self.c.press("back")
        self.wait(lambda: self.find("Guest") >= 0, 3.0)
        self.home()

    @part(covers="game:math storage", needs="keys controls")
    def practises(self, who: str):
        """A visit to Math's Practice: a level picked, a sum answered, Home.
        Practice is what writes a player's file, which guest_kept_nothing()
        and Reset device read, and the walk through the tiles need not come
        by it: OK on a game's first screen is Play. As Guest nothing of it
        may be stored."""
        self.at(f"Math's Practice as {who}")
        for _, tiles in self.pages():
            box = next((b for n, b in tiles if n == "Math"), None)
            if box is not None:
                self.choose(box)
                break
        else:
            self.fail("no Math tile on any page")
            return
        self.wait(lambda: self.find("Practice") >= 0 or self.find("New game") >= 0)
        if self.find("New game") >= 0:
            self.choose("New game")
        if not self.wait(lambda: self.find("Practice") >= 0) or not self.choose("Practice"):
            self.fail(f"no Practice to choose (on {self.s['screen']!r}, with {self.names(False)})")
            return
        self.c.settle(0.3)
        level = next((b["b"] for b in self.boxes if not b["h"] and b["n"] != "Back"), None)
        if level is None or not self.choose(level):
            self.fail(f"no level to practise (with {self.names(False)})")
            return
        answers = lambda: [b["b"] for b in self.boxes if not b["h"] and b["n"].isdigit()]
        if not self.wait(lambda: len(answers()) >= 4) or not self.choose(answers()[0]):
            self.fail(f"no sum to answer (with {self.names(False)})")
        self.home()

    @part(covers="app:profiles players idle", needs="keys controls cable theme")
    def own_theme(self, player: str, slot: int):
        """README: the administrator may give a player a theme of their own,
        and the screen that asks for a profile is in the console's all the
        same, whoever played last. Called while that player plays."""
        self.home()
        self.at(f"{player}'s own theme")

        def cable(*lines: str):
            for line in lines:
                if not self.c.ask(line).startswith("ok"):
                    self.fail(f"the console refused {line!r}: {self.c.reply!r}")

        was = re.search(r'value="([^"]+)"', self.c.ask("get theme"))
        was = was.group(1) if was else "Dark"
        one, two = [t for t in ("Paper", "Ocean", "Dusk") if t != was][:2]
        cable("unlock 0000", f"look {slot} theme console")
        consoles = self.ground()
        cable(f"look {slot} theme {one}")
        if self.another(consoles) == consoles:
            self.fail(f"{player}'s launcher is not in the theme {player} was given")
        asked = "Choose your profile"
        self.picker()
        self.shows(consoles, f"{asked}, after {player}")
        self.choose("lock", True)
        self.wait_screen("Asleep")
        self.c.press("ok")
        if self.wait_screen("Locked"):
            self.shows(consoles, f"The lock screen over {asked!r}")
        self.unlock()
        self.wait_screen("Profiles")
        self.shows(consoles, f"{asked}, after the lock screen")
        # The cable changes both while it is up: the console's is on it at
        # once, the player's not before they are chosen.
        cable("unlock 0000", f"set theme {two}")
        new = self.another(consoles)
        if new == consoles:
            self.fail(f"{asked}: a theme set over the cable is not on it")
        cable(f"look {slot} theme {was}")
        self.shows(new, f"{asked}, with {player}'s theme changed over the cable")
        self.choose(player)
        self.wait_screen("Launcher")
        self.shows(consoles, f"The launcher, {player} chosen")
        self.picker()
        self.shows(new, f"{asked}, after {player} again")
        self.home()
        self.shows(consoles, "The launcher, with nobody chosen")
        cable(f"look {slot} theme console", f"set theme {was}", "lock")

    def try_theme(self):
        """The administrator on the second player's Theme and saver: a theme
        is on the screen as it is picked, off it with Back, and on it again
        with the page. Leaves one on, and that page open."""
        consoles = self.ground()
        pencil = self.pencil("Ann") if self.picker() else None
        if not pencil or not self.go(pencil):
            self.fail(f"no second player to edit ({self.names()})")
            return
        self.c.press("ok", 0.12)
        self.edit_pin()                              # as in players()
        self.choose("Theme and saver")
        for _ in range(3):              # the first may be the console's own
            self.choose(">")
            if self.another(consoles, 5.0) != consoles:
                break
        own = self.ground()
        if own == consoles:
            self.fail("a theme picked for a player is not on the screen")
        self.c.press("back")
        self.shows(consoles, "A player's menu, back from Theme and saver")
        self.choose("Theme and saver")
        self.shows(own, "Theme and saver, opened again")

    def left_alone(self, back=lambda where: None):
        """The administrator's console until the screen saver comes up by
        itself, and Guest's once it is back. back() looks at the lock screen
        and at the first screen after it."""
        was = re.search(r'value="(\d+)"', self.c.ask("get saver"))
        for line in ("unlock 0000", "set idle saver", "set saver 30", "lock"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        if not self.wait(lambda: self.s["screen"] == "ScreenSaver", 60.0):
            self.fail(f"no screen saver after 30 seconds (on {self.s['screen']!r})")
            return
        self.c.press("ok")
        if self.wait_screen("Locked"):
            back("The lock screen")
        if not self.unlock():
            self.fail(f"the console does not come back from the saver (on {self.s['screen']!r})")
        back("The screen after it")
        self.admin = False
        self.home()
        if self.wait_screen("Launcher"):
            self.check("Launcher after the screen saver", self.launcher_header)
        reply = self.c.ask("unlock 0000") and self.c.ask("profiles")
        if 'active="guest"' not in reply:
            self.fail(f"after the screen saver the console is not Guest's: {reply!r}")
        for line in (f"set saver {was.group(1) if was else 120}", "set idle saver-then-sleep", "lock"):
            self.c.ask(line)

    @part(covers="idle players", needs="keys controls cable")
    def idle_ends_admin(self):
        """README: a console put down is nobody's. Left alone as the
        administrator until the screen saver comes up by itself, it comes back
        as Guest -- by the clock, not by the padlock header_controls() presses."""
        self.home()
        self.at("Left alone as the administrator")
        self.left_alone()

    @part(covers="idle players", needs="keys controls cable theme")
    def idle_ends_a_theme(self):
        """A theme being picked for a player goes with the session too."""
        self.home()
        self.at("Left alone over a theme being picked")
        consoles = self.ground()
        self.try_theme()
        self.left_alone(lambda where: self.shows(consoles, where + ", over a theme being picked"))
        for line in ("unlock 0000", "look 1 theme console", "lock"):
            self.c.ask(line)

    @part(covers="storage players app:settings", needs="keys controls cable restart")
    def reset_device(self, data: Path | None):
        """README and PRIVACY.md: Reset device erases every player, score and
        setting, and restarts. Two presses on the same button, then the admin
        PIN (issue 188: a wrong one erases nothing); then the console is the
        one it was new, and nothing of the players is left in its data folder,
        where the platform has one to look in (`data`)."""
        self.be("Admin", admin=True)
        self.at("Reset device")
        if data is None:
            self.do.leave_out("reset_device's look at what is stored", self.c.cannot["stored"])
        nvs, files = (data / "nvs.txt", data / "files") if data else (None, None)

        def kept() -> tuple[set[str], list[str]]:
            if data is None:
                return set(), []
            lines = nvs.read_text(encoding="utf-8").splitlines() if nvs.is_file() else []
            return ({line.split("\t")[1] for line in lines if line.count("\t") >= 2},
                    sorted(p.name for p in files.iterdir()) if files.is_dir() else [])

        quieter = ("set volume 30",) if self.c.can("sound") else ()
        for line in ("unlock 0000", "set sound off", *quieter, "set brightness 80"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        if not re.search(r"\bann\b", self.c.ask("profiles"), re.I):
            self.fail(f"there is no player Ann to erase, so this proves nothing: {self.c.reply!r}")
        self.c.ask("lock")
        keys, held = kept()
        theirs = {k for k in keys if re.match(r"p[1-4]_", k)}
        if data and (not theirs or not held):
            self.fail(f"nothing of a player's is stored, so this proves nothing: {sorted(keys)[:20]}, {held}")
        self.home()
        self.choose("gear", True)
        if not self.wait_screen("Settings"):
            return
        for _ in range(sum(n == "tab" for n in self.names())):
            if self.find("Reset device") >= 0:
                break
            self.c.press("tab")
        self.go("Reset device")
        before = [b["b"] for b in self.boxes]
        self.choose("Reset device")
        if self.find("Tap to ERASE") < 0:
            self.fail(f"one press does not ask for a second ({self.names()})")
            return
        # Settings repaints the one button. The selector has to stay on it, with
        # every other control still there: moving off it to come back disarms it.
        if self.s["sel"] != self.find("Tap to ERASE") or [b["b"] for b in self.boxes] != before:
            self.fail(f"the press lost the selector's place or its other controls "
                      f"(on {self.s['sel']}, {self.names()})")
        if kept() != (keys, held):
            self.fail("one press has already erased something")
        self.go("Tap to ERASE")
        self.c.press("ok")
        if not self.pin_pad():
            self.fail(f"Tap to ERASE asks for no PIN ({self.names()[:12]})")
            return
        self.pin("1111")
        if not self.pin_pad() or kept() != (keys, held):
            self.fail("a wrong PIN on Tap to ERASE erased something, or put the pad away")
            return
        for d in "0000":
            self.choose(d)
        self.c.restarts(lambda: self.choose("OK"))
        self.admin = False
        self.guest_told = False
        if not self.wait_screen("Setup", limit=START_WAIT):
            return                       # a console with nobody on it is asked how it is to be set up
        self.check("Setup, after Reset device")
        now, left = kept()
        if left:
            self.fail(f"files are left: {left}")
        if theirs & now:
            self.fail(f"a player's settings are left: {sorted(theirs & now)}")
        if 'value="on"' not in self.c.ask("get sound"):
            self.fail(f"the sound is still off: {self.c.reply!r}")
        self.levels("a new console again")
        self.c.ask("unlock 0000")
        if not self.c.ask("profiles").startswith("ok") or re.search(r"\bann\b", self.c.reply, re.I):
            self.fail(f"the player is still there, or the PIN is not a new console's: {self.c.reply!r}")
        self.c.ask("lock")
        if data:
            print(f"  {len(keys)} settings and {len(held)} files before, {len(now)} and {len(left)} after", flush=True)

    @part(covers="cable players app:settings", needs="cable")
    def console_players(self):
        """A bench sets a console up from the cable: a player is added, given
        a game or not, renamed and removed, and a setting is kept. What it
        did is read back, never taken from the answer to doing it. Ann is
        left there, for the parts after this one."""
        self.at("Players from the cable")
        self.c.ask("unlock 0000")
        for name in ("Ann", "Zed"):       # a name that is there already is no error
            self.cable_does(f'profile-add "{name}"', "profiles", f'="{name}"')
        slot = re.search(r' p(\d)="Zed"', self.c.ask("profiles"))
        if not slot:
            self.fail(f"the player added has no slot: {self.c.reply!r}")
        else:
            at = slot.group(1)
            hidden = r'hidden="([^"]*,)?math[,"]'
            self.cable_does(f"game {at} math off", f"games {at}", hidden)
            self.cable_does(f"game {at} math on", f"games {at}", hidden, there=False)
            self.cable_does(f'profile-rename {at} "Zoe"', "profiles", '="Zoe"')
            self.cable_does(f"profile-remove {at}", "profiles", '="Zoe"', there=False)
        was = re.search(r'value="(\d+)"', self.c.ask("get brightness"))
        self.cable_does("set brightness 80", "get brightness", 'value="80"')
        if was:
            self.cable_does(f"set brightness {was.group(1)}", "get brightness", was.group(0))
        self.c.ask("lock")

    def cable_does(self, line: str, read: str, want: str, there: bool = True):
        """`line` is taken, and then `read` answers with `want` in it, or
        without it."""
        if not self.c.ask(line).startswith("ok"):
            self.fail(f"the console refused {line!r}: {self.c.reply!r}")
        elif not self.c.ask(read).startswith("ok") or bool(re.search(want, self.c.reply)) != there:
            self.fail(f"after {line!r}, {read!r} says {self.c.reply!r}")

    @part(covers="cable players", needs="cable")
    def console_gates(self, players: tuple[str, ...]):
        """The cable's console, as PRIVACY.md and README describe it: reads of
        the device are open and name nobody; every change, and every read of
        a player, needs the PIN; it refuses what the screens refuse; three
        wrong PINs and even the right one waits."""
        self.at("The cable console")
        self.c.ask("lock")
        for line in ("identify", "get"):
            reply = self.c.ask(line)
            if not reply.startswith("ok"):
                self.fail(f"{line} answered {reply!r}")
            for value in re.findall(r'\w+="([^"]*)"', reply):
                for name in players:
                    if re.search(rf"\b{re.escape(name)}\b", value):
                        self.fail(f"{line} names the player {name!r} without the PIN")
        for line in ("set sound off", "profiles", 'profile-add "Zed"', "profile-remove 1",
                     'profile-rename 1 "Zed"', "games 1", "game all math off", "look 1",
                     "level math", "level math 3", "wifi clear", 'notice "hello"', "lights off"):
            reply = self.c.ask(line)
            if not reply.startswith("err locked"):
                self.fail(f"{line.split()[0]} answered {reply!r} without the PIN")
        if not self.c.ask("unlock 0000").startswith("ok"):
            self.fail(f"unlock with the PIN answered {self.c.reply!r}")
        admin = re.search(r'admin="(\d)"', self.c.ask("profiles"))
        if not admin:
            self.fail(f"profiles names no administrator: {self.c.reply!r}")
        elif not self.c.ask(f"profile-remove {admin.group(1)}").startswith("err refused"):
            self.fail(f"the administrator's profile could be removed: {self.c.reply!r}")
        self.c.ask("set beacon off")
        if self.c.ask("set nearby on").startswith("ok"):
            self.fail("Nearby was switched on with the beacon off")
        self.c.ask("lock")
        for _ in range(3):
            if not self.c.ask("unlock 1111").startswith("err pin"):
                self.fail(f"a wrong PIN answered {self.c.reply!r}")
        if not self.c.ask("unlock 0000").startswith("err lockout"):
            self.fail(f"after three wrong PINs the right one answered {self.c.reply!r}")

    @part(covers="storage players", needs="stored")
    def guest_kept_nothing(self, data: Path, player_too: bool):
        """README and PRIVACY.md: Guest stores nothing at all. Read once the
        program has stopped: no setting of Guest's slot and no file of
        Guest's, beside the files the players' visits did write where a
        section had a player's visit that writes one (`player_too`)."""
        self.where = "Guest stores nothing"
        guest = f"p{GUEST_SLOT}"
        nvs = data / "nvs.txt"
        keys = [line.split("\t")[1] for line in nvs.read_text(encoding="utf-8").splitlines()
                if line.count("\t") >= 2] if nvs.is_file() else []
        files = [p.name for p in (data / "files").iterdir()] if (data / "files").is_dir() else []
        for key in keys:
            if key.startswith(guest + "_"):
                self.fail(f"Guest's slot has a stored setting: {key}")
        for name in files:
            if name.startswith(guest + "-"):
                self.fail(f"Guest has a file: files/{name}")
        players = [n for n in files if re.match(r"p[0-4]-", n)]
        if player_too and not players:
            self.fail("no player's visit wrote a file either, so this proves nothing: "
                      f"files/ holds {sorted(files)[:10]}")
        print(f"  {len(keys)} settings and {len(files)} files kept; "
              f"{len(players)} of the players', none of Guest's", flush=True)

    @part(covers="players storage", needs="keys controls cable restart")
    def after_restart(self):
        """README: boot never leaves the administrator active. The walk ended
        as the administrator; the console comes back as Guest, with no gear,
        and the console says so too."""
        self.at("After a restart")
        self.admin = False
        self.guest_told = False
        if not self.wait_screen("Profiles", "Launcher", limit=START_WAIT):
            return
        if self.s["screen"] == "Profiles":
            if self.find("Done") >= 0:
                self.fail("Done, the administrator's alone, is there for Guest")
            self.home()
        if self.wait_screen("Launcher"):
            self.check("Launcher after a restart", self.launcher_header)
        reply = self.c.ask("unlock 0000") and self.c.ask("profiles")
        if 'active="guest"' not in reply:
            self.fail(f"after a restart the console is not Guest's: {reply!r}")
        self.c.ask("lock")


# Board::GUEST_INDEX: the slot Guest's writes would be kept under.
GUEST_SLOT = 5


WORD_SEARCH = Path(__file__).resolve().parent.parent / "src" / "games" / "WordSearchCourse.h"


class PlayTooLong(Exception):
    """A play that did not come to an end, or whose console went idle in it."""


class WordSearchPlay:
    """Word Search played off its own screen: every cell is a control named by
    its letter, so the grid is read back and the game's words looked for in
    it. A word found is known by its pictures: one in each of its own boxes,
    all of them the same, and nothing else of the grid touched."""

    WAYS = ("Word list", "No list", "2 players")

    # A play's minute, and as many of the program's turns and photographs as
    # a minute has turns: a slow machine makes fewer of them in the time.
    LIMIT = 60.0

    def __init__(self, walk: "Walk", way: str):
        self.walk, self.way = walk, way
        self.began, self.steps, self.turns = time.monotonic(), 0, walk.c.turns
        self.found: set = set()              # the words marked in the grid that is up
        body = re.search(r"WORDS\[[^\]]*\]\s*=\s*\{(.*?)\};", WORD_SEARCH.read_text(encoding="utf-8"), re.S)
        self.words = sorted(re.findall(r'"([A-Z]{3,})"', body.group(1)) if body else [], key=len, reverse=True)
        if not self.words:
            walk.fail("no words read from WordSearchCourse.h")

    def step(self, doing: str):
        """Before every press and photograph: still a play that gets somewhere?"""
        self.steps += 1
        spent, turns = time.monotonic() - self.began, self.walk.c.turns - self.turns + self.steps
        if self.walk.s["screen"] in IDLE_VIEWS:
            raise PlayTooLong(f"the console went idle ({self.walk.s['screen']}) {spent:.0f} s into the play, {doing}")
        if spent > self.LIMIT * self.walk.c.patience and turns > self.LIMIT / FRAME:
            raise PlayTooLong(f"not over after {spent:.0f} s and {turns} turns, {doing}")

    def press(self, box: list):
        self.step(f"about to press {box}")
        if self.way == "keys":
            self.walk.choose(box)
        else:
            # Its middle, over the whole television's screen.
            w, h = self.walk.c.size
            self.walk.c.touch((box[0] + box[2]) / 2 / w, (box[1] + box[3]) / 2 / h)

    def control(self, name: str) -> list | None:
        return next((b["b"] for b in self.walk.boxes if not b["h"] and b["n"] == name), None)

    def cells(self) -> dict:
        """{(row, column): (letter, box)}"""
        found = [b for b in self.walk.boxes if not b["h"] and re.fullmatch("[A-Z]", b["n"])]
        ys = sorted({b["b"][1] for b in found})
        xs = sorted({b["b"][0] for b in found})
        return {(ys.index(b["b"][1]), xs.index(b["b"][0])): (b["n"], b["b"]) for b in found}

    def ends(self, cells: dict):
        """Every word of the game's in the grid: (word, its boxes), longest first."""
        for word in self.words:
            for (r, c) in cells:
                for dr in (-1, 0, 1):
                    for dc in (-1, 0, 1):
                        line = [(r + dr * k, c + dc * k) for k in range(len(word))]
                        if (dr or dc) and all(at in cells and cells[at][0] == ch for at, ch in zip(line, word)):
                            yield word, [cells[at][1] for at in line]

    def open(self, how: str) -> bool:
        """The question the game opens on, answered with `how`."""
        walk = self.walk
        self.found.clear()
        for _ in range(3):
            # Every way is a stop whichever was played last. The card with that
            # one's frame was none, so no key could choose the way again; each
            # way is asked for after another, and by touch after the last by keys.
            missing = [way for way in self.WAYS if not self.control(way)]
            if 0 < len(missing) < len(self.WAYS):
                walk.fail(f"asked how to play, {missing} cannot be chosen (has {walk.names()})")
            if self.control(how):
                self.press(self.control(how))
                if walk.wait(lambda: len(self.cells()) > 8):
                    return True
                walk.fail(f"{how!r} deals no grid (has {walk.names()})")
                return False
            if self.control("New game"):
                self.press(self.control("New game"))
                walk.wait(lambda: self.control(how))
                continue
            walk.c.press("back")
            if not walk.wait(lambda: walk.s["screen"] == "Launcher"):
                break
            tile = next((b for n, b in walk.tiles() if n.startswith("Word Search")), None)
            if tile is None:
                break
            walk.choose(tile)
            walk.wait(lambda: self.control(how) or self.control("New game"), 6.0)
        walk.fail(f"never asked how to play (on {walk.s['screen']!r}: {walk.names()})")
        return False

    def photograph(self, boxes: list) -> tuple[list, list]:
        """The grid as it is on the glass: the insides of `boxes`, each as its
        rows of pixels, and the whole picture. The outer edge of a box is the
        selector's, so it is left out."""
        walk = self.walk
        self.step("about to photograph the grid")
        shot = walk.c.glass()
        return [self.inside(shot, box) for box in boxes], shot

    def inside(self, shot, box: list) -> list[bytes]:
        w, h, rows = shot
        scale = min(w // self.walk.c.size[0], h // self.walk.c.size[1])
        left, top = ((at - size * scale) // 2 for at, size in zip((w, h), self.walk.c.size))
        edge = max(4, (box[2] - box[0]) // 7)
        x, y = (left + (box[0] + edge) * scale), (top + (box[1] + edge) * scale)
        wide, high = ((box[2] - box[0] - 2 * edge) * scale), ((box[3] - box[1] - 2 * edge) * scale)
        return [rows[y + k][3 * x:3 * (x + wide)] for k in range(high)]

    def film(self, box: list, boxes: list):
        """Press `box`, photographing the glass from before the press until
        `boxes` all show one picture: that photograph, or None if they never
        do. Pictures stay up for 2.4 seconds, and on a slow machine a press
        alone takes longer to settle, so looking afterwards finds them gone.
        None is not said by the clock alone either: the glass has to have been
        seen eight times since the press.

        It is the camera that stops, never the reader waiting for a moment
        with no photograph left: a runner that takes them faster than it reads
        them has none, and one word that was not there kept the play here,
        pressing nothing, until the console went to sleep."""
        console, over, pressed, frames = self.walk.c, threading.Event(), threading.Event(), queue.Queue()

        def run():
            since, end = 0, 0.0
            while not over.is_set() and (since < 8 or time.monotonic() < end):
                if pressed.is_set():
                    end = end or time.monotonic() + 3.0
                    since += 1
                path = console.snap_again()
                if path is None:
                    break
                frames.put(path)
                time.sleep(0.05)             # twenty a second at most; pictures stay for 2.4
            frames.put(None)
        camera = threading.Thread(target=run, daemon=True)
        found = None
        if self.way == "keys":
            self.walk.go(box)                # the way there is not worth a photograph
        try:
            camera.start()
            self.press(box)
            pressed.set()
            while found is None and (path := frames.get()) is not None:
                shot = picture(path)
                path.unlink()
                insides = [self.inside(shot, at) for at in boxes]
                # Letters differ, and a picture is more than one colour: a dark screen is not.
                if all(one == insides[0] for one in insides) and len(set(b"".join(insides[0]))) > 3:
                    found = shot
        finally:
            over.set()
            camera.join(ANSWER_WAIT + 1)
            while not frames.empty():
                left = frames.get()
                if left is not None:
                    left.unlink(missing_ok=True)
        return found

    @staticmethod
    def ground(inside: list[bytes]) -> bytes:
        """The colour most of a box is."""
        dots = [row[i:i + 3] for row in inside for i in range(0, len(row), 3)]
        return max(set(dots), key=dots.count)

    def find(self, check: bool, onward: bool = False) -> bool:
        """Mark one word by its two ends, and Check where there is one; true
        when its picture came out in each of its own boxes, over nothing else
        of the grid, and the letters came back. With `onward` they are sent
        away by a press on another letter, which has to be held by it."""
        walk = self.walk
        if not walk.wait(lambda: len(self.cells()) > 8):
            walk.fail(f"no grid to find a word in (on {walk.s['screen']!r}, with {walk.names()})")
            return False
        cells = self.cells()
        others = [box for _, box in cells.values()]
        for word, boxes in self.ends(cells):
            if len(set(word)) < 2 or (word, str(boxes)) in self.found:
                continue
            plain, _ = self.photograph(boxes)
            self.press(boxes[0])
            if check:
                self.press(boxes[-1])
                if not self.control("Check"):
                    break                    # the puzzle ended under a line of ours
            pictures = self.film(self.control("Check") if check else boxes[-1], boxes)
            if pictures is None:             # not one of this grid's
                if not check:
                    # The game holds the line for a longer one, and the next
                    # word's first letter would move its end wherever the two
                    # are in line. Its end pressed again lets go of it; Check
                    # has done so where there is one.
                    self.press(boxes[-1])
                continue
            self.found.add((word, str(boxes)))
            out: list = []
            # The pictures end by themselves. A press on another letter ends them
            # sooner and holds it, and holds it as well if it comes too late.
            held = next(box for box in others if box not in boxes) if onward else None
            if held:
                self.press(held)

            # 6 seconds, and on a slow machine as many looks at the glass as that is.
            end, looks, back = time.monotonic() + 6.0, 0, False
            while not back and (looks < 25 or time.monotonic() < end):
                out[:] = self.photograph(boxes)
                looks, back = looks + 1, not any(box == out[0][0] for box in out[0][1:])
            walk.c.settle()
            if not back:
                walk.fail(f"the pictures of {word} do not go away")
                return False
            colours = {self.ground(box) for box in out[0]}
            if len(colours) != 1 or colours == {self.ground(plain[0])}:
                walk.fail(f"{word}'s boxes do not come back as letters of a found word: {colours}")
            if self.control("Next") or self.control("Play again"):
                return True                  # that was the last of them
            if held and self.ground(self.inside(out[1], held)) == self.ground(self.inside(pictures, held)):
                walk.fail(f"{word}: the press that sent its pictures away did not mark the letter at {held}")
                return False
            for box in others:
                if box == held:
                    continue
                same = self.inside(pictures, box) == self.inside(out[1], box)
                if same == (box in boxes):
                    walk.fail(f"{word}: the box at {box} " + ("shows no picture" if same else "is not the word's, and is painted over"))
                    return False
            walk.checked += 1
            return True
        walk.fail("no word in the grid could be marked: " +
                  " ".join(cells[at][0] for at in sorted(cells)))
        return False


    def waiting(self) -> int:
        """With no list: how many lines wait for a word in the panel -- rows of
        the glass, over Check, that are one colour for a word's width, not the
        ground's, and end there: the rule over the words is longer."""
        walk, check = self.walk, self.control("Check")
        _, (w, h, rows) = self.photograph([])
        scale = min(w // walk.c.size[0], h // walk.c.size[1])
        left, top = ((at - size * scale) // 2 for at, size in zip((w, h), walk.c.size))
        unit = (check[2] - check[0]) / 70 * scale              # one of the canvas's pixels
        x, foot = left + check[0] * scale, top + check[1] * scale
        ys = range(int(foot - 107 * unit), int(foot - 2 * unit))
        strips = [rows[y][3 * int(x + 4 * unit):3 * int(x + 48 * unit)] for y in ys]
        beyond = [rows[y][3 * int(x + 58 * unit):3 * int(x + 58 * unit) + 3] for y in ys]
        ground = max(set(strips), key=strips.count)

        def near(one: bytes, other: bytes) -> bool:
            # A shade apart is the same colour: Android's own picture rounds
            # the pixels of one line differently.
            return all(abs(a - b) <= 4 for a, b in zip(one, other))
        lines = [near(s, s[:3] * (len(s) // 3)) and not near(s, ground) and near(b, ground[:3])
                 for s, b in zip(strips, beyond)]
        return sum(now and not before for now, before in zip(lines, [False] + lines))


def word_search(walk: "Walk", way: str):
    """Each of the three ways to play, a word at least in each."""
    try:
        word_search_ways(walk, WordSearchPlay(walk, way))
    except PlayTooLong as why:
        walk.fail(str(why))


def word_search_ways(walk: "Walk", game: WordSearchPlay):
    if game.open("Word list"):
        game.find(check=False)
        game.find(check=False, onward=True)
    dealt = game.open("No list")
    hides = game.waiting() if dealt else 0
    wants = re.search(r"LEVELS\[\] = \{\s*\{[^,]*, *\d+, *\d+, *(\d+)", WORD_SEARCH.read_text(encoding="utf-8"))
    if dealt and (wants is None or hides != int(wants.group(1))):
        walk.c.shot(f"Word Search by {game.way}, the empty lines miscounted", walk.shots)
        walk.fail(f"level 1 with no list shows {hides} empty lines, not one for each hidden word")
    if dealt and game.find(check=True):
        # A word of the game's that nobody hid here fills no line, so on to the next.
        # The word is written a frame or more after its pictures: wait for that.
        def filled() -> bool:
            return not game.control("Check") or walk.wait(lambda: game.waiting() < hides, 5)
        while not filled() and game.find(check=True):
            pass
        left = game.waiting() if game.control("Check") else hides - 1
        if left != hides - 1:
            walk.fail(f"a hidden word found leaves {left} of {hides} lines empty")
        if game.control("Done"):
            game.press(game.control("Done"))
        if not walk.wait(lambda: game.control("Next")):
            walk.fail(f"Done does not end a puzzle with no list (has {walk.names()})")
        else:
            game.press(game.control("Next"))
            if not walk.wait(lambda: game.control("Done") and game.cells()):
                walk.fail("Next deals no new grid")
    if game.open("2 players"):
        game.find(check=True)


@plays("wordsearch", "keys")
@part(covers="game:wordsearch", needs="keys controls picture")
def word_search_by_keys(walk: "Walk"):
    word_search(walk, "keys")


@plays("wordsearch", "touch")
@part(covers="game:wordsearch", needs="touch controls picture")
def word_search_by_touch(walk: "Walk"):
    word_search(walk, "touch")


class TracingPlay:
    """Trace, Cursive or Likho played off its own screen. The dot to aim at is a stop
    of its own, a small square with no name; the copy of the letter is the one
    large control with none, and a press on it asks which hand again."""

    CARDS = ("Left hand", "Right hand", "Both sides")
    BUTTONS = ("ABC", "abc", "Words", "Prev", "Again", "Next")
    DOTS = 90                    # more than any letter has; a whole letter is under thirty

    def __init__(self, walk: "Walk", way: str):
        self.walk, self.way = walk, way

    def press(self, box: list):
        if self.way == "keys":
            self.walk.choose(box)
        else:
            w, h = self.walk.c.size
            self.walk.c.touch((box[0] + box[2]) / 2 / w, (box[1] + box[3]) / 2 / h)

    def named(self, name: str) -> list | None:
        return next((b["b"] for b in self.walk.boxes if not b["h"] and b["n"] == name), None)

    def nameless(self) -> list[list]:
        return [b["b"] for b in self.walk.boxes if not b["h"] and not b["n"]]

    def share(self, box: list) -> float:
        """How much of the screen a control takes. By size and not by shape: a
        wide television stretches the game sideways, and the copy with it."""
        w, h = self.walk.c.size
        return (box[2] - box[0] + 1) * (box[3] - box[1] + 1) / (w * h)

    def dot(self) -> list | None:
        """The dot to aim at, a stop of a fifth of a hundredth of the screen;
        the smallest button is seven times that."""
        return next((b for b in self.nameless() if self.share(b) < 0.007), None)

    def copy(self) -> list | None:
        return next((b for b in self.nameless() if self.share(b) > 0.05), None)

    def asked(self) -> bool:
        return all(self.named(n) for n in self.CARDS)

    def answer(self, card: str) -> bool:
        """Ask again if the question is not up, then say `card`."""
        walk = self.walk
        if not self.asked():
            # With both sides there is no copy: the button of two hands, which is
            # the lowest with no name (Likho's tabs are pictures and have none either).
            again = self.copy() or max((b for b in self.nameless() if b != self.dot()), key=lambda b: b[3], default=None)
            if again is None:
                walk.fail(f"nothing to press that asks which hand (has {walk.names(False)}, {self.nameless()})")
                return False
            walk.c.settle(0.6)       # the copy sleeps for half a second after a stroke, as the buttons do
            self.press(again)
            if not walk.wait(self.asked):
                walk.fail(f"a press on the copy does not ask which hand (has {walk.names(False)})")
                return False
        self.press(self.named(card))
        if not walk.wait(lambda: self.named("Next") and not self.asked()):
            walk.fail(f"{card!r} does not bring the letter up (has {walk.names(False)})")
            return False
        return True

    def sides(self, hand: str):
        """Every button on the hand's side of the letter, the copy on the other."""
        walk, copy = self.walk, self.copy()
        if copy is None:
            walk.fail(f"{hand}: no copy of the letter ({self.nameless()})")
            return
        middle = lambda b: (b[0] + b[2]) / 2
        sign = 1 if hand == "Right hand" else -1
        half = walk.c.size[0] / 2
        if (middle(copy) - half) * sign > 0:
            walk.fail(f"{hand}: the copy of the letter is on the hand's own side")
        wrong = [n for n in self.BUTTONS if self.named(n) and (middle(self.named(n)) - half) * sign < 0]
        if wrong:
            walk.fail(f"{hand}: {wrong} are not on the hand's side")

    def trace(self, dots: int) -> int:
        """Press the dot to aim at, `dots` times or until the letter is done."""
        done = 0
        while done < dots:
            at = self.dot()
            if at is None:               # finished, or being painted
                self.walk.wait(lambda: self.dot() is not None, 1.0)
                at = self.dot()
                if at is None:
                    return done
            self.press(at)
            if not self.walk.wait(lambda: self.dot() != at, 3.0):
                self.walk.fail(f"dot {done + 1} at {at} was pressed and is still the one to aim at "
                                 f"(the selector on {self.walk.s['sel']} of {self.walk.names()})")
                return done
            done += 1
        return done


TRACED: set = set()              # which games were traced to the end, and how


def tracing(walk: "Walk", way: str):
    """Both hands' screens, then a letter: a few dots, and to its end the first
    time in a run. The next letter must come from Next afterwards, and what was
    traced must still be there when only the hand is changed."""
    game, title = TracingPlay(walk, way), walk.s["screen"]
    if not game.answer("Left hand"):
        return
    game.sides("Left hand")
    if game.dot() is None:       # a letter finished on an earlier visit
        game.press(game.named("Again"))
        walk.wait(lambda: game.dot() is not None)
    if walk.where.endswith(f"by {way}") and (title, way) not in TRACED:
        TRACED.add((title, way))
        walk.c.shot(f"{title}, a left hand, by {way}", walk.shots)
        # A slow machine holds OK for longer, and a small letter may be done by then.
        if game.trace(3) == 3 and game.dot() is not None:
            at = game.dot()
            if not game.answer("Right hand"):
                return
            game.sides("Right hand")
            if game.dot() is None or abs(game.dot()[1] - at[1]) > 2 * (at[2] - at[0]):
                walk.fail(f"changing the hand lost the place: aiming at {at}, then at {game.dot()}")
            walk.c.shot(f"{title}, a right hand, by {way}", walk.shots)
        traced = 3 + game.trace(game.DOTS)
        if game.dot() is not None:
            walk.fail(f"{traced} dots pressed and the letter is not finished")
        walk.c.shot(f"{title}, a letter done, by {way}", walk.shots)
        walk.c.settle(0.6)       # the buttons sleep for half a second after the last stroke
        if game.named("Next") is None:
            walk.fail(f"no Next after a letter (has {walk.names(False)})")
            return
        game.press(game.named("Next"))
        if not walk.wait(lambda: game.dot() is not None):
            walk.fail("Next does not bring the next letter")
        print(f"   {title} by {way}: {traced} dots traced", flush=True)
        walk.checked += 1
    if game.answer("Right hand"):
        game.sides("Right hand")
        game.trace(2)


@plays("trace", "keys")
@part(covers="game:trace", needs="keys controls")
def trace_by_keys(walk: "Walk"):
    tracing(walk, "keys")


@plays("trace", "touch")
@part(covers="game:trace", needs="touch controls")
def trace_by_touch(walk: "Walk"):
    tracing(walk, "touch")


@plays("cursive", "keys")
@part(covers="game:cursive", needs="keys controls")
def cursive_by_keys(walk: "Walk"):
    tracing(walk, "keys")


@plays("cursive", "touch")
@part(covers="game:cursive", needs="touch controls")
def cursive_by_touch(walk: "Walk"):
    tracing(walk, "touch")


def barakhadi(walk: "Walk", way: str):
    """Likho's third part: its tab shows the letters to pick from, the first of
    them opens its row, a sign of it is written and Next brings the second; the
    tab leads back to the letters. Its tabs are pictures: buttons with no name,
    each wider than a letter's box."""
    game = TracingPlay(walk, way)

    def tabs() -> list[list]:
        side = [b for b in game.nameless() if 0.01 < game.share(b) < 0.05]
        widest = max((b[2] - b[0] for b in side), default=0)
        return sorted((b for b in side if b[2] - b[0] > 0.8 * widest), key=lambda b: b[1])[:4]

    def letters() -> list[list]:
        wide = min((b[2] - b[0] for b in tabs()), default=0)
        boxes = [b for b in game.nameless() if game.share(b) > 0.007 and b[2] - b[0] < 0.8 * wide]
        return sorted(boxes, key=lambda b: (b[1], b[0]))

    walk.c.settle(0.6)           # the buttons sleep for half a second after a stroke
    if len(tabs()) != 4:
        walk.fail(f"Likho has {len(tabs())} tabs, not 4 ({game.nameless()})")
        return
    game.press(tabs()[2])
    if not walk.wait(lambda: len(letters()) == 37):
        walk.fail(f"the barakhadi's tab shows {len(letters())} letters, not 37")
        return
    walk.c.shot(f"Likho, the letters of the barakhadi, by {way}", walk.shots)
    game.press(letters()[0])
    if not walk.wait(lambda: game.named("Next") and game.dot() is not None):
        walk.fail(f"a letter of the barakhadi does not open its row (has {walk.names(False)})")
        return
    if game.trace(game.DOTS) == 0 or game.dot() is not None:
        walk.fail("the first sign of the row is not written")
    walk.c.settle(0.6)
    game.press(game.named("Next"))
    if not walk.wait(lambda: game.dot() is not None):
        walk.fail("Next does not bring the second sign of the row")
    walk.c.shot(f"Likho, the second sign of a row, by {way}", walk.shots)
    walk.c.settle(0.6)
    game.press(tabs()[2])
    if not walk.wait(lambda: len(letters()) == 37):
        walk.fail("the tab does not lead back from a row to the letters")
        return
    game.press(tabs()[0])        # the next play begins on a letter
    if not walk.wait(lambda: game.named("Next") is not None):
        walk.fail("the first tab does not lead from the barakhadi to a letter")
    walk.checked += 1


@plays("likho", "keys")
@part(covers="game:likho", needs="keys controls")
def likho_by_keys(walk: "Walk"):
    tracing(walk, "keys")
    barakhadi(walk, "keys")


@plays("likho", "touch")
@part(covers="game:likho", needs="touch controls")
def likho_by_touch(walk: "Walk"):
    tracing(walk, "touch")
    barakhadi(walk, "touch")


@part(covers="game:trace game:cursive storage", needs="keys controls")
def check_hand_is_kept(walk: "Walk", who: str):
    """Trace and Cursive have one answer between them: a player who gave it in
    Trace is not asked in Cursive and finds the buttons on that side; Guest,
    who keeps nothing, is asked in each (issue 388)."""
    walk.at(f"Which hand, as {who}")
    game = TracingPlay(walk, "keys")

    def opens(title: str) -> bool:
        walk.where = f"which hand in {title}, as {who}"
        for _, tiles in walk.pages():
            # Trace's icon is an A, and that is its tile's first word.
            box = next((b for n, b in tiles if n == title or (title, n) == ("Trace", "A")), None)
            if box is not None and walk.choose(box):
                if walk.wait(lambda: walk.s["screen"] == title and (game.asked() or game.named("Next")), 6):
                    walk.c.settle(0.4)
                    return True
                break
        walk.fail(f"{title} does not open (on {walk.s['screen']!r}: {walk.names()})")
        return False

    # Trace may be the game kept from before, so what it opens with proves
    # nothing; opening the other one begins it.
    if not opens("Trace") or not game.answer("Left hand"):
        return
    walk.home()
    for title, said, after in (("Cursive", "Left hand", "Right hand"), ("Trace", "Right hand", "")):
        if not opens(title):
            return
        if who == "Guest":
            if not game.asked():
                walk.fail("Guest is not asked again, though Guest keeps nothing")
        elif game.asked():
            walk.fail(f"{who} said {said!r} in the other game and is asked again")
        else:
            game.sides(said)
        if after and not game.answer(after):
            return
        walk.home()
    walk.checked += 1


# ------------------------------------------------------------------- Mix Bag
def mixbag_ended(walk: "Walk") -> bool:
    """The chart: three buttons, Home last, where a question has four. The
    other two are two lines each on a narrow console, and named by one."""
    body = [b["n"] for b in walk.boxes if not b["h"]]
    return len(body) == 3 and body[-1] == "Home"


def mixbag_play(walk: "Walk", press, what: str):
    """One game to its end, always the first answer: the answers are shuffled,
    so five are wrong long before the presses run out."""
    ended = lambda: mixbag_ended(walk)
    for _ in range(160):
        if ended():
            break
        body = [b for b in walk.boxes if not b["h"]]
        if not body:
            walk.fail(f"{what}: nothing to press (has {walk.names()})")
            return False
        press(body[0]["b"])
        if walk.s["screen"] != "Mix Bag":
            walk.fail(f"{what}: it left for {walk.s['screen']!r}")
            return False
    if not walk.wait(ended, 5.0):
        walk.fail(f"{what}: 160 presses did not end it (has {walk.names()})")
        return False
    walk.check(f"Mix Bag, {what}, the chart")
    return True


@plays("mixbag", "keys")
@part(covers="game:mixbag", needs="keys controls")
def mixbag_by_keys(walk: "Walk"):
    """Practice to its fifth wrong answer, then the last thirty days and back."""
    if not mixbag_play(walk, walk.choose, "Practice by keys"):
        return
    if walk.choose("Over time"):
        walk.check("Mix Bag, over time")
        for arrow in (">", "<"):
            walk.choose(arrow)
        walk.choose("Results")
    if "Over time" not in walk.names(False):
        walk.fail(f"Results does not lead back to the chart (has {walk.names()})")


@plays("mixbag", "touch")
@part(covers="game:mixbag", needs="touch controls")
def mixbag_by_touch(walk: "Walk"):
    """From the chart Home, in again by the tile, and Timed to its end."""
    across, down = walk.c.size

    def tap(box):
        x0, y0, x1, y1 = box
        walk.c.touch((x0 + x1) / 2 / across, (y0 + y1) / 2 / down)

    home = walk.find("Home")
    if home < 0:
        walk.fail(f"no Home under the chart (has {walk.names()})")
        return
    tap(walk.boxes[home]["b"])
    if not walk.wait_screen("Launcher"):
        return
    tile = next((b["b"] for b in walk.boxes if b["n"].startswith("Mix Bag")), None)
    if tile is None:
        walk.fail("its tile is not on the page Home came back to")
        return
    tap(tile)
    if not walk.wait_screen("Mix Bag"):
        return
    # The splash, then the two modes: the second is Timed.
    if not walk.wait(lambda: sum(not b["h"] for b in walk.boxes) == 2):
        walk.fail(f"it does not open on the two modes (has {walk.names()})")
        return
    tap([b for b in walk.boxes if not b["h"]][1]["b"])
    mixbag_play(walk, tap, "Timed by touch")


@part(covers="game:mixbag selector", needs="keys controls panels")
def mixbag_upright(walk: "Walk"):
    """Both modes chosen with the arrows and OK on the small console held
    upright, where a mode is larger than a quarter of the panel: drawn as a
    card there, the selector passed over it and nothing could be pressed."""
    walk.at("Mix Bag, held upright")
    if walk.s["screen"] != "Profiles":
        walk.fail(f"the setup before it did not end at the players (on {walk.s['screen']!r})")
        return
    walk.home()
    for i, mode in enumerate(("Practice", "Timed")):
        tile = next((box for _, tiles in walk.pages() for name, box in tiles if name.startswith("Mix Bag")), None)
        if tile is None:
            walk.fail("its tile is on no page of the launcher")
            return
        if not walk.choose(tile) or not walk.wait_screen("Mix Bag"):
            return
        # The splash first, which has nothing to choose.
        if not walk.wait(lambda: sum(not b["h"] for b in walk.boxes) == 2):
            walk.fail(f"the selector cannot reach the two modes (has {walk.names()})")
        elif walk.choose([b for b in walk.boxes if not b["h"]][i]["b"]):
            mixbag_play(walk, walk.choose, f"{mode} held upright")
        walk.home()


class BodySystemsPlay:
    """Body Systems played off its own screen, three questions at each level it
    is asked for. A wrong tap is only marked and the question goes on, so any
    question ends by trying its answers; Next says that it has."""

    LIMIT = 90.0

    def __init__(self, walk: "Walk", way: str):
        self.walk, self.way = walk, way
        self.began, self.presses = time.monotonic(), 0

    def control(self, name: str) -> list | None:
        return next((b["b"] for b in self.walk.boxes if not b["h"] and b["n"] == name), None)

    def press(self, box: list):
        self.presses += 1
        if self.walk.s["screen"] in IDLE_VIEWS:
            raise PlayTooLong(f"the console went idle ({self.walk.s['screen']}) in the play")
        if time.monotonic() - self.began > self.LIMIT and self.presses > 400:
            raise PlayTooLong(f"not over after {self.presses} presses")
        self.walk.press_box(self.way, box)

    def open(self, level: int) -> bool:
        """The game from its tile, at `level`, at the card the level opens with."""
        walk = self.walk
        for _ in range(3):
            if walk.s["screen"] == "Launcher":
                break
            walk.c.press("back")
            walk.wait(lambda: walk.s["screen"] == "Launcher", 3.0)
        for line in ("unlock 0000", f"level bodysystems {level}", "lock"):
            answer = walk.c.ask(line)
            if not answer.startswith("ok"):
                walk.fail(f"{line.split()[0]} answers {answer!r}")
        tile = next((b for n, b in walk.tiles() if n.startswith("Body Systems")), None)
        if tile is None:
            walk.fail(f"no tile to open it again by (has {walk.names()})")
            return False
        walk.choose(tile)
        if not walk.wait(lambda: self.control("New game") or self.control("Start")):
            walk.fail(f"it does not open again (on {walk.s['screen']!r}: {walk.names()})")
            return False
        if self.control("New game"):
            self.press(self.control("New game"))
        if not walk.wait(lambda: self.control("Start")):
            walk.fail(f"level {level} has no opening (has {walk.names()})")
            return False
        self.press(self.control("Start"))
        return True

    def answers(self) -> list[list]:
        return [b["b"] for b in self.walk.boxes if not b["h"] and b["n"] not in ("Start", "Next")]

    def part_of_glass(self, x0: int, y0: int, x1: int, y1: int) -> list[bytes]:
        """That part of the picture, in the screen's own measure."""
        w, h, rows = self.walk.c.glass()
        across, down = w / self.walk.c.size[0], h / self.walk.c.size[1]
        return [row[3 * int(x0 * across):3 * int(x1 * across)] for row in rows[int(y0 * down):int(y1 * down)]]

    def says(self, box: list) -> list[list[bytes]]:
        """What answers a tap on `box`: the answer, and the words at the foot."""
        w, h = self.walk.c.size
        return [self.part_of_glass(*box), self.part_of_glass(box[0], h * 9 // 10, w, h)]

    def question(self, level: int) -> str | None:
        """One question, to its Next: what kind it was, by what it showed."""
        walk = self.walk
        if not walk.wait(lambda: len(self.answers()) == 4 and not self.control("Next")):
            walk.fail(f"level {level} shows {len(self.answers())} answers, not four (has {walk.names()})")
            return None
        boxes = self.answers()
        small = all(b[2] - b[0] < 100 for b in boxes)
        # By touch no ring moves, so what changes on the glass is the game's.
        look = self.way == "touch"
        left = min(b[0] for b in boxes) - 8
        body = (0, walk.c.size[1] // 5, left, walk.c.size[1])
        before = self.part_of_glass(*body) if look and not small else None
        if before is not None:
            walk.c.settle(0.6)
        still = before is not None and before == self.part_of_glass(*body)
        taps = 0
        for _ in range(4):               # an order takes four rounds at the most
            for box in boxes:
                if self.control("Next"):
                    break
                was = self.says(box) if look and taps == 0 else None
                self.press(box)
                taps += 1
                walk.c.settle(0.05)
                if was and not self.control("Next") and not walk.wait(lambda: self.says(box) != was, 3.0):
                    walk.fail(f"level {level}: a tap on an answer changes neither it nor the words at the foot")
        if not walk.wait(lambda: self.control("Next"), 5.0):
            walk.fail(f"level {level}: every answer tried and no Next (has {walk.names()})")
            return None
        walk.checked += 1
        if taps > 4 and before is not None and not still:
            walk.fail(f"level {level}: something travels on the body while its way is being put in order")
        if self.way == "keys" and not walk.wait(
                lambda: walk.s["sel"] >= 0 and walk.boxes[walk.s["sel"]]["n"] == "Next", 3.0):
            walk.fail(f"level {level}: once it is answered the ring is not on Next")
        walk.c.shot(f"Body Systems, level {level} by {self.way}, answered", walk.shots)
        self.press(self.control("Next"))
        return "body" if small else "rows"


def body_systems(walk: "Walk", way: str):
    game, kinds = BodySystemsPlay(walk, way), set()
    try:
        for level in (5, 12):
            if not game.open(level):
                return
            for _ in range(5):
                kinds.add(game.question(level))
        if "body" not in kinds:
            # Four in nineteen at level 5: on until one is dealt.
            for _ in range(20):
                kinds.add(game.question(12))
                if "body" in kinds:
                    break
        if None not in kinds and kinds != {"body", "rows"}:
            walk.fail(f"only {sorted(kinds)} was asked in {game.presses} presses")
    except PlayTooLong as why:
        walk.fail(str(why))


@plays("bodysystems", "keys")
@part(covers="game:bodysystems", needs="keys controls cable")
def body_systems_by_keys(walk: "Walk"):
    body_systems(walk, "keys")


@plays("bodysystems", "touch")
@part(covers="game:bodysystems", needs="touch keys controls cable")
def body_systems_by_touch(walk: "Walk"):
    body_systems(walk, "touch")


def stop(console: "Driver", walk: "Walk") -> list[str]:
    """End the program, and fail the walk unless it ended cleanly."""
    wrong, tail = console.stop()
    walk.where = "exit"
    if wrong:
        walk.fail(wrong)
    for line in console.bad:
        walk.fail(line)
    return tail


def card_titles(apps: Path) -> dict[str, str]:
    """{folder: the title its game.txt gives} for every card game in `apps`:
    the words its launcher tile shows."""
    found = {}
    for folder in sorted(p for p in apps.iterdir() if (p / "game.txt").is_file()):
        for line in (folder / "game.txt").read_text(encoding="utf-8").splitlines():
            key, _, value = line.partition("=")
            if key.strip() == "title":
                found[folder.name] = value.strip()
        if not any((folder / code).is_file() for code in ("game.rv", "game.wasm")):
            raise SystemExit(f"--apps: {folder} has game.txt and neither game.rv nor game.wasm")
        if folder.name not in found:
            raise SystemExit(f"--apps: {folder}/game.txt gives no title")
    if not found:
        raise SystemExit(f"--apps: no folder in {apps} holds a game.txt")
    return found


@part(covers="cards", needs="keys controls")
def check_cards(walk: "Walk", titles: dict[str, str], who: str):
    """Once `who` has opened every tile: the card games are the
    administrator's alone, and each of them opened."""
    walk.where = f"card games as {who}"
    if not walk.opened.get(who):
        walk.fail("no tile was opened, so this proves nothing")
        return
    for folder, title in titles.items():
        if who == "Admin" and title not in walk.opened[who]:
            walk.fail(f"the administrator's launcher did not offer and open {title!r} (apps/{folder})")
        elif who != "Admin" and title in walk.opened[who]:
            walk.fail(f"{who}'s launcher offered {title!r}, which nobody gave them")
    print(f"  card games {who} opened: {sorted(walk.opened[who] & set(titles.values()))}", flush=True)


def add_ann(walk: "Walk"):
    """The player the sections about a player need, added over the cable."""
    for line in ("unlock 0000", 'profile-add "Ann"', "lock"):
        if not walk.c.ask(line).startswith("ok"):
            walk.fail(f"the console refused {line!r}: {walk.c.reply!r}")
    walk.c.settle(0.4)


def set_up_as_admin(walk: "Walk"):
    """A console just started, or in its setup: past it, as the administrator."""
    if not walk.wait_screen("Setup", "Launcher", "Profiles", limit=START_WAIT):
        return False
    for line in ("unlock 0000", "set setup done", "lock"):
        if not walk.c.ask(line).startswith("ok"):
            walk.fail(f"the console refused {line!r}: {walk.c.reply!r}")
    walk.c.settle(0.4)
    walk.be("Admin", admin=True)
    return True


@part(covers="launcher selector", needs="keys controls cable panels")
def check_letters(walk: "Walk"):
    """The launcher's rail of letters by the remote's keys, on the smallest
    panel as the administrator, who has a stop for every letter there is:
    Right from the last column of tiles goes to it and turns no page, every
    stop is reached, a letter and the search do what a finger there does, and
    Left goes back to the tiles (Left and Up on a last page that is nearly
    empty)."""
    walk.at("The letters down the side of the launcher")
    if not set_up_as_admin(walk):
        return
    for _ in walk.pages():       # to the first page
        break

    def rail() -> list[dict]:
        """The stops: every control beside the tiles that is not one."""
        right = max(box[2] for _, box in walk.tiles())
        return [b for b in walk.boxes if not b["h"] and b["b"][0] > right
                and b["n"] not in ("Prev", "Next")]

    from app_registry_parser import playable_apps
    letters = sorted({app.title[0].upper() for app in playable_apps()})
    have = sorted(b["n"] for b in rail() if b["n"])
    if have != letters or len(rail()) != len(letters) + 2:
        walk.fail(f"the arrows have {len(rail())} stops there, {have}: they should have a search, "
                  f"the system apps and {letters}")
        return
    walk.check("Launcher, its letters", walk.launcher_header)
    tiles, stops = walk.tiles(), [b["b"] for b in rail()]
    edge = max(box[2] for _, box in tiles)
    for name, box in tiles:
        if box[2] != edge or not walk.go(box):
            continue
        walk.c.press("right")
        walk.c.settle(0.25)
        if walk.tiles() != tiles or walk.boxes[walk.s["sel"]]["b"] not in stops:
            walk.fail(f"Right from {name}, in the last column of tiles, does not go to the letters")
            return
    last = letters[-1]
    walk.choose(last)
    if not walk.wait(lambda: any(name.startswith(last) for name, _ in walk.tiles())):
        walk.fail(f"{last} does not turn to its page (has {[name for name, _ in walk.tiles()]})")

    def on_a_tile() -> bool:
        return walk.boxes[walk.s["sel"]]["b"] in [box for _, box in walk.tiles()]

    # The last page may have tiles in its top row alone, as it does with 56
    # games: from a letter at the foot Left then goes along the bottom to
    # Next and Prev, and Up from there is a tile.
    for _ in range(4):
        walk.c.press("left")
        if walk.boxes[walk.s["sel"]]["n"] in ("Prev", "Next"):
            walk.c.press("up")
        if on_a_tile():
            break
    else:
        walk.fail(f"Left, and Up from Prev, do not lead from {last} back to the tiles")
    # The first page is full, so there Left alone does.
    walk.choose(letters[0])
    if not walk.wait(lambda: walk.tiles() == tiles):
        walk.fail(f"{letters[0]} does not turn to the first page")
    for _ in range(4):
        walk.c.press("left")
        if on_a_tile():
            break
    else:
        walk.fail("Left does not lead from the letters back to the tiles")
    search = min((b["b"] for b in rail() if not b["n"]), key=lambda box: (box[0], box[1]))
    walk.choose(search)
    walk.wait_screen("Search")
    check_search_by_keys(walk, rail)
    check_named_tile(walk, rail)


@part(covers="launcher selector", needs="keys touch controls cable panels")
def check_letters_off(walk: "Walk"):
    """The letters switched off from the cable (issue 207): no rail beside
    the tiles, and its search first among the header's controls. A page
    turned by the remote's arrows and by a finger, the search opened from the
    header by keys and by a finger, and the letters switched back on --
    whatever this found, or every launcher check after it fails as well."""
    walk.at("The launcher with its letters off")
    try:
        found = letters_off(walk)
    finally:
        on = [walk.c.ask(line) for line in ("unlock 0000", "set letters on", "lock")]
    if not all(reply.startswith("ok") for reply in on):
        walk.fail(f"the console does not switch the letters back on: {on}")
        return
    walk.home()
    walk.c.settle(0.5)
    if "search" in walk.names(True):
        walk.fail("with the letters back on, the header still has a search")
    if not any(not b["h"] and b["b"][0] > max(x[2] for _, x in walk.tiles()) and b["n"] not in ("Prev", "Next")
               for b in walk.boxes):
        walk.fail("with the letters back on, there is no rail beside the tiles")
    if found:
        print("  letters off: no rail, a page by keys and by touch, the search by both; back on", flush=True)


def letters_off(walk: "Walk") -> bool:
    """check_letters_off() while they are off: True when it came to its end."""
    for line in ("unlock 0000", "set letters off", "lock"):
        if not walk.c.ask(line).startswith("ok"):
            walk.fail(f"the console refused {line!r}: {walk.c.reply!r}")
            return False
    walk.home()
    walk.c.settle(0.5)
    tiles = walk.tiles()
    right = max(box[2] for _, box in tiles)
    beside = [b["n"] or str(b["b"]) for b in walk.boxes
              if not b["h"] and b["b"][0] > right and b["n"] not in ("Prev", "Next")]
    if beside:
        walk.fail(f"with the letters off, beside the tiles: {beside}")
    if "search" not in walk.names(True):
        walk.fail(f"with the letters off, no search in the header (has {walk.names(True)})")
        return False
    walk.check("Launcher, letters off", walk.launcher_header | {"search"})
    # A page by the arrows and OK, and back by a finger on Prev.
    if not walk.choose("Next") or not walk.wait(lambda: walk.tiles() != tiles, 3):
        walk.fail("Next by keys turns no page with the letters off")
        return False
    prev = walk.boxes[walk.find("Prev")]["b"]
    walk.c.tap((prev[0] + prev[2]) // 2, (prev[1] + prev[3]) // 2)
    if not walk.wait(lambda: walk.tiles() == tiles, 3):
        walk.fail("a finger on Prev does not turn back to the first page with the letters off")
    # The search by the arrows and OK, then by a finger.
    if not walk.choose("search", header=True) or not walk.wait_screen("Search"):
        walk.fail(f"OK on the header's search does not open the search (on {walk.s['screen']!r})")
        return False
    walk.home()
    box = walk.boxes[walk.find("search", header=True)]["b"]
    walk.c.tap((box[0] + box[2]) // 2, (box[1] + box[3]) // 2)
    if not walk.wait_screen("Search"):
        walk.fail(f"a finger on the header's search does not open it (on {walk.s['screen']!r})")
        return False
    return True


KEYPAD_KEYS = set("1234567890QWERTYUIOPASDFGHJKLZXCVBNMqwertyuiopasdfghjklzxcvbnm") | {
    "abc", "ABC", "SPACE", "DEL", "OK"}


def search_type(walk: "Walk", words: str) -> bool:
    """Letters typed on the search's own keypad, by the remote."""
    for letter in words:
        key = next((b["b"] for b in walk.boxes if not b["h"] and b["n"].lower() == letter.lower()), None)
        if key is None or not walk.choose(key):
            walk.fail(f"no key {letter!r} on the search's keypad (has {walk.names(False)})")
            return False
    return True


def check_search_by_keys(walk: "Walk", rail):
    """A search that finds one game opens it by the remote, and one that finds
    none leaves nothing to press but the keypad (issue 174). A match is a card,
    and the selectors took fewer than four cards beside the keypad's buttons
    for pictures, so one to three matches could not be reached by keys."""
    walk.at("A search that finds one game, and one that finds none, by keys")
    from app_registry_parser import playable_apps
    titles = [a.title for a in playable_apps()]
    game = next((t for t in ("Vepoly", "Mancala", "Ludo") if t in titles), None)
    if game is None:
        walk.fail("none of the games this check searches for is in the catalogue")
        return
    if not search_type(walk, game):
        return
    walk.wait(lambda: any(b["n"].startswith(game) for b in walk.boxes if not b["h"]), 3)
    found = [b["n"] for b in walk.boxes if not b["h"] and b["n"] not in KEYPAD_KEYS]
    if found != [game]:
        walk.fail(f"searching for {game!r} by keys, the stops beside the keypad are {found}")
        return
    if not walk.choose(game) or not walk.wait(lambda: walk.s["screen"] not in ("Search", ""), 8):
        walk.fail(f"OK on {game!r}, the one match, does not open it (on {walk.s['screen']!r})")
        return
    walk.home()
    walk.choose(min((b["b"] for b in rail() if not b["n"]), key=lambda box: (box[0], box[1])))
    if not walk.wait_screen("Search") or not search_type(walk, "QXZ"):
        return
    walk.c.settle(0.4)
    found = [b["n"] for b in walk.boxes if not b["h"] and b["n"] not in KEYPAD_KEYS]
    if found:
        walk.fail(f"a search that finds nothing has stops beside the keypad: {found}")
    print(f"  {game!r} found and opened by keys; QXZ found nothing", flush=True)


def check_named_tile(walk: "Walk", rail):
    """named_tile(), and the launcher on its first page again whatever it
    found: the next check turns to the page after."""
    try:
        named_tile(walk, rail)
    finally:
        for _ in walk.pages():
            break


def named_tile(walk: "Walk", rail):
    """The launcher names the game just left for the selector, on the page
    Home shows and no other (issue 157). A game on a later page opened
    through the search comes back to the first page, and OK on Next then
    turns page after page: the ring never leaves Next for that game's tile
    when its page comes up, so OK never opens it."""
    walk.at("Next, pressed again and again after a game from the search")
    walk.home()
    pages = [tiles for _, tiles in walk.pages()]
    if len(pages) < 6:
        walk.fail(f"the launcher has {len(pages)} pages here; this needs six")
        return
    from app_registry_parser import playable_apps
    titles = [a.title for a in playable_apps()]
    # A tile is named by its words, and some are an icon's. One letter is
    # typed, the first of a game whose letter four games start with: the
    # host takes fewer than four cards beside a button for things to look
    # at, and a match is a card. Which page has such a game moves with every
    # game added, so any of the second to the fifth will do, and the first of
    # its letter is taken, which the matches begin with.
    at, game = min(((page, name) for page in range(1, min(5, len(pages) - 1)) for name, _ in pages[page]
                    if name in titles and sum(t[0].lower() == name[0].lower() for t in titles) >= 4),
                   key=lambda found: sum(t[0].lower() == found[1][0].lower() and t.lower() < found[1].lower()
                                         for t in titles), default=(0, None))
    if game is None:
        walk.fail(f"no tile on the second to the fifth page to search for "
                  f"({[n for page in pages[1:5] for n, _ in page]})")
        return
    for _ in walk.pages():       # back to the first page
        break
    walk.choose(min((b["b"] for b in rail() if not b["n"]), key=lambda box: (box[0], box[1])))
    if not walk.wait_screen("Search"):
        return
    for letter in game[:1]:
        key = next((b["b"] for b in walk.boxes if not b["h"] and b["n"].lower() == letter.lower()), None)
        if key is None or not walk.choose(key):
            walk.fail(f"no key {letter!r} on the search's keypad (has {walk.names(False)})")
            return
    walk.choose("OK")           # the keypad's room goes to the matches
    walk.wait(lambda: any(b["n"].startswith(game) for b in walk.boxes if not b["h"]), 3)
    chip = next((b["b"] for b in walk.boxes if not b["h"] and b["n"].startswith(game)), None)
    if chip is None or not walk.choose(chip):
        walk.fail(f"the search did not find {game!r} (has {walk.names(False)})")
        return
    walk.wait(lambda: walk.s["screen"] not in ("Search", "Splash", ""), 8)
    walk.home()
    if walk.tiles() != pages[0]:
        walk.fail(f"Home after {game!r} from the search is not the first page "
                  f"({[n for n, _ in walk.tiles()]})")
        return
    if not walk.go("Next"):
        return
    for page in range(1, at + 2):
        walk.c.press("ok", 0.12)
        walk.c.settle(0.35)
        on = walk.boxes[walk.s["sel"]]["n"] if walk.s["sel"] >= 0 else "nothing"
        if walk.s["screen"] != "Launcher" or walk.tiles() != pages[page] or on != "Next":
            walk.fail(f"OK on Next number {page} after {game!r} from the search: on "
                      f"{walk.s['screen']!r}, the selector on {on!r}, the tiles "
                      f"{[n for n, _ in walk.tiles()]}")
            return
    print(f"  {at + 1} OKs on Next turned {at + 1} pages, past {game!r}'s", flush=True)


@part(covers="opening game:flags", needs="keys controls cable panels")
def check_carry_on_upright(walk: "Walk"):
    """Carry on? stands the way its game does (issue 168). Flags is played
    upright, so on a console held upright the question in front of it is
    upright too: its two buttons, side by side on the screen, are one above
    the other in the panel's own picture, which lies on its side. It used to
    lie on its side itself, the two buttons in one row of the picture.
    Flags rather than Math, because Flags keeps a game once any flag is
    answered and Math only once one is answered right."""
    walk.at("Carry on? in front of a game played upright")
    walk.home()
    for line in ("unlock 0000", "set layout vertical", "lock"):
        if not walk.c.ask(line).startswith("ok"):
            walk.fail(f"the console refused {line!r}: {walk.c.reply!r}")
    walk.c.settle(0.4)

    def open_flags() -> bool:
        for _, tiles in walk.pages():
            box = next((b for n, b in tiles if n == "Flags"), None)
            if box is not None:
                walk.choose(box)
                time.sleep(1.9)          # the splash, which goes on by itself
                walk.c.settle(0.3)
                return walk.s["screen"] == "Flags"
        walk.fail("no Flags tile on any page")
        return False

    if not open_flags():
        return
    # A flag answered, so there is a game to keep: the first stop is the level.
    answer = next((b["b"] for b in walk.boxes if not b["h"] and not b["n"].startswith("Level")), None)
    if answer is None or not walk.choose(answer):
        walk.fail(f"no flag to answer (with {walk.names(False)})")
        return
    walk.c.settle(0.4)
    walk.home()
    if not open_flags():
        return
    if not walk.wait(lambda: walk.find("Carry on") >= 0 and walk.find("New game") >= 0):
        walk.fail(f"Flags, left with a flag answered, does not ask Carry on? ({walk.names()})")
    else:
        walk.check("Carry on? upright")
        on, new = (walk.boxes[walk.find(n)]["b"] for n in ("Carry on", "New game"))
        if on[1] == new[1]:
            walk.fail(f"Carry on? lies on its side in front of a game played upright: "
                      f"Carry on {tuple(on)} and New game {tuple(new)} are one row of the picture")
        walk.choose("Carry on")
    walk.home()
    for line in ("unlock 0000", "set layout horizontal", "lock"):
        walk.c.ask(line)
    walk.c.settle(0.4)


# A game, and the controls its ring must not come up on: each changes
# something kept, or throws away the game coming back (issue 176).
RING_NOT_ON = (
    ("Flags", ("Level",)),
    ("State Flags", ("Level",)),
    ("State Maps", ("Level",)),
    ("US States", ("Level",)),
    ("Calendar", ("Days", "Months")),
    ("Tic-Tac-Toe", ("Reset",)),
    ("Mancala", ("New", "1 player", "2 players", "Easy", "Hard")),
    ("Cursive", ("ABC", "abc", "Words")),
)


@part(covers="selector games", needs="keys controls")
def check_ring_on_answers(walk: "Walk"):
    """With a remote, a game comes up with the ring on what plays it, never on
    a control that changes what is kept (issue 176). Each game of
    RING_NOT_ON is opened by keys, and once it is up the ring must not be on
    one of the game's controls named there; in the four quizzes one OK more,
    the OK too many of a player who pressed it twice, must leave the level as
    it was. It came up on Level, and that OK moved the player to another
    level, which is kept."""
    walk.at("The ring on what plays a game")
    walk.home()
    titles = {n for _, tiles in walk.pages() for n, _ in tiles}
    opened, failed = 0, len(walk.failures)
    for game, never in RING_NOT_ON:
        if game not in titles or walk.dimmed(game):
            continue
        opened += 1
        walk.where = f"the ring in {game}"
        pressed = False
        for _, tiles in walk.pages():
            box = next((b for n, b in tiles if n == game), None)
            if box is not None:
                pressed = walk.choose(box)       # on its page, as open_flags() does
                break
        if not pressed:
            walk.fail(f"no {game} tile to open")
            continue
        # The splash goes on by itself, or by the tile's own OK: up is the
        # game drawn, the ring off the header, and more stops than the
        # splash's one, its icon's tile.
        def up() -> bool:
            sel = walk.s["sel"]
            own = [b for b in walk.boxes if not b["h"]]
            return walk.s["screen"] == game and sel >= 0 and not walk.boxes[sel]["h"] and len(own) > 1
        if not walk.wait(up, 5):
            walk.fail(f"{game} does not come up with the ring on it "
                      f"(on {walk.s['screen']!r}: {walk.names()})")
            walk.home()
            continue
        walk.c.settle(0.6)
        if walk.find("New game") >= 0:           # a game kept by an earlier step
            walk.choose("New game")
            walk.c.settle(0.6)
        sel = walk.s["sel"]
        on = walk.boxes[sel]["n"] if sel >= 0 else None
        if on is None:
            walk.fail(f"{game} comes up with no ring ({walk.names(False)})")
        elif walk.boxes[sel]["h"] or on.startswith(never):
            walk.fail(f"{game} comes up with the ring on {on!r}, where OK changes what is kept")
        elif never == ("Level",):
            level = [n for n in walk.names(False) if n.startswith("Level")]
            walk.c.press("ok", 0.12)             # the OK one too many
            walk.c.settle(0.6)
            after = [n for n in walk.names(False) if n.startswith("Level")]
            if after != level:
                walk.fail(f"an OK one too many in {game} moved {level} to {after}")
        print(f"   {game}: the ring comes up on {on!r}", flush=True)
        walk.home()
    if opened < 4:
        walk.fail(f"only {opened} of the games in RING_NOT_ON have a tile here ({sorted(titles)})")
    if len(walk.failures) > failed:
        return
    print("   no game came up with the ring on a control that changes what is kept", flush=True)


@part(covers="selector game:mancala", needs="keys controls")
def check_ring_while_computer_plays(walk: "Walk"):
    """With a remote, the ring stays on the board while the computer plays,
    and an OK there does nothing (issue 180). Mancala is opened by keys
    against the computer and the pit the ring comes up on is played; while
    the computer sows, the ring must stay on a pit, and one OK pressed then
    must change nothing -- not the mode, not the game. The board said it
    took no press, so its pits stopped being stops: the ring fell to
    "1 player", and the next OK made it a game for two and started it
    again."""
    walk.at("The ring while the computer plays")
    walk.home()
    game, never = "Mancala", dict(RING_NOT_ON)["Mancala"]
    walk.where = "the ring while the computer plays Mancala"
    failed = len(walk.failures)
    opened = False
    for _, tiles in walk.pages():
        box = next((b for n, b in tiles if n == game), None)
        if box is not None:
            opened = walk.choose(box)
            break
    if not opened:
        walk.fail("no Mancala tile to open")
        return

    def up() -> bool:
        sel = walk.s["sel"]
        own = [b for b in walk.boxes if not b["h"]]
        return walk.s["screen"] == game and sel >= 0 and not walk.boxes[sel]["h"] and len(own) > 1
    if not walk.wait(up, 5):
        walk.fail(f"Mancala does not come up ({walk.s['screen']!r}: {walk.names()})")
        walk.home()
        return
    walk.c.settle(0.6)
    if walk.find("New game") >= 0:
        walk.choose("New game")
        walk.c.settle(0.6)
    mode = [n for n in walk.names(False) if n.endswith(("player", "players"))]
    if mode != ["1 player"]:
        walk.fail(f"Mancala is not against the computer: {mode}")
        walk.home()
        return

    def ring() -> str:
        sel = walk.s["sel"]
        if sel < 0:
            return "(none)"
        return "(header) " + walk.boxes[sel]["n"] if walk.boxes[sel]["h"] else walk.boxes[sel]["n"]
    walk.c.press("ok", 0.12)                     # the pit the ring came up on
    pressed_again = False
    seen = set()
    start = time.monotonic()
    while time.monotonic() - start < 4.0:
        walk.c.settle(0.0)
        on = ring()
        seen.add(on)
        if not pressed_again and time.monotonic() - start > 0.5:
            walk.c.press("ok", 0.12)             # while the computer sows
            pressed_again = True
        time.sleep(0.05)
    walk.c.settle(0.6)
    fell = sorted(o for o in seen if o.startswith(("(", ) + never))
    if fell:
        walk.fail(f"while the computer played Mancala the ring went to {fell}")
    mode = [n for n in walk.names(False) if n.endswith(("player", "players"))]
    if mode != ["1 player"]:
        walk.fail(f"an OK while the computer played Mancala changed it to {mode}")
    walk.home()
    if len(walk.failures) == failed:
        print("   the ring stayed on the pits while the computer played Mancala", flush=True)


# The launcher's system apps, which open with no splash.
# A game's card is up for 1.5 s from when it is drawn: anything seen this soon
# after the tile's OK is the card.
SPLASH_SEEN = 1.3
NO_SPLASH = {"About", "Expansions", "Group games", "Nearby", "Profiles", "Scores", "Settings",
             "System Info", "Wi-Fi"}


@part(covers="opening selector games", needs="keys controls")
def check_splash_by_keys(walk: "Walk"):
    """With keys, OK while a game's opening card is up starts the game, as a
    touch on the card does (issue 179). Every game is opened by keys; while
    its splash is up the ring must be on the card's one stop, its icon's
    tile, and OK there must bring the game up, never Settings or the
    launcher. The splash had no stop of its own, so the ring was on the
    header's first control and OK opened Settings or went Home. Then the OK
    must not have pressed the game as well: Tic-Tac-Toe, opened again, has
    no mark to ask about.

    The card is up for 1.5 seconds from when it is drawn, so whatever is
    seen within SPLASH_SEEN of the tile's OK is the card; a walk too slow to
    see it then tries that game again, and only a card seen is judged."""
    walk.at("OK on a game's splash")
    walk.home()
    games = [(p, n) for p, tiles in walk.pages() for n, _ in tiles
             if n not in NO_SPLASH and walk.wanted(n) and not walk.dimmed(n)]
    tried, failed = 0, len(walk.failures)

    def own() -> list:
        return [b["b"] for b in walk.boxes if not b["h"]]

    def open_tile(page: int, name: str) -> bool:
        for at, tiles in walk.pages():
            if at != page:
                continue
            box = next((b for n, b in tiles if n == name), None)
            if box is None or not walk.go(box):
                return False
            walk.c.press("ok", 0.12)
            return True
        return False

    def see_card():
        """'card', 'header' (the card up with the ring on the header), or
        None when the card was not seen in time."""
        t0 = time.monotonic()
        while time.monotonic() - t0 < SPLASH_SEEN:
            walk.c.settle(0.0)
            sel = walk.s["sel"]
            if walk.s["screen"] not in ("Launcher", "") and sel >= 0:
                if walk.boxes[sel]["h"] and not own():
                    return "header"
                if not walk.boxes[sel]["h"] and len(own()) == 1:
                    return "card"
            time.sleep(0.03)
        return None

    for page, name in games:
        walk.where = f"OK on the splash of {name!r}"
        seen = None
        for _ in range(3):
            if not open_tile(page, name):
                walk.fail(f"no tile {name!r} to open")
                break
            seen = see_card()
            if seen is not None or walk.s["screen"] in NO_SPLASH:
                break
            walk.home()                          # missed it: the walk was slow
        if walk.s["screen"] in NO_SPLASH:        # a system app opens with none
            walk.home()
            continue
        if seen is None:
            walk.home()
            continue
        if seen == "header":
            walk.fail(f"{name!r}: the splash has no stop of its own, the ring is on "
                      f"{walk.boxes[walk.s['sel']]['n']!r} in the header")
            walk.home()
            continue
        title, tile = walk.s["screen"], own()
        walk.c.press("ok", 0.12)
        if not walk.wait(lambda: walk.s["screen"] != title or own() != tile, 3):
            walk.fail(f"{name!r}: OK on the splash did not start the game")
        elif walk.s["screen"] != title:
            walk.fail(f"{name!r}: OK on the splash opened {walk.s['screen']!r}")
        tried += 1
        walk.c.settle(0.3)
        walk.home()
    if tried < max(1, min(10, len(games) // 2)):
        walk.fail(f"only {tried} splashes were seen in time")
    # The OK that started Tic-Tac-Toe did not also play its first square:
    # opened again, it does not ask whether to carry on.
    ttt = next(((p, n) for p, n in games if n == "Tic-Tac-Toe"), None)
    if ttt is not None and open_tile(*ttt):
        walk.wait(lambda: walk.s["screen"] == "Tic-Tac-Toe", 3)
        time.sleep(1.9)
        walk.c.settle(0.3)
        if walk.find("Carry on") >= 0:
            walk.fail("the OK that started Tic-Tac-Toe from its splash played a square too")
            walk.choose("New game")
        walk.home()
    if len(walk.failures) == failed:
        print(f"   OK started each of {tried} games from its splash", flush=True)


def differ(a, b) -> tuple[int, int, int, int] | None:
    """The box round every pixel two photographs do not share, the right and
    bottom edges past its last."""
    ys = [y for y, (one, two) in enumerate(zip(a[2], b[2])) if one != two]
    if not ys:
        return None
    xs = [x for y in ys for x in range(a[0]) if a[2][y][3 * x:3 * x + 3] != b[2][y][3 * x:3 * x + 3]]
    return min(xs), ys[0], max(xs) + 1, ys[-1] + 1


NOTICE = "ANNA wants to play Chess"      # as long as they usually are


def notice_here(walk: "Walk", folder: Path, words: str = NOTICE, rows: int | None = None,
                upright: bool = False) -> bool:
    """A notice comes and goes over the screen that is up. It meets nothing
    that can be pressed, and once it has gone every pixel is as it was -- in
    the top `rows` of the screen where something below them moves by itself.
    Held upright, the top of the screen is the left of the panel's picture."""
    def shot():
        walk.c.settle(0.3)
        w, h, lines = walk.c.glass()
        scale = min(w // walk.c.size[0], h // walk.c.size[1])
        if rows and upright:
            lines = [line[:len(line) // w * rows * scale] for line in lines]
        elif rows:
            lines = lines[:rows * scale]
        return w, h, lines

    # Twice where the first says nothing: it is up for six seconds, which a
    # busy machine can miss, and the header's clock may turn between two
    # pictures, which is a change that is not the notice's.
    for last in (False, True):
        stops = [tuple(b["b"]) for b in walk.boxes]
        before = shot()
        if not walk.c.ask(f'notice "{words}"').startswith("ok"):
            walk.fail(f"the console raised no notice: {walk.c.reply!r}")
            return False
        during = shot()
        walk.c.ask('notice ""')
        after = shot()
        box = differ(before, during)
        if box is not None and (last or differ(before, after) is None):
            break
    else:
        walk.fail("a notice is not shown")
        return False
    walk.checked += 1
    scale = min(before[0] // walk.c.size[0], before[1] // walk.c.size[1])
    left, top = ((before[i] - walk.c.size[i] * scale) // 2 for i in (0, 1))
    met = [s for s in stops if s[0] * scale + left < box[2] and s[2] * scale + left > box[0]
           and s[1] * scale + top < box[3] and s[3] * scale + top > box[1]]
    if met:
        walk.fail(f"a notice, at {box}, is over what can be pressed: {met}")
    marks = differ(before, after)
    if marks:
        walk.fail(f"a notice that went left {marks} other than it was")
    return not met and not marks


@part(covers="game:elements selector", needs="keys controls picture")
def check_elements_squares(walk: "Walk"):
    """On Elements' Explore a square picked and then left is as it was, to the
    pixel: its ring stands in the gutter round it, and a thin line of that
    stayed behind (issue 192). Oxygen and phosphorus stand at the edge of
    their family, whose line passes through that gutter and has to come back
    whole, and oxygen wears a gas's mark; manganese has neither."""
    walk.at("Elements' squares after their ring")
    walk.home()
    for _, tiles in walk.pages():
        # The icon's own 8 is the last word drawn on the tile on some panels.
        box = next((b for n, b in tiles if n in ("Elements", "8", "O")), None)
        if box is not None:
            break
    if box is None or not walk.choose(box):
        walk.fail("no Elements tile to open")
        return

    def squares() -> list:
        own = [tuple(b["b"]) for b in walk.boxes if not b["h"]]
        sizes = [(b[2] - b[0], b[3] - b[1]) for b in own]
        most = max(set(sizes), key=sizes.count) if sizes else None
        return [list(b) for b, s in zip(own, sizes) if s == most]
    if not walk.wait(lambda: walk.s["screen"] == "Elements" and len(squares()) > 100, 5):
        walk.fail(f"Elements' chart does not come up ({walk.s['screen']!r}, {len(squares())} squares)")
        walk.home()
        return
    cells = squares()                             # as drawn, so hydrogen first
    failed = len(walk.failures)

    def around(cell):
        """The square and the pixels round it, as they are now."""
        walk.c.settle(0.3)
        w, h, rows = walk.c.glass()
        sx, sy = w / walk.c.size[0], h / walk.c.size[1]
        x0, x1 = int((cell[0] - 1) * sx), int((cell[2] + 1) * sx) + 1
        return [r[3 * x0:3 * x1] for r in rows[int((cell[1] - 1) * sy):int((cell[3] + 1) * sy) + 1]]
    for name, z in (("oxygen", 8), ("phosphorus", 15), ("manganese", 25)):
        walk.choose(cells[19 - 1])            # potassium: nowhere near either
        before = around(cells[z - 1])
        walk.choose(cells[z - 1])
        picked = around(cells[z - 1])
        walk.choose(cells[19 - 1])
        if picked == before:
            walk.fail(f"Elements: picking {name} changed nothing on its square")
        elif around(cells[z - 1]) != before:
            walk.fail(f"Elements: the ring of {name} left something on its square")
        walk.checked += 1
    walk.home()
    if len(walk.failures) == failed:
        print("   Elements' squares are as they were once their ring has gone", flush=True)


def open_by_keys(walk: "Walk", game: str) -> bool:
    """A game's tile chosen with the arrows, its splash passed, and a game
    kept by an earlier step started again."""
    walk.home()
    for _, tiles in walk.pages():
        box = next((b for n, b in tiles if n == game), None)
        if box is not None:
            break
    if box is None or not walk.choose(box):
        walk.fail(f"no {game} tile to open")
        return False
    if not walk.wait(lambda: walk.s["screen"] == game, 5):
        walk.fail(f"{game} does not come up (on {walk.s['screen']!r})")
        return False
    time.sleep(1.9)                   # the splash, which goes on by itself
    walk.c.settle(0.4)
    if walk.find("New game") >= 0:
        walk.choose("New game")
        walk.c.settle(0.6)
    return True


@part(covers="selector game:fractions game:cinnamon game:mirabble", needs="keys controls cable")
def check_answers_with_a_remote(walk: "Walk"):
    """Whatever a game asks can be answered with a remote (issue 322).
    Fractions' "Pick the matching pie" drew its four pies as bare circles, so
    there was nothing to stop on and the only way out was Home; Cinnamon's
    lit pad was no stop while it was lit; Mirabble's Show tiles, between two
    players, was none either, nor was the Level chip in its lobby."""
    walk.at("Every answer with a remote")
    failed = len(walk.failures)

    def own() -> list:
        return [b for b in walk.boxes if not b["h"]]

    walk.c.ask("level fractions 1")
    if open_by_keys(walk, "Fractions"):
        pies = 0
        for question in range(1, 11):         # a level of eight, half of them pies to pick
            stops = own()
            if len(stops) != 4:
                walk.fail(f"Fractions' question {question} has {len(stops)} answers to stop on, not 4 "
                          f"({[b['n'] for b in stops]})")
                break
            # On the 320-wide canvas a pie's box is under 120, a written answer's over.
            if all((b["b"][2] - b["b"][0]) * 320 < 120 * walk.c.size[0] for b in stops):
                pies += 1                     # the pies' boxes; a written answer is wider
            before = walk.boxes
            if not walk.choose(stops[question % 4]["b"]):
                break
            if not walk.wait(lambda: walk.boxes is not before, 2):
                walk.fail(f"Fractions' question {question} takes no answer from OK")
                break
            walk.c.press("ok", 0.12)          # any press goes on to the next
            walk.c.settle(0.4)
        else:
            if pies < 2:
                walk.fail(f"Fractions asked for a pie {pies} times in ten questions, so it was not tried")
        walk.checked += 1

    if open_by_keys(walk, "Cinnamon"):
        least, end = 4, time.monotonic() + 4
        while time.monotonic() < end:         # the colours to repeat, lit one after another
            least = min(least, len(own()))
            time.sleep(0.02)
        if least < 4:
            walk.fail(f"only {least} of Cinnamon's pads can be stopped on while one is lit")
        walk.checked += 1

    if open_by_keys(walk, "Mirabble"):
        if walk.find("Level") < 0:
            walk.fail(f"Mirabble's Level cannot be reached (has {walk.names(False)})")
        elif walk.choose("Two players"):
            walk.c.settle(0.5)
            for turn in ("the first turn", "the turn after a pass"):   # each begins face down
                if not walk.wait(lambda: walk.find("Show tiles") >= 0, 4):
                    walk.fail(f"before {turn} Show tiles cannot be reached (has {walk.names(False)})")
                    break
                if not walk.choose("Show tiles") or not walk.wait(lambda: walk.find("Show tiles") < 0, 3):
                    walk.fail(f"before {turn} Show tiles does nothing")
                    break
                if turn == "the first turn" and not (walk.choose("Swap") and walk.choose("Pass")):
                    break
        walk.checked += 1
    walk.home()
    if len(walk.failures) == failed:
        print("   Fractions' pies, Cinnamon's pads and Mirabble's Show tiles all take the remote", flush=True)


def notice_both_ways(walk: "Walk", folder: Path, where: str, rows: int | None = None):
    """notice_here(), with the console upright and then on its side."""
    for layout in ("vertical", "horizontal"):
        walk.at(f"A notice on {where}, {layout}")
        if not (walk.c.ask("unlock 0000").startswith("ok")
                and walk.c.ask(f"set layout {layout}").startswith("ok")):
            walk.fail(f"the console refused the layout: {walk.c.reply!r}")
            return
        walk.c.settle(0.4)
        notice_here(walk, folder, rows=rows, upright=layout == "vertical")


@part(covers="notices setup launcher app:profiles", needs="keys controls cable picture panels")
def check_notices(walk: "Walk"):
    """A notice on every screen with no top bar -- the first-time setup and
    its tour, the launcher, each page of Profiles -- on a new console with the
    smallest panel, where there is the least room for one."""
    walk.at("Notices on the screens with no top bar")
    if not walk.wait_screen("Setup", limit=START_WAIT):
        return
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for screen in range(60):
            step = walk.step()
            if screen == 1 or step == 14:        # a step with all its buttons; the tour's pages
                notice_both_ways(walk, folder, f"the setup's screen {screen + 1}")
            go_on = next((n for n in ("Start", "Next", "Keep 0000", "Yes", "Finish", "Done", "Skip")
                          if walk.find(n) >= 0), None)
            if not go_on or not walk.choose(go_on) or walk.s["screen"] != "Setup":
                break
        if not walk.wait_screen("Profiles"):
            return
        walk.be("Admin", admin=True)
        notice_both_ways(walk, folder, "the launcher")
        walk.c.ask("unlock 0000")
        if not walk.c.ask("profile-add Ann").startswith("ok"):
            walk.fail(f"the console added no player: {walk.c.reply!r}")
        # One in a top bar as that screen is left: the bar went on taking the
        # presses where it had stood, a player's Back among them.
        walk.choose("gear", True)
        if not walk.wait_screen("Settings"):
            walk.fail("the gear does not open Settings")
            return
        walk.c.ask(f'notice "{NOTICE}"')
        walk.c.settle(0.3)
        walk.home()
        walk.c.ask('notice ""')
        walk.picker()
        notice_both_ways(walk, folder, "the player picker")
        edits = [walk.pencil("Admin"), walk.pencil("Ann")]
        if None in edits:
            walk.fail(f"not two players to edit ({walk.names()})")
            return
        walk.choose(edits[0])
        notice_both_ways(walk, folder, "the PIN pad")
        walk.c.press("back")
        walk.choose(edits[1])
        walk.edit_pin()                     # the pad was left unanswered (issue 188)
        notice_both_ways(walk, folder, "a player's menu")
        for page, out, rows in (("Rename", "Cancel", None), ("Games", "Back", None),
                                ("Theme and saver", "Back", 38)):
            walk.choose(page)
            notice_both_ways(walk, folder, f"a player's {page}", rows)
            # Upright, where Back stands under that bar's slot.
            walk.c.ask("unlock 0000")
            walk.c.ask("set layout vertical")
            walk.c.settle(0.4)
            walk.choose(out)
            walk.c.settle(0.3)
            if walk.find("Remove") < 0 and walk.find("Guest") < 0:
                walk.fail(f"{out} on a player's {page} does nothing")
                return
            walk.c.ask("set layout horizontal")
            walk.c.settle(0.4)
            if walk.find("Remove") < 0:          # that page led back to the player list
                walk.choose(edits[1])
                walk.edit_pin()
        walk.home()
        walk.picker()
        walk.choose("Guest")
        notice_both_ways(walk, folder, "the note about Guest")
        walk.c.ask("lock")
        walk.guest_note("Guest")
        walk.admin = False
        walk.wait_screen("Launcher")


@part(covers="setup launcher", needs="keys controls")
def check_apps_given(walk: "Walk"):
    """What Set up again's one button did give Ann: the apps it names."""
    walk.where = "Set up again, a player's games"
    for app in ("About", "Nearby", "Profiles", "Scores"):
        if app not in walk.opened.get("Ann", set()):
            walk.fail(f"Scores and other apps did not put {app} on Ann's launcher")


PROGRESS_SUBJECTS = ("Numbers", "Words", "World and science", "Puzzles", "Board games")


def progress_row(walk: "Walk", subject: str) -> dict | None:
    """The line of a subject on Progress' first page: its words begin with it."""
    return next((b for b in walk.boxes if not b["h"] and b["n"].startswith(subject)), None)


def progress(walk: "Walk", way: str, choose):
    """Every subject opened and left again, every player looked at, and what
    is said about Scores, wherever it is said. `choose` presses a box, by keys
    or by touch."""
    def button(name: str) -> list | None:
        return next((b["b"] for b in walk.boxes if not b["h"] and b["n"] == name), None)

    # OK, pressed as the app came up, may have opened a subject already.
    if button("Back"):
        choose(button("Back"))
    for subject in PROGRESS_SUBJECTS:
        if not walk.wait(lambda: progress_row(walk, subject)):
            walk.fail(f"no line for {subject} (has {walk.names(False)})")
            return
        choose(progress_row(walk, subject)["b"])
        if not walk.wait(lambda: button("Back")):
            walk.fail(f"{subject} does not open (has {walk.names(False)})")
            return
        if progress_row(walk, "Board games") and progress_row(walk, "Puzzles"):
            walk.fail(f"{subject}'s page still has the lines of the first")
        # The game's name, where one is suggested: it says where the game is.
        for game in [b["b"] for b in walk.boxes if not b["h"] and b["n"] != "Back"][:1]:
            choose(game)
            choose(game)
        choose(button("Back"))
        if way == "keys" and walk.wait(lambda: progress_row(walk, subject)):
            on = walk.s["sel"]
            if on < 0 or not walk.boxes[on]["n"].startswith(subject):
                walk.fail(f"Back from {subject} leaves the ring on "
                          f"{walk.boxes[on]['n'] if on >= 0 else None!r}")
    for turn in (">", "<", "?", "?"):            # no ? where the panel has room for the words
        if walk.wait(lambda: progress_row(walk, "Numbers")) and button(turn):
            choose(button(turn))
    if not walk.wait(lambda: progress_row(walk, "Numbers")):
        walk.fail(f"turning the players loses the page (has {walk.names(False)})")


@plays("progress", "keys")
@part(covers="app:progress", needs="keys controls")
def progress_by_keys(walk: "Walk"):
    progress(walk, "keys", walk.choose)


@plays("progress", "touch")
@part(covers="app:progress", needs="touch controls")
def progress_by_touch(walk: "Walk"):
    def finger(box: list):
        w, h = walk.c.size
        walk.c.touch((box[0] + box[2]) / 2 / w, (box[1] + box[3]) / 2 / h)
        walk.c.settle(0.25)
    progress(walk, "touch", finger)


@part(covers="app:progress players idle", needs="keys controls cable stored")
def check_progress(walk: "Walk"):
    """What a player answered is what Progress shows the administrator, and
    nobody else gets to it: no tile, no search result, and it closes with the
    administrator's session (PRIVACY.md)."""
    walk.at("Progress, after a player has played")
    failed = len(walk.failures)
    slot = None
    for line in ("unlock 0000", "profile-add Zed", "lock"):
        said = walk.c.ask(line)
        if not said.startswith("ok"):
            walk.fail(f"the console refused {line!r}: {said!r}")
        slot = slot or re.search(r'profile="(\d+)"', said)
    if not slot:
        return
    walk.be("Zed")
    if "Progress" in {n for _, tiles in walk.pages() for n, _ in tiles}:
        walk.fail("Zed, who is not the administrator, has Progress on the launcher")
    walk.home()
    # The rail's first stop, a magnifier with no words (check_letters()).
    rail = [b["b"] for b in walk.boxes if not b["h"] and not b["n"] and b["b"][0] > walk.c.size[0] * 0.8]
    if not rail or not walk.choose(min(rail, key=lambda box: (box[0], box[1]))) or not walk.wait_screen("Search"):
        walk.fail(f"no search to try as Zed (has {walk.names(False)})")
    else:
        search_type(walk, "prog")
        walk.c.settle(0.4)
        if any(n.startswith("Progress") for n in walk.names(False)):
            walk.fail("Zed's search finds Progress")
    asked = 0
    if open_by_keys(walk, "Math"):
        if walk.find("Play") >= 0:
            walk.choose("Play")
        answers = lambda: [b["b"] for b in walk.boxes if not b["h"] and b["n"].isdigit()]
        for press in range(5):               # a press answers, the next deals another sum
            if not walk.wait(lambda: len(answers()) >= 4, 6) or not walk.choose(answers()[0]):
                walk.fail(f"no sum to answer (with {walk.names(False)})")
                break
            asked += press % 2 == 0
            walk.c.settle(0.6)
    walk.be("Admin", admin=True)
    if not open_by_keys(walk, "Progress"):
        return
    if walk.wait(lambda: progress_row(walk, "Numbers")):
        walk.choose(progress_row(walk, "Numbers")["b"])
        walk.wait(lambda: "Back" in walk.names(False))
    # Others may have played before: only Zed's own record is looked for.
    if not (walk.c.data / "files" / f"p{slot[1]}-prog0").exists():
        walk.fail(f"Zed answered {asked} sums and no record of numbers is kept")
    walk.choose("lock", True)
    if walk.wait_screen("Asleep"):
        time.sleep(1.5)                      # the press that locked it must not wake it
    walk.unlock()
    walk.admin = False
    if walk.s["screen"] == "Progress":
        walk.fail("Progress is still open once the administrator's session has ended")
    walk.home()
    if len(walk.failures) == failed:
        print(f"   {asked} sums answered, a record is there, and Progress is the administrator's alone", flush=True)


@part(covers="app:settings app:nearby", needs="keys controls cable radios")
def check_nearby_tab(walk: "Walk"):
    """Settings' Nearby tab (issue 325), worked with the remote's keys and
    read back over the cable: each switch does what it says with the beacon
    on, the three that ride on it refuse with it off, Who is here opens Nearby,
    and none of it is left on the tabs it came from."""
    walk.at("Settings, the Nearby tab")
    c = walk.c
    c.ask("unlock 0000")

    def is_on(key: str) -> bool:
        return 'value="on"' in c.ask("get " + key)

    def full(label: str) -> str:
        return next((n for n in walk.names(False) if n.startswith(label + ": ")), "")

    def press(label: str, key: str, moves: bool):
        before = is_on(key)
        if not (full(label) and walk.choose(full(label))):
            walk.fail(f"{label} on the Nearby tab is not reached with the keys")
        elif not walk.wait(lambda: (is_on(key) != before) is moves, 3):
            walk.fail(f"{label} pressed: {key} was {before} and is {is_on(key)}")
        elif not moves:
            time.sleep(0.5)
            if is_on(key) != before:
                walk.fail(f"{label} changed {key} with the beacon off")

    walk.be("Admin", admin=True)
    if not walk.admin_tab("Who is here"):
        walk.fail("Settings has no Nearby tab")
        return
    tabs = sum(n == "tab" for n in walk.names())
    if tabs != 5:
        walk.fail(f"Settings has {tabs} tabs, not five")
    if is_on("beacon"):
        press("Beacon", "beacon", True)
    press("Nearby play", "nearby", False)
    press("Who is playing what", "nearby_news", False)
    press("Find alert", "find_alert", False)
    press("Beacon", "beacon", True)
    press("Nearby play", "nearby", True)
    press("Who is playing what", "nearby_news", True)
    press("Who is playing what", "nearby_news", True)
    press("Find alert", "find_alert", True)
    press("Find alert", "find_alert", True)
    walk.check("Settings, the Nearby tab", walk.bar)
    if not (walk.choose("Who is here") and walk.wait_screen("Nearby")):
        walk.fail("Who is here does not open Nearby")
    for beside, gone in (("Reset device", "Beacon"), ("Say hello", "Find alert")):
        if not walk.admin_tab(beside):
            walk.fail(f"no tab of Settings has {beside}")
        elif full(gone):
            walk.fail(f"{gone} is still beside {beside}")
    walk.admin_tab("Who is here")
    if is_on("beacon"):
        press("Beacon", "beacon", True)
    c.ask("lock")
    walk.home()



@part(covers="selector idle app:settings app:profiles games", needs="keys controls cable")
def check_ring_after_changes(walk: "Walk"):
    """With a remote, the ring stands on what goes on after every change of
    screen (issue 302): on the first setting of each tab of Settings, on the
    button of a screen just left, on a PIN pad's first key and then its OK, on
    Carry on; and after the saver and the lock screen it is where it was."""
    walk.at("The ring after each change of screen")
    c = walk.c

    def ring() -> str:
        sel = walk.s["sel"]
        if sel < 0:
            return "(none)"
        return ("(header) " if walk.boxes[sel]["h"] else "") + walk.boxes[sel]["n"]

    def on(words: str, after: str):
        if not walk.wait(lambda: ring() == words or ring().startswith(words + ":"), 2.0):
            walk.fail(f"{after}: the ring is on {ring()!r}, not on {words!r}")

    walk.be("Admin", admin=True)
    walk.home()
    walk.choose("gear", True)
    if not walk.wait_screen("Settings"):
        walk.fail("the gear does not open Settings")
        return
    theme = re.search(r'value="([^"]+)"', c.ask("get theme"))
    on(f"< {theme.group(1)} >" if theme else "the theme", "Settings opened")
    for first in ("Beacon", "When idle", "Sound", "Change admin PIN"):
        c.press("tab")
        on(first, f"the tab with {first}")
    walk.choose("Change admin PIN")
    on("1", "the PIN pad opened")
    walk.go("5")
    c.press("ok", 0.12)
    on("5", "a digit of the PIN pressed")
    for _ in range(3):
        c.press("ok", 0.12)
    on("OK", "four digits pressed")
    walk.go("DEL")
    for left in ("three", "two", "one", "no"):
        c.press("ok", 0.12)
        c.settle(0.3)
        on("DEL", f"Delete, with {left} digits left")
    walk.choose("Back")
    on("Change admin PIN", "Back from the PIN pad")
    walk.admin_tab("Network")
    walk.choose("Network")
    if walk.wait_screen("Wi-Fi"):
        on("Scan Wi-Fi", "Wi-Fi opened")
        zone = next((n for n in walk.names(False) if n not in ("Scan Wi-Fi", "Back", "Sync now", "---", "Forget")
                     and not n.startswith("Auto time")), "")
        if zone and walk.choose(zone):
            walk.choose("Cancel")
            on(zone, "Cancel in the time zones")
        walk.choose("Back")
        on("Network", "Back from Wi-Fi to Settings")
    else:
        walk.fail("Network does not open Wi-Fi")

    walk.be("Guest")
    was = re.search(r'value="(\d+)"', c.ask("get saver"))
    for line in ("unlock 0000", "set idle saver", "set saver 30", "lock"):
        c.ask(line)

    def open_flags() -> bool:
        walk.home()
        for _, tiles in walk.pages():
            box = next((b for n, b in tiles if n == "Flags"), None)
            if box is not None:
                walk.choose(box)
                time.sleep(1.9)          # the splash, which goes on by itself
                c.settle(0.4)
                return walk.s["screen"] == "Flags"
        return False

    if open_flags():
        first = walk.s["sel"]
        c.press("ok", 0.12)              # the answer the ring came up on
        c.settle(3.0)
        if first < 0:
            walk.fail("Flags opened by keys with no ring")
        open_flags()
        on("Carry on", "a game left in the middle opened again")
        walk.choose("Carry on")
        c.settle(0.6)
        walk.wake()
        c.press("down")
        c.settle(0.3)
        here = walk.boxes[walk.s["sel"]]["b"] if walk.s["sel"] >= 0 else None
        if not walk.wait(lambda: walk.s["screen"] == "ScreenSaver", 60.0):
            walk.fail("no screen saver after 30 seconds")
        elif not walk.unlock():
            walk.fail("the console does not come back from the saver")
        elif not walk.wait(lambda: walk.s["sel"] >= 0 and walk.boxes[walk.s["sel"]]["b"] == here, 2.0):
            walk.fail(f"after the saver and the lock the ring is on {ring()!r}, not where it was ({here})")
        walk.home()
        walk.choose("lock", True)
        walk.wait_screen("Asleep")
        time.sleep(0.5)
        if walk.unlock() and not walk.wait(lambda: walk.s["sel"] >= 0 and not ring().startswith("(header)"), 2.0):
            walk.fail(f"locked by the padlock, the ring comes back on {ring()!r}")
    else:
        walk.fail("no Flags tile to open")
    for line in ("unlock 0000", f"set saver {was.group(1) if was else 120}", "set idle saver-then-sleep", "lock"):
        c.ask(line)
    walk.home()


def one_console(args) -> int:
    """The walk on a platform that has one console and no folder of its own to
    read (--on): the parts of it that ask for no more, in the same order. What
    the platform cannot do is left out by name, as everywhere."""
    kind = importlib.import_module("driver_" + args.on)
    began = time.monotonic()
    program = kind.start(args.binary)
    console = kind.Console(*program, log=args.program_log)
    print(f"  {console.platform}: started in {time.monotonic() - began:.0f} s", flush=True)
    walk = Walk(console, args.shots, console.tilts)
    if getattr(args, "games", None):
        walk.chosen = set(args.games.split(","))
    do, tail = walk.do, []
    # One word, or a list of them.
    asked = [args.only] if isinstance(args.only, str) else list(args.only or ())
    begun: list[tuple[str, int]] = []        # each section, and how many parts had run before it

    def want(section: str) -> bool:
        if section in asked:
            begun.append((section, len(do.took)))
        return section in asked
    try:
        do(walk.setup)
        if console.can("controls"):
            walk.home()
        if args.play:
            for app_id in args.play.split(","):
                walk.play_one(app_id)
        if want("guest"):
            walk.check("Launcher as Guest", walk.launcher_header)
            do(walk.header_controls)
            do(walk.games, "Guest")
            if walk.chosen is None or walk.chosen & {"trace", "cursive"}:
                do(check_hand_is_kept, walk, "Guest")
        if want("small"):            # as on the PC's small panel, which this one is
            do(check_ring_on_answers, walk)
            do(check_ring_while_computer_plays, walk)
            do(check_elements_squares, walk)
            do(check_answers_with_a_remote, walk)
            do(check_nearby_tab, walk)
            do(check_ring_after_changes, walk)
        if want("splash"):
            do(check_splash_by_keys, walk)
        if want("party"):
            do(walk.party)
            do(walk.party_play)
            do(walk.party_tile)
        if want("admin"):
            walk.be("Admin", admin=True)
            do(walk.settings)
            do.leave_out("sound_sets", "the PC's walk plays it; it has not been tried on this platform")
            do.leave_out("sound_edges", "the PC's walk plays it; it has not been tried on this platform")
            do(walk.admin_doors)
            do(walk.pin_every_time)
            do(walk.players)
            do(walk.edit_is_admins)
            do(walk.set_up_again, {})
            walk.be("Ann")
            do(walk.header_controls)
            do.leave_out("check_apps_given", "Ann's launcher is not opened tile by tile in this walk; Guest's is")
            do(walk.practises, "Ann")
            do(walk.own_theme, "Ann", 1)
            do(walk.no_edit, "Ann")
        begun.append(("", len(do.took)))
        do(walk.console_players)
        if "admin" in asked:
            walk.be("Admin", admin=True)   # before the wrong PINs, whose wait is the phones' too
        do(walk.console_gates, ("Ann",))   # last: it ends in the PIN's lockout
        if "admin" in asked:
            # Switched off as the administrator, and on again with what it has stored.
            stop(console, walk)
            again = args.program_log and args.program_log.with_suffix(".again.log")
            console = walk.c = kind.Console(*program, log=again)
            do(walk.after_restart)
            walk.be("Admin", admin=True)
            do(walk.idle_ends_admin)
            walk.be("Admin", admin=True)
            do(walk.idle_ends_a_theme)
            do(walk.reset_device, None)     # last: it leaves nothing to walk
    except (RuntimeError, OSError) as e:
        walk.fail(str(e))
    ran = {name for (name, before), (_, after) in zip(begun, begun[1:]) if after > before}
    for section in asked:
        if section != "setup" and section not in ran:
            walk.fail(f"--only {section} ran nothing here")
    do.leave_out("check_cards", "this walk is given no card with games on it")
    tail = stop(console, walk)
    do.never_asked()
    return finish(walk, tail)


def walked_nothing(walk: "Walk", sections):
    """Fail for every section that was asked for and ran nothing."""
    ran = {name for name, _ in walk.do.took}
    for section in sections:
        if AT_LEAST[section] not in ran:
            walk.where = "The walk"
            walk.fail(f"it was asked for {section!r} and ran none of it")


def finish(walk: "Walk", tail: list[str]) -> int:
    walk.do.report()
    if not walk.do.took:
        walk.fail("not one part was run, so this walk says nothing")
    print(f"\n{walk.checked} screens checked, {len(walk.failures)} failures")
    for f in walk.failures:
        print("  FAIL", f)
    if walk.failures:
        print("the program's last lines:")
        print("\n".join("    " + t[:200] for t in tail))
    return 1 if walk.failures else 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("binary", help="the program; with --on, what that platform's driver starts")
    ap.add_argument("--on", choices=sorted(p.stem[7:] for p in Path(__file__).parent.glob("driver_*.py")
                                           if p.stem != "driver_pc"),
                    help="walk another platform than the PC build, through its driver (tools/driver_<it>.py)")
    ap.add_argument("--play", metavar="IDS", help="with --on, only these games, by their ids and commas")
    ap.add_argument("--panel", default="1280x720")
    ap.add_argument("--port", type=int,
                    help="the remote page's port; by default a free one, chosen for this run")
    ap.add_argument("--shots", type=Path, help="keep a picture of every screen checked here")
    ap.add_argument("--only", choices=SECTIONS, action="append", help="one section; may be given again")
    ap.add_argument("--games", help="open only these games' tiles, by their ids and commas")
    ap.add_argument("--pose", help="BRAINO_POSE for the program: a motion sensor, so a rotation lock")
    ap.add_argument("--program-log", type=Path,
                    help="write every line the program prints here; with --fit, its [fit] lines too")
    ap.add_argument("--fit", action="store_true",
                    help="draw in a board's own fonts and log every text that does not fit where it is drawn "
                         "(BRAINO_TEXT=board, BRAINO_FIT_LOG=1)")
    ap.add_argument("--language", help="the language to walk in, once the setup is done, by its English name: Spanish")
    ap.add_argument("--apps", type=Path,
                    help="a folder of card games to put in the run's apps folder, for a build with card games on")
    args = ap.parse_args()
    titles = card_titles(args.apps) if args.apps else {}

    def want(*sections: str) -> bool:
        return args.only is None or bool(set(sections) & set(args.only))
    if args.shots:
        args.shots.mkdir(parents=True, exist_ok=True)
    if args.on:
        if args.games and (unknown := set(args.games.split(",")) - set(Walk(None, None, False).ids.values())):
            ap.error(f"no game called {', '.join(sorted(unknown))}")
        return one_console(args)
    # Folders of this run's own, beside the pictures when there are any so each
    # is moved rather than copied, and gone afterwards: what each console
    # stores, and the air between the two.
    with tempfile.TemporaryDirectory(prefix="braino-walk-", dir=args.shots) as tmp:
        data, beside, air = (Path(tmp) / name for name in ("console", "beside", "air"))
        for folder in (data, beside, air):
            folder.mkdir()
        for folder in titles:
            shutil.copytree(args.apps / folder, data / "apps" / folder)
        extra = {"BRAINO_BLE_LOOPBACK": str(air)}
        if args.fit:
            extra |= {"BRAINO_FIT_LOG": "1", "BRAINO_TEXT": "board"}
        console, walk, tail = None, Walk(None, args.shots, bool(args.pose)), []
        if walk.ids and not args.language:
            walk.tile_names = set(walk.ids) | set(titles.values()) | {"Expansions", "Group games"}
        if args.games:
            walk.chosen = set(args.games.split(","))
            unknown = walk.chosen - set(walk.ids.values())
            if unknown:
                ap.error(f"no game called {', '.join(sorted(unknown))}")
        do = walk.do
        if want(*(set(SECTIONS) - SMALL)):
            other = Console(args.binary, beside, "%dx%d" % SMALL_PANEL, extra=extra | {"BRAINO_HOST_COMMANDS": "1"})
            console = walk.c = do.driver = other
            try:
                # First and by itself, so that neither console is left alone long
                # enough to go idle while the other one is walked.
                do(walk.setup_upright)
                if want("setup") and (walk.chosen is None or "mixbag" in walk.chosen):
                    do(mixbag_upright, walk)
                console = Console(args.binary, data, args.panel, args.port, args.pose, args.program_log, extra)
                walk.c, walk.other = console, other
                do(walk.setup)
                stop(other, walk)
                walk.other = None
                if args.language:
                    for line in ("unlock 0000", "set language " + args.language, "lock"):
                        if not console.ask(line).startswith("ok"):
                            walk.fail(f"the console refused {line.split()[0]}: {console.reply!r}")
                    console.settle(0.4)
                walk.home()
                if want("guest"):
                    walk.check("Launcher as Guest", walk.launcher_header)
                    do(walk.header_controls)
                    do(walk.games, "Guest")
                    if titles and not args.games:
                        do(check_cards, walk, titles, "Guest")
                    if walk.chosen is None or walk.chosen & {"trace", "cursive"}:
                        do(check_hand_is_kept, walk, "Guest")
                if want("party"):
                    do(walk.party)
                    do(walk.party_play)
                    do(walk.party_tile)
                if want("admin", "admin-games", "player-games"):
                    walk.be("Admin", admin=True)
                if want("admin"):
                    do(walk.settings)
                    do(walk.sound_sets)
                    do(walk.sound_edges)
                    do(walk.admin_doors)
                    do(walk.pin_every_time)
                    do(walk.players)
                    do(walk.edit_is_admins)
                elif want("player-games"):        # else the players part has added Ann
                    add_ann(walk)
                if want("admin", "player-games"):
                    do(walk.set_up_again, titles)     # it gives Ann what check_apps_given looks for
                if want("admin-games"):
                    do(walk.games, "Admin")
                    if titles and not args.games:
                        do(check_cards, walk, titles, "Admin")
                if want("admin"):
                    do(walk.header_controls)      # locking ends the administrator's session
                    walk.check("Launcher after the lock screen", walk.launcher_header)
                if want("admin", "player-games"):
                    walk.be("Ann")
                if want("admin"):
                    do(walk.header_controls)
                if want("player-games"):
                    do(walk.games, "Ann")
                    if walk.chosen is None or walk.chosen & {"trace", "cursive"}:
                        do(check_hand_is_kept, walk, "Ann")
                    do(check_apps_given, walk)
                    if titles:
                        do(check_cards, walk, titles, "Ann")
                if want("admin"):
                    do(walk.practises, "Ann")
                    do(walk.own_theme, "Ann", 1)
                    do(walk.no_edit, "Ann")
                    walk.be("Guest")
                    do(walk.practises, "Guest")
                    do(walk.no_edit, "Guest")
                    walk.be("Admin", admin=True)
                    do(walk.console_players)
                    do(walk.console_gates, ("Ann",))   # last: it ends in the PIN's lockout
            except (RuntimeError, OSError) as e:
                walk.fail(str(e))
            finally:
                if console is not other:
                    other.kill()
            tail = stop(console, walk)
            # Once the program has stopped, what it kept; then the same data
            # folder started again, as a console is switched off and on.
            do(walk.guest_kept_nothing, data, want("admin"))
            if want("admin"):
                try:
                    console = Console(args.binary, data, args.panel, None, args.pose, extra=extra)
                    walk.c = console
                    do(walk.after_restart)
                    walk.be("Admin", admin=True)
                    do(walk.idle_ends_admin)
                    walk.be("Admin", admin=True)
                    do(walk.idle_ends_a_theme)
                    do(walk.reset_device, data)      # last: it leaves nothing to walk
                except (RuntimeError, OSError) as e:
                    walk.fail(str(e))
                tail = stop(console, walk) or tail
        if want(*SMALL):
            try:
                small = Path(tmp) / "small"
                small.mkdir()
                console = Console(args.binary, small, "%dx%d" % SMALL_PANEL,
                                  extra=extra | {"BRAINO_HOST_COMMANDS": "1"})
                walk.c, walk.admin, walk.pose = console, False, False
                do.driver = console
                walk.guest_told = False
                if want("small"):
                    do(check_notices, walk)
                    do(check_letters, walk)
                    do(check_letters_off, walk)
                    do(check_carry_on_upright, walk)
                    do(check_ring_on_answers, walk)
                    do(check_ring_while_computer_plays, walk)
                    do(check_elements_squares, walk)
                    do(check_answers_with_a_remote, walk)
                    do(check_progress, walk)
                    do(check_nearby_tab, walk)
                    do(check_ring_after_changes, walk)
                if want("splash") and (want("small") or set_up_as_admin(walk)):
                    do(check_splash_by_keys, walk)
            except (RuntimeError, OSError) as e:
                walk.fail(str(e))
            tail = stop(console, walk) or tail
        walked_nothing(walk, args.only or SECTIONS)
        return finish(walk, tail)


if __name__ == "__main__":
    sys.exit(main())
