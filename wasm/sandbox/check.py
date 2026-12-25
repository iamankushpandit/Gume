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

WHO MAY OPEN ONE is two more runs of a product, each in a folder of its own
with games that write the time into their own saves/ every frame, so the
folder that is moving is the game that is running.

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


def seed(work, names, active, given, approvals=None):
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
    `approvals` is a stored blob (approved())."""
    with open(os.path.join(work, "nvs.txt"), "w", encoding="utf-8") as f:
        def put(key, kind, value):
            f.write("cydkids\t%s\t%s\t%s\n" % (key, kind, value))
        put("schema", "02", "0300")
        put("kids", "01", "%02x" % len(names))
        for slot, who in enumerate(names):
            put("pname%d" % slot, "21", who.encode().hex() + "00")
        put("admin_idx", "01", "00")
        put("profile", "01", "%02x" % active)
        put("setupStage", "01", "ff")
        put("idleSecs", "02", "ffff")   # nothing here waits for the saver
        for slot, gids in given.items():
            shown = b"".join(struct.pack("<H", make.visibility_key(g) | SHOWN_BIT) for g in gids)
            put("p%d_gvis" % slot, "42", shown.ljust(2 * VISIBILITY_SLOTS, b"\0").hex())
        if approvals is not None:
            put("p9_cardok", "42", approvals.hex())


def approved(apps, gids):
    """The approvals of these games with the files they have, in the form a
    console kept them by key alone (CardGrant::ApprovalsByKey), which one
    that keeps their names takes over."""
    out = b"\x01\x00"
    for gid in gids:
        with open(os.path.join(apps, gid, "game.wasm"), "rb") as f:
            out += struct.pack("<H", make.visibility_key(gid) | 0x4000) + hashlib.sha256(f.read()).digest()
    return out.ljust(2 + 32 * 34, b"\0")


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

    def lock_and_wake(self):
        """The padlock, a press to wake it, and the hold that unlocks it."""
        if not self.tap("lock", header=True) or not self.wait_screen("Asleep"):
            return False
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
        said = c.ask("game 1 %s on" % gid)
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
    unheard = c.wait(lambda l: "more lines not heard" in l, 10, mark)
    most = int(APP_LINES_PER_SECOND * (LOG_SECONDS + 1)) + APP_LINES_PER_SECOND
    print("sbxlog: %d lines heard in %.0f s (at most %d); %s" % (len(heard), LOG_SECONDS, most, unheard))
    if len(heard) > most:
        problems.append("sbxlog was heard %d times in %.0f s" % (len(heard), LOG_SECONDS))
    if not unheard:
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
    # A console whose own controls play nothing: `plays` with nothing after it.
    profile = os.path.join(work, "console.conf")
    with open(profile, "w", encoding="utf-8") as f:
        f.write("name = Sandbox\nmatch = sandbox\ncontrols = dpad a b l1 r1 l2 r2 select start menu\nplays =\n")

    c = Console(program, work, BRAINO_WALK_LOG="1", BRAINO_CONSOLE_PROFILE=profile)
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
    said = c.ask("game 1 %s on" % spare)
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
        """What the console says the player was given from the card."""
        said = re.search(r'given="([^"]*)"', c.ask("unlock 0000") and c.ask("games 1") or "")
        return said.group(1).split(",") if said else []

    # ---- a tick the power cut off from its approval ---------------------------
    mark = c.mark()
    expect("Admin and the PIN make the administrator", c.administrator(), c.screen)
    expect("a tick with no approval kept is taken back",
           c.wait(lambda l: "'%s' " % cut in l and "taken back" in l, 15, mark) is not None)
    expect("and its file is not approved", not c.said("'%s' approved" % cut, mark), c.said("'%s' approved" % cut, mark))
    there = given()
    expect("the games approved with their files are still the player's, and it is not",
           sorted(there) == sorted([real, changing, kept]), there)
    said = c.ask("game 1 %s on" % cut)
    expect("given again, it is approved with the file it has",
           said is not None and said.startswith("ok") and
           c.wait(lambda l: "'%s' approved with its file" % cut in l, 10, mark) is not None, said)

    # ---- a game the console refuses ---------------------------------------------
    said = c.ask("game 1 %s on" % wrong)
    expect("a game whose file is not its listing's cannot be given by the cable", refused(said, "refused"), said)
    c.tap("name", header=True)
    c.wait_screen("Profiles")
    c.tap("", beside="Tester")
    # Changing a player asks for the PIN once a visit, the administrator too.
    expect("the pencil beside a player asks for the PIN", c.box("OK") is not None, c.names())
    c.type_pin()
    c.tap("Games")
    for _ in range(16):
        c.tap("Next", hold=120)
    rows = [b["b"] for b in c.on_screen["boxes"] if b["n"] == "" and not b["h"] and b["b"][2] < 40]
    if expect("the last page of the player's games list is up", bool(rows), c.names()):
        x0, y0, x1, y1 = max(rows, key=lambda b: b[1])
        c.host("@tap %d %d 300" % ((x0 + x1) // 2, (y0 + y1) // 2))
        time.sleep(0.5)
        c.turn()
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
    said = c.ask("game 1 %s on" % wrong)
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


# ---- the bench tool -----------------------------------------------------------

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
        for name, run in (("player", player_run), ("guest", guest_run), ("giving", giving_run)):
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
