# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Braino on a Raspberry Pi card image, in QEMU, over the serial console.
tools/driver.py says what a driver is.

tools/pi_qemu_smoke.sh boots the card and has the console's input and output
in a folder: `in`, a pipe that types on it, and `serial.log`, everything it
said. This reads and writes those two. The card is the one a person is given,
so it says nothing about its screen: what is played there is the console's own
commands, and the screens are the PC build's to test, which is the same
program (host/).

    tools/pi_qemu_smoke.sh <images folder>      # boots, asks, then plays this"""

from __future__ import annotations

import threading
import time
from pathlib import Path

from driver import Driver


def start(folder: str) -> tuple[Path]:
    """What Console takes: the folder pi_qemu_smoke.sh keeps its console in."""
    return (Path(folder),)


class Console(Driver):
    platform = "Raspberry Pi (QEMU)"
    cannot = {
        "keys": "the card is the one people are given, which does not say what a key did",
        "touch": "a Raspberry Pi is played on a television, which has no touch",
        "controls": "the card is the one people are given, which never says what is on its screen",
        "picture": "QEMU's Raspberry Pi has no display the card can draw on",
        "restart": "nothing on the serial console starts Braino again",
        "stored": "the settings are on the card QEMU is running from",
        "phones": "QEMU's Raspberry Pi has no Wi-Fi for a phone to join by",
        "theme": "only a phone's page is told the theme, and none can join",
        "panels": "there is no display, so no size to choose",
        "second": "QEMU's Raspberry Pi has no Bluetooth to hear another console by",
        "radios": "QEMU's Raspberry Pi has neither Wi-Fi nor Bluetooth",
        "sound": "QEMU's Raspberry Pi has no television to play sound on",
    }

    def __init__(self, folder: Path, log: Path | None = None):
        super().__init__()
        self.log = log.open("w", encoding="utf-8") if log else None
        self.typed = (folder / "in").open("w", encoding="utf-8")
        self.over = False
        said = (folder / "serial.log").open(encoding="utf-8", errors="replace")
        said.seek(0, 2)
        threading.Thread(target=self._read, args=(said,), daemon=True).start()

    def _read(self, said):
        part = ""
        while not self.over:
            part += said.read()
            *whole, part = part.split("\n")
            for line in whole:
                self.hear(line.strip("\r"))
            time.sleep(0.02)

    def command(self, text: str):
        self.typed.write(text + "\n")
        self.typed.flush()

    def stopped(self) -> str | None:
        return None                  # pi_qemu_smoke.sh watches the emulator itself

    def kill(self):
        self.over = True

    def stop(self) -> tuple[str | None, list[str]]:
        """The emulator is pi_qemu_smoke.sh's to end."""
        self.over = True
        return None, list(self.lines)[-25:]
