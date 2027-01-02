# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Games from a card that try to keep the console or to bring it down: the
bench for the two limits on one call into a game, its time
(src/wasm/WasmGuard.h) and its depth (src/wasm/WasmDepth.h), both kept inside
the interpreter by tools/wasm3_patch.py.

Each is a few dozen bytes of WebAssembly written out here by hand, because
two of the ways in -- a start function, and an init expression that loops --
are not anything a C compiler emits. No clang needed:

    python3 wasm/stuck/make.py <apps folder>

writes one card folder per game (game.txt, game.wasm, saves/) into the
folder given. Every one must end the same way on every console: a stuck one
is stopped three seconds in, a deep one as it reaches the end of its stack;
the console goes home, says why, and stays up. wasm/stuck/check.py opens each
on the PC build and checks exactly that.

    stuckstart    the start function loops, calling nothing (`br`)
    stuckdata     a data segment's offset is a loop (`br`); wasm3 refuses an
                  init expression with a loop in it when it reads the module
                  ("restricted opcode"), so this one is refused, not stopped
    stuckinit     init() loops, calling nothing (`br_if` with a constant 1)
    stucktable    init() loops through `br_table`
    stuckframe    its fifth frame() loops, calling nothing (`br`)
    stuckcall     its fifth frame() loops calling a function of its own
    stuckline     its fifth frame() draws a line two billion pixels long and a
                  circle of radius 2^30, then loops calling the console
    stuckcopy     init() loops over some five thousand memory.copy of all its
                  memory: few turns, each of them long
    stuckfill     the same with memory.fill
    stuckgrow     the same with memory.grow(-1) and memory.grow(1), which used
                  to give all its memory back and clear it again
    stuckrects    its fifth frame() loops handing the console 4096 rectangles
                  the size of the screen in one call; its init() logs a line
                  break and then what reads as a reply of the console's
    deepcalls     init() calls itself with nothing to hand over, so wasm3's
                  own bound on calls inside calls never counts one
    deepframe     its fifth frame(now) calls itself, handing `now` on, which
                  is the bound wasm3 does count
    deepblocks    init() is 20,000 blocks one inside another: nothing to run,
                  but the compiler goes one call deeper for each
    longline      init() is 1,000 plain instructions one after another. On an
                  ESP32 each keeps 48 bytes until init() returns, so there it
                  is too deep; where wasm3's calls are jumps it is no deeper
                  than any other game, and runs
    borrowed      its memory is imported, not its own: refused, since the
                  console has none to lend
"""

import hashlib
import os
import sys


def leb(n):
    """Unsigned LEB128."""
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
    """Signed LEB128."""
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
VOID = 0x40
BLOCK, LOOP, BR, BR_IF, BR_TABLE, END, CALL, DROP = 0x02, 0x03, 0x0C, 0x0D, 0x0E, 0x0B, 0x10, 0x1A
I32_CONST, I32_ADD, LOCAL_GET, GLOBAL_GET, GLOBAL_SET, IF, RETURN = 0x41, 0x6A, 0x20, 0x23, 0x24, 0x04, 0x0F
I32_LT_S = 0x48
I32_STORE = 0x36


def const(v):
    return bytes([I32_CONST]) + sleb(v)


SPIN_BR = bytes([LOOP, VOID, BR, 0, END])                                # loop br 0 end
SPIN_BR_IF = bytes([LOOP, VOID]) + const(1) + bytes([BR_IF, 0, END])     # loop (i32.const 1) br_if 0 end
SPIN_TABLE = bytes([LOOP, VOID]) + const(0) + bytes([BR_TABLE, 0, 0, END])   # br_table to the loop


def module(funcs, imports=(), start=None, data_offset=None, globals_=(), own_memory=True,
           says=None):
    """funcs: [(type index, body bytes, export name or None)]; types are
    0: () -> (), 1: (i32) -> (), 2: (i32 x5) -> (), 3: (i32 x4) -> (),
    4: (i32 x2) -> (), 5: (i32 x3) -> (). `says`: the memory it says it uses, its __heap_base;
    one that does not say gets all there is."""
    globals_ = list(globals_) + ([const(says)] if says else [])
    types = [b"\x60" + vec([]) + vec([]),
             b"\x60" + vec([bytes([I32])]) + vec([]),
             b"\x60" + vec([bytes([I32])] * 5) + vec([]),
             b"\x60" + vec([bytes([I32])] * 4) + vec([]),
             b"\x60" + vec([bytes([I32])] * 2) + vec([]),
             b"\x60" + vec([bytes([I32])] * 3) + vec([])]
    out = b"\x00asm\x01\x00\x00\x00"
    out += section(1, vec(types))
    wanted = [name(m) + name(f) + b"\x00" + leb(t) for m, f, t in imports]
    if not own_memory:
        wanted.append(name("env") + name("memory") + b"\x02\x01" + leb(1) + leb(1))
    if wanted:
        out += section(2, vec(wanted))
    out += section(3, vec([leb(t) for t, _, _ in funcs]))
    if own_memory:
        out += section(5, vec([b"\x01" + leb(1) + leb(1)]))             # one 64 KB page, no more
    if globals_:
        out += section(6, vec([bytes([I32, 1]) + g + bytes([END]) for g in globals_]))
    exports = [name(e) + b"\x00" + leb(len(imports) + i) for i, (_, _, e) in enumerate(funcs) if e]
    exports.append(name("memory") + b"\x02" + leb(0))
    if says:
        exports.append(name("__heap_base") + b"\x03" + leb(len(globals_) - 1))
    out += section(7, vec(exports))
    if start is not None:
        out += section(8, leb(len(imports) + start))
    bodies = [leb(len(b"\x00" + body + bytes([END]))) + b"\x00" + body + bytes([END]) for _, body, _ in funcs]
    out += section(10, vec(bodies))
    if data_offset is not None:
        out += section(11, vec([leb(0) + data_offset + bytes([END]) + vec([b"\x2a"])]))
    return out


# frame(now): behave for four frames, then do `spin`. Global 0 counts frames.
def frame_after_four(spin):
    count = bytes([GLOBAL_GET, 0]) + const(1) + bytes([I32_ADD, GLOBAL_SET, 0])
    early = bytes([GLOBAL_GET, 0]) + const(5) + bytes([I32_LT_S, IF, VOID, RETURN, END])
    return count + early + spin


NOTHING = b""
DRAW = [("braino", "line", 2), ("braino", "fill_circle", 3)]
LINE = const(0) + const(0) + const(2147483647) + const(0) + const(0xFFFF) + bytes([CALL, 0])
CIRCLE = const(10) + const(10) + const(1 << 30) + const(0x07E0) + bytes([CALL, 1])

# What a game is given of its 64 KB page (MEMORY_MAX in WasmBudget.h).
MEMORY = 48 * 1024


def copy(to, start, size):
    return const(to) + const(start) + const(size) + b"\xfc\x0a\x00\x00"


# As many as fit in the 64 KB a game's file may be. One byte up, so the
# regions overlap and the copy has to go backwards, a byte at a time on a
# board.
COPIES = copy(1, 0, MEMORY - 1) * 5000
FILLS = (const(0) + const(7) + const(MEMORY) + b"\xfc\x0b\x00") * 5000


def grow(pages):
    return const(pages) + bytes([0x40, 0, DROP])


# Memory taken from one page to none and back: cleared again each time while
# wasm3 let the sum wrap (tools/wasm3_patch.py); refused twice since.
GROWS = (grow(-1) + grow(1)) * 5000


def store(at, value):
    return const(at) + const(value) + bytes([I32_STORE, 2, 0])


# Where a game keeps what it hands to the console: never address 0, which
# wasm3 takes for no address at all and traps on.
BASE = 16

# One braino_rect, 0,0 2000x2000, and then all of memory copies of it.
RECT = 12
RECTS = (MEMORY - BASE) // RECT
MANY_RECTS = store(BASE, 0) + store(BASE + 4, 2000 | 2000 << 16) + store(BASE + 8, 0xF81F)
_have = 1
while _have < RECTS:
    _more = min(_have, RECTS - _have)
    MANY_RECTS += copy(BASE + _have * RECT, BASE, _more * RECT)
    _have += _more

# "\nok forged!!", logged: the console must print it as part of one line.
FORGE = b"".join(store(BASE + at, int.from_bytes(b"\nok forged!!"[at:at + 4], "little")) for at in (0, 4, 8))
FORGE += const(BASE) + const(12) + bytes([CALL, 1])

DEEP_BLOCKS = 20000
LONG_LINE = 1000


def nested(blocks):
    return module([(0, bytes([BLOCK, VOID]) * blocks + bytes([END]) * blocks, "init"), (1, NOTHING, "frame")])


def many(functions):
    """Hundreds of functions that do nothing, and all the memory there is:
    more than an ESP32 has to give, in a file of a few KB."""
    return module([(0, NOTHING, "init"), (1, NOTHING, "frame")] + [(0, NOTHING, None)] * functions)


def bodies(functions, empty=0, says=None):
    """As many functions with something in them, and all the memory there is:
    what they come to once made ready is not in the file to be read. The
    `empty` ones take memory that is."""
    return module([(0, NOTHING, "init"), (1, NOTHING, "frame")] + [(0, store(BASE, 1) * 24, None)] * functions
                  + [(0, NOTHING, None)] * empty, says=says)


def with_table(functions):
    """Forty functions or so in a table that two lists fill, the second longer
    than the first, and a dozen globals: every list wasm3 has to make longer."""
    data = module([(0, NOTHING, "init"), (1, NOTHING, "frame")] + [(0, store(BASE, 1), None)] * functions,
                  globals_=[const(i) for i in range(12)])

    def before(number, new):
        i = 8
        while data[i] != number:
            size = shift = 0
            i += 1
            while True:
                size |= (data[i] & 127) << shift
                shift += 7
                i += 1
                if data[i - 1] < 128:
                    break
            i += size
        return data[:i] + new + data[i:]

    def some(first, count):
        return leb(0) + const(first) + bytes([END]) + vec([leb(2 + first + n) for n in range(count)])
    quarter = functions // 4
    data = before(5, section(4, vec([b"\x70\x00" + leb(functions)])))
    return before(10, section(9, vec([some(0, quarter), some(quarter, functions - quarter)])))


def long_line(steps, empty=0, says=None):
    """One function of `steps` instructions, each keeping its place: the plain
    case tools/wasm_depth.py has to be right about."""
    return module([(0, store(BASE, 1) * steps, "init"), (1, NOTHING, "frame")] + [(0, NOTHING, None)] * empty,
                  says=says)


GAMES = {
    "stuckstart": ("Stuck at start", module([(0, NOTHING, "init"), (1, NOTHING, "frame"), (0, SPIN_BR, None)],
                                            start=2)),
    "stuckdata": ("Stuck in data", module([(0, NOTHING, "init"), (1, NOTHING, "frame")],
                                          data_offset=SPIN_BR + const(0))),
    "stuckinit": ("Stuck in init", module([(0, SPIN_BR_IF, "init"), (1, NOTHING, "frame")])),
    "stucktable": ("Stuck in a table", module([(0, SPIN_TABLE, "init"), (1, NOTHING, "frame")])),
    "stuckframe": ("Stuck in a frame", module([(0, NOTHING, "init"),
                                               (1, frame_after_four(SPIN_BR), "frame")],
                                              globals_=[const(0)])),
    "stuckcall": ("Stuck calling", module([(0, NOTHING, "init"),
                                           (1, frame_after_four(bytes([LOOP, VOID, CALL, 2, BR, 0, END])), "frame"),
                                           (0, NOTHING, None)],
                                          globals_=[const(0)])),
    "stuckline": ("Stuck drawing", module([(0, NOTHING, "init"),
                                           (1, frame_after_four(bytes([LOOP, VOID]) + LINE + CIRCLE
                                                                + bytes([BR, 0, END])), "frame")],
                                          imports=DRAW, globals_=[const(0)])),
    "stuckcopy": ("Stuck copying", module([(0, bytes([LOOP, VOID]) + COPIES + bytes([BR, 0, END]), "init"),
                                           (1, NOTHING, "frame")])),
    "stuckfill": ("Stuck filling", module([(0, bytes([LOOP, VOID]) + FILLS + bytes([BR, 0, END]), "init"),
                                           (1, NOTHING, "frame")])),
    "stuckgrow": ("Stuck growing", module([(0, bytes([LOOP, VOID]) + GROWS + bytes([BR, 0, END]), "init"),
                                           (1, NOTHING, "frame")])),
    "stuckrects": ("Stuck painting", module([(0, FORGE, "init"),
                                             (1, frame_after_four(MANY_RECTS + bytes([LOOP, VOID]) + const(BASE)
                                                                  + const(RECTS) + bytes([CALL, 0, BR, 0, END])),
                                              "frame")],
                                            imports=[("braino", "fill_rects", 4), ("braino", "log", 4)],
                                            globals_=[const(0)])),
    "deepcalls": ("Deep in calls", module([(0, bytes([CALL, 0]), "init"), (1, NOTHING, "frame")])),
    "deepframe": ("Deep in a frame", module([(0, NOTHING, "init"),
                                             (1, frame_after_four(bytes([LOCAL_GET, 0, CALL, 1])), "frame")],
                                            globals_=[const(0)])),
    "deepblocks": ("Deep in blocks", nested(DEEP_BLOCKS)),
    "longline": ("One long line", long_line(LONG_LINE)),
    "borrowed": ("Borrowed memory", module([(0, store(BASE, 1), "init"), (1, NOTHING, "frame")], own_memory=False)),
}

# Refused as the module is read, which is as safe as being stopped.
REFUSED = {"stuckdata", "borrowed"}

# Ended for going too deep, not for taking too long.
DEEP = {"deepcalls", "deepframe", "deepblocks"}

# Too deep on an ESP32, and nothing out of the ordinary anywhere else.
DEEP_ON_A_BOARD = {"longline"}


def write(apps, ids=None):
    """The games as a card holds them; `ids` picks some, else all of them."""
    ids = sorted(GAMES) if ids is None else ids
    for gid in ids:
        title, wasm = GAMES[gid]
        d = os.path.join(apps, gid)
        os.makedirs(os.path.join(d, "saves"), exist_ok=True)
        with open(os.path.join(d, "game.wasm"), "wb") as f:
            f.write(wasm)
        with open(os.path.join(d, "game.txt"), "w", encoding="utf-8", newline="\n") as f:
            f.write("format = 1\napi = 1\nid = %s\ntitle = %s\nsubtitle = It tries to keep the console.\n"
                    "blurb = A bench for the limit on one call.\nsha256 = %s\n"
                    % (gid, title, hashlib.sha256(wasm).hexdigest()))
    return ids


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.stderr.write("usage: python3 wasm/stuck/make.py <apps folder>\n")
        sys.exit(2)
    for gid in write(sys.argv[1]):
        print(gid)
