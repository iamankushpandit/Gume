#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Start an ESP32 image in Espressif's QEMU and check what it says and draws.

QEMU models the chip, its flash, its UARTs and a virtual RGB panel, and
nothing else on the board: no SPI display, no touch controller, no battery
sense, no SD card, no sound, no Wi-Fi and no Bluetooth. So this checks four
things, and claims nothing about the rest:

    python3 tools/esp32_qemu.py version
    python3 tools/esp32_qemu.py fetch [--dir ~/esp-qemu] [--install-libs]
    python3 tools/esp32_qemu.py load --env app dist/
    python3 tools/esp32_qemu.py load dist/braino-...-app-merged.bin
    python3 tools/esp32_qemu.py console --build .pio/build/qemu --expect-commit 1a2b3c4
    python3 tools/esp32_qemu.py storage --build .pio/build/qemu
    python3 tools/esp32_qemu.py walk --build .pio/build/qemu --shots walk/

`load` -- does the image start? A merged image, exactly the file a release
and the web installer publish, is written at 0x0 of an emulated flash of the
size its bootloader states, and the chip is started once with -no-reboot, so
the first reset ends the run. It passes only when the ROM has started the
second-stage bootloader and the APP has then printed its first line. Between
the two the bootloader reads the partition table and verifies the app in
app0, segment by segment, against the partition's bounds and the image's
checksum and SHA-256; an app that does not fit its partition (the 5.16.0
mistake: a 3.4 MB app behind a table that gave app0 3 MB) or a table that
does not parse makes it reset the chip instead, and QEMU stops.

The bootloader itself says nothing, on every board here:
framework-arduinoespressif32 builds it with CONFIG_BOOTLOADER_LOG_LEVEL_NONE,
so there is no "Loaded app" line to wait for. The first line after the ROM's
`entry 0x...` is therefore the app's own, and on every Braino image it is

    E (<ms>) esp_core_dump_flash: No core dump partition found!

printed by ESP-IDF's start-up, on UART0, before setup() runs: the Arduino
core keeps core dumps to flash switched on, and partitions.csv has no
core-dump partition (5.16.0 gave its 64 KB to the data files). It is printed
on UART0 even by a board whose Serial is its USB port (the FNK0104B), which
is why it and not Braino's own `[boot]` banner is the line. It is an error
level message only in ESP-IDF's eyes; here it is proof the app is running.
If a core-dump partition is ever put back, this line goes and `load` fails
saying so -- change APP_FIRST_LINE with it.

What a product image does after that line is not judged: QEMU has no ADC,
and a board with battery sense waits for a conversion that never ends until
the interrupt watchdog reboots it. That is a fact about QEMU, not the image.

`console` -- does Braino run? env:qemu is the console built against
include/emulator/esp32-qemu.h, which takes away what QEMU cannot answer. It
must boot with no crash and no reset, answer `identify` with this commit and
a +qemu version, answer `get`, `help` and `power`, and refuse `set` and
`profiles` until it is unlocked. Nothing is changed on it.

`storage` -- does Braino outlive its own data storage being full (issue 442)?
The players' records are files in 448 KB of a board's flash, and the ESP32's
file system divides by zero as it reports that there is no room. The same
env:qemu image is told on its second UART (QemuFiles.cpp) to write records as
the firmware does and to fill what is left. A record that has no room takes
the place of the one written longest ago; one that is kept already is written
again without costing another; and with the storage full to the last block,
the file system having said so, a record is refused, nothing kept before is
lost for it, and Braino answers. What was in the way gone, it is kept. It
says how long a write takes with 80 records there, and last the flash refuses
the end of a record: the one kept before must still be there, whole.

`walk` -- does every screen of Braino draw, and answer a press? The same
env:qemu image, started with no window, QEMU's machine protocol (QMP) on one
local port and its second UART on another. env:qemu draws with TFT_eSPI into
QEMU's virtual panel (include/emulator/esp32-qemu/QemuPanel.h) and reads its
touch from that second UART (QemuTouch.cpp): `tap X Y` presses the panel at
X,Y for a moment, and the firmware answers `done` once it has read the press
and the release. The walk skips the first-time setup as an owner may, opens
every game tile on every launcher page as Guest -- the dimmed ones open the
Compatibility screen, and their number must be what the image leaves out --
then becomes the administrator through the PIN pad (0000, every new
console's) and opens every system app. After each tile it looks once on the
splash and once after it, and goes Home -- by the player picker's Done on
Profiles, the one screen with no top bar -- each look a QMP screendump. A
tile is dimmed when the two looks are the same below the top bar, which is
the one part of a screen that changes by itself (tools/check_emulator_walk.py
walks a stand-in for the console to hold that). How long each tile took to
open and each Home to bring the launcher back is in the log, with the shortest
and the longest at the end: from the press being sent, and from the firmware
having read it, which is what the limits count. It
fails on a reset or a panic, on the watchdog's stall line (a frame past
Watchdog::STALL_WARN_MS, 3 s), on a screen the runtime logs as leaving heap
short (Watchdog::noteScreenLeft), on a panel of one colour, on a press of the
route that changed nothing, on a Home that did not come back to the page it
left, and on a count of tiles that is not the catalogue's. With --shots it
keeps every look as a PNG; CI keeps them with the run.

The chip's own watchdogs are off in every run (WATCHDOG_TIMERS says why). A
firmware that hangs is found by Braino's stall line, or by the time limit of
whatever the run was waiting for.

What it cannot see: the real panel's controller and SPI timing (TFT_eSPI's
own drawing is what runs, its last step is the model), resistive touch and
its calibration, sound, the radios, the SD card and the battery.

A panic is read to its end before a run fails, and the backtrace of each core
that gave one is said again with the failure. The addresses are read with the
firmware.elf of the same build:
`xtensa-esp32-elf-addr2line -pfiaC -e firmware.elf <addresses>`.

The emulator is Espressif's release named in QEMU_RELEASE, fetched from
GitHub with its SHA-256 checked. A new release is a change to those three
lines, and esp32-qemu.yml's cache is keyed on QEMU_RELEASE, so it follows.
"""

import argparse
import glob
import hashlib
import os
import queue
import re
import json
import shutil
import socket
import struct
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import urllib.request
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pack_release            # noqa: E402  (path set immediately above)

QEMU_RELEASE = "esp-develop-9.2.2-20261109"
QEMU_ASSET = ("qemu-xtensa-softmmu-esp_develop_9.2.2_20261109-"
              "x86_64-linux-gnu.tar.xz")
QEMU_SHA256 = "fbc3bffa9fa71192847969a627a584aabe2e86d85bed4902a096ff06c2b8a815"
QEMU_URL = ("https://github.com/espressif/qemu/releases/download/%s/%s"
            % (QEMU_RELEASE, QEMU_ASSET))
QEMU_BINARY = os.path.join("qemu", "bin", "qemu-system-xtensa")
# What the binary links against beyond a bare runner (Espressif's own list).
QEMU_RUNTIME_PACKAGES = ("libgcrypt20", "libglib2.0-0", "libpixman-1-0",
                         "libsdl2-2.0-0", "libslirp0")

# QEMU's machine for each chip pack_release.CHIP_IDS names. The C-series
# would be qemu-system-riscv32, a different download; no board here has one.
MACHINES = {"esp32": "esp32", "esp32s3": "esp32s3"}
# The chip's timer-group watchdogs, switched off in every run here (QEMU's own
# property; Espressif's QEMU notes give it). They count the host's time, and
# ESP-IDF's interrupt watchdog bites after 300 ms without a tick. A host that
# is busy elsewhere can keep QEMU from running that long, and then the
# watchdog is overdue as well as the tick: it panicked consoles whose two
# cores were both idle, or reset them without a word (issue 112). What they
# would have caught is still caught: Braino's own watchdog says STALL for a
# loop held past 3 s, and a chip that answers nothing fails on the time limit
# of whatever the run is waiting for.
WATCHDOG_TIMERS = {"esp32": "timer.esp32.timg", "esp32s3": "timer.esp32s3.timg"}
# The flash size field of the bootloader's header (byte 3, high nibble).
FLASH_MB = {0: 1, 1: 2, 2: 4, 3: 8, 4: 16}

ROM_BANNER = re.compile(r"^rst:0x[0-9a-f]+ \(")
ROM_ENTRY = re.compile(r"^entry 0x[0-9a-f]{8}$")
APP_FIRST_LINE = re.compile(
    r"^E \(\d+\) esp_core_dump_flash: No core dump partition found!$")
# Anything that says the chip did not get as far as it should. The ROM's
# complaints about the bootloader, and a panic from either stage.
TROUBLE = re.compile(r"invalid header|flash read err|Guru Meditation|"
                     r"abort\(\) was called|Rebooting\.\.\.|"
                     r"No bootable app")
# A panic's first line only names it. The registers and the backtrace of each
# core that has one come after it, then the reset that ends QEMU, all within a
# second; PANIC_SECONDS is for a chip that does not get that far.
PANIC = re.compile(r"Guru Meditation|abort\(\) was called")
PANIC_CORE = re.compile(r"\bcore +(\d)\b", re.IGNORECASE)
PANIC_SECONDS = 10

IDENTIFY = re.compile(r'^ok v="1" device="[^"]*" board="(?P<board>[^"]*)" '
                      r'version="(?P<version>[^"]*)" build="(?P<build>[^"]*)" '
                      r'built="[^"]*" chip="(?P<chip>[^"]*)"')
# What env:qemu must answer. Every command here only reads, or is refused.
READS = (
    ("get", re.compile(r'^ok \w+="')),
    ("help", re.compile(r'^ok commands="[^"]*\bidentify\b')),
    ("power", re.compile(r'^ok source="')),
    ("set sound off", re.compile(r"^err locked ")),
    ("profiles", re.compile(r"^err locked ")),
)

# The Arduino core's log stamp, "[  9421][E][Wire.cpp:499] ": milliseconds
# since boot, then the level and the place. Lines that differ only in it are
# the same line said again.
LOG_STAMP = re.compile(r"^\[\s*\d+\]")
# env:qemu's touch controller is never there, so every frame's poll logs the
# same I2C error, forty lines a second. Each line is still read and judged;
# after the first FOLD_AFTER in a row the log says how many more there were.
FOLD_AFTER = 3

LOAD_SECONDS = 60
CONSOLE_BOOT_SECONDS = 240
REPLY_SECONDS = 30


def die(message):
    sys.stderr.write("esp32_qemu: %s\n" % message)
    raise SystemExit(2)


def say(message):
    print(message, flush=True)


# ---- the emulator -------------------------------------------------------

def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def qemu_path(base):
    return os.path.join(base, "x", QEMU_BINARY)


def fetch(base, install_libs):
    """The emulator under base/x, from base/dl, downloading only if absent."""
    downloads = os.path.join(base, "dl")
    tarball = os.path.join(downloads, QEMU_ASSET)
    os.makedirs(downloads, exist_ok=True)
    if not os.path.isfile(tarball):
        say("Downloading %s" % QEMU_URL)
        partial = tarball + ".part"
        with urllib.request.urlopen(QEMU_URL, timeout=120) as reply, \
                open(partial, "wb") as handle:
            shutil.copyfileobj(reply, handle)
        os.replace(partial, tarball)
    else:
        say("Using %s" % tarball)
    found = sha256(tarball)
    if found != QEMU_SHA256:
        os.remove(tarball)
        die("%s has SHA-256 %s, expected %s; removed it"
            % (QEMU_ASSET, found, QEMU_SHA256))
    say("SHA-256 %s matches %s" % (found, QEMU_RELEASE))

    unpacked = os.path.join(base, "x")
    stamp = os.path.join(unpacked, "release.txt")
    current = open(stamp).read().strip() if os.path.isfile(stamp) else ""
    if current != QEMU_RELEASE or not os.path.isfile(qemu_path(base)):
        shutil.rmtree(unpacked, ignore_errors=True)
        os.makedirs(unpacked)
        with tarfile.open(tarball) as archive:
            if hasattr(tarfile, "data_filter"):
                archive.extractall(unpacked, filter="data")
            else:
                archive.extractall(unpacked)
        with open(stamp, "w") as handle:
            handle.write(QEMU_RELEASE + "\n")
        say("Unpacked into %s" % unpacked)

    missing = missing_libraries(qemu_path(base))
    if missing and install_libs:
        say("Missing on this machine: %s; installing %s"
            % (", ".join(missing), " ".join(QEMU_RUNTIME_PACKAGES)))
        subprocess.check_call(["sudo", "apt-get", "-o", "Acquire::Retries=3",
                               "update"])
        subprocess.check_call(["sudo", "apt-get", "-o", "Acquire::Retries=3",
                               "install", "-y", "--no-install-recommends"]
                              + list(QEMU_RUNTIME_PACKAGES))
        missing = missing_libraries(qemu_path(base))
    if missing:
        die("qemu-system-xtensa needs %s; install %s"
            % (", ".join(missing), " ".join(QEMU_RUNTIME_PACKAGES)))
    version = subprocess.run([qemu_path(base), "--version"],
                             stdout=subprocess.PIPE, universal_newlines=True)
    say(version.stdout.splitlines()[0] if version.stdout else "no version")


def missing_libraries(binary):
    result = subprocess.run(["ldd", binary], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, universal_newlines=True)
    return [line.split()[0] for line in result.stdout.splitlines()
            if "not found" in line]


# ---- the image ----------------------------------------------------------

def image_facts(data):
    """(chip, flash in MB) out of a merged image's bootloader header.

    The bootloader is where the chip's ROM looks for it -- 0x1000 on the
    ESP32, 0x0 on the S3 -- and pack_release.CHIP_IDS is the one table of
    that, so a header found at the other offset is an image that cannot boot.
    """
    for offset in (0x0, 0x1000):
        header = data[offset:offset + 16]
        if len(header) < 16 or header[0] != 0xE9:
            continue
        chip_id = header[12] | (header[13] << 8)
        if chip_id not in pack_release.CHIP_IDS:
            die("the bootloader at 0x%x is for chip id %d, which "
                "pack_release.CHIP_IDS does not know" % (offset, chip_id))
        chip, expected = pack_release.CHIP_IDS[chip_id]
        if expected != offset:
            die("the %s bootloader is at 0x%x, and its ROM reads it from 0x%x"
                % (chip, offset, expected))
        if chip not in MACHINES:
            die("QEMU_RELEASE has no machine for the %s" % chip)
        size = FLASH_MB.get(header[3] >> 4)
        if size is None:
            die("the bootloader states a flash size this tool does not know "
                "(0x%x)" % (header[3] >> 4))
        return chip, size
    die("no bootloader at 0x0 or 0x1000: not a merged image")


def merged_from_build(build_dir, out_path):
    """A merged image of a `pio run`'s build directory, as pack_release makes
    one for a release: same parts, same offsets, same esptool."""
    parts = {}
    for name in pack_release.PART_NAMES:
        parts[name] = (pack_release.boot_app0() if name == "boot_app0.bin"
                       else os.path.join(build_dir, name))
        if not os.path.isfile(parts[name]):
            die("%s has no %s -- build it first" % (build_dir, name))
    chip, offset = pack_release.chip_of(parts["bootloader.bin"])
    pack_release.merge(build_dir, parts, out_path, chip, offset)
    return out_path


def find_merged(path, env):
    if os.path.isfile(path):
        return path
    if not env:
        die("%s is a directory; say which environment with --env" % path)
    found = sorted(glob.glob(os.path.join(path, "*-%s-merged.bin" % env)))
    if len(found) != 1:
        die("expected one *-%s-merged.bin in %s, found %d"
            % (env, path, len(found)))
    return found[0]


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


class Qemu:
    """One run of the chip, its UART0 read line by line on a thread.

    With screen=True it also has the panel and the second UART: no window,
    QEMU's machine protocol on a port of its own (for screendump), and UART1
    on another, where env:qemu's touch takes its taps (QemuTouch.cpp).
    With reboots=True the chip starts again after a reset, as a board does,
    instead of QEMU ending there."""

    def __init__(self, binary, image, work, screen=False, reboots=False):
        with open(image, "rb") as handle:
            data = handle.read()
        self.chip, size_mb = image_facts(data)
        size = size_mb * 1024 * 1024
        if len(data) > size:
            die("%s is %d bytes, larger than the %d MB of flash its bootloader "
                "states" % (image, len(data), size_mb))
        # QEMU takes a flash image of exactly the chip's size; the rest of a
        # real chip's flash is erased, which reads as 0xFF.
        flash = os.path.join(work, "flash.bin")
        with open(flash, "wb") as handle:
            handle.write(data)
            handle.write(b"\xff" * (size - len(data)))
        self.command = [binary, "-nographic", "-no-reboot",
                        "-machine", MACHINES[self.chip],
                        "-drive", "file=%s,if=mtd,format=raw" % flash]
        self.qmp_port = self.taps_port = None
        if screen:
            self.qmp_port, self.taps_port = free_port(), free_port()
            self.command = [binary, "-display", "none", "-monitor", "none",
                            "-no-reboot", "-machine", MACHINES[self.chip],
                            "-drive", "file=%s,if=mtd,format=raw" % flash,
                            "-serial", "stdio",
                            "-serial", "tcp:127.0.0.1:%d,server=on,wait=off"
                            % self.taps_port,
                            "-qmp", "tcp:127.0.0.1:%d,server=on,wait=off"
                            % self.qmp_port]
        self.command += ["-global", "driver=%s,property=wdt_disable,value=true"
                         % WATCHDOG_TIMERS[self.chip]]
        if reboots:
            self.command.remove("-no-reboot")
        say("%s, %d MB of flash: %s" % (self.chip, size_mb, " ".join(self.command)))
        self.started = time.time()
        self.proc = subprocess.Popen(self.command, stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT)
        self.lines = queue.Queue()
        self.seen = []
        self.last_said = None
        self.repeats = 0
        self.judge = None
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for raw in iter(self.proc.stdout.readline, b""):
            self.lines.put(raw.decode("utf-8", "replace").rstrip("\r\n"))
        self.lines.put(None)

    def next_line(self, deadline):
        """The next line, "" if none came before the deadline, None if QEMU
        has stopped."""
        try:
            line = self.lines.get(timeout=max(0.05, min(0.5, deadline - time.time())))
        except queue.Empty:
            return ""
        if line is not None:
            self._take(line)
        return line

    def _take(self, line):
        self.seen.append(line)
        said = LOG_STAMP.sub("", line)
        if said == self.last_said:
            self.repeats += 1
            if self.repeats >= FOLD_AFTER:
                return
        else:
            self.fold_done()
            self.last_said = said
        say("%7.2f | %s" % (time.time() - self.started, line))

    def drain(self, fail_on=None):
        """Read whatever UART0 has said by now, never waiting; fail on a line
        that matches fail_on (the walk's judge, if none is given), or if QEMU
        has stopped."""
        fail_on = fail_on or self.judge
        while True:
            try:
                line = self.lines.get_nowait()
            except queue.Empty:
                return
            if line is None:
                fail("QEMU stopped: with -no-reboot that is the chip resetting")
            self._take(line)
            if fail_on is not None and fail_on.search(line):
                trouble(self, line, "the firmware said %r" % line)

    def note(self, kind, text):
        self.fold_done()
        self.last_said = None
        say("%7.2f %s %s" % (time.time() - self.started,
                             {"tap": "@", "shot": "#"}.get(kind, "-"), text))

    def fold_done(self):
        """Say how many times the last line came again unprinted."""
        if self.repeats >= FOLD_AFTER:
            say("        | (the line above %d more times)"
                % (self.repeats - FOLD_AFTER + 1))
        self.repeats = 0

    def type(self, text):
        self.fold_done()
        self.last_said = None
        say("%7.2f > %s" % (time.time() - self.started, text))
        self.proc.stdin.write((text + "\n").encode("ascii"))
        self.proc.stdin.flush()

    def stop(self):
        self.fold_done()
        if self.proc.poll() is None:
            self.proc.kill()
        self.proc.wait()


def connect(port, what, seconds=30):
    deadline = time.time() + seconds
    while True:
        try:
            return socket.create_connection(("127.0.0.1", port), timeout=5)
        except OSError:
            if time.time() > deadline:
                fail("could not reach QEMU's %s on port %d" % (what, port))
            time.sleep(0.2)


class Machine:
    """QEMU's machine protocol (QMP): only screendump is asked of it."""

    def __init__(self, port):
        self.sock = connect(port, "machine protocol")
        self.sock.settimeout(60)
        self.reader = self.sock.makefile("rb")
        self._reply()                                # the greeting
        self._ask({"execute": "qmp_capabilities"})

    def _reply(self):
        while True:
            line = self.reader.readline()
            if not line:
                fail("QEMU's machine protocol closed")
            message = json.loads(line.decode("utf-8"))
            if "event" not in message:
                return message

    def _ask(self, command):
        self.sock.sendall((json.dumps(command) + "\n").encode("utf-8"))
        reply = self._reply()
        if "error" in reply:
            fail("QEMU refused %s: %s" % (command["execute"], reply["error"]))
        return reply

    def screendump(self, path):
        """The panel as QEMU shows it, as a Frame. QEMU copies the firmware's
        view into its window first, so this is the latest drawing."""
        self._ask({"execute": "screendump", "arguments": {"filename": path}})
        return Frame.read_ppm(path)

    def close(self):
        self.sock.close()


class Frame:
    """One screendump: width, height and RGB bytes."""

    def __init__(self, width, height, rgb):
        self.width, self.height, self.rgb = width, height, rgb

    @staticmethod
    def read_ppm(path):
        with open(path, "rb") as handle:
            data = handle.read()
        fields, at = [], 0
        while len(fields) < 4:                       # P6, width, height, max
            while data[at:at + 1].isspace():
                at += 1
            start = at
            while not data[at:at + 1].isspace():
                at += 1
            fields.append(data[start:at])
        at += 1
        if fields[0] != b"P6" or fields[3] != b"255":
            fail("%s is not an 8-bit binary PPM" % path)
        width, height = int(fields[1]), int(fields[2])
        return Frame(width, height, data[at:at + width * height * 3])

    def colours(self, limit=3):
        """How many different colours, counting up to limit."""
        seen = set()
        for at in range(0, len(self.rgb), 3 * 7):    # every seventh pixel
            seen.add(self.rgb[at:at + 3])
            if len(seen) >= limit:
                break
        return len(seen)

    def differs(self, other, at_least=64, below=0):
        """True when more than at_least pixels are not the same, looking
        only at the rows from `below` down."""
        if other is None or (self.width, self.height) != (other.width, other.height):
            return True
        start = below * self.width * 3
        if self.rgb[start:] == other.rgb[start:]:
            return False
        changed = 0
        for at in range(start, len(self.rgb), 3):
            if self.rgb[at:at + 3] != other.rgb[at:at + 3]:
                changed += 1
                if changed > at_least:
                    return True
        return False

    def digest(self):
        return hashlib.sha256(self.rgb).hexdigest()[:12]

    def write_png(self, path):
        rows = b"".join(b"\x00" + self.rgb[y * self.width * 3:(y + 1) * self.width * 3]
                        for y in range(self.height))

        def chunk(kind, body):
            return (struct.pack(">I", len(body)) + kind + body
                    + struct.pack(">I", zlib.crc32(kind + body) & 0xffffffff))

        with open(path, "wb") as handle:
            handle.write(b"\x89PNG\r\n\x1a\n")
            handle.write(chunk(b"IHDR", struct.pack(">IIBBBBB", self.width,
                                                    self.height, 8, 2, 0, 0, 0)))
            handle.write(chunk(b"IDAT", zlib.compress(rows, 9)))
            handle.write(chunk(b"IEND", b""))


class Finger:
    """env:qemu's touch, on QEMU's second serial port (QemuTouch.cpp)."""

    def __init__(self, port, run):
        self.run = run
        self.sock = connect(port, "second serial port")
        self.sock.settimeout(0.2)
        self.pending = b""

    def _line(self, deadline):
        while b"\n" not in self.pending:
            if time.time() > deadline:
                return None
            try:
                got = self.sock.recv(256)
            except socket.timeout:
                self.run.drain()
                continue
            if not got:
                # What the console said last is why: a panic, most often.
                while time.time() < deadline and self.run.next_line(deadline) is not None:
                    pass
                fail("QEMU closed the second serial port: the console restarted")
            self.pending += got
        line, self.pending = self.pending.split(b"\n", 1)
        return line.decode("ascii", "replace").strip()

    def expect(self, wanted, seconds, what):
        deadline = time.time() + seconds
        while True:
            line = self._line(deadline)
            if line is None:
                no_answer("the touch did not say %r (%s) within %d s"
                          % (wanted, what, seconds))
            if line == wanted or line.startswith(wanted + " "):
                return line
            if line.startswith("err"):
                fail("the touch refused %s: %s" % (what, line))

    def tap(self, x, y, hold_ms=None):
        """Press at x,y and let go; return once the firmware read both."""
        x, y = int(x), int(y)
        command = ("hold %d %d %d" % (x, y, hold_ms) if hold_ms
                   else "tap %d %d" % (x, y))
        self.run.note("tap", command)
        self.sock.sendall((command + "\n").encode("ascii"))
        self.expect("ok", 10, command)
        self.expect("done", 30 + (hold_ms or 0) / 1000.0, command)

    def files(self, command, seconds=60):
        """One command of QemuFiles.cpp's; what it answered after its name."""
        self.run.note("files", command)
        self.sock.sendall((command + "\n").encode("ascii"))
        said = self.expect("ok " + command.split()[0], seconds, command)
        self.run.note("files", said)
        return said.split()[2:]

    def close(self):
        self.sock.close()


def wait_for(run, pattern, seconds, what, fail_on=TROUBLE):
    """The first line matching pattern, or die saying what did not happen."""
    deadline = time.time() + seconds
    while time.time() < deadline:
        line = run.next_line(deadline)
        if line is None:
            fail("QEMU stopped before %s: with -no-reboot that is the chip "
                 "resetting" % what)
        if not line:
            continue
        if pattern.search(line):
            return line
        if fail_on is not None and fail_on.search(line):
            trouble(run, line, "%r before %s" % (line, what))
    no_answer("%s did not come within %d s" % (what, seconds))


class Failed(Exception):
    pass


def fail(message):
    raise Failed(message)


def no_answer(message):
    """A time limit ran out with the chip still running. No chip watchdog
    ends such a run (WATCHDOG_TIMERS), so this is where a hang is found."""
    fail(message + ": the firmware hangs, or this machine is too busy to run it")


def backtraces(run, line):
    """Read what a panic says after `line`, its first, until the reset ends
    QEMU; the backtrace of each core that gave one."""
    core, found = "?", []
    deadline = time.time() + PANIC_SECONDS
    while line is not None and time.time() < deadline:
        named = PANIC_CORE.search(line)
        if named:
            core = named.group(1)
        if line.startswith("Backtrace:"):
            found.append("core %s: %s" % (core, line))
        line = run.next_line(deadline)
    return found


def trouble(run, line, message):
    """Fail for a line the firmware should not have said; for a panic, with
    where each core was."""
    fail("\n  ".join([message] + (backtraces(run, line) if PANIC.search(line) else [])))


def check_load(binary, image):
    """The ROM starts the bootloader once, and the app starts after it."""
    work = tempfile.mkdtemp(prefix="esp32-qemu-")
    run = None
    try:
        run = Qemu(binary, image, work)
        wait_for(run, ROM_BANNER, LOAD_SECONDS, "the ROM's boot banner")
        wait_for(run, ROM_ENTRY, LOAD_SECONDS,
                 "the ROM starting the second-stage bootloader")
        # From here only the app's line will do. A second ROM banner is the
        # bootloader resetting the chip because it found no app to start;
        # -no-reboot usually ends QEMU there instead.
        line = wait_for(run, APP_FIRST_LINE, LOAD_SECONDS,
                        "the app's first line, which only a verified app "
                        "prints (APP_FIRST_LINE)",
                        fail_on=re.compile(ROM_BANNER.pattern + "|"
                                           + TROUBLE.pattern))
        say("PASS: the bootloader found and verified the app in app0, and "
            "the app started: %s" % line)
        return True
    except Failed as why:
        say("FAIL: %s" % why)
        say("A bootloader that cannot load the app in app0 resets the chip "
            "without a word (it is built with no log output), so the run "
            "ends after the ROM's `entry` line. An app larger than app0 in "
            "partitions.csv, a partition table that does not parse, or a "
            "bootloader at the wrong offset all end this way.")
        return False
    finally:
        if run is not None:
            run.stop()
        shutil.rmtree(work, ignore_errors=True)


def ask(run, command, pattern, what):
    """Type a command until a reply matches; the console reads a line only
    once its loop is running, and a line typed before then is held. What else
    the firmware says meanwhile is judged as the rest of the run is."""
    deadline = time.time() + REPLY_SECONDS
    bad = run.judge or TROUBLE
    run.type(command)
    while time.time() < deadline:
        line = run.next_line(deadline)
        if line is None:
            fail("QEMU stopped while waiting for the reply to `%s`" % command)
        if line and bad.search(line):
            trouble(run, line, "%r while waiting for the reply to `%s`" % (line, command))
        if line and pattern.search(line):
            return line
    no_answer("no reply to `%s` (%s) within %d s" % (command, what, REPLY_SECONDS))


def check_console(binary, image, expect_commit):
    work = tempfile.mkdtemp(prefix="esp32-qemu-")
    run = None
    try:
        run = Qemu(binary, image, work)
        wait_for(run, APP_FIRST_LINE, LOAD_SECONDS, "the app's first line")
        wait_for(run, re.compile(r"^\[boot\] build="), CONSOLE_BOOT_SECONDS,
                 "Braino's boot banner")
        # Then identify, typed again every few seconds until the loop reads
        # it: the boot banner is printed before the first screen is set up.
        deadline = time.time() + CONSOLE_BOOT_SECONDS
        answer = None
        while answer is None and time.time() < deadline:
            run.type("identify")
            until = time.time() + 5
            while time.time() < until:
                line = run.next_line(until)
                if line is None:
                    fail("QEMU stopped before Braino answered identify")
                if line and TROUBLE.search(line):
                    trouble(run, line, "%r before Braino answered identify" % line)
                if line and IDENTIFY.search(line):
                    answer = IDENTIFY.search(line)
                    break
        if answer is None:
            no_answer("Braino did not answer identify within %d s"
                      % CONSOLE_BOOT_SECONDS)
        say("Braino answered: board=%s version=%s build=%s chip=%s"
            % (answer.group("board"), answer.group("version"),
               answer.group("build"), answer.group("chip")))
        if not answer.group("version").endswith("+qemu"):
            fail("its version %s is not a +qemu build"
                 % answer.group("version"))
        if expect_commit and not answer.group("build").endswith(
                "@ " + expect_commit):
            fail("it is build %s, not commit %s"
                 % (answer.group("build"), expect_commit))
        for command, pattern in READS:
            ask(run, command, pattern, pattern.pattern)
        # A last moment for anything still to go wrong, then the run ends.
        deadline = time.time() + 3
        while time.time() < deadline:
            line = run.next_line(deadline)
            if line is None:
                fail("QEMU stopped after the commands")
            if line and TROUBLE.search(line):
                trouble(run, line, "%r after the commands" % line)
        say("PASS: Braino booted in QEMU and answered identify, %s"
            % ", ".join(command for command, _ in READS))
        return True
    except Failed as why:
        say("FAIL: %s" % why)
        return False
    finally:
        if run is not None:
            run.stop()
        shutil.rmtree(work, ignore_errors=True)


# ---- the storage --------------------------------------------------------

# src/hal/DataRoom.h's: the blocks a new record leaves free.
STORAGE_RESERVE = 8
# Every record a board keeps of five players: test/host/data_room_test.cpp.
STORAGE_RECORDS = 80


# The most of the card watcher's 6 KB stack (WasmFilesEsp32.cpp) that checking
# a signature may take: the listing it was read from lies on that stack too.
SIGNATURE_STACK = 3072


def check_signature(port):
    """A card game's signature checked on the ESP32's own Mbed TLS, and what
    that takes (QemuSign.cpp)."""
    # The first time, the chip's own big-number unit is given its lock, which
    # stays; after that a check gives back all it took.
    first = None
    for _ in range(3):
        said = port.files("signature")
        cost = {name: int(value) for name, value in (word.split("=") for word in said[2:])}
        if said[:2] != ["1", "0"]:
            fail("a good signature was said to be %s and a changed one %s" % tuple(said[:2]))
        first = cost["left"] if first is None else first
    if cost["left"] != 0 or first > 512:
        fail("checking a signature kept %d bytes of heap the first time and %d the third" % (first, cost["left"]))
    if cost["stack"] > SIGNATURE_STACK:
        fail("checking a signature takes %d bytes of stack, and the card watcher has %d for it"
             % (cost["stack"], SIGNATURE_STACK))
    say("PASS: a signature is checked, and a changed one refused: %d bytes of heap while it does, "
        "%d kept after the first and none after that, %d of stack, %d ms in QEMU"
        % (cost["heap"], first, cost["stack"], cost["ms"]))

    # CardSign::Held: 0 no, 1 yes, 2 not known. Only the library saying that it
    # does not match may be a no; no memory, and a key of ours that is none, not.
    said = port.files("signature range")
    if said != ["0", "0", "0", "0", "2"]:
        fail("r and s out of range and a broken key were said to be %s" % " ".join(said))
    said = port.files("signature memory 0")
    of = int(said[2].split("=")[1])
    if said[:2] != ["1", "1"] or of < 1:
        fail("a good signature, its allocations counted, was said to be %s" % " ".join(said))
    # Thousands are for numbers; the few that are not, the random source's the
    # library seeds among them, each have an error of their own.
    other = {int(at) for at in said[3].split("=")[1].split(",")} if len(said) > 3 else set()
    if not other:
        fail("no allocation but for numbers was found, so the random source's is not tried")
    tried = sorted(set(range(1, min(of, 40) + 1)) | set(range(1, of + 1, max(1, of // 20))) | {of} | other)
    unknown = 0
    for at in tried:
        said = port.files("signature memory %d" % at)
        if "0" in said[:2]:
            fail("a good signature was called changed with no memory for allocation %d of %d" % (at, of))
        unknown += said[:2].count("2")
    if not unknown:
        fail("memory never ran out, so nothing was tried")
    say("PASS: a signature is never called changed for want of memory: %d of its %d allocations failed in turn, "
        "%d answers of %d were 'not known'" % (len(tried), of, unknown, 2 * len(tried)))


def check_storage(binary, image):
    """Fill the data storage of the console, and write once more."""
    work = tempfile.mkdtemp(prefix="esp32-qemu-")
    run = None
    try:
        run = Qemu(binary, image, work, screen=True)
        # Not WALK_TROUBLE: QEMU reads its flash many times slower than a board,
        # so one record on a busy machine can take longer than the 3 s the
        # watchdog complains after. A reset, a panic or its 12 s still fail.
        run.judge = TROUBLE
        wait_for(run, re.compile(r"^\[boot\] build="), CONSOLE_BOOT_SECONDS,
                 "Braino's boot banner")
        port = Finger(run.taps_port, run)
        port.expect("ready", CONSOLE_BOOT_SECONDS, "the touch's first read")

        def record(name, wanted):
            said = port.files("record " + name)
            if said[1] != wanted:
                fail("the record %s was %s, not %s" % (name, said[1], wanted))
            return int(said[2].split("=")[1])

        def there(**names):
            for name, wanted in names.items():
                name = name.replace("_", "-")
                if port.files("has " + name)[1] != str(int(wanted)):
                    fail("the record %s is %s" % (name, "gone" if wanted else "still there"))

        def fill(left):
            for _ in range(64):
                said = port.files("fill %d" % left)[0]
                if said == "full" or (left and int(said) <= left):
                    return said
            fail("the storage did not fill")

        for name in ("p0-first", "p0-second", "p1-third"):
            record(name, "kept")
        record("p0-first", "kept")           # so p0-second is the one untouched for longest

        # First what issue 442 is: the file system says that it is full, and
        # the console used to restart there.
        if fill(0) != "full":
            fail("the file system never said that it is full, so nothing was tried")
        record("p0-first", "refused")
        record("p2-new", "refused")
        there(p0_first=True, p0_second=True, p1_third=True, p2_new=False)
        ask(run, "identify", IDENTIFY, "identify")
        say("The storage was full to the last block, a record was refused with "
            "nothing lost, and Braino went on")

        port.files("empty")
        fill(STORAGE_RESERVE)
        record("p2-new", "kept")
        there(p0_second=False, p0_first=True, p1_third=True, p2_new=True)
        record("p2-new", "kept")
        there(p0_first=True, p1_third=True, p2_new=True)
        ask(run, "identify", IDENTIFY, "identify")
        say("A new record took the place of the one written longest ago, and "
            "no other's")

        # Five players with every record a board keeps of them.
        port.files("empty")
        names = ["p%d-r%02d" % (n % 5, n // 5) for n in range(STORAGE_RECORDS - 3)]
        for name in names:
            record(name, "kept")
        there(p0_first=True, p1_third=True, p2_new=True)
        took = sorted(record(name, "kept") for name in names[:9])
        say("With %d records kept, writing one again took %d ms, %d at the most, in "
            "QEMU: its flash is not a board's" % (STORAGE_RECORDS, took[4], took[-1]))

        # Last, because without the mend it is a record that is lost.
        said = port.files("cut p0-first")[1]
        if said != "refused":
            fail("a record whose end was not written was said to be %s" % said)
        there(p0_first=True)
        record("p0-first", "kept")
        ask(run, "identify", IDENTIFY, "identify")
        say("PASS: the record whose successor was cut short is whole still")
        check_signature(port)
        return True
    except Failed as why:
        say("FAIL: %s" % why)
        return False
    finally:
        if run is not None:
            run.stop()
        shutil.rmtree(work, ignore_errors=True)


# ---- the walk ------------------------------------------------------------

# What fails a walk, beyond TROUBLE: the watchdog saying the loop went quiet
# past Watchdog::STALL_WARN_MS (3 s). A reset or a panic ends QEMU itself.
WALK_TROUBLE = re.compile(TROUBLE.pattern + r"|^\[wdt\] STALL ")
HEAP_SHORT = re.compile(r"^\[heap\] '([^']*)' left (\d+) bytes short")

# The 320x240 landscape launcher of env:qemu's panel, from
# src/ui/LauncherLayout.cpp: a 48px header, a 32px pager row, 8px gaps, and
# GRID_WIDE's two columns of three rows beside the letter rail. Only the
# middle of each tile is pressed, and the tiles are 131x42, so the rail's
# width moving the right column a few pixels changes nothing. If the layout
# moves further than that, a tap opens nothing and the walk fails saying so.
TILE_CENTRES = ((73, 77), (212, 77), (73, 127), (212, 127), (73, 177), (212, 177))
PAGER_PREV = (45, 224)          # pagerPrevRect(): 8, screenH - 28, 74x24
PAGER_NEXT = (275, 224)         # pagerNextRect(): screenW - 82, screenH - 28, 74x24
TOP_BAR_HOME = (16, 15)         # topBarHomeRect(): 0, 0, 32 x TOP_BAR_HEIGHT
LAUNCHER_NAME = (145, 35)       # nameButton(): from x 123, on the lower row (pressCy()) at this width
# The rest were read off screendumps of env:qemu at 320x240, and each press
# must change the picture or the walk fails there and says which.
SETUP_LEAVE = (124, 221)        # the first-time setup's Leave setup, second of its four
SETUP_LEAVE_SURE = (80, 185)    # "Leave setup?" -> Leave setup, to the player picker
PICKER_DONE = (269, 222)        # the picker's Done, the administrator's alone: ProfileApp::doneRect()
# The picker on a new console, Guest in use: two places in one row, laid out by
# PlayerBubbles::place() at 320x240 with two signs beside the mark (frame()).
PICKER_ADMIN = (127, 125)       # place(0): the administrator, cell 95,98 65x73
PICKER_GUEST = (194, 125)       # place(1): Guest, cell 162,98 65x73
GUEST_NOTE_OK = (160, 206)      # PlayerBubbles::noteOk(): the sentence in one line, 110,190 100x32
PIN_ZERO = (160, 209)           # the PIN pad's 0: 0000 is every new console's
PIN_OK = (237, 209)

# How long to give a screen. A tile opens on its splash, SplashScreen::SHOW_MS
# (1.5 s), then the game; the walk looks once as soon as the splash is drawn,
# and once this long after that.
GAME_LOOK = 2.8
SETTLE = 1.0
# How long a tile has to start opening, and Home to bring the launcher back,
# before the walk says it did not. Looked at every POLL; QEMU runs as fast as
# the host lets it, so a busy runner is given time rather than a failure. A
# tile that has not opened by then is taken for an empty slot, which ends the
# walk with tiles unopened.
OPEN_WITHIN = 2.6
HOME_WITHIN = 4.0
# Home did nothing: how long the walk waits to say so. Only the player
# picker (Profiles) has no top bar and so no Home; its Done goes home.
NO_HOME_AFTER = 1.0
POLL = 0.25
# Two pictures within this many pixels of each other are the same screen: the
# header's clock may turn a minute between them.
SAME_SCREEN_PIXELS = 1500
# The top bar, include/BoardConfig.h's TOP_BAR_HEIGHT: the rows of a screen
# that change by themselves. Its clock turns a minute whenever it likes, its
# battery badge moves, and a notice takes the title's place.
TOP_BAR_ROWS = 30
# A console read that changes nothing, needs no PIN and is answered in one
# line, and that answer, BrainoApp::cmdGet()'s: what Walk.turn() asks.
TURN = "get sound"
TURN_REPLY = re.compile(r'^ok key="sound" value="')


def catalogue():
    """(game ids, ids env:qemu's image leaves out, system apps the
    administrator's launcher has), from the catalogue and platformio.ini."""
    import app_registry_parser
    import envs
    games = [app.id for app in app_registry_parser.playable_apps()]
    body = dict(envs.sections(envs.read_ini()))["qemu"]
    # Neither of the two entries card games add has a tile here: the `wasm`
    # one never has, and Expansions has none on a board with no card slot,
    # which env:qemu's profile is (WasmFiles::takesCards()).
    system = len(app_registry_parser.system_apps())
    out = set()
    match = re.search(r"^custom_games_out\s*=\s*\$\{esp32_games_out\.custom_games_out\}",
                      body, re.M)
    if match:
        section = re.search(r"^\[esp32_games_out\](.*?)(?=^\[|\Z)", envs.read_ini(),
                            re.M | re.S).group(1)
        line = re.search(r"^custom_games_out\s*=\s*(.+)$", section, re.M).group(1)
        out = {name.strip() for name in line.split(",") if name.strip()}
    return games, out, system


class Walk:
    """The screens of one boot, pressed through and photographed."""

    def __init__(self, run, shots):
        self.run = run
        self.shots = shots
        self.machine = Machine(run.qmp_port)
        self.finger = Finger(run.taps_port, run)
        self.scratch = os.path.join(tempfile.mkdtemp(prefix="esp32-qemu-shot-"), "s.ppm")
        self.screens = 0
        self.taken = []
        self.times = {"opening": [], "Home": []}
        # Every line is judged, while a tap is waited on as well as between.
        run.judge = WALK_TROUBLE

    def wait(self, seconds):
        """Let the firmware run, judging every line it says."""
        deadline = time.time() + seconds
        while time.time() < deadline:
            line = self.run.next_line(deadline)
            if line is None:
                fail("QEMU stopped: with -no-reboot that is the chip resetting")
            if line and WALK_TROUBLE.search(line):
                trouble(self.run, line, "the firmware said %r" % line)

    def turn(self):
        """Wait for the frame the firmware is in to end, so that what it was
        drawing is drawn. The loop reads the touch, then a line of the serial
        console, then draws: a first answer may come from the frame that read
        the touch, before it has drawn; the next comes after it has."""
        for _ in range(2):
            ask(self.run, TURN, TURN_REPLY, "a turn of the loop")

    def heap_short(self):
        """Each screen the runtime logged as leaving heap short, and by how
        much (Watchdog::noteScreenLeft). Any at all fails the walk."""
        found = []
        for line in self.run.seen:
            short = HEAP_SHORT.search(LOG_STAMP.sub("", line).lstrip())
            if short:
                found.append((short.group(1), int(short.group(2))))
        return found

    def look(self, name, keep=True):
        self.wait(0)
        frame = self.machine.screendump(self.scratch)
        self.run.note("shot", "%s %dx%d %s" % (name, frame.width, frame.height,
                                               frame.digest()))
        if frame.colours() < 2:
            fail("%s is one colour from edge to edge: nothing was drawn" % name)
        if keep and self.shots:
            frame.write_png(os.path.join(self.shots, "%03d-%s.png"
                                         % (len(self.taken), name)))
            self.taken.append(name)
        return frame

    def until(self, name, wanted, within):
        """Look every POLL until wanted(frame) or `within` seconds pass;
        the last frame, and when it was wanted or None."""
        deadline = time.time() + within
        while True:
            frame = self.look(name, keep=False)
            seen = time.time()
            if wanted(frame):
                return frame, seen
            if seen >= deadline:
                return frame, None
            self.wait(POLL)

    def timed(self, point):
        """Tap there; when it was sent, and when the firmware had read it."""
        sent = time.time()
        self.finger.tap(*point)
        return sent, time.time()

    def took(self, what, name, press, shown):
        """Log and keep how long a press took to show, up to the look that
        shows it: in all, and after the firmware had read it."""
        sent, read = press
        self.times[what].append((shown - sent, shown - read))
        self.run.note("-", "%s took %.2f s, %.2f of it after the press was read"
                      % (name, shown - sent, shown - read))

    def say_times(self):
        for what, limit in (("opening", OPEN_WITHIN), ("Home", HOME_WITHIN)):
            if self.times[what]:
                whole, after = zip(*self.times[what])
                say("%s, %d times: %.2f to %.2f s, %.2f to %.2f after the press was read "
                    "(limit %.1f)" % (what, len(whole), min(whole), max(whole),
                                      min(after), max(after), limit))

    def keep(self, frame, name):
        """Save a frame the walk is about to fail on, beside the others."""
        if self.shots:
            frame.write_png(os.path.join(self.shots, "%03d-%s.png"
                                         % (len(self.taken), name)))
            self.taken.append(name)

    def tap(self, point, then=SETTLE):
        self.finger.tap(*point)
        self.wait(then)

    def press(self, point, name, what):
        """Tap, look, and fail unless the picture changed: every step of the
        route to the launcher is a press that has to do something."""
        before = self.look(name + "-before", keep=False)
        self.tap(point)
        after = self.look(name)
        if not after.differs(before, SAME_SCREEN_PIXELS):
            fail("pressing %s at %d,%d changed nothing on the panel"
                 % (what, point[0], point[1]))
        return after

    def first_page(self):
        """Prev until the page stops turning: the launcher keeps the page it
        was left on."""
        frame = self.look("page-check", keep=False)
        for _ in range(20):
            self.tap(PAGER_PREV)
            after = self.look("page-check", keep=False)
            if not after.differs(frame, SAME_SCREEN_PIXELS):
                return
            frame = after
        fail("Prev did not reach the launcher's first page in 20 presses")

    def walk_pages(self, who, first_page=0):
        """Every tile of every page from first_page: open it, look at it, go
        Home. Returns how many opened, and how many were dimmed: those open
        the Compatibility screen, which does not change after it is drawn but
        for its top bar, where a game's splash gives way to the game."""
        opened = dimmed = 0
        self.first_page()
        page = 0
        for _ in range(first_page):
            self.tap(PAGER_NEXT)
            page += 1
        while True:
            home = self.look("%s-page%d" % (who, page))
            for slot, centre in enumerate(TILE_CENTRES):
                press = self.timed(centre)
                name = "%s-p%ds%d-open" % (who, page, slot)
                _, opening = self.until(
                    name, lambda f: f.differs(home, SAME_SCREEN_PIXELS),
                    OPEN_WITHIN)
                if opening is None:
                    # An empty slot: the games' last page ends short.
                    self.run.note("-", "page %d slot %d is empty" % (page, slot))
                    break
                self.took("opening", name, press, opening)
                # That look may have caught it half drawn; this one does not.
                self.turn()
                first = self.look(name, keep=False)
                self.wait(GAME_LOOK)
                shown = self.look("%s-p%ds%d" % (who, page, slot))
                if not shown.differs(first, 0, below=TOP_BAR_ROWS):
                    dimmed += 1
                opened += 1
                self.screens += 1
                press = self.timed(TOP_BAR_HOME)
                name = "%s-p%ds%d-home" % (who, page, slot)
                back, at_once = self.until(
                    name, lambda f: not f.differs(home, SAME_SCREEN_PIXELS),
                    NO_HOME_AFTER)
                if at_once is None and not back.differs(shown, SAME_SCREEN_PIXELS):
                    # No top bar, so no Home: the player picker. Done.
                    self.run.note("-", "page %d slot %d has no Home; Done"
                                  % (page, slot))
                    press = self.timed(PICKER_DONE)
                back, home_again = self.until(
                    name, lambda f: not f.differs(home, SAME_SCREEN_PIXELS),
                    HOME_WITHIN)
                if home_again is None:
                    self.keep(back, name)
                    fail("Home from page %d slot %d did not come back to the "
                         "launcher's page %d in %.0f s" % (page, slot, page,
                                                          HOME_WITHIN))
                self.took("Home", name, press, home_again if at_once is None else at_once)
            else:
                self.tap(PAGER_NEXT)
                after = self.look("%s-page%d-next" % (who, page), keep=False)
                if not after.differs(home, SAME_SCREEN_PIXELS):
                    return opened, dimmed
                page += 1
                continue
            return opened, dimmed


def check_walk(binary, image, expect_commit, shots):
    work = tempfile.mkdtemp(prefix="esp32-qemu-")
    run = walk = None
    started = time.time()
    try:
        run = Qemu(binary, image, work, screen=True)
        wait_for(run, APP_FIRST_LINE, LOAD_SECONDS, "the app's first line")
        wait_for(run, re.compile(r"^\[boot\] build="), CONSOLE_BOOT_SECONDS,
                 "Braino's boot banner")
        walk = Walk(run, shots)
        walk.finger.expect("ready", CONSOLE_BOOT_SECONDS, "the touch's first read")
        walk.wait(SETTLE)
        answer = IDENTIFY.search(ask(run, "identify", IDENTIFY, "identify"))
        if expect_commit and not answer.group("build").endswith("@ " + expect_commit):
            fail("it is build %s, not commit %s" % (answer.group("build"), expect_commit))
        games, left_out, system = catalogue()

        # A new console opens on the first-time setup; leave it, as an owner
        # may, which ends at the player picker with Guest chosen.
        walk.look("setup")
        walk.press(SETUP_LEAVE, "setup-leave", "Leave setup")
        walk.press(SETUP_LEAVE_SURE, "picker", "Leave setup, on Leave setup?")
        walk.press(PICKER_GUEST, "guest-note", "Guest's bubble")
        walk.press(GUEST_NOTE_OK, "guest-launcher", "the note's OK")

        # Guest: every game, the dimmed ones included.
        opened, dimmed = walk.walk_pages("guest")
        if opened != len(games):
            fail("Guest's launcher opened %d tiles; the catalogue has %d games"
                 % (opened, len(games)))
        if dimmed != len(left_out):
            fail("%d tiles stood still after opening, the Compatibility screen's "
                 "way; env:qemu leaves out %d games (%s)"
                 % (dimmed, len(left_out), ", ".join(sorted(left_out))))

        # The administrator: the player's name opens the picker, and the PIN
        # is asked; then the system apps, on the pages after the games'.
        walk.press(LAUNCHER_NAME, "picker-again", "the player's name")
        walk.press(PICKER_ADMIN, "pin", "the administrator's row")
        for _ in range(4):
            walk.tap(PIN_ZERO, then=0.3)
        walk.press(PIN_OK, "admin-launcher", "the PIN pad's OK")
        game_pages = -(-len(games) // len(TILE_CENTRES))
        apps, _ = walk.walk_pages("admin", first_page=game_pages)
        if apps != system:
            fail("the administrator's launcher opened %d tiles after the games; "
                 "the registry has %d system apps with a tile" % (apps, system))
        walk.wait(SETTLE)
        short = walk.heap_short()
        if short:
            counted = {}
            for entry in short:
                counted[entry] = counted.get(entry, 0) + 1
            fail("screens left heap short: %s"
                 % ", ".join("%s %d bytes x%d" % (name, size, times)
                             for (name, size), times in counted.items()))
        walk.say_times()
        say("PASS: walked %d screens -- %d games as Guest (%d dimmed) and %d "
            "system apps as the administrator -- and kept %d pictures, in %.0f s"
            % (walk.screens, opened, dimmed, apps, len(walk.taken),
               time.time() - started))
        return True
    except Failed as why:
        if walk is not None:
            walk.say_times()
        say("FAIL: %s" % why)
        return False
    finally:
        if run is not None:
            run.stop()
        shutil.rmtree(work, ignore_errors=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="what", required=True)
    sub.add_parser("version", help="print the Espressif QEMU release used")
    for name in ("fetch", "load", "console", "storage", "walk"):
        each = sub.add_parser(name)
        each.add_argument("--dir", default=os.path.expanduser("~/esp-qemu"),
                          help="where the emulator is kept (dl/ and x/)")
        if name == "fetch":
            each.add_argument("--install-libs", action="store_true",
                              help="apt-get what the binary needs, if missing")
        if name == "load":
            each.add_argument("--env", help="the environment, when PATH is a "
                                            "directory of packed images")
            each.add_argument("path", help="a merged image, or a directory")
        if name in ("console", "storage", "walk"):
            source = each.add_mutually_exclusive_group(required=True)
            source.add_argument("--build", help="a `pio run -e qemu` build "
                                                "directory")
            source.add_argument("--image", help="a merged image of env:qemu")
        if name in ("console", "walk"):
            each.add_argument("--expect-commit",
                              help="the short commit identify must report")
        if name == "walk":
            each.add_argument("--shots", help="a folder to keep every screen "
                                              "the walk looked at, as PNG")
    args = parser.parse_args()

    if args.what == "version":
        print(QEMU_RELEASE)
        return 0
    base = os.path.abspath(os.path.expanduser(args.dir))
    if args.what == "fetch":
        fetch(base, args.install_libs)
        return 0
    binary = qemu_path(base)
    if not os.path.isfile(binary):
        die("no emulator at %s -- run `%s fetch` first"
            % (binary, os.path.basename(__file__)))
    if args.what == "load":
        return 0 if check_load(binary, find_merged(args.path, args.env)) else 1
    image = args.image
    work = None
    try:
        if args.build:
            work = tempfile.mkdtemp(prefix="esp32-qemu-merge-")
            image = merged_from_build(args.build,
                                      os.path.join(work, "qemu-merged.bin"))
        if args.what == "walk":
            if args.shots:
                os.makedirs(args.shots, exist_ok=True)
            return 0 if check_walk(binary, image, args.expect_commit, args.shots) else 1
        if args.what == "storage":
            return 0 if check_storage(binary, image) else 1
        return 0 if check_console(binary, image, args.expect_commit) else 1
    finally:
        if work:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
