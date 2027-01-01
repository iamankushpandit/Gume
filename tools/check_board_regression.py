#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""tools/board_regression.py calls a good board good and finds each fault.

    python tools/check_board_regression.py

The run needs boards, so nothing in CI can do it, and a run that calls every
board good would be worse than none. `Pretend` below stands in for a board: it
answers the console and says what the firmware logs, on a clock of its own.
A good one must come out clean with every setting as it was; and one that
loses memory, restarts, stays off its network, stays awake, takes no setting,
has no card or stops answering must each be named for what it is. One whose
cable is lost must be as it was once the cable is back, and named with what it
was where it is not; Ctrl+C puts every board back before the run ends. One whose USB
port holds lines back is a good board, and the report says that of its port. A
board found in its screen saver is a good one too, though it sleeps the moment
it is told to. A PIN that is refused is sent once, the PIN file stays out of
the repository, and a port in use is not taken while another one is. What
stands beside the last version is tried too, and that nothing a console says of
itself, its network or its PIN gets into the log or the report. And the program
itself is run as it is typed, from its arguments to the kept figures, with only
the cable and esptool made up: one that cannot start finds nothing.

The lines it waits for must be the firmware's own: each is looked for in the
source here, so a line put into other words fails this and not a board.
"""

import _thread
import contextlib
import io
import os
import re
import signal
import sys
import tempfile
import time
import traceback
import types

import board_regression as run

ROOT = run.ROOT
PIN = "4711"
TAG = "7E09"
ADDRESS = "192.168.44.55"
# (the words the run waits for, the file that says them)
SAID = (
    ("[display] sleep #", "src/hal/BoardPower.cpp"),
    ("[display] wake #", "src/hal/BoardPower.cpp"),
    ("[ble] advertising stopped", "src/hal/BleBeacon.cpp"),
    ("[ble] advertising %s as %s", "src/hal/BleBeacon.cpp"),
    ("[time] wifi up", "src/hal/BoardNetwork.cpp"),
    ("[wdt] up=%lus frames=%lu worst=%lums heap=%lu min=%lu", "src/hal/Watchdog.cpp"),
    ("[wdt] STALL", "src/hal/Watchdog.cpp"),
    ("heap %s: free=%u min=%u largest=%u", "src/wasm/WasmApp.cpp"),
    ('logHeap("before load")', "src/wasm/WasmApp.cpp"),
    ('logHeap("after unload")', "src/wasm/WasmApp.cpp"),
    ('ok apps=\\"%u\\"', "src/engine/AppRuntimeWasm.cpp"),
    ('ok running=\\"%s\\"', "src/engine/AppRuntimeWasm.cpp"),
    ("refused the beacon is off", "src/engine/AppRuntimeConsoleSettings.cpp"),
    ("err hidden %s", "src/engine/AppRuntimeWasm.cpp"),
    ("err lockscreen %s", "src/engine/AppRuntimeWasm.cpp"),
)
# A line that has two forms while the change is on its way: one must be there.
EITHER = (
    (("[wifi] put away, heap %lu -> %lu", "src/hal/BoardNetwork.cpp"),
     ("wifi: station stopped for the app, heap %u -> %u", "src/wasm/WasmApp.cpp")),
    (("[wifi] station stopped", "src/hal/BoardNetwork.cpp"),
     ("[sleep] wifi station stopped", "src/hal/BoardNetwork.cpp")),
)
# A line that comes with a change on its way: once the first is there, so is the second.
WITH = (
    ("restWifi(WifiAway::CardGame)", 'logHeap("wifi away")', "src/wasm/WasmApp.cpp"),
    ("restWifi(WifiAway::CardGame)", "[wifi] kept on for the game, joined=%d", "src/wasm/WasmApp.cpp"),
)


class Clock:
    def __init__(self):
        self.now = 1000.0

    def time(self):
        return self.now

    def sleep(self, seconds):
        self.now += seconds


class Pretend:
    """A board as the cable sees it. `fault` is what is wrong with it."""

    def __init__(self, fault=None, saver_up=False, name="E32R28T-1", has=()):
        self.name = name
        self.fault, self.clock = fault, Clock()
        self.keeps = (fault or "").startswith("keeps")     # extra memory: Wi-Fi stays for a game
        self.joined = fault != "keeps, never joined"
        self.out, self.later = [], []
        self.was = {"brightness": "80", "beacon": "off", "nearby": "off", "ntp": "on", "wakelock": "on",
                    "idle": "saver" if saver_up else "saver-then-sleep", "saver": "300", "sleep": "60", "theme": "dark"}
        self.was.update(has)
        self.is_ = dict(self.was)
        self.cut, self.beacons = False, 0                  # the cable is out; times the beacon was set
        self.free, self.opened, self.open = 120000, 0, False
        self.asleep, self.touched, self.logged = False, self.clock.now, self.clock.now
        self.saver_at = self.clock.now - 4000 if saver_up else None    # when the saver came up
        self.locked, self.dead, self.slept = True, False, 0.0
        self.offs, self.commands, self.pins = 0, 0, 0
        self.gone_at = None              # when the sleep takes Wi-Fi away
        self.hold, self.stuck = False, []
        self.stops = 0                   # Ctrl+C pressed
        self.waiting, self.waited_for = lambda: True, True       # its port is still locked while it is put back
        self.looks = lambda key: None    # asked as a setting is about to change

    def put(self, line):
        """Out of the port, or kept in it until the board writes again."""
        if self.hold:
            self.hold = False
            self.stuck.append(line)
        else:
            self.out += self.stuck + [line]
            self.stuck = []

    def say(self, line, after=0.0):
        self.later.append((self.clock.now + after, line))

    def tick(self):
        now = self.clock.now
        if self.dead:
            return
        if now - self.logged >= 30:
            self.logged = now
            self.put("[wdt] up=99s frames=9 worst=%dms heap=%d min=%d ctx='Launcher'"
                            % (1352 if self.offs else 836, self.free, self.free - 30000))
        # As AppRuntime.cpp does: a saver that is up looks at nothing but
        # saver-then-sleep, and no command but opening a game is a touch.
        dark = False
        if not self.asleep and self.saver_at is not None:
            dark = self.is_["idle"] == "saver-then-sleep" and now - self.saver_at > float(self.is_["sleep"])
        elif not self.asleep and now - self.touched > float(self.is_["saver"]):
            dark = self.is_["idle"] == "sleep"
            self.saver_at = None if dark else now
        if dark and self.fault != "awake":
            self.asleep, self.slept, self.saver_at = True, now, None
            self.put("[display] sleep #1 at 5ms")
            if self.fault != "no network":
                self.say("[wifi] station stopped", 300)
                self.gone_at = now + 300
        for line in [line for at, line in self.later if at <= now]:
            self.put(line)
        self.later = [(at, line) for at, line in self.later if at > now]

    def close(self):
        pass

    def again(self):
        """Its port opened anew."""
        if self.fault == "cable gone":
            raise OSError("no such port")
        self.cut, self.out = False, []
        return self

    def readline(self):
        self.tick()
        if self.cut:
            raise OSError("the device is not there")
        return self.out.pop(0) if self.out else None

    def restart(self):
        self.later = []
        self.say("rst:0x1 (POWERON_RESET)", 0.2)
        self.say("[boot] board=E32R28T-1 rot=1", 0.4)
        self.open = False

    def write(self, text):
        words = text.split()
        if self.cut:
            raise OSError("the device is not there")
        if self.dead or not words:       # the console says nothing to an empty line
            return
        self.commands += words[0] != "identify"
        self.hold = self.fault == "holds" and self.commands % 7 == 0 and words[0] != "identify"
        if words[0] == "unlock":
            self.pins += 1
            self.locked = words[1] != PIN
            self.say("err pin wrong" if self.locked else 'ok unlocked="120"')
        elif words[0] == "lock":
            self.locked = True
            self.say('ok locked="1"')
        elif words[0] == "identify":
            self.say('ok v="1" device="R28T-9F3A2C71" board="%s" version="5.17.0+e32r28t1" build="dev @ 1a2b3c4"' % self.name)
        elif words[0] == "power":
            self.say('ok source="gauge" state="%s"' % ("Asleep W" if self.asleep else "Bright 80"))
        elif words[0] == "get":
            self.say('ok key="%s" value="%s" values="..."' % (words[1], self.is_[words[1]]))
        elif self.locked:
            self.say("err locked")
        elif words[0] == "set":
            self.set(*words[1:])
        elif words[0] == "wasm":
            self.wasm(words[1:])

    def ctrl_c(self):
        self.stops += 1
        run.STOP.clear()
        _thread.interrupt_main()
        run.STOP.wait(30)

    def set(self, key, value):
        if key == "nearby" and value == "on" and self.is_["beacon"] == "off":
            self.say("err refused the beacon is off")
            return
        if key == "beacon":
            self.beacons += 1
            self.cut = self.cut or (self.fault or "").startswith("cable") and self.beacons == 5
        if key == "beacon" and self.fault == "stopped" and self.beacons in (5, 6):     # in the step; being put back
            self.ctrl_c()
            if self.beacons == 6:
                time.sleep(1)                # a slow board, which main() has to wait for
                self.waited_for = self.waiting()
        if value != self.was[key]:
            self.looks(key)
        self.say('ok %s="%s"' % (key, value))
        if self.fault == "deaf" and key == "brightness":
            return
        self.is_[key] = value
        if key == "beacon" and value == "off":
            self.offs += 1                   # Nearby's own choice stays stored, as BoardFeedback.cpp leaves it
            self.say("[ble] advertising stopped", 0.1)
            if self.fault == "panic" and self.offs == 4:
                self.restart()
            if self.fault == "beacon leak":
                self.free -= 700
        if key == "beacon" and value == "on":
            self.say("[ble] advertising started as Braino-%s (31 byte payload)" % TAG, 0.1)

    def wasm(self, words):
        if not words:
            if self.fault != "no card":
                self.say('ok app="tapsquare" bytes="2670"')
            self.say('ok apps="1" where="/sd/apps"')
        elif words == ["stop"]:
            self.open = False
            if self.fault == "leak":
                self.free -= 120
            self.say("[wasm] heap after unload: free=%d min=9 largest=90000 stack_left=9" % self.free)
            self.say('ok stopped="yes"')
            if self.fault not in ("off the network", "no network") and not self.keeps:
                self.say("[time] wifi up, ip=%s rssi=-50" % ADDRESS, 2.0)
        elif self.fault == "stopped as refused":
            self.ctrl_c()
            self.say("err hidden tapsquare was not opened for the player using the console")
        elif self.fault == "not given":
            self.say("err hidden tapsquare was not opened for the player using the console")
        elif self.is_["wakelock"] == "on" and (self.asleep or self.saver_at is not None):
            self.say("err lockscreen tapsquare was not opened: hold the lock screen's button, then send this again")
        else:
            self.opened += 1
            self.open = True
            if self.fault == "stopped opening":
                self.ctrl_c()
            self.touched, self.saver_at = self.clock.now, None
            if self.asleep:
                self.asleep = False
                self.later = [(at, line) for at, line in self.later if "station stopped" not in line]
                self.say("[display] wake #1 at 9ms after 9ms, panel delay 120ms")
            if self.fault == "hangs" and self.opened == 20:
                self.dead = True
                return
            if self.fault == "stalls" and self.opened == 9:
                self.say("[wdt] STALL 900ms in 'wasm' (frames=9 heap=9), reboot at 12000ms")
            if self.keeps:
                self.kept()
            elif self.fault != "no network":
                self.say("[wifi] put away, heap %d -> %d" % (self.free, self.free + 34000))
            self.say("[wasm] heap before load: free=%d min=9 largest=91000 stack_left=9" % self.free)
            if not self.keeps:
                self.say("[wasm] heap wifi away: free=%d min=9 largest=99000 stack_left=9" % (self.free + 34000))
            self.say('ok running="tapsquare"', 0.2)

    def kept(self):
        away = self.gone_at is not None and self.clock.now >= self.gone_at
        self.gone_at = None
        if self.fault == "keeps, then not" and self.opened == 3:
            self.say("[wifi] put away, heap %d -> %d" % (self.free, self.free + 34000))
            return
        lost = self.fault == "keeps, lost" and self.opened >= 3
        lost = lost or self.fault == "keeps, lost at the end" and self.opened >= 6
        self.say("[wifi] kept on for the game, joined=%d" % (self.joined and not away and not lost))
        if self.fault == "keeps, stopped" and self.opened == 2:
            self.say("[wifi] station stopped", 1)
        if away and self.fault != "keeps, not back":     # joined while the game is still open
            self.say("[time] wifi up, ip=%s rssi=-50" % ADDRESS, 0.1)


def tried(fault, only=None, pin=PIN, saver_up=False, has=()):
    """(the board, its result, its log) of a run on a board with this fault."""
    pretend, log = Pretend(fault, saver_up, has=has), io.StringIO()
    opts = types.SimpleNamespace(only=only, commit=None, game="tapsquare", times=50, wifi_times=5, radio_times=10)
    board = run.Board(pretend, "E32R28T-1", pin, log, pretend.clock, pretend.again)
    return pretend, run.run_board(board, opts, say=lambda *a, **k: None), log.getvalue()


# A fault, the steps it must show in and the word it is called there.
FAULTS = (
    ("leak", "fifty", "broken: 4"),
    ("cable", "bluetooth", "broken: the cable (OSError)"),
    ("cable gone", "bluetooth", "broken: the cable (OSError); it did not answer afterwards; not put back: beacon (was off)"),
    ("beacon leak", "bluetooth", "broken: "),
    ("panic", "bluetooth", "broken: the board restarted"),
    ("off the network", "wifi", "broken: not on its network"),
    ("hangs", "fifty", "broken: no answer"),
    ("deaf", "settings", "broken: brightness"),
    ("awake", "sleep", "broken: the panel did not go to sleep"),
    ("no card", "wifi", "not tried: no card"),
    ("no card", "fifty", "not tried: no card"),
    ("no card", "sleep", "not tried: it went to sleep by itself; waking was not tried: no card"),
    ("no card", "long-sleep", "not tried: it went to sleep and put Wi-Fi away; waking was not tried: no card"),
    ("no network", "wifi", "not tried: Wi-Fi was not on"),
    ("no network", "long-sleep", "not tried: Wi-Fi was not put away"),
    ("not given", "fifty", "not tried: the player"),
    ("keeps, never joined", "wifi", "not tried: a network is set up, but"),
    ("keeps, lost", "wifi", "broken: Wi-Fi is kept on for the game, and the console was off its network at time 3"),
    ("keeps, lost at the end", "wifi", "broken: Wi-Fi is kept on for the game, and the console was off"),
    ("keeps, stopped", "wifi", "broken: Wi-Fi is kept on for the game, and the board said at time 2"),
    ("keeps, then not", "wifi", "broken: Wi-Fi was kept on for the game before"),
    ("keeps, not back", "long-sleep", "broken: not on its network"),
)


def refused(work, *args):
    """What a call that must exit says, or None when it does not."""
    try:
        work(*args)
    except SystemExit as why:
        return str(why)
    return None


def on_the_bench(wrong):
    """The PIN file and the locks, in a folder of their own."""
    ways = run.bench.lock_path
    with tempfile.TemporaryDirectory() as folder:
        run.bench.lock_path = lambda: os.path.join(folder, "shared", "gume-board.lock")
        os.mkdir(os.path.join(folder, "shared"))
        try:
            with tempfile.TemporaryDirectory() as apart:
                path = os.path.join(apart, "pins.txt")
                with open(path, "w", encoding="utf-8") as f:
                    f.write("# mine\ncom8 %s\n* 0000\n" % PIN)
                if run.pins(path, ["COM8", "COM9"]) != {"COM8": PIN, "COM9": "0000"}:
                    wrong.append("the PIN file is not read as a line a port")
                with open(path, "w", encoding="utf-8") as f:
                    f.write("COM8 %s\n" % PIN)
                if "COM9" not in (refused(run.pins, path, ["COM9"]) or ""):
                    wrong.append("a port the PIN file leaves out is not said")
                with open(path, "w", encoding="utf-8") as f:
                    f.write("COM8 %s7\n" % PIN)
                said = refused(run.pins, path, ["COM8"])
                if said is None or PIN in said:
                    wrong.append("a bad line of the PIN file is taken, or printed")
            for inside in (os.path.join(ROOT, "README.md"), os.path.join(folder, "pins.txt")):
                if "inside the repository" not in (refused(run.pins, inside, ["COM8"]) or ""):
                    wrong.append("a PIN file inside the repository is read")

            def take(*ports):
                with run.bench.port_locks(ports, "test"):
                    pass
            with run.board_lock():               # somebody builds
                if refused(take, "COM8"):
                    wrong.append("a build elsewhere keeps a board from being read")
                if refused(lambda: run.board_lock().__enter__()) is None:
                    wrong.append("two write a build at once")
            with run.bench.port_locks(["COM8"], "test"):
                if refused(take, "COM9"):
                    wrong.append("one port in use keeps another from being read")
                if refused(take, "COM7", "COM8") is None:
                    wrong.append("a port in use is taken")
            if os.listdir(os.path.join(folder, "shared")):
                wrong.append("a lock is left behind")
        finally:
            run.bench.lock_path = ways


def the_port(wrong):
    """The real Port, over a pyserial that is made up: a board that takes
    nothing in, and one that an opening would reset."""
    class Serial:
        write_timeout, dtr, rts = None, True, True

        def open(self):
            if self.dtr or self.rts:
                wrong.append("a port is opened with DTR or RTS high, which resets the board")

        def write(self, data):
            if not self.write_timeout:
                wrong.append("a board that takes nothing in is waited for without end")
            raise OSError("write timeout")       # pyserial's own is one

    was = sys.modules.get("serial")
    sys.modules["serial"] = types.SimpleNamespace(Serial=Serial)
    try:
        run.Port("COM8").write("identify\n")
    except OSError:
        pass
    finally:
        del sys.modules["serial"]
        if was is not None:
            sys.modules["serial"] = was


ESPTOOL = """import sys
with open(sys.argv[0] + "." + sys.argv[sys.argv.index("--port") + 1], "a") as f:   # two run at once
    f.write(" ".join(sys.argv[1:]) + "\\n")
print("Hash of data verified.")
"""


def as_typed(wrong):
    """main() itself, from the command line to the exit code. What is made up
    is the cable, what is plugged in, esptool, and where files are left.
    pyserial is an empty module: CI's Python has none, and nothing here may
    open a port."""
    names = {"COM8": "E32R28T-1", "COM9": "E32R40T"}
    faults, opened, boards, has = {}, [], {}, {}

    def port(name):
        opened.append(name)
        if name not in boards:
            boards[name] = Pretend(faults.get(name), name=names[name], has=has)
            boards[name].waiting = lambda: os.path.exists(os.path.join(
                os.path.dirname(run.bench.lock_path()), "gume-port-%s.lock" % name))
            boards[name].looks = lambda key: written_down(name, key)
        if boards[name].cut:
            raise OSError("no such port")
        return boards[name]

    def written_down(name, key):
        """A setting about to be changed is on the disk, for a window that is closed."""
        if '"%s"' % key not in left(run.left_path(names[name])):
            wrong.append("%s is changed before what it was is written down" % key)

    def left(path):
        return read(path) if os.path.exists(path) else ""

    def in_its_loop(name):
        return name in looping and os.path.exists(run.bench.esptool_py() + "." + name)      # once written

    def brought_back(py, esptool, name):
        if comes_back:
            looping.discard(name)
        return bool(comes_back)

    def query(py, name, seconds=0):
        if in_its_loop(name):
            return None
        return {"board": names[name], "device": "R28T-9F3A2C71"}

    looping, comes_back = set(), []
    bench, board = run.bench, run.Board
    with tempfile.TemporaryDirectory() as folder:
        at = lambda *parts: os.path.join(folder, *parts)
        for made in ("repo/shared", "build"):
            os.makedirs(at(made))
        for part, what in (("bootloader", bytes([0xE9]) + bytes(15)), ("partitions", b"p"), ("boot_app0", b"b"),
                           ("firmware", b"f")):
            for env in ("app", "app_e32r40t"):
                with open(at("build", "braino-%s-%s.bin" % (env, part)), "wb") as f:
                    f.write(what)
        for name, text in (("pins.txt", "* %s\n" % PIN), ("esptool.py", ESPTOOL)):
            with open(at(name), "w", encoding="utf-8") as f:
                f.write(text)
        instead = (
            (run, "KEPT", at("kept.json")), (run, "OUT", at("out")), (run, "Port", port),
            (run, "Board", lambda cable, name, pin, log, **more: board(cable, name, pin, log, cable.clock, **more)),
            (bench, "REGISTRY", at("registry.json")), (bench, "lock_path", lambda: at("repo", "shared", "gume-board.lock")),
            (bench, "pio_python", lambda: sys.executable), (bench, "esptool_py", lambda: at("esptool.py")),
            (bench, "list_ports", lambda py: [[name, "", ""] for name in names]), (bench, "query_board", query),
            (bench, "BOOT_WAIT_S", -5), (bench, "recover_rom_loop", brought_back),
            (bench, "listen", lambda py, name: "invalid header: 0xffffffff" if in_its_loop(name) else ""),
        )
        was = [(where, name, getattr(where, name)) for where, name, _ in instead]
        typed = sys.argv
        ctrl_c = signal.signal(signal.SIGINT, signal.default_int_handler)    # a shell's background job has none
        modules = {name: sys.modules.pop(name, None) for name in ("serial", "wasm_bench")}
        sys.modules["serial"] = types.ModuleType("serial")

        def main_of(*words):
            """(its exit code, all it printed)."""
            if "--put-back" not in words:
                boards.clear()
            out = io.TextIOWrapper(io.BytesIO(), encoding="utf-8")
            sys.argv = ["board_regression.py"] + list(words)
            try:
                with contextlib.redirect_stdout(out):
                    code = run.main()
            except (Exception, SystemExit, KeyboardInterrupt) as why:     # whatever ends it is what is looked for
                code = "%s, at line %d" % (repr(why), traceback.extract_tb(why.__traceback__)[-1].lineno)
            out.flush()
            return code, out.buffer.getvalue().decode("utf-8")

        def expect(what, code, words, *typed_words):
            got, text = main_of(*typed_words)
            if got != code or words not in text:
                bad = [line for line in text.splitlines() if "| broken |" in line][:2]
                wrong.append("%s ends with %s, not %s and %r. %s" % (what, got, code, words, " ".join(bad)))
            for secret in (PIN, "9F3A2C71", TAG, ADDRESS):
                if secret in text:
                    wrong.append("%s prints what names a console, a network or a PIN" % what)

        both = ("--ports", "COM8,COM9", "--pin-file", at("pins.txt"))
        results = at("out", "COM8-COM9", "results.json")
        try:
            for where, name, value in instead:
                setattr(where, name, value)
            expect("a first run", 0, "with nothing kept", *both)
            expect("a run that is kept", 0, "Kept in", *both, "--keep")
            expect("a run beside the kept one", 0, "beside 5.17.0", *both, "--build", at("build"))
            wrote = [line for name in names for line in left(at("esptool.py." + name)).splitlines()]
            if sorted(line.split("--port ")[1].split()[0] for line in wrote) != ["COM8", "COM9"]:
                wrong.append("a build is not written once on each board: %s" % wrote)
            for name in ("results.json", "report.md", "E32R28T-1.log", "E32R40T.log"):
                if not os.path.exists(at("out", "COM8-COM9", name)):
                    wrong.append("a run leaves no %s" % name)
            opened.clear()
            expect("--compare", 0, "beside 5.17.0", "--compare", results)
            if opened:
                wrong.append("--compare opens a board")
            run.KEPT = was[0][2]             # and with the file it really looks for
            code, _ = main_of("--compare", results)
            run.KEPT = at("kept.json")
            if code not in (0, 1):
                wrong.append("the program cannot look for its own kept figures: %s" % code)
            faults["COM9"] = "leak"
            before = left(run.KEPT)
            expect("a run with a fault", 1, "Not kept", *both, "--keep")
            if left(run.KEPT) != before:
                wrong.append("a run with a fault is kept")
            expect("one board beside a run's results", 1, "beside 5.17.0", "--ports", "COM8", "--pin-file",
                   at("pins.txt"), "--beside", results)

            # A lost cable: what was changed is known, and the next run does not take it for the board's own.
            one = ("--ports", "COM8", "--pin-file", at("pins.txt"))
            faults.clear()
            faults["COM8"] = "cable gone"
            expect("a run whose cable is lost", 1, "SETTINGS LEFT CHANGED on it: beacon (was off)", *one)
            said, _ = main_of(*one)
            if "beacon (was off)" not in str(said) or "--put-back" not in str(said):
                wrong.append("a run on a board with settings left changed goes on: %s" % said)
            boards["COM8"] = Pretend(name=names["COM8"])
            boards["COM8"].is_["beacon"] = "on"
            expect("--put-back", 0, "everything is as it was", *one, "--put-back")
            if boards["COM8"].is_ != boards["COM8"].was or not boards["COM8"].locked:
                wrong.append("--put-back leaves the board as the lost run did, or unlocked")
            expect("--put-back with nothing left", 0, "No earlier run", *one, "--put-back")

            # Ctrl+C, and again while the boards are put back; and as a game opens.
            for fault, beacon, times in (("stopped", "off", 2), ("stopped", "on", 2), ("stopped opening", "off", 1),
                                         ("stopped as refused", "off", 1)):
                faults["COM8"] = fault
                has["beacon"] = beacon
                expect("a run that is stopped", 1, "not tried | " + run.STOPPED, *both, "--keep")
                what = "Ctrl+C (%s, the beacon %s before)" % (fault, beacon)
                if left(run.KEPT) != before:
                    wrong.append("%s: the run is kept" % what)
                for name, pretend in boards.items():
                    if pretend.is_ != pretend.was or not pretend.locked or pretend.open:
                        wrong.append("%s leaves %s changed, unlocked or with a game open: %s" % (
                            what, name, {k: v for k, v in pretend.is_.items() if v != pretend.was[k]}))
                if "COM8" not in boards or boards["COM8"].stops != times:
                    wrong.append("%s was not tried %d times" % (what, times))
                elif not boards["COM8"].waited_for:
                    wrong.append("%s: the ports are let go while a board is being put back" % what)
                if [name for name in os.listdir(at("out")) if name.startswith("left-")]:
                    wrong.append("%s: a board that is as it was is still written down as changed" % what)
            has.clear()

            # Ctrl+C once the boards are done: as the ports are let go, and as the results are written.
            locks, write = bench.port_locks, run.write_json

            @contextlib.contextmanager
            def pressed_late(*args):
                with locks(*args):
                    yield
                    _thread.interrupt_main()

            def pressed_writing(path, what):
                if path == results:
                    _thread.interrupt_main()
                write(path, what)
            faults.clear()
            for where, name, late in ((bench, "port_locks", pressed_late), (run, "write_json", pressed_writing)):
                if os.path.exists(results):
                    os.remove(results)
                usual = getattr(where, name)
                setattr(where, name, late)
                try:
                    expect("a run with Ctrl+C after its last step", 0, "CLEAN", *both)
                finally:
                    setattr(where, name, usual)
                if not os.path.exists(results):
                    wrong.append("Ctrl+C after the last step, in %s, loses the results" % name)

            # The boot loop an E32R40T can be in after a write.
            faults.clear()
            for back, code, words in ((True, 0, "is in its boot loop after the write"), (False, 1, "plug them in again")):
                for name in names:
                    if os.path.exists(at("esptool.py." + name)):
                        os.remove(at("esptool.py." + name))
                looping.add("COM9")
                comes_back[:] = [True] if back else []
                expect("a board in its boot loop", code, words, *both, "--build", at("build"))
            if os.listdir(at("repo", "shared")):
                wrong.append("a run leaves a lock behind")
        finally:
            sys.argv = typed
            run.STOP.clear()
            signal.signal(signal.SIGINT, ctrl_c)
            for name, module in modules.items():
                sys.modules.pop(name, None)
                if module is not None:
                    sys.modules[name] = module
            for where, name, value in was:
                setattr(where, name, value)


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def main():
    wrong = []
    for words, path in SAID:
        if words not in read(path):
            wrong.append("%s no longer says %r, which the run waits for" % (path, words))
    for forms in EITHER:
        if not any(words in read(path) for words, path in forms):
            wrong.append("no file says any of %s" % ", ".join(repr(words) for words, _ in forms))
    for first, words, path in WITH:
        if first in read(path) and words not in read(path):
            wrong.append("%s no longer says %r, which the run waits for" % (path, words))

    pretend, good, log = tried(None)
    if any(said != "ok" for said in good["steps"].values()) or len(good["steps"]) != len(run.STEPS):
        wrong.append("a good board is not good: %s" % good["steps"])
    if set(good["figures"]) != set(run.FIGURES):
        wrong.append("a good board's figures are not those of FIGURES: %s"
                     % sorted(set(good["figures"]) ^ set(run.FIGURES)))
    text, clean = run.report({"E32R28T-1": good}, {"E32R28T-1": good})
    if not clean or "CLEAN: " not in text or "NOT CLEAN" in text:
        wrong.append("the same board twice is not clean")
    for what, secret in (("the PIN", PIN), ("a device id", "9F3A2C71"), ("an on-air tag", TAG), ("an address", ADDRESS)):
        if secret in log or secret in text:
            wrong.append("%s gets into the log or the report" % what)

    for fault, step, begins in FAULTS:
        pretend, result, _ = tried(fault)
        said = result["steps"][step]
        if not said.startswith(begins):
            wrong.append("a board with %r: %s says %r, not %r" % (fault, step, said, begins))
        if result["left"] != {k: pretend.was[k] for k, v in pretend.is_.items() if v != pretend.was[k]} and not pretend.dead:
            wrong.append("a board with %r: what is left changed is said to be %s" % (fault, result["left"]))
        if run.report({"E32R28T-1": result}, {})[1]:
            wrong.append("a board with %r comes out clean" % fault)
        if not pretend.dead and not pretend.cut and pretend.is_ != pretend.was:
            wrong.append("a board with %r keeps a setting of the run: %s"
                         % (fault, {k: v for k, v in pretend.is_.items() if v != pretend.was[k]}))
        if not pretend.dead and not pretend.cut and not pretend.locked:
            wrong.append("a board with %r is left unlocked" % fault)
    # The same faults where the beacon was on before the run, so that the run is what switched it off.
    for fault, left in (("cable", {}), ("panic", {}), ("cable gone", {"beacon": "on"})):
        pretend, result, _ = tried(fault, has={"beacon": "on"})
        gone = {k: pretend.was[k] for k, v in pretend.is_.items() if v != pretend.was[k]}
        if not result["steps"]["bluetooth"].startswith("broken") or result["left"] != left or gone != left:
            wrong.append("a board whose beacon was on, with %r: left changed %s, said %s" % (fault, gone, result["left"]))
    cable = tried("cable")[1]
    if [step for step, said in cable["steps"].items() if said != "ok"] != ["bluetooth"]:
        wrong.append("a cable that comes back costs more than its step: %s" % cable["steps"])
    for what, has in (("Nearby stored on and the beacon off", {"nearby": "on"}),
                      ("a saver of a minute and the lock screen", {"saver": "60"}),
                      ("the beacon and Nearby on", {"nearby": "on", "beacon": "on"})):
        pretend, result, _ = tried(None, has=has)
        if any(said != "ok" for said in result["steps"].values()) or pretend.is_ != pretend.was:
            wrong.append("a good board with %s is not good: %s" % (what, result["steps"]))
    if good["figures"]["game_free_away"] - good["figures"]["game_free"] != 34000:
        wrong.append("the memory a game gets is not read once Wi-Fi is away: %s" % good["figures"])
    if good["figures"].get("slowest_ms") != 1352:
        wrong.append("the slowest frame is not the most the board said: %s" % good["figures"].get("slowest_ms"))
    for fault, begins in ((None, "ok"), ("no card", "not tried: it went to sleep")):
        pretend, result, _ = tried(fault, only=["sleep", "long-sleep"], saver_up=True)
        if not all(said.startswith(begins) for said in result["steps"].values()):
            wrong.append("a good board found in its saver, %s: %s" % (fault or "with a card", result["steps"]))
        if pretend.is_ != pretend.was:
            wrong.append("a board found in its saver keeps a setting of the run")
    asked = "the run's own question"
    if asked not in run.report({"b": tried("no card")[1]}, {})[0].lower() or asked in text.lower():
        wrong.append("the report does not say, of a board with no card alone, what its slowest frame may be")
    pretend, stays, _ = tried("keeps")
    if any(said != "ok" for said in stays["steps"].values()) or {"join_ms", "wifi_gives"} & set(stays["figures"]):
        wrong.append("a good board that keeps Wi-Fi on for a game is not good: %s" % stays)
    text, clean = run.report({"b": stays}, {"b": good})
    if not clean or "Wi-Fi stays on while a card game is open" not in text:
        wrong.append("a board that keeps Wi-Fi on now is taken for one that was not measured")
    if run.report({"b": dict(stays, stays=False)}, {"b": good})[1]:
        wrong.append("a return that was timed last time and not now is not missed")
    pretend, held, _ = tried("holds")
    if any(said != "ok" for said in held["steps"].values()) or not held["held"]:
        wrong.append("a good board whose port holds lines back is not good: %s" % held)
    if "held a line back" not in run.report({"b": held}, {"b": good})[0] or good["held"]:
        wrong.append("the report does not say that a port held a line back, or says it of one that did not")
    pretend, result, _ = tried(None, pin="0001")
    if pretend.pins != 1 or "not tried: the PIN" not in result["steps"]["settings"]:
        wrong.append("a PIN that is refused is sent %d times: three lock the console" % pretend.pins)
    on_the_bench(wrong)
    the_port(wrong)
    as_typed(wrong)
    _, stalls, _ = tried("stalls")
    if run.report({"b": stalls}, {"b": good})[1]:
        wrong.append("a loop that stood still, and did not before, is not worse")

    def beside(**figures):
        return run.report({"b": dict(good, figures=dict(good["figures"], **figures))}, {"b": good})
    free = good["figures"]["idle_free"]
    if beside(idle_free=free - 5000)[1] or "worse" not in beside(idle_free=free - 5000)[0]:
        wrong.append("5 KB less free memory than the last version is not worse")
    if not beside(idle_free=free + 5000)[1] or "| better |" not in beside(idle_free=free + 5000)[0]:
        wrong.append("5 KB more free memory than the last version is not better")
    if beside(slowest_ms=1352 + 400)[1] or "the slowest frame" not in beside()[0]:
        wrong.append("a frame 0.4 s slower than the last version's is not worse, or is not in the table")
    if not beside(idle_free=free - 200)[1]:
        wrong.append("200 bytes less is called worse")
    if run.report({"b": good}, {"b": good, "c": good})[1]:
        wrong.append("a board that was tried last time and not now is not missed")
    if run.report({"b": dict(good, steps={"start": "ok"})}, {"b": good})[1]:
        wrong.append("steps left out are not missed")
    if run.report({}, {})[1]:
        wrong.append("no board at all is clean")

    if wrong:
        print("check_board_regression: %d problem(s)" % len(wrong))
        for line in wrong:
            print("  - " + line)
        return 1
    print("check_board_regression: OK -- a good board is clean, and %d faults are each called what they are" % len(FAULTS))
    return 0


if __name__ == "__main__":
    sys.exit(main())
