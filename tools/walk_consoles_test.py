#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Start Braino as the consoles that lack something, and check it is missing.

One program serves every Linux and Android console, and what a console lacks
is in its profile (host/consoles/, host/android/consoles/). The rules have
host tests; the screens that ask them did not, so a screen that forgot to ask
would ship (issue 96). tools/walk_test.py walks every screen of a console
that turns and takes cards. This makes short starts of the others:

  * no profile: a console that turns, and takes cards in a build with card
    games on. It has everything the others are checked for not having, so a
    check that could never fail is found out here;
  * the Raspberry Pi Zero 2 W, whose only screen is a television. Its storage
    already holds Portrait and a half turn, as one kept from before its
    Settings lost the control. The setup asks no orientation, Settings offers
    none, the cable's console refuses both, it is drawn landscape and what
    was stored is still there. A game it does not play has a tile with no
    colour in it, which opens the table of what the game needs. Settings
    hides those games by keys and shows them again by a finger (issue 465):
    hidden, they are off the launcher, its letters and its search, a card's
    game among them on the RG40XX V, and still ticked in the players' lists.
    The start with no profile plays them all and is offered no such button;
  * the Anbernic RG40XX V, on a panel of its size. No emulator has that
    machine, so this is the test of it: its card holds the same program,
    built for its processor. Its screen turns, and the five games it does not
    play are dimmed;
  * the Meta Portal+, with --apps: it takes no cards. No page of the tour
    speaks of them, Expansions is on no launcher and in no player's list, the
    card's game is nowhere and About has no page about them;
  * a console in use that has just been given this program, with players and
    nothing stored of a setup, a volume or a brightness. It is asked nothing,
    its administrator is offered the tour, and it is as loud and as bright as
    it was. Every start above is a new console's and begins at medium sound
    and medium brightness -- but under a television at the whole brightness,
    because the light of that screen is the television's own;
  * a computer that is on Wi-Fi through its own system, with no network
    chosen in Braino, as a tablet can be too. The radio is
    phone_guard_test.py's, which only pretends. The setup's Wi-Fi step says
    Connected and Next goes on; while that network is away, Next is dimmed;
  * a console Android will not let listen, by a stand-in (BRAINO_HEAR): its
    location off, set to a kind it does not have, or Braino without the
    permission (issue 437). The setup's Nearby step, Settings' Nearby tab and
    Nearby each say why and have the one button, which leads where it says,
    and all of it goes by itself once nothing is in the way. The permission is
    asked when Nearby is switched on, and never before.

Each start goes through the setup by the remote's keys, and counts the
presses, which may be no more than SETUP_PRESSES says (issue 157).

With --apps the setups of the consoles that take a card give a player its
games, one by one, before any launcher has been up, and that player has them
after it; the first start's card goes in while that list is open. That
start also reads what About and Expansions tell the
player then, and once the games are taken away.

And, with a stand-in for the program, the start of tools/walk_test.py's own
Console: a program that dies is reported at once, and one that serves another
port than it was asked for is stopped and started again.

Run it in Linux or WSL on a test build of host/, as walk_test.py is:

    python3 tools/walk_consoles_test.py build/walk/braino
    python3 tools/walk_consoles_test.py build/cards/braino --apps out/apps

Exit status 1 if anything failed; every failure is listed at the end.
"""

from __future__ import annotations

import argparse
import re
import shutil
import struct
import sys
import tempfile
import time
from pathlib import Path

import walk_test
from phone_guard_test import pretend_radio
from walk_test import Console, Walk, card_titles, stop

ROOT = Path(__file__).resolve().parent.parent
PANEL = "1280x720"
PI = ROOT / "host" / "consoles" / "raspberrypi-zero-2-w.conf"
RG40 = ROOT / "host" / "consoles" / "anbernic-rg40xx-v.conf"
PORTAL = ROOT / "host" / "android" / "consoles" / "meta-portal-plus.conf"
WAYS_UP = ("Landscape", "Portrait", "Landscape 180", "Portrait 180")
# SetupFlow.h's steps, by the numbers they are stored under.
ORIENTATION, WIFI, SOUND, GAMES, NEARBY, TOUR = 3, 6, 8, 11, 12, 14
STORED_KEYS = ("layoutMode", "screenFlip")
# What a console in use has not stored when it is given this program: the
# setup's step, which came later, and the two levels nobody ever changed.
NEVER_STORED = ("setupStage", "sndVol", "bright")
UNPLAYABLE = "Unplayable games: "
# The tour's first page where a tile is dimmed, and where none is: with those
# games hidden, "every game has a tile" would not be true.
EVERY_TILE, ANY_TILE = "Every game has a tile.", "Press a game's tile to play it."     # Settings' button for the games not played here
# What each place says of games from a card, and says nowhere else.
TOUR_CARDS = ("Expansions lists what a card brought.", "A card's games start unticked.")
ABOUT_CARDS = "Games from a card"
# The most presses of the remote's keys the setup may take from its first
# screen to its last, going on by its own button each time, by start and
# whether it takes cards: issue 157 brought them from 39 and 38 down to 27
# and 26. Each ceiling is that count and five more, because a press can be
# lost or sent again on a slow runner and the walk's wake() presses Down
# while a named control is still being waited for; the 39 and 38 of before
# are still well over it. A start not listed -- the ones with card games
# on -- is counted and said, and not yet held. A change that needs more
# says why here, with the new number.
SETUP_PRESSES = {("no profile", False): 27 + 5, ("Raspberry Pi", False): 26 + 5}


# The games a console does not play (test/host/game_needs_test.cpp).
DIMMED = {PI: ("Maze", "Whack"), RG40: ("Maze", "Whack", "Trace", "Cursive", "Crossword")}


def pixels(picture: Path, box: list, laid_out: tuple[int, int]) -> list[list[bytes]]:
    """A box of the screen, as its rows in a 24- or 32-bit BMP of the panel,
    which is a whole number of times the size the screen is laid out at."""
    data = picture.read_bytes()
    start, = struct.unpack_from("<I", data, 10)
    width, height = struct.unpack_from("<ii", data, 18)
    size = struct.unpack_from("<H", data, 28)[0] // 8
    stride = (width * size + 3) // 4 * 4
    scale = max(1, min(width // laid_out[0], abs(height) // laid_out[1]))
    left, top = (width - laid_out[0] * scale) // 2, (abs(height) - laid_out[1] * scale) // 2
    rows = []
    for y in range(top + box[1] * scale, top + box[3] * scale):
        row = start + (height - 1 - y if height > 0 else y) * stride
        rows.append([data[row + x * size:row + x * size + 3]
                     for x in range(left + box[0] * scale, left + box[2] * scale)])
    return rows


def coloured(rows: list[list[bytes]]) -> int:
    """How many pixels of a tile are not a grey, in from its edge by an eighth
    of its height: outside its round corners is the launcher's ground."""
    edge = len(rows) // 8
    return sum(max(p) - min(p) > 8 for row in rows[edge:-edge] for p in row[edge:-edge])


class Start(Walk):
    """One console: what it has, and the walk of the screens that depend on it."""

    def __init__(self, console: Console, shots: Path | None, name: str, turns: bool, cards: bool, titles: dict[str, str]):
        super().__init__(console, shots)
        self.name, self.turns, self.cards, self.titles = name, turns, cards, titles
        self.unplayed: tuple[str, ...] = ()   # the games it does not play
        self.put_card_in = None   # called once the list of games is open: the card comes then

    def at(self, where: str):
        super().at(f"{self.name}: {where}")

    # ------------------------------------------------------------ what it says
    def said(self) -> str:
        """Everything drawn since listen(), as one line: a sentence the
        screen wrapped is whole again."""
        return " ".join(" ".join(self.c.words).split())

    def listen(self):
        self.c.words.clear()

    def expect(self, there: bool, want: bool, what: str):
        if there != want:
            self.fail(f"{what} is {'missing' if want else 'there'}")

    def cable(self, *lines: str):
        """Commands that need the PIN, each of which has to be taken."""
        for line in ("unlock 0000", *lines, "lock"):
            if not self.c.ask(line).startswith("ok"):
                self.fail(f"the console refused {line!r}: {self.c.reply!r}")

    # -------------------------------------------------------------- the setup
    def setup(self):
        """The setup to its end, by its button to go on, with a second player
        added over the cable for the lists of games."""
        self.at("the setup")
        if not self.wait_screen("Setup", limit=walk_test.START_WAIT):
            return
        # The screen that cannot be turned is a television, lit by itself.
        self.levels("on a new console", brightness="62" if self.turns else "100")
        self.cable("profile-add Ann")
        met: set[int] = set()
        tour = ""
        pressed = {"n": 0, "counting": True}
        plain = self.c.press

        def press(key, hold=0.07):
            pressed["n"] += pressed["counting"]
            return plain(key, hold)
        self.c.press = press
        for _ in range(60):
            step = self.step()
            if step == GAMES and step not in met:
                pressed["counting"] = False   # giving Ann her games is the check's, not the setup's
                self.anns_games()
                pressed["counting"] = True
                self.where = f"{self.name}: the setup"
            met.add(step)
            go_on = next((n for n in ("Start", "Next", "Keep 0000", "Yes", "Finish", "Done", "Skip")
                          if self.find(n) >= 0), None)
            self.listen()
            if not go_on or not self.choose(go_on) or self.s["screen"] != "Setup":
                break
            if self.step() == TOUR:
                tour += " " + self.said()
        self.c.press = plain
        if self.s["screen"] == "Setup":
            self.fail(f"it does not end (on step {self.step()}, with {self.names()})")
        most = SETUP_PRESSES.get((self.name, self.cards))
        print(f"  the setup took {pressed['n']} presses"
              f"{f' (at most {most})' if most is not None else ''}", flush=True)
        if most is not None and pressed["n"] > most:
            self.fail(f"the setup took {pressed['n']} presses of the remote's keys, more than {most}")
        self.expect(ORIENTATION in met, self.turns, "the step about which way up the screen is")
        self.expect(GAMES in met, True, "the step about the players' games")
        if (EVERY_TILE if self.unplayed else ANY_TILE) not in tour:
            self.fail(f"the tour's own words were not read ({tour[:200]!r})")
        for words in TOUR_CARDS:
            self.expect(words in tour, self.cards, f"{words!r} in the tour")
        if not self.cards:
            self.expect("Expansions" in tour, False, "Expansions in the tour")

    def in_use(self):
        """Players, and none of NEVER_STORED: no question is asked, and
        neither the sound nor the light has changed under anybody."""
        self.at("its first start with this program")
        if not self.wait_screen("Profiles", limit=walk_test.START_WAIT):
            return
        if self.step() != 0:
            self.fail(f"it is to be set up like a new one: {self.c.reply!r}")
        self.levels("with neither ever set", volume="85", brightness="100")
        self.listen()
        self.choose("Admin")
        self.pin("0000")
        self.wait_screen("Launcher")
        self.expect(self.wait(lambda: "Press here for a tour." in self.said()), True,
                    "the administrator's offer of the tour")

    def on_wifi_already(self, joined: Path):
        """On a network while the file `joined` is there, and none chosen in
        Braino. Being connected is something to go on with, and what the step
        says and what its Next does change together. The step after it is the
        sound: the clock is the system's, so no time zone is asked."""
        self.at("the setup's Wi-Fi step")
        if not self.wait_screen("Setup", limit=walk_test.START_WAIT):
            return
        for _ in range(10):
            if self.step() == WIFI:
                break
            self.listen()
            self.choose(next((n for n in ("Start", "Keep 0000") if self.find(n) >= 0), "Next"))
        for on, says in ((True, "Connected"), (False, "No network yet"), (True, "Connected")):
            if self.step() != WIFI:
                self.fail(f"not on the Wi-Fi step (on step {self.step()}, with {self.names()})")
                return
            joined.touch() if on else joined.unlink()
            self.wait(lambda: says in self.said() and (self.find("Next") >= 0) == on, 15)
            self.expect(says in self.said(), True, repr(says))
            self.asking(WIFI, answered=on)
            self.listen()
            self.c.press("next")
            if self.step() != (SOUND if on else WIFI):
                self.fail(f"{says!r}, and the page key leads to step {self.step()}")
            elif on:
                self.choose("Back")

    def not_heard(self, answer: Path):
        """`answer` holds what Android would say: see HostHearNearby.cpp."""
        self.at("the setup's Nearby step, with location off")
        if not self.wait_screen("Setup", limit=walk_test.START_WAIT):
            return
        for _ in range(20):
            if self.step() == NEARBY:
                break
            self.choose(next((n for n in ("Start", "Keep 0000", "Yes", "Next") if self.find(n) >= 0), "Skip"))
        if self.step() != NEARBY:
            self.fail(f"not on the Nearby step (on step {self.step()}, with {self.names()})")
            return
        asked = "[hear] asked for the permission"
        opened = "[hear] opened the location page"

        def count(line: str) -> int:
            return sum(line in said for said in self.c.lines)

        def says(why: str, words: str, button: str | None):
            """Within a few seconds of `answer` changing."""
            self.listen()
            answer.write_text(why, encoding="utf-8")
            there = self.wait(lambda: words in self.said() and all(
                (self.find(b) >= 0) == (b == button) for b in ("Location settings", "Allow listening")), 15)
            if not there:
                self.fail(f"with {why or 'nothing'} in the way it says {self.said()[-200:]!r}, with {self.names()}")

        def press(button: str, line: str):
            before = count(line)
            if not self.choose(button) or not self.wait(lambda: count(line) > before, 5):
                self.fail(f"{button} does not lead anywhere")

        off = "Android needs its location switched on before an app may listen for other consoles."
        kind = "a kind this device does not have."
        permission = "Android needs you to allow location before an app may listen for other consoles."
        self.expect("Location settings" in self.names(), False, "the button before Nearby is switched on")
        self.listen()
        self.choose("On")
        self.expect(self.wait(lambda: off in self.said() and "Braino never reads where you are." in self.said(), 15),
                    True, "why it cannot hear")
        press("Location settings", opened)
        says("kind", kind, "Location settings")
        self.expect(count(asked) > 0, False, "a question about a permission it has")
        says("", "Anyone in range can see which game is open", None)
        self.choose("Off")
        answer.write_text("permission", encoding="utf-8")
        time.sleep(1.5)
        self.expect(count(asked) > 0, False, "Android's question before Nearby is switched on")
        self.choose("On")
        self.expect(self.wait(lambda: count(asked) == 1, 5), True, "Android's question once Nearby is switched on")
        says("permission", "", "Allow listening")
        press("Allow listening", asked)

        self.cable("set setup done")
        self.be("Admin", admin=True)
        self.at("Settings' Nearby tab, with location off")
        if not self.admin_tab("Who is here"):
            self.fail("Settings has no Nearby tab")
            return
        says("location", off, "Location settings")
        self.c.shot(f"{self.name}, Settings", self.shots)
        press("Location settings", opened)
        says("permission", permission, "Allow listening")
        says("", "Beacon lets consoles in the room see this one.", None)
        answer.write_text("location", encoding="utf-8")
        self.listen()
        if not (self.choose("Who is here") and self.wait_screen("Nearby")):
            self.fail("Who is here does not open Nearby")
            return
        self.at("Nearby, with location off")
        self.expect(self.wait(lambda: "No, location is off" in self.said() and off in self.said(), 15), True,
                    "that it cannot hear, and why")
        self.c.shot(f"{self.name}, Nearby", self.shots)
        press("Location settings", opened)
        self.listen()
        answer.write_text("", encoding="utf-8")
        self.expect(self.wait(lambda: "Yes" in self.said() and self.find("Location settings") < 0, 15), True,
                    "that it listens again, by itself")
        self.not_for_a_player(answer, off, count)

    def give(self, player: str, app: str) -> bool:
        """The administrator ticks an app in a player's list in Profiles: the
        console's `game` knows the games alone."""
        self.be("Admin", admin=True)
        pencil = self.pencil(player) if self.picker() else None
        if pencil is None:
            self.fail(f"no pencil beside {player} ({self.names()})")
            return False
        self.choose(pencil)
        self.edit_pin()
        self.choose("Games")
        for _ in range(30):
            # A tick's box has no words in it: they are beside it, drawn in
            # the boxes' order, and the last of them before Prev.
            ticks = sorted((x["b"] for x in self.boxes if not x["n"] and not x["h"]), key=lambda at: at[1])
            words = self.c.words[:]
            last = len(words) - 1 - words[::-1].index("Prev") if "Prev" in words else 0
            rows = words[max(0, last - len(ticks)):last]
            if app in rows and len(rows) == len(ticks):
                self.choose(ticks[rows.index(app)])
                self.home()
                return True
            self.listen()
            if not self.choose("Next") or not self.wait(lambda: "Prev" in self.c.words, 3):
                break
        self.fail(f"no {app} in {player}'s list")
        return False

    def not_for_a_player(self, answer: Path, off: str, count):
        """Android's location page leads on to all of its settings, and Nearby
        can be given to any player: Ann reads what is wrong and who can put it
        right, and no press of Ann's reaches Android. The administrator's, on
        the same screen, do."""
        mend = "The administrator can put this right in Settings."
        asked = "[hear] asked for the permission"
        opened = "[hear] opened the location page"
        spots = {}

        def in_the_way(why: str, words: str, button: str, admin: bool):
            """The first of the two draws the line for a player; the second
            leaves it standing, so it is not said again."""
            self.listen()
            answer.write_text(why, encoding="utf-8")
            there = self.wait(lambda: words in self.said() and (self.find(button) >= 0) == admin
                              and (mend in self.said() or why != "location" if not admin
                                   else mend not in self.said()), 15)
            if not there:
                self.fail(f"with {why} in the way it says {self.said()[-200:]!r}, with {self.names()}")

        def switch():
            """Nearby off and on again, by the screen's own switch."""
            for now, then in (("On", "Off"), ("Off", "On")):
                self.choose(f"Sharing: {now}")
                self.expect(self.wait(lambda: self.find(f"Sharing: {then}") >= 0, 5), True, f"Sharing: {then}")

        self.cable("profile-add Ann")
        if not self.give("Ann", "Nearby"):
            return
        for player, admin in (("Admin", True), ("Ann", False)):
            answer.write_text("", encoding="utf-8")
            self.be(player, admin=admin)
            for _, tiles in self.pages():
                tile = next((box for name, box in tiles if name == "Nearby"), None)
                if tile is not None:
                    self.choose(tile)
                    break
            if not self.wait_screen("Nearby"):
                self.fail(f"no tile opens Nearby for {player}")
                return
            self.at(f"Nearby as {player}, with location off")
            before = count(asked), count(opened)
            for why, words, button in (("location", off, "Location settings"),
                                       ("permission", "Android needs you to allow location", "Allow listening")):
                in_the_way(why, words, button, admin)
                if admin and self.find(button) >= 0:
                    spots[button] = self.boxes[self.find(button)]["b"]
                    self.choose(button)
                    self.c.settle(0.5)
                elif button in spots:
                    self.press_box("touch", spots[button])
                    self.c.settle(0.5)
            self.c.shot(f"{self.name}, Nearby as {player}", self.shots)
            switch()
            self.c.settle(1.0)
            got = count(asked) - before[0], count(opened) - before[1]
            want = (2, 1) if admin else (0, 0)
            if got != want:
                self.fail(f"Android's question came up {got[0]} times and its location page {got[1]}, not {want}")

    def anns_games(self):
        """The list Ann's games are given from, one by one. About is ticked,
        and Expansions where there is one, for tells(), and every game of the
        card's: a new console has had no launcher yet, so the setup looks for
        the card itself (issue 108)."""
        self.where = f"{self.name}: a player's list of games"
        rows = sorted((b["b"] for b in self.boxes if re.fullmatch(r"\d+ of \d+", b["n"])), key=lambda b: b[1])
        if len(rows) != 2:
            self.fail(f"not two players to choose games for ({self.names()})")
            return
        self.choose(rows[1])
        self.choose("One by one")
        if self.put_card_in:
            self.put_card_in()
            if not self.wait(lambda: any(l.startswith("[wasm] shelf: ") and l.endswith("for the setup")
                                         for l in self.c.lines), 15):
                self.fail("a card put in while the list is open is not seen")
            self.c.settle(0.5)
        listed: set[str] = set()
        for _ in range(30):
            page = self.names(False)
            listed.update(page)
            for app in ("About", "Expansions", *self.titles.values()):
                if self.find(app) >= 0:
                    self.choose(app)
                    # A game from a card that Braino has not signed asks first.
                    self.expect(self.find("Give it") >= 0, app in self.titles.values(),
                                f"the question before {app} is given")
                    if self.find("Give it") >= 0:
                        self.choose("Give it")
            if self.find(">") < 0 or not self.choose(">") or self.names(False) == page:
                break
        self.expect("About" in listed, True, "About in a player's list")
        for title in ("Expansions", *self.titles.values()):
            self.expect(title in listed, self.cards, f"{title} in a player's list")
        self.choose("Back")
        self.choose("Back")

    # ------------------------------------------------------------- the screens
    def open_app(self, title: str) -> bool:
        """The app called `title`, from its tile. The apps come after the
        games, so from the last page back."""
        self.home()
        pages = [tiles for _, tiles in self.pages()]
        for number, tiles in enumerate(reversed(pages)):
            if number:
                self.c.press("prev")
                self.c.settle(0.25)
            for name, box in tiles:
                # About's icon is an i, and that is its tile's first word.
                if name not in (title, "i"):
                    continue
                self.listen()
                self.choose(box)
                if not self.wait(lambda: self.s["screen"] != "Launcher"):
                    self.fail(f"{title}'s tile does not open it")
                    return False
                if self.s["screen"] == title:
                    return True
                self.home()
        self.fail(f"no tile opens {title}")
        return False

    def about(self) -> str:
        """All About says, to its last screen."""
        self.where = f"{self.name}: About"
        if not self.open_app("About"):
            return ""
        out = self.said()
        for _ in range(60):
            at = re.findall(r"\b(\d+)/(\d+)\b", self.said())
            if at and at[-1][0] == at[-1][1]:
                self.c.shot(f"{self.name}, About", self.shots)
                self.home()
                return out
            self.listen()
            self.choose("Next")
            out += " " + self.said()
        self.fail("About's counter never came to its last screen")
        self.home()
        return out

    def screens(self):
        """The administrator's: Settings' orientation, the cable's, the way
        the launcher is drawn, and About's page about cards."""
        self.be("Admin", admin=True)
        self.at("Settings")
        self.choose("gear", True)
        if self.wait_screen("Settings"):
            seen: list[str] = []
            for _ in range(sum(n == "tab" for n in self.names())):
                seen += self.names(False)
                self.c.press("tab")
            if not any(n.startswith("Light: ") for n in seen):
                self.fail(f"Settings' controls were not read ({seen})")
            self.expect(any(n.strip("< >") in WAYS_UP for n in seen), self.turns, "the orientation control")
            self.expect(any(n.startswith(UNPLAYABLE) for n in seen), bool(self.unplayed), "the games it cannot play")
            self.c.shot(f"{self.name}, Settings", self.shots)
        self.home()
        if not self.turns:
            self.never_turned()
        words = self.about()
        if "What the radios do" not in words:
            self.fail(f"About's own words were not read ({words[:200]!r})")
        self.expect(ABOUT_CARDS in words, self.cards, "About's page about games from a card")
        said = self.launcher_says()
        for title in ("Expansions", *self.titles.values()):
            self.expect(title in said, self.cards, f"{title} on the administrator's launcher")
        if not self.unplayed:
            self.unlock()
            if not self.c.ask("set unplayable hidden").startswith("err refused"):
                self.fail(f"a console that plays every game takes a setting for the others: {self.c.reply!r}")
            self.c.ask("lock")
        if not self.cards and self.titles:
            self.at("giving a player a game from a card, over the cable")
            self.unlock()
            for folder in self.titles:
                if self.c.ask(f"game 1 {folder} on unsigned") != "err range unknown game id":
                    self.fail(f"{folder} is not unknown to the console: {self.c.reply!r}")
            self.c.ask("lock")

    def launcher_says(self) -> str:
        """Every word on the launcher that is up, from its first page to its
        last. Expansions is the last app of all, so a walk that stopped short
        would find it missing for nothing: the page number has to have
        reached its end, and About, near it, to have been read."""
        self.home()
        self.at("the launcher's words")
        self.listen()
        for _ in self.pages():
            pass
        said = self.said()
        pages = re.findall(r"\b(\d+)/(\d+)\b", said)
        if "About" not in said or not any(at == last for at, last in pages):
            self.fail(f"the launcher was not read to its last page (pages {pages}, {said[-200:]!r})")
        return said

    def unlock(self):
        """The cable's PIN. Without it every command is refused, which would
        pass for the refusal a check is after."""
        if not self.c.ask("unlock 0000").startswith("ok"):
            self.fail(f"the console was not unlocked: {self.c.reply!r}")

    def never_turned(self):
        """A screen that cannot turn is landscape whatever is stored."""
        self.at("the orientation it was stored with")
        for ask, want in (("get layout", 'value="horizontal"'), ("get flip", 'value="off"')):
            if want not in self.c.ask(ask):
                self.fail(f"{ask} answered {self.c.reply!r}")
        self.unlock()
        for line in ("set layout vertical", "set layout horizontal", "set flip on", "set flip off"):
            if not self.c.ask(line).startswith("err refused"):
                self.fail(f"{line!r} was not refused: {self.c.reply!r}")
        self.c.ask("lock")
        drawn = [m for line in self.c.lines for m in re.findall(r"^\[launcher\] (\d+)x(\d+)", line)]
        if not drawn or any(int(w) <= int(h) for w, h in drawn):
            self.fail(f"the launcher was not drawn landscape ({drawn})")

    # ------------------------------------------------------- what a player reads
    def tells(self, titles: dict[str, str]):
        """About's count of the games given, and what an empty Expansions
        says, to a player with every one of the card's, given in the setup,
        and then with none."""
        self.be("Ann")
        self.at("a player given the card's games in the setup")
        words = self.about()
        self.where = f"{self.name}: About, to a player given the card's games in the setup"
        want = f"Now: {len(titles)} game{'' if len(titles) == 1 else 's'} given to players"
        if want not in words:
            self.fail(f"it does not say {want!r} ({self.about_line(words)!r})")
        self.where = f"{self.name}: Expansions, to a player given the card's games in the setup"
        if self.open_app("Expansions"):
            words = self.said()
            for title in titles.values():
                self.expect(title in words, True, repr(title))
            self.expect("No games to show here" in words, False, "'No games to show here'")
        self.home()
        self.at("taking the card's games from a player")
        self.cable(*(f"game 1 {folder} off" for folder in titles))
        self.at("a player with no games from the card")
        words = self.about()
        self.where = f"{self.name}: About, to a player with no games from the card"
        if "Now: none here to play" not in words:
            self.fail(f"it does not say there are none here to play ({self.about_line(words)!r})")
        self.where = f"{self.name}: Expansions, to a player with no games from the card"
        if self.open_app("Expansions"):
            words = self.said()
            self.c.shot("Expansions, empty", self.shots)
            for want in ("No games to show here", "Is the card in? Ask the administrator."):
                self.expect(want in words, True, repr(want))
            for title in titles.values():
                self.expect(title in words, False, f"{title!r}, which was taken from this player,")
        self.be("Admin", admin=True)
        self.at("the administrator, with the card's games given to nobody")
        words = self.about()
        if f"Now: {len(titles)} from a card, {len(titles)} waiting" not in words:
            self.fail(f"About does not tell the administrator how many wait ({self.about_line(words)!r})")

    def dimmed(self, unplayed: tuple[str, ...]):
        """A game this console does not play: its name, then a table of what
        it needs with a heading over each column, what is missing first, then
        where it does play (issue 147)."""
        self.home()
        self.at("a dimmed game's page")
        for _, tiles in self.pages():
            box = next((b for n, b in tiles if n == "Maze"), None)
            if box:
                break
        else:
            self.fail("Maze has no tile")
            return
        self.no_colour(box, next(b for n, b in tiles if not n.startswith(unplayed)))
        self.listen()
        self.choose(box)
        if not self.wait(lambda: self.s["screen"] != "Launcher" and self.find("OK") >= 0):
            self.fail("Maze's tile does not open the page")
        self.c.settle(0.3)
        words, at = self.said(), 0
        for want in ("Maze cannot be played on this console.", "This game needs", "This console has it",
                     "Dragging with a finger No", "A fast screen Yes",
                     "You can play it on: A touchscreen console"):
            found = words.find(want, at)
            self.expect(found >= 0, True, f"{want!r} in its place")
            at = max(at, found)
        self.expect("Raspberry Pi" in words, False, "a console that does not play it")
        self.c.shot(f"{self.name}, Maze", self.shots)
        self.choose("OK")
        if not self.wait_screen("Launcher"):
            self.fail("OK does not go home")

    # --------------------------------------------- those games hidden, issue 465
    def rail(self) -> list[dict]:
        """The stops beside the tiles: the search, the letters and the apps'."""
        right = max(box[2] for _, box in self.tiles())
        return [b for b in self.boxes if not b["h"] and b["b"][0] > right and b["n"] not in ("Prev", "Next")]

    def listed(self) -> tuple[list[str], int, list[str]]:
        """The launcher's tiles in their order, its pages and its letters."""
        names, pages = [], 0
        for _, tiles in self.pages():
            names += [n for n, _ in tiles]
            pages += 1
        return names, pages, sorted(b["n"] for b in self.rail() if b["n"])

    def switch_unplayable(self, way: str, now: str, then: str) -> bool:
        """Settings' button pressed once, by the remote or by a finger."""
        self.home()
        self.choose("gear", True)
        if not self.wait_screen("Settings") or self.find(f"{UNPLAYABLE}{now}") < 0:
            self.fail(f"Settings has no {UNPLAYABLE}{now} ({self.names(False)})")
            return False
        self.press_box(way, self.boxes[self.find(f"{UNPLAYABLE}{now}")]["b"])
        if not self.wait(lambda: self.find(f"{UNPLAYABLE}{then}") >= 0, 5):
            self.fail(f"by {way}, the button does not go from {now} to {then} ({self.names(False)})")
            return False
        self.c.shot(f"{self.name}, Settings, {then}", self.shots)
        if f'value="{then.lower()}"' not in self.c.ask("get unplayable"):
            self.fail(f"after {then}, the cable reads {self.c.reply!r}")
        return True

    def reset_lets_go(self):
        """Reset device, pressed once, asks to be pressed again. A press on any
        button beside it is not that, and takes the question away."""
        self.home()
        self.choose("gear", True)
        for label in ("Light: ", "Letter search: ", UNPLAYABLE):
            for _ in range(2):                  # there, and back to what it was
                self.choose("Reset device")
                if not self.wait(lambda: self.find("Tap to ERASE") >= 0, 5):
                    self.fail(f"Reset device does not ask for a second press ({self.names(False)})")
                    return
                name = next((n for n in self.names(False) if n.startswith(label)), None)
                if name is None or not self.choose(name):
                    self.fail(f"Settings has no {label} ({self.names(False)})")
                    return
                if not self.wait(lambda: self.find("Reset device") >= 0 and self.find(name) < 0, 5):
                    self.fail(f"after a press on {name}, Reset device still waits for the second "
                              f"press, or {name} did not change ({self.names(False)})")
                    return
        self.home()

    def tour_while_hidden(self):
        """The tour's first page says nothing of tiles that are not there."""
        self.home()
        self.choose("gear", True)
        self.at("the tour while they are hidden")
        for _ in range(5):                      # Admin is the last tab
            if self.find("Take the tour") >= 0:
                break
            self.c.press("tab")
            self.c.settle(0.3)
        self.listen()
        if not self.choose("Take the tour") or not self.wait_screen("Setup"):
            self.fail(f"Settings does not open the tour ({self.names(False)})")
            return
        said = ""
        for _ in range(4):                      # the group games' page may come first
            self.c.settle(0.4)
            said = self.said()
            if ANY_TILE in said or EVERY_TILE in said or not self.choose("Next"):
                break
        self.c.shot(f"{self.name}, tour, hidden", self.shots)
        self.expect(ANY_TILE in said, True, "the tour's words about a tile")
        self.expect(EVERY_TILE in said, False, "'every game has a tile', with some hidden,")
        self.choose("End tour")
        self.c.settle(0.5)
        self.be("Admin", admin=True)

    def search_finds(self, words: str) -> list[str]:
        """What the launcher's search has beside its keypad for these words."""
        for _ in self.pages():
            break
        self.choose(min((b["b"] for b in self.rail() if not b["n"]), key=lambda box: (box[0], box[1])))
        if not self.wait_screen("Search") or not walk_test.search_type(self, words):
            return ["no search"]
        self.c.settle(0.4)
        found = [b["n"] for b in self.boxes if not b["h"] and b["n"] not in walk_test.KEYPAD_KEYS]
        self.home()
        return found

    def hidden(self, apps: Path | None):
        """The games it does not play, hidden and shown again. `apps` is a
        watched card's folder, for a game of its own that is not played here."""
        self.at("the games it cannot play, hidden")
        unplayed = self.unplayed
        if apps is not None:
            made = apps / "quickcard"
            shutil.copytree(apps / next(iter(self.titles)), made)
            told = (made / "game.txt").read_text(encoding="utf-8")
            told = re.sub(r"(?m)^id = .*$", "id = quickcard", told)
            told = re.sub(r"(?m)^title = .*$", "title = Quick Card", told)
            (made / "game.txt").write_text(told + "needs = quick-taps\n", encoding="utf-8")
            unplayed += ("Quick Card",)
            self.home()
            both = f"[wasm] shelf: {len(self.titles) + 1} app(s)"
            if not self.wait(lambda: any(l.startswith(both) for l in list(self.c.lines)), 20):
                self.fail("the card's new game is not seen")
            self.c.settle(1.0)

        from app_registry_parser import playable_apps, system_apps
        titles = {a.id: a.title for a in playable_apps() + system_apps()}

        def title(name: str) -> str:
            """A tile is named by the first words on it, and some icons are letters."""
            return titles.get(self.ids.get(name), name)

        def gone(name: str) -> bool:
            return title(name).startswith(unplayed)
        def lists() -> str:
            """The games left out of the player's list, by the cable."""
            self.unlock()
            said = self.c.ask("games 1")
            self.c.ask("lock")
            return said
        ticks = lists()
        if not ticks.startswith("ok"):
            self.fail(f"the player's list is not read: {ticks!r}")
        names, pages, letters = self.listed()
        if sum(map(gone, names)) != len(unplayed):
            self.fail(f"not a dimmed tile each for {unplayed} on the launcher: {names}")
        if self.search_finds("maze") != ["Maze"]:
            self.fail("the search does not find a dimmed game")
        if not self.switch_unplayable("keys", "Dimmed", "Hidden"):
            return
        fewer, less, left = self.listed()
        if fewer != [n for n in names if not gone(n)]:
            self.fail(f"hidden, the launcher has {fewer}, and had {names}")
        self.expect(less < pages or len(unplayed) < 6, True, "a page fewer")
        want = sorted({title(n)[0] for n in fewer[:list(map(title, fewer)).index("About")]})     # the games
        if left != want:
            self.fail(f"hidden, the letters are {left}, and the games begin with {want}")
        for letter in left:
            for _ in self.pages():
                break
            self.choose(letter)
            if not self.wait(lambda: any(title(n).startswith(letter) for n, _ in self.tiles()), 3):
                self.fail(f"hidden, {letter} leads to no game that begins with it")
        self.home()
        self.c.shot(f"{self.name}, launcher, hidden", self.shots)
        if self.search_finds("maze"):
            self.fail("the search finds a hidden game")
        self.at("what is said while they are hidden")
        if lists() != ticks:
            self.fail(f"hiding them changed the player's ticks: {ticks!r}, and now {self.c.reply!r}")
        if apps is not None:
            # Braino has not signed it: the question is asked where a game is
            # given, on the launcher or not, and given it is still not there.
            self.unlock()
            for line, want in (("on", "err unsigned"), ("on unsigned", "ok"), ("off", "ok")):
                if not self.c.ask(f"game 1 quickcard {line}").startswith(want):
                    self.fail(f"hidden, `game 1 quickcard {line}` answers {self.c.reply!r}, not {want}")
                if line == "on unsigned" and "Quick Card" in self.listed()[0]:
                    self.fail("given while hidden, the card's game is on the launcher")
            self.c.ask("lock")
            self.home()
        words = self.about()
        self.expect("The others are hidden from the home screen." in words, True, "About's line about them")
        self.expect("Dimmed on the home screen" in words, False, "About's line about dimmed tiles")
        self.tour_while_hidden()
        self.at("Reset device, and the buttons beside it")
        self.reset_lets_go()
        self.at("the games it cannot play, shown again")
        if self.switch_unplayable("touch", "Hidden", "Dimmed") and self.listed() != (names, pages, letters):
            self.fail(f"shown again, the launcher is not as it was: {self.listed()}, and was {(names, pages, letters)}")
        if apps is not None:
            shutil.rmtree(made)
        self.home()

    def no_colour(self, dimmed: list, live: list):
        """A dimmed tile is black, white and grey (issue 148), and the
        selector leaves nothing on it. The same look at a tile that is played
        finds its colours, or a look at the wrong place would pass."""
        with tempfile.TemporaryDirectory() as folder:
            seen = []
            for on in (live, dimmed, live):
                self.expect(self.go(on), True, "the selector reaches the tile")
                self.c.settle(0.3)
                self.c.shot(str(len(seen)), Path(folder))
                picture = Path(folder) / f"{len(seen)}.bmp"
                if not picture.exists():
                    self.fail("no picture of the launcher was taken")
                    return
                seen.append((pixels(picture, dimmed, self.c.size), pixels(picture, live, self.c.size)))
        self.c.shot(f"{self.name}, a dimmed tile", self.shots)
        self.expect(coloured(seen[0][0]), 0, "coloured pixels on Maze's dimmed tile")
        self.expect(coloured(seen[1][1]) > 0, True, "colour on a tile that is played")
        self.expect(seen[1][0] != seen[0][0], True, "the selector seen on the dimmed tile")
        self.expect(seen[2][0] == seen[0][0], True, "the dimmed tile as it was, once the selector has left it")

    def remote_unlocks(self):
        """A television's remote with one key, OK, and short presses only, as
        many televisions pass them on: out of sleep and off the lock screen."""
        self.home()
        self.at("the lock screen, by a television's remote")
        if not self.choose("lock", header=True) or not self.wait_screen("Asleep"):
            self.fail(f"the padlock does not put it to sleep (on {self.s['screen']!r})")
            return
        self.c.press("ok")
        if not self.wait_screen("Locked"):
            self.fail(f"OK does not wake it to the lock screen (on {self.s['screen']!r})")
            return
        for presses in range(1, 4):
            self.c.press("ok")
            if self.wait(lambda: self.s["screen"] not in ("Locked", "Asleep"), 1.0):
                break
        if self.s["screen"] in ("Locked", "Asleep") or presses > 1:
            self.fail(f"{presses} short presses of OK on the lock screen lead to {self.s['screen']!r}, not one to the launcher")
        self.admin = False

    def given(self):
        """The card's games given in the setup are on that player's launcher."""
        self.be("Ann")
        said = self.launcher_says()
        for title in self.titles.values():
            self.expect(title in said, True, f"{title}, given in the setup, on the player's launcher")

    @staticmethod
    def about_line(words: str) -> str:
        """The part of About a failure is about: from its cards' heading on."""
        at = words.find(ABOUT_CARDS)
        return words[at:at + 160] if at >= 0 else "no such page"


def stored(data: Path) -> dict[str, str]:
    """The lines of a console's storage that say which way up it was put."""
    nvs = data / "nvs.txt"
    found = {}
    for line in nvs.read_text(encoding="utf-8").splitlines() if nvs.is_file() else []:
        parts = line.split("\t")
        if len(parts) > 2 and parts[1] in STORED_KEYS:
            found[parts[1]] = line
    return found


def used(binary: str, tmp: Path, shots: Path | None) -> list[str]:
    """The start of a console in use: the storage of the first console started
    here, which has been set up and has two players, without NEVER_STORED and
    the right way up again."""
    was, data = tmp / "no-profile" / "nvs.txt", tmp / "in-use"
    data.mkdir()
    lines = was.read_text(encoding="utf-8").splitlines(keepends=True) if was.is_file() else []
    keys = [line.split("\t")[1] for line in lines]
    if not set(NEVER_STORED) <= set(keys):
        return [f"in use: the first console did not store all of {', '.join(NEVER_STORED)}, to leave out here"]
    kept = [line for line, key in zip(lines, keys) if key not in NEVER_STORED + STORED_KEYS]
    (data / "nvs.txt").write_text("".join(kept), encoding="utf-8")
    return short(binary, data, shots, "in use", Start.in_use)


def connected(binary: str, tmp: Path, shots: Path | None) -> list[str]:
    """The start of a computer that is on Wi-Fi before Braino is."""
    radio, data = tmp / "radio", tmp / "connected"
    data.mkdir()
    told = pretend_radio(radio)     # its tools, and not the television that test is for
    return short(binary, data, shots, "connected", lambda walk: walk.on_wifi_already(radio / "joined"),
                 {name: told[name] for name in ("PATH", "BRAINO_WIFI_IFACE")})


def deaf(binary: str, tmp: Path, shots: Path | None) -> list[str]:
    """The start of a tablet whose location is off, by a stand-in for Android."""
    data, answer = tmp / "deaf", tmp / "hear"
    data.mkdir()
    answer.write_text("location", encoding="utf-8")
    return short(binary, data, shots, "not heard", lambda walk: walk.not_heard(answer),
                 {"BRAINO_HEAR": str(answer), "BRAINO_BLE_LOOPBACK": str(tmp / "air")})


def short(binary: str, data: Path, shots: Path | None, name: str, what, extra: dict | None = None) -> list[str]:
    """One console, started on `data`, for one thing to be looked at."""
    try:
        console = Console(binary, data, PANEL, extra={"BRAINO_WORDS_LOG": "1", **(extra or {})})
    except (RuntimeError, OSError) as e:
        return [f"{name}: {e}"]
    walk = Start(console, shots, name, True, False, {})
    try:
        what(walk)
    except (RuntimeError, OSError) as e:
        walk.fail(str(e))
    tail = stop(console, walk)
    if walk.failures:
        print("the program's last lines:")
        print("\n".join("    " + t[:200] for t in tail))
    return walk.failures


# A stand-in for braino: it notes each start, says what it is told to serve,
# and stays or ends. It never says the pairing code is fixed, so a Console
# that is content with its port stops there, saying so.
STAND_IN = '''#!/usr/bin/env python3
import os, sys, time
port = os.environ["BRAINO_PHONES_PORT"]
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "starts"), "a+") as f:
    f.write(port + "\\n")
    f.seek(0)
    starts = len(f.read().split())
mode = %r
if mode == "dies":
    print("the last thing it said", flush=True)
    sys.exit(3)
taken = mode == "always taken" or starts == 1
print("[phones] serving the controller page on port " + ("8080" if taken else port), flush=True)
time.sleep(60)
'''


def starting(tmp: Path) -> list[str]:
    """What Console makes of a program that dies, and of a port that was taken."""
    print("- walk_test.py's own start, on a stand-in", flush=True)
    failures = []

    def run(mode: str, port: int | None = None) -> tuple[str, list[str], float]:
        folder = Path(tempfile.mkdtemp(dir=tmp))
        program = folder / "braino"
        program.write_text(STAND_IN % mode, encoding="utf-8")
        program.chmod(0o755)
        began, said = time.monotonic(), "nothing"
        try:
            Console(str(program), folder, PANEL, port)
        except RuntimeError as e:
            said = str(e)
        return said, (folder / "starts").read_text().split(), time.monotonic() - began

    said, starts, took = run("dies")
    if "stopped before it served" not in said or "status 3" not in said or "the last thing it said" not in said:
        failures.append(f"a program that dies at the start is reported as {said!r}")
    if took > 30:
        failures.append(f"a program that dies at the start is reported after {took:.0f} seconds")
    said, starts, _ = run("taken once")
    if "draws its own pairing code" not in said or len(starts) != 2 or starts[0] == starts[1]:
        failures.append(f"a taken port is not tried again on another: started on {starts}, and then {said!r}")
    said, starts, _ = run("always taken", walk_test.free_port())
    if "leave out --port" not in said or len(starts) != 1:
        failures.append(f"a taken --port is not said: started on {starts}, and then {said!r}")
    said, starts, _ = run("always taken")
    if "no free port" not in said or len(starts) != 5:
        failures.append(f"ports that are all taken are not given up on: started on {starts}, and then {said!r}")
    for f in failures:
        print("  FAIL", f, flush=True)
    return failures


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("binary")
    ap.add_argument("--apps", type=Path,
                    help="a folder of card games, for a build with card games on: as walk_test.py's")
    ap.add_argument("--shots", type=Path, help="keep a picture of the screens checked here")
    args = ap.parse_args()
    titles = card_titles(args.apps) if args.apps else {}
    if args.shots:
        args.shots.mkdir(parents=True, exist_ok=True)

    checked = 0
    with tempfile.TemporaryDirectory(prefix="braino-consoles-", dir=args.shots) as tmp:
        failures = starting(Path(tmp))
        plain_stored: dict[str, str] = {}
        starts = [("no profile", None, True, bool(titles)), ("Raspberry Pi", PI, False, bool(titles)),
                  ("RG40XX V", RG40, True, bool(titles))]
        if titles:
            starts.append(("Portal+", PORTAL, True, False))
        for name, profile, turns, cards in starts:
            data = Path(tmp) / name.replace(" ", "-")
            data.mkdir()
            def put_card_in():
                for folder in titles:
                    shutil.copytree(args.apps / folder, data / "apps" / folder)
            late = bool(titles) and name == "no profile"
            if not late:
                put_card_in()
            before = {}
            if not turns:
                before = plain_stored
                (data / "nvs.txt").write_text("".join(line + "\n" for line in before.values()), encoding="utf-8")
            extra = {"BRAINO_WORDS_LOG": "1"}
            if profile:
                extra["BRAINO_CONSOLE_PROFILE"] = str(profile)
            walk = console = None
            began = time.monotonic()
            try:
                console = Console(args.binary, data, "640x480" if profile == RG40 else PANEL, extra=extra)
                walk = Start(console, args.shots, name, turns, cards, titles)
                walk.unplayed = DIMMED.get(profile, ())
                walk.put_card_in = put_card_in if late else None
                if profile and not any(l.startswith("[console] ") and str(profile) in l and "not used" not in l
                                       for l in console.lines):
                    walk.fail(f"it did not start from {profile.name}")
                walk.setup()
                walk.screens()
                if profile in DIMMED:
                    walk.dimmed(DIMMED[profile])
                    walk.hidden(data / "apps" if titles and profile == RG40 else None)
                if profile == PI:
                    walk.remote_unlocks()
                if cards and name != "no profile":
                    walk.given()
                if name == "no profile":
                    if titles:
                        walk.tells(titles)
                    walk.cable("set layout vertical", "set flip on")
            except (RuntimeError, OSError) as e:
                if walk is None:
                    failures.append(f"{name}: {e}")
                    continue
                walk.fail(str(e))
            tail = stop(console, walk)
            walk.where = f"{name}: what is stored"
            if name == "no profile":
                plain_stored = stored(data)
                if set(plain_stored) != set(STORED_KEYS):
                    walk.fail(f"Portrait and a half turn were not stored ({plain_stored})")
            elif before and stored(data) != before:
                walk.fail(f"the orientation stored was {before}, and is {stored(data)}")
            print(f"  {name}: {time.monotonic() - began:.0f} seconds", flush=True)
            checked += walk.checked
            failures += walk.failures
            if walk.failures:
                print("the program's last lines:")
                print("\n".join("    " + t[:200] for t in tail))
        failures += used(args.binary, Path(tmp), args.shots)
        failures += connected(args.binary, Path(tmp), args.shots)
        failures += deaf(args.binary, Path(tmp), args.shots)
    print(f"\n{len(starts) + 3} consoles started, {checked} screens checked, {len(failures)} failures")
    for f in failures:
        print("  FAIL", f)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
