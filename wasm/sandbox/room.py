# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The room a card game runs in is gone when the game is (issue 441).

    python3 wasm/sandbox/room.py <braino built with -DBRAINO_CARD_GAMES=ON
                                  -DBRAINO_TEST_HOOKS=ON> [<work folder>]

One game does all it may: it fills its memory, keeps a slot, a table and a
score on its card, makes a sound and a light, and puts a move on the air. It
counts its goodbyes, one for each time the console calls its leave(). It is
left every way a game can be left:

    by Home, by another game opened over it, by `wasm stop`, by its own
    go_home(), and by a console asleep for a quarter of an hour: one goodbye

    by a fault, by a frame that never ends, and by its card being pulled: none

After each, a second game looks through the whole of its memory before it has
written any, and finds nothing but noughts; and this console says on the air
just what it said before the first was opened. At the end the console's own
storage is the same byte for byte as before any of it, and on the card
nothing has changed outside the games' own saves/.
"""

import hashlib
import os
import shutil
import struct
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import check  # noqa: E402  (the console, and the players on it)
import make  # noqa: E402  (the module writer)

from make import CALL, DROP, END, I32_CONST, I32_LOAD, I32_STORE, call, const, module  # noqa: E402,F401

LOOP, BR, BR_IF, IF, VOID = 0x03, 0x0C, 0x0D, 0x04, 0x40
I32_EQ, I32_LT_S, I32_ADD, I32_OR = 0x46, 0x48, 0x6A, 0x72

COUNT, FRAMES, FOUND, AT, LOOKED = 4096, 4100, 4104, 4108, 4112
MINE, MINE_BYTES = 8192, 36 * 1024     # what one fills and the next looks through

IMPORTS = [("store_load", 3, 1), ("store_save", 3, 0), ("table_save", 3, 0), ("score_best", 2, 1),
           ("near_publish", 5, 1), ("sound", 1, 0), ("light", 2, 0), ("go_home", 0, 0), ("touch", 1, 1),
           ("near_fresh_session", 2, 1)]
LOAD, SAVE, TABLE, SCORE, PUBLISH, SOUND, LIGHT, HOME, TOUCH, FRESH = range(len(IMPORTS))


def word(at):
    return const(at) + bytes([I32_LOAD, 2, 0])


def put(at, value):
    return const(at) + value + bytes([I32_STORE, 2, 0])


def more(at, by=1):
    return put(at, word(at) + const(by) + bytes([I32_ADD]))


def dropped(body):
    return body + bytes([DROP])


INIT = (dropped(call(LOAD, 0, COUNT, 4)) + call(SAVE, 1, make.TEXT_AT, 16) + call(TABLE, -1, make.TEXT_AT, 16)
        + dropped(call(SCORE, 7, 0)) + dropped(call(FRESH, 0, 0) + call(PUBLISH, 1, 2, 3, 0)) + call(SOUND, 0)
        + call(LIGHT, 0x00FF00, 100) + const(MINE) + const(0xA5) + const(MINE_BYTES) + b"\xfc\x0b\x00")
LEAVE = more(COUNT) + call(SAVE, 0, COUNT, 4)


def game(in_its_fifth=b""):
    frame = (more(FRAMES) + call(SAVE, 2, FRAMES, 4) + word(FRAMES) + const(5) + bytes([I32_EQ, IF, VOID])
             + in_its_fifth + bytes([END]))
    return module(IMPORTS, INIT, frame, LEAVE)


# Every word of its memory the first one filled, and what the console says the
# last touch was, brought together in one and kept.
LOOK = (put(AT, const(MINE)) + bytes([LOOP, VOID])
        + put(FOUND, word(FOUND) + word(AT) + bytes([I32_LOAD, 2, 0, I32_OR]))
        + more(AT, 4) + word(AT) + const(MINE + MINE_BYTES) + bytes([I32_LT_S, BR_IF, 0, END])
        + dropped(call(TOUCH, 4200)) + put(FOUND, word(FOUND) + word(4208) + bytes([I32_OR]))
        + put(LOOKED, const(1)) + call(SAVE, 0, FOUND, 12))

GAMES = {
    "room": game(),
    "roomhome": game(call(HOME)),
    "roomfault": game(put(1 << 27, const(1))),
    "roomspin": game(bytes([LOOP, VOID, BR, 0, END])),
    "roomnext": module(IMPORTS, LOOK, b""),
}


def kept(folder, what):
    """The newest thing of that name in a game's saves/, or nothing."""
    saves = os.path.join(folder, "saves")
    for f in sorted(os.listdir(saves)) if os.path.isdir(saves) else []:
        if f.endswith("%s.sav" % what):
            with open(os.path.join(saves, f), "rb") as data:
                return data.read()
    return b""


def number(data):
    return struct.unpack("<I", data[:4])[0] if len(data) >= 4 else 0


def whole_card(apps):
    """Every file on it but what games keep in their own saves/."""
    out = {}
    for folder, _, files in os.walk(apps):
        if os.path.basename(folder) == "saves":
            continue
        for f in files:
            with open(os.path.join(folder, f), "rb") as data:
                out[os.path.relpath(os.path.join(folder, f), apps)] = hashlib.sha256(data.read()).hexdigest()
    return out


def main():
    if len(sys.argv) not in (2, 3):
        sys.stderr.write(__doc__)
        return 2
    program = os.path.abspath(sys.argv[1])
    work = os.path.abspath(sys.argv[2] if len(sys.argv) == 3 else "room-run")
    shutil.rmtree(work, ignore_errors=True)
    apps, air = os.path.join(work, "apps"), os.path.join(work, "air")
    os.makedirs(air)
    for gid, wasm in GAMES.items():
        make.game(apps, gid, gid.capitalize(), wasm, needs="nearby")
    check.seed(work, ["Admin", "Tester"], 1, {1: list(GAMES)})
    expect = check.Expect("room")
    c = check.Console(program, work, BRAINO_WALK_LOG="1", BRAINO_BLE_LOOPBACK=air)
    expect("the PC build starts", c.ask("get sound", 90) is not None)
    c.ask("unlock 0000")
    for line in ("set beacon on", "set nearby on", "set lock on"):
        expect("`%s`" % line, (c.ask(line) or "").startswith("ok"))
    c.host("@key home")
    c.wait_screen("Launcher")
    c.host("@open none")         # reads the apps folder; no such game

    def nvs():
        with open(os.path.join(work, "nvs.txt"), "rb") as f:
            return f.read()

    def on_the_air():
        for f in os.listdir(air):
            if f.endswith(".adv"):
                with open(os.path.join(air, f), "rb") as data:
                    return data.read()
        return b""

    def soon(true, seconds=15):
        end = time.time() + seconds
        while time.time() < end:
            if true():
                return True
            time.sleep(0.1)
        return bool(true())

    def start(gid):
        """Open and past its first frames; how many goodbyes it had said."""
        folder = os.path.join(apps, gid)
        before = number(kept(folder, "0"))
        mark = c.mark()
        c.host("@open %s" % gid)
        opened = c.wait(lambda l: "[wasm] load: file=" in l, 20, mark) is not None
        expect("%s opens" % gid, opened, c.seen[-5:])
        return before

    def next_finds_nothing(when):
        folder = os.path.join(apps, "roomnext")
        for f in os.listdir(os.path.join(folder, "saves")):
            os.remove(os.path.join(folder, "saves", f))
        start("roomnext")
        soon(lambda: len(kept(folder, "0")) == 12)
        found, _, looked = struct.unpack("<3I", kept(folder, "0").ljust(12, b"\0"))
        expect("%s: the next game finds only noughts" % when, looked == 1 and found == 0, (looked, hex(found)))
        c.ask("unlock 0000")
        c.ask("wasm stop")
        c.wait_screen("Launcher")

    quiet = None
    soon(lambda: on_the_air() != b"")
    next_finds_nothing("before any of it")      # and the approvals are all stored
    c.turn()
    time.sleep(2)
    quiet, stored, card = on_the_air(), nvs(), whole_card(apps)
    expect("the console is on the air", bool(quiet))

    def asleep():
        c.host("@key lock")
        expect("the padlock puts it to sleep", c.wait_screen("Asleep"), c.screen)
        mark = c.mark()
        c.host("@later %d" % (14 * 60 * 1000))
        c.turn()
        time.sleep(0.5)
        expect("after fourteen minutes asleep the game is still open", not c.said("closes: asleep", mark))
        c.host("@later %d" % (2 * 60 * 1000))
        expect("after a quarter of an hour it closes",
               c.wait(lambda l: "closes: asleep for 15 minutes" in l, 10, mark) is not None)
        expect("and the console sleeps on", c.screen == "Asleep", c.screen)
        expect("unlocked, it is at the launcher", c.hold_to_unlock() and c.screen == "Launcher", c.screen)

    def pulled():
        os.rename(os.path.join(apps, "room"), os.path.join(work, "pulled"))
        mark = c.mark()
        expect("its card pulled, the game ends", c.wait(lambda l: "its card was taken out" in l, 25, mark) is not None)

    def stop():
        c.ask("unlock 0000")
        c.ask("wasm stop")

    ways = (
        ("Home", "room", lambda: c.host("@key home"), 1),
        ("another game", "room", lambda: None, 1),           # next_finds_nothing() opens it
        ("wasm stop", "room", stop, 1),
        ("its own go_home()", "roomhome", lambda: None, 1),
        ("asleep for a quarter of an hour", "room", asleep, 1),
        ("a fault", "roomfault", lambda: (time.sleep(2), c.host("@key home")), 0),
        ("a frame that never ends", "roomspin", lambda: c.wait_screen("Launcher", 20), 0),
        ("its card pulled", "room", pulled, 0),
    )
    for how, gid, leave, goodbyes in ways:
        print("-- %s" % how, flush=True)
        folder = os.path.join(apps, gid)
        before = start(gid)
        if gid == "room":
            expect("its move goes on the air", soon(lambda: on_the_air() != quiet))
            expect("and it is playing", soon(lambda: number(kept(folder, "2")) > 5))
        leave()
        if how != "another game":
            c.wait_screen("Launcher")
            expect("%s: the air is as it was before" % how, soon(lambda: on_the_air() == quiet),
                   (quiet.hex(), on_the_air().hex()))
        next_finds_nothing(how)
        if how == "its card pulled":
            folder = os.path.join(work, "pulled")
        said = number(kept(folder, "0")) - before
        expect("%s: leave() was called %d time(s)" % (how, goodbyes), said == goodbyes, said)
        if how == "its card pulled":
            os.rename(folder, os.path.join(apps, gid))

    c.turn()
    time.sleep(2)
    expect("the console's storage is the same, byte for byte", nvs() == stored,
           sorted(set(nvs().split(b"\n")) ^ set(stored.split(b"\n")))[:6])
    expect("and so is the card, but for what the games keep", whole_card(apps) == card)
    problems = expect.problems + c.quit(os.path.join(work, "run.log"))
    for p in problems:
        print("PROBLEM:", p)
    print("%d problems; the log is in %s" % (len(problems), work))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
