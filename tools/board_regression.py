#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The regression run for real boards: the same list on every one of them, side
by side, over the cable, and the figures beside those of the last version.

    python tools/board_regression.py --ports COM8,COM9
    python tools/board_regression.py --ports COM8,COM9 --run 123456789
    python tools/board_regression.py --ports COM8 --only start,bluetooth
    python tools/board_regression.py --ports COM8,COM9 --keep
    python tools/board_regression.py --compare build/board-regression/results.json

Run it before every tag, and after a change to the platform: the radios,
memory, sleep, or what plays a game from a card. No emulator has a radio, a
card slot or a battery, so what is proved here is proved nowhere else.

--ports is asked for on purpose: a board somebody else is using is not to be
found and taken. --run puts that CI run's build on each board first (all four
parts, as the web installer writes them; players and settings stay), after
each has been asked again what it is. Without it the boards keep what they
have.

What is done on each board:

    start       it answers, and says which build it runs
    settings    a setting is changed, read back, and put back
    idle        free memory with the console left alone
    bluetooth   the beacon off and on ten times: no restart, no memory gone
    wifi        a card game opened and closed five times: Wi-Fi goes away for
                it, and the console is on its network again within a minute
    fifty       the card game opened and closed fifty times: no memory gone
    sleep       the panel sleeps by itself, and a game opened over the cable
                wakes it
    long-sleep  asleep for six minutes, so that Wi-Fi is put away, and back

A restart at any moment fails the step it happened in. Every setting that was
changed is put back, also when a step fails, and the console is left locked.

A STEP THAT COULD NOT BE TRIED IS NOT A STEP THAT PASSED. No card in the slot,
no network set up, a game the player at the console may not open: it says
"not tried" with the reason, and the run ends without a clean result. What no
cable can do at all is listed at the end, for a person to do (BY_HAND).

Nothing is printed or written that names a console, a network or a person:
boards go by the name of their model and the port they are on. The figures of
the last version are kept in tools/board_regression_kept.json, by --keep.
tools/check_board_regression.py tries all of this on boards that are not
there.
"""

import argparse
import glob
import json
import os
import re
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import ESP32_boardUtil as bench          # noqa: E402  (path set just above)
from check_identifiers import mask_log   # noqa: E402

KEPT = os.path.join(HERE, "board_regression_kept.json")
OUT = os.path.join(ROOT, "build", "board-regression")

JOIN_S = 60            # a console is on its network again by then
SETTLED = 10           # openings after which the memory has settled
CHANCE = 512           # bytes: what may be missing after a step and be chance
GONE = 2048            # bytes: more than this gone is a fault, whatever was before

# What a figure is, for a reader: words, unit, whether more is better, and how
# much it may move by chance.
FIGURES = {
    "idle_free": ("free memory, left alone", "KB", True, 1024),
    "least_free": ("the least free memory at any moment", "KB", True, 2048),
    "bluetooth_lost": ("memory gone after the beacon off and on", "KB", False, CHANCE),
    "game_free": ("free memory just before a game loads", "KB", True, 1024),
    "game_largest": ("its largest piece then", "KB", True, 2048),
    "game_open_ms": ("time to open the game", "ms", False, 150),
    "fifty_lost": ("memory gone after fifty openings", "KB", False, CHANCE),
    "join_ms": ("the longest wait for the network", "ms", False, 3000),
    "wifi_gives": ("memory Wi-Fi gives back", "KB", True, 2048),
    "stalls": ("times the loop stood still", "", False, 0),
}

BY_HAND = (
    "every screen opened, and pressed: a product build takes no press over the cable",
    "the picture, its colours and the sound",
    "a card pulled out while its game is open, and put back",
    "a card with a damaged file, one that is full, and one from an older version",
    "consoles seeing and playing each other: the cable is told nothing of the neighbours",
    "a night asleep, with the battery's figure before and after",
)

RESTART = re.compile(r"^\[boot\] board=|^rst:0x|Guru Meditation|^abort\(\) was called|Task watchdog got")
STALL = re.compile(r"^\[wdt\] STALL")
HEAP = re.compile(r"\bheap=(\d+) min=(\d+)")
LOADING = re.compile(r"heap before load: free=(\d+) .*largest=(\d+)")
UNLOADED = re.compile(r"heap after unload: free=(\d+) .*largest=(\d+)")
# The second form of each is 5.16's.
GAVE = re.compile(r"^\[wifi\] put away, heap (\d+) -> (\d+)|wifi: station stopped for the app, heap (\d+) -> (\d+)")
JOINED = re.compile(r"^\[wifi\] joined|^\[time\] wifi up|^\[time\] already connected")
AWAY = re.compile(r"^\[wifi\] station stopped|^\[sleep\] wifi station stopped")


class Broken(Exception):
    """The board did not do what it must."""


class NotTried(Exception):
    """The step needs something this board has not got just now."""


# ---- one board -------------------------------------------------------------

class Port:
    """The cable. DTR and RTS are held low before it is opened: opening one
    the ordinary way resets the board, and an E32R40T may not come back."""

    def __init__(self, name):
        import serial
        self.s = serial.Serial()
        self.s.port, self.s.baudrate, self.s.timeout = name, 115200, 0.1
        self.s.dtr = self.s.rts = False
        self.s.open()
        self.held = b""

    def write(self, text):
        self.s.write(text.encode())

    def readline(self):
        """A whole line, or None when there is none yet."""
        if b"\n" not in self.held:
            self.held += self.s.read(512)
        if b"\n" not in self.held:
            return None
        line, self.held = self.held.split(b"\n", 1)
        return line.decode("utf-8", "replace").rstrip("\r")

    def close(self):
        self.s.close()


class Board:
    def __init__(self, port, name, pin, log, clock=time):
        self.port, self.name, self.pin, self.log, self.clock = port, name, pin, log, clock
        self.lines, self.changed, self.figures = [], {}, {}
        self.stalls, self.least = 0, None
        self.starting = False            # its banner is no fault then

    def next(self):
        """One line of the board, looked at on its way past, so that a restart
        is found whatever the step is waiting for."""
        line = self.port.readline()
        if line is None:
            self.clock.sleep(0.01)
            return None
        self.log.write(re.sub(r"\bip=\S+", "ip=(masked)", mask_log(line)) + "\n")
        self.lines.append(line)
        heap = HEAP.search(line)
        if heap:
            low = int(heap.group(2))
            self.least = low if self.least is None else min(self.least, low)
        if STALL.search(line):
            self.stalls += 1
        if RESTART.search(line) and not self.starting:
            raise Broken("the board restarted")
        return line

    def wait(self, pattern, seconds, since=None):
        """The first line that matches, from `since` on; None in time."""
        at = len(self.lines) if since is None else since
        end = self.clock.time() + seconds
        while True:
            while at < len(self.lines):
                found = re.search(pattern, self.lines[at])
                if found:
                    return found
                at += 1
            if self.clock.time() >= end:
                return None
            self.next()

    def rest(self, seconds):
        """Time passed with the cable read meanwhile."""
        end = self.clock.time() + seconds
        while self.clock.time() < end:
            self.next()

    def ask(self, line, seconds=8):
        since = len(self.lines)
        self.port.write(line + "\n")
        said = self.wait(r"^(ok|err)\b.*", seconds, since)
        if said is None:
            raise Broken("no answer to `%s`" % line.split()[0])
        return said.group(0)

    def must(self, line, seconds=8):
        said = self.ask(line, seconds)
        if not said.startswith("ok"):
            raise Broken("`%s` was answered: %s" % (line.split()[0], said))
        return said

    def unlock(self):
        said = self.ask("unlock " + self.pin)
        if not said.startswith("ok"):
            raise NotTried("the PIN was not taken")

    def get(self, key):
        found = re.search(r'value="([^"]*)"', self.must("get " + key))
        if not found:
            raise Broken("`get %s` says no value" % key)
        return found.group(1)

    def set(self, key, value):
        """Changed for a step. What it was is kept, for put_back()."""
        was = self.get(key)
        if was == value:
            return
        self.unlock()
        self.changed.setdefault(key, was)
        self.must("set %s %s" % (key, value))
        if self.get(key) != value:
            raise Broken("%s was set and reads as it was" % key)

    def put_back(self):
        """Every setting as it was. Nearby needs the beacon, so that first."""
        for key in sorted(self.changed, key=lambda k: k != "beacon"):
            self.unlock()
            self.must("set %s %s" % (key, self.changed[key]))
            del self.changed[key]


# ---- the steps -------------------------------------------------------------

def start(b, opts):
    fields = dict(re.findall(r'(\w+)="([^"]*)"', b.must("identify")))
    if fields.get("board") != b.name:
        raise Broken("it says it is a %s" % fields.get("board"))
    if opts.commit and opts.commit not in fields.get("build", ""):
        raise Broken("it runs %s, not %s" % (fields.get("build"), opts.commit))
    return {"version": fields.get("version", "?"), "build": fields.get("build", "?")}


def settings(b, opts):
    was = b.get("brightness")
    b.set("brightness", "50" if was != "50" else "75")
    b.put_back()
    if b.get("brightness") != was:
        raise Broken("the brightness is not what it was before")
    return {}


def free_now(b):
    """The log says it every half a minute."""
    said = b.wait(HEAP, 75)
    if said is None:
        raise Broken("the board did not say how much memory is free")
    return int(said.group(1))


def idle(b, opts):
    return {"idle_free": free_now(b)}


def bluetooth(b, opts):
    nearby = b.get("nearby")
    b.set("beacon", "on")
    b.changed["nearby"] = nearby             # goes off with the beacon
    b.rest(3)
    first = free_now(b)
    for _ in range(opts.radio_times):
        for value, words in (("off", r"^\[ble\] advertising stopped"), ("on", r"^\[ble\] advertising started as ")):
            since = len(b.lines)
            b.unlock()
            b.must("set beacon " + value)
            if b.wait(words, 10, since) is None:
                raise Broken("the beacon did not go %s" % value)
            b.rest(0.5)
    b.rest(3)
    lost = max(0, first - free_now(b))
    if lost > GONE:
        raise Broken("%.1f KB are gone after the beacon went off and on %d times" % (lost / 1024, opts.radio_times))
    return {"bluetooth_lost": lost}


def has_card(b, opts):
    """The bare `wasm` says a line a game and then how many."""
    b.unlock()
    since = len(b.lines)
    b.port.write("wasm\n")
    if b.wait(r"^ok apps=|^err ", 20, since) is None:
        raise Broken("no answer to `wasm`")
    if not any(line.startswith('ok app="%s"' % opts.game) for line in b.lines[since:]):
        raise NotTried("no card with %s in the slot" % opts.game)


def opened(b, opts):
    """The card game open; how long it took, in ms."""
    b.unlock()
    began = b.clock.time()
    said = b.ask("wasm " + opts.game, 30)
    if said.startswith("err hidden"):
        raise NotTried("the player at the console may not open %s: give it to them, or play as the administrator"
                       % opts.game)
    if said.startswith("err lockscreen"):
        raise NotTried("the lock screen is up: hold its button")
    if not said.startswith("ok running"):
        raise Broken("%s did not open: %s" % (opts.game, said))
    return int((b.clock.time() - began) * 1000)


def closed(b):
    b.unlock()
    b.must("wasm stop", 30)


def joined(b, since, began):
    """How long until the console says it is on its network again, in ms."""
    if b.wait(JOINED, JOIN_S, since) is None:
        if any("station stopped for the app" in line or "[sleep] wifi station" in line for line in b.lines):
            raise NotTried("up to 5.16 a board does not always say when it is on its network again")
        raise Broken("not on its network %d seconds after Wi-Fi could come back" % JOIN_S)
    return int((b.clock.time() - began) * 1000)


def wifi(b, opts):
    has_card(b, opts)
    if b.get("ntp") != "on":
        raise NotTried("the time is off, so the console asks for no network")
    longest, gives = 0, None
    for n in range(1, opts.wifi_times + 1):
        since = len(b.lines)
        opened(b, opts)
        gave = b.wait(GAVE, 2, since)
        if gave is None and n == 1:
            closed(b)
            raise NotTried("Wi-Fi was not on: no network is set up on this board")
        if gave is None:
            raise Broken("Wi-Fi was not put away for the game, time %d" % n)
        before, after = [int(v) for v in gave.groups() if v is not None]
        gives = after - before if gives is None else min(gives, after - before)
        since, began = len(b.lines), b.clock.time()
        closed(b)
        longest = max(longest, joined(b, since, began))
        b.rest(1)
    return {"join_ms": longest, "wifi_gives": gives}


def fifty(b, opts):
    has_card(b, opts)
    took, room, freed = [], [], []
    for n in range(1, opts.times + 1):
        since = len(b.lines)
        took.append(opened(b, opts))
        loading = b.wait(LOADING, 1, since)
        if loading:
            room.append(tuple(int(v) for v in loading.groups()))
        b.rest(0.3)
        closed(b)
        left = b.wait(UNLOADED, 3, since)
        if left is None:
            raise Broken("the board did not say what it had free, time %d" % n)
        freed.append(int(left.group(1)))
    # The most of three on each side: Wi-Fi takes and gives memory at moments
    # of its own.
    settled = min(SETTLED, max(1, len(freed) // 2))
    lost = max(0, max(freed[settled - 1:settled + 2]) - max(freed[-3:]))
    if lost > GONE:
        raise Broken("%.1f KB are gone after %d openings" % (lost / 1024, opts.times))
    figures = {"fifty_lost": lost, "game_open_ms": sorted(took)[len(took) // 2]}
    if room:
        figures["game_free"] = min(free for free, _ in room)
        figures["game_largest"] = min(piece for _, piece in room)
    return figures


def asleep(b, opts, until_wifi):
    has_card(b, opts)
    b.set("wakelock", "off")
    b.set("idle", "sleep")
    since = len(b.lines)
    b.set("saver", "30")
    if b.wait(r"^\[display\] sleep #", 100, since) is None:
        raise Broken("the panel did not go to sleep by itself")
    b.rest(1)
    if until_wifi and b.wait(AWAY, until_wifi, since) is None:
        raise NotTried("Wi-Fi was not put away in the sleep: no network is set up on this board")


def woken(b, opts):
    """A game opened over the cable wakes the console, as a touch does."""
    since = len(b.lines)
    opened(b, opts)
    if b.wait(r"^\[display\] wake #", 5, since) is None:
        raise Broken("the panel did not wake for the game")
    began, since = b.clock.time(), len(b.lines)
    closed(b)
    return since, began


def sleep(b, opts):
    asleep(b, opts, 0)
    woken(b, opts)
    return {}


def long_sleep(b, opts):
    asleep(b, opts, 6 * 60)
    joined(b, *woken(b, opts))
    return {}


STEPS = (("start", start), ("settings", settings), ("idle", idle), ("bluetooth", bluetooth),
         ("wifi", wifi), ("fifty", fifty), ("sleep", sleep), ("long-sleep", long_sleep))


def back_again(b):
    """After a fault: the board is given the time to start, and must answer."""
    b.starting = True
    try:
        b.rest(12)
        b.must("identify", 20)
    finally:
        b.starting = False
    b.put_back()


def run_board(b, opts, say=print):
    """{"steps": {name: "ok" or why not}, "figures": {...}} for one board."""
    steps, facts = {}, {}
    wanted = [(name, step) for name, step in STEPS if not opts.only or name in opts.only]
    for name, step in wanted:
        lost = False
        try:
            try:
                got = step(b, opts)
            except NotTried:
                b.put_back()
                raise
            b.put_back()
            facts.update({k: got.pop(k) for k in ("version", "build") if k in got})
            b.figures.update(got)
            steps[name] = "ok"
        except NotTried as why:
            steps[name] = "not tried: %s" % why
        except Broken as why:
            steps[name] = "broken: %s" % why
            try:
                back_again(b)
            except (Broken, NotTried):
                lost = True
                steps[name] += ("; it did not answer afterwards"
                                + (", so these are not put back: %s" % ", ".join(sorted(b.changed)) if b.changed else ""))
        say("%-20s %-10s %s" % (b.name, name, steps[name]), flush=True)
        if lost:
            break
    for name, _ in wanted:
        steps.setdefault(name, "not tried: the board stopped answering before it")
    if b.least is not None:
        b.figures["least_free"] = b.least
    b.figures["stalls"] = b.stalls
    try:
        b.ask("lock")
    except Broken:
        pass
    return dict(facts, steps=steps, figures=b.figures)


# ---- beside the last version -------------------------------------------------

def shown(value, unit):
    return "%.1f KB" % (value / 1024) if unit == "KB" else ("%d %s" % (value, unit)).strip()


def compare(now, kept):
    """[(board, what, verdict, words)] and whether the result is a clean one.
    A verdict is same, better, worse, broken, new or not tried."""
    rows = []
    for board, result in sorted(now.items()):
        before = kept.get(board, {})
        for step, said in result["steps"].items():
            if said == "ok":
                rows.append((board, step, "same" if before.get("steps", {}).get(step) == "ok" else "new", "works"))
            else:
                rows.append((board, step) + tuple(said.split(": ", 1)))
        for name, value in sorted(result["figures"].items()):
            words, unit, more, chance = FIGURES[name]
            was = before.get("figures", {}).get(name)
            if was is None:
                rows.append((board, words, "new", shown(value, unit)))
                continue
            gain = (value - was) * (1 if more else -1)
            verdict = "same" if abs(gain) <= chance else "better" if gain > 0 else "worse"
            rows.append((board, words, verdict, "%s, was %s" % (shown(value, unit), shown(was, unit))))
        for name in sorted(set(before.get("figures", {})) - set(result["figures"])):
            rows.append((board, FIGURES[name][0], "not tried", "measured last time"))
        for step in sorted(set(before.get("steps", {})) - set(result["steps"])):
            rows.append((board, step, "not tried", "it was tried last time"))
    for board in sorted(set(kept) - set(now)):
        rows.append((board, "the whole board", "not tried", "it was tried last time"))
    clean = bool(rows) and not any(row[2] in ("worse", "broken", "not tried") for row in rows)
    return rows, clean


def report(now, kept):
    rows, clean = compare(now, kept)
    out = ["# The run on real boards", ""]
    for board, result in sorted(now.items()):
        was = kept.get(board, {}).get("version")
        out += ["**%s**: %s, %s" % (board, result.get("version", "?"),
                                    "beside %s" % was if was else "with nothing kept to compare it with"), ""]
    order = ("broken", "worse", "not tried", "better", "new", "same")
    out += ["| Board | What | Verdict | |", "|---|---|---|---|"]
    for row in sorted(rows, key=lambda r: (order.index(r[2]), r[0])):
        out.append("| %s |" % " | ".join(cell.replace("|", "/") for cell in row))
    counts = [(verdict, sum(row[2] == verdict for row in rows)) for verdict in order]
    out += ["", "%s: %s." % ("CLEAN" if clean else "NOT CLEAN",
                             ", ".join("%d %s" % (n, verdict) for verdict, n in counts if n)),
            "", "For a person to do, because no cable can:", ""]
    out += ["- %s" % what for what in BY_HAND]
    return "\n".join(out) + "\n", clean


# ---- the bench -----------------------------------------------------------------

def flash_command(py, esptool, folder, env, port):
    """esptool writing the four parts tools/pack_release.py packed for one
    environment, as ESP32_boardUtil.upload_command() does with a build."""
    import pack_release
    parts = {}
    for name in pack_release.PART_NAMES:
        found = glob.glob(os.path.join(folder, "**", "*-%s-%s" % (env, name)), recursive=True)
        if len(found) != 1:
            sys.exit("%s holds %d files for %s's %s, not one" % (folder, len(found), env, name))
        parts[name] = found[0]
    chip, offset = pack_release.chip_of(parts["bootloader.bin"])
    cmd = [py, esptool, "--chip", chip, "--port", port, "--baud", "460800", "--before", "default_reset",
           "--after", "hard_reset", "write_flash", "-z", "--flash_mode", "keep", "--flash_freq", "keep",
           "--flash_size", "keep"]
    for name, at in pack_release.flash_parts(offset):
        cmd += [at, parts[name]]
    return cmd


def found_boards(py, ports):
    """[{port, board, env, device}] for the ports asked for, none reset."""
    registry, rows = bench.load_registry(), []
    there = {device for device, _, _ in bench.list_ports(py)}
    for port in ports:
        if port not in there:
            sys.exit("%s is not connected" % port)
        said = bench.query_board(py, port) or bench.query_board(py, port)
        if not said:
            sys.exit("%s did not say what it is. It is not reset to find out: look at it first." % port)
        rows.append({"port": port, "board": said["board"], "device": said.get("device"),
                     "env": bench.env_for_board_name(registry, said["board"])})
    return rows


def put_build(py, rows, folder):
    """The build on every board, side by side. The lock is held already."""
    esptool = bench.esptool_py()
    commands = [flash_command(py, esptool, folder, r["env"], r["port"]) for r in rows]
    for r in rows:
        if bench.reconfirm(py, r):
            sys.exit("%s is not the board it was a moment ago: nothing is flashed" % r["port"])
    running = []
    for r, command in zip(rows, commands):
        print("%-20s writing the build (%s)" % (r["board"], r["port"]), flush=True)
        running.append(subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                        errors="replace"))
    # esptool says the chip's address, so what it said is read and not kept.
    failed = [r["port"] for r, p in zip(rows, running)
              if "Hash of data verified" not in p.communicate()[0] or p.returncode != 0]
    if failed:
        sys.exit("the build was not written on %s" % ", ".join(failed))
    time.sleep(bench.BOOT_WAIT_S + 5)


def downloaded(run, rows):
    folder = os.path.join(OUT, "build-%s" % run)
    for env in sorted({r["env"] for r in rows}):
        into = os.path.join(folder, env)
        if not os.path.isdir(into):
            subprocess.run(["gh", "run", "download", run, "--name", "braino-" + env, "--dir", into], check=True)
    return folder


def arguments(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--ports", help="the boards to use, by port, with commas")
    ap.add_argument("--run", help="a CI run whose build is put on each board first")
    ap.add_argument("--build", help="a folder with such a build, downloaded already")
    ap.add_argument("--commit", help="fail unless each board runs a build of this commit")
    ap.add_argument("--only", type=lambda text: text.split(","), help="some of the steps, with commas")
    ap.add_argument("--game", default="tapsquare", help="the card game that is opened")
    ap.add_argument("--times", type=int, default=50)
    ap.add_argument("--wifi-times", type=int, default=5)
    ap.add_argument("--radio-times", type=int, default=10)
    ap.add_argument("--keep", action="store_true", help="the next run is compared with this one")
    ap.add_argument("--compare", metavar="RESULTS", help="no board: a run's results beside what is kept")
    args = ap.parse_args(argv)
    unknown = set(args.only or ()) - {name for name, _ in STEPS}
    if unknown:
        ap.error("no such step: %s" % ", ".join(sorted(unknown)))
    if not args.ports and not args.compare:
        ap.error("--ports: say which boards, once nobody else is using them")
    return args


def on_boards(args):
    """{board: its result} for the ports asked for, under the board lock."""
    from wasm_bench import admin_pin
    py = bench.pio_python()
    rows = found_boards(py, args.ports.split(","))
    if len({r["board"] for r in rows}) != len(rows):
        sys.exit("two boards of one model: figures are kept by model, so run one at a time")
    pin = admin_pin()
    folder = downloaded(args.run, rows) if args.run else args.build
    if folder:
        put_build(py, rows, folder)
    now = {}

    def one(r):
        try:
            port = Port(r["port"])
            try:
                with open(os.path.join(OUT, r["board"] + ".log"), "w", encoding="utf-8") as log:
                    now[r["board"]] = run_board(Board(port, r["board"], pin, log), args)
            finally:
                port.close()
        except Exception as why:   # one board's cable must not end the others' run
            now[r["board"]] = {"steps": {"start": "broken: the cable (%s)" % type(why).__name__}, "figures": {}}

    threads = [threading.Thread(target=one, args=(r,)) for r in rows]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    return now


def write_json(path, what):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(what, f, indent=2, sort_keys=True)
        f.write("\n")


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    args = arguments()
    kept = {}
    if os.path.exists(KEPT):
        with open(KEPT, encoding="utf-8") as f:
            kept = json.load(f)
    if args.compare:
        with open(args.compare, encoding="utf-8") as f:
            now = json.load(f)
    else:
        os.makedirs(OUT, exist_ok=True)
        lock = bench.lock_path()
        try:
            with open(lock, "x", encoding="utf-8") as f:
                f.write("%d|board-regression|%s|%s\n" % (os.getpid(), ROOT, time.strftime("%Y-%m-%dT%H:%M:%S")))
        except FileExistsError:
            sys.exit("the boards are taken: see %s" % lock)
        try:
            now = on_boards(args)
        finally:
            os.remove(lock)
        write_json(os.path.join(OUT, "results.json"), now)
    text, clean = report(now, kept)
    if not args.compare:
        with open(os.path.join(OUT, "report.md"), "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    print("\n" + text)
    if args.keep:
        if args.only or any(said.startswith("broken") for r in now.values() for said in r["steps"].values()):
            print("Not kept: only a whole run with nothing broken in it is something to compare with.")
            return 1
        write_json(KEPT, dict(kept, **now))
        print("Kept in tools/board_regression_kept.json.")
    return 0 if clean else 1


if __name__ == "__main__":
    sys.exit(main())
