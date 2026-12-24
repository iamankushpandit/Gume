#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every game and app in the image ships with its automated tests, or it is
not released.

The owner's rule of 2026-12-22: "any new game that we add to the Flash or
any new app that we add to the Flash need to have automated test. With it.
Otherwise, it shouldn't be able to release." It is step 16 of "Adding a game
or an app" in the root CLAUDE.md. Every entry in APP_REGISTRY -- each
playable game and each system app -- needs two things:

  1. A host test of its logic: a test/host/<name>_test.cpp whose header
     names the app's id on a line of its own,

         // Covers: money

     before the first #include. Several ids go on one line, space between
     (`// Covers: trace cursive`), and an app may be covered by several
     tests. The line says the test checks logic that app's screen runs --
     its rules, its course, its pure core -- not merely that it includes
     a header the app also includes. run_host_tests.py builds and runs every
     test, so a test named here is one CI runs on every pull request.

     Where docs/TESTS.md is in the tree -- every promise the project makes
     and what proves it (issue 38) -- a test counts only if a row whose
     status is `test` names it in backticks: a test the page lists as
     `hand` or `open`, or does not list, proves nothing for the app. Covers
     says which app a test is about; TESTS.md says it is a test that proves
     something. Without the page the Covers line alone decides, and the
     check says so.

  2. A play of its own in tools/walk_test.py, by the remote's keys and by
     the phone's touch pad: a function under

         @plays("money", "keys")
         @plays("money", "touch")

     (one line each, string id, string way). The walk runs it when it opens
     the app's tile, so CI and the release gate play it on a sanitizer build.

The apps that came before the rule and lack either are listed in
tools/game_tests_baseline.json, and that list may only shrink:

  - an app missing from both the tests and the list fails: a new game or
    app ships with its tests, and nothing is added to the list to let it in;
  - an app on the list that has what the list says it lacks fails, so the
    list is cut in the same change as the test that earns it;
  - an id on the list that is not in APP_REGISTRY fails (a game removed, or
    renamed -- a renamed game is a new id, and needs its tests);
  - an id on the list that was not on it the day it was created fails.
    That is read from git: the list as it was in the commit that added the
    file. Where there is no history to read (a source tarball, a shallow
    clone) the check says so and the rest still runs.

A Covers line or a @plays line naming an id that is not in APP_REGISTRY
fails too, since a test that claims a game that is not there is a claim
nobody is checking.

    python tools/check_game_tests.py
    python tools/check_game_tests.py --list     # each app and what it has

Exit 0 = every app is tested or on the list; 1 = something is not.
"""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

from app_registry_parser import playable_apps, system_apps

ROOT = Path(__file__).resolve().parent.parent
TESTS = ROOT / "test" / "host"
TESTS_MD = ROOT / "docs" / "TESTS.md"
WALK = ROOT / "tools" / "walk_test.py"
BASELINE = ROOT / "tools" / "game_tests_baseline.json"
BASELINE_GIT = "tools/game_tests_baseline.json"
WAYS = ("keys", "touch")
KINDS = ("host_test", "walk")   # what the baseline says an app lacks

COVERS = re.compile(r"^\s*(?://|\*)\s*Covers:\s*(.*?)\s*$")
INCLUDE = re.compile(r"^\s*#\s*include\b")
PLAYS = re.compile(r"""^\s*@plays\(\s*["']([^"']+)["']\s*,\s*["']([^"']+)["']\s*\)\s*$""")


def registry_ids() -> list[str]:
    return [a.id for a in playable_apps()] + [a.id for a in system_apps()]


def host_tests(problems: list[str], known: set[str], tests: Path = TESTS) -> dict[str, list[str]]:
    """App id -> the tests whose header names it."""
    covered: dict[str, list[str]] = {}
    for test in sorted(tests.glob("*_test.cpp")):
        for line in test.read_text(encoding="utf-8", errors="replace").splitlines():
            if INCLUDE.match(line):
                break                           # the header is over
            m = COVERS.match(line)
            if not m:
                continue
            ids = m.group(1).split()
            if not ids:
                problems.append(f"{test.name}: a Covers line names no app")
            for app in ids:
                if app not in known:
                    problems.append(f"{test.name}: Covers names {app!r}, which is not in APP_REGISTRY")
                covered.setdefault(app, []).append(test.name)
    return covered


def promised_tests(problems: list[str], notes: list[str], page: Path = TESTS_MD) -> set[str] | None:
    """The host tests docs/TESTS.md names in a row whose status is `test`,
    by file name; None where there is no page. A row is
    | N | promise | said in | proved by | platforms | CI job | status |."""
    if not page.exists():
        notes.append(f"no {page.name}: a host test counts by its Covers line alone")
        return None
    named: set[str] = set()
    rows = 0
    for line in page.read_text(encoding="utf-8").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if not line.lstrip().startswith("|") or len(cells) < 7 or not cells[0].isdigit():
            continue
        rows += 1
        if cells[-1] != "test":
            continue
        for name in re.findall(r"`([^`]+)`", line):
            if name.endswith("_test.cpp"):
                named.add(Path(name).name)
    if not rows:
        problems.append(f"{page.name}: no promise rows read; its table is not the shape this check knows")
    return named


def walk_plays(problems: list[str], known: set[str], walk: Path = WALK) -> dict[str, set[str]]:
    """App id -> the ways tools/walk_test.py plays it."""
    played: dict[str, set[str]] = {}
    for n, line in enumerate(walk.read_text(encoding="utf-8").splitlines(), 1):
        if "@plays(" not in line or line.lstrip().startswith("#"):
            continue
        m = PLAYS.match(line)
        if not m:
            problems.append(f"{walk.name}:{n}: a @plays line must be @plays(\"<id>\", \"keys|touch\") alone")
            continue
        app, way = m.groups()
        if app not in known:
            problems.append(f"{walk.name}:{n}: @plays names {app!r}, which is not in APP_REGISTRY")
        if way not in WAYS:
            problems.append(f"{walk.name}:{n}: @plays way {way!r} is not one of {WAYS}")
        played.setdefault(app, set()).add(way)
    return played


def read_baseline(problems: list[str], path: Path = BASELINE) -> dict[str, list[str]] | None:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        problems.append(f"{path.name} is missing: it is the list of apps that came before the rule")
        return None
    except json.JSONDecodeError as e:
        problems.append(f"{path.name}: {e}")
        return None
    out = {}
    for kind in KINDS:
        ids = data.get(kind)
        if not isinstance(ids, list) or not all(isinstance(i, str) for i in ids):
            problems.append(f"{path.name}: '{kind}' must be a list of app ids")
            return None
        if len(set(ids)) != len(ids):
            problems.append(f"{path.name}: '{kind}' names an app twice")
        out[kind] = ids
    for kind in data:
        if kind not in KINDS and not kind.startswith("_"):
            problems.append(f"{path.name}: unknown list {kind!r}")
    return out


def git(*args: str) -> str | None:
    try:
        done = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return done.stdout if done.returncode == 0 else None


def first_baseline(notes: list[str]) -> dict[str, list[str]] | None:
    """The list as the commit that added the file had it, or None (said why)."""
    if git("rev-parse", "--git-dir") is None:
        notes.append("no git history here, so whether the list grew is not checked")
        return None
    if (git("rev-parse", "--is-shallow-repository") or "").strip() == "true":
        notes.append("a shallow clone: the oldest list it holds may be newer than the first")
    added = git("log", "--format=%H", "--diff-filter=A", "--", BASELINE_GIT)
    if not added or not added.split():
        notes.append(f"{BASELINE_GIT} is not committed yet, so whether it grew is not checked")
        return None
    first = added.split()[-1]
    text = git("show", f"{first}:{BASELINE_GIT}")
    try:
        return json.loads(text) if text else None
    except json.JSONDecodeError:
        return None


def check(problems: list[str], notes: list[str], tests: Path = TESTS, walk: Path = WALK,
          baseline_path: Path = BASELINE, history: bool = True, tests_md: Path = TESTS_MD):
    ids = registry_ids()
    if not ids:
        problems.append("could not read any app from APP_REGISTRY")
        return None
    known = set(ids)
    covered = host_tests(problems, known, tests)
    promised = promised_tests(problems, notes, tests_md)
    if promised is not None:
        for app in list(covered):
            kept = [t for t in covered[app] if t in promised]
            for test in sorted(set(covered[app]) - set(kept)):
                notes.append(f"{test} covers {app}, but {tests_md.name} names it in no `test` row, so it is not counted")
            if kept:
                covered[app] = kept
            else:
                del covered[app]
    played = walk_plays(problems, known, walk)
    baseline = read_baseline(problems, baseline_path)
    if baseline is None:
        return None
    lacks = {
        "host_test": {i for i in ids if i not in covered},
        "walk": {i for i in ids if not set(WAYS) <= played.get(i, set())},
    }
    host_what = "a host test naming it (// Covers: <id>)"
    if promised is not None:
        host_what = f"a host test naming it (// Covers: <id>) that {tests_md.name} names in a `test` row"
    for kind, what in (("host_test", host_what),
                       ("walk", "a play by keys and by touch in walk_test.py (@plays)")):
        listed = set(baseline[kind])
        for app in sorted(lacks[kind] - listed):
            problems.append(f"{app} lacks {what}. A new game or app ships with its tests; "
                            f"the list in {baseline_path.name} is for the ones that came before")
        for app in sorted(listed - known):
            problems.append(f"{baseline_path.name}: {kind} lists {app!r}, which is not in APP_REGISTRY")
        for app in sorted((listed & known) - lacks[kind]):
            problems.append(f"{baseline_path.name}: {app!r} has {what} now; take it off the {kind} list")
    first = first_baseline(notes) if history else None
    if first is not None:
        for kind in KINDS:
            grown = set(baseline[kind]) - set(first.get(kind, []))
            for app in sorted(grown):
                problems.append(f"{baseline_path.name}: {kind} has gained {app!r}; the list may only shrink")
    return ids, covered, played, baseline


def main() -> int:
    problems: list[str] = []
    notes: list[str] = []
    result = check(problems, notes)
    if result and "--list" in sys.argv:
        ids, covered, played, _ = result
        for app in ids:
            ways = ",".join(sorted(played.get(app, set()))) or "-"
            print(f"  {app:12} tests: {', '.join(covered.get(app, [])) or '-'}   plays: {ways}")
    for note in notes:
        print(f"note: {note}")
    if problems:
        print(f"check_game_tests: {len(problems)} problem(s)")
        for p in problems:
            print(f"  - {p}")
        return 1
    if result:
        ids, _, _, baseline = result
        print(f"check_game_tests: OK -- {len(ids)} apps; still to be tested from before the rule: "
              f"{len(baseline['host_test'])} without a host test, "
              f"{len(baseline['walk'])} without a play by keys and touch")
    return 0


if __name__ == "__main__":
    sys.exit(main())
