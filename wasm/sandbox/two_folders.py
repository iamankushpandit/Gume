# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""One card game in two folders at once, as two cards that both hold it.

    python3 wasm/sandbox/two_folders.py <braino built with -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON> [<work folder>]

Twice: with a game.wasm, and with a game in pieces, one file game.rv made here
from wasm/rv/tests.c.

Starts the PC build with BRAINO_APPS naming two folders, "first" and
"second", each with the same game -- one that stores something every frame --
and fails unless

  * the game is played from the first folder and saves there;
  * the first folder, taken away while the game is open, ends the game and
    takes the player home, and the second folder's copy is never written to
    (WasmFiles::opening());
  * with the game closed, Scores shows the best kept beside the copy the
    launcher now offers, the second's.

It ends with no sanitizer report. The pictures and the log are left in the
work folder.
"""

import hashlib
import os
import queue
import shutil
import struct
import subprocess
import sys
import threading
import time

import check
import make

GAME = "sbxtwice"
# Score 7 and sixteen bytes, every frame: a game with something to save at
# the moment its card goes.
CODE = make.module(make.DRAW_IMPORTS, b"", make.KEEP)
FILE = "game.wasm"
# The runtime asks whether an open game's card is still there every ten
# seconds (CARD_ASK_MS in AppRuntimeWasm.cpp).
GONE_WITHIN = 60


def put_game(apps):
    folder = os.path.join(apps, GAME)
    os.makedirs(folder)
    with open(os.path.join(folder, FILE), "wb") as f:
        f.write(CODE)
    with open(os.path.join(folder, "game.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("format = 1\napi = 3\nid = %s\ntitle = Twice\nsubtitle = It is on two cards.\n"
                "blurb = A bench for two cards.\nsha256 = %s\n" % (GAME, hashlib.sha256(CODE).hexdigest()))


def seed(work):
    """A console past its setup whose player, Tester, was given the game and
    Scores: check.py says why the list is seeded."""
    shown = [check.visibility_key(i) | check.SHOWN_BIT for i in (GAME, "scores")]
    gvis = b"".join(struct.pack("<H", e) for e in shown)
    gvis += b"\0" * (2 * check.VISIBILITY_SLOTS - len(gvis))
    rows = [("schema", "02", "0300"), ("kids", "01", "02"),
            ("pname0", "21", b"Admin".hex() + "00"), ("pname1", "21", b"Tester".hex() + "00"),
            ("admin_idx", "01", "00"), ("profile", "01", "01"), ("setupStage", "01", "ff"),
            ("p1_gvis", "42", gvis.hex())]
    with open(os.path.join(work, "nvs.txt"), "w", encoding="utf-8") as f:
        for row in rows:
            f.write("cydkids\t%s\t%s\t%s\n" % row)


def saves_of(apps):
    folder = os.path.join(apps, GAME, "saves")
    return sorted(os.listdir(folder)) if os.path.isdir(folder) else []


def main():
    global CODE, FILE
    if len(sys.argv) not in (2, 3):
        sys.stderr.write(__doc__)
        return 2
    program = os.path.abspath(sys.argv[1])
    work = os.path.abspath(sys.argv[2] if len(sys.argv) == 3 else "two-folders-run")
    shutil.rmtree(work, ignore_errors=True)
    failed = play(program, os.path.join(work, "wasm"))
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
    sys.path.insert(0, os.path.join(root, "tools"))
    import pack_rv
    CODE = pack_rv.pack(pack_rv.compiled([os.path.join(root, "wasm", "rv", "tests.c")], ["-DTEST_TWICE"]))
    FILE = "game.rv"
    return play(program, os.path.join(work, "pieces")) or failed


def play(program, work):
    first, second = (os.path.join(work, card, "apps") for card in ("first", "second"))
    for apps in (first, second):
        put_game(apps)
    seed(work)

    env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
    env.update({"BRAINO_HOST_COMMANDS": "1", "BRAINO_DATA_DIR": work, "BRAINO_PANEL": "640x480",
                "BRAINO_APPS": first + ":" + second,
                "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"})
    proc = subprocess.Popen([program], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1, env=env)
    lines = queue.Queue()
    seen = []

    def read():
        for line in proc.stdout:
            seen.append(line.rstrip("\n"))
            lines.put(seen[-1])
        lines.put(None)

    threading.Thread(target=read, daemon=True).start()

    def send(line):
        try:
            proc.stdin.write(line + "\n")
            proc.stdin.flush()
        except (BrokenPipeError, ValueError):
            pass

    def wait_for(wanted, timeout):
        """The first line from here on with one of `wanted` in it."""
        end = time.time() + timeout
        while time.time() < end:
            try:
                line = lines.get(timeout=max(0.05, end - time.time()))
            except queue.Empty:
                break
            if line is None:
                break
            if any(w in line for w in wanted):
                return line
        return None

    problems = []

    def opened(app):
        send("@open %s" % app)
        said = wait_for(["[host] @open"], 30)
        if not said or not said.rstrip().endswith("ok"):
            problems.append("%s not opened: %s" % (app, said))

    def scores(shot, best, name):
        """What Scores draws below its header with `best` kept on the second
        card."""
        folder = os.path.join(second, GAME, "saves")
        os.makedirs(folder, exist_ok=True)
        with open(os.path.join(folder, name), "wb") as f:
            f.write(struct.pack("<I", best))
        opened("math")      # away from Scores, so that opening it reads again
        opened("scores")
        time.sleep(2.0)
        send("@shot %s" % shot)
        wait_for(["[host] saved"], 15)
        path = os.path.join(work, shot + ".bmp")
        if not os.path.exists(path):
            problems.append("no picture of Scores")
            return None
        _, h, rows = check.pixels(path)
        return rows[h // 8:]

    send("unlock 0000")
    if not wait_for(["ok", "err "], 90):
        problems.append("the PC build did not start")
    send("@open sbx-none")   # reads the folders; no such game
    wait_for(["[host] @open"], 30)

    # ---- played from the first folder, and saved there --------------------
    opened(GAME)
    where = wait_for(["read from "], 15)
    print("played:", where)
    if not where or first not in where:
        problems.append("not read from the first folder: %s" % where)
    wait_for(["load: file="], 15)
    # A save waits for the disk, which on a busy machine can take seconds.
    end = time.time() + 60
    while time.time() < end and not any(n.endswith("s.sav") for n in saves_of(first)):
        time.sleep(0.1)
    kept = saves_of(first)
    print("first folder's saves/:", " ".join(kept) or "(none)")
    if not [n for n in kept if not n.endswith(".part")]:
        problems.append("the game kept nothing in the folder it was played from")

    # ---- the first folder taken away while it is open ----------------------
    os.rename(os.path.join(work, "first"), os.path.join(work, "pulled"))
    said = wait_for(["its card was taken out"], GONE_WITHIN)
    print("card gone:", said)
    if not said:
        problems.append("the game went on from the other folder after its own was taken away")
        send("wasm stop")
    time.sleep(1.0)
    wrong = saves_of(second)
    print("second folder's saves/:", " ".join(wrong) or "(none)")
    if wrong:
        problems.append("the second folder was written to: %s" % " ".join(wrong))
    if os.path.exists(os.path.join(work, "first")):
        problems.append("the first folder was made again")

    # ---- closed: Scores reads the copy that is there -----------------------
    best = [n for n in kept if n.endswith("s.sav")]
    if len(best) == 1:
        few, many = (scores(shot, n, best[0]) for shot, n in (("scores-few", 12), ("scores-many", 987654)))
        if few is not None and few == many:
            problems.append("Scores does not show the best kept in the second folder")
        else:
            print("Scores follows the second folder's best")
    else:
        problems.append("no score file to look for in Scores: %s" % " ".join(kept))

    send("lock")
    send("@quit")
    try:
        proc.wait(30)
    except subprocess.TimeoutExpired:
        proc.kill()
        problems.append("the program did not leave when asked")
    text = "\n".join(seen)
    for mark in ("ERROR: AddressSanitizer", "runtime error:", "Segmentation fault"):
        if mark in text:
            at = text.find(mark)
            problems.append("the log says: %s" % text[at:at + 400])
    with open(os.path.join(work, "run.log"), "w", encoding="utf-8") as f:
        f.write(text + "\n")
    for p in problems:
        print("PROBLEM:", p)
    print("two folders, %s: %d problems; log and pictures in %s" % (FILE, len(problems), work))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
