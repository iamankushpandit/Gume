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
    - a part that asks its driver for an ability it does not say it needs,
      itself or through a function it calls;
    - a part nothing runs, and a part run past the runner, `do(...)`, which
      is what leaves out and says so;
    - a part a platform with one console (--on) could run and no --on walk
      ever runs, unless one_console() leaves it out by name;
    - a driver that lacks an ability without a reason, or lacks one that is
      not an ability, or does not do something every driver must;
    - a walk that ends well with nothing run: an --only section, or a game
      named by --play that is opened and not played (tried on stand-ins);
    - a runner that would run a part its platform cannot, or keep quiet
      about one it left out: tried here on a stand-in for a platform.
"""

from __future__ import annotations

import argparse
import ast
import contextlib
import importlib
import io
import sys
import types
from pathlib import Path

import walk_parts
import walk_test
from app_registry_parser import playable_apps, system_apps
from driver import ABILITIES, Driver

TOOLS = Path(__file__).resolve().parent
EVERY_DRIVER = ("press", "touch", "tap", "command", "snap", "stopped", "restarts", "kill", "stop",
                "phone", "ground")
# Which ability each of those is for: a driver that lacks it need not do it.
FOR = {"press": "keys", "touch": "touch", "tap": "touch", "command": "cable",
       "snap": "picture", "restarts": "restart", "phone": "phones", "ground": "theme"}
# What a test calls on its driver, and the ability that asks for. Not turn()
# or settle(): they need the cable, which no driver may lack.
ASKS = {"press": "keys", "touch": "touch", "tap": "touch", "ask": "cable", "command": "cable",
        "snap": "picture", "glass": "picture", "restarts": "restart", "phone": "phones", "ground": "theme"}


def tests_can(node) -> set[str]:
    """The abilities an `if` asks its driver about, with .can("x")."""
    return {c.args[0].value for c in ast.walk(node) if isinstance(c, ast.Call)
            and ast.unparse(c.func).endswith(".can") and isinstance(c.args[0], ast.Constant)}


def asked_for(tree: ast.Module) -> dict[str, dict[str, str]]:
    """For each function of walk_test.py, the abilities it asks its driver
    for, itself or through what it calls, and by way of what. What stands
    under an `if ...can("x")` is not asked of a platform without x, and what
    comes after such an `if` that returns is the other way for one without
    it; what is given to do(...) is a part of its own. A method of Walk is
    called by `self.` or `walk.`; one of another class is not followed."""
    own: dict[str, dict[str, str]] = {}
    calls: dict[str, set[tuple[str, frozenset]]] = {}

    def block(nodes, name, has):
        for node in nodes:
            look(node, name, has)
            if isinstance(node, ast.If) and tests_can(node.test) and isinstance(node.body[-1], ast.Return):
                return

    def look(node, name, has):
        if isinstance(node, (ast.If, ast.IfExp)):
            look(node.test, name, has)
            known = has | tests_can(node.test)
            for branch in (node.body, node.orelse):
                block(branch if isinstance(branch, list) else [branch], name, known)
            return
        if isinstance(node, ast.Call):
            on, _, called = ast.unparse(node.func).rpartition(".")
            if called == "do" and node.args:
                block(node.args[1:], name, has)
                return
            if on in ("self.c", "walk.c"):
                if called in ASKS and ASKS[called] not in has:
                    own[name].setdefault(ASKS[called], f"{called}() on line {node.lineno}")
            elif on in ("self", "walk"):
                calls[name].add(("Walk." + called, frozenset(has)))
            elif not on:
                calls[name].add((called, frozenset(has)))
        block(ast.iter_child_nodes(node), name, has)

    def take(nodes, before):
        for node in nodes:
            if isinstance(node, ast.ClassDef) and node.name == "Walk":
                take(node.body, "Walk.")
            elif isinstance(node, ast.FunctionDef):
                name = before + node.name
                own[name], calls[name] = {}, set()
                block(node.body, name, frozenset())

    take(tree.body, "")
    grew = True
    while grew:
        grew = False
        for name, called in calls.items():
            for other, has in called:
                for ability, how in own.get(other, {}).items():
                    if ability not in has and ability not in own[name]:
                        own[name][ability] = how if ", in " in how else f"{how}, in {other}()"
                        grew = True
    return {name.removeprefix("Walk."): own[name] for name in own}


def check_needs(problems: list[str], source: str):
    """A part names every ability it asks its driver for."""
    asked = asked_for(ast.parse(source))
    for name, one in walk_parts.PARTS.items():
        for ability, how in asked.get(name, {}).items():
            if ability not in one.needs:
                problems.append(f"{name} does not say it needs {ability!r}: {how}")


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


def check_one_console(problems: list[str], source: str, found: list[type[Driver]]):
    """What an --on walk never runs it says by name, with why: "not asked for
    in this run" is only for what another of its sections asks for."""
    walk = next(n for n in ast.parse(source).body if isinstance(n, ast.FunctionDef) and n.name == "one_console")
    named = set()
    for node in ast.walk(walk):
        if isinstance(node, ast.Call) and node.args and ast.unparse(node.func) in ("do", "do.leave_out"):
            first = node.args[0]
            named.add(first.value if isinstance(first, ast.Constant) else ast.unparse(first).rpartition(".")[2])
    named |= {fn.__name__ for ways in walk_test.PLAYS.values() for fn in ways.values()}
    for d in found:
        if d.__module__ == "driver_pc":
            continue
        for name, one in walk_parts.PARTS.items():
            if name not in named and not walk_parts.lacks(d, one.needs):
                problems.append(f"{d.platform} can run {name}, and no --on walk does: "
                                "run it in one_console(), or leave it out there with why")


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
            if ability == "cable":
                problems.append(f"{d.platform}: no driver may lack the cable: turn() and settle() wait by it")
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


class Dumb(Driver):
    platform = "a stand-in with a cable alone"
    cannot = {ability: "it has none" for ability in ABILITIES if ability != "cable"}

    def __init__(self, log=None):
        super().__init__()

    def ask(self, text: str) -> str:
        raise RuntimeError("nobody answers")

    def stop(self):
        return None, []


def check_empty_runs(problems: list[str]):
    """Nothing run is never a walk that passed."""
    kind = types.ModuleType("driver_standin")
    kind.Console, kind.start = Dumb, lambda program: ()
    sys.modules["driver_standin"] = kind
    try:
        for only in ("small", ["small"], ["party"]):
            said = io.StringIO()
            with contextlib.redirect_stdout(said):
                status = walk_test.one_console(argparse.Namespace(
                    on="standin", binary="", program_log=None, shots=None, play=None, only=only))
            if not status or "ran nothing here" not in said.getvalue():
                problems.append(f"--only {only} on a platform that can do none of it does not fail")
    finally:
        del sys.modules["driver_standin"]
    said = io.StringIO()
    with contextlib.redirect_stdout(said):
        walk = walk_test.Walk(Dumb(), None)
        if not walk_test.finish(walk, []):
            problems.append("a walk that ran not one part ends well")
        walk = walk_test.Walk(Dumb(), None)
        walk.ids = {"Word Search": "wordsearch"}
        walk.pages = lambda: [(1, [("Word Search", [0, 0, 50, 50])])]
        walk.app = lambda *_: None           # opened, and no play run
        walk.play_one("wordsearch")
        if not walk.failures:
            problems.append("--play of a game that is only opened does not fail")


def main() -> int:
    problems: list[str] = []
    check_covers(problems)
    source = (TOOLS / "walk_test.py").read_text(encoding="utf-8")
    check_all_run(problems, source)
    check_needs(problems, source)
    found = drivers(problems)
    check_one_console(problems, source, found)
    check_runner(problems)
    check_empty_runs(problems)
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
