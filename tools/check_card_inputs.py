# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hold card-image.yml and pi-image.yml to tools/card_inputs.py, the one
definition of what each Linux card image is built from.

A workflow cannot compute its own `paths:` filters, so they are the one list
that has to be written out in YAML. This check keeps those copies from
drifting, and keeps a second list from growing anywhere else. For both:

- its two `paths:` filters (pull_request and push) are exactly the list in
  card_inputs.py, and what they leave out as the ESP32's alone (ESP32_ONLY)
  is exactly what host/cmake/BrainoSources.cmake does not compile;
- its BUILDROOT is the release each build.sh builds with, or a stored base
  would be unpacked beside a Buildroot build.sh cannot find;
- it finds its base with tools/find_os_base.py, which takes only one that dev
  or main of this repository stored, and names the base and the download
  cache after the key that gives, never after a hashFiles() list of its own;
- it stores a base only on a push to dev or main or in the weekly build, and
  the Raspberry Pi's only after the image has answered in QEMU;
- it has a weekly build, and that takes neither a base nor the kept sources;
- its os-base.sh asks card_inputs.py rather than listing files;
- its source bundle is put right and looked into by tools/source_bundle.py
  before it is packed, which is tried here on a made-up one: a licence that
  changed since the system was stored, a text that is missing or old;
- every rule still matches a file, so the table cannot keep a rule for a file
  that has gone and look as if it covered something.

    python tools/check_card_inputs.py
"""

import datetime
import fnmatch
import os
import re
import sys
import tarfile
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import card_inputs  # noqa: E402
import find_os_base  # noqa: E402
import repo_files  # noqa: E402
import source_bundle  # noqa: E402

ROOT = card_inputs.ROOT
# workflow: (its paths, the boards it builds, its os-base.sh, the name of a base)
WORKFLOWS = {
    "card-image.yml": (card_inputs.TRIGGER_PATHS, ("rg40xxv",),
                       "host/rg40xxv/os-base.sh", "rg40xxv-os-"),
    "pi-image.yml": (card_inputs.PI_TRIGGER_PATHS, ("rpizero2w", "rpizerow"),
                     "host/rpizero2w/os-base.sh", "${{ matrix.board }}-os-"),
}
KEY = "${{ steps.base.outputs.key }}"
NO_BASE = "steps.base.outputs.run == ''"
KEPT_FROM = ("(github.ref == 'refs/heads/dev' || github.ref == 'refs/heads/main')")
STORES = "%s && (github.event_name == 'push' || github.event_name == 'schedule') && %s" % (
    NO_BASE, KEPT_FROM)
RESTORES = ("steps.base.outputs.run != '' && steps.base.outputs.age >= 60 && "
            "github.event_name == 'push' && " + KEPT_FROM)


def read(*path):
    with open(os.path.join(ROOT, *path), encoding="utf-8") as handle:
        return handle.read()


def paths_filters(text):
    """{event: [patterns]} for every `paths:` list under `on:`."""
    on = re.search(r"^on:\n(.*?)(?=^\S)", text, re.M | re.S)
    if not on:
        return {}
    found, event = {}, None
    lines = on.group(1).splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        head = re.match(r"^  (\w+):", line)
        if head:
            event = head.group(1)
        if re.match(r"^    paths:\s*$", line):
            items = []
            i += 1
            while i < len(lines) and re.match(r"^      - ", lines[i]):
                items.append(lines[i].split("- ", 1)[1].strip().strip('"\''))
                i += 1
            found[event] = items
            continue
        i += 1
    return found


def steps(text):
    """[(the step's `if:` or "", its lines without comments)], in order."""
    text = "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("#"))
    found = []
    for block in re.split(r"^      - ", text.split("\njobs:\n")[1], flags=re.M)[1:]:
        condition = re.search(r"^        if: (.*)$", block, re.M)
        found.append((condition.group(1).strip() if condition else "", block))
    return found


def check_workflow(name, problems):
    paths, boards, os_base, artifact = WORKFLOWS[name]
    text = read(".github", "workflows", name)

    filters = paths_filters(text)
    for event in ("pull_request", "push"):
        got = filters.get(event)
        if got is None:
            problems.append("%s has no `paths:` filter on %s" % (name, event))
        elif tuple(got) != paths:
            problems.append(
                "%s's %s paths are not the ones in tools/card_inputs.py.\n"
                "      workflow:  %s\n      expected:  %s"
                % (name, event, ", ".join(got), ", ".join(paths)))

    match = re.search(r"^\s+BUILDROOT:\s*(\S+)\s*$", text, re.M)
    for board in boards:
        wanted = card_inputs.buildroot_version(board)
        if not match or match.group(1) != wanted:
            problems.append("%s fetches %s but host/%s/build.sh builds with %s"
                            % (name, match.group(1) if match else "no BUILDROOT", board, wanted))

    if not re.search(r'^  schedule:\n    - cron: "', text, re.M):
        problems.append("%s has no weekly build, the one that proves the system still "
                        "builds from source" % name)
    for call in re.findall(r"hashFiles\(([^)]*)\)", text):
        problems.append("%s names something by hashFiles(%s); use the key from "
                        "tools/find_os_base.py, which is the one definition" % (name, call))

    found = steps(text)
    commands = [step for _, step in found]

    def where(needle):
        return [i for i, step in enumerate(commands) if needle in step]

    if len(where("tools/find_os_base.py")) != 1:
        problems.append("%s must find its base with one step of tools/find_os_base.py" % name)
    if "gh api" in text:
        problems.append("%s looks for artifacts itself; which base may be used is "
                        "tools/find_os_base.py's to say" % name)

    base = "name: " + artifact
    if len(where(base + KEY)) != len(where(base)) or not where(base):
        problems.append("%s must name every base %s%s" % (name, artifact, KEY))
    stored = 0
    for i in where(base):
        condition, step = found[i]
        if "actions/upload-artifact@" not in step:
            continue
        fresh = "/base/" not in step
        stored += fresh
        if condition != (STORES if fresh else RESTORES):
            problems.append("%s stores an OS base `if: %s`; a base goes into published "
                            "images, so it may come only from `%s`"
                            % (name, condition, STORES if fresh else RESTORES))
        if fresh and name == "pi-image.yml" and i < max(where("tools/pi_qemu_smoke.sh") or [len(found)]):
            problems.append("pi-image.yml stores a base before its image has answered in QEMU")
    if stored != 1:
        problems.append("%s must store the OS base of a full build in one step" % name)

    for i in where("actions/cache"):
        condition, step = found[i]
        wanted = STORES if "cache/save@" in step else NO_BASE + " && github.event_name != 'schedule'"
        if "-dl-" not in step or KEY not in step or condition != wanted:
            problems.append("%s: a cache must be the downloaded sources, named by %s, "
                            "`if: %s`" % (name, KEY, wanted))

    script = read(*os_base.split("/"))
    if script.count('python3 "$CARD_INPUTS"') < 2:
        problems.append("%s must take its key and its list of OS inputs from "
                        "tools/card_inputs.py" % os_base)


def check_rules(problems):
    for board, (rules, _) in card_inputs.BOARDS.items():
        names = card_inputs.files(board)
        for pattern, kind in rules:
            if not any(fnmatch.fnmatchcase(rel, pattern) for rel in names):
                problems.append("tools/card_inputs.py's rule %r (%s) matches no file %s is "
                                "built from" % (pattern, kind, board))


def check_esp32_only(problems):
    """ESP32_ONLY against the two CMake files, a file at a time."""
    cmake = read("host", "cmake", "BrainoSources.cmake")
    out = [re.compile(rule.replace("\\\\", "\\")) for rule in re.findall(
        r'list\(FILTER FIRMWARE_SOURCES EXCLUDE REGEX\s+"([^"]+)"\)', cmake)]
    globs = re.findall(r'"\$\{REPO_ROOT\}/(src/[\w/]*\*\.cpp)"', cmake)
    named = set(re.findall(r'"\$\{REPO_ROOT\}/(src/[\w/]+\.cpp)"', cmake))
    if not out or not globs or not named:
        problems.append("host/cmake/BrainoSources.cmake no longer says what it compiles in "
                        "the words this check reads")
        return
    boards = set(re.findall(r"include/boards/\w+\.h|boards/\w+\.h",
                            read("host", "CMakeLists.txt")))
    for path in repo_files.tracked(ROOT):
        if path.startswith("src/") and path.endswith(".cpp"):
            compiled = path in named or (
                card_inputs.matches(globs, path) and not any(rule.search("/" + path) for rule in out))
        elif path.startswith("include/boards/"):
            compiled = path[len("include/"):] in boards or path in boards
        elif path.startswith("include/emulator/"):
            compiled = False
        else:
            compiled = True
        if compiled == card_inputs.esp32_only(path):
            problems.append("%s: the PC build %s, and ESP32_ONLY in tools/card_inputs.py "
                            "says otherwise" % (path, "compiles it" if compiled else "leaves it out"))


def check_base_choice(problems):
    """What find_os_base.py takes from a list of artifacts, and what not."""
    now = datetime.datetime(2026, 1, 31)

    def base(run, day, branch="dev", repo=1, expired=False):
        return {"expired": expired, "created_at": "2026-01-%02dT00:00:00Z" % day,
                "workflow_run": {"id": run, "head_branch": branch, "head_repository_id": repo}}

    for what, artifacts, wanted in (
            ("no base at all", [], None),
            ("a base from a fork's dev", [base(1, 30, repo=2)], None),
            ("a base from another branch", [base(1, 30, "fix/something")], None),
            ("an expired base", [base(1, 30, expired=True)], None),
            ("two bases to trust among others",
             [base(1, 11), base(2, 21, "main"), base(3, 30, repo=2), base(4, 30, "x")], (2, 10))):
        got = find_os_base.choose(artifacts, 1, now)
        if got != wanted:
            problems.append("tools/find_os_base.py: given %s it chose %r, not %r"
                            % (what, got, wanted))


def check_libraries(problems):
    """What says which libraries Braino needs is the OS, on every board, and
    so is the change made to one of them where it lies in the base."""
    for board in card_inputs.BOARDS:
        if card_inputs.needs(["tools/wasm3_patch.py"], board) != "full":
            problems.append("tools/card_inputs.py: a change to tools/wasm3_patch.py would build %s on "
                            "a stored system whose wasm3 has the older patch" % board)
        if card_inputs.needs(["host/buildroot/package/braino/Config.in"], board) != "full":
            problems.append("tools/card_inputs.py: a change to Braino's Config.in would build %s "
                            "on a stored system without the library it asks for" % board)


def check_licences(problems):
    """A build on a stored system writes Braino's part of the source bundle
    itself: every licence the package names, as Buildroot would. It copied
    two of the four, and the bundle went out without the font's."""
    for path in ("host/rpizero2w/os-base.sh", ".github/workflows/card-image.yml"):
        with open(os.path.join(ROOT, path), encoding="utf-8") as handle:
            text = handle.read()
        if "^BRAINO_LICENSE_FILES = " not in text or "cp LICENSE NOTICE.md" in text:
            problems.append("%s: the source bundle of a build on a stored system does not take "
                            "its licences from BRAINO_LICENSE_FILES in braino.mk" % path)
    for name in WORKFLOWS:
        bundles = [step for _, step in steps(read(".github", "workflows", name))
                   if "name: Collect the source bundle" in step]
        after = bundles[0].split("\n          fi\n")[-1] if len(bundles) == 1 else ""
        look, pack = after.find('\n          python3 tools/source_bundle.py "$L"\n'), after.find("tar -C ")
        if not (after.startswith('          python3 tools/source_bundle.py "$L"\n') or 0 <= look < pack):
            problems.append("%s packs its source bundle without tools/source_bundle.py having "
                            "looked into it" % name)


def write(top, path, content):
    path = os.path.join(top, *path.split("/"))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(content)


def check_bundle(problems):
    """tools/source_bundle.py on a made-up bundle, as a build on a stored
    system leaves it: the row still says the licence of the day the system
    was stored."""
    def attempt(what, wanted, spoil=lambda legal: None, mend=True):
        with tempfile.TemporaryDirectory() as top:
            repo, legal = os.path.join(top, "repo"), os.path.join(top, "legal-info")
            write(repo, source_bundle.PACKAGE, b"BRAINO_LICENSE = GPL-3.0-or-later, MIT (new)\n"
                  b"BRAINO_LICENSE_FILES = LICENSE fonts/COPYING\n")
            texts = {"LICENSE": b"the licence\n", "fonts/COPYING": b"the font's\n"}
            for file, text in texts.items():
                write(repo, file, text)
                write(legal, "licenses/braino-abc1234/" + file, text)
            write(legal, "licenses/braino-wasm3-0.5.0/LICENSE", b"MIT\n")
            os.makedirs(os.path.join(legal, "sources", "braino-abc1234"))
            with tarfile.open(os.path.join(legal, "sources", "braino-abc1234",
                                           "braino-abc1234.tar.gz"), "w:gz") as archive:
                for file in texts:
                    archive.add(os.path.join(repo, file), "braino-abc1234/" + file)
            other = b'"braino-wasm3","0.5.0","MIT","LICENSE","wasm3.tar.gz","https://x","libc [GPL]"\n'
            write(legal, "manifest.csv",
                  b'"PACKAGE","VERSION","LICENSE","LICENSE FILES","SOURCE ARCHIVE","SOURCE SITE",'
                  b'"DEPENDENCIES WITH LICENSES"\n' + other +
                  b'"braino","abc1234","GPL-3.0-or-later","LICENSE","braino-abc1234.tar.gz","","sdl2 [Zlib]"\n')
            write(legal, "legal-info.sha256", b"0" * 64 + b"  manifest.csv\n")
            if mend:
                source_bundle.renew(legal, repo)
            spoil(legal)
            found = source_bundle.problems(legal, repo)
            if (wanted is None and found) or (wanted and not any(wanted in f for f in found)):
                problems.append("tools/source_bundle.py, %s: said %r" % (what, found))
            with open(os.path.join(legal, "manifest.csv"), "rb") as handle:
                now = handle.read()
            if other not in now or b'"braino-abc1234.tar.gz","","sdl2 [Zlib]"\n' not in now:
                problems.append("tools/source_bundle.py, %s: changed more of the manifest than "
                                "Braino's licence" % what)

    attempt("a licence changed since the system was stored", None)
    attempt("the same, not put right", "for Braino's LICENSE, not", mend=False)
    attempt("a licence text missing", "has no fonts/COPYING",
            lambda legal: os.remove(os.path.join(legal, "licenses", "braino-abc1234", "fonts", "COPYING")))
    attempt("an old licence text", "LICENSE is not this commit's",
            lambda legal: write(legal, "licenses/braino-abc1234/LICENSE", b"older\n"))
    attempt("an older version left in", "licenses/braino-0ld0ld0 is of no package",
            lambda legal: write(legal, "licenses/braino-0ld0ld0/LICENSE", b"the licence\n"))
    attempt("no source of Braino", "no archive of Braino's source",
            lambda legal: os.remove(os.path.join(legal, "sources", "braino-abc1234", "braino-abc1234.tar.gz")))


def main():
    problems = []
    check_licences(problems)
    check_bundle(problems)
    check_libraries(problems)
    for name in WORKFLOWS:
        check_workflow(name, problems)
    check_rules(problems)
    check_esp32_only(problems)
    check_base_choice(problems)
    if problems:
        print("check_card_inputs: %d problem(s)" % len(problems))
        for problem in problems:
            print("  - " + problem)
        return 1
    print("check_card_inputs: OK")
    for board in card_inputs.BOARDS:
        kinds = [card_inputs.kind_of(rel, board) for rel in card_inputs.files(board)]
        print("  %s: key %s; %s" % (board, card_inputs.key(board), ", ".join(
            "%d %s" % (kinds.count(kind), kind) for kind in card_inputs.KINDS)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
