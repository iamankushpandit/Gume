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
player until the administrator gives it to them, and Guest is given none
(src/wasm/CardGrant.h), so each run adds a player over the serial console,
gives it the game with `game <slot> <id> on` and chooses it on the picker,
as the administrator and a player would on a console.

A shape passes when the program did what the listing says it should there:
played the game (loaded, drew, answered presses by that console's own
controls, still running), or showed it dimmed with the Compatibility screen.
Real consoles are not tried here.

Which program: $BRAINO_HOST_BIN, a PC build made with -DBRAINO_CARD_GAMES=ON
and -DBRAINO_TEST_HOOKS=ON (no other build reads the '@' lines, logs what is
on the screen or takes the television shape's pairing code, so every shape
needs it); or the one build() makes in .game-maker/build/native where the
computer has cmake, a C++ compiler and SDL2. The web build (host/web/, what the maker's
setup can build on any computer) does not carry the card-game runtime yet:
see README.md, "What is not done".
"""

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
JOIN_CARD_S = 20         # the phones' join card (host/src/HostPhonesState.h, JOIN_CARD_MS)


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
    """One running PC build, driven through standard input."""

    def __init__(self, panel, log, data_dir, extra_env=None):
        self.log = log
        self.data = Path(data_dir)
        self.data.mkdir(parents=True, exist_ok=True)
        env = dict(os.environ)
        env.update({"BRAINO_HOST_COMMANDS": "1", "BRAINO_PANEL": panel,
                    "BRAINO_DATA_DIR": self.data.as_posix(),
                    # what is on screen and which control is selected, a line a change
                    "BRAINO_WALK_LOG": "1",
                    "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"})
        env.pop("BRAINO_APPS", None)            # the run's own <data dir>/apps
        env.update(extra_env or {})
        self.proc = subprocess.Popen(program(), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                                     errors="replace", bufsize=1, env=env, cwd=str(ROOT),
                                     **local.no_window())
        self.lines = queue.Queue()
        self.all = []
        self.walk = None                        # the screen as the walk log last said it
        self.looks = 0
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in self.proc.stdout:
            line = line.rstrip("\r\n")
            state = drive.walk_state(line)
            if state is not None:
                self.walk = state               # kept out of the log: it is a line a change
                continue
            self.all.append(line)
            self.lines.put(line)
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

    def close(self):
        if self.proc.poll() is None:
            self.send("@quit")
            try:
                self.proc.wait(10)
            except subprocess.TimeoutExpired:
                self.proc.kill()


def _prepare(console):
    """Unlock the console and skip the first-time questions."""
    if not console.command("unlock 0000", timeout=90):
        return False
    console.command("set setup done")
    return True


def _quoted(reply, key):
    found = re.search(r'\b%s="([^"]*)"' % re.escape(key), reply or "")
    return found.group(1) if found else None


def as_player(console, game_id, timeout=20):
    """Add PLAYER, choose it on the picker and give it the game, over the
    console's own commands and screens. Returns (slot, None), or (None, why).

    A card game is the administrator's until it is given to a player, and
    Guest is given none (src/wasm/CardGrant.h), so a game opened as Guest is
    refused. The rule stays as it is; the test is played the way a player
    would get to the game."""
    reply = console.command('profile-add "%s"' % PLAYER) or ""
    slot = _quoted(reply, "profile")
    if not reply.startswith("ok") or slot is None:
        return None, "The console would not add a player to give the game to: %s" % (reply or "no answer")
    slot = int(slot)
    console.host("open profiles")
    chosen = False
    tries, end = 0, time.time() + max(timeout, JOIN_CARD_S + 10)
    while tries < 4 and time.time() < end:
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
            chosen = True
            break
    if not chosen:
        seen = [b.get("n") for _i, b in drive.own(console.walk)] if console.walk else []
        return None, ("The player %s could not be chosen on the picker (it showed %s)."
                      % (PLAYER, ", ".join(repr(n) for n in seen) or "nothing"))
    # Choosing went home, where the launcher reads the apps folder: until it
    # has, the console does not know the game's id.
    end = time.time() + timeout
    while True:
        reply = console.command("game %d %s on unsigned" % (slot, game_id)) or ""
        if reply.startswith("ok"):
            return slot, None
        if time.time() > end or "unknown game id" not in reply:
            return None, "The game could not be given to %s: %s" % (PLAYER, reply or "no answer")
        time.sleep(0.5)


def _free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def _fresh(name, game_id):
    """An empty data folder for one run -- a new console every time -- with a
    copy of the game's card folder in it, so a run never writes into the
    folder that will be copied to a card."""
    d = RUNS / name
    shutil.rmtree(d, ignore_errors=True)
    src = card.folder(game_id)
    dest = d / "apps" / game_id
    dest.mkdir(parents=True)
    for part in ("game.txt", "game.wasm"):
        shutil.copyfile(src / part, dest / part)
    card.copy_files(sorted(src.glob("data*.bin")), dest)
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
             "key": "touch-%s" % scr["size"], "size": scr["size"], "profile": None,
             "plays": needs_mod.plays(everything, needed), "lacks": []}, "touch")
        if scr["keys"]:
            # Touch as well, and tried above; this run is its keys.
            add({"name": "A console with keys, %s (%s)" % (scr["size"], ", ".join(scr["keys"])),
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
             "size": size, "profile": con["file"],
             "plays": needs_mod.plays(con["gives"], needed),
             "lacks": needs_mod.missing(con["gives"], needed)}, drive.controls(con))
    return out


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


# ---- one run ---------------------------------------------------------------

def _wasm_error(con):
    errors = con.said("[wasm] error")
    return errors[0][len("[wasm] "):] if errors else None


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

    def differs(self, a, b, extra=()):
        masks = drive.ring_masks(set(drive.boxes_of(a[1])) | set(drive.boxes_of(b[1])), self.scale)
        return drive.differs(a[0], b[0], self.top * self.scale, list(masks) + list(extra))

    def judge(self, before, after, extra=()):
        """True (it answered), False (nothing changed) or None (cannot tell:
        the game changes on its own and its controls did not)."""
        if drive.boxes_of(before[1]) != drive.boxes_of(after[1]):
            return True
        if self.moves:
            return None
        return self.differs(before, after, extra)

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
            time.sleep(SETTLE)
            presses.append({"what": "tapped %s" % label,
                            "answered": self.judge(before, self.con.look())})
            pressed.add(box)
        if self.layout:
            w, h = self.layout
            ah = h - self.top
            before = self.con.look()
            for fy in (1, 3, 5):
                for fx in (1, 3, 5):
                    self.con.host("tap %d %d" % (w * fx // 6, self.top + ah * fy // 6))
                    time.sleep(0.25)
            time.sleep(SETTLE)
            presses.append({"what": "tapped nine points across its area",
                            "answered": self.judge(before, self.con.look())})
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
            time.sleep(SETTLE)
            presses.append({"what": "%s%s on %s" % (("%s, then " % arrows) if arrows else "",
                                                     confirm_word, self._label(st, box)),
                            "answered": self.judge(before, self.con.look())})
            pressed.add(box)
        return presses, bool(drive.own(self.con.walk))

    def pad(self):
        return self.selector(self.pad_press, "A")

    def phone(self):
        if self.remote is None:
            self.remote = drive.Phone(self.port)
            self.remote.pair(PAIRING_CODE)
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
            points = [(x - 6, y), (x, y), (x + 6, y)]
            for px, py in points:
                ph.send("t d %d %d" % drive.pad_point(px, py, w, h))
                time.sleep(0.06)
            ph.send("t u")
            time.sleep(SETTLE)
            crosshair = [drive.point_mask(px, py, self.scale) for px, py in points]
            presses.append({"what": "drew a short stroke across %s" % label,
                            "answered": self.judge(before, self.con.look(), crosshair)})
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
            if not self._phase(ph, ("buzz",), JOIN_CARD_S + 10):
                return [{"what": what + " (no round opened)", "answered": False}], True
            before = self.con.look()
            ph.send("buzz")
            if not self._phase(ph, ("answering",), 5, mine=True):
                return [{"what": what + " (the buzz was not taken)", "answered": False}], True
            ph.send("answer 0")
            time.sleep(SETTLE)
            return [{"what": what, "answered": self.judge(before, self.con.look())}], True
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


def _drive(play, problems, strict):
    """Every route the shape is held by, in turn. Returns the report."""
    shape = play.shape
    routes = list(shape["routes"])
    report = []
    play.idle()
    for route in routes + ["buzzers"]:
        if route == "buzzers":
            grid = drive.answer_grid(list(drive.boxes_of(play.con.walk)))
            if shape["how"] != "tv" or not grid:
                continue
            presses, found = play.buzzers(grid)
        else:
            presses, found = {"taps": play.taps, "pad": play.pad, "remote": play.remote_keys,
                              "phone-pad": play.phone_pad}[route]()
        answers = [p["answered"] for p in presses]
        answered = True if any(a is True for a in answers) else \
            None if any(a is None for a in answers) else False
        entry = {"route": route, "by": drive.WORDS[route], "presses": presses, "answered": answered}
        said = {True: "the game answered", False: "nothing changed",
                None: "cannot tell (the game changes on its own, and its controls did not)"}[answered]
        entry["line"] = "%s: %d press%s, %s" % (drive.WORDS[route][0].upper() + drive.WORDS[route][1:],
                                                len(presses), "" if len(presses) == 1 else "es", said)
        report.append(entry)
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
    return report


# ---- one run ---------------------------------------------------------------

def run_shape(game_id, shape, log, presses=True, needs_words=(), strict=True):
    """Open the game on one shape, as a player it was given to, and press it
    the way that console is held. Returns the shape with what happened:
    result ('played', 'dimmed' or 'failed'), problems, area, shots, and
    drive -- for each way it was pressed, every press and whether the game
    answered."""
    out = dict(shape, result="failed", problems=[], shots=[], area=None, drive=[])
    data = _fresh("%s-%s" % (game_id, shape["key"]), game_id)
    extra = {"BRAINO_CONSOLE_PROFILE": str(ROOT / shape["profile"])} if shape["profile"] else {}
    port = None
    if shape.get("how") == "tv":
        port = _free_port()
        extra.update({"BRAINO_PHONES": "listen", "BRAINO_PHONES_PORT": str(port),
                      "BRAINO_PHONE_CODE": PAIRING_CODE})
    con = Console(shape["size"], log, data, extra)
    shots = []

    def shot(name):
        full = "%s-%s" % (shape["key"], name)
        if con.host("shot %s" % full):
            shots.append(full)
        return data / ("%s.bmp" % full)

    play = None
    try:
        if not _prepare(con):
            out["problems"].append("The PC build did not start.")
            return out
        slot, why = as_player(con, game_id)
        if why:
            out["problems"].append(why)
            return out
        out["player"] = "%s (slot %d), given the game" % (PLAYER, slot)
        reply = con.host("open %s" % game_id) or ""
        word = reply.split()[-1] if reply else "nothing"
        if word == "unknown" or not reply:
            out["problems"].append("The console did not find the game in its apps folder.")
            return out
        time.sleep(0.5)
        if con.said("[apps] '%s' is a card game this player was not given" % game_id):
            out["problems"].append("The console refused the game to %s, who was given it." % PLAYER)
            return out
        if word == "dimmed":
            time.sleep(1.5)
            shot("dimmed")
            if shape["plays"]:
                out["problems"].append("The console refused the game, though its listing says "
                                       "this console plays it.")
            else:
                out["result"] = "dimmed"
            return out
        if not shape["plays"]:
            out["problems"].append("The console opened the game, though its listing says this "
                                   "console lacks: %s." % ", ".join(shape["lacks"]))
        loaded = con.wait_for(lambda l: l.startswith("[wasm] load:") or l.startswith("[wasm] error"),
                              timeout=20)
        if not loaded or loaded.startswith("[wasm] error"):
            out["problems"].append("The console could not start the game: %s"
                                   % (_wasm_error(con) or "it said nothing for 20 seconds"))
            return out
        for line in con.said("[wasm] ----"):
            if "area " in line:
                out["area"] = line.rsplit("area ", 1)[1].strip()
        time.sleep(1.0)
        first = shot("first")
        layout = con.layout()
        frame = _bmp(first) if first.exists() else None
        if presses and layout and out["area"] and frame:
            ah = int(out["area"].split("x")[1])
            scale = max(1, frame[0] // layout[0])
            play = _Play(con, shape, needs_words, layout[1] - ah, scale, port)
            try:
                out["drive"] = _drive(play, out["problems"], strict)
            except OSError as e:
                out["problems"].append("A phone could not reach the console's page: %s" % e)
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
        crash = con.crashed()
        if crash:
            out["problems"].append("The PC build stopped:\n%s" % crash)
        elif con.proc.poll() is not None:
            out["problems"].append("The PC build stopped by itself while the game was open.")
        if not out["problems"]:
            out["result"] = "played"
        return out
    finally:
        if play is not None and play.remote is not None:
            play.remote.close()
        con.close()
        dest = SHOTS / game_id
        dest.mkdir(parents=True, exist_ok=True)
        for name in shots:
            src = data / ("%s.bmp" % name)
            if src.exists():
                shutil.copyfile(src, dest / src.name)
                out["shots"].append("preview/%s/%s" % (game_id, src.name))
        (data / "console.log").write_text("\n".join(con.all), encoding="utf-8")


def smoke(game_id, log):
    """The run the model's loop waits on: the game on the smallest panel, as
    a touchscreen console, tapped. Returns its problems; a game that did not
    answer is said in test(), not here."""
    if not program():
        return ["There is no PC build with card games to try the game in."]
    spec_shapes = [s for s in shapes({"needs": []}) if s["how"] == "touch"]
    smallest = min(spec_shapes, key=lambda s: int(s["size"].split("x")[0]))
    return run_shape(game_id, smallest, log, strict=False)["problems"]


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
    """The game on every shape. Returns {"runs": [...], "problems": [...]}:
    a problem names the shape it was seen on."""
    if not program():
        return {"runs": [], "problems": ["There is no PC build with card games to try the game "
                                         "in (see tools/game_maker/README.md)."]}
    shutil.rmtree(SHOTS / spec["id"], ignore_errors=True)
    result = {"runs": [], "problems": []}
    for shape in shapes(spec):
        log("Trying it on %s, with %s..." % (shape["name"], shape["held"]))
        run = run_shape(spec["id"], shape, lambda _l: None, needs_words=spec.get("needs", []))
        said = {"played": "played", "failed": "FAILED",
                "dimmed": "shown dimmed, as its listing asks (no %s)"
                          % ", ".join(shape["lacks"]).lower()}[run["result"]]
        log("  %s%s" % (said, (", in an area of %s" % run["area"]) if run["area"] else ""))
        for line in describe(run):
            log("    " + line)
        for p in run["problems"]:
            log("    " + p.splitlines()[0])
            result["problems"].append("On %s: %s" % (shape["name"], p))
        result["runs"].append(run)
    return result


def play(game_id, size, log):
    """Open the game in the PC build's own window, to be played by hand, as
    a player it was given to."""
    if not program():
        return False
    data = _fresh("%s-play" % game_id, game_id)
    # The player is made and chosen first, out of sight; a player who is not
    # the administrator is still chosen when the console starts again.
    setup = Console(size, lambda _l: None, data)
    try:
        why = "The PC build did not start." if not _prepare(setup) else as_player(setup, game_id)[1]
    finally:
        setup.close()
    if why:
        log(why)
        return False
    env = dict(os.environ, BRAINO_PANEL=size, BRAINO_DATA_DIR=data.as_posix(),
               BRAINO_HOST_COMMANDS="1")
    env.pop("BRAINO_APPS", None)
    proc = subprocess.Popen(program(), stdin=subprocess.PIPE, text=True, env=env, cwd=str(ROOT))
    proc.stdin.write("@open %s\n" % game_id)
    proc.stdin.flush()
    log("Opened %s in a window at %s, as %s. Close the window when you are done."
        % (game_id, size, PLAYER))
    return True
