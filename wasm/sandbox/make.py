# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Games from a card that try to reach past their own area and their own
folder: the bench for the sandbox's three edges (src/wasm/WasmClip.h,
src/wasm/WasmLog.h, src/wasm/CardBench.h).

Each is a few hundred bytes of WebAssembly written out here by hand, so no
clang is needed:

    python3 wasm/sandbox/make.py <apps folder>

    sbxdraw   every frame, asks every drawing call for something whose numbers
              overflow 32 bits when added -- a button whose width is 2^31-1,
              a blit at x = 2^31-9, a line two billion pixels long, a circle
              of radius 2^30 -- all in one colour (PAINT), and draws one small
              square in another (ALIVE) to show it is running. Nothing in
              PAINT may appear anywhere on the screen. Its init() keeps a
              score and a slot, which must land in its folder's saves/.
    sbxlog    every frame, logs a line: the console may hear it four times a
              second, and a product writes no file for it.
    sbxbare   a bare sbxbare.wasm beside the folders, no listing: a product
              neither lists it nor runs it. On a bench it runs, and its
              init() keeps a score, which must not reach the console's NVS.

A keeper (keeper()) is a well-behaved game for the question of who may open
one: every frame it keeps the time in its own folder's saves/, so the folder
whose file is changing is the game that is running, whatever the console
says. twin_of() finds an id a player's games list cannot tell from another's
(they share the key it is kept by, src/hal/GameVisibility.h).

wasm/sandbox/check.py runs them on the PC build.
"""

import ctypes
import hashlib
import os
import shutil
import sys
import tempfile


def leb(n):
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        if n:
            out.append(b | 0x80)
        else:
            out.append(b)
            return bytes(out)


def sleb(n):
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        done = (n == 0 and not b & 0x40) or (n == -1 and b & 0x40)
        out.append(b if done else b | 0x80)
        if done:
            return bytes(out)


def vec(items):
    return leb(len(items)) + b"".join(items)


def name(s):
    return leb(len(s)) + s.encode()


def section(sid, body):
    return bytes([sid]) + leb(len(body)) + body


I32 = 0x7F
CALL, DROP, END, I32_CONST, LOCAL_GET, I32_STORE = 0x10, 0x1A, 0x0B, 0x41, 0x20, 0x36
I32_LOAD = 0x28
BIG = 2147483647
SMALL = -2147483648

# One colour for everything that must not be seen, the same in either byte
# order (blit and sprite pixels are byte-swapped on the way to the panel).
PAINT = 0xF8F8
ALIVE = 0x07E0   # green

PIXELS_AT = 0     # 16 x 16 pixels of PAINT
TEXT_AT = 512     # 64 bytes of text
KEPT_AT = 1024    # a keeper's four bytes


def const(v):
    return bytes([I32_CONST]) + sleb(v)


def ftype(params, results):
    return b"\x60" + vec([bytes([I32])] * params) + vec([bytes([I32])] * results)


def module(imports, init, frame, leave=None):
    """imports: [(field, params, results)] from module "braino"; init and
    frame are bodies, and leave, if it has one; frame takes the time. Calls name an import by its
    index in the list."""
    types = [ftype(0, 0), ftype(1, 0)] + [ftype(p, r) for _, p, r in imports]
    out = b"\x00asm\x01\x00\x00\x00"
    out += section(1, vec(types))
    out += section(2, vec([name("braino") + name(f) + b"\x00" + leb(2 + i)
                           for i, (f, _, _) in enumerate(imports)]))
    bodies = [init, frame] + ([] if leave is None else [leave])
    out += section(3, vec([leb(0), leb(1), leb(0)][:len(bodies)]))
    out += section(5, vec([b"\x01" + leb(1) + leb(1)]))
    n = len(imports)
    out += section(7, vec([name("init") + b"\x00" + leb(n), name("frame") + b"\x00" + leb(n + 1),
                           name("memory") + b"\x02" + leb(0)]
                          + ([] if leave is None else [name("leave") + b"\x00" + leb(n + 2)])))
    bodies = [leb(len(b"\x00" + body + bytes([END]))) + b"\x00" + body + bytes([END])
              for body in bodies]
    out += section(10, vec(bodies))
    pixels = bytes([PAINT & 0xFF, PAINT >> 8]) * 256
    text = b"x" * 64
    out += section(11, vec([leb(0) + const(PIXELS_AT) + bytes([END]) + vec([bytes([b]) for b in pixels]),
                            leb(0) + const(TEXT_AT) + bytes([END]) + vec([bytes([b]) for b in text])]))
    return out


def call(index, *args):
    return b"".join(const(a) for a in args) + bytes([CALL]) + leb(index)


DRAW_IMPORTS = [("fill_rect", 5, 0), ("button", 6, 0), ("blit", 5, 0), ("sprite", 6, 0),
                ("text", 7, 0), ("line", 5, 0), ("fill_circle", 4, 0),
                ("score_best", 2, 1), ("store_save", 3, 0)]
FILL, BUTTON, BLIT, SPRITE, TEXT, LINE, CIRCLE, SCORE, STORE = range(9)

KEEP = call(SCORE, 7, 0) + bytes([DROP]) + call(STORE, 0, TEXT_AT, 16)

OVERFLOWS = b"".join([
    call(FILL, 100, 10, BIG, 20, PAINT),
    call(FILL, BIG, BIG, 10, 10, PAINT),
    call(FILL, SMALL, SMALL, BIG, BIG, PAINT),
    call(BUTTON, 100, 10, BIG, 20, PAINT, PAINT),       # x + w wraps below zero
    call(BUTTON, 10, 100, 20, BIG, PAINT, PAINT),
    call(BUTTON, 10, 10, BIG - 5, BIG - 5, PAINT, PAINT),
    call(BLIT, BIG - 8, 5, 16, 16, PIXELS_AT),
    call(BLIT, SMALL, SMALL, 16, 16, PIXELS_AT),
    call(BLIT, 5, 40000, 16, 16, PIXELS_AT),
    call(BLIT, -40000, 5, 16, 16, PIXELS_AT),
    call(SPRITE, BIG - 8, 5, 16, 16, PIXELS_AT, 0),
    call(SPRITE, 5, SMALL + 3, 16, 16, PIXELS_AT, 0),
    call(TEXT, BIG - 4, 5, TEXT_AT, 5, 2, PAINT, PAINT),
    call(TEXT, 5, SMALL, TEXT_AT, 5, 2, PAINT, PAINT),
    call(LINE, 0, 0, BIG, 0, PAINT),
    call(LINE, SMALL, 5, BIG, 5, PAINT),
    call(CIRCLE, 10, 10, 1 << 30, PAINT),
    call(CIRCLE, BIG, BIG, 100, PAINT),
    call(FILL, 0, 0, 12, 12, ALIVE),
])

LOG_IMPORTS = [("log", 2, 0)]
LOG_EVERY_FRAME = call(0, TEXT_AT, 60)

GAMES = {
    "sbxdraw": ("Out of bounds", module(DRAW_IMPORTS, KEEP, OVERFLOWS)),
    "sbxlog": ("Chatterbox", module(LOG_IMPORTS, b"", LOG_EVERY_FRAME)),
}
BARE = {
    "sbxbare": module(DRAW_IMPORTS, KEEP, call(FILL, 0, 0, 12, 12, ALIVE)),
}


def keeper(mark):
    """A game that keeps the time it was last drawn, four bytes in slot 1,
    every frame. `mark` goes into a section of the file nothing runs, so each
    keeper's file has a checksum of its own, as two games' files do -- and a
    keeper written again under another mark is a changed file."""
    kept_now = const(KEPT_AT) + bytes([LOCAL_GET, 0, I32_STORE, 2, 0])
    wasm = module(DRAW_IMPORTS, b"", kept_now + call(STORE, 1, KEPT_AT, 4) + call(FILL, 0, 0, 12, 12, ALIVE))
    return wasm + section(0, name("sandbox") + mark.encode())


DATA_AT = 8192    # what file_read() is asked to fill, past everything above
READS = [(1, 0, 16), (1, 5000, 16), (2, 0, 4096),   # what there is, across a file and a whole piece
         (1, 5990, 16), (1, 6000, 16), (1, BIG, 16),   # its last ten bytes, its end, far past it
         (0, 0, 16), (3, 0, 16), (-1, 0, 16), (1, -1, 16), (1, 0, 0), (1, 0, 4097)]   # no such thing


def into(i):
    """Where read i goes: a place of its own, or it would see another's."""
    n = READS[i][2]
    return DATA_AT + 512 + 64 * i if n <= 16 else DATA_AT + 2048 + 8192 * (n > 4096)


def data_file(n, size):
    return bytes((i * 7 + n) & 0xFF for i in range(size))


def reader(files):
    """A game that makes each of READS as it starts, and keeps what each
    answered (slot 2, four bytes a read) and the first 16 bytes each brought,
    or left alone (slot 3). `files`: its data files' contents, named in it as
    tools/game_maker/card.py names them, so the approval covers them."""
    imports = DRAW_IMPORTS + [("file_read", 4, 1)]
    init = b""
    for i, (file, at, n) in enumerate(READS):
        init += const(DATA_AT + 4 * i) + call(len(DRAW_IMPORTS), file, at, into(i), n)
        init += bytes([I32_STORE, 2, 0])
        for word in range(4):
            init += const(DATA_AT + 128 + 16 * i + 4 * word) + const(into(i) + 4 * word)
            init += bytes([I32_LOAD, 2, 0, I32_STORE, 2, 0])
    init += call(STORE, 2, DATA_AT, 4 * len(READS)) + call(STORE, 3, DATA_AT + 128, 16 * len(READS))
    wasm = module(imports, init, call(FILL, 0, 0, 12, 12, ALIVE))
    return wasm + section(0, name("braino.files") + b"".join(hashlib.sha256(f).digest() for f in files))


TOLD = b"read from the card in a piece"
TOLD_AT = 4090    # across the 4 KB the board's file system deals in


def told_file():
    return b"." * TOLD_AT + TOLD + b"."


def teller(data):
    """A game that logs a piece of its data1.bin as it starts: for a bench
    with no folders and no saves (wasm/stuck/on_chip.py)."""
    wasm = module([("file_read", 4, 1), ("log", 2, 0)],
                  call(0, 1, TOLD_AT, DATA_AT, len(TOLD)) + bytes([DROP]) + call(1, DATA_AT, len(TOLD)), b"")
    return wasm + section(0, name("braino.files") + hashlib.sha256(data).digest())


def put(apps, gid, files):
    """A game's folder with these files ({name: bytes}) and what it had in
    saves/, put in place in one step: a console that looks at the card finds
    the game as it was or the new one whole, as on a card taken out and
    changed elsewhere. Linux alone has the call for it."""
    d = os.path.join(apps, gid)
    new = tempfile.mkdtemp(prefix="new-", dir=os.path.dirname(os.path.abspath(apps)))
    os.chmod(new, 0o755)
    for name, data in files.items():
        with open(os.path.join(new, name), "wb") as f:
            f.write(data)
    if os.path.isdir(os.path.join(d, "saves")):
        shutil.copytree(os.path.join(d, "saves"), os.path.join(new, "saves"))
    else:
        os.makedirs(os.path.join(new, "saves"))
    if not os.path.isdir(d):
        os.makedirs(apps, exist_ok=True)
        os.rename(new, d)
        return
    here, exchange = -100, 2    # AT_FDCWD, RENAME_EXCHANGE
    libc = ctypes.CDLL(None, use_errno=True)
    if libc.renameat2(here, os.fsencode(new), here, os.fsencode(d), exchange) != 0:
        raise OSError(ctypes.get_errno(), "the folder could not be put in place", d)
    shutil.rmtree(new)


def game(apps, gid, title, wasm, needs=None, sha256=None):
    """A game's folder as a card holds it. `sha256` is what its listing says
    of its file: the truth, unless another is given."""
    listing = ("format = 1\napi = 1\nid = %s\ntitle = %s\nsubtitle = It tries to get out.\n"
               "blurb = A bench for the sandbox's edges.\n" % (gid, title))
    if needs:
        listing += "needs = %s\n" % needs
    listing += "sha256 = %s\n" % (sha256 or hashlib.sha256(wasm).hexdigest())
    put(apps, gid, {"game.wasm": wasm, "game.txt": listing.encode()})


# src/hal/GameVisibility.h: ID_BITS and keyOf(), the 14-bit FNV-1a fold of a
# game's id that a player's games list and an approval hold it by.
ID_MASK = (1 << 14) - 1


def visibility_key(gid):
    h = 2166136261
    for c in gid.encode():
        h ^= c
        h = (h * 16777619) & 0xFFFFFFFF
    return ((h >> 16) ^ (h & 0xFFFF)) & ID_MASK or 1


def twin_of(gid):
    """An id of a game's own that has the same key as `gid`: what somebody
    who has read the source could name a folder."""
    n = 0
    while True:
        other = "twin%d" % n
        if other != gid and visibility_key(other) == visibility_key(gid):
            return other
        n += 1


def write(apps):
    os.makedirs(apps, exist_ok=True)
    for gid, (title, wasm) in GAMES.items():
        game(apps, gid, title, wasm)
    for gid, wasm in BARE.items():
        with open(os.path.join(apps, gid + ".wasm"), "wb") as f:
            f.write(wasm)
    return sorted(GAMES), sorted(BARE)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.stderr.write("usage: python3 wasm/sandbox/make.py <apps folder>\n")
        sys.exit(2)
    games, bare = write(sys.argv[1])
    print("folders:", " ".join(games), " bare:", " ".join(bare))
