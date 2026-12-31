# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A Braino that dies on Android fails the tests there.

tools/driver_android.py plays the shared tests in Google's emulator. Android
starts a home app that died again, and a test that ends the app on purpose
(Reset device) takes its end for the restart, so a crash at such a moment
could end green. This crashes the app at each of them, and stops it once. On the emulator that
tools/android_emulator.sh started, with the app it built:

    python tools/android_crash_test.py build/android-test/braino-test.apk"""

from __future__ import annotations

import argparse
import sys

import driver
import driver_android
from driver import until


def signal(*names: str):
    """Signals to the app, sent as the app. Android allows that for these and
    not for KILL."""
    pid = driver_android.adb("shell", "pidof", driver_android.PACKAGE).stdout.decode().strip()
    sent = "; ".join(f"kill -{name} {pid}" for name in names)
    driver_android.adb("shell", f"run-as {driver_android.PACKAGE} sh -c '{sent}; true'")


def crashes():
    """As a bad pointer ends it. One that was stopped has to go on to die."""
    signal("SEGV", "CONT")


def main() -> int:
    args = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    args.add_argument("apk")
    program = driver_android.start(args.parse_args().apk)
    problems: list[str] = []

    def on_android(name: str, wants: str | None, act):
        """`act(console)` on the app started again, and what is found wrong by
        it or by stop(): nothing, or words with `wants` in them."""
        console = driver_android.Console(*program)
        try:
            try:
                act(console)
                wrong = console.stop()[0]
            except RuntimeError as why:
                wrong = str(why)
        finally:
            console.kill()
        good = wrong is None if wants is None else wants in (wrong or "")
        if not good:
            problems.append(f"{name}: {wrong!r}")
        print(f"  {name}: {wrong or 'nothing wrong'}{'' if good else '   <-- WRONG'}", flush=True)

    def nothing(console):
        if not console.ask(driver.TURN).startswith("ok"):
            problems.append(f"{driver.TURN} was answered {console.reply!r}")

    def after_the_last_answer(console):
        """And stop() looks while Android is still writing it down."""
        console.ask(driver.TURN)
        crashes()

    def long_after_it(console):
        """Another has been started by the time stop() looks."""
        console.ask(driver.TURN)
        crashes()
        if not until(lambda: console.pid not in console.process().split(), 60):
            problems.append("the app did not die of a crash")

    def hangs(console):
        console.ask(driver.TURN)
        signal("STOP")

    def while_nobody_asks(console):
        crashes()
        if not until(lambda: console.stopped() is not None, 60):
            problems.append("a crash with nothing asked is not seen")

    on_android("runs to the end", None, nothing)
    on_android("crashes after the last answer", "ended by itself", after_the_last_answer)
    on_android("crashed a while ago", "ended by itself", long_after_it)
    on_android("crashes while nobody asks", "ended by itself", while_nobody_asks)
    driver.ANSWER_WAIT = 10.0        # nobody will answer: a minute of waiting says no more
    on_android("hangs after the last answer", "no longer answers", hangs)
    driver.ANSWER_WAIT = 60.0
    on_android("crashes when it was to start again", "crashed instead", lambda console: console.restarts(crashes))

    for p in problems:
        print("android_crash_test:", p)
    print("android_crash_test:", "FAILED" if problems else "a Braino that dies on Android is always seen")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
