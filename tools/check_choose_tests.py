# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""tools/choose_tests.py leaves out only what a change cannot reach.

    python tools/check_choose_tests.py

Tried on changes whose answer is known: shared code and a file nobody has said
anything about walk everything, one game's files walk that game, documents
walk nothing. Tried for every game: a change to its own file walks it. And a
result counts for a second time only if it is a pass, of a pull request of
this repository, with exactly the same files; when GitHub does not answer, the
tests run.

And the other way round: the tests are read for the games they name. One that
opens a game and is left out when that game changed is a gap, and fails here
(pc_tests.ALSO is where it is put right; NOT_PLAYED has the few that only name
one). A pull request into any branch but dev is tested whole, and so is a
bundle. The night ends red when something failed. A walk asked for a section
that ran nothing fails.
"""

import ast
import contextlib
import io
import re
import sys
from pathlib import Path
from types import SimpleNamespace

import choose_tests
import game_libs
import pc_tests
import ready_to_release
import walk_test
from app_registry_parser import playable_apps
from choose_tests import ALL, NOTHING

ONE = ("src/games/ChessDraw.cpp", "docs/screens/chess.png", "CHANGELOG.md", "test/host/chess_rules_test.cpp")
KNOWN = [
    (ONE, "chess"),
    (("src/games/LetterTracer.cpp",), "cursive,likho,trace"),
    (ONE + ("src/games/LudoGame.cpp",), "chess,ludo"),
    (("src/games/LevelGoal.h",), ALL),            # most games draw it
    (("src/games/AboutApp.cpp",), ALL),           # a system app
    (("src/catalog/GameListings.cpp",), ALL),
    (ONE + ("src/engine/AppRuntime.cpp",), ALL),
    (ONE + ("tools/walk_test.py",), ALL),
    (ONE + ("host/src/HostInput.cpp",), ALL),
    ((".github/workflows/ci.yml",), ALL),
    (("platformio.ini",), ALL),
    (("something/new.txt",), ALL),
    (ONE + ("something-new",), ALL),
    (("src/games/NoSuchGame.cpp",), ALL),
    (("README.md", "docs/screens/chess.png", "site/index.template.html"), NOTHING),
    (("src/hal/PanelSizeEsp32.cpp",), NOTHING),   # no PC build compiles it
]


# (script, game): why naming it is not playing it.
NOT_PLAYED = {
    ("tools/walk_consoles_test.py", "maze"): "opens the page about a game the Raspberry Pi does not play",
    ("tools/walk_consoles_test.py", "whack"): "one of the tiles that must be grey there",
    ("tools/walk_consoles_test.py", "counting"): "not the game: whether presses are being counted",
    ("tools/about_fit_test.py", "spanish"): "not the game: the language",
    ("tools/phone_guard_test.py", "spanish"): "not the game: the language",
    ("wasm/sandbox/two_folders.py", "math"): "opened only to leave Scores",
}


def names_in(tree, names):
    return {names[node.value] for node in ast.walk(tree)
            if isinstance(node, ast.Constant) and isinstance(node.value, str) and node.value in names}


def reached(functions, start):
    """The functions of one file that these lead to, by the names they use."""
    seen, waiting = set(), [name for name in start if name in functions]
    while waiting:
        name = waiting.pop()
        if name in seen:
            continue
        seen.add(name)
        for one in functions[name]:
            for node in ast.walk(one):
                used = getattr(node, "attr", None) or getattr(node, "id", None)
                if used in functions and used not in seen:
                    waiting.append(used)
    return seen


def sections_of(main):
    """{section: the parts walk_test.main() runs for it}."""
    out = {}

    def look(nodes, sections):
        for node in nodes:
            inside = sections
            if isinstance(node, ast.If):
                asked = {word.value for call in ast.walk(node.test) if isinstance(call, ast.Call)
                         and getattr(call.func, "id", None) == "want" for word in call.args
                         if isinstance(word, ast.Constant)}
                look(node.body, asked or sections)
                look(node.orelse, sections)
                continue
            if isinstance(node, (ast.Try, ast.With)):
                look(node.body, inside)
                continue
            for call in ast.walk(node):
                if isinstance(call, ast.Call) and getattr(call.func, "id", None) == "do" and call.args:
                    what = call.args[0]
                    for section in inside:
                        out.setdefault(section, set()).add(getattr(what, "attr", None) or getattr(what, "id", None))
    look(main.body, set())
    return out


def plays_of():
    """{(test, script, game)}: every game a test of the PC build names."""
    names = {}
    for app in playable_apps():
        for name in (app.id, app.title, getattr(app, "screen_title", None), getattr(app, "label", None)):
            if name:
                names[name] = app.id
    found = set()
    for script in {test[3] for test in pc_tests.TESTS}:
        tree = ast.parse((Path(__file__).parent.parent / script).read_text(encoding="utf-8"))
        functions = {}
        for node in ast.walk(tree):
            if isinstance(node, ast.FunctionDef):
                functions.setdefault(node.name, []).append(node)
        parts = {}
        if script == pc_tests.WALK:
            parts = sections_of(functions["main"][0])
        elif script == pc_tests.PHONES:
            import phone_guard_test
            parts = {name: {fn.__name__} for name, fn in phone_guard_test.SCENARIOS.items()}
        for test, _, _, of, given in pc_tests.TESTS:
            if of != script:
                continue
            asked = re.findall(r"--only (\S+)", given)
            if parts:
                bodies = [one for part in asked for name in reached(functions, parts.get(part, ()))
                          for one in functions[name]]
            else:
                bodies = [tree]
            for body in bodies:
                found |= {(test, script, game) for game in names_in(body, names)}
    return found


def gaps(found):
    """The tests that name a game and are left out when it changed."""
    out = []
    for test, script, game in sorted(found):
        if (script, game) in NOT_PLAYED:
            continue
        given = " ".join(one[4] for one in pc_tests.for_games([game]) if one[3] == script)
        mine = {word for name, _, _, _, ran in pc_tests.TESTS if name == test for word in re.findall(r"--only (\S+)", ran)}
        runs = set(re.findall(r"--only (\S+)", given))
        if not (mine <= runs if mine else any(one[0] == test for one in pc_tests.for_games([game]))):
            out.append("the test %r (%s) names %s and is left out when %s changed: add it to pc_tests.ALSO"
                       % (test, script, game, game))
    return out


def tried_night(conclusion):
    """How ready_to_release.py ends when the newest runs ended like this."""
    def gh(*args):
        if "/commits/" in args[1]:
            return '{"sha": "0123456789"}'
        return ('{"workflow_runs": [{"event": "workflow_dispatch", "conclusion": "%s", "status": "completed", '
                '"html_url": "the run"}]}' % conclusion)
    kept, argv = ready_to_release.gh, sys.argv
    ready_to_release.gh, sys.argv = gh, ["ready_to_release.py"]
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            return ready_to_release.main()
    finally:
        ready_to_release.gh, sys.argv = kept, argv


def tried_walk(took):
    """What a walk asked for the guest section says, having run these parts."""
    failures = []
    walk = SimpleNamespace(do=SimpleNamespace(took=[(name, 1.0) for name in took]), fail=failures.append)
    walk_test.walked_nothing(walk, ["guest"])
    return failures


def run(**changes):
    said = {"conclusion": "success", "html_url": "the run", "head_commit": {"tree_id": "tree"},
            "head_repository": {"full_name": "me/braino"}}
    said.update(changes)
    return lambda path: {"workflow_runs": [said]}


def silent(path):
    raise OSError("no answer")


def main():
    problems = []
    libraries = game_libs.libraries()
    for paths, want in KNOWN:
        got, _ = choose_tests.walk(paths, libraries)
        if got != want:
            problems.append("a change to %s walks %s, not %s" % (", ".join(paths), got, want))
    for game, stems in libraries[0].items():
        for stem in stems:
            got, _ = choose_tests.walk(["src/games/%s.cpp" % stem], libraries)
            if got != game:
                problems.append("a change to %s walks %s, not %s" % (stem, got, game))

    def passed(ask):
        with contextlib.redirect_stdout(io.StringIO()):
            return choose_tests.passed_already("tree", "me/braino", ask)
    if passed(run()) != "the run":
        problems.append("a pull request that passed with the same files is not found")
    for what, ask in (("a run that failed", run(conclusion="failure")),
                      ("other files", run(head_commit={"tree_id": "another"})),
                      ("a fork's run", run(head_repository={"full_name": "them/braino"})),
                      ("a fork that is gone", run(head_repository=None)),
                      ("no answer", silent)):
        if passed(ask) is not None:
            problems.append("%s counts as passed" % what)
    found = plays_of()
    problems += gaps(found)
    # The two gaps the review of this found, to see that they are still seen.
    kept, pc_tests.ALSO = pc_tests.ALSO, {}
    seen = " ".join(gaps(found))
    pc_tests.ALSO = kept
    for test, game in (("admin", "math"), ("phones-code", "space"), ("phones-slow", "space"), ("phones-idle", "space")):
        if "the test %r" % test not in seen or "names %s " % game not in seen:
            problems.append("%s left out of a change to %s is not noticed" % (test, game))
    for name in {name for names in pc_tests.ALSO.values() for name in names} - {test[0] for test in pc_tests.TESTS}:
        problems.append("pc_tests.ALSO names %r, which is no test" % name)

    for want, asked in ((False, ("pull_request", "dev", "feat/chess")), (True, ("pull_request", "integration/a", "feat/chess")),
                        (True, ("pull_request", "main", "dev")), (True, ("pull_request", "", "feat/chess")),
                        (True, ("pull_request", "dev", "integration/a")), (False, ("push", "", ""))):
        if bool(choose_tests.whole(*asked)) != want:
            problems.append("%s is %stested whole" % (asked, "not " if want else ""))
    out, _ = choose_tests.answers(ONE, choose_tests.whole("pull_request", "integration/a", "feat/chess"))
    if out["walk"] != ALL:
        problems.append("a pull request into a bundle is walked for its own few files")
    if tried_night("failure") == 0 or tried_night("success") != 0:
        problems.append("ready_to_release.py does not fail when, and only when, something failed")
    if not tried_walk(["setup", "console_players"]) or tried_walk(["setup", "games Guest"]):
        problems.append("a walk that ran nothing of what it was asked for does not fail")
    if set(walk_test.AT_LEAST) != set(walk_test.SECTIONS):
        problems.append("walk_test.AT_LEAST does not name every section")
    out, words = choose_tests.answers(["README.md"], everything="a full run was asked for", protected=True, passed="the run")
    if out["walk"] != ALL or "a full run was asked for" not in words:
        problems.append("a full run leaves something out")
    if problems:
        print("check_choose_tests: %d problem(s)" % len(problems))
        for problem in problems:
            print("  - " + problem)
        return 1
    print("check_choose_tests: OK -- %d changes, and each of %d games' own files" % (len(KNOWN), len(libraries[0])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
