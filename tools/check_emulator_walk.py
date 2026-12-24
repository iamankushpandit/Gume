# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hold the emulator walk (`esp32_qemu.py walk`) to counting the tiles it opens
as they are, whatever the console's clock does meanwhile.

The walk tells a dimmed tile from a game by looking twice: the Compatibility
screen a dimmed tile opens stands still, and a game's splash gives way to the
game. It compared the whole picture, so a run in which the clock's minute
turned between the two looks lost a dimmed tile and failed a change that had
broken nothing, about one run in fourteen (issue 88).

No emulator is needed to see that, and none is started here. `Console` below
stands in for env:qemu: a launcher of a few tiles, what each opens, a top bar
with a clock, a panel that takes time to draw, and a serial console answered
where the firmware's loop answers it. Its time is its own and moves only as
the walk waits, looks or asks. The walk itself is the tool's own code:

- a dimmed tile is counted, and a game beside it is not, with the minute
  turning at every half second of the walk;
- the same with a panel so slow that the first look finds a screen half drawn;
- every tile of every page is opened, and the last page may end short;
- how long each took to open, and each Home to come back, is kept, up to the
  look that shows it: from the press being sent, and from its being read;
- a stall the watchdog reports fails the walk, whether it is waiting for an
  answer or not; so does a panic, once it is read to its end, with the
  backtrace of each core that gave one;
- the rows left out are the top bar's, as include/BoardConfig.h states it.

What the stand-in says is what the firmware says: its lines are put together
from the firmware's own printf, never typed here. The walk once waited for an
answer the firmware does not give, and passed against a stand-in that gave the
same wrong one.

    python tools/check_emulator_walk.py
"""

import os
import queue
import re
import shutil
import sys
import time

import esp32_qemu as tool

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

LOOP = 0.02           # a turn of the firmware's loop with nothing to draw
SCREENDUMP = 0.05     # what a look costs
NEVER = float("inf")
STEP = 0.5            # how finely the clock's minute is moved through the walk


def one(path, pattern, what=None):
    """What `pattern` finds in a file of the firmware, which must be one."""
    with open(os.path.join(ROOT, path), encoding="utf-8") as handle:
        found = re.findall(pattern, handle.read())
    if len(found) != 1:
        sys.exit("check_emulator_walk: %s has %d of %s, not one"
                 % (path, len(found), what or pattern))
    return found[0]


def said(path, begins, *values):
    """A line as the firmware says it: its one printf in `path` that begins
    so, with these values in it."""
    literals = one(path, r'printf\(\s*((?=%s)(?:"(?:[^"\\]|\\.)*"\s*)+)' % re.escape(begins),
                   "the printf that begins " + begins)
    text = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', literals))
    return text.encode("ascii").decode("unicode_escape") % values


TOP_BAR = int(one("include/BoardConfig.h", r"\bTOP_BAR_HEIGHT = (\d+);"))
SPLASH = int(one("src/engine/SplashScreen.h", r"\bSHOW_MS = (\d+);")) / 1000.0

# BrainoApp::cmdGet()'s answer to `get sound`: its printf, then the choices
# in that setting's row and the closing quote.
SETTINGS = "src/engine/AppRuntimeConsoleSettings.cpp"
SOUND = (said(SETTINGS, r'"ok key=\"', "sound", "on")
         + one(SETTINGS, r'\{"sound", "([^"]*)",') + '"')
WATCHDOG = "src/hal/Watchdog.cpp"
STALL = said(WATCHDOG, '"[wdt] STALL ', 3100, "Money", 812, 90000, 12000).strip()
SHORT = said(WATCHDOG, "\"[heap] '", "Money", 6520, 96000, 89480).strip()
# A panic is said by ESP-IDF, whose source is not in this tree. These are
# env:qemu's own, word for word but for most of the registers: through QEMU's
# debugger one core was stopped with its interrupts off, and in another run
# one was sent into abort(). None is QEMU stopping at the reset.
PANIC = [
    "Guru Meditation Error: Core  0 panic'ed (Interrupt wdt timeout on CPU0). ",
    "",
    "Core  0 register dump:",
    "PC      : 0x4009f000  PS      : 0x00060035  A0      : 0x801bfc0c  A1      : 0x3ffbc7e0  ",
    "",
    "",
    "Backtrace: 0x4009effd:0x3ffbc7e0 0x401bfc09:0x3ffbc800 0x400982f0:0x3ffbc820",
    "",
    "",
    "Core  1 register dump:",
    "PC      : 0x40277b02  PS      : 0x00060035  A0      : 0x801bfc0c  A1      : 0x3ffbcd50  ",
    "",
    "",
    "Backtrace: 0x40277aff:0x3ffbcd50 0x401bfc09:0x3ffbcd70 0x400982f0:0x3ffbcd90",
    "",
    "",
    "",
    "ELF file SHA256: 995afb5e56e670e5",
    "",
    "E (1314) esp_core_dump_flash: Core dump flash config is corrupted! CRC=0x7bd5c66f instead of 0x0",
    "Rebooting...",
    None,
]
ABORT = [
    "abort() was called at PC 0x40000028 on core 1",
    "",
    "",
    "Backtrace: 0x40083e8d:0x3ffd7f10 0x40096dc9:0x3ffd7f30 0x4009cd21:0x3ffd7f50 "
    "0x00000028:0x3ffd7fd0 |<-CORRUPTED",
    "",
    "",
    "",
    "ELF file SHA256: 995afb5e56e670e5",
    "",
    "E (12007) esp_core_dump_flash: Core dump flash config is corrupted! CRC=0x7bd5c66f instead of 0x0",
    "Rebooting...",
    None,
]
NO_LINE = re.compile(r"(?!)")
# What is said, and what the failure must hold.
TROUBLES = [
    ("a stall", [STALL], [STALL]),
    ("a panic", PANIC, ["core 0: " + PANIC[6], "core 1: " + PANIC[13]]),
    ("abort()", ABORT, ["core 1: " + ABORT[3]]),
]


class Console:
    """env:qemu as the walk meets it: the panel QMP photographs, the touch on
    the second serial port and the serial console, all three in one."""

    WIDTH, HEIGHT = 16, 240       # narrow, to be compared quickly; real rows
    qmp_port = taps_port = None
    judge = None

    def __init__(self, tiles, minute_at=NEVER, drawing=0.0, reading=0.0, says=(),
                 asked_first=True):
        self.tiles = tiles          # "game" or "dimmed", in launcher order
        self.minute_at = minute_at  # when the clock turns its minute
        self.drawing = drawing      # how long a whole screen takes to draw
        self.reading = reading      # how long a press waits to be read
        self.says = list(says)      # lines said of its own accord:
        self.asked_first = asked_first      # before an answer, or at once
        self.now = 0.0
        self.seen = []
        self.asked = False
        self.page = 0
        self.show("launcher")
        self.since = -drawing       # the launcher is up, and drawn

    # -- the panel

    def rows(self):
        """The screen that is up, whole, as it is now."""
        kind, tile = self.screen
        ink = 40 + 20 * self.page if kind == "launcher" else 60 + 9 * tile
        body = {"launcher": (ink, 0, 0), "splash": (0, ink, 0),
                "game": (0, 0, ink), "dimmed": (ink, ink, ink)}[kind]
        rows = [bytes(body) * self.WIDTH for _ in range(self.HEIGHT)]
        minute = bytes((250, 250, 250 if self.now < self.minute_at else 9))
        for y in range(TOP_BAR):
            clock = 10 <= y < 18
            rows[y] = (minute if clock else bytes((9, 9, 9))) * 8 + bytes((9, 9, 9)) * (self.WIDTH - 8)
        if kind == "splash":        # the bar that fills
            done = int(self.WIDTH * min(1.0, (self.now - self.since) / SPLASH))
            rows[200] = bytes((255, 255, 0)) * done + rows[200][done * 3:]
        return rows

    def panel(self):
        """What is on the glass: a screen half drawn has the last one under it."""
        rows = self.rows()
        if self.now - self.since < self.drawing:
            upto = int(self.HEIGHT * (self.now - self.since) / self.drawing)
            rows = rows[:upto] + self.under[upto:]
        return rows

    def show(self, kind, tile=0):
        self.under = self.panel() if hasattr(self, "screen") else None
        self.screen = (kind, tile)
        self.since = self.now

    def until(self, then):
        """Time passes; a splash that has been up long enough is a game."""
        kind, tile = self.screen
        if kind == "splash" and then >= self.since + SPLASH:
            self.now = self.since + SPLASH
            self.show("game", tile)
        self.now = max(self.now, then)

    def screendump(self, _path):
        self.until(self.now + SCREENDUMP)
        return tool.Frame(self.WIDTH, self.HEIGHT, b"".join(self.panel()))

    # -- the touch

    def tap(self, x, y):
        """The firmware has read the press, and begins to draw what it opens:
        the earliest a tap can be done."""
        self.until(self.now + self.reading)
        pages = -(-len(self.tiles) // len(tool.TILE_CENTRES))
        kind = self.screen[0]
        self.unanswered = True      # that frame's turn at the serial console
        if (x, y) == tool.TOP_BAR_HOME and kind != "launcher":
            self.show("launcher")
        elif kind != "launcher":
            return
        elif (x, y) == tool.PAGER_NEXT and self.page < pages - 1:
            self.page += 1
        elif (x, y) == tool.PAGER_PREV and self.page > 0:
            self.page -= 1
        elif (x, y) in tool.TILE_CENTRES:
            tile = self.page * len(tool.TILE_CENTRES) + tool.TILE_CENTRES.index((x, y))
            if tile < len(self.tiles):
                self.show("dimmed" if self.tiles[tile] == "dimmed" else "splash", tile)

    # -- the serial console

    def type(self, command):
        if command != "get sound":
            sys.exit("check_emulator_walk: the walk asks `%s`; the stand-in has only the "
                     "firmware's answer to `get sound`" % command)
        self.asked = True

    def next_line(self, deadline):
        if self.says and (self.asked or not self.asked_first):
            return self.says.pop(0)
        if not self.asked:
            self.until(deadline)
            return ""
        self.asked = False
        if self.unanswered:         # answered before that frame has drawn
            self.unanswered = False
        else:
            self.until(max(self.now + LOOP, self.since + self.drawing))
        return SOUND

    def note(self, _kind, _text):
        pass


def walk(console):
    """The tool's own walk of a stand-in; what it counted."""
    tool.say = lambda _text: None
    tool.time = type("Clock", (), {"time": staticmethod(lambda: console.now)})
    tool.Machine = lambda _port: console
    tool.Finger = lambda _port, _run: console
    console.walked = tool.Walk(console, None)
    try:
        return console.walked.walk_pages("guest")
    finally:
        shutil.rmtree(os.path.dirname(console.walked.scratch), ignore_errors=True)


def fed(lines):
    """The tool's own reader of UART0, with these lines come from QEMU."""
    run = tool.Qemu.__new__(tool.Qemu)
    run.lines, run.seen, run.judge = queue.Queue(), [], tool.WALK_TROUBLE
    run.started, run.last_said, run.repeats = time.time(), None, 0
    for line in lines:
        run.lines.put(line)
    return run


def main():
    wrong = []

    def expect(what, tiles, **how):
        console = Console(tiles, **how)
        want = (len(tiles), tiles.count("dimmed"))
        try:
            got = walk(console)
        except tool.Failed as why:
            wrong.append("%s: the walk failed: %s" % (what, why))
            return console.now
        if got != want:
            wrong.append("%s: %d tiles opened and %d dimmed, not %d and %d"
                         % ((what,) + got + want))
        # One look at least, and one look and a wait too many at most.
        least, most = SCREENDUMP - 0.001, console.drawing + tool.POLL + SCREENDUMP + 0.001
        for press, times in sorted(console.walked.times.items()):
            if len(times) != len(tiles) or not all(
                    least <= after <= most and abs(whole - after - console.reading) < 0.001
                    for whole, after in times):
                wrong.append("%s: %s took %s s, not %d times %.2f and between %.2f and %.2f more"
                             % (what, press, ["%.2f, %.2f after" % t for t in times], len(tiles),
                                console.reading, least, most))
        return console.now

    def expect_failure(what, run, words):
        try:
            run()
            wrong.append("%s did not fail the walk" % what)
        except tool.Failed as why:
            for word in words:
                if word not in str(why):
                    wrong.append("%s: the failure does not say %r: %s" % (what, word, why))

    if tool.TOP_BAR_ROWS != TOP_BAR:
        wrong.append("esp32_qemu.py leaves out %d rows; the top bar is %d (include/BoardConfig.h)"
                     % (tool.TOP_BAR_ROWS, TOP_BAR))

    two = ["dimmed", "game"]
    minutes = 0
    for drawing in (0.0, 0.3, 0.9):
        told = "a screen drawn in %.1f s" % drawing
        took = expect(told, two, drawing=drawing)
        for turn in range(int(took / STEP) + 1):
            expect("%s, the clock's minute turning at %.2f s" % (told, turn * STEP), two,
                   drawing=drawing, minute_at=turn * STEP)
            minutes += 1

    expect("a press read after 0.7 s", two, drawing=0.3, reading=0.7)
    page = len(tool.TILE_CENTRES)
    expect("two pages, the last one short", ["game"] * (page - 1) + ["dimmed"] * 2 + ["game"])
    expect("two full pages", (["game"] * (page - 1) + ["dimmed"]) * 2)

    for what, lines, words in TROUBLES:
        expect_failure(what + " said before an answer",
                       lambda: walk(Console(two, says=lines)), words)
        expect_failure(what + " said while nothing is asked",
                       lambda: walk(Console(two, says=lines, asked_first=False)), words)
        tool.time = time
        expect_failure(what + " said while a press is waited on",
                       lambda: fed(lines).drain(), words)
        if lines[0] != STALL:       # which is the walk's to judge, not the boot's
            expect_failure(what + " said while it boots",
                           lambda: tool.wait_for(fed(lines), NO_LINE, 5, "the banner"), words)
    if not tool.HEAP_SHORT.search(SHORT):
        wrong.append("the walk does not see %r" % SHORT)

    if wrong:
        print("check_emulator_walk: %d wrong" % len(wrong))
        for line in wrong[:12]:
            print("  " + line)
        return 1
    print("check_emulator_walk: dimmed tiles and games are told apart with the clock's minute "
          "turning at any of %d moments." % minutes)
    return 0


if __name__ == "__main__":
    sys.exit(main())
