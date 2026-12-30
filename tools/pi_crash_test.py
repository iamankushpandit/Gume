# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A Braino that dies on a Raspberry Pi card fails the card's tests.

tools/driver_pi.py plays the shared tests on the card in QEMU, where the
card's own init starts a Braino that died again within seconds: the new one
answers, and a run could end as if nothing had happened. This starts the PC
build as the card does -- `braino-run`'s line on the console, the program, and
again when it ends -- behind the same two files, and kills it at each moment
a crash could go unseen. In Linux or WSL:

    python3 tools/pi_crash_test.py build/walk/braino"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

import driver
import driver_pi
from driver import until


class Card:
    """A folder as pi_qemu_smoke.sh keeps it, and Braino behind it as init and
    braino-run keep it: started, and started again whenever it ends."""

    def __init__(self, binary: Path, folder: Path, respawns: bool = True):
        self.folder, self.binary, self.respawns = folder, binary, respawns
        self.over, self.starts = False, 0
        os.mkfifo(folder / "in")
        # Held open both ways, as the script holds it: a program started again
        # goes on reading where the last one stopped.
        self.typed = os.open(folder / "in", os.O_RDWR)
        self.said = (folder / "serial.log").open("ab", buffering=0)
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("BRAINO_")}
        self.env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                        BRAINO_DATA_DIR=str(folder / "data"), BRAINO_WIFI_IFACE="no-radio")
        self.start()
        threading.Thread(target=self._init, daemon=True).start()

    def start(self):
        self.said.write(driver_pi.STARTING.encode() + b" (self-test: ...)\n")
        self.starts += 1
        self.proc = subprocess.Popen([self.binary], stdin=self.typed, stdout=self.said,
                                     stderr=subprocess.STDOUT, env=self.env)

    def _init(self):
        while not self.over:
            self.proc.wait()
            if self.over or not self.respawns:
                return
            self.start()

    def answers(self, times: int = 1) -> bool:
        """As the script waits: `identify`, `times` over, until one answer."""
        os.write(self.typed, b"identify\n" * times)
        log = self.folder / "serial.log"
        return until(lambda: b'ok v="1" device=' in log.read_bytes(), 120)

    def dies(self):
        """The program is killed, with not a word said, as the kernel kills one."""
        died = self.proc
        died.kill()
        died.wait()

    def end(self):
        self.over = True
        self.proc.kill()
        self.proc.wait()
        self.said.close()
        os.close(self.typed)


def main() -> int:
    args = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    args.add_argument("binary", type=Path)
    binary = args.parse_args().binary.resolve()
    problems: list[str] = []

    def on_a_card(name: str, wants: str | None, act, respawns: bool = True, asked: int = 1):
        """`act(card, console)` on a new card, and what stop() says after it:
        nothing wrong, or words with `wants` in them."""
        with tempfile.TemporaryDirectory(prefix="pi-card-") as folder:
            card = Card(binary, Path(folder), respawns)
            try:
                if not card.answers(asked):
                    raise SystemExit(f"{name}: the program never answered:\n"
                                     + (Path(folder) / "serial.log").read_text(errors="replace")[-2000:])
                console = driver_pi.Console(*driver_pi.start(folder))
                act(card, console)
                wrong, _ = console.stop()
                good = wrong is None if wants is None else wants in (wrong or "")
                if not good:
                    problems.append(f"{name}: stop() says {wrong!r}")
                print(f"  {name}: {wrong or 'nothing wrong'}{'' if good else '   <-- WRONG'}", flush=True)
            finally:
                card.end()

    def nothing(card, console):
        if not re.match(r"ok .*sound", console.ask("get sound")):
            problems.append(f"get sound was answered {console.reply!r}")

    def in_a_command_nobody_checks(card, console):
        console.command("lock")
        card.dies()
        # The next question waits for the new one's start, not for its answer.
        if console.ask("get sound") and console.stopped() is None:
            problems.append("a new Braino's answer was taken for the old one's")

    def after_the_last_answer(card, console):
        console.ask("get sound")
        card.dies()

    def long_before_the_end(card, console):
        card.dies()
        if not until(lambda: card.starts == 2 and console.stopped() is not None, 60):
            problems.append("a crash with nothing asked is not seen")

    on_a_card("runs to the end", None, nothing)
    on_a_card("six identifies still to be answered", None, nothing, asked=6)
    on_a_card("dies in a command nobody checks", "it died", in_a_command_nobody_checks)
    on_a_card("dies after the last answer", "it died", after_the_last_answer)
    on_a_card("dies while nobody asks", "it died", long_before_the_end)
    driver.ANSWER_WAIT = 5.0         # nobody will answer: a minute of waiting says no more
    on_a_card("dies and is not started again", "no longer answers", after_the_last_answer, respawns=False)

    for p in problems:
        print("pi_crash_test:", p)
    print("pi_crash_test:", "FAILED" if problems else "a Braino that dies on the card is always seen")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
