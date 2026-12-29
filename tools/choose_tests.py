# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which tests a change needs, and why, in plain words.

    git diff --name-only origin/dev | python3 tools/choose_tests.py
    python3 tools/choose_tests.py --everything < /dev/null
    python3 tools/choose_tests.py --event push --branch dev --tree <tree> --repo <owner/name>

ci.yml's plan job asks this once, with the files a pull request or a push
changed. It writes the answers the other jobs wait on ($GITHUB_OUTPUT) and
says at the top of the run what runs, what is left out and why
($GITHUB_STEP_SUMMARY). Which boards and which builds a file reaches is
tools/envs.py's; this file decides how much of the PC build is walked:

- everything, for shared code and for any file nobody has said anything about;
- some games, when every file that reaches the PC build belongs to them
  (tools/game_libs.py): those games and the screens every game shares
  (GAME_TESTS in tools/pc_tests.py);
- nothing, when no file reaches the PC build, or when a push to dev brings
  exactly the files a pull request here has already passed with.

A run started by hand or in the night runs everything (nightly.yml), and so
does release.yml, which does not ask. So does a pull request into any branch
but dev, and a bundle of several (integration/...): see whole().
"""

import argparse
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import envs
import game_libs
import pc_tests

ALL, NOTHING = "all", "none"
MOST_GAMES = 6      # past that, everything takes about as long


def games_of(path, own, shared):
    """The games a file is part of, and of nothing else; None if it is not
    only theirs."""
    folder, _, name = path.rpartition("/")
    if folder != "src/games" or not name.endswith((".cpp", ".h")):
        return None
    stem = name.rsplit(".", 1)[0]
    owner = {game for game, stems in own.items() if stem in stems}
    users = owner or shared.get(stem)
    return users if users and game_libs.ALWAYS not in users else None


def walk(paths, libraries=None):
    """(ALL, NOTHING or the ids of some games with commas; why)."""
    paths = [path.replace("\\", "/") for path in paths]
    reaching = [path for path in paths if envs.reaches_host([path])]
    if not reaching:
        return NOTHING, "no changed file is part of the PC build or of its tests"
    own, shared = libraries or game_libs.libraries()
    games = set()
    for path in reaching:
        of = games_of(path, own, shared)
        if of is None:
            return ALL, "%s is not one game's alone" % path
        games |= of
    if len(games) > MOST_GAMES:
        return ALL, "%d games changed" % len(games)
    return ",".join(sorted(games)), "every changed file that matters here belongs to %s" % ", ".join(sorted(games))


def whole(event, base, head):
    """Why a pull request is tested whole whatever it changed, or None.

    Its green `verify` stays with the commit when it is pointed at another
    branch, and GitHub starts nothing for that. One opened on a bundle and
    tested for its own few files would be green for all of the bundle once
    it is pointed at dev, and passed_already() would believe it there too. So
    only what is measured against dev is chosen from."""
    if event != "pull_request":
        return None
    if base != "dev":
        return "a pull request into %s, not into dev, runs everything" % (base or "a branch not named")
    if head.startswith("integration/"):
        return "a bundle of several pull requests runs everything"
    return None


def passed_already(tree, repo, ask=None):
    """The run of ci.yml on a pull request of this repository that passed
    with exactly these files, or None. Any doubt is None: the tests run.
    dev takes a branch only when it is up to date with it, so what was tested
    there is what a merge brings."""
    ask = ask or (lambda path: json.loads(subprocess.run(
        ["gh", "api", path], check=True, capture_output=True, text=True, encoding="utf-8").stdout))
    try:
        runs = ask("repos/%s/actions/workflows/ci.yml/runs?event=pull_request&status=success&per_page=100"
                   % repo)["workflow_runs"]
        for run in runs:
            if (run["conclusion"] == "success" and run["head_commit"]["tree_id"] == tree
                    and run["head_repository"]["full_name"] == repo):
                return run["html_url"]
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, TypeError) as error:
        print("Could not ask GitHub what has passed already (%s), so nothing is left out for it." % error)
    return None


def answers(paths, everything=None, protected=False, passed=None):
    """What plan's outputs say, and the words for the top of the run."""
    boards = envs.for_changes(paths, with_product=protected)
    ini = envs.read_ini()
    kinds = envs.classify(ini)
    host = envs.reaches_host(paths, protected)
    maker = envs.reaches_game_maker(paths, protected)
    chosen, why = (ALL, everything) if everything else walk(paths)
    if passed and not everything:
        chosen, why = NOTHING, "exactly these files have passed already: %s" % passed
    names = ["%s (%s)" % (envs.board_name(env, ini) or env, env) for env in boards]
    flashed = [env for env in boards if kinds[env] in envs.FIRMWARE_KINDS]
    runs, left = ["the repository's own checks, the host tests, the card games and the Raspberry Pi card update"], []
    (runs if boards else left).append(
        "the ESP32 images: " + (", ".join(names) if boards else "no changed file is part of one"))
    (runs if flashed else left).append(
        "those images started in the emulator, with every screen opened" if flashed
        else "the ESP32 emulator: there is no image to start")
    (runs if host else left).append(
        "Braino built for a PC and for Android" if host
        else "Braino built for a PC and for Android: no changed file is part of either")
    if chosen == ALL:
        runs.append("every screen and every game on the PC build, without and with card games: " + why)
    elif chosen == NOTHING:
        left.append("the screens and games on the PC build: " + why)
    else:
        runs.append("%s and the screens every game shares, on the PC build: %s" % (chosen.replace(",", ", "), why))
        phones = any(name.startswith("phones") for game in chosen.split(",") for name in pc_tests.ALSO.get(game, ()))
        left.append("every other game%s: this change cannot reach them. They run in the night and before a release"
                    % ("" if phones else ", and what a phone may do"))
    (runs if maker else left).append(
        "the game maker's installers" + ("" if maker else ": no changed file is part of them"))
    words = ["### What this run does", "", "It runs:", ""] + ["- " + line for line in runs]
    if left:
        words += ["", "It leaves out:", ""] + ["- " + line for line in left]
    return {"walk": chosen}, "\n".join(words) + "\n"


def append(variable, text):
    if os.environ.get(variable):
        with open(os.environ[variable], "a", encoding="utf-8") as out:
            out.write(text)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--everything", action="store_true", help="a run by hand or in the night")
    parser.add_argument("--event", default="pull_request")
    parser.add_argument("--branch", default="")
    parser.add_argument("--base", default="", help="the branch a pull request is into")
    parser.add_argument("--head", default="", help="the branch a pull request is from")
    parser.add_argument("--whole", action="store_true",
                        help="only say, true or false, whether a pull request is tested whole")
    parser.add_argument("--tree", help="the commit's tree, to find a run that passed with the same files")
    parser.add_argument("--repo")
    args = parser.parse_args()
    must = whole(args.event, args.base, args.head)
    if args.whole:
        print("true" if must else "false")
        return 0
    paths = [line.strip() for line in sys.stdin if line.strip()]
    passed = None
    if args.event == "push" and args.branch == "dev" and args.tree and args.repo:
        passed = passed_already(args.tree, args.repo)
    out, words = answers(paths, "a full run was asked for" if args.everything else must,
                         args.event != "pull_request" or bool(must), passed)
    print(words)
    append("GITHUB_STEP_SUMMARY", words)
    append("GITHUB_OUTPUT", "".join("%s=%s\n" % item for item in out.items()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
