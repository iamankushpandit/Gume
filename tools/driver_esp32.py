# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Braino on an ESP32: env:qemu's firmware in Espressif's emulator, pressed by
the gamepad and the finger that build has (include/emulator/esp32-qemu/) and
read from its two serial ports. tools/driver.py says what a driver is, and
tools/esp32_qemu.py fetches and starts the emulator.

The first port is the console every board has. The second is the emulator's
alone: a line pressed there is answered there, and the firmware says there
what is on its screen. `turn` waits on the second, because the two are read
apart and only one of them keeps the screen's words and the answer in order."""

from __future__ import annotations

import atexit
import os
import queue
import re
import shutil
import tempfile
import threading
import time
from pathlib import Path

import console_games
import esp32_qemu as emulator
from driver import ANSWER_WAIT, ARROWS, START_WAIT, Driver

# A key of the remote's, and the gamepad's key with that job
# (src/hal/ControlJobs.h, over the layout in include/emulator/esp32-qemu.h).
KEYS = {"up": "U", "down": "D", "left": "L", "right": "R", "ok": "A", "home": "B",
        "prev": "<", "next": ">", "tab": "M", "mute": "{", "lock": "}"}
# What the remote's Back presses where a screen has it (host/src/HostTftFocus.cpp).
BACK = ("Back", "Cancel", "Not now", "No deal")
RESET = re.compile(r"^rst:0x[0-9a-f]+ \(")
STALL = "[wdt] STALL "


def start(build: str) -> tuple[str, str]:
    """What Console starts from a `pio run -e qemu` folder or a merged image:
    the emulator, and the image. The emulator is the one `esp32_qemu.py fetch`
    keeps."""
    binary = emulator.qemu_path(os.path.expanduser("~/esp-qemu"))
    if not os.path.isfile(binary):
        raise SystemExit(f"no emulator at {binary}: run `python3 tools/esp32_qemu.py fetch` first")
    folder = tempfile.mkdtemp(prefix="esp32-image-")
    atexit.register(shutil.rmtree, folder, True)
    if os.path.isfile(build):        # a copy: what a console stores is written back to it
        return binary, shutil.copy(build, os.path.join(folder, "qemu-merged.bin"))
    return binary, emulator.merged_from_build(build, os.path.join(folder, "qemu-merged.bin"))


class Console(Driver):
    platform = "ESP32 (QEMU)"
    patience = 4
    dimmed = frozenset(console_games.esp32_left_out())
    cannot = {
        "phones": "an ESP32 board serves no page for phones to join",
        "theme": "only a phone's page is told the theme, and there is none",
        "panels": "the emulator has one panel, 320x240 and lying down",
        "stored": "the settings are in the chip's flash, which only the program reads",
        "second": "two emulators have no radio between them",
        "radios": "the emulated chip has no radio, and Braino stops at the first use of one",
        "sound": "the emulated chip plays no sound, so this build is a board with no speaker",
        "unlock": "a board's selector does not run on the lock screen, whose button is held with a finger",
    }

    def __init__(self, binary: str, image: str, log: Path | None = None):
        super().__init__()
        self.log = log.open("w", encoding="utf-8") if log else None
        self.pad_lock = threading.RLock()   # a test photographs while it presses
        self.image = image
        self.work = tempfile.TemporaryDirectory(prefix="esp32-driver-")
        self.answers: "queue.Queue[str]" = queue.Queue()
        self.resets = 0
        self.may_reset = True        # the first is the chip being switched on
        self.pictures = 0
        self.over = False
        self.run = emulator.Qemu(binary, image, self.work.name, screen=True, reboots=True)
        try:
            self.machine = emulator.Machine(self.run.qmp_port)
            self.pad = emulator.connect(self.run.taps_port, "second serial port")
            self.pad.settimeout(None)
            threading.Thread(target=self._console, daemon=True).start()
            threading.Thread(target=self._pad, daemon=True).start()
            self._expect("ready", START_WAIT)
        except emulator.Failed as why:
            self.kill()
            raise RuntimeError(f"{why}\n" + "\n".join(self.lines)) from None
        self.may_reset = False
        self.settle()

    # -------------------------------------------------------- the two ports
    def _console(self):
        while (line := self.run.lines.get()) is not None:
            if RESET.match(line):
                self.resets += 1
                if not self.may_reset:
                    self.bad.append("the chip reset: " + line)
            elif STALL in line:
                self.bad.append(line)
            self.hear(line)

    def _pad(self):
        with self.pad.makefile("rb") as said:
            for raw in said:
                line = raw.decode("utf-8", "replace").strip()
                if "[walk] {" in line:
                    self.hear(line)
                elif line:
                    self.answers.put(line)

    def _expect(self, wanted: str, limit: float = ANSWER_WAIT):
        end = time.monotonic() + limit
        while True:
            if self.stopped() is not None:
                raise RuntimeError(f"the program stopped ({self.stopped()})")
            try:
                line = self.answers.get(timeout=0.5)
            except queue.Empty:
                if time.monotonic() > end:
                    raise RuntimeError(f"the firmware did not say {wanted!r}") from None
                continue
            if line == wanted:
                return
            if line == "ready":      # said once a start, and restarts() waits for it
                self.answers.put(line)
                raise RuntimeError("the program started again")
            if line.startswith("err"):
                raise RuntimeError(f"the firmware would not: {line}")

    def _tell(self, line: str, done: bool = False, limit: float = ANSWER_WAIT):
        with self.pad_lock:
            self.pad.sendall((line + "\n").encode("ascii"))
            self._expect("ok " + line, limit)
            if done:
                self._expect("done", limit)

    # ------------------------------------------------------------- pressing
    def press(self, key: str, hold: float = 0.07):
        if key == "back":
            on = next((b["b"] for b in self.state["boxes"] if b["n"] in BACK), None)
            if on:
                self.tap((on[0] + on[2]) // 2, (on[1] + on[3]) // 2, 0.12)
                return
            key = "home"
        if key in ARROWS or hold <= 0.12:
            self._tell("key " + KEYS[key], done=True)
        else:
            self._tell("keydown " + KEYS[key])
            self.turn(2)
            time.sleep(hold)
            self._tell("keyup " + KEYS[key])
        self.turn(2)
        self.settle()

    def touch(self, x: float, y: float, hold: float = 0.12):
        w, h = self.size
        self.tap(min(w - 1, round(x * w)), min(h - 1, round(y * h)), hold)

    def tap(self, x: int, y: int, hold: float = 0.4):
        self._tell(f"hold {x} {y} {int(hold * 1000)}", done=True, limit=ANSWER_WAIT + hold)
        self.turn(2)
        self.settle()

    def command(self, text: str):
        self.run.proc.stdin.write((text + "\n").encode("utf-8"))
        self.run.proc.stdin.flush()

    def turn(self, times: int = 1):
        self.turns += times
        for _ in range(times):
            self._tell("turn")

    # ---------------------------------------------------- pictures, the end
    def snap(self) -> Path | None:
        """The panel between two frames: the firmware draws straight on it,
        so a picture taken while it does is of half a screen."""
        with self.pad_lock:
            self.pictures += 1
            path = Path(self.work.name) / f"screen-{self.pictures}.ppm"
            self._tell("still")
            try:
                self.machine.screendump(str(path))
            finally:
                self._tell("go")
        return path

    def stopped(self) -> str | None:
        status = self.run.proc.poll()
        return None if status is None else f"the emulator ended, status {status}"

    def restarts(self, act):
        before, self.may_reset = self.resets, True
        try:
            act()
        except RuntimeError:
            pass                     # the press that does it never gets its answer
        self._expect("ready", START_WAIT)
        if self.resets == before:
            raise RuntimeError("the program did not start again")
        self.may_reset = False
        self.settle()

    def kill(self):
        self.run.stop()
        if not self.over:
            self.over = True
            self.work.cleanup()

    def stop(self) -> tuple[str | None, list[str]]:
        """A console is switched off and never ends its program: what can be
        wrong is that it had ended, or no longer answers."""
        wrong = self.stopped()
        if wrong is None:
            try:
                self.turn()
            except (RuntimeError, OSError) as why:
                wrong = str(why)
        self.run.stop()              # and what it stored is there for the next start
        if not self.over:
            shutil.copy(Path(self.work.name) / "flash.bin", self.image)
        self.kill()
        return wrong, list(self.lines)[-25:]
