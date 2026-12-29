#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hold everything a visitor reads first to the platforms this tree supports.

WHY THIS FILE EXISTS. 5.14.0 was the first release for three kinds of device:
ESP32 boards, the Attaky Cyber Deck Plus and the Anbernic RG40XX V. It shipped
with the old ESP32-only website, a README that opened on one ESP32 board, and a
GitHub description and topics that named only the CYD. Every other check was
green, because every other check compares the docs with each other or with the
firmware. Nothing compared them with which platforms exist.

This check does that. Each platform is derived from the tree, not from a list:

  ESP32 boards          any `custom_env_kind = product` environment
  Attaky Cyber Deck Plus  include/boards/attaky-core.h
  Anbernic RG40XX V     host/rg40xxv/
  Raspberry Pi Zero     host/rpizerow/
  Android               host/android/ -- experimental: CI builds it, no
                        release carries it, and it is still named

Every platform that exists must be named in:

  - the README's opening, before its first "## " section after the intro table;
  - site/index.template.html;
  - .github/about.json, the repository's About box as data: its description,
    website and topics.

Topics also follow the wording rule: no word for an age group. There are at
most twenty, which is all GitHub takes.

The live About box is a GitHub setting, not a file, so it drifts silently.
With a token in GH_TOKEN or GITHUB_TOKEN, or a logged-in `gh`, this check reads
it from the API and compares it with .github/about.json, printing the exact
`gh repo edit` command that makes the live box match the file. Without either,
it says so and skips that part. CI always has the token.

WHEN A LIVE DIFFERENCE FAILS. The file is changed in a pull request; the live
box is the owner's to change, by hand, when the change is released. So the
comparison cannot fail a pull request that edits about.json -- it would fail
`plan` and then the required `verify` until somebody changed the live
repository ahead of the release. It reads GITHUB_EVENT_NAME and GITHUB_REF:

  push to main, any refs/tags/v* ref, or  a difference FAILS: main is the
  --release (release.yml's checks)        released state, and so is a tag
  pull request, push to dev, manual run,  a difference is a notice (a GitHub
  or outside CI                           `::notice::` in Actions, a plain line
                                          elsewhere) carrying the command, and
                                          the check passes

Both halves of that table, and the command, are tried on every run with no
network (own_problems()): a check that had stopped failing on main would pass
everywhere, and nothing else would say so.

Everything else here -- the platforms in the README, the site and the file,
the topics' wording, the RG40XX V card for every release -- fails everywhere.
"""

import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import urllib.error
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import release_ready  # noqa: E402 -- the one list of a version's releases

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = "iamankushpandit/Gume"

# The same rule check_docs.py enforces on prose: players, young players or
# the administrator, never an age group.
AGE_WORDS = {"kids", "kid", "children", "child", "adults", "adult",
             "toddlers", "teens", "preschool"}


DESCRIPTION_MAX = 350


def read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as f:
        return f.read()


def platforms():
    """(name, [spellings any one of which counts]) for each platform present."""
    found = []
    ini = read("platformio.ini")
    if re.search(r"^\s*custom_env_kind\s*=\s*product\b", ini, re.M):
        found.append(("ESP32 boards", ["ESP32"]))
    if os.path.exists(os.path.join(ROOT, "include", "boards", "attaky-core.h")):
        found.append(("Attaky Cyber Deck Plus", ["Attaky"]))
    if os.path.isdir(os.path.join(ROOT, "host", "rg40xxv")):
        found.append(("Anbernic RG40XX V", ["RG40XX V", "RG40XXV"]))
    if os.path.isdir(os.path.join(ROOT, "host", "rpizerow")):
        found.append(("Raspberry Pi Zero", ["Raspberry Pi"]))
    if os.path.isdir(os.path.join(ROOT, "host", "android")):
        found.append(("Android", ["Android"]))
    return found


def readme_opening():
    """The README up to the first section after the device table: what a
    visitor sees before scrolling."""
    text = read("README.md")
    heads = [m.start() for m in re.finditer(r"^## ", text, re.M)]
    # The opening ends at the second "## " heading: the first is the device
    # table itself ("Pick your device"), which belongs to the opening.
    end = heads[1] if len(heads) > 1 else len(text)
    return text[:end]


def api(path):
    """GET a GitHub API path: the decoded JSON, False on a 404, None if no
    token or gh login is available to ask with."""
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if token:
        req = urllib.request.Request(
            "https://api.github.com/" + path,
            headers={"Authorization": "Bearer " + token,
                     "Accept": "application/vnd.github+json"})
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return json.load(r)
        except urllib.error.HTTPError as e:
            if e.code == 404:
                return False
            raise
    if shutil.which("gh"):
        out = subprocess.run(["gh", "api", path], capture_output=True, text=True)
        if out.returncode != 0:
            if "404" in out.stderr or "Not Found" in out.stdout + out.stderr:
                return False
            return None
        return json.loads(out.stdout)
    return None


def live_about():
    """The repository's About box as GitHub has it, or None if unreadable."""
    data = api("repos/" + REPO)
    if not data:
        return None
    return {"description": data.get("description") or "",
            "homepage": data.get("homepage") or "",
            "topics": sorted(data.get("topics") or [])}


TOPICS_MAX = 20
LIVE_KEYS = ("description", "homepage", "topics")


def live_must_match(event, ref, release=False):
    """True where a live difference fails: a push to main, a v* tag, or a
    release run, which says so with --release because a release started by
    hand runs on a branch's ref rather than the tag's."""
    if release or ref.startswith("refs/tags/v"):
        return True
    return event == "push" and ref == "refs/heads/main"


# GITHUB_EVENT_NAME, GITHUB_REF, --release: and whether a difference fails.
MUST_MATCH_SAMPLES = (
    ("push", "refs/heads/main", False, True),
    ("push", "refs/tags/v5.16.0", False, True),
    ("workflow_dispatch", "refs/heads/main", True, True),
    ("push", "refs/heads/dev", False, False),
    ("pull_request", "refs/pull/1/merge", False, False),
    ("workflow_dispatch", "refs/heads/main", False, False),
    ("push", "refs/tags/card-rpi-v5.16.0", False, False),
    ("", "", False, False),
)


def fix_command(live, about):
    """The one `gh repo edit` that makes the live box what the file says."""
    args = ["gh", "repo", "edit", REPO]
    if live["description"] != about["description"]:
        args += ["--description", about["description"]]
    if live["homepage"] != about["homepage"]:
        args += ["--homepage", about["homepage"]]
    add = [t for t in about["topics"] if t not in live["topics"]]
    remove = [t for t in live["topics"] if t not in about["topics"]]
    if add:
        args += ["--add-topic", ",".join(add)]
    if remove:
        args += ["--remove-topic", ",".join(remove)]
    return " ".join(shlex.quote(a) for a in args)


def live_differences(live, about):
    """What differs between the live box and the file, as lines, with the
    command that fixes it last; empty when they agree."""
    out = []
    for key in LIVE_KEYS:
        if live[key] != about[key]:
            out.append("live repository %s differs from .github/about.json:\n"
                       "    live: %r\n    file: %r" % (key, live[key], about[key]))
    if out:
        out.append("make the live box match the file with:\n    "
                   + fix_command(live, about))
    return out


def too_many_topics(topics):
    """GitHub takes twenty, and refuses the whole change over that, which was
    first found while 5.16.0 was being released."""
    if len(topics) <= TOPICS_MAX:
        return []
    return [".github/about.json has %d topics; GitHub takes at most %d"
            % (len(topics), TOPICS_MAX)]


def own_problems():
    """What this check would get wrong about a live difference, tried on boxes
    made up here."""
    out = []
    for event, ref, release, fails in MUST_MATCH_SAMPLES:
        if live_must_match(event, ref, release) != fails:
            out.append("a live difference must %s on event %r, ref %r%s"
                       % ("fail" if fails else "be a notice", event, ref,
                          " with --release" if release else ""))
    if too_many_topics(["t"] * TOPICS_MAX) or not too_many_topics(["t"] * (TOPICS_MAX + 1)):
        out.append("too_many_topics() must take %d topics and refuse one more" % TOPICS_MAX)
    about = {"description": "new words", "homepage": "https://a/", "topics": ["b", "c"]}
    live = {"description": "old words", "homepage": "https://a/", "topics": ["a", "b"]}
    if live_differences(about, about):
        out.append("live_differences() finds one between two equal boxes")
    lines = live_differences(live, about)
    command = ("gh repo edit %s --description 'new words' --add-topic c "
               "--remove-topic a" % REPO)
    if len(lines) != 3 or not lines[-1].endswith("\n    " + command):
        out.append("live_differences() must name the description, the topics "
                   "and then the command `%s`, not %r" % (command, lines))
    return out


def notice(lines):
    """Say what differs without failing: a GitHub notice in Actions, so it is
    shown on the run's summary, and plain lines anywhere else."""
    text = "\n".join(lines)
    if os.environ.get("GITHUB_ACTIONS") == "true":
        body = text.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")
        print("::notice title=check_about: live About box differs from "
              ".github/about.json (fails only on main or a v* tag)::" + body)
    else:
        for line in lines:
            print("check_about: note: " + line)
        print("check_about: note: not a failure here; a push to main or a v* "
              "tag fails on it")


def card_problems(releasing=False):
    """Every published release has its cards: the RG40XX V's, and from 5.16.0
    the Raspberry Pi's (tools/release_ready.py, the one list).

    5.14.0 was published with no card, while the site promised one, because
    the card was a second tag somebody had to remember. release.yml's publish
    job now makes every card in the run that publishes the release; this is
    the check that it did. The site links to each card by the version on
    main, so a release with no card is a dead link on the page.

    A release run (--release) leaves out the version it is releasing: its
    cards are what that run is about to publish, and a run started again to
    finish a half-published release must not be refused for the very cards
    it would make.
    """
    version = re.search(r'BRAINO_VERSION\s+"([^"]+)"',
                        read(os.path.join("include", "AppVersion.h"))).group(1)
    if "-" in version:
        version = None  # a snapshot: check the newest published release instead
    latest = api("repos/%s/releases/latest" % REPO)
    if latest is None:
        return None
    wanted = set()
    if latest:
        wanted.add(latest["tag_name"].lstrip("v"))
    if version and api("repos/%s/releases/tags/v%s" % (REPO, version)):
        wanted.add(version)
    if releasing and version:
        wanted.discard(version)
    out = []
    for v in sorted(wanted):
        for card in release_ready.card_tags(v):
            if not api("repos/%s/releases/tags/%s" % (REPO, card)):
                out.append("release v%s is published but %s is not -- the "
                           "site's Install tab links to nothing; start "
                           "release.yml by hand from main with the tag v%s and "
                           "the draft box unticked: its publish job makes every "
                           "card that is missing" % (v, card, v))
    return out


def main():
    release = "--release" in sys.argv[1:]
    problems = ["tools/check_about.py: " + p for p in own_problems()]
    about = json.loads(read(os.path.join(".github", "about.json")))
    about["topics"] = sorted(about["topics"])
    opening = readme_opening()
    site = read(os.path.join("site", "index.template.html"))

    for name, spellings in platforms():
        for where, text in (("the README's opening", opening),
                            ("site/index.template.html", site),
                            (".github/about.json description", about["description"])):
            if not any(s in text for s in spellings):
                problems.append("%s does not name %s, which this tree supports"
                                % (where, name))

    # GitHub refuses a description longer than this, so a file over it is
    # one the owner cannot copy into the live box.
    if len(about["description"]) > DESCRIPTION_MAX:
        problems.append(".github/about.json description is %d characters; "
                        "GitHub takes at most %d"
                        % (len(about["description"]), DESCRIPTION_MAX))

    problems += too_many_topics(about["topics"])
    for t in about["topics"]:
        if t.lower() in AGE_WORDS:
            problems.append(".github/about.json topic %r names an age group; "
                            "the wording rule says players or young players" % t)

    live_notes = []
    try:
        live = live_about()
    except Exception as e:  # network trouble is not a pass where it counts
        live_notes.append("could not read the live About box: %s" % e)
        live = None
    if live is None and not live_notes:
        if release:
            problems.append("a release run must compare the live About box, "
                            "and there is no token to read it with")
        else:
            print("check_about: no token or gh login -- live About box not compared")
    elif live is not None:
        live["topics"] = sorted(live["topics"])
        live_notes = live_differences(live, about)
    if live_notes:
        if live_must_match(os.environ.get("GITHUB_EVENT_NAME", ""),
                           os.environ.get("GITHUB_REF", ""), release):
            problems.extend(live_notes)
        else:
            notice(live_notes)

    try:
        cards = card_problems(releasing=release)
    except Exception as e:  # network trouble is not a pass
        cards = ["could not read the releases: %s" % e]
    if cards is None and release:
        problems.append("a release run must check the card releases, and "
                        "there is no token to read them with")
    elif cards is None:
        print("check_about: no token or gh login -- card releases not checked")
    else:
        problems.extend(cards)

    if problems:
        for p in problems:
            print("check_about: " + p)
        return 1
    print("check_about: clean (%d platform(s) named everywhere)" % len(platforms()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
