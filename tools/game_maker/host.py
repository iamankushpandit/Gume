# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The PC build with card games on: build it, and try a game on every shape.

Nothing here draws a game. The console's own code runs it -- src/ compiled
unchanged for a PC (host/CLAUDE.md), with the card-game runtime in -- and
finds the game where a console finds it: in an `apps` folder, by its listing.
The pictures are that program's own frames. The tool drives it with
BRAINO_HOST_COMMANDS=1, whose '@' lines on standard input open a game, press
the panel and photograph it, in order with the serial console's own commands.

A game is tried once on every shape of console it could be put into:

  * each panel size the supported boards have (devices.py, read from the
    board profiles), as a touchscreen console, which gives a game everything;
  * each Linux console that takes games from a card, under its own profile
    from host/consoles/ (BRAINO_CONSOLE_PROFILE) at its own panel's size --
    so the program decides, from the game's listing and that console's
    `plays`, whether the game is played there or shown dimmed, exactly as the
    console will.

Each shape is played the way that console is held (drive.py): taps on a
touchscreen, the d-pad and A on a console with keys (the RG40XX V, the H700
family, and the Attaky Core beside its touch), a remote's arrows and OK on a
console under a television, and a phone where the game uses one there. Each
press is reported with whether the game answered it.

The game is opened by a player it was given. A card game is hidden from every
player until the administrator gives it to them, Guest is given none, and
only the administrator's session finds a game nobody was given
(src/wasm/CardGrant.h). So each run does what an administrator and a player
do with a new console, over its serial console and its screens. First, in the
first-time setup, which is the administrator's session: add a player, have
the console read its apps folder, and give the player the game with
`game <slot> <id> on`, which approves that file. Then put the setup away,
choose the player on the picker, and open the game. In any other order the
console refuses it, and is right to: as_player().

A shape passes when the program did what the listing says it should there:
played the game (loaded, drew, answered presses by that console's own
controls, still running), or showed it dimmed with the Compatibility screen.
Real consoles are not tried here.

What goes wrong is told apart. A PROBLEM is the game's, for the model or the
author to mend. A FAULT is the test's -- the PC build, its player, the phone
it presses with -- and says nothing about the game: that shape is "untried",
which is never a pass and is never sent to the model.

Which program: $BRAINO_HOST_BIN, a PC build made with -DBRAINO_CARD_GAMES=ON
and -DBRAINO_TEST_HOOKS=ON (no other build reads the '@' lines, logs what is
on the screen or takes the television shape's pairing code, so every shape
needs it); or the one build() makes in .game-maker/build/native where the
computer has cmake, a C++ compiler and SDL2. The web build (host/web/, what the maker's
setup can build on any computer) does not carry the card-game runtime yet:
see README.md, "What is not done".
"""

import atexit
import os
import queue
import re
import shutil
import socket
import subprocess
import threading
import time
from pathlib import Path

import card
import devices
import drive
import local
import needs as needs_mod

ROOT = local.ROOT
NATIVE = local.WORK / "build" / "native"
RUNS = local.WORK / "runs"
SHOTS = local.WORK / "preview"

PLAYER = "Tester"        # the player each run gives the game to
PAIRING_CODE = "5307"    # the console's code for its remote, given to it (BRAINO_PHONE_CODE) to type back
PRESSES = 5              # controls pressed, by each way of pressing, a shape
SETTLE = 0.7             # seconds from a press to looking at what it did
ANSWER_S = 5             # and how long a busy computer is given before nothing happened
JOIN_CARD_S = 20         # the phones' join card (host/src/HostPhonesState.h, JOIN_CARD_MS)

NO_PROGRAM = ("There is no PC build with card games on this computer, so the game was not "
              "opened (see tools/game_maker/README.md).")
NO_CARD_GAMES = ("This PC build cannot run games from a card: it was made without "
                 "-DBRAINO_CARD_GAMES=ON.")
NO_HOOKS = ("This PC build was made without -DBRAINO_TEST_HOOKS=ON, so it draws a pairing code "
            "of its own and takes no keys from the phone this test presses with.")
NOT_THE_GAME = "What could not be tried, which is no fault of the game:"
# What a build with the hooks says at its start when PAIRING_CODE is its code.
CODE_FIXED = "[phones] test hook: the pairing code was fixed by BRAINO_PHONE_CODE"
# No game can have this id: src/wasm/CardGame.h allows letters and digits only.
NO_GAME = "no-such-game"


class Untried(Exception):
    """Why the game was not tried: a fault of the PC build, of the test's
    player or of its phone, in words -- never of the game."""


def program():
    """The PC build with card games, as an argv, or None if there is none."""
    named = os.environ.get("BRAINO_HOST_BIN")
    if named:
        return [named] if Path(named).exists() else None
    built = NATIVE / ("braino.exe" if local.IS_WINDOWS else "braino")
    return [str(built)] if built.exists() else None


def can_build():
    return bool(shutil.which("cmake") and (shutil.which("c++") or shutil.which("g++")
                                           or shutil.which("clang++")))


def build(log):
    """The PC build with card games, made once: a game is a file on a card,
    so making or changing one never rebuilds the console."""
    if os.environ.get("BRAINO_HOST_BIN"):
        ok = program() is not None
        if not ok:
            log("BRAINO_HOST_BIN names a file that is not there.")
        return ok, ""
    if not can_build():
        return False, ("This computer has no cmake and C++ compiler to make the PC build with, "
                       "and the build the maker's setup makes (the web build) cannot run games "
                       "from a card yet. On Linux, or in WSL on Windows: install cmake, g++ and "
                       "libsdl2-dev and try again, or name a build in BRAINO_HOST_BIN.")
    # The test hooks are how the maker drives a console and sees its screen,
    # and how the television shape knows the pairing code it types; no other
    # build reads those variables (issues 57 and 69).
    # A build set up before they were asked for is set up again.
    cache = NATIVE / "CMakeCache.txt"
    if not cache.exists() or "BRAINO_TEST_HOOKS:BOOL=ON" not in cache.read_text(errors="replace"):
        log("Setting up the PC build (first time only; it fetches the pinned libraries)...")
        argv = ["cmake", "-S", ROOT / "host", "-B", NATIVE, "-DCMAKE_BUILD_TYPE=Release",
                "-DBRAINO_CARD_GAMES=ON", "-DBRAINO_TEST_HOOKS=ON"]
        for name in ("TFT_ESPI", "ARDUINOJSON", "MAP_N_FLAG"):     # what setup unpacked
            src = local.TOOLCHAIN / "src" / name.lower()
            if src.exists():
                argv.append("-DFETCHCONTENT_SOURCE_DIR_%s=%s" % (name, src.as_posix()))
        argv += os.environ.get("BRAINO_CMAKE_ARGS", "").split()
        code, out = local.run(argv, log, env=dict(os.environ))
        if code != 0:
            return False, out
    code, out = local.run(["cmake", "--build", NATIVE, "-j", str(os.cpu_count() or 2)], log,
                          env=dict(os.environ))
    return code == 0, out


class Console:
    """One running PC build, driven through standard input: out of sight and
    silent, or with `window` in a window of its own, for a person to play."""

    def __init__(self, panel, log, data_dir, extra_env=None, window=False):
        self.log = log
        self.data = Path(data_dir)
        self.data.mkdir(parents=True, exist_ok=True)
        env = dict(os.environ)
        env.update({"BRAINO_HOST_COMMANDS": "1", "BRAINO_PANEL": panel,
                    "BRAINO_DATA_DIR": self.data.as_posix()})
        if not window:
            # the walk log: what is on screen and which control is selected, a line a change
            env.update({"BRAINO_WALK_LOG": "1",
                        "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"})
        env.pop("BRAINO_APPS", None)            # the run's own <data dir>/apps
        env.update(extra_env or {})
        try:
            self.proc = subprocess.Popen(program(), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                         stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                                         errors="replace", bufsize=1, env=env, cwd=str(ROOT),
                                         **local.no_window())
        except OSError as e:
            raise Untried("The PC build could not be started: %s" % e)
        self.lines = queue.Queue()
        self.all = []
        self.over = False                       # it has said all it ever will
        self.walk = None                        # the screen as the walk log last said it
        self.looks = 0
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()

    def _read(self):
        for line in self.proc.stdout:
            line = line.rstrip("\r\n")
            state = drive.walk_state(line)
            if state is not None:
                self.walk = state               # kept out of the log: it is a line a change
                continue
            self.all.append(line)
            self.lines.put(line)
        self.over = True
        self.lines.put(None)

    def wait_walk(self, pred, timeout=15):
        """The screen once pred(state) holds, or None."""
        end = time.time() + timeout
        while time.time() < end:
            state = self.walk
            if state is not None and pred(state):
                return state
            if self.proc.poll() is not None:
                return None
            time.sleep(0.05)
        return None

    def look(self):
        """(frame, screen) now: the frame as host._bmp() reads it, and the walk
        log's controls. The picture is not kept."""
        self.looks += 1
        name = "look-%d" % self.looks
        self.host("shot %s" % name)
        path = self.data / ("%s.bmp" % name)
        frame = _bmp(path) if path.exists() else None
        try:
            path.unlink()
        except OSError:
            pass
        return frame, self.walk

    def key(self, name, hold_ms=120):
        """A key held through BRAINO_TAPS's own table (host's @key): the
        d-pad and A as a pad's are."""
        reply = self.host("key %s %d" % (name, hold_ms)) or ""
        time.sleep(hold_ms / 1000.0 + 0.25)
        return reply.endswith(" ok")

    def send(self, line):
        try:
            self.proc.stdin.write(line + "\n")
            self.proc.stdin.flush()
        except (BrokenPipeError, OSError):
            pass

    def wait_for(self, pred, timeout=30):
        """The first line that satisfies pred, or None (timeout, or it ended)."""
        end = time.time() + timeout
        while time.time() < end:
            try:
                line = self.lines.get(timeout=0.5)
            except queue.Empty:
                if self.over:
                    return None
                continue
            if line is None:
                return None
            if pred(line):
                return line
        return None

    def command(self, line, timeout=30):
        """A console command; its one-line reply ('ok ...' or 'err ...')."""
        self.send(line)
        return self.wait_for(lambda l: l.startswith("ok") or l.startswith("err "), timeout)

    def host(self, line, timeout=30):
        word = line.split()[0]
        self.send("@" + line)
        return self.wait_for(lambda l: l.startswith("[host] @" + word), timeout)

    def said(self, start):
        """Every line so far that begins with `start`."""
        return [l for l in list(self.all) if l.startswith(start)]

    def layout(self):
        """(width, height) the firmware lays out on: what '@tap' is given in."""
        for line in self.said("[host] panel"):
            if "laid out on" in line:
                w, h = line.rsplit("laid out on", 1)[1].split()[0].split("x")
                return int(w), int(h)
        return None

    def crashed(self):
        """A sanitizer's or the C++ runtime's last words, if it died."""
        text = "\n".join(self.all)
        for mark in ("ERROR: AddressSanitizer", "terminate called", "Segmentation fault",
                     "runtime error:", "[wasm] a game held the console"):
            at = text.find(mark)
            if at >= 0:
                return text[at:at + 3000]
        return None

    def ended(self, wait=0):
        """Whether the program has stopped, given this long to finish doing so."""
        try:
            self.proc.wait(wait)
        except subprocess.TimeoutExpired:
            return False
        self.reader.join(2)                     # so its last words are in `all`
        return True

    def close(self):
        if self.proc.poll() is None:
            self.send("@quit")
            try:
                self.proc.wait(10)
            except subprocess.TimeoutExpired:
                self.proc.kill()


# ---- the player who opens the game -----------------------------------------

def _quoted(reply, key):
    found = re.search(r'\b%s="([^"]*)"' % re.escape(key), reply or "")
    return found.group(1) if found else None


def _begin(console):
    """Wait for the program and open its serial console. It is a new console
    in its first-time setup, which is left up: as_player() needs it."""
    reply = console.command("unlock 0000", timeout=90) or ""
    if not reply.startswith("ok"):
        last = console.all[-1] if console.all else ""
        raise Untried("The PC build did not start%s" % (": %s" % (reply or last) if reply or last else "."))
    if not (console.command("help wasm") or "").startswith("ok"):
        raise Untried(NO_CARD_GAMES)


def as_player(console, game_id, timeout=JOIN_CARD_S + 10):
    """Give the game to a player and choose that player, on a console still in
    its first-time setup. Returns the player's slot; raises Untried.

    The order is the console's own rule (src/wasm/CardGrant.h), and the test
    keeps it rather than asking for a way round it. Only the administrator's
    session finds a game nobody has been given, and an approval covers the
    file the administrator's session saw. A new console is in the
    administrator's session until its first-time setup is put away, which
    leaves Guest at the player picker. So the game is found and given first,
    and the player chosen after: a player chosen first finds nothing, and the
    console answers that it knows no such game."""
    reply = console.command('profile-add "%s"' % PLAYER) or ""
    slot = _quoted(reply, "profile")
    if not reply.startswith("ok") or slot is None:
        raise Untried("The console would not add a player to give the game to: %s"
                      % (reply or "no answer"))
    slot = int(slot)
    _give(console, slot, game_id, timeout)
    console.command("set setup done")
    _choose(console, slot, timeout)
    return slot


def _give(console, slot, game_id, timeout):
    """Have the console find the game and give it to the player in `slot`, and
    wait until it has approved the file for them."""
    end = time.time() + timeout
    while True:
        # The console reads its apps folder while the launcher is up, and at
        # any `@open` of an app it does not have (host/src/HostMain.cpp).
        console.host("open %s" % NO_GAME)
        reply = console.command("game %d %s on" % (slot, game_id)) or ""
        if reply.startswith("ok"):
            break
        if "unknown game id" not in reply:
            raise Untried("The console would not give the game to %s: %s"
                          % (PLAYER, reply or "no answer"))
        if time.time() > end:
            raise Untried("The console did not find the game in its apps folder, so it could not "
                          "be given to %s." % PLAYER)
        time.sleep(0.5)
    approved = "[wasm] card: '%s' approved with its file" % game_id
    while not console.said(approved):
        if time.time() > end or console.ended():
            raise Untried("The console took the game for %s but did not approve its file, so "
                          "nobody may play it. A console does that when it refuses what is in "
                          "game.txt; Expansions on a console says what." % PLAYER)
        time.sleep(0.1)


def _choose(console, slot, timeout):
    """Choose the player in `slot` on the player picker, which comes up when
    the first-time setup is put away."""
    tries, end = 0, time.time() + timeout
    while tries < 4 and time.time() < end and not console.ended():
        state = console.wait_walk(lambda s: any(b.get("n") == PLAYER for _i, b in drive.own(s)),
                                  timeout=8)
        if not state:
            # On a television console the phones' card is up from the start,
            # over the picker, until something is pressed: its stops are the
            # only ones and carry no words. A press off them only puts it
            # away (host/src/HostPhones.cpp, claims()).
            spot = drive.card_spot(console.walk)
            if spot:
                console.host("tap %d %d" % spot)
            continue
        tries += 1
        box = next(b["b"] for _i, b in drive.own(state) if b.get("n") == PLAYER)
        console.host("tap %d %d" % drive.centre(box))
        time.sleep(1.0)
        if _quoted(console.command("profiles"), "active") == str(slot):
            return
    seen = [b.get("n") for _i, b in drive.own(console.walk)] if console.walk else []
    raise Untried("The player %s could not be chosen on the picker (it showed %s)."
                  % (PLAYER, ", ".join(repr(n) for n in seen) or "nothing"))


def _open(console, game_id):
    """Open the game as its tile would. Returns 'ok', or 'dimmed' where this
    console does not play it; raises Untried when the console would not open
    a game its player was given."""
    reply = console.host("open %s" % game_id, timeout=90) or ""
    if console.said("[apps] '%s' is a card game this player was not given" % game_id):
        raise Untried("The console refused the game to %s, who had been given it." % PLAYER)
    word = reply.split()[-1] if reply else ""
    if word not in ("ok", "dimmed"):
        raise Untried("The console did not find the game in its apps folder.")
    return word


def _free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def _fresh(name, game_id, files=None):
    """An empty data folder for one run -- a new console every time -- with a
    copy of the game's card folder in it, or of `files` ({name: bytes}), so a
    run never writes into the folder the game is made in."""
    d = RUNS / name
    shutil.rmtree(d, ignore_errors=True)
    src = card.folder(game_id)
    dest = d / "apps" / game_id
    dest.mkdir(parents=True)
    if files is None:
        files = {f.name: f.read_bytes() for f in [src / "game.txt", src / "game.wasm", *src.glob("data*.bin")]}
    for part, data in files.items():
        (dest / part).write_bytes(data)
    (dest / "saves").mkdir()
    return d


# ---- the shapes ------------------------------------------------------------

def shapes(spec):
    """Every shape of console the game is tried on, and what its listing
    says each should do with it."""
    words = spec.get("needs", [])
    needed = needs_mod.mask(words)
    everything = needs_mod.bits()["ALL"]
    out = []

    def add(row, how):
        row["how"] = how
        row["routes"] = drive.routes(how, words)
        row["held"] = " and ".join(drive.WORDS[r] for r in row["routes"])
        out.append(row)

    for scr in devices.board_screens():
        add({"name": "A touchscreen console, %s (%s)" % (scr["size"], ", ".join(scr["devices"])),
             "devices": scr["devices"],
             "key": "touch-%s" % scr["size"], "size": scr["size"], "profile": None,
             "plays": needs_mod.plays(everything, needed), "lacks": []}, "touch")
        if scr["keys"]:
            # Touch as well, and tried above; this run is its keys.
            add({"name": "A console with keys, %s (%s)" % (scr["size"], ", ".join(scr["keys"])),
                 "devices": scr["keys"],
                 "key": "keys-%s" % scr["size"], "size": scr["size"], "profile": None,
                 "plays": needs_mod.plays(everything, needed), "lacks": []}, "keys")
    w, h = devices.host_default()
    for con in needs_mod.consoles():
        if con["cards"] == "none":
            continue
        size = con["display_max"] if con["display"] == "hdmi" and con["display_max"] \
            else "%dx%d" % (w, h)
        stem = Path(con["file"]).stem
        add({"name": "%s, %s" % (con["name"], size), "key": "%s-%s" % (stem, size),
             "devices": [con["name"]], "size": size, "profile": con["file"],
             "plays": needs_mod.plays(con["gives"], needed),
             "lacks": needs_mod.missing(con["gives"], needed)}, drive.controls(con))
    return out


def _profile_env(shape):
    """What makes the PC build the console this shape is."""
    return {"BRAINO_CONSOLE_PROFILE": str(ROOT / shape["profile"])} if shape["profile"] else {}


# ---- reading a frame -------------------------------------------------------

def _bmp(path):
    """(width, height, bytes a pixel, rows top to bottom) of a BMP as SDL
    writes it, without decoding a pixel."""
    data = Path(path).read_bytes()
    if data[:2] != b"BM":
        return None
    offset = int.from_bytes(data[10:14], "little")
    width = int.from_bytes(data[18:22], "little", signed=True)
    height = int.from_bytes(data[22:26], "little", signed=True)
    px = int.from_bytes(data[28:30], "little") // 8
    stride = (width * px + 3) & ~3
    rows = [data[offset + i * stride: offset + i * stride + width * px] for i in range(abs(height))]
    if height > 0:
        rows.reverse()                         # stored bottom row first
    return width, abs(height), px, rows


def drew_something(path, top_fraction):
    """Whether the game's area -- the frame below the top bar -- holds more
    than one flat colour. None if the picture could not be read."""
    got = _bmp(path)
    if not got:
        return None
    width, height, px, rows = got
    area = rows[int(height * top_fraction) + 1:]
    if not area or px == 0:
        return None
    flat = area[0][:px] * width
    return any(row != flat for row in area)


def _wasm_error(con):
    errors = con.said("[wasm] error")
    return errors[0][len("[wasm] "):] if errors else None


def _stopped(con, wait=0, when=""):
    """How the program stopped, if it has, given this long to finish."""
    ended = con.ended(wait)
    crash = con.crashed()
    if crash:
        return "The PC build stopped%s:\n%s" % (when, crash)
    if not ended:
        return None
    return "The PC build stopped by itself%s%s" % (when, ": " + con.all[-1] if con.all else ".")


# ---- pressing it the way the console is held ----------------------------------

FINGER = {"drawing", "dragging", "quick-taps"}   # what only a finger gives


class _Play:
    """One shape's game, open, and what is needed to judge a press."""

    def __init__(self, con, shape, needs_words, top, scale, phones_port):
        self.con = con
        self.shape = shape
        self.needs = set(needs_words)
        self.top = top                  # first row of the game's area, in logical pixels
        self.scale = scale              # frame pixels to a logical one
        self.port = phones_port
        self.remote = None              # the phone whose Remote tab is pressed
        self.moves = False              # the game changes with nothing pressed
        self.layout = con.layout()

    def idle(self):
        """Whether the game changes with nothing pressed: then only its
        controls changing can show it answered."""
        a = self.con.look()
        time.sleep(1.2)
        b = self.con.look()
        self.moves = self.differs(a, b) or drive.boxes_of(a[1]) != drive.boxes_of(b[1])

    def differs(self, a, b):
        """Whether the game's area changed, but for where the selector's ring
        may be: the one thing in a photograph the game did not draw. The
        crosshair is only in the window."""
        masks = drive.ring_masks(set(drive.boxes_of(a[1])) | set(drive.boxes_of(b[1])), self.scale)
        return drive.differs(a[0], b[0], self.top * self.scale, masks)

    def judge(self, before, after):
        """True (it answered), False (nothing changed) or None (cannot tell:
        the game changes on its own and its controls did not)."""
        if drive.boxes_of(before[1]) != drive.boxes_of(after[1]):
            return True
        if self.moves:
            return None
        return self.differs(before, after)

    def answered(self, before):
        """What a press did: looked at after SETTLE, and again while nothing
        has changed, because other tests may be running beside this one."""
        end = time.time() + ANSWER_S
        time.sleep(SETTLE)
        while True:
            said = self.judge(before, self.con.look())
            if said is not False or time.time() >= end:
                return said
            time.sleep(0.3)

    def owes_answer(self, route):
        """Whether a game that ignored this route has a fault: not when it
        needs a finger that this route does not give (the console's listing
        decides where such a game is played)."""
        return route in ("taps", "phone-pad") or not (self.needs & FINGER)

    # ---- taps on the screen
    def taps(self):
        presses, pressed = [], set()
        for _ in range(PRESSES):
            st = self.con.walk
            targets = [tuple(b["b"]) for _i, b in drive.own(st) if tuple(b["b"]) not in pressed]
            if not targets:
                break
            box = targets[0]
            label = self._label(st, box)
            before = self.con.look()
            self.con.host("tap %d %d" % drive.centre(box))
            presses.append({"what": "tapped %s" % label,
                            "answered": self.answered(before)})
            pressed.add(box)
        if self.layout:
            w, h = self.layout
            ah = h - self.top
            before = self.con.look()
            for fy in (1, 3, 5):
                for fx in (1, 3, 5):
                    self.con.host("tap %d %d" % (w * fx // 6, self.top + ah * fy // 6))
                    time.sleep(0.25)
            presses.append({"what": "tapped nine points across its area",
                            "answered": self.answered(before)})
        return presses, bool(pressed)

    # ---- the selector: the d-pad and A, or a remote's arrows and OK
    def pad_press(self, name):
        self.con.key(name)

    def remote_press(self, name):
        name = "ok" if name == "a" else name
        self.remote.send("key %s 1" % name)
        time.sleep(0.1)
        self.remote.send("key %s 0" % name)
        time.sleep(0.35)

    def selector(self, press, confirm_word):
        presses, pressed = [], set()
        for _ in range(PRESSES):
            # The first arrow only brings the selector up, and a new
            # question puts it away again (host/CLAUDE.md, "The d-pad's
            # selector"), so it is brought back before every press.
            for _try in range(3):
                st = self.con.walk
                if st and st.get("sel", -1) >= 0:
                    break
                press("down")
            st = self.con.walk
            goal = drive.next_goal(st, pressed) if st else None
            if goal is None:
                break
            for arrow in goal[1][:10]:
                press(arrow)
            st = self.con.walk
            sel = st.get("sel", -1) if st else -1
            if sel < 0 or st["boxes"][sel].get("h"):
                break
            box = tuple(st["boxes"][sel]["b"])
            arrows = " ".join(goal[1])
            before = self.con.look()
            press("a")
            presses.append({"what": "%s%s on %s" % (("%s, then " % arrows) if arrows else "",
                                                     confirm_word, self._label(st, box)),
                            "answered": self.answered(before)})
            pressed.add(box)
        return presses, bool(drive.own(self.con.walk))

    def pad(self):
        return self.selector(self.pad_press, "A")

    def phone(self):
        """The phone that is the console's remote: paired, or Untried. A key
        from a phone the console did not take is dropped, and a game is not
        to blame for a key that never reached it."""
        if self.remote is None:
            if not self.con.said(CODE_FIXED):
                raise Untried(NO_HOOKS)
            ph = drive.Phone(self.port)
            if not ph.pair(PAIRING_CODE):
                ph.close()
                raise Untried("The console did not take the test's phone as its remote, though "
                              "it was told the console's code.")
            self.remote = ph
        return self.remote

    def remote_keys(self):
        self.phone()
        return self.selector(self.remote_press, "OK")

    # ---- a phone's touch pad
    def phone_pad(self):
        ph = self.phone()
        presses = []
        if not self.layout:
            return presses, False
        w, h = self.layout
        st = self.con.walk
        boxes = [tuple(b["b"]) for _i, b in drive.own(st)][:PRESSES - 1]
        strokes = [(drive.centre(b), self._label(st, b)) for b in boxes]
        strokes.append(((w // 2, self.top + (h - self.top) // 2), "the middle of its area"))
        for (x, y), label in strokes:
            before = self.con.look()
            for px, py in ((x - 6, y), (x, y), (x + 6, y)):
                ph.send("t d %d %d" % drive.pad_point(px, py, w, h))
                time.sleep(0.06)
            ph.send("t u")
            presses.append({"what": "drew a short stroke across %s" % label,
                            "answered": self.answered(before)})
        return presses, bool(boxes)

    # ---- phones' buzzers on four answers
    def buzzers(self, grid):
        ph = drive.Phone(self.port)
        try:
            ph.send("name %s" % PLAYER)
            time.sleep(0.3)
            ph.send("party 1")
            # "party 1" puts the join card up, and no round opens under it;
            # the card goes by itself. Nothing is pressed to hurry it: with
            # no network the card does not cover the screen, and Back would
            # go to the game's own way out instead.
            what = "buzzed in and answered top left, %s" % self._label(self.con.walk, grid[0])
            # Opening a round and taking a buzz are the console's to do, so
            # where it did not, nothing can be told of the game.
            if not self._phase(ph, ("buzz",), JOIN_CARD_S + 10):
                return [{"what": what + " (no round opened)", "answered": None}], True
            before = self.con.look()
            ph.send("buzz")
            if not self._phase(ph, ("answering",), 5, mine=True):
                return [{"what": what + " (the buzz was not taken)", "answered": None}], True
            ph.send("answer 0")
            return [{"what": what, "answered": self.answered(before)}], True
        finally:
            ph.send("party 0")
            time.sleep(0.3)
            ph.close()

    @staticmethod
    def _phase(ph, phases, seconds, mine=False):
        """Wait until the console tells this phone the buzzers are in one of
        `phases` (and, with mine, that this phone is the one answering)."""
        end = time.time() + seconds
        while time.time() < end:
            st = ph.states[-1] if ph.states else {}
            if st.get("phase") in phases and (not mine or st.get("mine")):
                return True
            time.sleep(0.2)
        return False

    @staticmethod
    def _label(state, box):
        for _i, b in drive.own(state):
            if tuple(b["b"]) == tuple(box) and b.get("n"):
                return "'%s'" % b["n"]
        return "the control at %d,%d" % drive.centre(box)


def _drive(play, out, strict):
    """Press the game by every route the shape is held by, in turn. What was
    pressed goes into out["drive"], what the game has to mend into
    out["problems"], and a route the test could not take into out["faults"]."""
    shape, problems = play.shape, out["problems"]
    routes = list(shape["routes"])
    play.idle()
    for route in routes + ["buzzers"]:
        try:
            if route == "buzzers":
                grid = drive.answer_grid(list(drive.boxes_of(play.con.walk)))
                if shape["how"] != "tv" or not grid:
                    continue
                presses, found = play.buzzers(grid)
            else:
                presses, found = {"taps": play.taps, "pad": play.pad, "remote": play.remote_keys,
                                  "phone-pad": play.phone_pad}[route]()
        except (Untried, OSError) as e:
            # The phone is the test's own hand, so this is no fault of the
            # game -- unless the console stopped under it, which _run() says.
            why = str(e) if isinstance(e, Untried) else \
                "The test's phone could not reach the console's page: %s" % e
            if not play.con.ended(5) and why not in out["faults"]:
                out["faults"].append(why)
            continue
        answers = [p["answered"] for p in presses]
        answered = True if any(a is True for a in answers) else \
            None if any(a is None for a in answers) else False
        entry = {"route": route, "by": drive.WORDS[route], "presses": presses, "answered": answered}
        said = {True: "the game answered", False: "nothing changed",
                None: "cannot tell" if route == "buzzers" else
                "cannot tell (the game changes on its own, and its controls did not)"}[answered]
        entry["line"] = "%s: %d press%s, %s" % (drive.WORDS[route][0].upper() + drive.WORDS[route][1:],
                                                len(presses), "" if len(presses) == 1 else "es", said)
        out["drive"].append(entry)
        if not strict or not play.owes_answer(route):
            continue
        if route in ("pad", "remote") and not found:
            problems.append("Pressed with %s, the selector found nothing to stop on. Draw every "
                            "button, answer and square that can be pressed with braino_button()."
                            % drive.WORDS[route])
        elif answered is False:
            problems.append("Nothing pressed with %s changed the game.%s" % (
                drive.WORDS[route], " Draw what is pressed with braino_button(), and act on the "
                "touch read at its middle." if route in ("pad", "remote") else ""))


# ---- one run ---------------------------------------------------------------

def _run(con, game_id, shape, out, shot, presses, needs_words, strict, port):
    """The game given, opened and pressed on one shape. Returns 'played' or
    'dimmed', or None once out["problems"] says what the game did instead;
    raises Untried where the test itself went wrong."""
    _begin(con)
    out["player"] = "%s (slot %d), given the game" % (PLAYER, as_player(con, game_id))
    if _open(con, game_id) == "dimmed":
        time.sleep(1.5)
        shot("dimmed")
        if shape["plays"]:
            out["problems"].append("The console refused the game, though its listing says "
                                   "this console plays it.")
        return "dimmed"
    if not shape["plays"]:
        out["problems"].append("The console opened the game, though its listing says this "
                               "console lacks: %s." % ", ".join(shape["lacks"]))
    # From here the game's own code runs: what goes wrong is the game's.
    loaded = con.wait_for(lambda l: l.startswith("[wasm] load:") or l.startswith("[wasm] error"),
                          timeout=20)
    if not loaded or loaded.startswith("[wasm] error"):
        out["problems"].append("The console could not start the game: %s"
                               % (_wasm_error(con) or _stopped(con, 5)
                                  or "it said nothing for 20 seconds"))
        return None
    for line in con.said("[wasm] ----"):
        if "area " in line:
            out["area"] = line.rsplit("area ", 1)[1].strip()
    time.sleep(1.0)
    first = shot("first")
    layout = con.layout()
    frame = _bmp(first) if first.exists() else None
    readable = layout and out["area"] and frame
    if presses and not _stopped(con, 0 if readable else 2):
        if not readable:
            raise Untried("The test could not read what the PC build says of itself (its panel, "
                          "the game's area, or a picture of it), so it pressed nothing.")
        ah = int(out["area"].split("x")[1])
        play = _Play(con, shape, needs_words, layout[1] - ah, max(1, frame[0] // layout[0]), port)
        try:
            _drive(play, out, strict)
        finally:
            if play.remote is not None:
                play.remote.close()
        shot("pressed")
    if layout and out["area"] and first.exists():
        ah = int(out["area"].split("x")[1])
        if drew_something(first, (layout[1] - ah) / layout[1]) is False:
            out["problems"].append("The game drew nothing: its area was one flat colour a "
                                   "second after it started. Draw the whole screen on the "
                                   "first frame().")
    error = _wasm_error(con)
    if error:
        out["problems"].append("The console stopped the game: %s" % error)
    stopped = _stopped(con, when=" while the game was open")
    if stopped:
        out["problems"].append(stopped)
    return "played"


def run_shape(game_id, shape, log, presses=True, needs_words=(), strict=True):
    """Open the game on one shape, as a player it was given to, and press it
    the way that console is held. Returns the shape with what happened:

      result    'played' or 'dimmed', as its listing asks; 'failed', for the
                game to mend; 'untried', when the test itself went wrong
      problems  what the game has to mend
      faults    what went wrong with the test
      drive     for each way it was pressed, every press and whether the
                game answered; and player, area and shots."""
    out = dict(shape, result="untried", problems=[], faults=[], shots=[], area=None, drive=[])
    data = _fresh("%s-%s" % (game_id, shape["key"]), game_id)
    extra = _profile_env(shape)
    port = None
    if shape.get("how") == "tv":
        port = _free_port()
        extra.update({"BRAINO_PHONES": "listen", "BRAINO_PHONES_PORT": str(port),
                      "BRAINO_PHONE_CODE": PAIRING_CODE})
    try:
        con = Console(shape["size"], log, data, extra)
    except Untried as e:
        return dict(out, faults=[str(e)])
    shots = []

    def shot(name):
        full = "%s-%s" % (shape["key"], name)
        if con.host("shot %s" % full):
            shots.append(full)
        return data / ("%s.bmp" % full)

    showed = None
    try:
        showed = _run(con, game_id, shape, out, shot, presses, needs_words, strict, port)
    except Untried as e:
        # A program that stopped is why, whatever it was being asked.
        out["faults"].append(_stopped(con, 1) or str(e))
    finally:
        con.close()
        dest = SHOTS / game_id
        dest.mkdir(parents=True, exist_ok=True)
        for name in shots:
            src = data / ("%s.bmp" % name)
            if src.exists():
                shutil.copyfile(src, dest / src.name)
                out["shots"].append("preview/%s/%s" % (game_id, src.name))
        (data / "console.log").write_text("\n".join(con.all), encoding="utf-8")
    out["result"] = "failed" if out["problems"] else "untried" if out["faults"] else showed
    return out


def smoke(game_id, log):
    """The run the model's loop waits on: the game on the smallest panel, as
    a touchscreen console, tapped. Returns the run (run_shape()): its
    problems go back to the model and its faults do not. A game that did not
    answer is said in test(), not here."""
    spec_shapes = [s for s in shapes({"needs": []}) if s["how"] == "touch"]
    smallest = min(spec_shapes, key=lambda s: int(s["size"].split("x")[0]))
    if not program():
        return dict(smallest, result="untried", problems=[], faults=[NO_PROGRAM], shots=[], drive=[])
    return run_shape(game_id, smallest, log, strict=False)


def describe(run):
    """What was pressed on one shape and what the game did, as lines."""
    lines = []
    for d in run.get("drive", []):
        lines.append(d["line"])
        for p in d["presses"]:
            lines.append("  %s: %s" % (p["what"], {True: "answered", False: "no change",
                                                   None: "cannot tell"}[p["answered"]]))
    return lines


def test(spec, log):
    """The game on every shape. Returns {"runs": [...], "problems": [...],
    "faults": [...]}: what the game has to mend and, apart from it, what went
    wrong with the test. Each names the shape it was seen on. It is a pass
    only where both are empty."""
    if not program():
        return {"runs": [], "problems": [], "faults": [NO_PROGRAM]}
    shutil.rmtree(SHOTS / spec["id"], ignore_errors=True)
    result = {"runs": [], "problems": [], "faults": []}
    for shape in shapes(spec):
        log("Trying it on %s, with %s..." % (shape["name"], shape["held"]))
        run = run_shape(spec["id"], shape, lambda _l: None, needs_words=spec.get("needs", []))
        said = {"played": "played", "failed": "FAILED", "untried": "NOT TRIED",
                "dimmed": "shown dimmed, as its listing asks (no %s)"
                          % ", ".join(shape["lacks"]).lower()}[run["result"]]
        log("  %s%s" % (said, (", in an area of %s" % run["area"]) if run["area"] else ""))
        for line in describe(run):
            log("    " + line)
        for kind in ("problems", "faults"):
            for p in run[kind]:
                log("    " + p.splitlines()[0])
                result[kind].append("On %s: %s" % (shape["name"], p))
        result["runs"].append(run)
    return result


def report(tried):
    """What test() found, as lines: the game's problems, then the test's own."""
    lines = [] if not tried["runs"] else ["%d shapes: %s" % (len(tried["runs"]), ", ".join(
        "%d %s" % (sum(1 for r in tried["runs"] if r["result"] == result), said)
        for result, said in (("played", "played"), ("dimmed", "shown dimmed as the listing asks"),
                             ("failed", "failed"), ("untried", "not tried"))))]
    lines += tried["problems"]
    if tried["faults"]:
        lines += [NOT_THE_GAME] + tried["faults"]
    return lines


# ---- playing it by hand ----------------------------------------------------

_windows = {}                       # (game id, shape key) -> the Console in that window
_opening = threading.Lock()         # one Play at a time: each makes its folder afresh


def play_shapes():
    """The shapes a person can play the game as: each panel and each console,
    once. A board tried again for its keys is one shape here, since the
    keyboard is always there beside the pointer."""
    once = {}
    for s in shapes({}):
        once.setdefault((s["size"], s["profile"]), s)
    return list(once.values())


def window_panel(shape):
    """The panel a shape's window is given: the console's own, but for a
    television's. That one's pixels do not fit on a laptop, and a window too
    big for the screen is cut off rather than shrunk; at twice its layout the
    console lays out exactly the same and draws a quarter or less of it."""
    w, h = (int(n) for n in shape["size"].split("x"))
    cw, ch = devices.canvas()
    scale = min(w // cw, h // ch)           # the UI scale: host/CLAUDE.md
    if shape["how"] != "tv" or scale <= 2:
        return shape["size"]
    return "%dx%d" % (2 * (w // scale), 2 * (h // scale))


def play(game_id, key, log, files=None):
    """Open the game in the PC build's own window, as the shape of console
    `key` names, to be played by hand by a player it was given to. Returns
    None once the console has opened it, or why it did not. `files` is what a
    card would hold, where that is not the folder the game is made in."""
    if not program():
        return NO_PROGRAM
    shape = next((s for s in play_shapes() if s["key"] == key), None)
    if shape is None:
        return "There is no shape of console called '%s'." % key
    if not files and not (card.folder(game_id) / "game.wasm").exists():
        return "The game has not been built yet, so there is nothing to play."
    log("Opening %s on %s..." % (game_id, shape["name"]))
    with _opening:
        before = _windows.pop((game_id, key), None)
        if before:
            before.close()
        try:
            dimmed = _play_in_window(game_id, shape, log, files)
        except Untried as e:
            return str(e)
    log("Opened it in a window of its own%s, for the player %s. Close the window when you are "
        "done." % (", which shows it dimmed, as its listing asks" if dimmed else "", PLAYER))
    return None


def _play_in_window(game_id, shape, log, files=None):
    """Two runs of one console: the first out of sight, in which the player is
    made, given the game and chosen, and then the window. A player who is not
    the administrator is still the one chosen when a console starts again.
    Returns whether the console shows the game dimmed."""
    # No phones: a console under a television opens its page to the network
    # and shows the card for joining it over the game, and in a window the
    # pointer and the keyboard are the remote.
    env = dict(_profile_env(shape), BRAINO_PHONES="0")
    panel = window_panel(shape)
    data = _fresh("%s-play-%s" % (game_id, shape["key"]), game_id, files)
    hidden = Console(panel, log, data, env)
    try:
        _begin(hidden)
        as_player(hidden, game_id)
    except Untried as e:
        raise Untried(_stopped(hidden, 1) or str(e))
    finally:
        hidden.close()
    con = Console(panel, log, data, env, window=True)
    _windows[(game_id, shape["key"])] = con
    try:
        if _open(con, game_id) == "dimmed":
            return True
    except Untried as e:
        why = _stopped(con, 1) or str(e)
        con.close()
        raise Untried(why)
    loaded = con.wait_for(lambda l: l.startswith("[wasm] load:") or l.startswith("[wasm] error"),
                          timeout=20)
    if not loaded or loaded.startswith("[wasm] error"):
        # The window stays: the console's own screen says so too.
        raise Untried("The console could not start the game: %s" % (
            _wasm_error(con) or _stopped(con, 5) or "it said nothing for 20 seconds"))
    return False


def close_windows():
    """Close every window play() opened. A program whose maker has gone would
    be ended by the next line it says, in the middle of a game."""
    for con in _windows.values():
        con.close()
    _windows.clear()


atexit.register(close_windows)
