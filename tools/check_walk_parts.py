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
    - a platform with images and neither a driver nor a reason: PLATFORMS below
      is held to the folders of host/ that build an image and to the product
      environments in platformio.ini;
    - a runner that would run a part its platform cannot, or keep quiet
      about one it left out: tried here on a stand-in for a platform.
"""

from __future__ import annotations

import argparse
import ast
import contextlib
import importlib
import io
import re
import sys
import types
from pathlib import Path

import walk_parts
import walk_test
from app_registry_parser import playable_apps, system_apps
from driver import ABILITIES, Driver

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
# What plays each platform that has images: a driver, tools/driver_<name>.py,
# or a reason there is none, with the test that stands in for it and what that
# test has to name. A folder of host/ with a build script is a platform, and
# the ESP32 boards are one together.
PLATFORMS: dict[str, str | tuple[str, str, str]] = {
    "platformio.ini": "esp32",
    "host/android": "android",
    "host/rpizerow": "pi",
    "host/rpizero2w": "pi",
    "host/rg40xxv": ("no emulator has the Allwinner H700; the card's program is the PC build's, "
                     "started there with this console's profile",
                     "tools/walk_consoles_test.py", "anbernic-rg40xx-v.conf"),
}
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
    bodies = {n.name: n for n in ast.walk(ast.parse(source)) if isinstance(n, ast.FunctionDef)}
    named, seen, look = set(), set(), ["one_console"]
    while look:                      # and what those hand to the runner themselves
        name = look.pop()
        if name in seen or name not in bodies:
            continue
        seen.add(name)
        for node in ast.walk(bodies[name]):
            if isinstance(node, ast.Attribute) and ast.unparse(node.value) in ("self", "walk"):
                look.append(node.attr)
            if isinstance(node, ast.Call) and node.args and \
                    ast.unparse(node.func).removeprefix("self.").removeprefix("walk.") in ("do", "do.leave_out"):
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
    found = []
    for file in sorted(TOOLS.glob("driver_*.py")):
        module = importlib.import_module(file.stem)
        d = getattr(module, "Console", None)
        if not (isinstance(d, type) and issubclass(d, Driver) and d.__module__ == file.stem):
            problems.append(f"tools/{file.name} has no Console of its own, a Driver")
            continue
        if file.stem != "driver_pc" and not callable(getattr(module, "start", None)):
            problems.append(f"tools/{file.name} has no start(), which walk_test.py --on calls")
        found.append(d)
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


def with_images() -> set[str]:
    """Every platform the tree builds an image for."""
    found = {f"host/{f.parent.name}" for name in ("build.sh", "build.ps1") for f in ROOT.glob(f"host/*/{name}")}
    if re.search(r"^\s*custom_env_kind\s*=\s*product\b", (ROOT / "platformio.ini").read_text(encoding="utf-8"), re.M):
        found.add("platformio.ini")
    return found


def check_platforms(problems: list[str], images: set[str], table: dict):
    for name in sorted(images - set(table)):
        problems.append(f"{name} builds an image, and check_walk_parts.PLATFORMS names neither its driver nor "
                        f"the reason it has none (docs/TESTING-A-PLATFORM.md)")
    for name in sorted(set(table) - images):
        problems.append(f"check_walk_parts.PLATFORMS has {name}, which builds no image")
    for name, plays in table.items():
        if isinstance(plays, str):
            if not (TOOLS / f"driver_{plays}.py").exists():
                problems.append(f"{name}: there is no tools/driver_{plays}.py")
            continue
        why, test, names = plays
        if not why.strip():
            problems.append(f"{name} has no driver, and no reason is given")
        file = ROOT / test
        if not file.exists() or names not in file.read_text(encoding="utf-8"):
            problems.append(f"{name}: {test}, which stands in for its driver, does not name {names}")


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


class HeldLine(walk_test.WordSearchPlay):
    """Word Search with a list, as WordSearchCourse.h's tapStep() takes its
    taps, on the grid that once failed: ARM is in it, and nobody hid it."""

    GRID = ("TTGPCT", "FELFFO", "FARMFT", "XBAVAF", "NUTMRN")
    HIDDEN = ("FARM", "ELF", "NUT")

    class Marked(Exception):
        pass

    def __init__(self):
        super().__init__(walk_test.Walk(Dumb(), None), "touch")
        self.walk.wait = lambda *_: True
        self.start = self.end = None

    def cells(self) -> dict:
        return {(r, c): (ch, [c, r, c, r]) for r, row in enumerate(self.GRID) for c, ch in enumerate(row)}

    def photograph(self, boxes):
        return [], []

    def press(self, box):
        c, r = box[:2]
        if self.start is None:
            self.start = (r, c)
            return
        if (r, c) in (self.start, self.end):
            self.start = self.end = None
            return
        dr, dc = r - self.start[0], c - self.start[1]
        if dr and dc and abs(dr) != abs(dc):
            self.start, self.end = (r, c), None
            return
        far = max(abs(dr), abs(dc))
        line = "".join(self.GRID[self.start[0] + dr * k // far][self.start[1] + dc * k // far] for k in range(far + 1))
        if line in self.HIDDEN or line[::-1] in self.HIDDEN:
            raise self.Marked(line)
        self.end = (r, c)

    def film(self, box, boxes):
        self.press(box)


def check_word_search(problems: list[str]):
    """A word that was none leaves no line held that spoils the next one."""
    play = HeldLine()
    play.found = {(word, str(boxes)) for word, boxes in play.ends(play.cells()) if word == "FARM"}
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            play.find(check=False)
        except HeldLine.Marked:
            return
    problems.append("Word Search's play marks no word after one that nobody hid: " + "; ".join(play.walk.failures))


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
    check_word_search(problems)
    images = with_images()
    check_platforms(problems, images, PLATFORMS)
    # The rule itself, on a platform nobody has: it has to be refused.
    refused: list[str] = []
    check_platforms(refused, images | {"host/new"}, PLATFORMS)
    if not any(p.startswith("host/new ") for p in refused):
        problems.append("a platform with images and neither a driver nor a reason was let through")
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
    for name, plays in sorted(PLATFORMS.items()):
        if not isinstance(plays, str):
            print(f"  {name}: no driver, because {plays[0]} ({plays[1]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
