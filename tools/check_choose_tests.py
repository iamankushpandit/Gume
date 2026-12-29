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
"""

import contextlib
import io
import sys

import choose_tests
import game_libs
from choose_tests import ALL, NOTHING

ONE = ("src/games/ChessDraw.cpp", "docs/screens/chess.png", "CHANGELOG.md", "test/host/chess_rules_test.cpp")
KNOWN = [
    (ONE, "chess"),
    (("src/games/LetterTracer.cpp",), "cursive,trace"),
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
    out, words = choose_tests.answers(["README.md"], everything=True, protected=True, passed="the run")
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
