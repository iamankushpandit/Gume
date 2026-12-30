#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The walk's parts say what they cover, are all run, and are never dropped in silence.

tools/walk_test.py is a list of parts, each under `@part(covers=, needs=)`
(tools/walk_parts.py), run on a platform's emulator through its driver
(tools/driver.py). This starts no emulator. It fails on:

    - a part that covers a game or an app which is not in APP_REGISTRY;
    - a part nothing runs, and a part run past the runner, `do(...)`, which
      is what leaves out and says so;
    - a driver that lacks an ability without a reason, or lacks one that is
      not an ability, or does not do something every driver must;
    - a runner that would run a part its platform cannot, or keep quiet
      about one it left out: tried here on a stand-in for a platform.
"""

from __future__ import annotations

import ast
import contextlib
import importlib
import io
import sys
from pathlib import Path

import walk_parts
import walk_test
from app_registry_parser import playable_apps, system_apps
from driver import ABILITIES, Driver

TOOLS = Path(__file__).resolve().parent
EVERY_DRIVER = ("press", "touch", "tap", "command", "snap", "stopped", "restarts", "kill", "stop")
# Which ability each of those is for: a driver that lacks it need not do it.
FOR = {"press": "keys", "touch": "touch", "tap": "touch", "command": "cable",
       "snap": "picture", "restarts": "restart"}


def check_covers(problems: list[str]):
    known = {a.id for a in playable_apps()} | {a.id for a in system_apps()}
    for one in walk_parts.PARTS.values():
        for what in one.covers:
            kind, _, app = what.partition(":")
            if app and app not in known:
                problems.append(f"{one.name} covers {kind} {app!r}, which is not in APP_REGISTRY")


def check_all_run(problems: list[str], source: str):
    """Every part is named in a do(...), or is a @plays; none is called itself."""
    given, called = set(), {}
    for node in ast.walk(ast.parse(source)):
        if not isinstance(node, ast.Call):
            continue
        name = ast.unparse(node.func)
        if name in ("do", "walk.do", "self.do") and node.args:
            given.add(ast.unparse(node.args[0]).rpartition(".")[2])
        else:
            called.setdefault(name.rpartition(".")[2], node.lineno)
    played = {fn.__name__ for ways in walk_test.PLAYS.values() for fn in ways.values()}
    for name in walk_parts.PARTS:
        if name in called:
            problems.append(f"walk_test.py:{called[name]}: {name} is called past the runner; use do({name}, ...)")
        elif name not in given and name not in played:
            problems.append(f"{name} is a part and nothing runs it")


def drivers(problems: list[str]) -> list[type[Driver]]:
    for file in sorted(TOOLS.glob("driver_*.py")):
        importlib.import_module(file.stem)
    found = [d for d in Driver.__subclasses__() if d.__module__.startswith("driver_")]
    for d in found:
        if not d.platform:
            problems.append(f"{d.__module__}: the driver does not name its platform")
        for ability, why in d.cannot.items():
            if ability not in ABILITIES:
                problems.append(f"{d.platform}: cannot {ability!r}, which is not in ABILITIES")
            if not why.strip():
                problems.append(f"{d.platform}: cannot {ability!r}, and does not say why")
        for name in EVERY_DRIVER:
            if FOR.get(name) not in d.cannot and getattr(d, name) is getattr(Driver, name):
                problems.append(f"{d.platform}: the driver has no {name}()")
    return found


class Lame(Driver):
    platform = "a stand-in"
    cannot = {"phones": "it has no network"}


def check_runner(problems: list[str]):
    """A platform that lacks something is not given what needs it, and says so."""
    ran = []

    def plain():
        ran.append("plain")

    def group():
        ran.append("group")

    plain.part = walk_parts.Part("plain", "launcher", "keys")
    group.part = walk_parts.Part("group", "party", "keys phones")
    said = io.StringIO()
    with contextlib.redirect_stdout(said):
        do = walk_parts.Runner(Lame())
        do(plain)
        do(group)
        do.report()
    if ran != ["plain"]:
        problems.append(f"the runner ran {ran} on a platform with no phones, not the one part it can")
    if [name for name, _ in do.left_out] != ["group"] or said.getvalue().count("it has no network") != 2:
        problems.append("the runner left a part out and did not say so, there and at the end")


def main() -> int:
    problems: list[str] = []
    check_covers(problems)
    check_all_run(problems, (TOOLS / "walk_test.py").read_text(encoding="utf-8"))
    found = drivers(problems)
    check_runner(problems)
    if problems:
        print("The walk's parts and drivers:")
        for p in problems:
            print("  -", p)
        return 1
    print(f"{len(walk_parts.PARTS)} parts, each run and saying what it covers and needs; "
          f"drivers: {', '.join(sorted(d.platform for d in found))}")
    for d in sorted(found, key=lambda d: d.platform):
        out = [p.name for p in walk_parts.PARTS.values() if walk_parts.lacks(d, p.needs)]
        print(f"  {d.platform}: leaves out {', '.join(out) if out else 'nothing'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
