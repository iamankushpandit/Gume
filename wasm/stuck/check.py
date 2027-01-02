# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Open every game make.py writes on the PC build, and check the console
survives each one.

    python3 wasm/stuck/check.py <braino built with -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON> [<work folder>]

One program, all the games in turn, because surviving one is not the claim:
the console has to come home, say why, and still be a console for the next.
For each game it asks that

  * the game is stopped, the log says so, and the console goes home
    ("[wasm] '<id>' stopped answering: ended, going home"),
  * that happens at three seconds and well inside the platforms' last
    resorts -- the program's ten-second alarm and a board's twelve-second
    watchdog -- whether the game was loading, in init() or in a frame, and
    that no one call held the console more than HELD_S,
  * a game in make.DEEP is ended for its depth instead ("went too deep"),
    and long before the three seconds,
  * the serial console still answers afterwards,

except for the games in make.REFUSED, which wasm3 refuses as it reads them
and which must say so ("[wasm] error") in that time instead, and those in
make.DEEP_ON_A_BOARD, which must simply run here,

and at the end that what one of them logged is a single line that cannot be
taken for the console's own reply, and that the program leaves when asked,
with no sanitizer report and no "[wasm] a game held the console" (host/src/HostWasmStack.cpp). A
picture of each home screen with its notice is left in the work folder.
"""

import os
import queue
import shutil
import struct
import subprocess
import sys
import threading
import time

import make

LIMIT_S = 3.0
LATEST_S = 8.0    # stopped by then, or something else did it
# The call itself, from the console's last line before it to the line that
# says it was stopped. For a game stuck at load or in init() that is the hold
# itself; one stuck in a frame has painted its first four since that line,
# over a second on a busy machine under the sanitizers, and HELD_S leaves
# room for them. A loop of big copies held it for six to eight seconds before
# they were counted (tools/wasm3_patch.py), which LATEST_S alone would let by.
HELD_S = LIMIT_S + 2.5

CARD_HOLDS = 8    # src/wasm/WasmFiles.h: MAX_FOUND, the most games one look lists

# src/hal/GameVisibility.h: SLOTS, SHOWN_BIT and keyOf(), the 14-bit FNV-1a
# fold of a game's id that a player's games list holds it by.
VISIBILITY_SLOTS = 64
SHOWN_BIT = 0x8000
ID_MASK = (1 << 14) - 1


def visibility_key(gid):
    h = 2166136261
    for c in gid.encode():
        h ^= c
        h = (h * 16777619) & 0xFFFFFFFF
    return (((h >> 16) ^ (h & 0xFFFF)) & ID_MASK) or 1


def main():
    if len(sys.argv) not in (2, 3):
        sys.stderr.write(__doc__)
        return 2
    program = os.path.abspath(sys.argv[1])
    work = os.path.abspath(sys.argv[2] if len(sys.argv) == 3 else "stuck-run")
    shutil.rmtree(work, ignore_errors=True)
    games = sorted(make.GAMES)
    problems = []
    longest = 0.0
    for at in range(0, len(games), CARD_HOLDS):
        said, held = run(program, os.path.join(work, "card%d" % (at // CARD_HOLDS + 1)), games[at:at + CARD_HOLDS])
        problems += said
        longest = max(longest, held)
    for p in problems:
        print("PROBLEM:", p)
    print("the longest any game held the console: %.2f s" % longest)
    print("%d games, %d problems; logs and pictures in %s" % (len(games), len(problems), work))
    return 1 if problems else 0


def run(program, work, games):
    """One console with these games on its card: its problems, and the longest
    any of them held it, in seconds."""
    make.write(os.path.join(work, "apps"), games)
    # A console past its first-time setup, with one player besides the
    # administrator, and that player at the console: a card game is played
    # only by a player it was given to. A player's session reads only the folders
    # of games already given to somebody (CardGrant::mayRead()), so the
    # player's games list is seeded with them, as the administrator would have
    # left it: p1_gvis, SLOTS two-byte entries, each a game's key with the
    # shown bit. The PIN is the public default 0000.
    gvis = b"".join(struct.pack("<H", visibility_key(g) | SHOWN_BIT) for g in games)
    gvis += b"\0" * (2 * VISIBILITY_SLOTS - len(gvis))
    with open(os.path.join(work, "nvs.txt"), "w", encoding="utf-8") as f:
        def put(key, kind, value):
            f.write("cydkids\t%s\t%s\t%s\n" % (key, kind, value))
        put("schema", "02", "0300")
        put("kids", "01", "02")
        put("pname0", "21", "Admin".encode().hex() + "00")
        put("pname1", "21", "Tester".encode().hex() + "00")
        put("admin_idx", "01", "00")
        put("profile", "01", "01")
        put("setupStage", "01", "ff")
        put("p1_gvis", "42", gvis.hex())

    env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
    env.update({"BRAINO_HOST_COMMANDS": "1", "BRAINO_DATA_DIR": work, "BRAINO_PANEL": "640x480",
                "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"})
    proc = subprocess.Popen([program], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1, env=env)
    lines = queue.Queue()
    seen = []
    said_at = []   # (when, line) for the card-game runtime's own lines

    def read():
        for line in proc.stdout:
            line = line.rstrip("\n")
            seen.append(line)
            if line.startswith("[wasm] "):
                said_at.append((time.time(), line))
            lines.put(line)
        lines.put(None)

    threading.Thread(target=read, daemon=True).start()

    def send(line):
        try:
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
        except (BrokenPipeError, ValueError):
            pass   # the program has gone; the log below says why

    def wait_for(pred, timeout):
        end = time.time() + timeout
        while time.time() < end:
            try:
                line = lines.get(timeout=max(0.05, end - time.time()))
            except queue.Empty:
                break
            if line is None:
                return None
            if pred(line):
                return line
        return None

    problems = []
    send("unlock 0000")
    if not wait_for(lambda l: l.startswith("ok") or l.startswith("err "), 90):
        problems.append("the PC build did not start")
    send("@open stuck-none")   # reads the apps folder; no such game
    wait_for(lambda l: l.startswith("[host] @open"), 30)
    for gid in games:
        send("game 1 %s on unsigned" % gid)
        said = wait_for(lambda l: l.startswith("ok") or l.startswith("err "), 10)
        if not said or not said.startswith("ok"):
            problems.append("%s: not given to the player (%s)" % (gid, said))

    longest = 0.0
    for gid in games:
        send("@open %s" % gid)
        opened = wait_for(lambda l: l.startswith("[host] @open"), 30)
        t0 = time.time()
        if proc.poll() is not None:
            problems.append("the program left, at %s" % gid)
            break
        if not opened or not opened.rstrip().endswith("ok"):
            problems.append("%s: not opened (%s)" % (gid, opened))
            continue
        refused = gid in make.REFUSED
        deep = gid in make.DEEP
        if gid in make.DEEP_ON_A_BOARD:
            # Its first frame is drawn, or it was ended after all.
            time.sleep(1.0)
            send("get theme")
            answered = wait_for(lambda l: l.startswith("ok") or l.startswith("err ") or "going home" in l
                                or "[wasm] error" in l, 10)
            if not answered or not answered.startswith("ok"):
                problems.append("%s: did not simply run (%s)" % (gid, answered))
            print("%-11s runs here" % gid)
            continue
        mark = ("[wasm] error" if refused else "'%s' went too deep" % gid if deep
                else "'%s' stopped answering" % gid)
        done = wait_for(lambda l: mark in l, LATEST_S + 10)
        took = time.time() - t0
        if not done:
            problems.append("%s: never %s" % (gid, "refused" if refused else "stopped"))
            break
        verdict = "ok" if took <= LATEST_S else "TOO SLOW"
        if took > LATEST_S:
            problems.append("%s: took %.1f s" % (gid, took))
        held = 0.0
        if not refused:
            at = next(i for i in range(len(said_at) - 1, 0, -1) if said_at[i][1].startswith("[wasm] error"))
            held = said_at[at][0] - said_at[at - 1][0]
            longest = max(longest, held)
            if deep:
                if held > LIMIT_S:
                    verdict = "SLOW TO END"
                    problems.append("%s: took %.1f s to end for its depth" % (gid, held))
            elif held > HELD_S:
                verdict = "HELD %.1f s" % held
                problems.append("%s: one call held the console %.1f s" % (gid, held))
            elif held < LIMIT_S - 0.5:
                verdict = "NOT TIMED"
                problems.append("%s: the call was not timed (%.1f s)" % (gid, held))
        print("%-11s %s after %4.1f s, held %.2f s  %s" % (gid, "refused: " + done.split(": ", 1)[-1] if refused
                                              else "stopped and home", took, held, verdict))
        time.sleep(0.5)
        send("@shot %s-home" % gid)
        wait_for(lambda l: l.startswith("[host] @shot"), 10)
        send("get theme")
        if not wait_for(lambda l: l.startswith("ok") or l.startswith("err "), 10):
            problems.append("%s: the console did not answer afterwards" % gid)

    send("lock")
    send("@quit")
    try:
        proc.wait(30)
    except subprocess.TimeoutExpired:
        proc.kill()
        problems.append("the program did not leave when asked")
    # stuckrects logs a line break and "ok forged!!" (make.FORGE). A player's
    # console says nothing a game wants said, and a bench as part of one line.
    if any("forged" in l and "[wasm] app: .ok forged!!" not in l for l in seen):
        problems.append("a game's log line reads as the console's own reply")
    if "stuckrects" in games and any("[wasm] app:" in l for l in seen):
        problems.append("a game's words are on a player's console's log")
    text = "\n".join(seen)
    for mark in ("ERROR: AddressSanitizer", "runtime error:", "a game held the console", "Segmentation fault"):
        if mark in text:
            at = text.find(mark)
            problems.append("the log says: %s" % text[at:at + 400])
    with open(os.path.join(work, "run.log"), "w", encoding="utf-8") as f:
        f.write(text + "\n")
    return problems, longest


if __name__ == "__main__":
    sys.exit(main())
