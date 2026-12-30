# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Is dev ready to release? What has run in full on its newest commit.

    python3 tools/ready_to_release.py            # say
    python3 tools/ready_to_release.py --start    # and start what has not run

A pull request runs only what its change reaches (tools/choose_tests.py), so
now and then everything has to run together: every board and every screen
(ci.yml, started by hand), both Raspberry Pi images and the RG40XX V's.
nightly.yml asks with --start each night, and starts nothing when dev has not
changed since; from GitHub's Actions page it can be asked at any time. Where
something failed it ends in failure, so that the night is red until dev is
mended: the run that failed was started by a machine, and nobody is told of it.

It publishes nothing. release.yml builds and tests everything again from the
tag, whatever this says.
"""

import argparse
import json
import os
import subprocess
import sys

FLOWS = (("ci.yml", "every board, every screen, Android's too, and the host tests", ("workflow_dispatch",)),
         ("pi-image.yml", "both Raspberry Pi images, started in the emulator", ("push", "workflow_dispatch")),
         ("card-image.yml", "the RG40XX V's card image", ("push", "workflow_dispatch")))


def gh(*args):
    return subprocess.run(["gh"] + list(args), check=True, capture_output=True, text=True,
                          encoding="utf-8").stdout


def state(runs, events):
    """(passed, going, failed or none; its address) of the runs on one commit:
    a pass, else the newest that was not cancelled."""
    runs = [run for run in runs if run["event"] in events and run["conclusion"] != "cancelled"]
    for run in runs:
        if run["conclusion"] == "success":
            return "passed", run["html_url"]
    if not runs:
        return "none", ""
    return "failed" if runs[0]["status"] == "completed" else "going", runs[0]["html_url"]


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--start", action="store_true", help="start what has not run on this commit")
    parser.add_argument("--branch", default="dev")
    parser.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY", "iamankushpandit/Gume"))
    args = parser.parse_args()
    commit = json.loads(gh("api", "repos/%s/commits/%s" % (args.repo, args.branch)))["sha"]
    words, ready, failed = [], True, False
    for flow, what, events in FLOWS:
        runs = json.loads(gh("api", "repos/%s/actions/workflows/%s/runs?head_sha=%s&per_page=100"
                             % (args.repo, flow, commit)))["workflow_runs"]
        now, where = state(runs, events)
        ready, failed = ready and now == "passed", failed or now == "failed"
        if now == "none" and args.start:
            gh("workflow", "run", flow, "--repo", args.repo, "--ref", args.branch)
            now = "started"
        words.append("- %s: %s" % (what, {"passed": "passed", "going": "still running", "none": "has not run",
                                          "started": "started now", "failed": "**failed**"}[now])
                     + (" (%s)" % where if where else ""))
    words = ["### Is `%s` ready to release?" % args.branch, "",
             ("Yes: everything has passed" if ready else "Not yet") + ", at commit %s." % commit[:8], ""] + words
    text = "\n".join(words) + "\n"
    print(text)
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as out:
            out.write(text)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
