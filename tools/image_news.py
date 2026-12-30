# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tell of a card image that broke on dev or main, and that it works again.

    python3 tools/image_news.py "Raspberry Pi card images" failure

The last job of card-image.yml and pi-image.yml, on a push and on the weekly
build. A pull request builds the images only when it changes the platform
(tools/card_inputs.py), so an image that any other change breaks is first
built after the merge, when nobody is waiting for the run. This opens one
issue for it, adds a comment while it stays broken, and closes it when a later
run passes. It uses the run's own token and nothing else.
"""

import json
import os
import subprocess
import sys


def news(what, branch, result, run, commit, issues):
    """The `gh issue` commands to give, for the open issues there are."""
    title = "The %s from %s cannot be built" % (what, branch)
    there = [str(issue["number"]) for issue in issues if issue["title"] == title]
    if result == "failure":
        words = "The build or its test failed at commit %s: %s" % (commit[:8], run)
        if there:
            return [["comment", there[0], "--body", words]]
        return [["create", "--title", title, "--body", words + "\n\nPull requests do not build this "
                 "unless they change the platform, so it stays broken until somebody mends it. This "
                 "issue is written by the workflow, and closed by it when the image is built again."]]
    if result == "success":
        return [["close", number, "--comment", "Built again at commit %s: %s" % (commit[:8], run)]
                for number in there]
    return []       # cancelled or left out: nothing is known


def trials():
    """What news() gets wrong, for tools/check_card_inputs.py."""
    def told(result, *titles):
        issues = [{"number": 5 + i, "title": title} for i, title in enumerate(titles)]
        return [command[:2] for command in news("X images", "dev", result, "https://run", "abcdef1234", issues)]
    ours, wrong = "The X images from dev cannot be built", []
    for result, titles, wanted in (
            ("failure", (), [["create", "--title"]]),
            ("failure", ("another", "The X images from main cannot be built"), [["create", "--title"]]),
            ("failure", ("another", ours), [["comment", "6"]]),
            ("success", ("another", ours), [["close", "6"]]),
            ("success", ("another",), []),
            ("cancelled", (ours,), []),
            ("skipped", (), [])):
        if told(result, *titles) != wanted:
            wrong.append("with %s and the issues %r gives %r" % (result, titles, told(result, *titles)))
    return wrong


def main():
    what, result = sys.argv[1:]
    env, repo = os.environ, ["--repo", os.environ["GITHUB_REPOSITORY"]]
    issues = json.loads(subprocess.run(
        ["gh", "issue", "list", "--state", "open", "--author", "app/github-actions", "--limit", "100",
         "--json", "number,title"] + repo, check=True, capture_output=True, text=True, encoding="utf-8").stdout)
    run = "%s/%s/actions/runs/%s" % (env["GITHUB_SERVER_URL"], env["GITHUB_REPOSITORY"], env["GITHUB_RUN_ID"])
    for command in news(what, env["GITHUB_REF_NAME"], result, run, env["GITHUB_SHA"], issues):
        print("gh issue " + " ".join(command[:2]))
        subprocess.run(["gh", "issue"] + command + repo, check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
