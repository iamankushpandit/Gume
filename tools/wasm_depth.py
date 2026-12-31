# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How deep a game from a card goes, worked out from its .wasm.

    python tools/wasm_depth.py <game.wasm> [...]

On an ESP32 the interpreter (wasm3) goes from one instruction to the next by
calling it, and every one of them keeps FRAME bytes of stack, some a little
more, until the game's function returns. So a game's depth is the longest way through its
functions, each call adding the longest way through what it calls, and it is
known before the game is ever run. A console ends a game that reaches the end
of its stack (src/wasm/WasmDepth.h, tools/wasm3_patch.py); this says so while
it is still a line to change, to whoever packs the game
(tools/pack_card_games.py) or makes one (tools/game_maker/card.py).

How it counts. One pass over each function, keeping how much stack wasm3's
instructions have taken on the longest way to this place. A jump forward
carries that sum to the end of the block it leaves; a jump back to a loop's
start ends the way, because wasm3 returns there and the stack comes back. The
work of a loop therefore costs nothing, and its length does. What an
instruction becomes in wasm3 is counted a little high: a value read or
a constant is part of the instruction that uses it, a call copies each of its
arguments first.

A game whose functions call themselves, directly or round about, has no
depth: it is refused. A call through a table is counted as the deepest
function of that shape in the table.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def _const(name):
    text = (ROOT / "src" / "wasm" / "WasmDepth.h").read_text(encoding="utf-8")
    m = re.search(r"constexpr uint32_t %s = (\d+)(?: \* (\d+))?;" % name, text)
    if not m:
        raise ValueError("src/wasm/WasmDepth.h does not say %s" % name)
    return int(m.group(1)) * int(m.group(2) or 1)


FRAME = _const("FRAME")
GAME_DEPTH = _const("GAME_DEPTH")
KEEP_BACK = _const("KEEP_BACK")
HOST_ROOM = _const("HOST_ROOM")

# What is on the stack before a game's first instruction: the task that runs
# it and wasm3's way in (m3_Call). And what a call inside the game costs
# beside its instructions: op_Call, op_Entry and the function between them.
WAY_IN = 512
CALL = 3

# wasm3 puts a function's code in pages of 1 KB, with a jump from each to the
# next: one more instruction in about every eighty.
PAGE_OPS = 80

# The instructions that keep more than FRAME, as the ESP32's compiler makes
# them: `xtensa-esp32-elf-objdump -d` of wasm3's m3_compile.c.o, where a
# handler op_... begins with `entry a1, <bytes>`. The others are at 48 or
# under. Reading or writing more than one byte of memory is the one that
# matters, because a game does it all the time. Some forms of these are at 48
# too; which form wasm3 takes is not known here, so the dearest is counted.
WIDER = 64
WIDEST = 80
MEMORY_BYTE = (0x2C, 0x2D, 0x30, 0x31, 0x3A, 0x3C)      # one byte: at FRAME like the rest
F32_STORE = 0x38
WIDE_NUMBERS = frozenset((0x89, 0x8A,                   # i64.rotl, i64.rotr
                          0xA4, 0xA5,                   # f64.min, f64.max
                          0xA8, 0xA9, 0xAA, 0xAB, 0xAE, 0xAF, 0xB0, 0xB1))   # a whole number from a float
WIDE_FC = frozenset((0, 1, 2, 3, 4, 5, 6, 7, 10, 11))   # the same, saturating; memory.copy, memory.fill


class Recursive(Exception):
    pass


class Unreadable(Exception):
    """Good WebAssembly that wasm3 does not read."""


class _Reader:
    def __init__(self, data, at, end):
        self.d, self.at, self.end = data, at, end

    def byte(self):
        b = self.d[self.at]
        self.at += 1
        return b

    def leb(self):
        out = shift = 0
        while True:
            b = self.byte()
            out |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                return out
            if shift > 70:              # 64 bits take ten bytes at the most
                raise ValueError("a number that never ends")

    def skip(self, n):
        self.at += n


def _limits(r):
    flags = r.byte()
    r.leb()
    if flags & 1:
        r.leb()


def _init_expr(r):
    """An offset or a global's first value: past it, with the constant if it
    is one."""
    value = None
    while True:
        op = r.byte()
        if op == 0x0B:
            return value
        if op in (0x41, 0x42, 0x23):
            value = r.leb()
        elif op == 0x43:
            r.skip(4)
        elif op == 0x44:
            r.skip(8)


class Game:
    """The parts of a .wasm its depth depends on."""

    def __init__(self, data):
        self.types, self.imports, self.funcs = [], [], []
        self.exports, self.bodies, self.names = {}, [], {}
        self.start, self.table = None, []
        self.by_shape, self.deepest = None, {}      # both filled as they are first asked for
        if data[:8] != b"\0asm\x01\0\0\0":
            raise ValueError("not a WebAssembly file")
        at = 8
        while at < len(data):
            sid = data[at]
            r = _Reader(data, at + 1, len(data))
            size = r.leb()
            at = r.at + size
            self._section(sid, r, at)
        for name, index in self.exports.items():
            self.names.setdefault(index, name)

    def _section(self, sid, r, end):
        if sid == 1:
            for _ in range(r.leb()):
                r.byte()
                args = r.leb()
                r.skip(args)
                rets = r.leb()
                r.skip(rets)
                self.types.append((args, rets))
        elif sid == 2:
            for _ in range(r.leb()):
                r.skip(r.leb())
                n = r.leb()
                name = r.d[r.at:r.at + n].decode("utf-8", "replace")
                r.skip(n)
                kind = r.byte()
                if kind == 0:
                    self.imports.append((name, r.leb()))
                elif kind == 1:
                    r.byte()
                    _limits(r)
                elif kind == 2:
                    _limits(r)
                else:
                    r.skip(2)
        elif sid == 3:
            self.funcs = [r.leb() for _ in range(r.leb())]
        elif sid == 7:
            for _ in range(r.leb()):
                n = r.leb()
                name = r.d[r.at:r.at + n].decode("utf-8", "replace")
                r.skip(n)
                kind = r.byte()
                index = r.leb()
                if kind == 0:
                    self.exports[name] = index
        elif sid == 8:
            self.start = r.leb()
        elif sid == 9:
            for _ in range(r.leb()):
                if r.leb() != 0:
                    break          # only the plain form of table is made by clang here
                _init_expr(r)
                self.table += [r.leb() for _ in range(r.leb())]
        elif sid == 10:
            for _ in range(r.leb()):
                n = r.leb()
                self.bodies.append((r.d, r.at, r.at + n))
                r.skip(n)

    def in_table(self, kind):
        """The functions of that shape a call through the table may reach."""
        if self.by_shape is None:
            self.by_shape = {}
            for index in set(self.table):
                if index >= len(self.imports):
                    self.by_shape.setdefault(self.types[self.type_of(index)], []).append(index)
        return self.by_shape.get(self.types[kind], ())

    def type_of(self, index):
        if index < len(self.imports):
            return self.imports[index][1]
        return self.funcs[index - len(self.imports)]

    def name_of(self, index):
        return self.names.get(index, "function %d" % index)


def _walk(game, index, depth_of):
    """(the most stack taken at once in this function, in bytes, and the calls
    on that way) -- depth_of(callee) is the same for a function it calls."""
    data, at, end = game.bodies[index - len(game.imports)]
    r = _Reader(data, at, end)
    for _ in range(r.leb()):
        r.leb()
        r.byte()
    now = 0             # None where nothing gets to
    peak, via = 0, ()
    labels = [[False, None, 0]]     # [a loop?, the longest way to its end, where an if's else starts]

    def goes_to(n):
        label = labels[-1 - n] if n < len(labels) else labels[0]
        if now is not None and not label[0]:
            label[1] = now if label[1] is None else max(label[1], now)

    def ops(n, each=FRAME):
        nonlocal now, peak, via
        if now is not None:
            now += n * each
            if now > peak:
                peak, via = now, ()

    def calls(callee_bytes, callee_via, nargs, each=FRAME):
        nonlocal peak, via
        ops(nargs)
        ops(1, each)
        if now is not None and now + callee_bytes > peak:
            peak, via = now + callee_bytes, callee_via

    while r.at < end:
        op = r.byte()
        if op in (0x02, 0x03, 0x04):                    # block, loop, if
            if data[r.at] in (0x40, 0x7F, 0x7E, 0x7D, 0x7C):
                r.byte()
            else:
                r.leb()
            if op != 0x02:
                ops(1)
            labels.append([op == 0x03, None, now if op == 0x04 else None])
        elif op == 0x05:                                # else: the other way from the if
            ops(1)
            label = labels[-1]
            if now is not None:
                label[1] = now if label[1] is None else max(label[1], now)
            now, label[2] = label[2], None
        elif op == 0x0B:                                # end
            label = labels.pop()
            ways = [w for w in (now, label[1], label[2]) if w is not None]
            now = max(ways) if ways else None
        elif op == 0x0C:                                # br
            ops(1)
            goes_to(r.leb())
            now = None
        elif op == 0x0D:                                # br_if
            ops(1)
            goes_to(r.leb())
        elif op == 0x0E:                                # br_table
            ops(2)
            for _ in range(r.leb() + 1):
                goes_to(r.leb())
            now = None
        elif op == 0x0F:                                # return
            ops(1)
            now = None
        elif op == 0x00:
            ops(1)
            now = None
        elif op == 0x10:                                # call
            callee = r.leb()
            nargs = game.types[game.type_of(callee)][0]
            if now is None:
                continue
            if callee < len(game.imports):
                calls(FRAME, (), nargs)
            else:
                deep, way = depth_of(callee)
                calls(CALL * FRAME + deep, (callee,) + way, nargs)
        elif op == 0x11:                                # call_indirect
            kind = r.leb()
            if r.byte() > 1:        # wasm3 takes a table's number in one byte
                raise Unreadable("call_indirect")
            best = (0, ())
            if now is not None:
                shape = game.types[kind]
                if shape not in game.deepest:           # worked out once, however many calls there are
                    for callee in game.in_table(kind):
                        deep, way = depth_of(callee)
                        best = max(best, (CALL * FRAME + deep, (callee,) + way))
                    game.deepest[shape] = best
                best = game.deepest[shape]
            calls(best[0], best[1], game.types[kind][0] + 1, WIDER)
        elif op in (0x01, 0x1A):                        # nop, drop
            pass
        elif op == 0x20:                                # local.get
            r.leb()
        elif op in (0x21, 0x22, 0x23, 0x24):            # local.set, local.tee, global.get, global.set
            r.leb()
            ops(1)
        elif 0x28 <= op <= 0x3E:                        # load, store
            r.leb()
            r.leb()
            ops(1, FRAME if op in MEMORY_BYTE else WIDEST if op == F32_STORE else WIDER)
        elif op in (0x3F, 0x40):
            r.byte()
            ops(1)
        elif op in (0x41, 0x42):
            r.leb()
        elif op == 0x43:
            r.skip(4)
        elif op == 0x44:
            r.skip(8)
        elif op == 0xFC:
            sub = r.leb()
            for _ in range({8: 2, 9: 1, 10: 2, 11: 1}.get(sub, 0)):
                r.leb()
            ops(1, WIDER if sub in WIDE_FC else FRAME)
        elif op == 0x1B or 0x45 <= op <= 0xC4:          # select, everything on numbers
            ops(1, WIDER if op in WIDE_NUMBERS else FRAME)
        else:
            raise ValueError("an instruction this does not know: 0x%02x" % op)
    return peak, via


def measure(data):
    """{"bytes", "entry", "way"}: the stack the game wants on an ESP32, the
    function the console calls that wants it, and the calls it makes on the
    way there, by name where the file has one. Raises Recursive."""
    game = Game(data)
    done, open_ = {}, []

    def depth_of(index):
        if index in done:
            return done[index]
        if index in open_:
            raise Recursive(" calls ".join(game.name_of(i) for i in open_[open_.index(index):] + [index]))
        open_.append(index)
        got = _walk(game, index, depth_of)
        open_.pop()
        done[index] = got
        return got

    entries = [i for n, i in game.exports.items() if i >= len(game.imports)]
    if game.start is not None:
        entries.append(game.start)
    best = {"bytes": WAY_IN, "entry": "", "way": []}
    limit = sys.getrecursionlimit()
    sys.setrecursionlimit(max(limit, 20000))
    try:
        for index in entries:
            deep, way = depth_of(index)
            deep += CALL * FRAME
            size = WAY_IN + deep + deep // PAGE_OPS
            if size > best["bytes"]:
                best = {"bytes": size, "entry": game.name_of(index), "way": [game.name_of(i) for i in way]}
    finally:
        sys.setrecursionlimit(limit)
    return best


def problem(data):
    """What is wrong with the game's depth, as a sentence that says what to
    change, or None."""
    try:
        got = measure(data)
    except Recursive as why:
        return ("A function of the game calls itself (%s). The console's stack is too small for that: "
                "use a loop." % why)
    except Unreadable:
        return ("No console can read this file: its compiler wrote a call through a pointer to a function "
                "in a newer way. Compile it with -mcpu=mvp -msign-ext -mmutable-globals.")
    if got["bytes"] <= GAME_DEPTH:
        return None
    return ("The game goes too deep: %s() needs %d bytes of the console's stack and a game may use %d. "
            "Every instruction on the way through a function keeps its place until the function returns, "
            "so split %s() into several short functions called one after another, and do not put a call "
            "at the end of a long function."
            % (got["entry"], got["bytes"], GAME_DEPTH, got["entry"]))


def main():
    if len(sys.argv) < 2:
        sys.stderr.write(__doc__)
        return 2
    bad = 0
    for path in sys.argv[1:]:
        data = Path(path).read_bytes()
        said = problem(data)
        if said:
            bad = 1
        try:
            got = measure(data)
            print("%s: %d of %d bytes of stack, in %s%s" % (path, got["bytes"], GAME_DEPTH, got["entry"] or "nothing",
                                                            "".join(" > " + w for w in got["way"])))
        except (Recursive, Unreadable):
            pass
        if said:
            print("  " + said)
    return bad


if __name__ == "__main__":
    sys.exit(main())
