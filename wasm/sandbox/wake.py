# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A card game's picture after the console wakes, and a slow card (issue 107).

    python3 wasm/sandbox/wake.py <braino built with -DBRAINO_CARD_GAMES=ON
                                  -DBRAINO_TEST_HOOKS=ON> [<work folder> [<tapsquare folder>]]

Each game is written here by hand, as wasm/stuck/make.py writes its own, and
opened on the PC build as a player. The Lock button puts the console to
sleep, a press wakes it, a hold unlocks it, and the game's part of the screen
must be there again:

    wkonce     draws its screen once and never again, and was made before
               redraw(): started from the beginning, once
    wktold     draws once, and again when redraw() says so: carries on, in
               the colour redraw() chose
    wkevery    draws everything every frame: left alone
    wkfield    colours its whole area once, blacks it, and then paints only a
               field in the middle, every frame: left alone
    wkframe    colours its whole area once, and then paints only a frame round
               it, one pixel wide, with fill_shapes(): started again, once

wkonce is also covered by the screen saver, half a minute later. With a
folder holding Tap Square (its game.txt and game.wasm) its menu goes through
the same.

Then, with every save taking four seconds (BRAINO_SLOW_CARD_MS):

    wkslow     saves once in a frame: goes on afterwards
    wkgreedy   does nothing but save: stopped, and the console goes home

And two games as an earlier Braino! could play them, one with a call that is
gone and one with a call that has changed: the screen says so in plain words.

Pictures and logs are left in the work folder.
"""

import os
import queue
import re
import shutil
import struct
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "stuck"))
import make  # noqa: E402  (wasm/stuck/make.py: the module writer and the card folder)

from make import (BR, CALL, END, GLOBAL_GET, GLOBAL_SET, I32_ADD, IF, LOOP, NOTHING, RETURN, VOID,  # noqa: E402
                  const, module, store)

MAGENTA, GREEN = 0xF81F, 0x07E0
I32_NE, I32_LOAD, LOCAL_GET, I32_STORE = 0x47, 0x28, 0x20, 0x36
SLOW_MS = 4000
FILL = ("braino", "fill_rect", 2)


def paint(colour):
    return const(0) + const(0) + const(30000) + const(30000) + colour + bytes([CALL, 0])


# Global 0 counts frames; the body runs in the fifth alone.
def in_fifth(body):
    return (bytes([GLOBAL_GET, 0]) + const(1) + bytes([I32_ADD, GLOBAL_SET, 0, GLOBAL_GET, 0]) + const(5)
            + bytes([I32_NE, IF, VOID, RETURN, END]) + body)


# Global 0 is "drawn", global 1 the colour.
ONCE = (bytes([GLOBAL_GET, 0, IF, VOID, RETURN, END]) + paint(bytes([GLOBAL_GET, 1])) + const(1)
        + bytes([GLOBAL_SET, 0]))
SAVE = const(-1) + const(16) + const(4) + bytes([CALL, 0])
SAVED = store(16, int.from_bytes(b"kept", "little")) + SAVE + const(16) + const(4) + bytes([CALL, 1])
BUMP = const(16) + const(16) + bytes([I32_LOAD, 2, 0]) + const(1) + bytes([I32_ADD, I32_STORE, 2, 0])
# Global 0 is "blacked": the whole area, then the field for ever.
FIELD = (bytes([GLOBAL_GET, 0]) + const(0) + bytes([I32_NE, IF, VOID]) + const(80) + const(20) + const(160)
         + const(120) + const(MAGENTA) + bytes([CALL, 0, RETURN, END]) + paint(const(MAGENTA)) + paint(const(0))
         + const(1) + bytes([GLOBAL_SET, 0]))
# Global 0 is "drawn": the whole area once, then for ever one shape, a frame (7)
# of 639 by 420 at 0, 0.
FRAME = (bytes([GLOBAL_GET, 0]) + const(0) + bytes([I32_NE, IF, VOID]) + store(16, 0) + store(20, 420 << 16 | 639)
         + store(24, 7 << 16 | MAGENTA) + const(16) + const(1) + bytes([CALL, 1, RETURN, END])
         + paint(const(MAGENTA)) + const(1) + bytes([GLOBAL_SET, 0]))
# As a game.wasm of Braino! 5.16 may ask: a call there is no more, and one that
# takes other numbers now.
OLDER = {"wkgone": module([(0, NOTHING, "init"), (1, const(16) + bytes([CALL, 0]), "frame")],
                          imports=[("braino", "near_self", 1)]),
         "wkother": module([(0, NOTHING, "init"), (1, const(0) * 4 + bytes([CALL, 0]), "frame")],
                           imports=[("braino", "near_seat", 3)])}
KEEP = [("braino", "table_save", 5), ("braino", "log", 4)]

GAMES = {
    "wkonce": module([(0, NOTHING, "init"), (1, ONCE, "frame")], imports=[FILL],
                     globals_=[const(0), const(MAGENTA)]),
    "wktold": module([(0, NOTHING, "init"), (1, ONCE, "frame"),
                      (0, const(0) + bytes([GLOBAL_SET, 0]) + const(GREEN) + bytes([GLOBAL_SET, 1]), "redraw")],
                     imports=[FILL], globals_=[const(0), const(MAGENTA)]),
    "wkevery": module([(0, NOTHING, "init"), (1, paint(const(MAGENTA)), "frame")], imports=[FILL]),
    "wkfield": module([(0, NOTHING, "init"), (1, FIELD, "frame")], imports=[FILL], globals_=[const(0)]),
    "wkframe": module([(0, NOTHING, "init"), (1, FRAME, "frame")],
                      imports=[FILL, ("braino", "fill_shapes", 4)], globals_=[const(0)]),
    "wkslow": module([(0, NOTHING, "init"), (1, in_fifth(SAVED), "frame")], imports=KEEP, globals_=[const(0)]),
    "wkgreedy": module([(0, NOTHING, "init"),
                        (1, in_fifth(bytes([LOOP, VOID]) + BUMP + SAVE + bytes([BR, 0, END])), "frame")],
                       imports=KEEP, globals_=[const(0)]),
}

VISIBILITY_SLOTS = 64   # src/hal/GameVisibility.h, as in check.py
SHOWN_BIT = 0x8000


def visibility_key(gid):
    h = 2166136261
    for c in gid.encode():
        h = ((h ^ c) * 16777619) & 0xFFFFFFFF
    return (((h >> 16) ^ (h & 0xFFFF)) & 0x3FFF) or 1


def picture(path):
    """(width, height, rows of RGB bytes, top first) from the host's BMP."""
    with open(path, "rb") as f:
        data = f.read()
    off = struct.unpack_from("<I", data, 10)[0]
    w, h = struct.unpack_from("<ii", data, 18)
    step = struct.unpack_from("<H", data, 28)[0] // 8
    stride = (w * step + 3) & ~3
    rows = [[data[off + y * stride + x * step: off + y * stride + x * step + 3] for x in range(w)]
            for y in range(abs(h))]
    if h > 0:
        rows.reverse()
    return w, abs(h), rows


def share(pic, colour):
    """How much of the lower four fifths of the screen is `colour`."""
    want = {MAGENTA: lambda b, g, r: r > 240 and b > 240 and g < 16,
            GREEN: lambda b, g, r: g > 240 and r < 16 and b < 16}[colour]
    w, h, rows = pic
    part = rows[h // 5:]
    return sum(1 for row in part for p in row if want(*p)) / float(w * len(part))


class Console:
    def __init__(self, program, work, wasm, extra=None):
        self.work = work
        apps = os.path.join(work, "apps")
        for gid, (title, data) in wasm.items():
            make.GAMES[gid] = (title, data)
        make.write(apps, list(wasm))
        ids = list(wasm)
        gvis = b"".join(struct.pack("<H", visibility_key(g) | SHOWN_BIT) for g in ids)
        gvis += b"\0" * (2 * VISIBILITY_SLOTS - len(gvis))
        # Past the first-time setup, a player at the console who has been given
        # the games, the public default PIN 0000.
        with open(os.path.join(work, "nvs.txt"), "w", encoding="utf-8") as f:
            for key, kind, value in (("schema", "02", "0300"), ("kids", "01", "02"),
                                     ("pname0", "21", "Admin".encode().hex() + "00"),
                                     ("pname1", "21", "Tester".encode().hex() + "00"),
                                     ("admin_idx", "01", "00"), ("profile", "01", "01"),
                                     ("setupStage", "01", "ff"), ("p1_gvis", "42", gvis.hex())):
                f.write("cydkids\t%s\t%s\t%s\n" % (key, kind, value))
        env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
        env.update({"BRAINO_HOST_COMMANDS": "1", "BRAINO_DATA_DIR": work, "BRAINO_PANEL": "640x480",
                    "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"})
        env.update(extra or {})
        self.proc = subprocess.Popen([program], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1, env=env)
        self.lines = queue.Queue()
        self.seen = []
        self.problems = []
        threading.Thread(target=self._read, daemon=True).start()
        self.send("unlock 0000")
        if not self.reply(90):
            self.problems.append("the PC build did not start")
        self.send("@open wake-none")   # reads the apps folder; no such game
        self.wait("[host] @open", 30)
        for gid in ids:                # and so approves the file it has now
            self.send("game 1 %s on unsigned" % gid)
            said = self.reply()
            if not said or not said.startswith("ok"):
                self.problems.append("%s: not given to the player (%s)" % (gid, said))

    def _read(self):
        for line in self.proc.stdout:
            self.seen.append(line.rstrip("\n"))
            self.lines.put(self.seen[-1])
        self.lines.put(None)

    def send(self, line):
        try:
            self.proc.stdin.write(line + "\n")
            self.proc.stdin.flush()
        except (BrokenPipeError, ValueError):
            pass

    def wait(self, words, timeout):
        words = (words,) if isinstance(words, str) else words
        end = time.time() + timeout
        while time.time() < end:
            try:
                line = self.lines.get(timeout=max(0.05, end - time.time()))
            except queue.Empty:
                return None
            if line is None:
                return None
            if any(w in line for w in words):
                return line
        return None

    def reply(self, timeout=15):
        end = time.time() + timeout
        while time.time() < end:
            line = self.wait(("ok", "err "), end - time.time())
            if line is None or line.startswith(("ok", "err ")):
                return line
        return None

    def shot(self, name):
        self.send("@shot %s" % name)
        self.wait("[host] @shot", 15)
        return picture(os.path.join(self.work, name + ".bmp"))

    def open(self, gid):
        self.send("@open %s" % gid)
        said = self.wait("[host] @open", 30)
        if not said or not said.rstrip().endswith("ok"):
            self.problems.append("%s: not opened (%s)" % (gid, said))
            return False
        return bool(self.wait("[wasm] load: file=", 20))

    def lock_button(self):
        """The button to hold, when the lock screen is up: its one control."""
        self.send("@stops")
        said = self.wait("[host] @stops", 15) or ""
        at = re.findall(r"(-?\d+),(-?\d+),(-?\d+),(-?\d+),([sh])", said)
        return [int(n) for n in at[0][:4]] if len(at) == 1 and at[0][4] == "s" else None

    def until(self, true, timeout=20):
        end = time.time() + timeout
        while time.time() < end:
            if true():
                return True
            time.sleep(0.3)
        return False

    def wake(self):
        """Press until the lock screen is up: a busy machine can miss a short press."""
        def press():
            self.send("@tap 160 60 600")
            time.sleep(1.2)
            return self.lock_button()
        if not self.until(press):
            self.problems.append("a press did not wake it into the lock screen")

    def unlock(self):
        x0, y0, x1, y1 = self.lock_button() or (0, 0, 0, 0)
        self.send("@tap %d %d 2500" % ((x0 + x1) // 2, (y0 + y1) // 2))
        if not self.until(lambda: not self.lock_button()):
            self.problems.append("holding the button did not unlock it")

    def close(self):
        self.send("@quit")
        try:
            self.proc.wait(30)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.problems.append("the program did not leave when asked")
        text = "\n".join(self.seen)
        for mark in ("ERROR: AddressSanitizer", "runtime error:", "a game held the console"):
            if mark in text:
                self.problems.append("the log says: " + text[text.find(mark):][:400])
        with open(os.path.join(self.work, "run.log"), "w", encoding="utf-8") as f:
            f.write(text + "\n")
        return self.problems


def pictures(program, work, tapsquare):
    wasm = {gid: (gid, GAMES[gid]) for gid in ("wkonce", "wktold", "wkevery", "wkfield", "wkframe")}
    if tapsquare:
        with open(os.path.join(tapsquare, "game.wasm"), "rb") as f:
            wasm["tapsquare"] = ("Tap Square", f.read())
    con = Console(program, work, wasm)

    def covered(gid, how, cover):
        before = con.shot("%s-%s-1before" % (gid, how))
        h = before[1]
        mark = len(con.seen)
        cover()
        con.wake()
        under = con.shot("%s-%s-2covered" % (gid, how))
        con.unlock()

        def is_back():
            after = con.shot("%s-%s-3after" % (gid, how))
            if gid in ("tapsquare", "wkfield"):
                return before[2][h // 5:] == after[2][h // 5:]
            return share(after, GREEN if gid == "wktold" else MAGENTA) > 0.99

        con.until(is_back, 10)
        time.sleep(2.5)            # and it stays, with no second start
        back = is_back()
        restarts = sum("[wasm] load: file=" in l for l in con.seen[mark:])
        if under[2] == before[2]:
            con.problems.append("%s, %s: nothing covered it, so this shows nothing" % (gid, how))
        want = 1 if gid in ("wkonce", "wkframe") else 0
        print("%-9s after %-5s picture %s, started again %d time(s)" % (gid, how, "back" if back else "GONE", restarts))
        if not back:
            con.problems.append("%s: its picture is not back after the %s" % (gid, how))
        if restarts != want:
            con.problems.append("%s: started again %d time(s) after the %s, not %d" % (gid, restarts, how, want))

    def lock():
        con.send("@key lock")
        con.wait("[display] sleep", 15)

    def saver():
        time.sleep(33)

    # Before a game is open: a setting repaints the screen, which clears a
    # game's area as a wake does. Thirty seconds is the shortest there is, and
    # every press starts it again, so it comes only where it is waited for.
    con.send("set saver 30")
    con.reply()
    for gid in wasm:
        if not con.open(gid):
            continue
        time.sleep(1.0)
        covered(gid, "lock", lock)
        if gid == "wkonce":
            covered(gid, "saver", saver)
        con.send("wasm stop")
        con.reply()
    return con.close()


def slow_card(program, work):
    con = Console(program, work, {gid: (gid, GAMES[gid]) for gid in ("wkslow", "wkgreedy")},
                  {"BRAINO_SLOW_CARD_MS": str(SLOW_MS)})
    if con.open("wkslow"):
        # Its save comes with the fifth frame, and no game's words are heard
        # on a player's console: what it kept is what shows that it is through.
        said = con.wait("stopped answering", SLOW_MS / 1000 + 4)
        kept = [f for root, _, files in os.walk(work) for f in files if f.endswith(".sav")]
        con.send("get theme")
        answered = con.reply()
        print("wkslow    a save of %d ms: %s" % (SLOW_MS, said or "it goes on, %d file(s) kept" % len(kept)))
        if said or not kept or not answered:
            con.problems.append("wkslow: one slow save ended it (%s, %s, %s)" % (said, kept, answered))
        con.send("wasm stop")
        con.reply()
    if con.open("wkgreedy"):
        t0 = time.time()
        said = con.wait("'wkgreedy' stopped answering", 40)
        took = time.time() - t0
        print("wkgreedy  nothing but saves: %s after %.1f s" % ("stopped" if said else "NOT STOPPED", took))
        # Eight seconds and the save it is in (WasmGuard.h), with room for a slow machine.
        if not said or took > 16:
            con.problems.append("wkgreedy: not stopped in time (%.1f s)" % took)
        con.send("get theme")
        if not con.reply():
            con.problems.append("the console did not answer after wkgreedy")
    return con.close()


def older(program, work):
    con = Console(program, work, {gid: (gid, OLDER[gid]) for gid in OLDER})
    for gid in OLDER:
        con.send("@open %s" % gid)
        said = con.wait("[wasm] in plain words: ", 20)
        print("%-9s %s" % (gid, said))
        if not said or not said.endswith("This game was made for an earlier Braino!"):
            con.problems.append("%s: not told in plain words why it cannot start (%s)" % (gid, said))
        con.shot(gid)
        con.send("wasm stop")
        con.reply()
    return con.close()


def main():
    if len(sys.argv) not in (2, 3, 4):
        sys.stderr.write(__doc__)
        return 2
    program = os.path.abspath(sys.argv[1])
    work = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else "wake-run")
    shutil.rmtree(work, ignore_errors=True)
    problems = pictures(program, os.path.join(work, "wake"), sys.argv[3] if len(sys.argv) > 3 else None)
    problems += older(program, os.path.join(work, "older"))
    problems += slow_card(program, os.path.join(work, "slow"))
    for p in problems:
        print("PROBLEM:", p)
    print("%d problems; logs and pictures in %s" % (len(problems), work))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
