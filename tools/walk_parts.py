# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The parts a walk is made of: what each covers, what it needs, and a runner.

A part is one test, a function or a method of tools/walk_test.py's Walk, with

    @part(covers="app:settings", needs="keys controls")

above it. `covers` says what a fault in it would be a fault of, so that a
change can be tested by the parts it reaches (issue 307):

    game:<id>    one game            app:<id>    one system app
    games        every game          party       the group games
    a word of SHARED                 what every platform's screens stand on

`needs` names abilities of a platform (tools/driver.py, ABILITIES). A part
that needs one the platform lacks is not run, and the run says so with the
driver's own reason, there and again at its end: left out, never passed.
"""

from __future__ import annotations

import time

from driver import ABILITIES

SHARED = {
    "setup": "the first-time setup and its tour",
    "launcher": "the launcher: tiles, pages, letters, search, header",
    "players": "the player picker, the PIN, who may do what",
    "idle": "the screen saver, sleep and the lock screen",
    "cable": "the serial console",
    "storage": "what is stored, and what is gone after a reset",
    "notices": "notices",
    "selector": "the selector a remote or a d-pad moves",
    "opening": "a game's opening card, and Carry on?",
    "cards": "games from a card",
}

PARTS: dict[str, "Part"] = {}


class Part:
    def __init__(self, name: str, covers: str, needs: str):
        self.name, self.covers, self.needs = name, covers.split(), needs.split()
        for what in self.covers:
            if what not in SHARED and what not in ("games", "party") and \
                    not what.startswith(("game:", "app:")):
                raise ValueError(f"{name} covers {what!r}, which is no game, app or word of SHARED")
        for ability in self.needs:
            if ability not in ABILITIES:
                raise ValueError(f"{name} needs {ability!r}, which is not in ABILITIES")
        if not self.covers:
            raise ValueError(f"{name} does not say what it covers")


def part(covers: str, needs: str):
    """Make the function below a part."""
    def register(fn):
        PARTS[fn.__name__] = fn.part = Part(fn.__name__, covers, needs)
        return fn
    return register


def lacks(driver, needs) -> str | None:
    """Why `driver` cannot run what needs these, or None if it can."""
    missing = [a for a in needs if not driver.can(a)]
    return "; ".join(f"no {a}: {driver.cannot[a]}" for a in missing) or None


class Runner:
    """Runs parts, one after another, and keeps what it ran and left out."""

    def __init__(self, driver):
        self.driver = driver         # its kind decides; a walk changes consoles as it goes
        self.took: list[tuple[str, float]] = []
        self.left_out: list[tuple[str, str]] = []

    def __call__(self, fn, *args) -> bool:
        name = " ".join([fn.__name__, *(a for a in args if isinstance(a, str))])
        why = lacks(self.driver, fn.part.needs)
        if why:
            self.leave_out(name, why)
            return False
        began = time.monotonic()
        try:
            fn(*args)
        finally:
            self.took.append((name, time.monotonic() - began))
        return True

    def leave_out(self, name: str, why: str):
        if (name, why) not in self.left_out:
            self.left_out.append((name, why))
            print(f"  LEFT OUT {name}: {why}", flush=True)

    def never_asked(self):
        """Say which parts this run was not given: a shorter walk is not a
        walk that passed them."""
        seen = {name.split()[0] for name, _ in self.took + self.left_out}
        for name, one in PARTS.items():
            if name not in seen:
                self.leave_out(name, lacks(self.driver, one.needs) or "not asked for in this run")

    def report(self):
        print(f"\n{len(self.took)} parts run on {self.driver.platform}:")
        for name, seconds in self.took:
            print(f"  {seconds:7.1f} s  {name}")
        print(f"{len(self.left_out)} left out" + (":" if self.left_out else ""))
        for name, why in self.left_out:
            print(f"  {name}: {why}")
