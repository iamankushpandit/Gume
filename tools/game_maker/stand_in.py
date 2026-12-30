# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A stand-in for the PC build of Braino, for test_host.py.

StandIn answers host.Console line for line, in place of the program at the
other end of its pipe: the serial console, the first-time setup, the player
picker, the apps folder and a game in it. Phone is a phone on its page, and
clock a time that passes only while somebody waits.

It keeps the console's rule about a game from a card (src/wasm/CardGrant.h),
because the order the maker does things in stands on that rule:

  * only the administrator's session finds a game nobody was given; anybody
    else's look at the card passes that game's folder over;
  * a game that was given has its file approved in the next turn of the loop,
    and only if that is still the administrator's session;
  * a player opens what they were given while its file is the one approved,
    and Guest opens nothing.

A stand-in kinder than the console hides the very fault it is there to catch.
The one before this gave a card game to anybody who asked, so when the console
stopped doing that every test still passed, and the maker could not try or
play a single new game (issue 74). Whether this one is right about the real
program is for the real program to say: `cli.py test tapsquare`, which
walk.yml runs in the build with card games.
"""

import queue
import shlex
import subprocess
from pathlib import Path
from types import SimpleNamespace

import drive
import host

ADMIN = "0"                     # the administrator's slot on a new console
TWO = ((20, 70, 140, 130), (180, 70, 300, 130))
FOUR = ((20, 50, 150, 100), (170, 50, 300, 100), (20, 120, 150, 170), (170, 120, 300, 170))


class Clock:
    """Time that passes only while somebody waits, so no test has to. The
    consoles' loops go round as it does."""

    def __init__(self):
        self.now = 1000.0
        self.consoles = []

    def time(self):
        return self.now

    def sleep(self, seconds):
        self.now += seconds
        for con in self.consoles:
            con.turn()


clock = Clock()


class Pipe:
    """What host.Console reads its lines from. An empty one lets time pass."""

    def __init__(self):
        self.lines = []

    def put(self, line):
        self.lines.append(line)

    def get(self, timeout=0):
        if not self.lines:
            clock.sleep(timeout)
            raise queue.Empty
        return self.lines.pop(0)


class Process:
    """A running program, as subprocess.Popen shows one."""

    def __init__(self):
        self.code = None

    def poll(self):
        return self.code

    def wait(self, timeout=0):
        if self.code is None:
            clock.sleep(timeout)
            raise subprocess.TimeoutExpired("the stand-in", timeout)
        return self.code


class Game:
    """A card game, as far as a press on it and a picture of it go."""

    def __init__(self, boxes=TWO, answers=True, moves=False, flat=False, ink=False,
                 error=None, dies=False, late=0):
        self.boxes = boxes          # what it draws with braino_button()
        self.answers = answers      # whether pressing one changes anything
        self.moves = moves          # it changes with nothing pressed
        self.flat = flat            # it draws one colour and no more
        self.ink = ink              # it is drawn on: ink where the finger is
        self.error = error          # what the runtime says instead of loading it
        self.dies = dies            # a press on it takes the program down
        self.late = late            # seconds before a press shows, on a busy computer
        self.due = []
        self.pressed = 0
        self.drawn = []
        self.pictures = 0

    def touched(self, x, y):
        if self.ink:
            self.drawn.append((x, y))
        if self.answers and any(b[0] <= x <= b[2] and b[1] <= y <= b[3] for b in self.boxes):
            self.due.append(clock.time() + self.late)

    def paint(self, rows, scale):
        """Onto a picture's rows, three bytes a pixel: a band along the foot
        whose colour is how often it was pressed, and the ink."""
        self.pictures += 1
        self.pressed += sum(1 for t in self.due if t <= clock.time())
        self.due = [t for t in self.due if t > clock.time()]
        if self.flat:
            return
        colour = (self.pressed + (self.pictures if self.moves else 0)) % 250
        for y in range(len(rows) - 10 * scale, len(rows)):
            rows[y][:] = bytes((colour, 200, 90)) * (len(rows[y]) // 3)
        for x, y in self.drawn:
            for row in rows[(y - 1) * scale:(y + 2) * scale]:
                row[(x - 1) * scale * 3:(x + 2) * scale * 3] = bytes(9 * scale)


class StandIn(host.Console):
    """The PC build as host.py meets it. What it stores goes with its data
    folder: started again on the same one it is that console switched on
    again, and on an empty one a new console."""

    stored = {}
    pages = {}                      # port -> the console whose page is there

    def __init__(self, panel, log, data_dir, extra_env=None, window=False, game=None,
                 card_games=True, hooks=True, approves=True, refuses=False, dims=False,
                 picker=True, page=True, pairs=True):
        self.data, self.window, self.panel = Path(data_dir), window, panel
        self.env = dict(extra_env or {})
        # What host.Console's own __init__ makes, with no program behind it.
        self.proc, self.lines, self.over = Process(), Pipe(), False
        self.reader = SimpleNamespace(join=lambda _timeout: None)
        self.all, self.walk, self.looks = [], None, 0

        self.game = game or Game()
        self.card_games = card_games    # built with -DBRAINO_CARD_GAMES=ON
        self.approves = approves        # approves the file of a game it is told to give
        self.refuses = refuses          # refuses a game its player was given
        self.dims = dims                # says this console does not play the game
        self.picker = picker            # its player picker comes up
        self.page = page                # a phone reaches its page
        self.sent, self.opened = [], None
        self.unlocked, self.shelf = False, []
        used = self.data / "nvs.txt"
        if not used.exists():
            used.touch()
            self.stored[self.data] = {"setup": True, "players": ["Admin"], "active": ADMIN,
                                      "given": set(), "approved": {}}
        self.disk = self.stored[self.data]

        width, height = (int(n) for n in panel.split("x"))
        self.scale = min(width // 320, height // 240)
        self.width, self.height = width // self.scale, height // self.scale
        self.say("[host] panel %s (BRAINO_PANEL), ui scale %d: laid out on %dx%d"
                 % (panel, self.scale, self.width, self.height))
        self.code = None                # a phone types this one to be the remote
        self.join_card = self.env.get("BRAINO_PHONES") == "listen"
        if self.join_card:
            self.pages[int(self.env["BRAINO_PHONES_PORT"])] = self
            if hooks:                   # built with -DBRAINO_TEST_HOOKS=ON
                self.code = self.env["BRAINO_PHONE_CODE"] if pairs else None
                self.say(host.CODE_FIXED)
        # In the first-time setup the administrator is the one playing.
        # Afterwards a start comes up at the picker with whoever was playing
        # last, but never the administrator.
        self.active = ADMIN if self.disk["setup"] else \
            "guest" if self.disk["active"] == ADMIN else self.disk["active"]
        self.show("Setup" if self.disk["setup"] else "Players")
        clock.consoles.append(self)

    # ---- what it says
    def say(self, line):
        self.all.append(line)
        self.lines.put(line)

    def stop(self, code, last_words):
        self.say(last_words)
        self.proc.code, self.over = code, True
        self.lines.put(None)
        clock.consoles.remove(self)

    def send(self, line):
        if self.proc.code is not None:
            return
        self.sent.append(line)
        self.turn()                     # a line is read once a turn of the loop
        for said in (self.hosted(*line[1:].split()) if line.startswith("@")
                     else self.answer(*shlex.split(line))):
            if self.proc.code is None:
                self.say(said)

    # ---- the rule about a game from a card
    def file(self, gid):
        return (self.data / "apps" / gid / "game.wasm").read_bytes()

    def holds(self, gid, slot=None):
        """Whether the game was given -- to `slot`, or to anybody -- and its
        file is the one that was approved."""
        return any(g == gid and slot in (None, s) for s, g in self.disk["given"]) \
            and self.disk["approved"].get(gid) == self.file(gid)

    def read_card(self):
        """Read the apps folder as whoever is playing may."""
        there = sorted(p.parent.name for p in (self.data / "apps").glob("*/game.wasm"))
        self.shelf = [g for g in there if self.active == ADMIN or self.holds(g)]

    def turn(self):
        """What a turn of the loop does about the card: approve what was given."""
        if self.active == ADMIN and self.approves:
            for gid in sorted({g for _slot, g in self.disk["given"]} - set(self.disk["approved"])):
                self.disk["approved"][gid] = self.file(gid)
                self.say("[wasm] card: '%s' approved with its file, sha256 0123abcd..." % gid)

    # ---- the serial console
    def answer(self, word, *rest):
        players = self.disk["players"]
        if word == "help":
            yield 'ok usage="wasm [name]"' if self.card_games else "err unknown command -- try help"
        elif word == "unlock":
            self.unlocked = rest == ("0000",)
            yield 'ok unlocked="120"' if self.unlocked else "err pin wrong PIN"
        elif not self.unlocked:
            yield "err locked unlock with the admin PIN first"
        elif word == "profile-add":
            players.append(rest[0])
            yield 'ok profile="%d" existed="0"' % (len(players) - 1)
        elif word == "profiles":
            yield 'ok count="%d" active="%s" admin="0" %s' % (
                len(players), self.active, " ".join('p%d="%s"' % p for p in enumerate(players)))
        elif word == "set" and rest == ("setup", "done"):
            if self.disk["setup"]:
                self.disk["setup"], self.active = False, "guest"
                self.show("Players")
            yield 'ok setup="done"'
        elif word == "game" and rest[1] in self.shelf:
            self.disk["given"].add(rest[:2])
            yield 'ok game="%s" visible="1" profiles="1"' % rest[1]
        elif word == "game":
            yield "err range unknown game id"
        else:
            yield "err unknown command -- try help"

    # ---- the host's own commands
    def hosted(self, word, *rest):
        if word == "open":
            yield from self.open(rest[0])
        elif word == "tap":
            self.touch(int(rest[0]), int(rest[1]))
            yield "[host] @tap %s %s 120" % rest[:2]
        elif word == "key":
            self.key_down(rest[0])
            yield "[host] @key %s ok" % rest[0]
        elif word == "shot":
            self.photograph(self.data / ("%s.bmp" % rest[0]))
            yield "[host] @shot %s" % rest[0]
        elif word == "quit":
            self.stop(0, "[host] @quit")

    def open(self, gid):
        self.read_card()
        if gid not in self.shelf:
            yield "[host] @open %s unknown" % gid
        elif self.refuses or not (self.active == ADMIN or self.holds(gid, self.active)):
            yield "[apps] '%s' is a card game this player was not given: not opened" % gid
            yield "[host] @open %s ok" % gid
        else:
            self.opened = (gid, self.active)
            yield "[host] @open %s %s" % (gid, "dimmed" if self.dims else "ok")
            self.show("Compatibility" if self.dims else "Game")
            if not self.dims:
                yield "[wasm] ---- %s.wasm, runtime wasm3 v0.5.0, area %dx%d" % (
                    gid, self.width, self.height - 30)
                yield "[wasm] error: %s" % self.game.error if self.game.error else "[wasm] load: 9 ms"

    # ---- its screen
    def show(self, screen):
        self.screen, self.selected = screen, -1
        self.draw()

    def draw(self):
        boxes = []
        if self.join_card:              # over whatever is up, and its stops carry no words
            boxes = [((60, 150, 250, 180), 0, ""), ((60, 190, 250, 220), 0, "")]
        elif self.screen == "Players" and self.picker:
            boxes = [((10, 40 + 30 * i, 150, 60 + 30 * i), 0, name)
                     for i, name in enumerate(self.disk["players"][1:] + ["Guest"])]
        elif self.screen == "Game":
            boxes = [((0, 0, 40, 24), 1, "Home")] + [(b, 0, "") for b in self.game.boxes]
        boxes = [{"b": list(b), "h": header, "n": name} for b, header, name in boxes]
        for b in boxes:
            b["to"] = [self.beside(boxes, b, arrow) for arrow in drive.ARROWS]
        self.walk = {"screen": self.screen, "sel": self.selected, "boxes": boxes}

    @staticmethod
    def beside(boxes, start, arrow):
        """The nearest control that way, or -1."""
        x, y = drive.centre(start["b"])
        best = None
        for i, b in enumerate(boxes):
            bx, by = drive.centre(b["b"])
            along, across = {"up": (y - by, x - bx), "down": (by - y, x - bx),
                             "left": (x - bx, y - by), "right": (bx - x, y - by)}[arrow]
            if along > 0 and abs(across) <= along and (best is None or along < best[0]):
                best = along, i
        return best[1] if best else -1

    def touch(self, x, y):
        if self.join_card:
            self.join_card = False      # any press only puts it away
        elif self.screen == "Players":
            for _i, b in drive.own(self.walk):
                if b["b"][0] <= x <= b["b"][2] and b["b"][1] <= y <= b["b"][3]:
                    self.active = "guest" if b["n"] == "Guest" else \
                        str(self.disk["players"].index(b["n"]))
                    self.disk["active"] = self.active
                    self.read_card()         # as the launcher does, while it is up
                    self.show("Launcher")
        elif self.screen == "Game":
            before = self.game.pressed
            self.game.touched(x, y)
            if self.game.dies:
                self.stop(1, "==1==ERROR: AddressSanitizer: heap-use-after-free")
            if self.game.pressed != before:
                self.selected = -1      # a new question puts the selector away
        self.draw()

    def key_down(self, name):
        own = drive.own(self.walk)
        if name == "a" and self.selected >= 0:
            self.touch(*drive.centre(self.walk["boxes"][self.selected]["b"]))
        elif name in drive.ARROWS and own:
            # The first arrow only brings the selector up.
            to = own[0][0] if self.selected < 0 else \
                self.walk["boxes"][self.selected]["to"][drive.ARROWS.index(name)]
            self.selected = to if to >= 0 else self.selected
            self.draw()

    def photograph(self, path):
        """The panel's frame as a BMP, bottom row first, as SDL writes it."""
        width, height = self.width * self.scale, self.height * self.scale
        rows = [bytearray(bytes((30, 30, 30)) * width) for _ in range(height)]
        if self.screen == "Game":
            self.game.paint(rows, self.scale)
        head = b"BM" + bytes(8)
        for size, value in ((4, 54), (4, 40), (4, width), (4, height), (2, 1), (2, 24)):
            head += value.to_bytes(size, "little")
        path.write_bytes(head + bytes(24) + b"".join(
            bytes(row) + bytes(-width * 3 % 4) for row in reversed(rows)))


class Phone:
    """drive.Phone with StandIn's page at the other end. The buzzers are
    anybody's; the remote and the touch pad are a paired phone's."""

    def __init__(self, port, timeout=5):
        self.con = StandIn.pages[port]
        if not self.con.page or self.con.proc.poll() is not None:
            raise ConnectionRefusedError("Connection refused")
        self.paired, self.states = False, [{"phase": "wait"}]

    def pair(self, code, timeout=15):
        self.paired = code == self.con.code
        return self.paired

    def send(self, text):
        if self.con.proc.poll() is not None:
            raise BrokenPipeError("Broken pipe")
        word, *rest = text.split()
        if word == "key" and self.paired and rest[1] == "1":
            self.con.key_down("a" if rest[0] == "ok" else rest[0])
        elif word == "t" and self.paired and rest[0] == "d":
            self.con.touch(int(rest[1]) * self.con.width // 1000,
                           int(rest[2]) * self.con.height // 1000)
        elif word == "party" and rest == ["1"]:
            self.con.join_card = False
            self.states.append({"phase": "buzz"})
        elif word == "buzz":
            self.states.append({"phase": "answering", "mine": True})
        elif word == "answer":
            grid = drive.answer_grid(list(drive.boxes_of(self.con.walk)))
            self.con.touch(*drive.centre(grid[int(rest[0])]))

    def close(self):
        pass
