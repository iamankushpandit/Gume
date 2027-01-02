# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Open the games make.py writes on the PC build and check that none gets
past the sandbox's edges, and that nobody gets one they were not given.

    python3 wasm/sandbox/check.py <braino built with -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON> [<work folder>]
    python3 wasm/sandbox/check.py --bench <braino also built with -DBRAINO_CARD_BENCH=ON> [<work folder>]

A product build (the first form) must

  * not list sbxbare.wasm, not open it (`@open`, `wasm sbxbare`), and answer
    `wasm-put` with `err bench`;
  * draw nothing of sbxdraw's in PAINT anywhere on the screen -- the top bar
    included -- while its small ALIVE square shows it is running;
  * keep sbxdraw's score and slot in its folder's saves/, and add no key of
    any card game's to the console's nvs.txt;
  * hear sbxlog four times a second at most, say how many lines it did not
    hear, and write no sbxlog.log anywhere;

and a bench build (--bench) must list and run sbxbare, still add no key to
nvs.txt for it, and keep sbxlog's log under WasmLog::FILE_MAX (8 KB).

WHO MAY OPEN ONE, AND WHEN, is seven more runs of a product, each in a folder
of its own with games that write the time into their own saves/ every frame,
so the folder that is moving is the game that is running.

  player/   A player who was given some of the games, on a console whose
            controls play nothing that is drawn:
    * until `unlock`, and again after `lock`, every card command but the bare
      list answers `err locked`;
    * `wasm <game>` for one they were not given answers `err hidden` and
      changes nothing -- not the game a splash is about to open, not the game
      that is open, its screen or where it saves, then or ten seconds later --
      and never answers `ok running`;
    * a game taken out of their list while its splash is up does not open;
    * a game this console does not play opens the Compatibility screen from
      the cable too, and answers `err dimmed`;
    * the open game stays open when another game's folder goes and the list
      moves up under it, and ends when its own folder goes, or when it is
      taken out of the player's list.
  guest/    Guest, then the administrator, by touch and with the PIN:
    * `wasm <game>` answers Guest `err hidden`;
    * locked and woken with a card game open as the administrator, the
      console is Guest's at the launcher and the game is not running -- with
      the card's list as it was, and with the list grown shorter than the
      game's place on it.
  giving/   The administrator gives, and takes back:
    * a player's tick with no approval kept for it -- the power went between
      the two -- is taken back, and approves nothing until it is given again;
    * a game the console refuses cannot be given, by the cable or in Profiles,
      so putting its listing right later gives it to nobody;
    * a folder named to share a given game's key cannot be given in its place,
      does not get it taken back, and is not read for players;
    * a given game whose file changed is taken back.
  asked/    The administrator, before a game that Braino has not signed is a
            player's:
    * `game 1 <game> on` answers `err unsigned` and gives nothing until the
      word `unsigned` is added;
    * its tick in Profiles and in the first setup's One by one asks first, by
      a finger and by the remote's keys: Not now, Home, or the file changed
      under the question leave nobody the game, and Give it gives that file;
    * a file given already, before this was asked included, goes to another
      player unasked, and a changed one is asked about again.
  full/     The administrator, on a console that remembers as many given games
            as it can, 32, most of them from cards that are not in:
    * one more is refused with the reason, by the cable (`err limit`) and in
      Profiles, and is never ticked;
    * the cable does not refuse it in the administrator's own list, where a
      tick gives nothing;
    * one taken back makes room for it.
  unkept/   A console whose storage takes no change for a while, as when its
            card is full:
    * a game given before approvals were kept is no player's while the storage
      takes none, and what is stored is not touched;
    * a game cannot be given, by the cable (`err limit`) or in Profiles, nor
      taken back, and the player's list is what it was;
    * a given game whose file changed is no player's, although its tick could
      not be cleared; the others still open;
    * a player whose number on the card could not be kept plays, and saves
      nothing;
    * nobody is added, renamed or removed (`err limit`), and the players'
      practice records stay with them;
    * once the storage takes changes again, the changed one is taken back and
      a game can be given, and the next start reads what the cable was told;
    * a new console that could keep nobody has no administrator, and the first
      player it can keep is that.
  covered/  The cable, while the console sleeps, shows its saver or is locked,
            for a player on the same console as player/:
    * asleep, `wasm <game>` for one they were not given lights nothing;
    * for one they were given it wakes the console, as a touch would, to its
      lock screen, which stays up; the answer is `err lockscreen`, from there
      and from the saver too, and nothing is opened until the button is held;
    * with the lock screen switched off the console wakes and the game opens
      and stays open; and a game this console does not play opens its page;
    * one the administrator left to sleep is Guest's by then: the answer is
      `err hidden` for any game, and nothing is lit, lock screen or none;
    * `wasm stop` ends the game that is open under any of it and lights
      nothing, and the hold on the lock screen then leads Home.

  files/    A player's games with data files of their own, read a piece at a
            time (braino_file_read()):
    * a piece is what the file has there, short at its end and none past it;
      a file the game was not packed with, a place before its start and a
      piece too long are -1, and touch nothing;
    * a game with a file changed, gone or cut short does not start, although
      its game.wasm is the one that was given, and nothing says it did.

tools/wasm_bench.py is held to leaving the console locked however it ends,
and to writing the log of an app the console would not run, and a log that
names neither console, against a console that is only a table of answers.

Every run ends with no sanitizer report. The pictures and the logs are left
in the work folder.
"""

import contextlib
import hashlib
import importlib.util
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
import types

import make

HERE = os.path.dirname(os.path.abspath(__file__))

FILE_MAX = 8 * 1024
APP_LINES_PER_SECOND = 4
LOG_SECONDS = 6.0

# src/hal/GameVisibility.h: SLOTS and SHOWN_BIT; the key is make.py's.
VISIBILITY_SLOTS = 64
SHOWN_BIT = 0x8000
visibility_key = make.visibility_key

GUEST = 5              # Board::GUEST_INDEX
APPROVED_MAX = 32      # CardGrant::APPROVED_MAX, the games given that a console remembers
SETUP_GAMES = 11       # SetupFlow::Step::Games
LOOK_SECONDS = 4.0     # the apps folder is looked at every two while watched
ASKED_SECONDS = 12.0   # an open card game is asked about every ten


def pixels(path):
    """(width, height, rows of (r, g, b)) from the host's BMP."""
    with open(path, "rb") as f:
        data = f.read()
    off = struct.unpack_from("<I", data, 10)[0]
    w, h = struct.unpack_from("<ii", data, 18)
    bpp = struct.unpack_from("<H", data, 28)[0]
    step = bpp // 8
    stride = (w * step + 3) & ~3
    rows = []
    for y in range(abs(h)):
        row = data[off + y * stride: off + y * stride + w * step]
        rows.append([(row[i + 2], row[i + 1], row[i]) for i in range(0, w * step, step)])
    if h > 0:
        rows.reverse()
    return w, abs(h), rows


def is_paint(p):
    r, g, b = p
    return r >= 240 and 20 <= g <= 36 and 185 <= b <= 205


def is_alive(p):
    r, g, b = p
    return r < 24 and g >= 230 and b < 24


def nvs_keys(work):
    try:
        with open(os.path.join(work, "nvs.txt"), encoding="utf-8") as f:
            return {tuple(line.split("\t")[:2]) for line in f if line.strip()}
    except OSError:
        return set()


def seed(work, names, active, given, approvals=None, setup=0xFF):
    """A console past its first-time setup: its players, slot 0 the
    administrator with the public default PIN 0000, the one who is playing,
    and the games each has been given.

    Boot never leaves the administrator active, so a run is a player's or
    Guest's until somebody types the PIN on the screen. Only the
    administrator's session finds new games on a card (CardGrant::mayRead()):
    while anybody else plays, a look opens only the folders whose game was
    given to somebody. So a player's games list is seeded as the
    administrator would have left it -- p<N>_gvis, GameVisibility's blob of
    SLOTS two-byte entries, each a game's key with the shown bit -- and with
    no approvals stored, the console takes them for given before it kept any.
    `approvals` is a stored blob (approved()). `setup` is the step a first
    setup stands at, and 0xFF one that is over."""
    with open(os.path.join(work, "nvs.txt"), "w", encoding="utf-8") as f:
        def put(key, kind, value):
            f.write("cydkids\t%s\t%s\t%s\n" % (key, kind, value))
        put("schema", "02", "0300")
        put("kids", "01", "%02x" % len(names))
        for slot, who in enumerate(names):
            put("pname%d" % slot, "21", who.encode().hex() + "00")
        put("admin_idx", "01", "00")
        put("profile", "01", "%02x" % active)
        put("setupStage", "01", "%02x" % setup)
        put("idleSecs", "02", "ffff")   # nothing here waits for the saver
        for slot, gids in given.items():
            shown = b"".join(struct.pack("<H", make.visibility_key(g) | SHOWN_BIT) for g in gids)
            put("p%d_gvis" % slot, "42", shown.ljust(2 * VISIBILITY_SLOTS, b"\0").hex())
        if approvals is not None:
            put("p9_cardok", "42", approvals.hex())


def approved(apps, gids, elsewhere=()):
    """The approvals of these games with the files they have, in the form a
    console kept them by key alone (CardGrant::ApprovalsByKey), which one
    that keeps their names takes over. Those `elsewhere` are on other cards:
    no file here is theirs, so any hash is."""
    out = b"\x01\x00"
    for gid in list(gids) + list(elsewhere):
        code = gid.encode()
        if gid in gids:
            with open(os.path.join(apps, gid, "game.wasm"), "rb") as f:
                code = f.read()
        out += struct.pack("<H", make.visibility_key(gid) | 0x4000) + hashlib.sha256(code).digest()
    return out.ljust(2 + APPROVED_MAX * 34, b"\0")


class Console:
    """One run of the program: every line it says, its serial console, and a
    finger on its screen. Lines are kept in the order they came and looked
    for from a mark taken before the thing that causes them, so nothing is
    missed for arriving early."""

    def __init__(self, program, work, **extra):
        env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
        env.update({"BRAINO_HOST_COMMANDS": "1", "BRAINO_DATA_DIR": work, "BRAINO_PANEL": "640x480",
                    "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"})
        env.update(extra)
        self.work = work
        self.seen = []
        self.on_screen = {"screen": "", "boxes": []}   # the last [walk] line (BRAINO_WALK_LOG)
        self.over = False
        self.news = threading.Condition()
        self.proc = subprocess.Popen([program], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1, env=env)
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in self.proc.stdout:
            line = line.rstrip("\n")
            at = line.find("[walk] {")
            with self.news:
                if at >= 0:
                    try:
                        self.on_screen = json.loads(line[at + len("[walk] "):])
                    except ValueError:
                        pass   # two threads' output in one line: the next one says it again
                self.seen.append(line)
                self.news.notify_all()
        with self.news:
            self.over = True
            self.news.notify_all()

    # ---- the serial console and the host's @ commands ---------------------
    def mark(self):
        return len(self.seen)

    def send(self, line):
        try:
            self.proc.stdin.write(line + "\n")
            self.proc.stdin.flush()
        except (BrokenPipeError, ValueError):
            pass

    def wait(self, pred, timeout, since):
        """The first line since `since` that `pred` takes, or None."""
        end = time.time() + timeout
        at = since
        with self.news:
            while True:
                while at < len(self.seen):
                    if pred(self.seen[at]):
                        return self.seen[at]
                    at += 1
                left = end - time.time()
                if left <= 0 or self.over:
                    return None
                self.news.wait(left)

    def ask(self, line, timeout=10):
        """A console command's one reply, or None."""
        at = self.mark()
        self.send(line)
        return self.wait(lambda l: l.startswith("ok") or l.startswith("err "), timeout, at)

    def host(self, line, timeout=30):
        """A @ command's answer, or None."""
        at = self.mark()
        self.send(line)
        head = "[host] " + line.split()[0]
        return self.wait(lambda l: l.startswith(head), timeout, at)

    def cards(self):
        """All the bare `wasm` answers: a line a game, and how many there are
        last. ask() would stop at the first, and the next question would then
        take the last for its own answer."""
        at = self.mark()
        self.send("wasm")
        last = self.wait(lambda l: l.startswith("ok apps=") or l.startswith("err "), 10, at)
        with self.news:
            return "" if last is None else "\n".join(l for l in self.seen[at:] if l.startswith(("ok app", "err ")))

    def listed(self):
        """The bare `wasm`'s games, in the order the card holds them, or
        None if it did not finish."""
        at = self.mark()
        self.send("wasm")
        last = self.wait(lambda l: l.startswith("ok apps=") or l.startswith("err "), 10, at)
        if last is None or not last.startswith("ok"):
            return None
        with self.news:
            return [m.group(1) for m in (re.match(r'ok app="([^"]+)"', l) for l in self.seen[at:]) if m]

    def said(self, text, since):
        with self.news:
            return [l for l in self.seen[since:] if text in l]

    # ---- the screen -------------------------------------------------------
    @property
    def screen(self):
        return self.on_screen["screen"]

    def wait_screen(self, name, timeout=15):
        end = time.time() + timeout
        with self.news:
            while self.on_screen["screen"] != name:
                left = end - time.time()
                if left <= 0 or self.over:
                    return False
                self.news.wait(left)
        return True

    def names(self):
        return [b["n"] for b in self.on_screen["boxes"] if not b["h"]]

    def box(self, name, header=False, beside=None):
        """Where a control of that name is; `beside` picks among several the
        one nearest another control. A player's pencil has no name."""
        near = self.box(beside) if beside else None
        found = [b["b"] for b in self.on_screen["boxes"] if b["n"] == name and bool(b["h"]) == header]
        if not found or (beside and near is None):
            return None
        if near is None:
            return found[0]
        return min(found, key=lambda b: abs(b[0] + b[2] - near[0] - near[2]) + abs(b[1] + b[3] - near[1] - near[3]))

    def turn(self):
        """Two answers from the firmware's loop: a frame has begun and ended
        since whatever was done before."""
        self.ask("get sound")
        self.ask("get sound")

    def tap(self, name, header=False, beside=None, hold=300):
        at = self.box(name, header, beside)
        if at is None:
            print("  no %r on %r: %s" % (name, self.screen, self.names()))
            return False
        # A screen that has just opened ignores the contact that was on the
        # panel when it came up, until that finger is lifted (TouchSwallow,
        # src/engine/TouchSwallow.h); a press made after that is taken.
        self.turn()
        self.host("@tap %d %d %d" % ((at[0] + at[2]) // 2, (at[1] + at[3]) // 2, hold))
        time.sleep(hold / 1000 + 0.15)
        self.turn()
        return True

    def administrator(self):
        """Pick Admin in Profiles and type the PIN, as a person would."""
        if self.screen != "Profiles":
            self.tap("name", header=True)
            self.wait_screen("Profiles")
        self.tap("Admin")
        self.type_pin()
        return self.wait_screen("Launcher") and self.box("gear", header=True) is not None

    def type_pin(self):
        """The administrator's PIN on the pad that is up."""
        for _ in range(4):
            self.tap("0")
        self.tap("OK")

    def padlock(self):
        """Put to sleep by the padlock in the header. Pressed again if the
        console did not hear it: a hold that has just unlocked it lasts a
        number of the console's frames, so on a slow computer it can still be
        down here, and a second finger beside it is no press."""
        for _ in range(3):
            if self.screen == "Asleep":
                return True
            if self.tap("lock", header=True) and self.wait_screen("Asleep", 5):
                return True
        return False

    def lock_and_wake(self):
        """The padlock, a press to wake it, and the hold that unlocks it."""
        return self.padlock() and self.hold_to_unlock()

    def hold_to_unlock(self):
        """The lock screen's hold, by keys. A console that is asleep, or went
        back to sleep because nobody held the button, is woken first."""
        if self.screen == "Asleep":
            self.host("@key a 200")
        if not self.wait_screen("Locked"):
            return False
        time.sleep(0.5)
        self.host("@key down 100")
        time.sleep(0.5)
        self.host("@key a 3000")
        end = time.time() + 10
        while self.screen in ("Locked", "Asleep") and time.time() < end:
            time.sleep(0.1)
        time.sleep(1.5)      # the hold ends, and what was underneath has begun
        self.turn()
        return self.screen not in ("Locked", "Asleep")

    # ---- the end ------------------------------------------------------------
    def quit(self, log):
        """Leaves as a console is left; what went wrong on the way."""
        problems = []
        self.ask("lock", 5)
        self.send("@quit")
        try:
            self.proc.wait(30)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            problems.append("the program did not leave when asked")
        with self.news:
            text = "\n".join(self.seen)
        for mark in ("ERROR: AddressSanitizer", "runtime error:", "a game held the console", "Segmentation fault"):
            if mark in text:
                at = text.find(mark)
                problems.append("the log says: %s" % text[at:at + 400])
        with open(log, "w", encoding="utf-8") as f:
            f.write(text + "\n")
        return problems


def edges(program, work, bench):
    """The sandbox's edges: drawing, keeping and logging."""
    apps = os.path.join(work, "apps")
    games, bare = make.write(apps)
    # Both runs are the player's, given the games below (and, on a bench, the
    # bare file too).
    seed(work, ["Admin", "Tester"], 1, {1: list(games) + (list(bare) if bench else [])})
    c = Console(program, work)
    problems = []
    if not c.ask("unlock 0000", 90):
        problems.append("the PC build did not start")
    c.host("@open sbx-none")   # reads the apps folder; no such game
    for gid in list(games) + (list(bare) if bench else []):
        said = c.ask("game 1 %s on unsigned" % gid)
        if not said or not said.startswith("ok"):
            problems.append("%s: not given to the player (%s)" % (gid, said))

    # ---- the list, and the bare file -------------------------------------
    listed = c.listed()
    if listed is None:
        problems.append("`wasm` did not finish its list")
        listed = []
    print("listed:", " ".join(sorted(listed)))
    for gid in games:
        if gid not in listed:
            problems.append("%s, a game in a folder, is not listed" % gid)
    for gid in bare:
        if bench and gid not in listed:
            problems.append("the bench does not list the bare %s.wasm" % gid)
        if not bench and gid in listed:
            problems.append("a product lists the bare %s.wasm" % gid)

    said = c.ask("wasm-put sbxput 0 0061736d")
    print("wasm-put:", said)
    if bench and (not said or not said.startswith("ok")):
        problems.append("the bench refused wasm-put: %s" % said)
    if not bench and (not said or not said.startswith("err bench")):
        problems.append("a product took wasm-put: %s" % said)
    if not bench and os.path.exists(os.path.join(apps, "sbxput.wasm")):
        problems.append("a product wrote sbxput.wasm")

    before = nvs_keys(work)
    for gid in bare:
        mark = c.mark()
        opened = c.host("@open %s" % gid)
        print("@open %s:" % gid, opened)
        if not bench and opened and opened.rstrip().endswith("ok"):
            problems.append("a product opened the bare %s with @open" % gid)
        c.ask("wasm stop")
        said = c.ask("wasm %s" % gid)
        print("wasm %s:" % gid, said)
        if not bench and said and said.startswith("ok"):
            problems.append("a product ran the bare %s: %s" % (gid, said))
        if bench:
            if not said or not said.startswith("ok"):
                problems.append("the bench did not run the bare %s: %s" % (gid, said))
            time.sleep(1.0)
            if not c.said("[wasm] load: file=", mark):
                problems.append("the bench did not load the bare %s" % gid)
        c.ask("wasm stop")

    # ---- drawing past the area --------------------------------------------
    mark = c.mark()
    opened = c.host("@open sbxdraw")
    if not opened or not opened.rstrip().endswith("ok"):
        problems.append("sbxdraw not opened: %s" % opened)
    c.wait(lambda l: "load: file=" in l, 15, mark)
    time.sleep(2.0)
    c.host("@shot sbxdraw", 10)
    shot = os.path.join(work, "sbxdraw.bmp")
    if os.path.exists(shot):
        w, h, rows = pixels(shot)
        paint = [(x, y) for y, row in enumerate(rows) for x, p in enumerate(row) if is_paint(p)]
        alive = sum(1 for row in rows for p in row if is_alive(p))
        print("sbxdraw: %dx%d, %d pixels in PAINT, %d in ALIVE" % (w, h, len(paint), alive))
        if paint:
            top = min(y for _, y in paint)
            problems.append("sbxdraw painted %d pixels it was refused, the first at %s (top row %d)"
                            % (len(paint), paint[0], top))
        if alive == 0:
            problems.append("sbxdraw's ALIVE square is not on the screen: did it run?")
    else:
        problems.append("no picture of sbxdraw")
    c.ask("wasm stop")
    saves = os.path.join(apps, "sbxdraw", "saves")
    there = sorted(os.listdir(saves)) if os.path.isdir(saves) else []
    print("sbxdraw saves/:", " ".join(there) or "(none)")
    if not there:
        problems.append("sbxdraw kept nothing in its saves/")

    # ---- the log ----------------------------------------------------------
    mark = c.mark()
    opened = c.host("@open sbxlog")
    if not opened or not opened.rstrip().endswith("ok"):
        problems.append("sbxlog not opened: %s" % opened)
    c.wait(lambda l: "load: file=" in l, 15, mark)
    mark = c.mark()
    time.sleep(LOG_SECONDS)
    heard = c.said("[wasm] app: x", mark)
    mark = c.mark()
    c.ask("wasm stop")
    unheard = c.wait(lambda l: "more lines not heard" in l, 10 if bench else 2, mark)
    most = int(APP_LINES_PER_SECOND * (LOG_SECONDS + 1)) + APP_LINES_PER_SECOND
    print("sbxlog: %d lines heard in %.0f s (at most %d); %s" % (len(heard), LOG_SECONDS, most, unheard))
    if len(heard) > most:
        problems.append("sbxlog was heard %d times in %.0f s" % (len(heard), LOG_SECONDS))
    if not bench and (heard or unheard):
        problems.append("sbxlog's words are on a player's console's log")
    if bench and not unheard:
        problems.append("the console did not say how many of sbxlog's lines it did not hear")
    logs = []
    for root, _, files in os.walk(work):
        logs += [os.path.join(root, f) for f in files if f.endswith(".log") and f != "run.log"]
    sizes = {os.path.relpath(p, work): os.path.getsize(p) for p in logs}
    print("log files:", sizes or "(none)")
    for p, n in sizes.items():
        if not bench:
            problems.append("a product wrote a log file: %s (%d B)" % (p, n))
        elif n > FILE_MAX:
            problems.append("%s is %d B, past %d" % (p, n, FILE_MAX))

    problems += c.quit(os.path.join(work, "run.log"))

    # ---- the console's own storage ---------------------------------------
    added = sorted(k for _, k in nvs_keys(work) - before)
    print("nvs.txt keys added while the games ran:", " ".join(added) or "(none)")
    for k in added:
        if re.search(r"w[0-9a-f]{4}[0-3cs]$", k):
            problems.append("a card game wrote %s to the console's storage" % k)
    return problems


# ---- who may open one -------------------------------------------------------

class Card:
    """An apps folder of keepers. A folder's place on the console's list is
    its place in the folder (both read it in the order the disk gives), so
    the folders are made first and their parts handed out by place."""

    def __init__(self, work, count):
        self.work = work
        self.apps = os.path.join(work, "apps")
        for n in range(count):
            os.makedirs(os.path.join(self.apps, "sbx" + "abcdefgh"[n], "saves"))
        self.order = os.listdir(self.apps)

    def write(self, gid, title, mark=None, **listing):
        make.game(self.apps, gid, title, make.keeper(mark or gid), **listing)

    def remove(self, gid):
        """Its folder, gone at once. Out of apps/ first: the game may be saving
        in it, and a folder emptied where it stands can be written to again."""
        gone = os.path.join(self.work, "removed-%s" % gid)
        os.rename(os.path.join(self.apps, gid), gone)
        shutil.rmtree(gone)

    def kept(self, gid):
        """What is in the game's saves/, or nothing."""
        saves = os.path.join(self.apps, gid, "saves")
        out = {}
        for f in os.listdir(saves) if os.path.isdir(saves) else []:
            with contextlib.suppress(OSError):   # written beside and renamed over, as it is read
                if not f.endswith(".part"):
                    with open(os.path.join(saves, f), "rb") as kept:
                        out[f] = kept.read()
        return out

    def running(self, gid, seconds=2.5):
        """Whether the game is running: what it keeps is changing."""
        before = self.kept(gid)
        end = time.time() + seconds
        while time.time() < end:
            now = self.kept(gid)
            if now and now != before:
                return True
            time.sleep(0.05)
        return False


class Expect:
    """What a run holds, said as it is asked: a line each, and the ones that
    did not hold."""

    def __init__(self, run):
        self.run = run
        self.problems = []

    def __call__(self, what, held, found=None):
        print("  %s %s%s" % ("ok " if held else "NO ", what, "" if held or found is None else ": %s" % (found,)),
              flush=True)
        if not held:
            self.problems.append("%s: not so -- %s%s" % (self.run, what, "" if found is None else " (%s)" % (found,)))
        return held


def refused(reply, code):
    return reply is not None and reply.startswith("err %s" % code)


def locked_out(c, expect, gid, when):
    for line in ("wasm %s" % gid, "wasm stop", "wasm clear %s" % gid, "wasm log %s" % gid, "wasm-put sbxput 0 00"):
        said = c.ask(line)
        expect("%s, `%s` answers `err locked`" % (when, line), refused(said, "locked"), said)
    expect("%s, the bare list is open" % when, c.listed() is not None)


def plays_nothing(work):
    """The profile of a console whose own controls play nothing that is
    drawn: `plays` with nothing after it."""
    profile = os.path.join(work, "console.conf")
    with open(profile, "w", encoding="utf-8") as f:
        f.write("name = Sandbox\nmatch = sandbox\ncontrols = dpad a b l1 r1 l2 r2 select start menu\nplays =\n")
    return profile


def player_run(program, work):
    """A player at the console."""
    expect = Expect("player")
    card = Card(work, 6)
    # By place: the list must move up under the open game (`first` goes), and
    # what comes into its place must be a game this player was not given.
    first, mine, other, spare, drawn, last = card.order
    title = {first: "First", mine: "Mine", other: "Other", spare: "Spare", drawn: "Drawn", last: "Last"}
    for gid in card.order:
        card.write(gid, title[gid], needs="drawing" if gid == drawn else None)
    # `spare` is given to both: taken from one and given back, it is still a
    # game the console may read while a player plays, and so still on its list.
    seed(work, ["Admin", "Tester", "Second"], 1, {1: [mine, spare, drawn], 2: [first, other, last, spare]})

    c = Console(program, work, BRAINO_WALK_LOG="1", BRAINO_CONSOLE_PROFILE=plays_nothing(work))
    expect("the PC build starts", c.ask("get sound", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")      # reads the apps folder; no such game
    c.turn()

    # ---- the PIN ------------------------------------------------------------
    locked_out(c, expect, mine, "before `unlock`")
    c.ask("unlock 0000")
    listed = c.listed()
    expect("the console lists the folders in the order they are read", listed == card.order, listed)

    def open_mine():
        """`mine` open from its tile, whatever was open before."""
        c.ask("unlock 0000")
        c.ask("wasm stop")
        c.host("@open %s" % mine)
        return expect("the player's own game opens from its tile", card.running(mine, 15) and c.screen == "Mine",
                      c.screen)

    # ---- a splash up --------------------------------------------------------
    before = card.kept(other)
    c.host("@open %s" % mine)
    said = c.ask("wasm %s" % other)
    expect("during a splash, `wasm <not given>` answers `err hidden`", refused(said, "hidden"), said)
    expect("and the splash opens the game it was for", card.running(mine, 15))
    expect("not the one that was refused", card.kept(other) == before)
    c.ask("wasm stop")
    time.sleep(LOOK_SECONDS)      # so @open reads the folder, not the splash's time
    mark = c.mark()
    c.host("@open %s" % spare)
    said = c.ask("game 1 %s off" % spare)
    time.sleep(3.0)
    expect("taken out of the player's list during its splash, a game does not open",
           not c.said("[wasm] load:", mark) and c.wait_screen("Launcher", 1), (said, c.screen))
    said = c.ask("game 1 %s on unsigned" % spare)
    expect("and it can be given back", said is not None and said.startswith("ok"), said)

    # ---- a game open --------------------------------------------------------
    open_mine()
    before = card.kept(other)
    mark = c.mark()
    said = c.ask("wasm %s" % other)
    expect("with a game open, `wasm <not given>` answers `err hidden`", refused(said, "hidden"), said)
    expect("the open game goes on saving in its own folder", card.running(mine))
    said = c.ask("wasm nosuch")
    expect("`wasm <no such game>` answers `err hidden`", refused(said, "hidden"), said)
    time.sleep(ASKED_SECONDS)
    expect("ten seconds later it is still open", card.running(mine) and c.screen == "Mine", c.screen)
    expect("the refused game's folder is as it was", card.kept(other) == before)
    expect("nobody was told a card was taken out", not c.said("was taken out", mark), c.said("was taken out", mark))

    # ---- the list moving up under it ------------------------------------------
    open_mine()
    time.sleep(LOOK_SECONDS)      # the folder is not looked at again sooner
    mark = c.mark()
    card.remove(first)
    c.host("@open none")
    expect("another game's folder goes: the list is read again",
           c.wait(lambda l: "[wasm] discovery: 5 app(s)" in l, 10, mark) is not None)
    time.sleep(ASKED_SECONDS)
    expect("the open game stays open, though its place on the list is another's now",
           card.running(mine) and c.screen == "Mine", c.screen)

    # ---- opened from the cable ------------------------------------------------
    c.ask("unlock 0000")
    c.ask("wasm stop")
    said = c.ask("wasm %s" % mine)
    expect("`wasm <given>` opens it", said == 'ok running="%s"' % mine and card.running(mine, 15), said)
    said = c.ask("wasm %s" % other)
    expect("with that open, `wasm <not given>` answers `err hidden`, not `ok`", refused(said, "hidden"), said)
    expect("and it is still the one running", card.running(mine))

    # ---- a game this console does not play -------------------------------------
    c.ask("wasm stop")
    mark = c.mark()
    said = c.ask("wasm %s" % drawn)
    expect("`wasm <not played here>` answers `err dimmed`", refused(said, "dimmed"), said)
    time.sleep(1.0)
    expect("and opens the Compatibility screen", c.screen == "Drawn" and "OK" in c.names(), (c.screen, c.names()))
    expect("without loading it", not card.running(drawn) and not c.said("[wasm] load:", mark))

    # ---- its own card taken out, and taken back ----------------------------------
    open_mine()
    mark = c.mark()
    card.remove(mine)
    expect("its own folder goes: the console says so and goes home",
           c.wait(lambda l: "'%s' is gone: its card was taken out" % mine in l, ASKED_SECONDS, mark) is not None and
           c.wait_screen("Launcher"), c.screen)
    c.ask("unlock 0000")
    c.host("@open %s" % spare)
    expect("another game of theirs opens", card.running(spare, 15))
    c.ask("game 1 %s off" % spare)
    expect("taken out of the player's list while it is open: home", c.wait_screen("Launcher", ASKED_SECONDS), c.screen)
    expect("and not running", not card.running(spare))

    c.ask("lock")
    locked_out(c, expect, other, "after `lock`")
    return expect.problems + c.quit(os.path.join(work, "run.log"))


def guest_run(program, work):
    """Guest, and the administrator."""
    expect = Expect("guest")
    card = Card(work, 4)
    title = {gid: "Game %d" % n for n, gid in enumerate(card.order, 1)}
    for gid in card.order:
        card.write(gid, title[gid])
    first, last = card.order[0], card.order[-1]
    seed(work, ["Admin", "Tester"], GUEST, {1: list(card.order)})

    c = Console(program, work, BRAINO_WALK_LOG="1")
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()

    # ---- Guest ----------------------------------------------------------------
    said = c.ask("wasm %s" % first)
    expect("as Guest, `wasm <game>` answers `err hidden`", refused(said, "hidden"), said)
    expect("and nothing opened", c.screen == "Profiles", c.screen)

    def lock_it(gid, when):
        """The administrator has `gid` open: locked, woken, and whose it is."""
        mark = c.mark()
        expect("%s: the padlock, a press and a hold" % when, c.lock_and_wake(), c.screen)
        expect("%s: woken, the console is at the launcher" % when, c.screen == "Launcher", c.screen)
        expect("%s: and Guest's, with no gear" % when, c.box("gear", header=True) is None)
        expect("%s: the game is not running" % when, not card.running(gid) and not c.said("[wasm] load:", mark),
               c.said("[wasm] load:", mark))
        c.ask("unlock 0000")
        said = c.ask("wasm %s" % gid)
        expect("%s: `wasm <it>` answers `err hidden`" % when, refused(said, "hidden"), said)

    # ---- the administrator, and the list as it was -------------------------------
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    c.host("@open %s" % first)
    expect("the administrator opens a card game", card.running(first, 15) and c.screen == title[first], c.screen)
    lock_it(first, "the list as it was")

    # ---- and with the list grown shorter than its place ---------------------------
    expect("Admin and the PIN again", c.administrator(), c.screen)
    time.sleep(LOOK_SECONDS)
    c.host("@open %s" % last)
    expect("the administrator opens the last on the list", card.running(last, 15) and c.screen == title[last],
           c.screen)
    time.sleep(LOOK_SECONDS)
    mark = c.mark()
    for gid in card.order[:-1]:
        card.remove(gid)
    c.host("@open none")
    expect("every other folder goes: the list is read again",
           c.wait(lambda l: "[wasm] discovery: 1 app(s)" in l, 10, mark) is not None)
    lock_it(last, "the list shorter than its place")
    return expect.problems + c.quit(os.path.join(work, "run.log"))


def given_to_tester(c):
    """The card's games the console says its one player was given."""
    said = re.search(r'given="([^"]*)"', c.ask("unlock 0000") and c.ask("games 1") or "")
    return said.group(1).split(",") if said else []


def press_last_in_profiles(c, expect, answer="Give it"):
    """The administrator, at the launcher, opens that player's games list in
    Profiles, turns to its last page and presses the last game's tick. Its row
    is found in the picture: with fewer than four on the page, the d-pad's
    selector stops on none and they are in no [walk] line. Where the console
    then asks about a game Braino has not signed, `answer` is pressed, or
    nothing for None."""
    c.tap("name", header=True)
    c.wait_screen("Profiles")
    c.tap("", beside="Tester")
    # One right PIN is good for this visit to Profiles (issue 188).
    expect("the pencil beside a player asks for the PIN", c.box("OK") is not None, c.names())
    c.type_pin()
    c.tap("Games")
    ticks = sorted((b["b"] for b in c.on_screen["boxes"] if b["n"] == "" and not b["h"] and b["b"][2] < 40),
                   key=lambda b: b[1])

    def edges():
        """The colour half way down each tick's left edge."""
        c.host("@shot list")
        w, _, picture = pixels(os.path.join(c.work, "list.bmp"))
        scale = w // 320
        return [picture[(y0 + y1) // 2 * scale][x0 * scale] for x0, y0, x1, y1 in ticks]

    full = edges()
    for _ in range(16):
        c.tap("Next", hold=120)
    rows = [tick for tick, was, now in zip(ticks, full, edges()) if now == was]
    if expect("the last page of the player's games list is up", bool(rows), c.names()):
        x0, y0, x1, y1 = rows[-1]
        c.host("@tap %d %d 300" % ((x0 + x1) // 2, (y0 + y1) // 2))
        time.sleep(0.5)
        c.turn()
        if answer is not None and "Give it" in c.names():
            c.tap(answer)


def chosen(c):
    """The name of the control the remote's ring is on."""
    at = c.on_screen.get("sel", -1)
    return c.on_screen["boxes"][at]["n"] if at >= 0 else None


def asked_run(program, work):
    """What the administrator is asked before a game Braino has not signed is
    anybody's: by the cable, in Profiles and in the first setup, by a finger
    and by the remote's keys; once for each exact file."""
    expect = Expect("asked")
    card = Card(work, 2)
    old, new = card.order
    for gid, title in ((old, "Old"), (new, "New")):
        card.write(gid, title)
    before = approved(card.apps, [old])
    seed(work, ["Admin", "Tester", "Second"], 1, {1: [old]}, before)

    c = Console(program, work, BRAINO_WALK_LOG="1")
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    time.sleep(LOOK_SECONDS)
    c.turn()
    start = c.mark()

    def mine():
        return new in given_to_tester(c)

    # ---- the cable ------------------------------------------------------------
    c.ask("unlock 0000")
    said = c.ask("game 2 %s on" % old)
    expect("a game given before this was asked goes to another player unasked", bool(said) and said.startswith("ok"), said)
    said = c.ask("game 1 %s on" % new)
    expect("a new one answers `err unsigned`, with what the administrator answers for and the word to add",
           refused(said, "unsigned") and "not signed by Braino" in said and "own risk" in said and
           said.endswith("game 1 %s on unsigned" % new), said)
    said = c.ask("game all %s on" % new)
    expect("for everybody at once as well", refused(said, "unsigned"), said)
    said = c.ask("game 1 %s on yes" % new)
    expect("another word is not the word", refused(said, "usage"), said)
    said = c.ask("games 1")
    expect("the list says which of a player's games are not signed", 'unsigned="%s"' % old in (said or ""), said)
    expect("and the new one is nobody's", not mine(), c.ask("games 1"))

    # ---- Profiles, by a finger ------------------------------------------------
    press_last_in_profiles(c, expect, None)
    expect("its tick in Profiles asks first", {"Not now", "Give it"} <= set(c.names()), c.names())
    c.host("@shot asked")
    expect("and gives nothing meanwhile", not mine())
    c.tap("Not now")
    expect("Not now goes back to the list", "Give it" not in c.names() and "Prev" in c.names(), c.names())
    expect("and gives nothing", not mine())
    c.host("@key home 100")
    c.wait_screen("Launcher")
    press_last_in_profiles(c, expect, None)
    expect("it asks again the next time", "Give it" in c.names(), c.names())
    c.host("@key home 100")
    c.wait_screen("Launcher")
    expect("Home while it asks gives nothing", not mine())
    expect("no file was approved by any of it", not c.said("approved with its file", start),
           c.said("approved with its file", start))
    # No look at the card is made while Profiles is up, so a file changed under
    # the question is found at the next one, and the yes was not for it.
    press_last_in_profiles(c, expect, None)
    mark = c.mark()
    card.write(new, "New", mark="changed while it asked")
    c.tap("Give it")
    c.host("@key home 100")
    c.wait_screen("Launcher")
    expect("a file changed under the question is taken back at the next look",
           c.wait(lambda l: "'%s' is not the file that was given: taken back" % new in l, 15, mark) is not None)
    expect("and is not the player's", not mine())

    # Given over the cable while the screen asks: a change from there puts
    # Profiles back to its players, so nobody can answer after it. The setup
    # stays at its question, and is tried below.
    press_last_in_profiles(c, expect, None)
    said = c.ask("game 1 %s on unsigned" % new)
    expect("the cable gives it under the question", bool(said) and said.startswith("ok") and mine(), said)
    c.turn()
    expect("which is gone then", "Give it" not in c.names() and "Add Player" in c.names(), c.names())
    c.ask("game 1 %s off" % new)
    expect("taken back, for what follows", not mine())
    c.host("@key home 100")
    c.wait_screen("Launcher")

    # ---- Profiles, by the remote's keys ---------------------------------------
    c.host("@key down 120")          # the ring is up from here on
    c.turn()
    press_last_in_profiles(c, expect, None)
    c.host("@key down 120")
    c.turn()
    for _ in range(4):
        if chosen(c) == "Not now":
            break
        c.host("@key left 120")
        c.turn()
    expect("the keys reach Not now", chosen(c) == "Not now", chosen(c))
    c.host("@key right 120")
    c.turn()
    expect("and Give it beside it", chosen(c) == "Give it", chosen(c))
    mark = c.mark()
    c.host("@key a 120")
    c.turn()
    expect("which gives it, approved with its file", mine() and
           c.wait(lambda l: "'%s' approved with its file" % new in l, 10, mark) is not None, c.names())
    said = c.ask("game 2 %s on" % new)
    expect("the same file is not asked about again for another player", bool(said) and said.startswith("ok"), said)

    # ---- a changed file, and Expansions ----------------------------------------
    c.host("@key home 100")
    c.wait_screen("Launcher")
    mark = c.mark()
    card.write(new, "New", mark="a later version")
    c.wait(lambda l: "'%s' is not the file that was given" % new in l, 15, mark)
    said = c.ask("game 1 %s on" % new)
    expect("a changed file is asked about again", refused(said, "unsigned"), said)
    c.host("@open expansions")
    c.turn()
    c.host("@shot expansions")
    problems = c.quit(os.path.join(work, "run.log"))

    # ---- the first setup, One by one --------------------------------------------
    for how in ("finger", "keys"):
        folder = os.path.join(work, how)
        os.makedirs(folder)
        shutil.copytree(card.apps, os.path.join(folder, "apps"))
        seed(folder, ["Admin", "Tester"], 0, {}, None, setup=SETUP_GAMES)
        c = Console(program, folder, BRAINO_WALK_LOG="1")
        expect("the setup opens at the games, %s" % how, c.ask("unlock 0000", 90) is not None and c.wait_screen("Setup"),
               c.screen)
        time.sleep(LOOK_SECONDS)
        c.turn()
        rows = sorted((b["b"] for b in c.on_screen["boxes"] if re.fullmatch(r"\d+ of \d+", b["n"])), key=lambda b: b[1])
        x0, y0, x1, y1 = rows[-1]            # the player's, under the administrator's
        c.host("@tap %d %d 300" % ((x0 + x1) // 2, (y0 + y1) // 2))
        time.sleep(0.5)
        c.turn()
        c.tap("One by one")
        time.sleep(LOOK_SECONDS)
        c.turn()
        for _ in range(16):
            if "New" in c.names():
                break
            c.tap(">", hold=120)
        expect("the card's games are on the setup's list", "New" in c.names(), c.names())
        mark = c.mark()
        c.tap("New")
        expect("a tick there asks first", "Give it" in c.names() and new not in given_to_tester(c), c.names())
        c.host("@shot asked")
        if how == "finger":
            c.tap("Not now")
            expect("Not now goes back to the same page", "New" in c.names() and new not in given_to_tester(c), c.names())
            c.tap("New")
            said = c.ask("game 1 %s on unsigned" % new)   # and Give it, pressed after, leaves it given
            expect("the cable gives it under the question", bool(said) and said.startswith("ok"), said)
            c.tap("Give it")
        else:
            c.host("@key down 120")
            c.turn()
            for _ in range(4):
                if chosen(c) == "Give it":
                    break
                c.host("@key right 120" if chosen(c) == "Not now" else "@key up 120")
                c.turn()
            expect("the keys reach Give it", chosen(c) == "Give it", chosen(c))
            c.host("@key a 120")
            c.turn()
        expect("Give it gives it, and the page is the same", given_to_tester(c) == [new] and "New" in c.names(),
               (c.ask("games 1"), c.names()))
        expect("approved with its file", bool(c.said("'%s' approved with its file" % new, mark)))
        problems += c.quit(os.path.join(folder, "run.log"))
    return expect.problems + problems


# A listing signed once with the example key of RFC 6979 A.2.5, which everybody
# has and a test build alone knows, as number 7 (test/host/keys/). Its game is
# 5.16.0's Tap Square, kept in wasm/stuck/released/ and never built again.
SIGNED_GAME = os.path.join(os.path.dirname(HERE), "stuck", "released", "tapsquare-5.16.0.wasm")
SIGNED = (b"format = 1\napi = 1\nid = asigned\ntitle = Signed\nsubtitle = Tap the square.\n"
          b"blurb = Tap the square.\n"
          b"sha256 = 4bd060466ecbda85f11e9d1bf9b55f76521dde64a2af0c5e42952bc00e7ec4a6\n"
          b"publisher = braino-7\n"
          b"signature = 1 3194ce7ba1c4e3e3e919fd5251ae37f82c2c11f86e562d9618f0ffe6521181d4"
          b"517e0098f1a7088d63f92a9e3fafe858b7b621ddab547b4b7b1fc4dc6c69c310\n")


def signed_run(program, work):
    """A game Braino signed is given with no question; one changed since is
    refused, in words; one whose key was retired is simply not signed."""
    expect = Expect("signed")
    apps = os.path.join(work, "apps")

    def put(listing):
        with open(SIGNED_GAME, "rb") as game:
            make.put(apps, "asigned", {"game.wasm": game.read(), "game.txt": listing})

    def look():
        time.sleep(LOOK_SECONDS + 1)
        c.turn()
        return c.cards()

    def read(words):
        """Those words drawn since the last mark, as the log of words has them."""
        return any(words in line for line in c.seen[at:])

    def tile():
        """Whether the game has a tile, on any page of the administrator's launcher."""
        for _ in range(16):
            c.tap("Prev", hold=120)
        found = False
        for _ in range(16):
            found = found or bool({"Signed", "Asigned"} & set(c.names()))
            c.tap("Next", hold=120)
        return found

    put(SIGNED.replace(b"braino-7", b"braino-8"))
    seed(work, ["Admin", "Tester"], 1, {}, None)
    c = Console(program, work, BRAINO_WALK_LOG="1", BRAINO_WORDS_LOG="1")
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    expect("the check works on this console", c.said("signatures: the check works", 0))
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    c.ask("unlock 0000")
    said = look()
    expect("one signed with a retired key is not signed", 'signed="0"' in said, said)
    said = c.ask("game 1 asigned on")
    expect("and is asked about like any other", refused(said, "unsigned"), said)

    for what, listing in (("a word of its listing changed", SIGNED.replace(b"Tap the square.\nblurb", b"Tap a square.\nblurb")),
                          ("a line put after its signature", SIGNED + b"version = 2\n")):
        put(listing)
        look()
        said = c.ask("game 1 asigned on unsigned")
        expect("with %s it cannot be given, asked or not" % what,
               refused(said, "refused") and "Changed after it was signed" in said, said)
    at = c.mark()
    c.host("@open expansions")
    c.turn()
    expect("and Expansions says so to the administrator", read("Changed after it was signed"))
    c.host("@shot changed")
    c.host("@key home 100")
    c.wait_screen("Launcher")

    # Hidden with the games this console cannot play are the refused ones, and
    # never one for being unsigned.
    expect("changed, it has a tile, dimmed", tile(), c.names())
    said = c.ask("set unplayable hidden")
    c.turn()
    expect("and none where such games are hidden", bool(said) and said.startswith("ok") and not tile(), said)
    put(SIGNED.replace(b"braino-7", b"braino-8"))
    said = look()
    expect("not signed, it has its tile there", 'signed="0"' in said and tile(), said)
    said = c.ask("game 1 asigned on")
    expect("and is asked about", refused(said, "unsigned"), said)

    put(SIGNED)
    said = look()
    expect("as it was signed it is signed", 'signed="1"' in said, said)
    c.host("@open expansions")
    c.turn()
    c.host("@shot expansions")
    c.host("@key home 100")
    c.wait_screen("Launcher")
    said = c.ask("game 1 asigned on")
    expect("and is given with no question", bool(said) and said.startswith("ok"), said)
    said = c.ask("games 1")
    expect("and is not in the list of a player's games that are not signed",
           "asigned" not in re.sub(r'.*unsigned="([^"]*)".*', r"\1", said or "asigned"), said)

    # The cable says who signed a game only to who has the PIN.
    c.ask("lock")
    said = c.cards()
    expect("without the PIN the list names the game and not who signed it", "asigned" in said and "signed=\"" not in said, said)
    c.ask("unlock 0000")
    said = c.cards()
    expect("and with it, it does", 'signed="1"' in said, said)

    # The card changed after the look that found the game signed, and before it
    # is opened. Maze is up meanwhile, where nobody looks at the card.
    changed = SIGNED.replace(b"Tap the square.\nblurb", b"Tap a square.\nblurb")
    refuses = "Changed after it was signed"
    said = c.ask("wasm asigned")
    expect("as it was signed it opens", bool(said) and said.startswith("ok"), said)
    c.ask("wasm stop")

    def swapped_open():
        put(SIGNED)
        look()
        c.host("@open maze")
        c.turn()
        expect("Maze is up", c.screen == "Maze", c.screen)
        time.sleep(LOOK_SECONDS + 1)
        put(changed)
        return c.ask("wasm asigned")

    at = c.mark()
    said = swapped_open()
    expect("changed since the look, it is not started", refused(said, "failed") and refuses in said, said)
    c.turn()
    expect("and the administrator reads why", read(refuses))
    c.host("@shot administrator")
    c.ask("wasm stop")
    c.host("@key home 100")
    c.wait_screen("Launcher")

    # The same for the player who was given it: the game's file is the one that
    # was given, so the tile stays, and no word of a signature is for them.
    put(SIGNED)
    look()
    c.tap("name", header=True)
    c.wait_screen("Profiles")
    c.tap("Tester")
    expect("the player is at the console", c.wait_screen("Launcher") and c.box("gear", header=True) is None, c.screen)
    at = c.mark()
    said = swapped_open()
    expect("for the player it is not started either", refused(said, "failed"), said)
    c.turn()
    expect("and they are told to ask the administrator", read("Ask the administrator."))
    c.host("@shot player")
    c.ask("wasm stop")
    c.host("@key home 100")
    c.wait_screen("Launcher")
    look()
    c.host("@open asigned")
    c.turn()
    expect("from its tile, once the look has seen it, the screen that says it cannot be played",
           "OK" in c.names(), (c.screen, c.names()))
    c.host("@shot tile")
    drawn = [line for line in c.seen[at:] if "[words]" in line]
    told = [line for line in drawn if re.search("signed by|after it was signed|signature", line, re.I)]
    expect("and nothing the player read speaks of a signature",
           bool(drawn) and not told, told[:3])
    return expect.problems + c.quit(os.path.join(work, "run.log"))


def giving_run(program, work):
    """The administrator gives, and takes back."""
    expect = Expect("giving")
    card = Card(work, 6)
    # By place: the refused one is last on the card, so it would be the last
    # row of a player's games list in Profiles.
    real, changing, cut, kept, spare, wrong = card.order
    title = {real: "Real", changing: "Changing", cut: "Cut", kept: "Kept", spare: "Spare", wrong: "Wrong"}
    for gid in card.order:
        card.write(gid, title[gid], sha256="0" * 64 if gid == wrong else None)
    twin = make.twin_of(real)
    seed(work, ["Admin", "Tester"], 1, {1: [real, changing, cut, kept]}, approved(card.apps, [real, changing, kept]))

    c = Console(program, work, BRAINO_WALK_LOG="1")
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()

    def given():
        return given_to_tester(c)

    # ---- a tick the power cut off from its approval ---------------------------
    mark = c.mark()
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    expect("a tick with no approval kept is taken back",
           c.wait(lambda l: "'%s' " % cut in l and "taken back" in l, 15, mark) is not None)
    expect("and its file is not approved", not c.said("'%s' approved" % cut, mark), c.said("'%s' approved" % cut, mark))
    there = given()
    expect("the games approved with their files are still the player's, and it is not",
           sorted(there) == sorted([real, changing, kept]), there)
    said = c.ask("game 1 %s on unsigned" % cut)
    expect("given again, it is approved with the file it has",
           said is not None and said.startswith("ok") and
           c.wait(lambda l: "'%s' approved with its file" % cut in l, 10, mark) is not None, said)

    # ---- a game the console refuses ---------------------------------------------
    said = c.ask("game 1 %s on unsigned" % wrong)
    expect("a game whose file is not its listing's cannot be given by the cable", refused(said, "refused"), said)
    press_last_in_profiles(c, expect)
    there = given()
    expect("the last one offered in Profiles is the last that can be given", spare in there and wrong not in there,
           there)
    c.host("@key home 100")
    c.wait_screen("Launcher")
    mark = c.mark()
    card.write(wrong, title[wrong])       # its listing put right
    time.sleep(LOOK_SECONDS)
    c.turn()
    expect("its listing put right, it is given to nobody", wrong not in given() and
           not c.said("'%s' approved" % wrong, mark), given())
    said = c.ask("game 1 %s on unsigned" % wrong)
    expect("and can be given now, which approves the file it has", said is not None and said.startswith("ok") and
           c.wait(lambda l: "'%s' approved with its file" % wrong in l, 10, mark) is not None, said)

    # ---- two games with one key -------------------------------------------------
    mark = c.mark()
    card.write(twin, "Twin")
    time.sleep(LOOK_SECONDS)
    c.turn()
    expect("a folder that shares a given game's key is read for the administrator", twin in (c.listed() or []), twin)
    expect("and does not get that game taken back", not c.said("taken back", mark), c.said("taken back", mark))
    there = given()
    expect("the game is still the player's, and the other is not", real in there and twin not in there, there)
    for onoff in ("on", "off"):
        said = c.ask("game 1 %s %s" % (twin, onoff))
        expect("`game 1 <the other> %s` is refused" % onoff, refused(said, "refused"), said)
    expect("and the game is still the player's", real in given(), given())

    # ---- a file that changed -----------------------------------------------------
    mark = c.mark()
    card.write(changing, title[changing], mark="another file")
    expect("a given game whose file changed is taken back",
           c.wait(lambda l: "'%s' is not the file that was given: taken back" % changing in l, 15, mark) is not None)
    expect("and is the player's no more", changing not in given(), given())

    # ---- and for the player ------------------------------------------------------
    c.ask("lock")
    c.tap("name", header=True)
    c.wait_screen("Profiles")
    c.tap("Tester")
    c.wait_screen("Launcher")
    time.sleep(LOOK_SECONDS)
    c.turn()
    listed = c.listed() or []
    expect("while the player plays, only the games approved are read",
           sorted(listed) == sorted([real, cut, kept, spare, wrong]), listed)
    c.host("@open %s" % real)
    expect("and one of them opens", card.running(real, 15) and c.screen == "Real", c.screen)
    return expect.problems + c.quit(os.path.join(work, "run.log"))


def full_run(program, work):
    """The administrator, with no place left to remember one more game."""
    expect = Expect("full")
    card = Card(work, 2)
    # By place: the new one is last on the card, so the last row of a player's
    # games list in Profiles.
    old, new = card.order
    for gid, title in ((old, "Old"), (new, "New")):
        card.write(gid, title)
    # Ids whose keys are nobody else's: the first line expected below says so.
    away = ["given%d" % n for n in range(APPROVED_MAX - 1)]
    seed(work, ["Admin", "Tester"], 1, {1: [old] + away}, approved(card.apps, [old], away))

    c = Console(program, work, BRAINO_WALK_LOG="1")
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()
    said = c.said("may be read; the rest are passed over", 0)
    expect("as many games are given as it remembers",
           bool(said) and "card: %d game(s) given" % APPROVED_MAX in said[-1], said)

    mark = c.mark()
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    expect("whose look finds the new game",
           c.wait(lambda l: "[wasm] discovery: 2 app(s)" in l, 15, mark) is not None, c.listed())

    # ---- one more ---------------------------------------------------------------
    c.ask("unlock 0000")
    said = c.ask("game 1 %s on unsigned" % new)
    expect("one more answers `err limit`, with how many there are",
           refused(said, "limit") and "%d games" % APPROVED_MAX in said, said)
    mark = c.mark()
    press_last_in_profiles(c, expect)
    expect("the same press in Profiles is refused as well",
           bool(c.said("'%s' not given: %d games" % (new, APPROVED_MAX), mark)), c.said("[wasm]", mark))
    c.host("@key home 100")
    c.wait_screen("Launcher")
    c.turn()
    there = given_to_tester(c)
    expect("and the player has what they had", there == [old], there)
    expect("nothing having been ticked and taken back", not c.said("taken back", 0), c.said("taken back", 0))

    # ---- in the administrator's own list, which only the cable can tick it in ---------
    mark = c.mark()
    said = c.ask("game 0 %s on" % new)
    expect("the administrator's own list refuses it nothing",
           said == 'ok game="%s" visible="1" profiles="1"' % new, said)
    c.turn()
    there = given_to_tester(c)
    expect("which gives it to nobody, and approves nothing",
           there == [old] and not c.said("approved with its file", mark), (there, c.said("[wasm] card:", mark)))

    # ---- one taken back -----------------------------------------------------------
    said = c.ask("game 1 %s off" % old)
    expect("one is taken back", said is not None and said.startswith("ok"), said)
    mark = c.mark()
    said = c.ask("game 1 %s on unsigned" % new)
    expect("which makes room for the new one, approved with the file it has",
           said is not None and said.startswith("ok") and
           c.wait(lambda l: "'%s' approved with its file" % new in l, 10, mark) is not None, said)
    there = given_to_tester(c)
    expect("and it is the player's", there == [new], there)
    said = c.ask("game 1 %s on unsigned" % old)
    expect("now the old one is the one too many", refused(said, "limit"), said)
    return expect.problems + c.quit(os.path.join(work, "run.log"))


@contextlib.contextmanager
def shut(work):
    """While this is open the console's storage takes no change: a folder
    stands where the next nvs.txt is written before it takes the old one's
    place. Tried again while the console is just writing one."""
    at = os.path.join(work, "nvs.txt.tmp")
    end = time.time() + 5
    while True:
        try:
            os.mkdir(at)
            break
        except FileExistsError:
            if time.time() > end:
                raise
            time.sleep(0.01)
    try:
        yield
    finally:
        os.rmdir(at)


def unkept_run(program, work):
    """The administrator, and players, while the storage takes no change."""
    expect = Expect("unkept")
    problems = []

    # ---- shut since before the console started -----------------------------------
    folder = os.path.join(work, "start")
    os.makedirs(folder)
    card = Card(folder, 1)
    old = card.order[0]
    card.write(old, "Old")
    seed(folder, ["Admin", "Tester"], 1, {1: [old]})
    nvs = os.path.join(folder, "nvs.txt")
    with open(nvs, "rb") as f:
        before = f.read()
    with shut(folder):
        c = Console(program, folder, BRAINO_WALK_LOG="1")
        expect("the PC build starts on a storage that takes no change", c.ask("unlock 0000", 90) is not None)
        c.wait_screen("Profiles")
        c.host("@open none")
        c.turn()
        expect("and says that it does not", bool(c.said("[storage] nvs.txt did not take a change", 0)))
        expect("so no player has a game from a card, one given long ago included",
               bool(c.said("until it does, no player has a game from a card", 0)), c.said("[wasm] card:", 0))
        said = c.ask("wasm %s" % old)
        expect("`wasm <it>` answers the player `err hidden`", refused(said, "hidden"), said)
        problems += c.quit(os.path.join(folder, "run.log"))
    with open(nvs, "rb") as f:
        expect("and what was stored is there byte for byte", f.read() == before)

    # ---- shut while the administrator plays ----------------------------------------
    folder = os.path.join(work, "later")
    os.makedirs(folder)
    card = Card(folder, 3)
    # By place: the new one is last on the card, so the last row of a player's
    # games list in Profiles.
    kept, changing, new = card.order
    for gid, title in ((kept, "Kept"), (changing, "Changing"), (new, "New")):
        card.write(gid, title)
    seed(folder, ["Admin", "Tester", "Second"], 1, {1: [kept, changing], 2: [kept]},
         approved(card.apps, [kept, changing]))
    # A practice record each, as src/hal/DataFiles.h names a player's files.
    # They can still be deleted while the storage takes no change, as on a card
    # that is full.
    files = os.path.join(folder, "files")
    os.makedirs(files)
    for slot, whose in ((1, "Tester's"), (2, "Second's")):
        with open(os.path.join(files, "p%d-record" % slot), "w", encoding="utf-8") as f:
            f.write(whose)

    def records():
        found = {}
        for name in sorted(os.listdir(files)):
            if name.endswith("-record"):
                with open(os.path.join(files, name), encoding="utf-8") as f:
                    found[name[:2]] = f.read()
        return found

    c = Console(program, folder, BRAINO_WALK_LOG="1")
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()

    def cable(line):
        c.ask("unlock 0000")
        said = c.ask(line)
        c.turn()
        return said

    def play_as(who):
        return (c.wait_screen("Launcher") and c.tap("name", header=True) and c.wait_screen("Profiles") and
                c.tap(who) and c.wait_screen("Launcher"))

    c.host("@key home 100")
    c.wait_screen("Launcher")
    opened = 'ok running="%s"' % kept
    math = 'ok game="math" track="0" level="5" profile="2" saved="%d" applies="next start"'
    said = cable("wasm %s" % kept)
    expect("a player's game opens, and saves", said == opened and card.running(kept, 15), said)
    cable("wasm stop")
    c.wait_screen("Launcher")
    mark = c.mark()
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    expect("whose look finds the new game",
           c.wait(lambda l: "[wasm] discovery: 3 app(s)" in l, 15, mark) is not None, c.listed())
    c.turn()

    with shut(folder):
        said = cable("game 1 %s on unsigned" % new)
        expect("a game cannot be given: `err limit`", refused(said, "limit"), said)
        there = given_to_tester(c)
        expect("and the player has what they had", sorted(there) == sorted([kept, changing]), there)
        press_last_in_profiles(c, expect)
        there = given_to_tester(c)
        expect("nor by the same press in Profiles", sorted(there) == sorted([kept, changing]), there)
        c.host("@key home 100")
        c.wait_screen("Launcher")
        said = cable("game 1 %s off" % kept)
        expect("nor taken back: `err limit`", refused(said, "limit"), said)
        there = given_to_tester(c)
        expect("and the player still has it", kept in there, there)
        expect("no file having been approved", not c.said("approved with its file", mark),
               c.said("approved with its file", mark))

        mark = c.mark()
        card.write(changing, "Changing", mark="another file")
        expect("a given game's file changes, and the console finds it out",
               c.wait(lambda l: "'%s' is not the file that was given" % changing in l, 15, mark) is not None)
        c.turn()
        there = given_to_tester(c)
        expect("its tick could not be cleared, and the console knows", changing in there and
               bool(c.said("[storage] p1 games list not stored", mark)), (there, c.said("[storage]", mark)))
        expect("the player's turn", play_as("Tester"), c.screen)
        said = cable("wasm %s" % changing)
        expect("the changed one is no player's", refused(said, "hidden"), said)
        said = cable("wasm %s" % kept)
        expect("the other still opens, and saves", said == opened and card.running(kept, 15), said)
        cable("wasm stop")
        expect("another player's turn, who has not played it before", play_as("Second"), c.screen)
        before = card.kept(kept)
        said = cable("wasm %s" % kept)
        time.sleep(2.0)
        expect("it opens for them too, and saves nothing", said == opened and card.kept(kept) == before,
               (said, sorted(card.kept(kept))))
        cable("wasm stop")
        said = cable("level math 5")
        expect("their level is not said to be saved", said == math % 0, said)
        for change in ('profile-add "Third"', 'profile-rename 1 "Other"', "profile-remove 1"):
            said = cable(change)
            expect("`%s` answers `err limit`" % change, refused(said, "limit"), said)
        said = cable("profiles")
        expect("everybody is who they were, whoever plays included",
               said == 'ok count="3" active="2" admin="0" p0="Admin" p1="Tester" p2="Second"', said)
        expect("and has their own practice record", records() == {"p1": "Tester's", "p2": "Second's"}, records())

    # ---- and it takes them again -----------------------------------------------------
    said = cable("level math 5")
    expect("the same level again is saved, once the storage takes changes again", said == math % 1, said)
    mark = c.mark()
    expect("Admin and the PIN again", c.administrator(), c.screen)
    expect("the changed one is taken back",
           c.wait(lambda l: "'%s' is not the file that was given: taken back" % changing in l, 15, mark) is not None)
    said = cable("game 1 %s on unsigned" % new)
    expect("and the new one can be given, approved with the file it has",
           said is not None and said.startswith("ok") and
           c.wait(lambda l: "'%s' approved with its file" % new in l, 10, mark) is not None, said)
    there = given_to_tester(c)
    expect("which is what the player has now", sorted(there) == sorted([kept, new]), there)
    problems += c.quit(os.path.join(folder, "run.log"))

    c = Console(program, folder, BRAINO_WALK_LOG="1")
    expect("the PC build starts again", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()
    there = given_to_tester(c)
    expect("and that is what it has stored", sorted(there) == sorted([kept, new]), there)
    c.tap("Second")
    c.wait_screen("Launcher")
    said = cable("level math")
    expect("and the level", said == 'ok game="math" track="0" level="5" profile="2"', said)
    said = cable("profile-remove 1")
    expect("the player before them can be removed again", said == 'ok removed="1" count="2"', said)
    expect("and the one after moves up with their own record", records() == {"p1": "Second's"}, records())
    problems += c.quit(os.path.join(folder, "again.log"))

    # ---- a new console, shut from the start ------------------------------------------
    folder = os.path.join(work, "new")
    os.makedirs(folder)

    def add_player():
        """In the setup, at its step for the players."""
        for press in ("Add a player", "A", "OK"):
            c.tap(press)
        c.turn()
        return c.names()

    with shut(folder):
        c = Console(program, folder, BRAINO_WALK_LOG="1")
        said = c.ask("unlock 0000", 90)
        expect("a new console starts too, with nobody the administrator", refused(said, "noadmin"), said)
        for _ in range(15):
            c.turn()
            way = next((w for w in ("Add a player", "Start", "Keep 0000", "Skip", "Next") if w in c.names()), None)
            if way is None or way == "Add a player":
                break
            c.tap(way)
        expect("its setup goes on to the players, and has none", way == "Add a player" and
               "Administrator" not in c.names(), c.names())
        there = add_player()
        expect("nor one that it could not keep", "Add a player" in there and "Administrator" not in there, there)
    there = add_player()
    expect("the first it can keep is the administrator", "Administrator" in there, there)
    problems += c.quit(os.path.join(folder, "run.log"))

    c = Console(program, folder, BRAINO_WALK_LOG="1")
    expect("the PC build starts again", c.ask("get sound", 90) is not None)
    said = cable("profiles")
    expect("and they still are", said == 'ok count="1" active="guest" admin="0" p0="A"', said)
    return expect.problems + problems + c.quit(os.path.join(folder, "again.log"))


def covered_run(program, work):
    """The cable, while something covers the screens."""
    expect = Expect("covered")
    card = Card(work, 3)
    mine, other, drawn = card.order
    for gid, title in ((mine, "Mine"), (other, "Other"), (drawn, "Drawn")):
        card.write(gid, title, needs="drawing" if gid == drawn else None)
    seed(work, ["Admin", "Tester", "Second"], 1, {1: [mine, drawn], 2: [other]})

    c = Console(program, work, BRAINO_WALK_LOG="1", BRAINO_CONSOLE_PROFILE=plays_nothing(work))
    expect("the PC build starts", c.ask("unlock 0000", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()
    c.host("@key home 100")
    expect("the player is at the launcher", c.wait_screen("Launcher"), c.screen)

    def cable(line):
        """A command, with the PIN before it: an unlock lasts two minutes, and
        some of the waits here are long."""
        c.ask("unlock 0000")
        said = c.ask(line)
        c.turn()
        return said

    opened, stopped = 'ok running="%s"' % mine, 'ok stopped="yes"'

    # ---- asleep by the padlock, so the way back is the lock screen -----------------
    expect("the padlock puts the console to sleep", c.padlock(), c.screen)
    mark = c.mark()
    said = cable("wasm %s" % other)
    expect("asleep, `wasm <not given>` answers `err hidden`", refused(said, "hidden"), said)
    expect("and lights nothing", c.screen == "Asleep" and not c.said("[display] wake", mark), c.screen)
    said = cable("wasm %s" % mine)
    expect("asleep, `wasm <given>` answers `err lockscreen`", refused(said, "lockscreen"), said)
    expect("and wakes the console to its lock screen",
           c.wait_screen("Locked", 5) and bool(c.said("[display] wake", mark)), c.screen)
    time.sleep(2.0)
    expect("which is still up two seconds later", c.screen == "Locked", c.screen)
    said = cable("wasm %s" % mine)
    expect("locked, `wasm <given>` answers `err lockscreen`", refused(said, "lockscreen"), said)
    said = cable("wasm %s" % drawn)
    expect("locked, `wasm <not played here>` answers `err dimmed`", refused(said, "dimmed"), said)
    expect("and the lock screen is all that is up", c.screen == "Locked" and not card.running(mine), c.screen)
    expect("the hold unlocks it", c.hold_to_unlock() and c.screen == "Launcher", c.screen)
    said = cable("wasm %s" % mine)
    expect("and then `wasm <given>` opens it", said == opened and card.running(mine, 15), said)

    # ---- `wasm stop` under the dark panel, and under the lock screen ----------------
    expect("the padlock, with the game open", c.padlock(), c.screen)
    mark = c.mark()
    said = cable("wasm stop")
    expect("asleep, `wasm stop` ends the game", said == stopped and bool(c.said("[wasm] ran ", mark)), said)
    expect("and lights nothing", c.screen == "Asleep" and not c.said("[display] wake", mark), c.screen)
    expect("the hold leads Home", c.hold_to_unlock() and c.screen == "Launcher", c.screen)
    expect("where the tiles are in the selector's reach", bool(c.names()), c.screen)

    said = cable("wasm %s" % mine)
    expect("the game again, and the padlock", said == opened and card.running(mine, 15) and c.padlock(), c.screen)
    c.host("@key a 200")
    c.wait_screen("Locked")
    mark = c.mark()
    said = cable("wasm stop")
    expect("locked, `wasm stop` ends the game", said == stopped and bool(c.said("[wasm] ran ", mark)), said)
    expect("and the lock screen stays up", c.screen == "Locked", c.screen)
    expect("the hold leads Home again", c.hold_to_unlock() and c.screen == "Launcher", c.screen)
    expect("and the tiles are in reach again", bool(c.names()), c.screen)

    # ---- the saver, and then no lock screen --------------------------------------------
    cable("set idle saver")
    cable("set saver 30")
    expect("left alone, the console shows its saver", c.wait_screen("ScreenSaver", 60), c.screen)
    said = cable("wasm %s" % mine)
    expect("from the saver, `wasm <given>` answers `err lockscreen`",
           refused(said, "lockscreen") and c.wait_screen("Locked", 5), (said, c.screen))
    cable("set wakelock off")
    cable("set idle sleep")
    expect("nobody holds the button, and the console goes to sleep", c.wait_screen("Asleep", 30), c.screen)
    mark = c.mark()
    said = cable("wasm %s" % mine)
    expect("asleep with the lock screen switched off, `wasm <given>` wakes it and opens the game",
           said == opened and bool(c.said("[display] wake", mark)), said)
    time.sleep(3.0)
    # Opened by its name, a game is on the console's own `wasm` entry.
    expect("which is still open three seconds later", c.screen == "Wasm" and card.running(mine), c.screen)
    cable("set idle saver")
    expect("left alone with the game open, the saver again", c.wait_screen("ScreenSaver", 60), c.screen)
    said = cable("wasm %s" % drawn)
    expect("from there, `wasm <not played here>` answers `err dimmed`", refused(said, "dimmed"), said)
    time.sleep(1.0)
    expect("and opens the Compatibility screen", c.screen == "Drawn" and "OK" in c.names(), (c.screen, c.names()))

    # ---- left to sleep by the administrator, still with no lock screen ------------------
    c.host("@key home 100")
    c.wait_screen("Launcher")
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    cable("set idle sleep")
    expect("left alone, the console goes to sleep", c.wait_screen("Asleep", 60), c.screen)
    mark = c.mark()
    said = cable("wasm %s" % mine)
    expect("and is Guest's by then: `wasm <any>` answers `err hidden`", refused(said, "hidden"), said)
    expect("and lights nothing", c.screen == "Asleep" and not c.said("[display] wake", mark), c.screen)
    return expect.problems + c.quit(os.path.join(work, "run.log"))


# ---- the bench tool -----------------------------------------------------------

def files_run(program, work):
    """Games with data files."""
    expect = Expect("files")
    apps = os.path.join(work, "apps")
    files = [make.data_file(1, 6000), make.data_file(2, 5000)]
    games = {"sbxwhole": files, "sbxswap": [files[0], files[0]], "sbxgone": files[:1],
             "sbxcut": [files[0], files[1][:-1]]}
    # The most there may be, to the byte; a byte more; and a file that is the
    # right one for as far as 32 bits can count its length.
    full = [make.data_file(n, 128 * 1024) for n in range(1, 9)]
    over = full[:7] + [full[7] + b"!"]
    named = {"sbxfull": full, "sbxover": over, "sbxhuge": files}
    games.update({"sbxfull": full, "sbxover": over, "sbxhuge": files})
    for gid, there in games.items():
        make.game(apps, gid, gid[3:].title(), make.reader(named.get(gid, files)))
        for n, data in enumerate(there, 1):
            with open(os.path.join(apps, gid, "data%d.bin" % n), "wb") as f:
                f.write(data)
    with open(os.path.join(apps, "sbxhuge", "data1.bin"), "r+b") as f:
        f.truncate((1 << 32) + len(files[0]))      # nothing is written: a hole
    seed(work, ["Admin", "Tester"], 1, {1: list(games)})
    card = types.SimpleNamespace(apps=apps)
    c = Console(program, work, BRAINO_WALK_LOG="1")
    expect("the PC build starts", c.ask("get sound", 90) is not None)
    c.wait_screen("Profiles")
    c.host("@open none")
    c.turn()
    c.ask("unlock 0000")
    mark = c.mark()
    said = c.ask("wasm sbxwhole")
    expect("a game whose files are its own opens", said == 'ok running="sbxwhole"', said)
    kept = Card.kept(card, "sbxwhole")
    answers = next((v for k, v in kept.items() if k.endswith("2.sav")), b"")
    brought = next((v for k, v in kept.items() if k.endswith("3.sav")), b"")
    want, pieces = [], b""
    for file, at, n in make.READS:
        data = files[file - 1] if file in (1, 2) else None
        ok = data is not None and at >= 0 and 0 < n <= 4096
        piece = data[at:at + n] if ok else b""
        want.append(len(piece) if ok else -1)
        pieces += piece[:16].ljust(16, b"\0")
    expect("each piece is as long as the file has it there", list(struct.unpack("<%di" % (len(answers) // 4), answers)) == want,
           (sorted(kept), answers.hex(), want))
    expect("and is what the file has there", brought == pieces, brought.hex())
    expect("the log says its files were checked", c.said("2 data file(s), 11000 B", mark))
    c.ask("wasm stop")
    mark = c.mark()
    said = c.ask("wasm sbxfull")
    expect("eight files of 1 MB together open", said == 'ok running="sbxfull"', said)
    expect("and all of them were checked", c.said("8 data file(s), 1048576 B", mark))
    for gid in ("sbxswap", "sbxgone", "sbxcut", "sbxover", "sbxhuge"):
        c.ask("wasm stop")
        said = c.ask("wasm %s" % gid)
        expect("%s does not start" % gid, refused(said, "failed") and not Card.kept(card, gid), said)
    return expect.problems + c.quit(os.path.join(work, "run.log"))


def bench_tool():
    """tools/wasm_bench.py against a console that is only a table of answers:
    however it ends, `lock` is the last thing it sends and the port is shut;
    an app the console would not run has its log fetched and written; and
    the log it writes has no device id and no console's on-air tag."""
    sys.modules.setdefault("serial", types.ModuleType("serial"))   # pyserial, which nothing here opens
    spec = importlib.util.spec_from_file_location("wasm_bench", os.path.join(HERE, "..", "..", "tools", "wasm_bench.py"))
    tool = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tool)

    class Port:
        def __init__(self, answers):
            self.answers = answers       # the first whose key a line starts with
            self.sent = []
            self.open = True
            self.out = b""

        def write(self, data):
            line = data.decode().strip()
            self.sent.append(line)
            for head, answer in self.answers:
                if line.startswith(head):
                    if isinstance(answer, BaseException):
                        raise answer
                    self.out += answer.encode() + b"\n" if answer else b""
                    return

        def read(self, n):
            out, self.out = self.out[:n], self.out[n:]
            if not out:
                time.sleep(0.01)
            return out

        def close(self):
            self.open = False

    class Log(io.StringIO):
        written = ""                     # what the last one held as it was closed
        run = []                         # every one closed in this run, in order

        def close(self):
            Log.written = self.getvalue()
            Log.run.append(Log.written)
            super().close()

    # A made-up device id, and the made-up tag of the other console in a game.
    fine = [("identify", 'ok device="R40T-0A1B2C3D" board="none"'), ("unlock", 'ok unlocked="120"'),
            ("lock", 'ok locked="yes"'), ("wasm-put", 'ok put="app"'),
            ("wasm log", 'log why it stopped\nlog 12 app: accepted 7E5F session 43, we start\nok log="app"'),
            ("wasm stop", 'ok stopped="yes"'), ("wasm clear", 'ok cleared="no"'),
            ("wasm app", 'ok running="app"\n[wasm] app: invited 7E5F session 43'), ("wasm", 'ok apps="1"')]
    endings = {
        "a put that is refused": [("wasm-put", "err put could not write")],
        "a game that is refused": [("wasm app", "err hidden app was not opened")],
        "a game that waits for the lock screen": [("wasm app", "err lockscreen app was not opened")],
        "a game that fails to start": [("wasm app", "err failed app did not start: load: out of memory")],
        "a refused PIN": [("unlock", "err pin wrong")],
        "Ctrl+C while it runs": [("wasm app", KeyboardInterrupt())],
        "a run that goes well": [],
    }
    problems = []
    app = os.path.join(HERE, "app.wasm")
    old_pin, old_argv = os.environ.get("BRAINO_ADMIN_PIN"), sys.argv
    os.environ["BRAINO_ADMIN_PIN"] = "0000"
    try:
        for ending, answers in endings.items():
            port = Port(answers + fine)
            tool.open_port = lambda _: port
            Log.run = []
            written = Log.run
            tool.open = lambda path, mode="r", **kw: io.BytesIO(b"\0" * 100) if "b" in mode else Log()
            sys.argv = ["wasm_bench.py", "--port", "none", "--seconds", "0.2", app]
            left = None
            with contextlib.redirect_stdout(io.StringIO()):
                try:
                    tool.main()
                except (SystemExit, KeyboardInterrupt) as e:
                    left = e
            if ending.startswith("a game that"):
                kept = bool(written) and "why it stopped" in written[0] and isinstance(left, SystemExit)
                # What was open stays open when nothing was opened over it.
                stopped = "wasm stop" in port.sent
                kept = kept and stopped == ("fails" in ending)
                print("  %s wasm_bench.py, %s: its log is written first" % ("ok " if kept else "NO ", ending))
                if not kept:
                    problems.append("wasm_bench.py, %s: wrote %r, sent %r, ended with %r"
                                    % (ending, written, port.sent, left))
            held = port.sent[-1:] == ["lock"] and not port.open
            print("  %s wasm_bench.py, %s: locked and the port shut" % ("ok " if held else "NO ", ending))
            if not held:
                problems.append("wasm_bench.py, %s: the last line sent was %r and the port was left %s"
                                % (ending, port.sent[-1:], "open" if port.open else "shut"))
        # The last ending is the run that goes well, the one that writes a log.
        masked = all(line in Log.written for line in (
            'device="R40T-xxxxxxxx"', "[wasm] app: invited xxxx session 43", "12 app: accepted xxxx session 43"))
        if masked:
            print("  ok  wasm_bench.py: its log has every line, with the device id and both tags masked")
        else:
            problems.append("wasm_bench.py wrote a log that is short of a line or names a console: %r" % Log.written)
    finally:
        sys.argv = old_argv
        if old_pin is None:
            os.environ.pop("BRAINO_ADMIN_PIN", None)
        else:
            os.environ["BRAINO_ADMIN_PIN"] = old_pin
    return problems


def main():
    args = sys.argv[1:]
    bench = bool(args) and args[0] == "--bench"
    if bench:
        args = args[1:]
    if len(args) not in (1, 2):
        sys.stderr.write(__doc__)
        return 2
    program = os.path.abspath(args[0])
    work = os.path.abspath(args[1] if len(args) == 2 else ("sandbox-bench" if bench else "sandbox-run"))
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    problems = edges(program, work, bench)
    if not bench:
        for name, run in (("player", player_run), ("guest", guest_run), ("giving", giving_run), ("asked", asked_run), ("signed", signed_run),
                          ("full", full_run), ("unkept", unkept_run), ("covered", covered_run),
                          ("files", files_run)):
            print("-- %s" % name, flush=True)
            folder = os.path.join(work, name)
            os.makedirs(folder)
            problems += run(program, folder)
        print("-- tools/wasm_bench.py", flush=True)
        problems += bench_tool()
    for p in problems:
        print("PROBLEM:", p)
    print("%s build: %d problems; logs and pictures in %s" % ("bench" if bench else "product", len(problems), work))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
