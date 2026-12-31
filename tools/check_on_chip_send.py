# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hold wasm/stuck/on_chip.py to sending a game whole, whatever the serial
port loses on the way.

QEMU's serial port once kept the newline of one `wasm-put` in 297, and the
run failed for it with nothing wrong in the firmware. on_chip.py now sends an
empty line, and then the piece again. That is only right if a piece said twice
cannot leave another file than the one meant, and if a port that really loses
things still fails the run, so both are tried here.

No emulator is started. `Console` below stands in for env:qemu_cards: a line
reader and a file that takes a piece only where it ends, as
WasmFiles::writeChunk() does. Its replies are put together from the
firmware's own printf lines, never typed here.

    python tools/check_on_chip_send.py
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "wasm", "stuck"))
import on_chip   # noqa: E402  (path set just above)

SOURCE = "src/engine/AppRuntimeWasm.cpp"
DATA = bytes(range(256)) * 5 + b"the end"      # room for more lost pieces than a run may have


def printed(begins):
    """The firmware's one printf in SOURCE that begins so, for Python's %."""
    with open(os.path.join(ROOT, SOURCE), encoding="utf-8") as handle:
        found = re.findall(r'printf\("((?=%s)(?:[^"\\]|\\.)*)"' % re.escape(begins), handle.read())
    if len(found) != 1:
        sys.exit("check_on_chip_send: %s has %d printf lines that begin %r, not one"
                 % (SOURCE, len(found), begins))
    return found[0].replace('\\"', '"').replace("\\n", "").replace("%lu", "%d")


TOOK = printed("ok put=")
REFUSED = printed("err put could not write at")


class Clock:
    """on_chip.py's time, which moves only when it waits for a line."""

    def __init__(self):
        self.now = 0.0

    def time(self):
        return self.now


class Console:
    """`goes_wrong` is what the port does to the pieces sent, by their number
    from 0, resent ones counted: "newline", "line", "reply", "late" (the
    console is busy, and answers it with the next one), or a function that
    damages the text."""

    judge = None

    def __init__(self, goes_wrong, clock):
        self.goes_wrong, self.clock = goes_wrong, clock
        self.held, self.replies, self.sent, self.busy_with = "", [], 0, []
        self.file, self.presses = b"", 0

    def type(self, text):
        wrong = None
        if text.startswith("wasm-put"):
            wrong = self.goes_wrong.get(self.sent)
            self.sent += 1
        if callable(wrong):
            text = wrong(text)
        if wrong == "line":
            return
        if wrong == "late":
            self.busy_with.append(text)
            return
        if text:
            self.replies += [self.run(line) for line in self.busy_with]
            self.busy_with = []
        self.held += text
        if wrong == "newline":
            return
        line, self.held = self.held, ""
        said = self.run(line) if line else None
        if said and wrong != "reply":
            self.replies.append(said)

    def run(self, line):
        words = line.split()
        if words[0] == "unlock":
            return "ok unlocked=\"1\""
        if words == ["wasm", "none"]:
            self.presses += 1
            return "err failed none did not start: read: no such app, or larger than 64 KB"
        name, at, piece = words[1], int(words[2]), words[3]
        if len(piece) % 2:
            return "err put offset in decimal, then 2 to 128 hex digits"
        piece = bytes.fromhex(piece)
        if at == 0:
            self.file = b""
        if at != len(self.file):
            return REFUSED % at
        self.file += piece
        return TOOK % (name, at + len(piece))

    def next_line(self, until):
        if self.replies:
            self.clock.now += 0.1
            return self.replies.pop(0)
        self.clock.now = until
        return ""


class Opened:
    """The console as on_chip.fifty() sees it: a game that opens and closes,
    and `lost` bytes gone each time, off what is free or off its largest
    piece."""

    def __init__(self, lost=0, smaller=0):
        self.lost, self.smaller, self.times, self.seen = lost, smaller, 0, []

    def say(self, line):
        if line == "wasm stop":
            self.times += 1
            self.seen.append("[wasm] heap after unload: free=%d min=9 largest=%d stack_left=9"
                             % (120000 - self.times * self.lost, 60000 - self.times * self.smaller))
        return "ok running=\"keeper\"" if line.startswith("wasm keeper") else "ok"


def memory_of(data):
    """The __heap_base of one of make.py's games: its last global."""
    at = 8
    while data[at] != 6:
        size, at = leb(data, at + 1)
        at += size
    size, at = leb(data, at + 1)
    last = data[at:at + size].rindex(b"\x7f\x01\x41") + 3
    return leb(data, at + last)[0]


def leb(data, at):
    value = shift = 0
    while True:
        value |= (data[at] & 127) << shift
        shift += 7
        at += 1
        if data[at - 1] < 128:
            return value, at


def main():
    wrong = []
    on_chip.emu.say = lambda message: None
    pieces = -(-len(DATA) // on_chip.CHUNK)

    def sent(goes_wrong):
        clock = on_chip.time = Clock()
        console, lost = Console(goes_wrong, clock), []
        try:
            on_chip.send(console, "game", DATA, lost)
        except on_chip.emu.Failed as why:
            return console, lost, str(why)
        return console, lost, None

    def arrives(what, goes_wrong, silences):
        console, lost, why = sent(goes_wrong)
        if why:
            wrong.append("%s failed the run: %s" % (what, why))
        elif console.file != DATA:
            wrong.append("%s left a file that is not the game" % what)
        if len(lost) != silences:
            wrong.append("%s was counted %d times, not %d" % (what, len(lost), silences))

    def fails(what, goes_wrong):
        if sent(goes_wrong)[2] is None:
            wrong.append("%s did not fail the run" % what)

    arrives("a port that loses nothing", {}, 0)
    for n in range(pieces):
        arrives("the newline of piece %d lost" % n, {n: "newline"}, 0)
        for part in ("line", "reply"):
            arrives("the %s of piece %d lost" % (part, n), {n: part}, 1)
        arrives("piece %d lost twice" % n, {n: "line", n + 1: "line"}, 2)
        arrives("piece %d answered late" % n, {n: "late"}, 1)
        arrives("piece %d answered late twice" % n, {n: "late", n + 1: "late"}, 2)
        arrives("the reply to piece %d lost, and the next line" % n, {n: "reply", n + 1: "line"}, 2)
        fails("piece %d a byte short" % n, {n: lambda text: text[:-2]})
        fails("piece %d a digit short" % n, {n: lambda text: text[:-1]})
        fails("piece %d under another name" % n, {n: lambda text: text.replace("game", "gam")})
        fails("piece %d lost for good" % n, {n + i: "line" for i in range(on_chip.SENDS)})
    most = on_chip.MOST_LOST
    for seconds, presses in ((on_chip.AWAKE_S, 0), (1, 2)):
        usual, on_chip.AWAKE_S = on_chip.AWAKE_S, seconds
        console, _, why = sent({})
        on_chip.AWAKE_S = usual
        if why or console.file != DATA or console.presses != presses:
            wrong.append("a file sent for 2.7 s, a press due after %d: %d presses, not %d (%s)"
                         % (seconds, console.presses, presses, why))
    arrives("every newline lost", {n: "newline" for n in range(pieces)}, 0)
    arrives("%d pieces lost" % most, {2 * i: "line" for i in range(most)}, most)
    fails("%d pieces lost" % (most + 1), {2 * i: "line" for i in range(most + 1)})

    # Fifty openings: what leaks a little each time fails the run.
    def opened(**faults):
        usual = on_chip.command, on_chip.must
        on_chip.command = on_chip.must = lambda console, line, *rest: console.say(line)
        console = Opened(**faults)
        try:
            on_chip.fifty(console, "keeper")
        except on_chip.emu.Failed as why:
            return str(why)
        finally:
            on_chip.command, on_chip.must = usual
        return None if console.times == 50 else "opened %d times" % console.times

    if opened():
        wrong.append("a game that leaves its memory as it was failed the run: %s" % opened())
    for faults in ({"lost": 16}, {"smaller": 16}):
        if opened(**faults) is None:
            wrong.append("a console with %s an opening did not fail the run" % faults)

    # The games too big to start, on a console with more or less free than
    # today's and in one piece or two: each still does what it is for, with
    # some to spare. 114,468 bytes and 59,380 of them in one block is what
    # stopped the trial once: a list of functions had no block to go in. Under
    # 50,000 in one block the longest game, played first, has no memory either,
    # and of two pieces the larger is half at least.
    budget, tried, longest = on_chip.wasm_budget, 0, 0
    spare, list_of = on_chip.MARGIN - 1024, budget.N["LEAST_FUNCTION"]
    for free in list(range(90000, 130001, 10000)) + [114468]:
        for largest in list(range(max(50000, free // 2), free - 2000, 11000)) + [59380, free - 4000]:
            tried += 1
            try:
                games = on_chip.too_big_games(free, largest)
            except on_chip.emu.Failed as why:
                wrong.append("%d free, %d in one block: %s" % (free, largest, why))
                continue
            for name, (data, _, _) in games.items():
                p = budget.parts(data)
                says = re.search(rb"\x0b__heap_base\x03", data) is not None
                memory = budget.memory_for(memory_of(data)) if says else budget.N["MEMORY_MAX"]
                least = budget.at_least(p, memory) + len(data)
                other = max(free - largest, largest - memory - budget.N["MEMORY"])
                right = {
                    "bigcode": budget.at_least(p, 0) + len(data) > free + spare,
                    "bigmemory": least > free + spare and on_chip.early(data) < largest - spare
                    and budget.at_least(p, 0) + len(data) < free - spare,
                }.get(name, least < free - spare and least + p["code"] * 14 // 10 > free + spare
                      and on_chip.early(data) < other - spare and memory + budget.N["MEMORY"] < largest - spare)
                if not right or len(data) > budget.N["FILE_MAX"]:
                    wrong.append("%d free, %d in one block: %s is not what it is for (%s, memory %d, list %d)"
                                 % (free, largest, name, p, memory, p["functions"] * list_of))
                longest = max(longest, len(data))

    if wrong:
        print("check_on_chip_send: %d wrong" % len(wrong))
        for line in wrong[:12]:
            print("  " + line)
        return 1
    print("check_on_chip_send: a game arrives whole with any one of its %d pieces, their newlines "
          "or replies lost, and a damaged piece or a port that keeps losing them fails the run." % pieces)
    print("check_on_chip_send: the games too big to start are what they are for on %d layouts of free memory, "
          "in files of %d bytes at the most." % (tried, longest))
    return 0


if __name__ == "__main__":
    sys.exit(main())
