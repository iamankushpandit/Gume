# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Nothing is published until every image is built and every emulator test
has passed: hold the workflows to that.

The owner's rule of 2026-12-21. A release used to be published by one job
that built the ESP32 images, and the card images were started afterwards by
tagging them -- so v<version> was on the page before anybody knew whether
the Raspberry Pi images even booted, and 5.14.0 went out with no card at all.
release.yml now builds everything as jobs that one `publish` job needs. This
check is what stops that quietly coming undone: a gate dropped from `needs`,
a second job that publishes, a boot check reduced to "the kernel started",
an ESP32 load check reduced to "QEMU ran", a test switched off while somebody
chased a flaky run and never switched on again, or a card workflow that
publishes a version's card on its own.

It reads the YAML as text (the checks run without PyYAML) and checks:

  release.yml
    - exactly one job publishes (gh release create/upload, a tag made through
      the API, a workflow started) and it is `publish`;
    - `publish` needs checks, gate, gate-cards, android, esp32, esp32-qemu,
      pi, card, cardgames, gamemaker and card-update directly, and has no
      job-level `if:` (an always() there would publish past a failure);
    - checks: the tag must equal v<BRAINO_VERSION>, no snapshot; every
      tools/check_*.py by name; check_about.py --release; and
      tools/check_game_tests.py and its list are there for that loop to run
      (no game or app is released without its tests: the owner's rule of
      2026-12-22), and the loop skips nothing but check_about.py;
    - gate is walk.yml with the host tests, gate-cards is walk.yml with card
      games on, android is android.yml, pi is pi-image.yml, card is
      card-image.yml, cardgames is card-games.yml, gamemaker is
      game-maker-installer.yml and card-update is card-update.yml, each
      given the tag;
    - esp32 builds `envs.py --product`, packs and verifies the checksums;
    - esp32-qemu is esp32-qemu.yml, given the tag, the release-esp32
      artifact and checks' list of product environments from
      `envs.py --product --matrix`;
    - publish makes the cards by tools/release_ready.py's names, never as
      latest, verifies the card games' checksum, attaches their zip and
      THIRD-PARTY-LICENSES.txt, and starts pages.yml;
    - a run started by hand is not a draft unless its box is ticked, because
      starting it by hand is how a half-published release is finished.
      tools/check_release_run.py runs publish's steps and looks at what they
      do; this file only reads them.
  every test these workflows run (HELD_STEPS, HELD_JOBS)
    - is there, under exactly the condition written here, with nothing that
      lets it fail and carry on; and every job, every workflow one of them
      calls and every script of this repository that one runs is in the
      lists, so a new test is held from the commit that adds it. This check
      then switches each of them off in its own copy of the text, one at a
      time and in every way it knows, and fails unless it notices.
  the game maker
    - PUBLISH_GAME_MAKER in tools/release_ready.py is the one switch, and
      everything follows it: checks reads it from the tag, the installers are
      built or held back by it, publish attaches and names them by it.
      Held back, the called workflow still has one job that runs, because a
      job skipped whole would skip publish. README.md, CLAUDE.md,
      CONTRIBUTING.md, AGENTS.md and the game maker's own README say "held
      back from the release" while it is off and never while it is on, and
      the CHANGELOG section a release's notes are lifted from does not name a
      game maker the release has not got. The website follows the same switch,
      which check_docs.py holds.
  pi-image.yml / card-image.yml
    - callable (workflow_call) and checking out the ref they are given;
    - their own publish refuses a versioned card tag;
    - pi-image.yml boots both boards with tools/pi_qemu_smoke.sh, told the
      commit, with nothing letting that step fail quietly;
    - pi-image.yml packs each board's update after that boot, and the card
      artifact and release.yml's publish carry and check it; the card layout
      the update depends on is pinned, and the updater still refuses to
      write the data partition.
  card-update.yml / tools/pi_update_test.py
    - callable, on Windows, checking out the ref it is given and running the
      test, with nothing letting it be skipped or fail quietly; the test
      gives the script a card image and never a disk; ci.yml calls the same
      workflow, and `verify` needs and judges it; pi-image.yml's own publish,
      for a test tag, needs it too.
  tools/pi_qemu_smoke.sh
    - starts Braino with braino.selftest=1 and waits for its `identify` reply;
      a Braino the card had to start again fails it.
  tools/android_emulator.sh
    - the emulator, its adb and the Android in it are each one named version,
      held to its SHA-256, and nothing asks for the newest.
  esp32-qemu.yml / tools/esp32_qemu.py
    - callable, checking out the ref it is given; every image is started with
      `esp32_qemu.py load`, env:qemu with `esp32_qemu.py console` and then
      `esp32_qemu.py walk`, told the commit; the script waits for the app's
      own first line after the bootloader, runs QEMU with -no-reboot, asks
      the console to identify itself, and the walk photographs the panel with
      screendump and fails on a stall; ci.yml calls the same workflow.
  walk.yml / android.yml / card-games.yml / ci.yml
    - every test of the two PC builds is on tools/pc_tests.py's list, which
      walk.yml runs whole: each test taken out in turn is noticed, and the
      script fails when one of its tests does;
    - the walk uses the sanitizers and runs the host tests when asked, and
      with card-games builds with BRAINO_CARD_GAMES and walks with a card
      game in its apps folder (--apps); the card games are built from
      source by tools/pack_card_games.py, checked and uploaded; ci.yml calls
      the same three workflows, walk.yml twice -- walk, and walk-cards with
      card games on -- so a pull request and a release run the same checks,
      and `verify` needs and judges every job of ci.yml.
  game-maker-installer.yml
    - callable, checking out the ref it is given; the Windows installer is
      made by tools/game_maker/installer/build.py, its checksum checked, and
      it is installed, started and uninstalled (unins000.exe) before it is
      uploaded; the FydeOS installer (job `fydeos`) is made by
      installer/build_fydeos.py, its checksum checked, and it is installed,
      started and uninstalled in Debian containers by
      installer/fydeos/try-in-debian.sh before it is uploaded; it publishes
      nothing, a pull request always builds both, and release.yml's publish
      verifies and attaches both when the switch is on.
  pages.yml
    - the site is built and deployed only once tools/release_ready.py says
      every release of the version on main is out;
    - after the deploy, tools/live_site.py asks the live site itself whether
      it gives that version and counts it, and live_site.py notices each way
      its trials() break a site made up there.
  every other workflow
    - none creates a release.

    python tools/check_release_gate.py
"""

import contextlib
import functools
import io
import json
import os
import re
import sys

import live_site
import pc_tests
import release_ready  # the one switch for the game maker

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLOWS = os.path.join(ROOT, ".github", "workflows")

GATES = ("checks", "gate", "gate-cards", "android", "esp32", "esp32-qemu",
         "pi", "card", "cardgames", "gamemaker", "card-update")
CARD_GAMES_ON = re.compile(r"^      card-games:\s*true\s*$", re.M)
PUBLISHES = re.compile(r"gh release (create|upload|edit)|/git/refs|gh workflow run")
# A step whose command fails and which goes on.
CARRIES_ON = re.compile(r"\|\|\s*(?:true|:|echo|exit 0)(?=[\s;)]|$)|^\s*set \+e\b", re.M)
# A script of this repository where a step runs it, not where it is named.
SCRIPT = re.compile(r"(?:\b(?:python3?|sh)\s+|^\s*(?:run:\s*)?)"
                    r"((?:tools|wasm)/[\w./-]+\.(?:py|sh))\b", re.M)

CARDS = "inputs.card-games && !cancelled()"
NOT_HELD_BACK = "!inputs.held-back"
MAKER_ON = "needs.checks.outputs.game-maker == 'true'"
NOT_A_DRAFT = "github.event.inputs.draft != 'true'"
# The card workflows tell of a broken image themselves, after a push to dev or
# main and after the weekly build.
AFTER_A_PUSH = ("always() && (github.event_name == 'push' || github.event_name == 'schedule') && "
                "(github.ref == 'refs/heads/dev' || github.ref == 'refs/heads/main')")
REACHES_PC = "needs.plan.outputs.host == 'true'"
WALKED = "needs.plan.outputs.walk != 'none'"

# Every job a release or a pull request rests on, and the condition it may
# have. ci.yml's own are skipped when a change does not reach them, and
# `verify` lets a skipped job pass, so an `if: false` there is a check gone.
HELD_JOBS = {
    "walk.yml": {"walk": None},
    "android.yml": {"build": None, "play": None},
    "card-games.yml": {"build": None},
    "game-engine.yml": {"reached": None, "engine": "needs.reached.outputs.engine == 'true'", "play": None},
    "esp32-qemu.yml": {"load": None, "console": None},
    "pi-image.yml": {"image": None, "news": AFTER_A_PUSH,
                     "card-update": "startsWith(github.ref, 'refs/tags/card-rpi-')"},
    "card-image.yml": {"image": None, "news": AFTER_A_PUSH},
    "card-update.yml": {"update": None},
    "game-maker-installer.yml": {"state": None, "made": NOT_HELD_BACK, "build": NOT_HELD_BACK,
                                 "fydeos": NOT_HELD_BACK, "npm": NOT_HELD_BACK, "page": NOT_HELD_BACK,
                                 "parts": NOT_HELD_BACK},
    "game-maker-parts.yml": {"llama-debian12": None, "kept": None, "linux": None, "windows": None},
    "release.yml": dict.fromkeys(GATES + ("publish",)),
    "ci.yml": {"plan": None, "host": None, "cardgames": None, "game-engine": None,
               "build": "needs.plan.outputs.envs != '[]'",
               "walk": WALKED, "walk-cards": WALKED, "android": REACHES_PC,
               "gamemaker": "needs.plan.outputs.gamemaker == 'true'",
               "esp32-qemu": "needs.plan.outputs.qemu != '[]' && "
                             "needs.plan.outputs.qemu != ''",
               "card-update": None,
               "verify": "always()"},
}

# These put out a test card, for a tag that names no version: not a check.
NOT_A_CHECK = (("pi-image.yml", "publish"), ("card-image.yml", "publish"))

# Every step a release rests on: its workflow, its job, what it runs, and the
# condition it may have. With another one the step is still in the file and
# its job is still green, and nothing was tested.
HELD_STEPS = (
    ("walk.yml", "walk", "cmake --build build/walk", None),
    ("walk.yml", "walk", "wasm/tapsquare/build.sh", "inputs.card-games"),
    ("walk.yml", "walk", "tools/pc_tests.py", None),
    ("walk.yml", "walk", "tools/run_host_tests.py", "inputs.host-tests && !cancelled()"),
    ("android.yml", "build", "cmake --build", None),
    ("android.yml", "build", "javac", None),
    ("android.yml", "play", "tools/android_emulator.sh build", None),
    ("android.yml", "play", "tools/android_emulator.sh boot", None),
    ("android.yml", "play", "tools/walk_test.py", None),
    ("android.yml", "play", "tools/android_crash_test.py", None),
    ("card-games.yml", "build", "tools/game_maker/run_tests.py --all", None),
    ("game-engine.yml", "engine", "engine/build.py --out dist-engine --sizes", None),
    ("game-engine.yml", "engine", "engine/build.py --out dist-engine --archive", None),
    ("game-engine.yml", "engine", "tools/game_maker/engine/carts.py", None),
    ("game-engine.yml", "engine", "tools/game_maker/engine/test_engine.py", None),
    ("game-engine.yml", "engine", "tools/game_maker/test_pack.py --all", None),
    ("game-engine.yml", "engine", "tools/game_maker/test_talk_live.py", None),
    ("game-engine.yml", "engine", "tools/game_maker/walk_page.js", None),
    ("game-engine.yml", "play", "tools/game_maker/engine/play.py", None),
    ("card-games.yml", "build", "tools/pack_card_games.py", None),
    ("card-games.yml", "build", "sha256sum -c", None),
    ("esp32-qemu.yml", "load", "tools/esp32_qemu.py version", None),
    ("esp32-qemu.yml", "load", "tools/esp32_qemu.py fetch", None),
    ("esp32-qemu.yml", "load", "tools/esp32_qemu.py load", None),
    ("esp32-qemu.yml", "console", "pio run -e qemu", None),
    ("esp32-qemu.yml", "console", "tools/esp32_qemu.py version", None),
    ("esp32-qemu.yml", "console", "tools/esp32_qemu.py fetch", None),
    ("esp32-qemu.yml", "console", "tools/esp32_qemu.py console", None),
    ("esp32-qemu.yml", "console", "tools/esp32_qemu.py storage", None),
    ("esp32-qemu.yml", "console", "wasm/stuck/on_chip.py", None),
    ("esp32-qemu.yml", "console", "tools/esp32_qemu.py walk", None),
    ("pi-image.yml", "image", "tools/find_os_base.py", None),
    ("esp32-qemu.yml", "console", "tools/walk_test.py", "success() || failure()"),
    ("pi-image.yml", "image", "/build.sh 2>&1", None),
    ("pi-image.yml", "image", "tools/pi_qemu_smoke.sh", None),
    ("pi-image.yml", "image", "tools/pack_pi_update.py", None),
    ("pi-image.yml", "image", "tools/source_bundle.py", None),
    ("card-image.yml", "image", "tools/find_os_base.py", None),
    ("card-image.yml", "image", "/build.sh 2>&1", None),
    ("card-image.yml", "image", "tools/source_bundle.py", None),
    ("pi-image.yml", "news", "tools/image_news.py", None),
    ("card-image.yml", "news", "tools/image_news.py", None),
    ("card-update.yml", "update", "tools/pi_update_test.py", None),
    ("game-maker-installer.yml", "made", "tools/game_maker/installer/made.py --out dist-made", None),
    ("game-maker-installer.yml", "build", "tools/game_maker/installer/build.py", None),
    ("game-maker-installer.yml", "build", "Get-FileHash $line[-1]", None),
    ("game-maker-installer.yml", "build", "unins000.exe", None),
    ("game-maker-installer.yml", "build", "tools/game_maker/run_tests.py --all test_walls.py", None),
    ("game-maker-installer.yml", "fydeos", "tools/game_maker/installer/build_fydeos.py", None),
    ("game-maker-installer.yml", "fydeos", "sha256sum -c", None),
    ("game-maker-installer.yml", "fydeos", "docker run", None),
    ("game-maker-installer.yml", "npm", "tools/game_maker/test_npm.py", None),
    ("game-maker-installer.yml", "page", "walk_page.js --out", None),
    ("game-maker-installer.yml", "page", "walk_page.js --live --no-ai", "!cancelled()"),
    ("game-maker-installer.yml", "page", "walk_page.js --live --engine", "!cancelled()"),
    ("game-maker-parts.yml", "llama-debian12", "installer/llama-debian12.sh", None),
    ("game-maker-parts.yml", "llama-debian12", ".llama_debian12.sha256", None),
    ("game-maker-parts.yml", "kept", "try_parts.py keep", None),
    ("game-maker-parts.yml", "linux", "setup.sh --status && $TRY fetch", None),
    ("game-maker-parts.yml", "linux", "$TRY start", "!cancelled()"),
    ("game-maker-parts.yml", "linux", "file and address watched", "!cancelled()"),
    ("game-maker-parts.yml", "linux", "--network none --cap-add SYS_PTRACE", "!cancelled()"),
    ("game-maker-parts.yml", "linux", "a network it must not use", "!cancelled()"),
    ("game-maker-parts.yml", "linux", "$TRY watch-whole", "!cancelled()"),
    ("game-maker-parts.yml", "windows", "setup.ps1 --status", None),
    ("game-maker-parts.yml", "windows", "$env:TRY lacking", None),
    ("game-maker-parts.yml", "windows", "$env:TRY refused", None),
    ("game-maker-parts.yml", "windows", "$env:TRY runtime", None),
    ("game-maker-parts.yml", "windows", "$env:TRY start", None),
    ("game-maker-parts.yml", "windows", "$env:TRY whole", None),
    ("ci.yml", "plan", 'python "$c"', None),
    ("ci.yml", "plan", "check_docs.py --released",
     "github.ref == 'refs/heads/main' || github.base_ref == 'main'"),
    ("ci.yml", "build", "check_platforms.py --elf", None),
    ("ci.yml", "host", "cmake --build", REACHES_PC),
    ("ci.yml", "host", "tools/test_switches_test.py", REACHES_PC),
    ("ci.yml", "host", "tools/run_host_tests.py", "!cancelled()"),
    ("release.yml", "checks", '"$TAG" != "v$version"', None),
    ("release.yml", "checks", 'python "$c"', None),
    ("release.yml", "esp32", "pio run", None),
    ("release.yml", "esp32", "check_platforms.py --elf", None),
    ("release.yml", "esp32", "sha256sum -c", None),
    ("release.yml", "publish", "(cd cardgames && sha256sum -c", None),
    ("release.yml", "publish", "name: game-maker-installer\n", MAKER_ON),
    ("release.yml", "publish", "name: game-maker-installer-fydeos\n", MAKER_ON),
    ("release.yml", "publish", "(cd gamemaker && sha256sum -c", MAKER_ON),
    ("release.yml", "publish", 'gh release create "$card"', NOT_A_DRAFT),
    ("release.yml", "publish", 'gh release create "$TAG"', None),
    ("release.yml", "publish", "gh workflow run pages.yml", NOT_A_DRAFT),
)
# The called workflows, where a script that is not in HELD_STEPS is refused.
CALLED = [flow for flow in HELD_JOBS if flow not in ("ci.yml", "release.yml")]

# What the documents say of the game maker while PUBLISH_GAME_MAKER is off,
# and must not say while it is on.
MAKER_WORDS = "held back from the release"
MAKER_DOCS = ("README.md", "CLAUDE.md", "CONTRIBUTING.md", "AGENTS.md",
              "tools/game_maker/README.md")

_texts = {}


def read(*parts):
    """A file of the repository, or the altered copy notices() put there."""
    path = "/".join(parts)
    if path not in _texts:
        with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
            _texts[path] = handle.read().replace("\r\n", "\n")
    return _texts[path]


@functools.lru_cache(maxsize=128)
def strip_comments(text):
    """The text with whole-line comments removed, so a rule cannot be met by
    a comment that only mentions it."""
    return "\n".join(line for line in text.splitlines()
                     if not line.lstrip().startswith("#"))


@functools.lru_cache(maxsize=128)
def jobs(text):
    """{job id: its block of text}, from the top-level `jobs:` mapping."""
    body = re.search(r"^jobs:\n(.*)", text, re.M | re.S)
    if not body:
        return {}
    found, name, lines = {}, None, []
    for line in body.group(1).splitlines():
        head = re.match(r"^  ([A-Za-z0-9_-]+):\s*$", line)
        if head:
            if name:
                found[name] = "\n".join(lines)
            name, lines = head.group(1), []
        elif re.match(r"^\S", line):
            break
        elif name:
            lines.append(line)
    if name:
        found[name] = "\n".join(lines)
    return found


def needs(block):
    """The job's `needs:`, as a list."""
    one = re.search(r"^    needs:\s*\[([^\]]*)\]", block, re.M)
    if one:
        return [n.strip() for n in one.group(1).split(",") if n.strip()]
    one = re.search(r"^    needs:\s*(\S+)\s*$", block, re.M)
    if one:
        return [one.group(1)]
    many = re.search(r"^    needs:\s*\n((?:      - .*\n?)+)", block, re.M)
    if many:
        return [l.split("- ", 1)[1].strip() for l in many.group(1).splitlines()]
    return []


def bare(condition):
    """An `if:` without the ${{ }} round the whole of it, which GitHub reads
    the same. Round a part of it they stay: `${{ false }} && x` is a word,
    and a word is true."""
    whole = re.fullmatch(r"\$\{\{((?:(?!\}\}).)*)\}\}", condition.strip())
    return (whole.group(1) if whole else condition).strip()


def job_if(block):
    found = re.search(r"^    if:\s*(.+)$", block, re.M)
    return bare(found.group(1)) if found else None


@functools.lru_cache(maxsize=512)
def steps(block):
    """A job's steps, each as its own text."""
    return re.split(r"^(?=      - )", block, flags=re.M)[1:]


def step_if(step):
    found = re.search(r"^(?:      - |        )if:\s*(.+)$", step, re.M)
    return bare(found.group(1)) if found else None


def flow_jobs(name):
    return jobs(strip_comments(read(".github", "workflows", name)))


def check_held(problems):
    """Every test is there, runs when it should, and fails when it fails."""
    for flow, held in HELD_JOBS.items():
        found = flow_jobs(flow)
        if "continue-on-error" in strip_comments(read(".github", "workflows", flow)):
            problems.append("%s: something in it may fail and carry on "
                            "(continue-on-error)" % flow)
        for job, condition in held.items():
            if job not in found:
                problems.append("%s: no `%s` job" % (flow, job))
            elif job_if(found[job]) != condition:
                problems.append("%s: the %s job has `if: %s` where %s is held; "
                                "a job that does not run tests nothing"
                                % (flow, job, job_if(found[job]), condition or "no condition"))
        for job, block in found.items():
            if job not in held and (flow, job) not in NOT_A_CHECK:
                problems.append("%s: the %s job is not in HELD_JOBS (tools/"
                                "check_release_gate.py), so nothing would notice "
                                "it being switched off" % (flow, job))
            called = re.search(r"^    uses:\s*\./\.github/workflows/(\S+)", block, re.M)
            if called and called.group(1) not in HELD_JOBS:
                problems.append("%s: %s calls %s, which is not in HELD_JOBS "
                                "(tools/check_release_gate.py), so nothing would "
                                "notice a check in it being switched off"
                                % (flow, job, called.group(1)))
    for flow, job, command, condition in HELD_STEPS:
        ran = [step for step in steps(flow_jobs(flow).get(job, "")) if command in step]
        if not ran:
            problems.append("%s: the %s job no longer runs `%s`"
                            % (flow, job, command.strip()))
        for step in ran:
            if step_if(step) != condition:
                problems.append("%s: the step that runs `%s` has `if: %s` where "
                                "%s is held; skipped, it leaves the job green"
                                % (flow, command.strip(), step_if(step),
                                   condition or "no condition"))
            if CARRIES_ON.search(step) or ("| tee" in step and "pipefail" not in step):
                problems.append("%s: the step that runs `%s` goes on when a "
                                "command of it fails" % (flow, command.strip()))
    for flow in CALLED:
        for job in HELD_JOBS[flow]:
            known = [c for f, j, c, _ in HELD_STEPS if (f, j) == (flow, job)]
            for step in steps(flow_jobs(flow).get(job, "")):
                script = SCRIPT.search(step)
                if script and not any(command in step for command in known):
                    problems.append("%s: a step runs %s and is not in HELD_STEPS "
                                    "(tools/check_release_gate.py), so nothing "
                                    "would notice it being switched off"
                                    % (flow, script.group(1)))


def check_release(problems):
    text = strip_comments(read(".github", "workflows", "release.yml"))
    found = jobs(text)
    if not found:
        problems.append("release.yml: no jobs found")
        return

    publishers = sorted(n for n, b in found.items() if PUBLISHES.search(b))
    if publishers != ["publish"]:
        problems.append("release.yml: the one job that publishes must be "
                        "`publish`; publishing jobs found: %s"
                        % (", ".join(publishers) or "none"))

    publish = found.get("publish", "")
    missing = [g for g in GATES if g not in needs(publish)]
    if missing:
        problems.append("release.yml: publish does not need %s -- it would "
                        "publish without that gate" % ", ".join(missing))
    draft = re.search(r"^      draft:\n((?:        .*\n)+)", text, re.M)
    if not draft or not re.search(r"^        default:\s*false\s*$", draft.group(1), re.M):
        problems.append("release.yml: a run started by hand is a draft unless "
                        "somebody unticks its box (default: false is not "
                        "there), and a draft finishes no release")

    checks = found.get("checks", "")
    for needle, why in (
            ("BRAINO_VERSION", "compare the tag with BRAINO_VERSION"),
            ("SNAPSHOT", "refuse a snapshot"),
            ("tools/check_*.py", "run every tools/check_*.py by name"),
            ("check_about.py --release", "run check_about.py --release")):
        if needle not in checks:
            problems.append("release.yml: checks does not %s" % why)
    # The loop runs whatever tools/check_*.py there is, so the test rule holds
    # a release only while its checker is in the tree and the loop does not
    # pass over it.
    for path in (("tools", "check_game_tests.py"), ("tools", "game_tests_baseline.json")):
        if not os.path.isfile(os.path.join(ROOT, *path)):
            problems.append("%s is missing: a game or app could be released "
                            "without its tests" % "/".join(path))
    for skipped in re.findall(r'\[ "\$c" = (tools/check_\w+\.py) \] && continue', checks):
        if skipped != "tools/check_about.py":
            problems.append("release.yml: checks skips %s" % skipped)

    calls = {"gate": "walk.yml", "gate-cards": "walk.yml",
             "android": "android.yml", "pi": "pi-image.yml",
             "card": "card-image.yml", "cardgames": "card-games.yml",
             "esp32-qemu": "esp32-qemu.yml", "gamemaker": "game-maker-installer.yml",
             "card-update": "card-update.yml"}
    for job, flow in calls.items():
        block = found.get(job, "")
        if not re.search(r"^    uses:\s*\./\.github/workflows/%s\s*$"
                         % re.escape(flow), block, re.M):
            problems.append("release.yml: %s is not ./.github/workflows/%s"
                            % (job, flow))
        if "ref: ${{ needs.checks.outputs.tag }}" not in block:
            problems.append("release.yml: %s is not given the tag to build" % job)
    if not re.search(r"^      host-tests:\s*true\s*$", found.get("gate", ""), re.M):
        problems.append("release.yml: gate does not run the host tests "
                        "(host-tests: true)")
    if not CARD_GAMES_ON.search(found.get("gate-cards", "")):
        problems.append("release.yml: gate-cards does not walk with card games "
                        "on (card-games: true)")
    if CARD_GAMES_ON.search(found.get("gate", "")):
        problems.append("release.yml: gate walks with card games on; it is "
                        "the walk of the desktop program, gate-cards the other")

    esp32 = found.get("esp32", "")
    for needle in ("envs.py --product", "pack_release.py", "sha256sum -c"):
        if needle not in esp32:
            problems.append("release.yml: esp32 does not run `%s`" % needle)

    qemu = found.get("esp32-qemu", "")
    if "esp32" not in needs(qemu):
        problems.append("release.yml: esp32-qemu does not need esp32, so it "
                        "cannot start the images the release carries")
    if not re.search(r"^      artifact:\s*release-esp32\s*$", qemu, re.M):
        problems.append("release.yml: esp32-qemu does not start the release's "
                        "own images (artifact: release-esp32)")
    if "envs: ${{ needs.checks.outputs.esp32 }}" not in qemu:
        problems.append("release.yml: esp32-qemu is not given checks' list of "
                        "product environments")
    if "envs.py --product --matrix" not in checks:
        problems.append("release.yml: checks does not list the product "
                        "environments with `envs.py --product --matrix`")

    for needle, why in (
            ("release_ready.card_tags", "name the cards by tools/release_ready.py"),
            ("--latest=false", "keep the cards from being marked latest"),
            ("gh workflow run pages.yml", "start pages.yml when everything is out"),
            ("name: card-games", "take the card games cardgames built"),
            ("-card-games.zip.sha256", "verify the card games' checksum"),
            ("dist/*-card-games.zip", "attach the card games' zip"),
            ("dist/THIRD-PARTY-LICENSES.txt", "attach the libraries' licences"),
            ('gh release upload "$TAG" --repo "$GITHUB_REPOSITORY" --clobber "${files[@]}"',
             "give a release that is there the same files as a new one"),
            ("name: game-maker-installer\n", "take the installer gamemaker built"),
            ("sha256sum -c ./*.exe.sha256", "verify the game maker installer's checksum"),
            ("dist/*.exe dist/*.exe.sha256", "attach the game maker installer and its .sha256"),
            ("name: game-maker-installer-fydeos", "take the FydeOS installer gamemaker built"),
            ("sha256sum -c ./*-fydeos.sh.sha256", "verify the FydeOS installer's checksum"),
            ("dist/*-fydeos.sh dist/*-fydeos.sh.sha256",
             "attach the FydeOS installer and its .sha256")):
        if needle not in publish:
            problems.append("release.yml: publish does not %s" % why)
    for needle in ("pio run", "build.sh", "cmake"):
        if needle in publish:
            problems.append("release.yml: publish builds (`%s`); it publishes "
                            "only what the gated jobs built" % needle)


def permissions(block):
    """A job's own `permissions:`, as {what: read or write}."""
    found = re.search(r"^    permissions:\n((?:      .*\n?)+)", block, re.M)
    return dict(re.findall(r"^      ([\w-]+):\s*(\w+)", found.group(1), re.M)) if found else {}


def check_card_flow(problems, name, versioned):
    text = strip_comments(read(".github", "workflows", name))
    # GitHub starts nothing of a run in which a called workflow's job asks for
    # more than the job that calls it has, even a job that would not run.
    for caller, block in flow_jobs("release.yml").items():
        if "uses: ./.github/workflows/" + name not in block:
            continue
        given = permissions(block)
        for job, asked in ((job, permissions(b)) for job, b in jobs(text).items()):
            for what, how in asked.items():
                if given.get(what) not in (how, "write"):
                    problems.append("release.yml: its %s job does not give %s's %s job `%s: %s`, so "
                                    "GitHub would refuse to start the release" % (caller, name, job, what, how))
    on = re.search(r"^on:\n(.*?)(?=^\S)", text, re.M | re.S)
    if not on or not re.search(r"^  workflow_call:", on.group(1), re.M):
        problems.append("%s: not callable (no workflow_call), so release.yml "
                        "cannot build it as a job it needs" % name)
    if "ref: ${{ inputs.ref }}" not in text:
        problems.append("%s: does not check out the ref it is called with" % name)
    if versioned not in text:
        problems.append("%s: its publish job does not refuse %s; a version's "
                        "card is release.yml's to publish" % (name, versioned))


def check_pi(problems):
    text = strip_comments(read(".github", "workflows", "pi-image.yml"))
    for board in ("rpizero2w", "rpizerow"):
        if not re.search(r"board:\s*\[[^\]]*\b%s\b" % board, text):
            problems.append("pi-image.yml: the matrix does not build %s" % board)
    step = re.search(r"\n(      - name: [^\n]*\n(?:(?!      - ).*\n)*?"
                     r"[^\n]*tools/pi_qemu_smoke\.sh[^\n]*\n(?:(?!      - ).*\n)*)",
                     text + "\n")
    if not step:
        problems.append("pi-image.yml: no step runs tools/pi_qemu_smoke.sh")
    else:
        block = step.group(1)
        if "BRAINO_EXPECT_COMMIT" not in block:
            problems.append("pi-image.yml: the QEMU boot is not told which "
                            "commit Braino must report (BRAINO_EXPECT_COMMIT)")

    smoke = read("tools", "pi_qemu_smoke.sh")
    for needle, why in (
            ("braino.selftest=1", "start Braino with braino.selftest=1"),
            ("identify", "ask Braino to identify itself"),
            ('ok v="1"', "wait for the identify reply"),
            ('[ "$starts" -gt 1 ]', "fail when the card started Braino again, "
                                    "which is how a crash shows there"),
            ("BRAINO_EXPECT_COMMIT", "compare the commit Braino reports")):
        if needle not in smoke:
            problems.append("tools/pi_qemu_smoke.sh does not %s" % why)
    run = read("host", "rpizero2w", "board", "overlay", "usr", "bin", "braino-run")
    if "braino.selftest=1" not in run or "BRAINO_DISPLAY=none" not in run:
        problems.append("braino-run does not start Braino without a display "
                        "under braino.selftest=1, which the QEMU boot needs")


def check_android_pins(problems, script=None):
    script = script or strip_comments(read("tools", "android_emulator.sh"))
    pins = re.findall(r"^(\S+)\.zip \S+(?: \S+\))? ([0-9a-f]{64})$", script, re.M)
    named = " ".join(name for name, _ in pins)
    for what in ("emulator-linux_x64-", "platform-tools_r", "x86_64-30_r"):
        if not re.search(re.escape(what) + r"\d", named):
            problems.append("tools/android_emulator.sh: %s... is not one version "
                            "with its SHA-256" % what)
    if "sdkmanager" in script:
        problems.append("tools/android_emulator.sh: sdkmanager installs the newest "
                        "emulator there is, which nobody here has seen")
    if "sha256sum -c" not in script:
        problems.append("tools/android_emulator.sh: does not check what it downloaded")


# Where a Raspberry Pi card's partitions are. The update that keeps the
# players (tools/pack_pi_update.py, host/card-update/Update-Braino-Card.cmd) writes a
# release's boot and system partitions over a card's, and refuses a card whose
# partitions start or end anywhere else -- so moving one strands every card
# already written on the image, whose players can then be kept only by hand.
PI_LAYOUT = {
    "genimage.cfg": (r"image boot\.vfat \{(?:(?!\nimage ).)*?^\tsize = 64M$",
                     r"partition boot \{(?:(?!\n\tpartition ).)*?^\t\toffset = 4M$"),
}
PI_ROOTFS_SIZE = 'BR2_TARGET_ROOTFS_EXT2_SIZE="320M"'


def check_pi_update(problems):
    text = strip_comments(read(".github", "workflows", "pi-image.yml"))
    smoke = text.find("run: tools/pi_qemu_smoke.sh")
    pack = text.find("python3 tools/pack_pi_update.py")
    if pack < 0:
        problems.append("pi-image.yml: does not pack the update that keeps the "
                        "players (tools/pack_pi_update.py)")
    elif smoke < 0 or pack < smoke:
        problems.append("pi-image.yml: packs the update before the QEMU boot; "
                        "it must be taken from the image that answered")
    for needle in ("braino-${{ matrix.board }}-update.zip",
                   "braino-${{ matrix.board }}-update.sha256",
                   "Update-Braino-Card.cmd"):
        if needle not in text.split("Upload the card image", 1)[-1]:
            problems.append("pi-image.yml: the card artifact does not carry %s"
                            % needle)
    publish = jobs(strip_comments(read(".github", "workflows", "release.yml"))).get("publish", "")
    for board in ("rpizero2w", "rpizerow"):
        if not re.search(r"sha256sum -c [^\n]*braino-%s-update\.sha256" % board, publish):
            problems.append("release.yml: publish does not check that the %s "
                            "update is there and matches its checksum" % board)
    for board in ("rpizero2w", "rpizerow"):
        cfg = read("host", board, "board", "genimage.cfg")
        for pattern in PI_LAYOUT["genimage.cfg"]:
            if not re.search(pattern, cfg, re.M | re.S):
                problems.append("host/%s/board/genimage.cfg: the boot partition "
                                "is no longer 64M at 4M. An update cannot be put "
                                "over a card laid out the old way; if this is "
                                "meant, say so in the release notes and change "
                                "PI_LAYOUT here" % board)
        defconfig = read("host", board, "configs", "braino_%s_defconfig" % board)
        if PI_ROOTFS_SIZE not in defconfig:
            problems.append("host/%s: the system partition is no longer %s. An "
                            "update cannot be put over a card laid out the old "
                            "way; if this is meant, say so in the release notes "
                            "and change PI_ROOTFS_SIZE here"
                            % (board, PI_ROOTFS_SIZE))
    # One updater for every card, and it goes out on both releases.
    for flow in ("pi-image.yml", "card-image.yml"):
        if "host/card-update/Update-Braino-Card.cmd" not in strip_comments(read(".github", "workflows", flow)):
            problems.append("%s: does not take host/card-update/Update-Braino-Card.cmd "
                            "into the card's release" % flow)
    script = read("host", "card-update", "Update-Braino-Card.cmd")
    for needle, why in (("Refusing: $($p.Name) would reach BRAINODATA.",
                         "refuse a write that reaches the data partition"),
                        ("BRAINODATA changed while", "read the data partition before and after"),
                        ("Get-FileHash", "check the update's SHA-256"),
                        ("if ($d.Own -or $d.Size -le 0) { continue }",
                         "leave the computer's own disks out of the list")):
        if needle not in script:
            problems.append("host/card-update/Update-Braino-Card.cmd does not %s" % why)

    # Those three are words in a file. What shows that the script works is the
    # test that runs it.
    flow = strip_comments(read(".github", "workflows", "card-update.yml"))
    for needle, why in (("workflow_call", "be callable (workflow_call)"),
                        ("ref: ${{ inputs.ref }}", "check out the ref it is called with"),
                        ("runs-on: windows-", "run on Windows, where the updater runs")):
        if needle not in flow:
            problems.append("card-update.yml: does not %s" % why)
    if not re.search(r"^\s+run: python tools/pi_update_test\.py$", flow, re.M):
        problems.append("card-update.yml: does not run the whole of tools/pi_update_test.py")
    if "continue-on-error" in flow or re.search(r"^\s+if:", flow, re.M):
        problems.append("card-update.yml: the test may be skipped or fail quietly")
    pi = jobs(text)
    if "card-update" not in needs(pi.get("publish", "")) or not re.search(
            r"^    uses:\s*\./\.github/workflows/card-update\.yml\s*$", pi.get("card-update", ""), re.M):
        problems.append("pi-image.yml: publish does not need card-update.yml, so a test "
                        "build could carry an update script nobody ran")
    test = read("tools", "pi_update_test.py")
    if ('if options[0] not in ("-CardImage", "-PretendDrives"):' not in test
            or len(re.findall(r"cmd\.exe", test)) != 1):
        problems.append("tools/pi_update_test.py must start the updater in one place, which "
                        "refuses a run without a made-up card (-CardImage or -PretendDrives)")


def check_esp32_qemu(problems):
    text = strip_comments(read(".github", "workflows", "esp32-qemu.yml"))
    for needle, why in (
            ("workflow_call", "be callable (workflow_call)"),
            ("ref: ${{ inputs.ref }}", "check out the ref it is called with"),
            ("tools/esp32_qemu.py load", "start every image (esp32_qemu.py load)"),
            ("tools/esp32_qemu.py console", "boot env:qemu to its console "
                                            "(esp32_qemu.py console)"),
            ("tools/esp32_qemu.py storage", "fill the console's storage "
                                            "(esp32_qemu.py storage)"),
            ("tools/esp32_qemu.py walk", "walk env:qemu's screens "
                                         "(esp32_qemu.py walk)"),
            ("--expect-commit", "tell the console check which commit to expect"),
            ("pio run -e qemu", "build env:qemu")):
        if needle not in text:
            problems.append("esp32-qemu.yml: does not %s" % why)
    script = read("tools", "esp32_qemu.py")
    for needle, why in (
            ("APP_FIRST_LINE", "wait for the app's own first line, which only "
                               "an app the bootloader verified and started prints"),
            ("-no-reboot", "stop QEMU at the first reset, so a bootloader that "
                           "finds no app fails rather than looping"),
            ('"identify"', "ask the console to identify itself"),
            ("expect_commit", "compare the commit the console reports"),
            ('"screendump"', "photograph the panel during the walk"),
            ("WALK_TROUBLE", "fail the walk on a stall or a reset")):
        if needle not in script:
            problems.append("tools/esp32_qemu.py does not %s" % why)


# The tests of the two PC builds a release rests on, which tools/pc_tests.py
# runs side by side for walk.yml's one step: the build, the script, and what
# it must be given.
HELD_TESTS = (
    ("plain", "tools/walk_test.py", "--pose"),
    ("plain", "tools/walk_consoles_test.py", ""),
    ("plain", "tools/test_switches_test.py", "--expect honoured"),
    ("plain", "tools/phone_guard_test.py", ""),
    ("plain", "tools/pi_crash_test.py", ""),
    ("cards", "tools/walk_test.py", "--apps {apps}"),
    ("cards", "tools/walk_consoles_test.py", "--apps {apps}"),
    ("cards", "tools/about_fit_test.py", ""),
    ("cards", "tools/quiz_fit_test.py", ""),
    ("cards", "wasm/sandbox/check.py", ""),
    ("cards", "wasm/sandbox/two_folders.py", ""),
    ("cards", "wasm/sandbox/wake.py", "{apps}/tapsquare"),
    ("cards", "wasm/stuck/check.py", ""),
    ("cards", "wasm/stuck/no_memory.py", ""),
    ("cards", "tools/game_maker/cli.py", "test tapsquare --program {braino}"),
)


def held_tests(tests):
    """What a list of the PC builds' tests lacks of HELD_TESTS."""
    out = []
    for build, script, given in HELD_TESTS:
        runs = [test for test in tests if test[1] == build and test[3] == script]
        if not runs or any(given not in test[4] for test in runs):
            out.append("the %s build no longer runs `%s`%s"
                       % (build, script, " with " + given if given else ""))
    return out


def tried_tests(tests):
    """The exit status of tools/pc_tests.py with these tests in its list."""
    kept, argv = pc_tests.TESTS, sys.argv
    pc_tests.TESTS, sys.argv = tests, ["pc_tests.py", "braino", "--at-once", "2"]
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            return pc_tests.main()
    finally:
        pc_tests.TESTS, sys.argv = kept, argv


def check_pc_tests(problems):
    found = held_tests(pc_tests.TESTS) + pc_tests.problems()
    for i, test in enumerate(pc_tests.TESTS):
        without = pc_tests.TESTS[:i] + pc_tests.TESTS[i + 1:]
        kept, pc_tests.TESTS = pc_tests.TESTS, without
        if not held_tests(without) and not pc_tests.problems():
            found.append("%s taken out of the %s build's list is not noticed" % (test[0], test[1]))
        pc_tests.TESTS = kept
    for build in ("plain", "cards"):
        some = " ".join(given for _, of, _, script, given in pc_tests.GAME_TESTS
                        if of == build and script == "tools/walk_test.py")
        for needed in ("setup", "guest", "admin-games", "splash", "small"):
            if not re.search(r"--only %s\b" % needed, some) or some.count("--games {games}") != 2:
                found.append("a change to one game walks no %r in the %s build" % (needed, build))
    good, bad = [("%s" % n, "plain", 1, "-c", what) for n, what in (("good", "pass"), ("bad", "raise(SystemExit(3))"))]
    if tried_tests([good]) != 0 or tried_tests([bad, good]) == 0 or tried_tests([good, bad]) == 0:
        found.append("it does not fail when, and only when, one of its tests fails")
    problems.extend("tools/pc_tests.py: " + p for p in found)


def check_called(problems):
    # How the walk is built and called; what it runs is HELD_STEPS.
    walk = strip_comments(read(".github", "workflows", "walk.yml"))
    for needle in ("workflow_call", "-fsanitize=address,undefined",
                   "card-games:", "-DBRAINO_CARD_GAMES=", "--apps"):
        if needle not in walk:
            problems.append("walk.yml: no `%s`" % needle)
    if re.search(r"(pc_tests\.py|set --).*--(test|list)\b", walk):
        problems.append("walk.yml: it runs some of tools/pc_tests.py's tests, not all")
    # Only ci.yml's plan may ask for fewer games, and a walk may be missing
    # only when it said so: a release walks every screen.
    if 'if [ "$GAMES" != all ]' not in walk or not re.search(r"games:\n.*\n.*\n\s+default: all\n", walk):
        problems.append("walk.yml: it does not walk every game unless it is told which")
    if re.search(r"^\s+games:", strip_comments(read(".github", "workflows", "release.yml")), re.M):
        problems.append("release.yml: it names games to walk; a release walks them all")
    android = strip_comments(read(".github", "workflows", "android.yml"))
    if "workflow_call" not in android:
        problems.append("android.yml: not callable (no workflow_call)")
    if "upload-artifact" in android or "gh release" in android:
        problems.append("android.yml: Android is in CI, not CD -- it uploads "
                        "or publishes nothing")
    # Android's long sections: every one that walk_test.py can play there, at
    # night and before a release, and a change is not made to wait for them.
    part = re.search(r"part: \$\{\{ fromJSON\(inputs\.everything && '(\[[^']*\])' \|\| '(\[[^']*\])'\) \}\}", android)
    walk = read("tools", "walk_test.py")
    body = walk[walk.index("def one_console("):]
    sections = set(re.findall(r'\bwant\("([\w-]+)"\)', body[:body.index("\ndef ", 1)]))
    if not part:
        problems.append("android.yml: play does not say which parts it plays with `everything` and without")
    else:
        long, short = (json.loads(one) for one in part.groups())
        if short != ["--play wordsearch"]:
            problems.append("android.yml: a change plays %s, not Word Search alone" % short)
        if len(sections) < 5 or set(long) != set(short) | {"--only " + one for one in sections}:
            problems.append("android.yml: with `everything` it plays %s, and one_console() has the "
                            "sections %s" % (long, ", ".join(sorted(sections))))
    if "--on android ${{ matrix.part }}" not in android:
        problems.append("android.yml: play does not walk the part its job is for")
    for flow, says in (("ci.yml", "${{ github.event_name == 'workflow_dispatch' }}"), ("release.yml", "true")):
        called = jobs(strip_comments(read(".github", "workflows", flow))).get("android", "")
        if not re.search(r"^\s+everything: %s\s*$" % re.escape(says), called, re.M):
            problems.append("%s: android is not called with `everything: %s`" % (flow, says))
    games = strip_comments(read(".github", "workflows", "card-games.yml"))
    for needle in ("workflow_call", "ref: ${{ inputs.ref }}",
                   "tools/pack_card_games.py", "sha256sum -c", "name: card-games"):
        if needle not in games:
            problems.append("card-games.yml: no `%s`" % needle)
    if "gh release" in games:
        problems.append("card-games.yml: it publishes; it builds and uploads, "
                        "and release.yml publishes")
    maker = strip_comments(read(".github", "workflows", "game-maker-installer.yml"))
    for needle in ("workflow_call", "ref: ${{ inputs.ref }}",
                   "tools/game_maker/installer/build.py", "Get-FileHash",
                   "unins000.exe", "name: game-maker-installer"):
        if needle not in maker:
            problems.append("game-maker-installer.yml: no `%s`" % needle)
    if "gh release" in maker:
        problems.append("game-maker-installer.yml: it publishes; it builds, "
                        "tries and uploads, and release.yml publishes")
    # An installer without the engine and the console opens and makes no game.
    for job, needle in (("build", "--iscc $env:ISCC --made dist-made"),
                        ("fydeos", "--out dist-fydeos --made dist-made"),
                        ("npm", "--fetch --made dist-made")):
        text = jobs(maker).get(job, "")
        if needle not in text or not re.search(r"^    needs: made\s*$", text, re.M):
            problems.append("game-maker-installer.yml: %s does not carry what the made job built" % job)
    fydeos = jobs(maker).get("fydeos", "")
    for needle in ("tools/game_maker/installer/build_fydeos.py", "sha256sum -c",
                   "docker run", "installer/fydeos/try-in-debian.sh",
                   "name: game-maker-installer-fydeos"):
        if needle not in fydeos:
            problems.append("game-maker-installer.yml: the fydeos job has no `%s`" % needle)
    ci = flow_jobs("ci.yml")
    # A pull request that is not measured against dev is tested whole, or its
    # green result goes with it when it is pointed there.
    for needle in ('--base "$BASE" --head "$HEAD" --whole)"', '|| [ "$WHOLE" = true ]; then',
                   '--branch "$GITHUB_REF_NAME" --base "$BASE" --head "$HEAD"',
                   "BASE: ${{ github.base_ref }}", "HEAD: ${{ github.head_ref }}"):
        if needle not in strip_comments(ci.get("plan", "")):
            problems.append("ci.yml: plan has no `%s`" % needle)
    for job, flow in (("walk", "walk.yml"), ("walk-cards", "walk.yml"),
                      ("android", "android.yml"), ("cardgames", "card-games.yml"),
                      ("game-engine", "game-engine.yml"),
                      ("gamemaker", "game-maker-installer.yml"),
                      ("esp32-qemu", "esp32-qemu.yml"),
                      ("card-update", "card-update.yml")):
        if not re.search(r"^    uses:\s*\./\.github/workflows/%s\s*$"
                         % re.escape(flow), ci.get(job, ""), re.M):
            problems.append("ci.yml: %s does not call %s, so a pull request "
                            "and a release would not run the same check"
                            % (job, flow))
    for job in ("walk", "walk-cards"):
        if ('[ "${{ needs.%s.result }}" = "success" ] || [ "${{ needs.plan.outputs.walk }}" '
                '= "none" ] || exit 1' % job) not in ci.get("verify", ""):
            problems.append("ci.yml: verify takes a skipped %s for a pass though plan "
                            "did not say that there is nothing to walk" % job)
    if not CARD_GAMES_ON.search(ci.get("walk-cards", "")):
        problems.append("ci.yml: walk-cards does not walk with card games on "
                        "(card-games: true)")
    # Judged means on a line that fails the check, not only echoed. plan has
    # a line of its own, because it may not be skipped; the rest may.
    verify = ci.get("verify", "")
    judged = " ".join(line for line in verify.splitlines()
                      if "for result in" in line or line.rstrip().endswith("|| exit 1"))
    for job in ci:
        if job != "verify" and (job not in needs(verify)
                                or "needs.%s.result }}" % job not in judged):
            problems.append("ci.yml: verify does not need and judge %s, so a "
                            "pull request could merge with it failing" % job)
    if not re.search(r"success\|skipped\) ;;\n\s*\*\) exit 1 ;;", verify):
        problems.append("ci.yml: verify lets a job through that neither "
                        "passed nor was skipped")


def check_game_maker(problems):
    """Everything about the game maker in a release follows the one switch."""
    release = flow_jobs("release.yml")
    for job, needle, why in (
            ("checks", "game-maker: ${{ steps.maker.outputs.game-maker }}",
             "give the later jobs the switch"),
            ("checks", "release_ready.py --game-maker", "read the switch from the tag"),
            ("gamemaker", "held-back: ${{ needs.checks.outputs.game-maker != 'true' }}",
             "hold the installers back by the switch"),
            ("publish", "GAME_MAKER: ${{ needs.checks.outputs.game-maker }}",
             "attach the installers by the switch")):
        if needle not in release.get(job, ""):
            problems.append("release.yml: %s does not %s" % (job, why))
    maker = strip_comments(read(".github", "workflows", "game-maker-installer.yml"))
    if not re.search(r"^      held-back:\n(?:        .*\n)*?        type: boolean\n"
                     r"(?:        .*\n)*?        default: false$", maker, re.M):
        problems.append("game-maker-installer.yml: held-back is not a boolean "
                        "that is off unless release.yml says otherwise")
    if "held-back" in flow_jobs("ci.yml").get("gamemaker", ""):
        problems.append("ci.yml: gamemaker holds the installers back; only a "
                        "release can, or nothing would try them meanwhile")


def check_maker_words(problems):
    """The documents and the release's notes say what the switch says."""
    on = release_ready.PUBLISH_GAME_MAKER
    for doc in MAKER_DOCS:
        said = MAKER_WORDS in " ".join(read(doc).split())
        if said == on:
            problems.append("%s: the game maker is %s (PUBLISH_GAME_MAKER in "
                            "tools/release_ready.py), and this file %s \"%s\""
                            % (doc, "published" if on else "held back",
                               "still says it is" if on else "does not say so in the words",
                               MAKER_WORDS))
    version = release_ready.app_version()
    if not on and "SNAPSHOT" not in version.upper() and names_game_maker(version):
        problems.append("CHANGELOG.md: the %s section names the game maker, "
                        "which this release does not publish; the release's "
                        "notes are lifted from it" % version)


def names_game_maker(version):
    """How often a version's CHANGELOG section says "game maker"."""
    section = re.search(r"^## %s\b.*?\n(.*?)(?=^## |\Z)" % re.escape(version),
                        read("CHANGELOG.md"), re.M | re.S)
    return len(re.findall(r"game maker", section.group(1), re.I)) if section else 0


def check_pages(problems):
    found = jobs(strip_comments(read(".github", "workflows", "pages.yml")))
    if "release_ready.py" not in found.get("ready", ""):
        problems.append("pages.yml: no `ready` job asking tools/release_ready.py")
    build = found.get("build", "")
    if "ready" not in needs(build) or job_if(build) != "needs.ready.outputs.ready == 'true'":
        problems.append("pages.yml: build does not wait for every release of "
                        "the version on main to be out "
                        "(needs: ready, if: needs.ready.outputs.ready == 'true')")
    live = found.get("live", "")
    if (needs(live) != ["deploy"] or job_if(live) or "continue-on-error" in live
            or not re.search(r"^        run: python3 tools/live_site\.py --wait \d+$", live, re.M)
            or re.search(r"^        if:", live, re.M)):
        problems.append("pages.yml: the last job, `live`, must run tools/live_site.py --wait "
                        "after every deploy (needs: deploy), with nothing to skip it")
    problems.extend("tools/live_site.py " + wrong for wrong in live_site.trials())


def check_others(problems):
    allowed = {"release.yml", "pi-image.yml", "card-image.yml"}
    for name in sorted(os.listdir(FLOWS)):
        if not name.endswith((".yml", ".yaml")) or name in allowed:
            continue
        if "gh release create" in strip_comments(read(".github", "workflows", name)):
            problems.append("%s creates a release; only release.yml publishes "
                            "a version (and the card workflows a test build)"
                            % name)


def flow_problems():
    """What the workflows, and the scripts they run, get wrong."""
    problems = []
    check_held(problems)
    check_release(problems)
    check_card_flow(problems, "pi-image.yml", "card-rpi-v[0-9]*")
    check_card_flow(problems, "card-image.yml", "card-rg40xxv-v[0-9]*")
    check_pi(problems)
    check_android_pins(problems)
    check_pi_update(problems)
    check_esp32_qemu(problems)
    check_called(problems)
    check_game_maker(problems)
    check_pages(problems)
    check_others(problems)
    return problems


def with_line(block, line, indent):
    """A job or a step with one more line of its own, in place of the one
    that says the same thing."""
    key = line.split(":")[0]
    head, *rest = block.split("\n")
    rest = [r for r in rest if not re.match(" {%d}%s:" % (indent, key), r)]
    return "\n".join([head, " " * indent + line] + rest)


def switched_off():
    """(what was done, the workflow, its text with that done): every way this
    check knows of switching off something it holds."""
    for flow, job, command, _ in HELD_STEPS:
        text = strip_comments(read(".github", "workflows", flow))
        for step in steps(jobs(text)[job]):
            if command not in step:
                continue
            line = next(l for l in step.split("\n") if command.strip() in l)
            what = "%s, `%s`: " % (flow, command.strip())
            yield what + "if: false", flow, text.replace(step, with_line(step, "if: false", 8))
            yield (what + "continue-on-error", flow,
                   text.replace(step, with_line(step, "continue-on-error: true", 8)))
            yield what + "|| true", flow, text.replace(step, step.replace(line, line + " || true"))
            yield what + "taken out", flow, text.replace(step, "")
    for flow, held in HELD_JOBS.items():
        text = strip_comments(read(".github", "workflows", flow))
        for job in held:
            block = "  %s:\n%s" % (job, jobs(text)[job])
            what = "%s, the %s job: " % (flow, job)
            yield what + "if: false", flow, text.replace(block, with_line(block, "if: false", 4))
            yield what + "taken out", flow, text.replace(block, "")
    for flow, job, needed in (("ci.yml", "verify", needs(flow_jobs("ci.yml")["verify"])),
                              ("release.yml", "publish", GATES)):
        text = strip_comments(read(".github", "workflows", flow))
        listed = re.search(r"^    needs: \[.*\]$", jobs(text)[job], re.M).group(0)
        for name in needed:
            left = "    needs: [%s]" % ", ".join(n for n in needs(listed) if n != name)
            yield "%s: %s no longer needs %s" % (flow, job, name), flow, text.replace(listed, left)
    text = strip_comments(read(".github", "workflows", "ci.yml"))
    for job in needs(jobs(text)["verify"]):
        yield ("ci.yml: verify no longer judges " + job, "ci.yml",
               re.sub(r' "\$\{\{ needs\.%s\.result \}\}"(?! = )|^.*"\$\{\{ needs\.%s\.result \}\}" = .*$'
                      % (job, job), "", text, flags=re.M))
    for what, flow, was, now in (
            ("release.yml: a card job may not write the issue its workflow asks to", "release.yml",
             "      issues: write\n", ""),
            ("android.yml: a section left out", "android.yml", ', "--only party"', ""),
            ("android.yml: every job plays the same", "android.yml", "--on android ${{ matrix.part }}",
             "--on android --play wordsearch"),
            ("release.yml: Android's long sections not asked for", "release.yml", "everything: true",
             "everything: false"),
            ("ci.yml: Android's long sections not asked for at night", "ci.yml",
             "everything: ${{ github.event_name == 'workflow_dispatch' }}", "everything: false")):
        yield what, flow, strip_comments(read(".github", "workflows", flow)).replace(was, now)


def notices():
    """(how many ways of switching something off were tried, the ones this
    check said nothing about). A check that cannot see a test go is no check,
    and reading it does not show that: it had read as if it held the walk."""
    tried, missed = 0, []
    for what, flow, altered in list(switched_off()):
        path = ".github/workflows/" + flow
        kept = _texts[path]
        _texts[path] = altered
        tried += 1
        if altered == strip_comments(kept) or not flow_problems():
            missed.append(what)
        _texts[path] = kept
    return tried, missed


def main():
    problems = flow_problems()
    check_pc_tests(problems)
    check_maker_words(problems)
    tried = 0
    if not problems:
        tried, missed = notices()
        problems = ["switched off in a copy of the text, and this check did not "
                    "notice: " + what for what in missed]
    if problems:
        print("check_release_gate: %d problem(s)" % len(problems))
        for problem in problems:
            print("  - " + problem)
        return 1
    print("check_release_gate: OK -- publish needs %s; the Pi images and "
          "the ESP32 images start in QEMU; the site waits for every release; "
          "%d ways of switching a check off tried, each noticed"
          % (", ".join(GATES), tried))
    if release_ready.PUBLISH_GAME_MAKER:
        print("  The game maker's two installers are built and published "
              "(PUBLISH_GAME_MAKER in tools/release_ready.py).")
        return 0
    print("  The game maker is held back: a release builds and publishes "
          "nothing of it (PUBLISH_GAME_MAKER in tools/release_ready.py).")
    version = release_ready.app_version()
    named = names_game_maker(version)
    if named:
        print("  CHANGELOG.md's %s section still names it %d times. The "
              "release's notes are lifted from there, so this check stops the "
              "release until it does not." % (version, named))
    return 0


if __name__ == "__main__":
    sys.exit(main())
