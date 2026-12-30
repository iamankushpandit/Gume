# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which stored OS base a card image may be built on, if any.

    python3 tools/find_os_base.py rpizero2w

card-image.yml and pi-image.yml both ask it. It takes the board's key from
tools/card_inputs.py, asks GitHub for the artifacts called <board>-os-<key>,
and writes `key`, `run` and `age` (in days) where the workflow's later steps
read them. `run` is empty when everything has to be built: no base is stored,
the weekly build is running, or somebody asked for a full one.

Only a base stored by a run of dev or main of THIS repository is used. A
base goes into published images, and a pull request -- from a fork above all
-- runs code nobody has reviewed: one that stored a base under the right name
could put anything into the next release. choose() is that rule, and
tools/check_card_inputs.py tries it on such artifacts.
"""

import datetime
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import card_inputs  # noqa: E402

BRANCHES = ("dev", "main")


def choose(artifacts, repo_id, now):
    """(run id, age in whole days) of the newest base to trust, or None."""
    trusted = [a for a in artifacts
               if not a["expired"]
               and a["workflow_run"]["head_repository_id"] == repo_id
               and a["workflow_run"]["head_branch"] in BRANCHES]
    if not trusted:
        return None
    newest = max(trusted, key=lambda a: a["created_at"])
    made = datetime.datetime.strptime(newest["created_at"], "%Y-%m-%dT%H:%M:%SZ")
    return newest["workflow_run"]["id"], (now - made).days


def tell(name, text):
    """Append to one of the files GitHub gives a step, or print it."""
    path = os.environ.get(name)
    if not path:
        print("%s: %s" % (name, text))
        return
    with open(path, "a", encoding="utf-8") as handle:
        handle.write(text + "\n")


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in card_inputs.BOARDS:
        sys.exit("usage: find_os_base.py " + "|".join(sorted(card_inputs.BOARDS)))
    board = sys.argv[1]
    key = card_inputs.key(board)
    found = None
    if os.environ.get("GITHUB_EVENT_NAME") == "schedule" or os.environ.get("FORCE_FULL"):
        why = "Full build: asked for (OS base `%s` ignored)" % key
    else:
        reply = subprocess.run(
            ["gh", "api", "repos/%s/actions/artifacts?name=%s-os-%s&per_page=100"
             % (os.environ["GITHUB_REPOSITORY"], board, key)],
            check=True, stdout=subprocess.PIPE)
        found = choose(json.loads(reply.stdout)["artifacts"], int(os.environ["REPO_ID"]),
                       datetime.datetime.now(datetime.timezone.utc).replace(tzinfo=None))
        why = ("Braino on a stored OS base `%s` (run %d, %d days old)" % ((key,) + found) if found
               else "Full build: no stored OS base `%s` -- an OS input changed, or none was "
                    "stored yet" % key)
    print("%s: %s" % (board, why))
    tell("GITHUB_STEP_SUMMARY", "### %s: %s" % (board, why))
    tell("GITHUB_OUTPUT", "key=%s\nrun=%s\nage=%s" % ((key,) + (found or ("", ""))))


if __name__ == "__main__":
    main()
