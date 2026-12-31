# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Plays games in pieces, each one file game.rv, on the PC build.

    python3 wasm/rv/check.py <braino built with -DBRAINO_CARD_GAMES=ON
                              -DBRAINO_TEST_HOOKS=ON> [<work folder>]

The games are wasm/rv/tests.c and Tap Square, compiled here from their C and
packed by tools/pack_rv.py, so it needs clang and lld. A player who was given
them opens each:

    rvsums     ordinary C comes out right, fixed data reaches the panel
    rvkeeps    its picture is there again after a sleep, by its redraw(), and
               what it saved is found the next time
    rvshows    a picture of its file is shown pixel for pixel; one it has not
               and one damaged on the card are the console's "Picture not
               found", and it is told which was which; the console fills
               shapes for it
    tapsquare  the same source as the WebAssembly one, as a player sees it

and these, which must each end with the console still answering:

    rvnever    never comes back: stopped after three seconds, and home
    rvdeep     calls itself for ever
    rvoutside  writes where the console's own memory would be
    rvpointer  has the console write into its program
    rvcalls    calls a number the console has not

Then the card is taken out while a game is open, one that is larger than what
is kept of it in memory and one that is not, and put in again.

And the file changes on the card after it was given: cut short, a byte
wrong, another game under its name, a file from a later Braino. None is
played. Pictures and logs are left in the work folder."""

import hashlib
import os
import re
import shutil
import struct
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
for more in (ROOT / "wasm" / "sandbox", ROOT / "tools"):
    sys.path.insert(0, str(more))
import pack_rv  # noqa: E402  (path set just above)
import wake     # noqa: E402

COLOURS = (0xF800, 0x001F, 0xFFE0, 0xFFFF)
W, H = 32, 24


def picture_1():
    """32 by 24 in four colours, no two rows alike, as src/vm/Picture.h has it;
    and the pixels it stands for."""
    pixels = [(x // 5 + y * 3 + (x * y) % 7 // 5) % 4 for y in range(H) for x in range(W)]
    body = bytes(pixels)
    head = struct.pack("<4sBBHHHHHII", b"BPIC", 1, 3, W, H, 0, 0, 0, len(body), 0)
    return head + struct.pack("<4H", *COLOURS) + body, [COLOURS[p] for p in pixels]


def picture_3():
    """100 by 80 of one colour, over many pieces of the file."""
    body = b"\0" * 8000
    return struct.pack("<4sBBHHHHHII", b"BPIC", 1, 0, 100, 80, 0, 0, 0, len(body), 0) + struct.pack("<H", 0x07FF) + body


def build(work):
    """{id: (title, bytes)} of every game."""
    out = {}
    for name in ("sums", "keeps", "shows", "large", "never", "deep", "outside", "pointer", "calls"):
        game = pack_rv.compiled([HERE / "tests.c"], ["-DTEST_" + name.upper()])
        pictures = []
        if name == "shows":
            pictures = [(1, W, H, 1, picture_1()[0]), (3, 100, 80, 1, picture_3())]
        out["rv" + name] = ("rv" + name, pack_rv.pack(game, pictures=pictures))
    # Picture 3 wrong on the card as the administrator gave it: approved, and
    # so opened, but no piece that is wrong is ever drawn from.
    data = bytearray(out["rvshows"][1])
    data[pack_rv.look(bytes(data))["sums"] - 512 + 3] ^= 1
    out["rvshows"] = ("rvshows", bytes(data))
    tap = pack_rv.compiled([ROOT / "wasm" / "tapsquare" / "tapsquare.c"])
    out["tapsquare"] = ("Tap Square", pack_rv.pack(tap))
    return out


def writer(games):
    def write(apps, ids):
        for gid in ids:
            title, data = games[gid]
            folder = Path(apps, gid)
            folder.mkdir(parents=True, exist_ok=True)
            folder.joinpath("game.rv").write_bytes(data)
            folder.joinpath("game.txt").write_text(
                "format = 1\napi = 3\nid = %s\ntitle = %s\nsubtitle = A test.\nblurb = A test.\nsha256 = %s\n"
                % (gid, title, hashlib.sha256(data).hexdigest()), encoding="utf-8", newline="\n")
    return write


def rgb(c):
    """A panel colour as the picture's bytes have it, blue first, each to
    within what five or six bits can say."""
    return c & 31, c >> 5 & 63, c >> 11


def is_colour(p, c):
    b, g, r = rgb(c)
    return p[0] >> 3 == b and p[1] >> 2 == g and p[2] >> 3 == r


def area(pic, mark):
    """The game's own part of the screen in its own pixels, of which the PC
    build's 640 by 480 shows each two by two: the rows from the first that is
    `mark` in its last pixel."""
    w, _, rows = pic
    for y, row in enumerate(rows):
        if is_colour(row[w - 1], mark):
            return [r[::2] for r in rows[y::2]]
    return []


class Left(Exception):
    """The program is gone, or answers nothing."""


def console(program, work, games, ids, problems):
    con = wake.Console(program, str(work), {i: games[i] for i in ids}, write=writer(games))
    con.problems = problems + con.problems
    return con


def opened(con, gid, line, timeout=20):
    """Opens a game and waits for a line of the log: that line, or None."""
    con.send("@open %s" % gid)
    said = con.wait("[host] @open", 30)
    if not said or not said.rstrip().endswith("ok"):
        con.problems.append("%s: not opened (%s)" % (gid, said))
        return None
    return con.wait(line, timeout)


def answers(con, gid):
    con.send("get theme")
    if not (con.reply() or "").startswith("ok"):
        con.problems.append("the console did not answer after %s" % gid)


def expect(con, what, true):
    print("  %-62s %s" % (what, "ok" if true else "WRONG"), flush=True)
    if not true:
        con.problems.append(what)
    if con.proc.poll() is not None:
        raise Left("the program left by itself with %s, after: %s\n%s" % (con.proc.returncode, what, "\n".join(con.seen[-60:])))


def good(program, work, games, problems):
    ids = ["rvsums", "rvkeeps", "rvshows", "tapsquare"]
    con = console(program, work, games, ids, problems)

    said = opened(con, "rvsums", "[wasm] app: ")
    expect(con, "rvsums: %s" % said, said and said.endswith("app: all well"))
    time.sleep(1)
    rows = area(con.shot("rvsums"), wake.MAGENTA)
    expect(con, "rvsums: fixed data is on the panel", len(rows) > 9 and all(is_colour(rows[y][x], wake.GREEN) == (x < 8 and y < 8)
                                                                         for y in range(1, 9) for x in range(12)))
    con.send("wasm stop")
    con.reply()

    said = opened(con, "rvkeeps", "[wasm] app: ")
    expect(con, "rvkeeps: the first time, %s" % said, said and said.endswith("nothing kept"))
    time.sleep(1)
    expect(con, "rvkeeps: its picture", wake.share(con.shot("rvkeeps-1"), wake.MAGENTA) > 0.99)
    con.send("@key lock")
    con.wait("[display] sleep", 15)
    con.wake()
    con.unlock()
    expect(con, "rvkeeps: its picture again after a sleep, by redraw()",
           con.until(lambda: wake.share(con.shot("rvkeeps-2"), wake.GREEN) > 0.99, 10))
    con.send("wasm stop")
    con.reply()
    said = opened(con, "rvkeeps", "[wasm] app: ")
    expect(con, "rvkeeps: the second time, %s" % said, said and said.endswith("found what it kept"))
    con.send("wasm stop")
    con.reply()

    said = opened(con, "rvshows", "[wasm] app: answers")
    expect(con, "rvshows: told %s" % said, said and said.endswith("answers 1 0 a"))
    time.sleep(1)
    rows = area(con.shot("rvshows"), wake.MAGENTA)
    want = picture_1()[1]
    expect(con, "rvshows: its picture, pixel for pixel", len(rows) == 210 and
           all(is_colour(rows[10 + y][10 + x], want[y * W + x]) for y in range(H) for x in range(W)))
    if len(rows) == 210:
        frames = [[rows[10 + y][x0 + x] for y in range(80) for x in range(100)] for x0 in (60, 200)]
        expect(con, "rvshows: the missing and the damaged look alike", frames[0] == frames[1])
        expect(con, "rvshows: nothing of the damaged one is seen", not any(is_colour(p, 0x07FF) for p in frames[1]))
        expect(con, "rvshows: a sign is in it", len(set(frames[0])) > 1 and not any(is_colour(p, wake.MAGENTA) for p in frames[0]))
        expect(con, "rvshows: nothing beside them is touched",
               all(is_colour(rows[y][x], wake.MAGENTA) for y in (9, 90) for x in range(320)))
        expect(con, "rvshows: the console's shapes", is_colour(rows[115][20], wake.GREEN) and is_colour(rows[130][90], wake.GREEN)
               and is_colour(rows[112][72], wake.MAGENTA))
    con.send("wasm stop")
    con.reply()

    if con.open("tapsquare"):
        time.sleep(1.5)
        pic = con.shot("tapsquare")
        expect(con, "tapsquare: draws its menu", len({p for row in pic[2][100:] for p in row}) > 3)
    con.send("wasm stop")
    con.reply()
    answers(con, "the good ones")
    return con.close()


def bad(program, work, games, problems):
    ends = {"rvnever": "'rvnever' stopped answering", "rvdeep": "[wasm] error frame", "rvoutside": "[wasm] error frame",
            "rvpointer": "[wasm] error frame", "rvcalls": "[wasm] error frame"}
    con = console(program, work, games, list(ends), problems)
    for gid, line in ends.items():
        t0 = time.time()
        said = opened(con, gid, line)
        expect(con, "%s: %s" % (gid, said), bool(said))
        if gid == "rvnever":
            expect(con, "rvnever: in %.1f s" % (time.time() - t0), time.time() - t0 < 9)
        con.send("wasm stop")
        con.reply()
        answers(con, gid)
    return con.close()


def changed(program, work, games, problems):
    con = console(program, work, games, ["rvsums"], problems)
    path = Path(work, "apps", "rvsums", "game.rv")
    data = path.read_bytes()
    later = bytearray(data)
    struct.pack_into("<H", later, 4, 2)
    cases = {"cut short": data[:-512], "a byte wrong": data[:700] + bytes([data[700] ^ 1]) + data[701:],
             "another game": games["rvkeeps"][1], "a later layout": bytes(later), "empty": b"", "itself": data}
    for what, bytes_ in cases.items():
        part = path.with_suffix(".part")
        part.write_bytes(bytes_)
        os.replace(part, path)
        seen = len(con.seen)
        con.send("wasm rvsums")
        con.reply()
        time.sleep(3.5)         # a look at the card is every two seconds
        ran = any(re.search(r"\[wasm\] app: |load: file=", line) for line in con.seen[seen:])
        expect(con, "changed on the card, %s: %s" % (what, "played" if ran else "not played"), ran == (what == "itself"))
        con.send("wasm stop")
        con.reply()
    answers(con, "the changed ones")
    return con.close()


def pulled(program, work, games, problems):
    """The card taken out in play: seen at once by a game that reads from it,
    and within ten seconds by one that does not. And a card put in again."""
    con = console(program, work, games, ["rvlarge", "rvkeeps"], problems)
    apps, away = Path(work, "apps"), Path(work, "away")
    for gid, within in (("rvlarge", 4), ("rvkeeps", 25)):
        said = opened(con, gid, "[wasm] app: ")
        expect(con, "%s: %s" % (gid, said), said and said.endswith(("read it all", "nothing kept")))
        time.sleep(1)
        os.rename(apps, away)
        t0 = time.time()
        gone = con.wait("'%s' is gone: its card was taken out" % gid, 40)
        expect(con, "%s: its card taken out, home after %.1f s" % (gid, time.time() - t0), gone and time.time() - t0 < within)
        expect(con, "%s: no folder made where the card was" % gid, not apps.exists())
        answers(con, gid)
        os.rename(away, apps)
        time.sleep(3.5)         # a look at the card is every two seconds
    said = opened(con, "rvkeeps", "[wasm] app: ")
    expect(con, "rvkeeps: the card in again, %s" % said, said and said.endswith("found what it kept"))
    con.send("wasm stop")
    con.reply()
    return con.close()


def main():
    if len(sys.argv) not in (2, 3):
        sys.stderr.write(__doc__)
        return 2
    program = os.path.abspath(sys.argv[1])
    work = Path(os.path.abspath(sys.argv[2] if len(sys.argv) == 3 else "rv-run"))
    shutil.rmtree(work, ignore_errors=True)
    try:
        games = build(work)
    except pack_rv.PackError as why:
        print("PROBLEM: %s" % why)
        return 1
    problems = []
    for part in (good, bad, changed, pulled):
        try:
            problems = part(program, work / part.__name__, games, problems)
        except (Left, FileNotFoundError) as why:
            problems.append("%s: %s" % (part.__name__, why))
    for p in problems:
        print("PROBLEM:", p)
    print("game.rv: %d problems; logs and pictures in %s" % (len(problems), work))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
