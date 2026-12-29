# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Braino on Android: a test build of the app in Google's emulator, reached
over adb. tools/driver.py says what a driver is.

The app is the PC build's own program (host/), so its remote page and the
lines it says are the PC driver's; only the way to it differs. Its page's port
is brought here by `adb forward`. Its variables go into a file in the app's own
folder and its console over two pipes there (host/android/src/AndroidMain.cpp),
which only a test build for the emulator's processor opens. The picture is
Android's own screenshot and a finger is Android's own touch, so what is
looked at and touched is what the device shows. A tablet has no keys: the test
build alone takes a phone's (host/android/src/AndroidTestKeys.h), so that the
tests written for a remote find and press the controls here too. No ring is
drawn for them.

    tools/android_emulator.sh build/android-test    # the app, never kept
    python tools/walk_test.py build/android-test/braino-test.apk --on android"""

from __future__ import annotations

import atexit
import itertools
import queue
import shutil
import struct
import subprocess
import tempfile
import threading
import time
from pathlib import Path

import driver_pc
from driver import START_WAIT

PACKAGE = "io.github.iamankushpandit.braino"
ACTIVITY = f"{PACKAGE}/.BrainoActivity"
# In the app's folder, as the app: the two pipes first, then what it says
# until it ends, while what is typed here goes in.
BRIDGE = ("cd files; rm -f test-in test-out; mkfifo test-in test-out; echo bridge ready; "
          "exec 3<&0; cat <&3 >test-in 2>/dev/null & exec cat test-out")


def adb(*words: str, **more) -> subprocess.CompletedProcess:
    return subprocess.run(["adb", *words], check=True, capture_output=True, **more)


def start(apk: str) -> tuple[str, Path]:
    """What Console starts from the test build's APK: installed afresh, so the
    app has stored nothing yet."""
    subprocess.run(["adb", "uninstall", PACKAGE], capture_output=True)
    # -g grants what build.ps1 -Install grants: no dialog comes up over a test.
    adb("install", "-g", apk)
    adb("shell", "appops", "set", PACKAGE, "WRITE_SETTINGS", "allow")
    adb("shell", "settings", "put", "global", "window_animation_scale", "0")
    adb("shell", "settings", "put", "secure", "immersive_mode_confirmations", "confirmed")
    # The emulator starts on a Wi-Fi network of its own. The tests begin with a
    # console that is on none, as a new one is; its page is reached without it.
    adb("shell", "svc", "wifi", "disable")
    folder = Path(tempfile.mkdtemp(prefix="android-driver-"))
    atexit.register(shutil.rmtree, folder, True)
    return apk, folder


class Console(driver_pc.Console):
    platform = "Android (emulator)"
    tilts = True
    tablet = True
    cannot = {
        "panels": "the emulator has the one screen it was started with",
        "stored": "the settings are in the app's private folder",
        "second": "an emulator has no Bluetooth to hear another console by",
    }

    def __init__(self, binary: str, data: Path, log: Path | None = None):
        self.shots = itertools.count()
        self.env: dict = {}
        self.screen: tuple[int, ...] = ()
        super().__init__(binary, data, "", log=log)

    def launch(self, binary: str, env: dict) -> subprocess.Popen:
        self.env = dict(env)
        adb("shell", "am", "force-stop", PACKAGE)
        adb("forward", f"tcp:{self.port}", f"tcp:{self.port}")
        # The panel and the data folder are the device's to say. And the app
        # finds that it has asked to be the home screen (BrainoKiosk.java): the
        # question is Android's, lies over Braino and takes every finger.
        said = "".join(f"{key}={value}\n" for key, value in env.items()
                       if key.startswith("BRAINO_") and key not in ("BRAINO_PANEL", "BRAINO_DATA_DIR"))
        adb("shell", "-T", f"run-as {PACKAGE} sh -c 'mkdir -p files; cat > files/test-env; touch files/home-offered'",
            input=said.encode())
        proc = subprocess.Popen(["adb", "shell", "-T", f"run-as {PACKAGE} sh -c '{BRIDGE}'"],
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors="replace")
        if "bridge ready" not in proc.stdout.readline():
            raise RuntimeError("no way into the app's folder: it is not a debuggable test build")
        adb("shell", "am", "start", "-W", "-n", ACTIVITY)
        return proc

    def finger(self, x: float, y: float, hold: float):
        """A finger through Android's own input, as a player's comes: (x, y)
        is a pixel of the frame, which sits in the middle of the screen."""
        if not self.screen:
            said = adb("shell", "wm", "size").stdout.decode().split()[-1]
            self.screen = tuple(sorted((int(v) for v in said.split("x")), reverse=True))
        zoom = min(self.screen[0] // self.size[0], self.screen[1] // self.size[1])
        at = [str(round((whole - part * zoom) / 2 + spot * zoom))
              for whole, part, spot in zip(self.screen, self.size, (x, y))]
        adb("shell", "input", "swipe", *at, *at, str(int(hold * 1000)))
        self.turn(2)
        self.settle()

    def touch(self, x: float, y: float, hold: float = 0.12):
        self.finger(x * self.size[0], y * self.size[1], hold)

    def tap(self, x: int, y: int, hold: float = 0.4):
        self.finger(x, y, hold)

    def snap_again(self) -> Path | None:
        """Android's own picture of the whole screen, as a PPM."""
        raw = adb("exec-out", "screencap").stdout
        w, h = struct.unpack_from("<II", raw)
        dots = raw[len(raw) - 4 * w * h:]
        three = bytearray(3 * w * h)
        for at in range(3):
            three[at::3] = dots[at::4]
        path = self.data / f"screen-{next(self.shots)}.ppm"
        path.write_bytes(b"P6 %d %d 255\n" % (w, h) + three)
        return path

    snap = snap_again

    def restarts(self, act):
        """The app ends its process, and Android starts it again at once, as
        the app in front: it is another process that says so. Here it is
        started once more by hand, on two new pipes."""
        def process() -> str:
            return subprocess.run(["adb", "shell", "pidof", PACKAGE],
                                  capture_output=True, text=True).stdout.strip()
        ended, before = self.proc, process()
        try:
            act()
        except (RuntimeError, OSError):
            pass                     # the press that does it never gets its answer
        end = time.monotonic() + START_WAIT
        while process() == before:
            if time.monotonic() > end:
                raise RuntimeError("the app did not end to start again")
            time.sleep(0.2)
        if ended.poll() is None:
            ended.kill()
        self.says = queue.Queue()
        self.proc = self.launch("", self.env)
        threading.Thread(target=self._read, args=(self.proc, self.says), daemon=True).start()
        try:
            serving = self.says.get(timeout=START_WAIT)
        except queue.Empty:
            serving = None
        if serving != self.port:
            raise RuntimeError("started again, the app does not serve its page")
        self.turning = False
        self.remote = self.phone_kind(self.port)
        self.remote.sync()
        self.remote.pair()

    def kill(self):
        subprocess.run(["adb", "shell", "am", "force-stop", PACKAGE], capture_output=True)
        super().kill()

    def stop(self) -> tuple[str | None, list[str]]:
        """Android ends an app without asking it: what can be wrong is that it
        had ended by itself."""
        wrong, tail = self.stopped(), list(self.lines)[-25:]
        self.kill()
        return (f"the app ended by itself: {wrong}" if wrong else None), tail
