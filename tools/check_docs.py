#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check that the docs still describe the code.

Three rules in CLAUDE.md say to keep README.md, CLAUDE.md and the About app in
sync with the code. Rules were not enough -- the game count, the version, the
source tree listing and the flash figures each went stale anyway, because
"remember to update the docs" is a request for vigilance and vigilance is
exactly what runs out at the end of a long change.

This checks the parts a machine can check. Run it before committing:

    python tools/check_docs.py

Exit code 0 = clean, 1 = something has drifted. It deliberately does not try to
check prose; it checks the facts that have actually gone stale before.
"""

import argparse
import contextlib
import datetime
import io
import os
import re
import sys
import tempfile
from unittest import mock

import card_notes
import elf_size
import envs as envs_tool
import doc_pages
import game_libs
import guide
import pack_release
import gen_site
import release_ready
import repo_files
from app_registry_parser import playable_apps

# The app partition as the documents write it ("3,670,016"), from
# partitions.csv by way of elf_size -- never typed here.
FLASH_CAP = "{:,}".format(elf_size.FLASH_CAPACITY)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
        return handle.read()


def fail(problems, message):
    problems.append(message)


VERSION_TAG_RE = re.compile(r'^#define\s+GUME_VERSION_TAG\s+"([^"]*)"', re.M)


def strip_comments(source):
    """C/C++ source with its comments removed, so a rule about code is not
    tripped by a sentence about it."""
    source = re.sub(r"/\*.*?\*/", " ", source, flags=re.S)
    return re.sub(r"//[^\n]*", " ", source)


def check_one_version(problems):
    """One version for every platform, and the device only after a "+".

    The owner decided on 2026-11-13 that every build carries the same
    BRAINO_VERSION, reported with build metadata naming the device --
    5.14.0+e32r28t1 -- and retired the separate release line one board had.
    So, checked here because each of these has a way of coming back:

    - AppVersion.h states exactly one version, BRAINO_VERSION, as a plain
      literal (the tools read it there), and it carries no "+".
    - No CHANGELOG heading carries a "+": the release notes are lifted from
      a heading, and a published version never names a device.
    - Every board header names its device with GUME_VERSION_TAG, lower case
      [0-9a-z-], and no two boards share one.
    - Under src/, only the update comparison reads BRAINO_VERSION. Everything
      that reports a version goes through FIRMWARE_VERSION, the one accessor
      (include/FirmwareVersion.h).
    """
    header = read("include", "AppVersion.h")
    defined = re.findall(r'^#define\s+(\w+_VERSION)\s+"([^"]*)"', header, re.M)
    if [name for name, _ in defined] != ["BRAINO_VERSION"]:
        fail(problems, "AppVersion.h must define exactly one version, "
                       "BRAINO_VERSION, as a string literal; found %s"
                       % ([name for name, _ in defined] or "none"))
    for name, value in defined:
        if "+" in value:
            fail(problems, "AppVersion.h: %s is %s -- the '+device' part is "
                           "added by FIRMWARE_VERSION and never belongs to a "
                           "published version" % (name, value))

    for heading in re.findall(r"^##\s+(\S+)", read("CHANGELOG.md"), re.M):
        if "+" in heading:
            fail(problems, "CHANGELOG.md has a '## %s' section: a published "
                           "version never carries a '+'" % heading)

    tags = {}
    boards_dir = os.path.join(ROOT, "include", "boards")
    for name in sorted(os.listdir(boards_dir)):
        if not name.endswith(".h"):
            continue
        found = VERSION_TAG_RE.findall(read("include", "boards", name))
        if len(found) != 1:
            fail(problems, "include/boards/%s must define GUME_VERSION_TAG "
                           "once, the device part of the version" % name)
            continue
        tag = found[0]
        if not re.match(r"^[0-9a-z-]+$", tag):
            fail(problems, "include/boards/%s: GUME_VERSION_TAG \"%s\" must be "
                           "lower case [0-9a-z-]" % (name, tag))
        if tag in tags:
            fail(problems, "include/boards/%s and %s share GUME_VERSION_TAG "
                           "\"%s\"; it has to say which device" % (
                               name, tags[tag], tag))
        tags[tag] = name

    for folder, _dirs, files in os.walk(os.path.join(ROOT, "src")):
        for name in files:
            if not name.endswith((".cpp", ".h")):
                continue
            path = os.path.join(folder, name)
            relative = os.path.relpath(path, ROOT).replace(os.sep, "/")
            if relative == "src/hal/BoardUpdate.cpp":
                continue
            with open(path, encoding="utf-8", errors="replace") as handle:
                code = strip_comments(handle.read())
            if re.search(r"\bBRAINO_VERSION\b", code):
                fail(problems, "%s reads BRAINO_VERSION; a version shown to "
                               "anybody is FIRMWARE_VERSION, which names the "
                               "device too" % relative)


def check_version(problems):
    """README's stated release must match the firmware constant."""
    header = read("include", "AppVersion.h")
    match = re.search(r'BRAINO_VERSION\s+"([^"]+)"', header)
    if not match:
        fail(problems, "AppVersion.h: BRAINO_VERSION not found")
        return
    version = match.group(1)

    readme = guide.text()
    # Between releases the README says "In development", because a -SNAPSHOT is
    # not a release and calling it one is the kind of small untruth this file
    # exists to catch. Either wording is accepted; the version still has to
    # match the firmware constant.
    stated = re.search(r"(?:Current release|In development): \*\*([^*]+)\*\*", readme)
    if not stated:
        fail(problems, "README.md: no 'Current release: **x.y.z**' or "
                       "'In development: **x.y.z**' line")
    elif stated.group(1) != version:
        fail(problems, "README.md says release %s, AppVersion.h says %s"
             % (stated.group(1), version))

    changelog = read("CHANGELOG.md")
    if not re.search(r"^## %s\b" % re.escape(version), changelog, re.M):
        fail(problems, "CHANGELOG.md has no '## %s' section" % version)


def check_release_notes(problems):
    """The section a release's text is lifted from is short enough to read.

    `pack_release.changelog_section()` hands GitHub the section of the version
    in AppVersion.h word for word, so its length is checked here, on every
    pull request and by a release's `checks` job, before anything is built.
    """
    version = find_version()
    if version is None or not re.search(r"^## %s\b" % re.escape(version),
                                        read("CHANGELOG.md"), re.M):
        return      # check_version() says so
    entry = pack_release.changelog_entry(version)
    size = len(pack_release.words_of(pack_release.unwrapped(entry)))
    if size > pack_release.NOTES_LIMIT:
        fail(problems, "CHANGELOG.md: the %s section is %d characters, and it is "
                       "the text of the release: at most %d (NOTES_LIMIT in "
                       "tools/pack_release.py). One plain line for each thing a "
                       "player or an owner will notice; how and why go in the "
                       "commit message" % (version, size, pack_release.NOTES_LIMIT))
    if len(pack_release.changelog_section(version)) > GITHUB_NOTES:
        fail(problems, "CHANGELOG.md: the %s section with its pictures is longer than "
                       "%d characters, and GitHub refuses a release's text at 125000; "
                       "the release adds its own part" % (version, GITHUB_NOTES))
    tracked = set(repo_files.tracked(ROOT))
    for path, alt in pack_release.pictures(entry):
        if path not in tracked:
            fail(problems, "CHANGELOG.md: the %s section shows %r, which is not the path "
                           "of a file in this repository from its top, such as "
                           "docs/gameplay/mancala.gif; a release gives it the address at "
                           "its own tag" % (version, path))
        if not alt.strip():
            fail(problems, "CHANGELOG.md: the picture %s in the %s section has no words "
                           "for somebody who cannot see it (alt)" % (path, version))


# GitHub takes 125,000 characters; this leaves room for what release.yml adds.
GITHUB_NOTES = 100000


def check_release_notes_rules(problems):
    """The length and the joining of lines, each tried on a made-up section.

    The tree's own section is short and simple, so a limit that no longer
    refused, or a list run together into one paragraph, would first be seen on
    a release's page.
    """
    version = find_version() or "0.0.1"
    limit = pack_release.NOTES_LIMIT

    def section(body):
        made_up = "# Changelog\n\n## %s\n\n%s\n\n## 0.0.0\n\nOlder.\n" % (version, body)
        return mock.patch.object(pack_release, "read", lambda *_: made_up)

    for size, wanted in ((limit, False), (limit + 1, True)):
        found = []
        with section("x" * size):
            check_release_notes(found)
        if bool(found) != wanted:
            fail(problems, "tools/check_docs.py %s a CHANGELOG section of %d "
                           "characters, where the limit is %d"
                           % ("refuses" if found else "accepts", size, limit))

    # Each kind of line that must stay its own follows another with no blank
    # line between them, because that is where one could be swallowed.
    wrapped = ("### Fixed\n\n- One thing that\n  goes on, and\n  on.\n"
               "- Another -- with\n  *words* in it.\n  - Inside it, wrapped\n    too.\n\n"
               "A paragraph\nof two lines.\n### A heading\nand what is\nunder it:\n"
               "1. a step\n   in two lines\n2. a second\n> said by\n> somebody\n"
               "| a | b |\n|---|---|\n| 1 | 2 |\nand after it.\n```\nas it\nis\n```\nThe end.")
    joined = ("### Fixed\n\n- One thing that goes on, and on.\n"
              "- Another -- with *words* in it.\n  - Inside it, wrapped too.\n\n"
              "A paragraph of two lines.\n### A heading\nand what is under it:\n"
              "1. a step in two lines\n2. a second\n> said by\n> somebody\n"
              "| a | b |\n|---|---|\n| 1 | 2 |\nand after it.\n```\nas it\nis\n```\nThe end.")
    with section(wrapped):
        got = pack_release.changelog_section(version)
    if got != joined:
        fail(problems, "tools/pack_release.py joins the lines of a CHANGELOG "
                       "section wrongly: %r, and should give %r" % (got, joined))

    # Pictures: at the release's own tag, not counted as words, and refused
    # when nobody would see them.
    here = "docs/gameplay/mancala.gif"
    raw = "https://raw.githubusercontent.com/%s/v%s/" % (pack_release.REPOSITORY, version)
    page = "https://github.com/%s/blob/v%s/" % (pack_release.REPOSITORY, version)
    shown = ('![Mancala](%s)\n\n<p><img src="%s" alt="Mancala"\nwidth="24%%"></p>\n\n'
             '[How](docs/LANGUAGES.md), [there](https://example.org/a.png), [up](#top)' % (here, here))
    wanted = ('![Mancala](%s)\n\n<p><img src="%s" alt="Mancala" width="24%%"></p>\n\n'
              '[How](%sdocs/LANGUAGES.md), [there](https://example.org/a.png), [up](#top)'
              % (raw + here, raw + here, page))
    with section(shown):
        got = pack_release.changelog_section(version)
    if got != wanted:
        fail(problems, "tools/pack_release.py gives a CHANGELOG section's pictures the "
                       "wrong addresses: %r, and should give %r" % (got, wanted))
    for body, wanted in (
            ("x" * limit + "\n\n![Mancala](%s)" % here, 0),
            ("![Gone](docs/gameplay/gone.gif)", 1),
            ("![Mancala](%s%s)" % (raw.replace("v" + version, "main"), here), 1),
            ('<img src="%s" width="24%%">' % here, 1),
            ("![Mancala](%s)\n" % here * (GITHUB_NOTES // 80), 1)):
        found = []
        with section(body):
            check_release_notes(found)
        if len(found) != wanted:
            fail(problems, "tools/check_docs.py finds %d thing(s) wrong with the pictures of "
                           "a CHANGELOG section starting %r, and should find %d"
                           % (len(found), body[-60:], wanted))


def check_game_count(problems):
    """The headline game count is the fact that has gone stale most often."""
    count = str(len(playable_apps()))

    readme = guide.text()
    stated = re.search(r"\|\s*Games\s*\|\s*(\d+)\s*\|", readme)
    if not stated:
        fail(problems, "README.md: no '| Games | N |' row")
    elif stated.group(1) != count:
        fail(problems, "README.md says %s games, playable app count is %s"
             % (stated.group(1), count))

    if not re.search(r"\b%s-game\b" % count, readme):
        fail(problems, "README.md opening line does not say '%s-game'" % count)

    # CONTRIBUTING.md is the first file a would-be contributor reads, and it
    # was never checked by anything -- it claimed 30 games while the registry
    # had 31.
    contributing = read("CONTRIBUTING.md")
    stated = re.search(r"(\d+) built-in games", contributing)
    if not stated:
        fail(problems, "CONTRIBUTING.md: no 'N built-in games' phrase")
    elif stated.group(1) != count:
        fail(problems, "CONTRIBUTING.md says %s built-in games, playable app "
                       "count is %s" % (stated.group(1), count))

    registry = read("src", "engine", "AppRegistry.h")
    declared = re.search(r"SYSTEM_APP_COUNT\s*=\s*(\d+)", registry)
    stated = re.search(r"built-in games,\s+(\d+)\s+system apps", contributing)
    if declared and stated and stated.group(1) != declared.group(1):
        fail(problems, "CONTRIBUTING.md says %s system apps, AppRegistry.h "
                       "says %s" % (stated.group(1), declared.group(1)))


def rulebooks():
    """Every file an agent or a contributor reads as rules: each CLAUDE.md
    in the tree, AGENTS.md, CONTRIBUTING.md and the porting guide."""
    found = ["AGENTS.md", "CONTRIBUTING.md", os.path.join("docs", "PORTING.md")]
    for folder, dirs, files in os.walk(ROOT):
        dirs[:] = [d for d in dirs if not d.startswith(".") and d not in
                   ("_build", "build", "node_modules", "rocknix")]
        if "CLAUDE.md" in files:
            found.append(os.path.relpath(os.path.join(folder, "CLAUDE.md"), ROOT))
    return sorted(p.replace(os.sep, "/") for p in found
                  if os.path.exists(os.path.join(ROOT, p)))


# A sentence about a count that was wrong once is history, not a claim.
HISTORY = re.compile(r"when there were|shipped claiming|claimed|was \d+ games|"
                     r"out of date|fell \w+ games behind", re.I)


def check_rulebook_counts(problems):
    """The game and system-app counts, everywhere the rules state them.

    The README and CONTRIBUTING.md were checked; the rulebooks themselves
    were not, and AGENTS.md still walked a contributor through a catalogue
    that had been replaced, while CLAUDE.md's "40 playable games plus 7
    launchable system apps" had nothing holding it to the registry.
    """
    games = len(playable_apps())
    declared = re.search(r"SYSTEM_APP_COUNT\s*=\s*(\d+)",
                         read("src", "engine", "AppRegistry.h"))
    systems = int(declared.group(1)) if declared else None
    game_re = re.compile(r"\b(\d+)\s+(?:playable\s+|built-in\s+)?games\b")
    system_re = re.compile(r"\b(\d+)\s+(?:launchable\s+)?system\s+apps\b")
    for path in rulebooks():
        text = read(*path.split("/"))
        for regex, want, what in ((game_re, games, "games"),
                                  (system_re, systems, "system apps")):
            if want is None:
                continue
            for m in regex.finditer(text):
                start = text.rfind("\n\n", 0, m.start()) + 1
                end = text.find("\n\n", m.end())
                if HISTORY.search(text[start:end if end > 0 else len(text)]):
                    continue
                if int(m.group(1)) != want:
                    line = text.count("\n", 0, m.start()) + 1
                    fail(problems, "%s:%d says %s %s; the registry has %d"
                         % (path, line, m.group(1), what, want))


# How the project speaks about the people holding the console: players, young
# players, the administrator. Never children, kids or adults, nor older or
# younger players -- the console does not know anybody's age and its documents
# do not guess.
PLAYER_WORDS = re.compile(r"(?<![-\w])(child|children|childs|kids?|adults?|"
                          r"(?:older|younger)\s+players?)\b", re.I)
# Places those words mean something else, each with its reason.
PLAYER_WORDS_ALLOWED = (
    # The NVS key for the number of players. It is persisted on every device,
    # so renaming it would orphan every player's profile.
    '"kids"',
    # A three-letter word to trace (a young goat as much as anything).
    '"kid"',
)
CODE_STRING = re.compile(r'"(?:[^"\\\n]|\\.)*"')


def site_templates():
    """Every page's template, the game maker's while it is held back too."""
    return ["site/%s.template.html" % name for name in gen_site.NAV_TEMPLATES]


def check_player_wording(problems):
    """No "child", "kids" or "adult" where a reader will see it.

    Checked: every rulebook, the README, docs/*.md, the site's templates and
    every string literal under src/ (the words on the screen). Not checked:
    CHANGELOG.md, which records the change away from those words, quoted
    coverage in site/featured.json, and identifiers in code.
    """
    docs = list(rulebooks()) + ["README.md"]
    docs += sorted("docs/" + n for n in os.listdir(os.path.join(ROOT, "docs"))
                   if n.endswith(".md"))
    docs += ["PRIVACY.md"] + site_templates()
    for path in sorted(set(docs)):
        if not os.path.exists(os.path.join(ROOT, *path.split("/"))):
            continue
        for n, line in enumerate(read(*path.split("/")).splitlines(), 1):
            m = PLAYER_WORDS.search(line)
            if m:
                fail(problems, "%s:%d says '%s'; say players, young players or "
                     "the administrator" % (path, n, m.group(1)))
    for folder, _, files in os.walk(os.path.join(ROOT, "src")):
        for name in files:
            if not name.endswith((".cpp", ".h")):
                continue
            full = os.path.join(folder, name)
            relpath = os.path.relpath(full, ROOT).replace(os.sep, "/")
            with io.open(full, encoding="utf-8", errors="replace") as handle:
                lines = handle.read().splitlines()
            for n, line in enumerate(lines, 1):
                for lit in CODE_STRING.findall(line):
                    if lit in PLAYER_WORDS_ALLOWED:
                        continue
                    m = PLAYER_WORDS.search(lit)
                    if m:
                        fail(problems, "%s:%d puts '%s' on the screen; say "
                             "players or young players" % (relpath, n, m.group(1)))


def check_agents_index(problems):
    """AGENTS.md is the door some tools use instead of CLAUDE.md, so it has to
    lead to every rulebook. It once listed four directory rulebooks after a
    fifth (host/CLAUDE.md) had been written."""
    agents = read("AGENTS.md")
    for path in rulebooks():
        if path in ("AGENTS.md",):
            continue
        if "(%s)" % path not in agents and "(./%s)" % path not in agents:
            fail(problems, "AGENTS.md does not link %s" % path)


def check_source_tree(problems):
    """Every source file should appear in README's 'Layout of the code' block.

    Games are listed as a directory rather than file by file, so they are
    exempt; everything else is small enough to enumerate and is the part a
    reader uses to orient themselves.
    """
    readme = guide.text()
    block = re.search(r"## Layout of the code\s*\n+```(.*?)```", readme, re.S)
    if not block:
        fail(problems, "README.md: no 'Layout of the code' code block")
        return
    listed = block.group(1)

    for folder in ("", "engine", "hal", "hal/modules", "ui"):
        directory = os.path.join(ROOT, "src", *folder.split("/"))
        for name in sorted(os.listdir(directory)):
            if not name.endswith(".cpp"):
                continue
            if name not in listed:
                where = "src/%s/%s" % (folder, name) if folder else "src/%s" % name
                fail(problems, "README.md layout block does not mention %s" % where)


def check_size_agreement(problems):
    """README and CLAUDE.md must quote the same build figures -- as each other,
    and as the last actual build.

    They going out of step with one another is one failure: one gets updated
    after a `pio run` and the other does not. But agreeing with each other was
    never sufficient, and trusting it cost 404 bytes of drift -- both documents
    said 2,347,169 while the firmware had grown to 2,347,573, and the check
    stayed green the whole time because it only compared them to each other.

    So when there is a build to read, the documented figures are checked
    against the ELF the compiler actually produced. On a tree that has never
    been built there is nothing to compare against and only the agreement check
    runs, which keeps a fresh checkout (and CI before its build step) clean.
    """
    readme = guide.text()
    claude = read("CLAUDE.md")

    def numbers(text, label, capacity):
        found = re.findall(r"([\d,]{6,})\s*/\s*" + re.escape(capacity), text)
        if not found:
            fail(problems, "%s: no figure of the form 'N / %s'" % (label, capacity))
        return set(found)

    readme_flash = numbers(readme, "README.md", FLASH_CAP)
    claude_flash = numbers(claude, "CLAUDE.md", FLASH_CAP)
    if readme_flash and claude_flash and readme_flash != claude_flash:
        fail(problems, "flash figures disagree: README %s vs CLAUDE.md %s"
             % (sorted(readme_flash), sorted(claude_flash)))

    figures = elf_size.build_figures(elf_size.default_elf(ROOT))
    if figures is None:
        return                      # never built here; nothing to check against
    flash, ram = figures

    readme_ram = numbers(readme, "README.md", "327,680")
    claude_ram = numbers(claude, "CLAUDE.md", "327,680")

    for label, stated, real, what in (
            ("README.md", readme_flash, flash, "flash"),
            ("CLAUDE.md", claude_flash, flash, "flash"),
            ("README.md", readme_ram, ram, "RAM"),
            ("CLAUDE.md", claude_ram, ram, "RAM")):
        for value in sorted(stated):
            if int(value.replace(",", "")) != real:
                fail(problems, "%s says %s bytes of %s, the build in .pio "
                               "reports %s -- re-read the size line from your "
                               "own `pio run`"
                     % (label, value, what, format(real, ",")))


def check_about_is_derived(problems):
    """About must read its facts from the firmware, not restate them.

    It fell six games behind once by keeping its own list. The rule is in
    CLAUDE.md; this catches the specific regression of hardcoding again.
    """
    about = read("src", "games", "AboutApp.cpp")
    # playableHere*: the games this console plays (GameNeeds.h), which is
    # what About lists -- still read from the registry, never typed.
    for symbol in ("playableHereAt", "playableHereCount", "FIRMWARE_VERSION",
                   "BRAINO_COPYRIGHT",
                   "BOARD_NAME", "BleBeacon::active",
                   # What differs between consoles is asked, never assumed.
                   "PhoneLink::offered", "WasmFiles::takesCards",
                   "SecretStore::wifiPassword", "AboutPages::shown",
                   "AboutPages::wifiLine", "AboutPages::zoneLine"):
        if symbol not in about:
            fail(problems, "AboutApp.cpp no longer reads %s -- About is "
                           "supposed to derive facts, not restate them" % symbol)

    # The product's NAME is derived either way: as the macro, or by drawing the
    # generated mark, which is the artwork the name is actually set in. What
    # this forbids is About spelling "Braino!" into a string of its own.
    if "BRAINO_PRODUCT_NAME" not in about and "Ui::Logo::" not in about:
        fail(problems, "AboutGame.cpp shows the product name neither from "
                       "BRAINO_PRODUCT_NAME nor as the generated mark")


def check_credits_match_artwork(problems):
    """Don't credit artwork that is no longer compiled in.

    The Countries game went, and with it the djaiss/mapsicon country outlines
    -- but README kept a licence warning saying the build could not be sold
    commercially, and About kept crediting mapsicon. A credit that outlives the
    asset is not harmless: this one misrepresented what the owner was allowed
    to do with their own project.

    `mnf_map()` is the only way country outlines can reach the screen. If
    nothing calls it, mapsicon must not be credited anywhere.
    """
    sources = []
    for folder in ("games", "ui"):
        directory = os.path.join(ROOT, "src", folder)
        for name in sorted(os.listdir(directory)):
            if name.endswith((".cpp", ".h")):
                sources.append(read("src", folder, name))
    uses_country_outlines = any(re.search(r"mnf_map\s*\(", text) for text in sources)

    for doc in ("README.md", os.path.join("src", "games", "AboutApp.cpp")):
        text = guide.text() if doc == "README.md" else read(doc)
        credits_mapsicon = re.search(r"mapsicon", text, re.I) is not None
        if credits_mapsicon and not uses_country_outlines:
            if doc == "README.md" and "no mapsicon data" in text:
                continue   # explaining its removal is fine; crediting it is not
            fail(problems, "%s credits mapsicon but nothing calls mnf_map() -- "
                           "the country outlines are no longer compiled in" % doc)


def check_games_are_documented(problems):
    """Every catalogued game must appear in README by name.

    Step 7 of the "Adding a game or an app" checklist. A game that launches
    correctly and is invisible in every document describing the product is not
    finished -- US States, State Flags, State Maps and Trace all shipped that
    way, listed in the catalog and absent from the README.

    And docs/STANDARDS-ALIGNMENT.md says it lists every game, to a reader who
    will take it at its word, so it has one row for each, under its title.
    """
    titles = [app.title for app in playable_apps()]
    if not titles:
        fail(problems, "AppRegistry metadata: could not parse any game titles")
        return

    readme = guide.text()
    for title in titles:
        if title not in readme:
            fail(problems, "game '%s' is in the playable app registry but never named in "
                           "README.md" % title)

    rows = []
    for table in re.findall(r"^\| Game \|.*\|\n\|[-| ]+\|\n((?:\|.*\|\n)+)",
                            read("docs", "STANDARDS-ALIGNMENT.md"), re.M):
        rows += [line.split("|")[1].strip() for line in table.splitlines()]
    for title in titles + sorted(set(rows) - set(titles)):
        if rows.count(title) != (title in titles):
            fail(problems, "docs/STANDARDS-ALIGNMENT.md has %d row(s) for '%s' and "
                           "should have %d: it says it lists every game, one row each"
                           % (rows.count(title), title, title in titles))


# What a document says about which games a console plays has gone stale
# once already: the site and the README said every game plays on every
# device, and that the RG40XX V traces letters with the d-pad, two releases
# after the console stopped playing them. These phrases made those claims;
# none of them can be true while any console leaves a game out or dims one.
EVERYWHERE_CLAIMS = (
    r"same games are on every device",
    r"the same games, the(?:\s|<br>)+same players",
    r"every game,(?:\s|<br>)+on every device",
    r"tracing games included",
    r"\bkeep\s+every\s+game\b",
    r"every game plays from the (?:d-pad|keys)",
    r"every game and every control by the buttons",
    r"traced?\b[^.]{0,80}\bwith the d-?pad",
    r"in the two tracing games the selector",
    r"every(?:\s|<br>)+game(?:\s|<br>)+(?:runs|plays|works)(?:\s|<br>)+on(?:\s|<br>)+every\b",
)
EVERYWHERE_FILES = ("README.md", *guide.chapters(), *site_templates(), "host/rpizero2w/README.md",
                    "host/rpizerow/README.md", "host/rg40xxv/README.md",
                    ".github/ISSUE_TEMPLATE/game_or_feature.yml")


# How a build file may leave games out of an image, and what console_games.py
# has to read there; None where it has to stop rather than answer "none".
GAMES_OUT_FORMS = (
    ("\t-DBRAINO_GAMES_OUT=stateflags,statemaps \\", ["stateflags", "statemaps"]),
    ('\t-DBRAINO_GAMES_OUT="stateflags;statemaps" \\', ["stateflags", "statemaps"]),
    ("'-DBRAINO_GAMES_OUT=stateflags;statemaps'", ["stateflags", "statemaps"]),
    ("-DBRAINO_GAMES_OUT=stateflags\\;statemaps", ["stateflags", "statemaps"]),
    ('-DBRAINO_GAMES_OUT:STRING="stateflags;statemaps"', ["stateflags", "statemaps"]),
    ("-DBRAINO_GAMES_OUT= -DBRAINO_CARD_GAMES=ON", []),
    ("# -DBRAINO_GAMES_OUT=chess", []),
    ("-DBRAINO_GAMES_OUT=$(LEFT_OUT)", None),
    ("-DBRAINO_GAMES_OUT=chess$(MORE)", None),
    ('set(BRAINO_GAMES_OUT "chess")', None),
    ("export BRAINO_GAMES_OUT=chess", None),
)


def check_games_out_forms(problems):
    """The site says a Linux console leaves no game out because no build file
    says otherwise, so a form that is not read is a wrong count on the page."""
    import console_games

    forms = [("host/x.mk", line, want) for line, want in GAMES_OUT_FORMS]
    forms.append((console_games.PUBLISHING[0], "-DBRAINO_GAMES_OUT=chess", None))
    for where, line, want in forms:
        try:
            got = sorted(console_games.games_out_in(line, where))
        except SystemExit:
            got = None
        if got != want:
            fail(problems, "console_games.py reads %r in %s as %s, not %s" % (line, where, got, want))


def check_where_games_play(problems):
    """What the README and the site say about which games a console plays
    must be what the code does: tools/console_games.py's answer, from
    GameNeeds.cpp, PlayAbilities, the consoles' `plays` and the images'
    `custom_games_out`. The site's counts and lists are filled from it by
    gen_site.py; the README's table of games not played somewhere is held to
    it here, row by row; and the phrases that said "every game, everywhere"
    are refused wherever a reader would meet them."""
    import console_games

    for path in EVERYWHERE_FILES:
        text = read(*path.split("/"))
        for pattern in EVERYWHERE_CLAIMS:
            for match in re.finditer(pattern, text, re.I):
                line = text.count("\n", 0, match.start()) + 1
                fail(problems, "%s:%d says '%s', and not every console plays every game "
                               "(python tools/console_games.py says which)"
                     % (path, line, " ".join(match.group(0).split())))

    kinds = console_games.kinds()
    # Each console as the README's table names it, and what the code says it
    # does not play: {README name: set of titles}.
    readme_names = {"esp32": "the ESP32 boards", "rg40xxv": "the RG40XX V",
                    "pi": "the Raspberry Pi on a TV"}
    expected = {}
    for k in kinds:
        for title in k["left_out"] + k["dimmed"]:
            if k["key"] not in readme_names:
                fail(problems, "console_games.py: %s does not play %s, and the README's "
                               "table has no name for it" % (k["name"], title))
                continue
            expected.setdefault(title, set()).add(readme_names[k["key"]])

    readme = guide.text()
    table = re.search(r"^\| Game \| Needs \| Not played on \|\n\|[-|]+\|\n((?:\|.*\|\n)+)",
                      readme, re.M)
    if not table:
        fail(problems, "README.md: the table of games not played on every console "
                       "(| Game | Needs | Not played on |) was not found")
        return
    stated = {}
    for row in table.group(1).splitlines():
        cells = [c.strip() for c in row.strip("|").split("|")]
        if len(cells) != 3:
            fail(problems, "README.md: a row of the 'Not played on' table has %d cells: %s"
                 % (len(cells), row))
            continue
        where = {name for name in readme_names.values() if name in cells[2]}
        for title in re.findall(r"\*\*([^*]+)\*\*", cells[0]):
            stated[title] = where
    for title in sorted(set(stated) | set(expected)):
        if stated.get(title, set()) != expected.get(title, set()):
            fail(problems, "README.md, the 'Not played on' table: %s is not played on %s by "
                           "the table, and on %s by the code (python tools/console_games.py)" % (
                               title, console_games.spoken(sorted(stated.get(title, ()))) or
                               "no console", console_games.spoken(
                                   sorted(expected.get(title, ()))) or "no console"))

    # A game's row is the text of its card on the site, which names the
    # Attaky deck apart from the ESP32 boards. So a row that says who leaves
    # the game out names them all.
    for k in kinds:
        for title in k["left_out"]:
            row = re.search(r"^\| \*\*%s\*\* \|.*$" % re.escape(title), readme, re.M)
            if row and k["name"] not in row.group(0):
                fail(problems, "README.md: the row of %s, which is its card on the site, "
                               "does not say that it is left out of %s" % (title, k["name"]))


def check_screens(problems):
    """Screenshots must exist, be referenced, and not outlive their feature.

    docs/screens/ kept countries-outline.png and countries-continent.png long
    after the Countries game was deleted, and had nothing for the four games
    added since. A mock-up of a screen that no longer exists is a worse lie
    than a missing one.
    """
    screens_dir = os.path.join(ROOT, "docs", "screens")
    on_disk = {n[:-4] for n in os.listdir(screens_dir) if n.endswith(".png")}

    generator = read("tools", "gen_screens.py")
    generated = set(re.findall(r'\(\s*"([a-z0-9-]+)"\s*,\s*\w+\s*,', generator))

    readme = guide.text()
    referenced = set(re.findall(r"docs/screens/([a-z0-9-]+)\.png", readme))

    for name in sorted(generated - on_disk):
        fail(problems, "gen_screens.py builds '%s' but docs/screens/%s.png is "
                       "missing -- run python tools/gen_screens.py" % (name, name))
    for name in sorted(on_disk - generated):
        fail(problems, "docs/screens/%s.png has no generator entry -- it is "
                       "left over from a removed screen" % name)
    for name in sorted(referenced - on_disk):
        fail(problems, "README.md references docs/screens/%s.png, which does "
                       "not exist" % name)

    # The PC build's pictures, which gen_screens.py cannot draw: the same
    # three rules, against tools/gen_tv_screens.py's lists.
    import gen_tv_screens
    for folder, names in (("tv", {n for _, n in gen_tv_screens.TV_SHOTS}),
                          ("phone", set(gen_tv_screens.PHONE_SHOTS))):
        where = os.path.join(screens_dir, folder)
        kept = {n[:-4] for n in os.listdir(where) if n.endswith(".png")} if os.path.isdir(where) else set()
        cited = set(re.findall(r"docs/screens/%s/([a-z0-9-]+)\.png" % folder, readme))
        for name in sorted(names - kept):
            fail(problems, "gen_tv_screens.py takes %s/%s but docs/screens/%s/%s.png is missing -- "
                           "run it (its docstring says how)" % (folder, name, folder, name))
        for name in sorted(kept - names):
            fail(problems, "docs/screens/%s/%s.png is not one gen_tv_screens.py takes -- "
                           "left over from a removed screen" % (folder, name))
        for name in sorted(cited - kept):
            fail(problems, "README.md references docs/screens/%s/%s.png, which does not exist"
                           % (folder, name))

    # Every playable game should be picturable. Catalog ids mostly match the
    # screen names; gen_site.GAME_STILL_ALIASES lists the deliberate
    # exceptions, and is also what picks the still the Games tab shows.
    for app in playable_apps():
        game_id = app.id
        name = gen_site.game_still(game_id)
        if name not in on_disk:
            fail(problems, "game '%s' has no screenshot (expected "
                           "docs/screens/%s.png)" % (game_id, name))


def check_site(problems):
    """The Pages site must stay derived, and its firmware list must be real.

    `tools/gen_site.py` fills the landing page from AppVersion.h, AppRegistry
    and README, for the same reason About derives its list. Two ways that can
    rot: someone types a fact into the template that the generator already
    supplies, or someone adds a PlatformIO environment to the page that the
    Pages workflow never builds -- which produces a picker entry whose manifest
    404s halfway through erasing somebody's board.

    The third way, and the one that actually broke the deploy: a new game adds
    a still to docs/screens/ and wires it into gen_screens.py and the README,
    but nobody adds it to gen_site.py's PLAYABLE_STILLS. gen_site.py refuses to
    generate an orphaned still, but it only says so when the site is generated
    -- which happens in CI, on main, after the push. Every documented local
    check passed and Pages failed twice anyway. So the still contract is
    enforced here too, by calling gen_site's own validator rather than
    reimplementing it, so the two cannot drift apart. Last, the whole site is
    built, by the generator's own build(): see check_site_builds().
    """
    already = len(problems)
    template = read("site", "index.template.html")
    generator = read("tools", "gen_site.py")

    # Every template shares one generator. A placeholder the generator fills
    # has to appear in at least one of them, or it is a value computed for
    # nobody; one that appears in a template without being filled is caught
    # at generation time, so this is the other half.
    templates = [read(*path.split("/")) for path in site_templates()]
    for placeholder in sorted(set(re.findall(r'\("(\{\{[A-Z_]+\}\})"', generator))):
        if not any(placeholder in text for text in templates):
            fail(problems, "gen_site.py substitutes %s but no template in site/ "
                           "contains it" % placeholder)

    if re.search(r"\d+\.\d+\.\d+", template):
        fail(problems, "site/index.template.html hardcodes a version number -- "
                       "it is supposed to use the {{VERSION}} placeholder")

    envs = re.findall(r'"env":\s*"(\w+)"', generator)
    ini = read("platformio.ini")
    workflow = read(".github", "workflows", "pages.yml")
    # The Pages workflow no longer names environments: it builds whatever
    # tools/envs.py calls `product`. So "does the workflow build it" is now the
    # question of whether the environment says it is product -- one fact in
    # platformio.ini instead of an environment name repeated across three
    # workflows, one of which was always the one somebody forgot.
    product = set(envs_tool.of_kind(envs_tool.PRODUCT, ini))
    experimental = set(envs_tool.of_kind(envs_tool.EXPERIMENTAL, ini))
    if "tools/envs.py" not in workflow:
        fail(problems, "the Pages workflow no longer derives its build list "
                       "from tools/envs.py -- a hand-written list of "
                       "environments is how three of them went unbuilt for "
                       "months")
    for env in envs:
        if not re.search(r"^\[env:%s\]" % re.escape(env), ini, re.M):
            fail(problems, "gen_site.py offers firmware '%s', which is not a "
                           "platformio.ini environment" % env)
        elif env in experimental:
            continue        # kept in VARIANTS; gen_site.py leaves it off the page
        elif env not in product:
            fail(problems, "gen_site.py offers firmware '%s', but [env:%s] is "
                           "not `custom_env_kind = product`, so the Pages "
                           "workflow never builds it -- its manifest would "
                           "point at binaries that do not exist" % (env, env))

    check_older_versions(problems)
    check_site_licences(problems)
    check_site_screens(problems)
    check_site_counts(problems)
    check_posters(problems)
    check_featured(problems)
    check_doc_pages(problems)
    check_nav_css(problems)
    if len(problems) == already:    # or it would say the same things again
        check_site_builds(problems)


SITE_LINK_RE = re.compile(r"https://iamankushpandit\.github\.io/Gume/([\w-]+\.html)?(?:#([\w-]+))?")


# A link out of the site, its address's host and its words.
SHOP_LINK_RE = re.compile(r'<a [^>]*href="https://([^/"]+)[^"]*"[^>]*>([^<]*)</a>')


def check_site_builds(problems):
    """The site as the Pages workflow builds it, without the pictures, twice:
    with the game maker held back and with it published, whichever
    PUBLISH_GAME_MAKER in tools/release_ready.py says now.

    gen_site.build() refuses a link to a page or a place that is not on the
    site, a placeholder nobody filled, a download with no count name, and a
    word about the game maker on a site that has no page for it. The site
    offered that tool's installers for a release that would not carry them,
    and every one of those links would have been a 404: the switch was in the
    release and not here. The way it is not published today is built as well,
    so that turning the switch brings back pages that still work.

    Then the links that come to the site from outside it: the documents', the
    card releases' notes and the release's own text. What release.yml says of
    the game maker it says only when the switch is on (check_release_gate.py),
    so its links are held to the site with the game maker on it.
    """
    now = release_ready.PUBLISH_GAME_MAKER
    built = {}
    try:
        for on in (False, True):
            release_ready.PUBLISH_GAME_MAKER = on
            said = io.StringIO()
            try:
                with tempfile.TemporaryDirectory() as out, \
                        contextlib.redirect_stdout(io.StringIO()), \
                        contextlib.redirect_stderr(said):
                    built[on] = gen_site.build(out, pictures=False)
            except SystemExit:
                fail(problems, "the site with the game maker %s cannot be built: %s"
                     % ("published" if on else "held back",
                        said.getvalue().strip().replace("gen_site.py: ", "", 1)
                        or "gen_site.py stopped without saying why"))
    finally:
        release_ready.PUBLISH_GAME_MAKER = now
    if len(built) != 2:
        return
    for page, html in sorted(built[now].items()):
        for host, words in SHOP_LINK_RE.findall(html):
            if words in gen_site.SHOPS.values() and gen_site.SHOPS.get(host) != words:
                fail(problems, "%s: a link says %s and goes to %s; gen_site.shop_link() "
                               "names the shop from the address" % (page, words, host))
    said = [(path, read(*path.split("/")), built[now])
            for path in prose_documents() + ["tools/game_maker/README.md"]]
    said += [("tools/card_notes.py, the %s card's notes," % card,
              card_notes.notes(card, "card-%s-test" % card, "0000000")[1], built[now])
             for card in card_notes.CARDS]
    said += [("release.yml", read(".github", "workflows", "release.yml"), built[True])]
    for where, text, pages in said:
        for match in SITE_LINK_RE.finditer(text):
            page, place = match.group(1) or "index.html", match.group(2)
            if page not in pages:
                fail(problems, "%s links to %s, which is not on the site" % (where, match.group(0)))
            elif place and 'id="%s"' % place not in pages[page]:
                fail(problems, "%s links to %s, and nothing on that page has that id"
                     % (where, match.group(0)))


# CSS that styles the site header and CSS that leaves it alone, for
# gen_site.header_selectors(). It saw none of the first six until 5.16: it
# looked for ".nav" only after a space, a comma or a brace that closes.
STYLES_HEADER = (
    "@media (max-width:900px){.nav{flex-wrap:nowrap}}",
    "@media (max-width:900px){.nav ul{overflow-x:auto}}",
    "nav.nav{top:0}", "body>.nav{top:0}", "nav ul{margin:0}", "nav a.star{color:red}",
    ".nav{top:0}", ".hero,.nav a{top:0}", ".hero{top:0}.nav{top:0}", "nav{top:0}",
)
# CSS that leaves room for the header above a link's target, which is
# site/nav.css's to do, and CSS that does not: gen_site.header_room().
LEAVES_ROOM = (
    "section[id]{scroll-margin-top:96px}", "html{scroll-padding-top:90px}",
    "@media (max-width:640px){.group{scroll-margin-top : 120px}}", "h2{scroll-margin:9px}",
)
LEAVES_NO_ROOM = (
    "html{scroll-behavior:smooth}", "/* scroll-margin-top:96px was here */h2{top:0}",
)
# One-column grids gen_site.growing_grids() must see, and ones it must leave
# alone: a file's name in one pushed the Install tab wider than a phone.
GROWS = (
    ".grid{display:grid;grid-template-columns:1fr}", ".row{grid-template-columns: 1fr ;gap:2px}",
    "@media (max-width:860px){.hero{grid-template-columns:1fr;padding:4vh}}",
)
GROWS_NOT = (
    ".grid{grid-template-columns:minmax(0,1fr)}", ".chapter{grid-template-columns:1fr 1fr}",
    ".steps li{grid-template-columns:44px 1fr}", "/* grid-template-columns:1fr; grew */h2{top:0}",
    ".cards{grid-template-columns:repeat(auto-fit,minmax(240px,1fr))}",
)
LEAVES_HEADER = (
    "nav.wall{display:grid}", "nav.wall a:hover{color:red}", ".games nav.wall{gap:4px}",
    ".start .devnav a{color:red}", ".navy{color:blue}", ".nav-note{color:blue}", "#nav{top:0}",
    "/* the .nav{ is site/nav.css's */.hero{top:0}", "@media (max-width:900px){.hero{top:0}}",
)


def check_nav_css(problems):
    """Every page's header comes from site/nav.css, and it cannot overflow.

    The header's rules were copied into seven templates, the copies ended up
    with three different breakpoints, and at 1024px the nine links pushed
    Star on GitHub past the edge of the page on index, privacy, learning
    and featured. gen_site.validate_nav_css() is the authority: one copy, no
    template styling .nav itself, nothing fixed wider than a phone, and the
    mark and Star kept from shrinking while the links may wrap. Its links
    come from one list too, gen_site.NAV_LINKS: the typed-in copies had
    drifted, and the Android page lacked Learning design, sent Privacy to the
    home page and marked Experimental as the page it was on.
    gen_site.validate_nav_markup() holds every template to {{NAV}} and to
    the visit counter in its head. What neither can see is the layout itself;
    that takes a browser, at every width.
    """
    for style in STYLES_HEADER:
        if not gen_site.header_selectors(style):
            fail(problems, "gen_site.header_selectors() does not see that %s styles the "
                           "site header" % style)
    for style in LEAVES_HEADER:
        if gen_site.header_selectors(style):
            fail(problems, "gen_site.header_selectors() takes %s for a rule about the "
                           "site header" % style)
    for style in LEAVES_ROOM:
        if not gen_site.header_room(style):
            fail(problems, "gen_site.header_room() does not see the room %s leaves for "
                           "the header" % style)
    for style in LEAVES_NO_ROOM:
        if gen_site.header_room(style):
            fail(problems, "gen_site.header_room() takes %s for room left for the "
                           "header" % style)
    for style in GROWS:
        if not gen_site.growing_grids(style):
            fail(problems, "gen_site.growing_grids() does not see that %s grows to its "
                           "longest word" % style)
    for style in GROWS_NOT:
        if gen_site.growing_grids(style):
            fail(problems, "gen_site.growing_grids() refuses %s, which a long word "
                           "cannot widen past the window" % style)
    captured = io.StringIO()
    try:
        with contextlib.redirect_stderr(captured):
            gen_site.validate_nav_css()
            gen_site.validate_nav_markup()
    except SystemExit:
        message = captured.getvalue().strip() or "gen_site.py rejected the site header"
        for line in message.splitlines():
            fail(problems, line.replace("gen_site.py: ", "", 1) +
                 " -- or the Pages build fails on main")


def check_doc_pages(problems):
    """The privacy policy and the learning-design page are documents in the
    repository rendered onto the site (tools/doc_pages.py). Each must render
    and every relative link in it must name a file that exists, or the page
    either fails to generate on main or sends a reader to a 404."""
    for problem in doc_pages.validate():
        fail(problems, problem + " -- the Pages build publishes this document")


def check_older_versions(problems):
    """The installer must keep being able to offer more than the newest build.

    5.5.0 shipped a defect that made two boards untouchable, and the page could
    install nothing but that build -- there was no way back for anyone holding
    the hardware. Three pieces have to stay joined up for that not to recur,
    and each of them is a plausible thing for a later change to drop quietly,
    because dropping any one of them leaves a page that still generates, still
    deploys and still flashes the current version perfectly well. The symptom
    only appears on the day somebody needs an older one.
    """
    workflow = read(".github", "workflows", "pages.yml")
    template = read("site", "index.template.html")
    generator = read("tools", "gen_site.py")

    if "fetch_release_firmware.py" not in workflow:
        fail(problems, "the Pages workflow no longer runs "
                       "tools/fetch_release_firmware.py -- the installer would "
                       "silently drop back to offering only the newest build")

    if 'id="release"' not in template:
        fail(problems, "site/index.template.html has no version selector "
                       "(id=\"release\") -- older releases would be published "
                       "and unreachable")

    if "cached_releases" not in generator:
        fail(problems, "gen_site.py no longer reads the cached release index -- "
                       "tools/fetch_release_firmware.py would download binaries "
                       "the site never publishes")

    # The Experimental page has the same three pieces: the workflow that
    # downloads each build from its CI run, the generator that publishes it,
    # and the data file that says which. Dropping the download step leaves a
    # page that generates and deploys with every card saying the image is
    # absent -- for the one reader who came for it.
    if "site/_experimental" not in workflow or "gh run download" not in workflow:
        fail(problems, "the Pages workflow no longer downloads the experimental "
                       "builds (gh run download into site/_experimental) -- the "
                       "Experimental page would publish cards with no image")
    if "actions: read" not in workflow:
        fail(problems, "the Pages workflow lacks `actions: read`, which `gh run "
                       "download` needs to fetch another run's artifact")
    if "experimental_builds" not in generator:
        fail(problems, "gen_site.py no longer reads site/experimental.json -- "
                       "the Experimental page would be empty whatever it says")
    captured = io.StringIO()
    try:
        with contextlib.redirect_stderr(captured):
            builds = gen_site.validate_experimental()
    except SystemExit:
        builds = []
        message = captured.getvalue().strip() or "gen_site.py rejected site/experimental.json"
        for line in message.splitlines():
            fail(problems, line.replace("gen_site.py: ", "", 1) +
                 " -- fix site/experimental.json, or the Pages build fails on main")

    # An entry outlives its image: CI keeps an attached build for
    # EXPERIMENTAL_RETENTION_DAYS, and after that the Pages download fails
    # and every deploy with it. The first entry's image had expired, and what
    # found it was a review reading the dates, 34 days after its run, before a
    # deploy had tried it. So the age is checked here, where every
    # pull request sees it: a warning from EXPERIMENTAL_WARN_DAYS, a
    # failure from the retention on -- the image is gone some time on that
    # day, by the hour the run was created.
    #
    # On a tag it is a warning however old it is. release.yml runs this over
    # the tag's own files (it sets BRAINO_RELEASE_TAG), which nobody can
    # change, so a tag cut with a young entry would start failing a month
    # later, and a release that stopped part-way could no longer be finished
    # from it. The Pages deploy reads main's files, and still fails.
    tag = os.environ.get("BRAINO_RELEASE_TAG")
    retention = re.search(r"name: braino-\$\{\{ matrix\.target\.env \}\}\s*\n"
                          r"\s*path: dist/\s*\n\s*retention-days: (\d+)",
                          read(".github", "workflows", "ci.yml"))
    if not retention:
        fail(problems, "ci.yml's step attaching each image to its run no longer "
                       "states retention-days -- the age check on "
                       "site/experimental.json cannot be trusted")
    elif int(retention.group(1)) != gen_site.EXPERIMENTAL_RETENTION_DAYS:
        fail(problems, "ci.yml keeps each attached image %s days but gen_site.py's "
                       "EXPERIMENTAL_RETENTION_DAYS says %d -- make them agree"
                       % (retention.group(1), gen_site.EXPERIMENTAL_RETENTION_DAYS))
    for build in builds:
        days, basis = gen_site.experimental_age(build)
        left = gen_site.EXPERIMENTAL_RETENTION_DAYS - days
        if left <= 0 and tag:
            print("warning: experimental build %r: its image is %d days old (%s), "
                  "and CI keeps one %d days. %s cannot change, so this does not "
                  "stop its release; the site cannot be deployed until the entry "
                  "is removed from main's site/experimental.json or pointed at a "
                  "newer run" % (build["id"], days, basis,
                                 gen_site.EXPERIMENTAL_RETENTION_DAYS, tag))
        elif left <= 0:
            fail(problems, "experimental build %r: its image is %d days old (%s), "
                           "and CI keeps one %d days -- the Pages deploy cannot "
                           "download it. Remove the entry from "
                           "site/experimental.json, or point it at a newer run "
                           "of %s with that artifact and set run_created"
                           % (build["id"], days, basis,
                              gen_site.EXPERIMENTAL_RETENTION_DAYS, build["branch"]))
        elif days >= gen_site.EXPERIMENTAL_WARN_DAYS:
            print("warning: experimental build %r: its image is %d days old (%s); "
                  "the Pages deploy fails in %d day(s) unless the entry is "
                  "removed or pointed at a newer run" % (build["id"], days, basis, left))


def check_experimental_ages(problems):
    """The days on which an experimental build is warned about and refused.

    The tree's own entry is young on nearly every run, so the warning, the
    failure, a release's tag and an entry with no run_created would first be
    reached on the day they are needed. Here they are reached on every run:
    the check above as it is, given a made-up entry and a made-up today.
    """
    created = datetime.date(2026, 1, 1)
    margin = datetime.timedelta(days=gen_site.EXPERIMENTAL_ADDED_MARGIN_DAYS)
    entry = {"id": "made-up", "run": 1, "branch": "fix/made-up",
             "added": (created + margin).isoformat()}
    for build in (dict(entry, run_created=created.isoformat()), entry):
        for days, tag, wanted in ((24, "", "nothing"), (25, "", "a warning"),
                                  (29, "", "a warning"), (30, "", "a failure"),
                                  (30, "v0.0.1", "a warning")):
            today = created + datetime.timedelta(days=days)
            found, printed = [], io.StringIO()
            with mock.patch.object(gen_site, "validate_experimental", lambda: [build]), \
                    mock.patch.object(gen_site, "utc_today", lambda: today), \
                    mock.patch.dict(os.environ, {"BRAINO_RELEASE_TAG": tag}, clear=True), \
                    contextlib.redirect_stdout(printed):
                check_older_versions(found)
            got = "nothing"
            if any(build["id"] in problem for problem in found):
                got = "a failure"
            elif build["id"] in printed.getvalue():
                got = "a warning"
            if got != wanted:
                fail(problems, "tools/check_docs.py gives %s for an experimental build "
                               "%d days old, %s run_created%s, and should give %s"
                               % (got, days,
                                  "with" if "run_created" in build else "without",
                                  ", on a release's tag" if tag else "", wanted))


def check_site_licences(problems):
    """The installer must serve the licences of the libraries in its images.

    README and NOTICE.md say it does, and the site's footer links the file.
    gen_site.py does not write it: pages.yml does, in a step of its own after
    the firmware is in place, so a page without that step generates, deploys
    and flashes as before, and only the link is dead.
    """
    if 'href="firmware/THIRD-PARTY-LICENSES.txt"' not in read("site", "index.template.html"):
        fail(problems, "site/index.template.html no longer links "
                       "firmware/THIRD-PARTY-LICENSES.txt -- the page serves "
                       "images with other people's libraries in them, whose "
                       "licences go with them")
    if not re.search(r"^\s+run: python tools/third_party\.py notices "
                     r"--out _site/firmware/THIRD-PARTY-LICENSES\.txt\s*$",
                     read(".github", "workflows", "pages.yml"), re.M):
        fail(problems, "pages.yml no longer writes "
                       "_site/firmware/THIRD-PARTY-LICENSES.txt "
                       "(tools/third_party.py notices) -- the site's footer "
                       "links it, and the images' licences go with them")


def check_site_screens(problems):
    """Every still the site shows must exist.

    This used to assert the other direction too -- every still on disk had to
    appear on the site -- because the site showed all ninety-one, so an orphan
    meant a game had been added and not wired up. The page now shows six
    chosen ones and links to the README gallery for the rest, so that reading
    is gone. What it was protecting is not: check_screens() above still fails
    when a still has no generator entry, when a generated one is missing from
    disk, and when a playable game has no screenshot at all.

    gen_site.validate_site_screens() is the authority; it reports through
    die(), which writes to stderr and raises SystemExit. Left alone that would
    kill check_docs.py mid-run and hide every later problem, so capture both
    and turn them into ordinary problem strings.
    """
    captured = io.StringIO()
    try:
        with contextlib.redirect_stderr(captured):
            gen_site.validate_site_screens()
    except SystemExit:
        message = captured.getvalue().strip() or "gen_site.py rejected the screen set"
        for line in message.splitlines():
            fail(problems, line.replace("gen_site.py: ", "", 1) +
                 " -- fix tools/gen_site.py, or the Pages build fails on main")


# Links gen_site.uncounted_links() must refuse, and ones it must let by. It let
# a name with no target through, and never read the name the page's script
# gives the Install button, which is the one every install is counted under.
MISCOUNTED = (
    '<a href="x/braino.zip">', '<a href="x/braino.zip" data-goatcounter-click="download-card">',
    '<a href="x/braino.zip" data-goatcounter-click="install-card-rg40xxv">',
    '<a href="x/braino.zip" data-goatcounter-click="download-cards-rg40xxv">',
    '<a download href="x/braino">',
    '<button slot="activate" data-goatcounter-click="install-firmware">',
    "b.setAttribute('data-goatcounter-click', 'install-boards-' + board);",
    "b.setAttribute('data-goatcounter-click', board);",
    '<a href="x/braino.zip" data-goatcounter-click="download-card-rg40xxv-update@">',
    '<a href="x/braino.zip" data-goatcounter-click="download-card-rg40xxv@v5.16.0">',
)
COUNTED = (
    '<a href="privacy.html">', '<button type="button">',
    '<a href="x/braino.zip" data-goatcounter-click="download-card-rg40xxv-update">',
    '<button slot="activate" data-goatcounter-click="install-firmware-unset">',
    '<a href="x/braino.zip" data-goatcounter-click="download-card-rpizero2w-img@5.16.0">',
    "b.setAttribute('data-goatcounter-click', 'install-firmware-' + board + '-' + env);",
)


def check_site_counts(problems):
    """Every download and install link must say what a click on it counts as.

    The website counts clicks on its download and install links with
    GoatCounter, by the name each link carries (gen_site.count_click() has
    the scheme). A link with no name is not counted at all, and one under a
    name of its own cannot be read beside the rest -- the Pi's images, their
    updates, the card games and the posters each came close. gen_site.py
    refuses to write such a page; this runs the same validator over the
    templates, an Experimental card and the pages made from documents, so it
    fails here rather than in the Pages build on main.
    """
    for link in MISCOUNTED:
        if not gen_site.uncounted_links(link):
            fail(problems, "gen_site.uncounted_links() lets %s by" % link)
    for link in COUNTED:
        if gen_site.uncounted_links(link):
            fail(problems, "gen_site.uncounted_links() refuses %s" % link)
    captured = io.StringIO()
    try:
        with contextlib.redirect_stderr(captured):
            gen_site.validate_counted_links()
    except SystemExit:
        message = captured.getvalue().strip() or "gen_site.py rejected a download link"
        for line in message.splitlines():
            line = line.strip().replace("gen_site.py: ", "", 1)
            if line.endswith(":"):
                line = line[:-1]        # the heading of the lines after it
            else:
                line += " -- name it through gen_site.download_links() or count_click()"
            fail(problems, line)


def check_posters(problems):
    """The number a poster prints must be the number there is.

    A poster is a picture, drawn by hand with tools/gen_poster.py, and one
    said "49 games" on a page that counted 53. The generator counts them
    itself and writes what it printed into the PDF's Subject, which this
    reads back.
    """
    for edition, real in (("devices", "%d games" % len(playable_apps())),
                          ("makers", "%s themes" % theme_count())):
        name = "site/assets/braino-poster-A2-%s.pdf" % edition
        with open(os.path.join(ROOT, *name.split("/")), "rb") as f:
            subject = re.search(rb"/Subject \(([^)]*)\)", f.read())
        printed = subject.group(1).decode("ascii", "replace") if subject else "no count"
        if printed != real:
            fail(problems, "%s prints %s, and there are %s -- run python "
                           "tools/gen_poster.py and look at both previews"
                 % (name, printed, real))


def check_featured(problems):
    """Every featured entry must still have its evidence, unaltered.

    site/featured.json describes other people's pages, and each entry is backed
    by a dated screenshot in site/featured/ whose SHA-256 is recorded beside it.
    gen_site.featured_entries() is the authority -- it refuses a missing
    screenshot, an orphaned one, a hash that no longer matches the file, a
    capture dated before the piece was published, and an archive link that is
    not the Wayback Machine. Like the stills, it reports through die(), so it
    is captured here rather than allowed to end the run.
    """
    captured = io.StringIO()
    try:
        with contextlib.redirect_stderr(captured):
            gen_site.validate_featured()
    except SystemExit:
        message = captured.getvalue().strip() or "gen_site.py rejected site/featured.json"
        for line in message.splitlines():
            fail(problems, line.replace("gen_site.py: ", "", 1) +
                 " -- fix site/featured.json or site/featured/, or the Pages build "
                 "fails on main")


def check_badges(problems):
    """The README badges must not become the next stale fact.

    Shields.io badges are images with the value baked into the URL, so a
    version, a game count or a flash percentage typed into one drifts exactly
    the way the README's headline game count and flash figure already did --
    and a wrong number is more believable in a badge, because it looks
    generated. These three are checked against the same sources the rest of
    this file uses.
    """
    readme = guide.text()

    match = re.search(r"BRAINO_VERSION\s+\"([^\"]+)\"", read("include", "AppVersion.h"))
    # A pre-release version carries a suffix -- "5.0.1-SNAPSHOT" -- and
    # shields.io renders a literal dash only when it is doubled, so the badge
    # spells that "5.0.1--SNAPSHOT". Undo the escaping before comparing, or
    # every snapshot bump reads as a drifted badge and this check gets ignored.
    badge = re.search(r"img\.shields\.io/badge/version-([\d.]+(?:--[A-Za-z][\w.]*)?)-",
                      readme)
    if match and badge and badge.group(1).replace("--", "-") != match.group(1):
        fail(problems, "README version badge says %s, AppVersion.h says %s"
             % (badge.group(1), match.group(1)))

    count = len(playable_apps())
    badge = re.search(r"img\.shields\.io/badge/games-(\d+)-", readme)
    if badge and int(badge.group(1)) != count:
        fail(problems, "README games badge says %s, the registry has %d playable apps"
             % (badge.group(1), count))

    # The licence badge must match the LICENSE file. A badge claiming the
    # wrong licence is a legal statement, not a cosmetic slip.
    licence_badge = re.search(r"img\.shields\.io/badge/license-([A-Za-z0-9.\-]+)-",
                              readme)
    if licence_badge:
        if not os.path.isfile(os.path.join(ROOT, "LICENSE")):
            fail(problems, "README has a licence badge but there is no LICENSE file")
        else:
            text = read("LICENSE")
            head = text[:400]
            if "GNU GENERAL PUBLIC LICENSE" in head and "Version 3" in head:
                actual = "GPLv3"
            elif "MIT License" in head:
                actual = "MIT"
            elif "Apache License" in head:
                actual = "Apache-2.0"
            else:
                actual = None
            if actual and licence_badge.group(1) != actual:
                fail(problems, "README licence badge says %s, LICENSE is %s"
                     % (licence_badge.group(1), actual))

    badge = re.search(r"img\.shields\.io/badge/flash-([\d.]+)%25", readme)
    if not badge:
        return
    figures = elf_size.build_figures(elf_size.default_elf(ROOT))
    if figures is None:
        stated = re.search(r"([\d,]{6,})\s*/\s*" + re.escape(FLASH_CAP), readme)
        if not stated:
            return
        flash = int(stated.group(1).replace(",", ""))
    else:
        flash = figures[0]
    real = round(100.0 * flash / elf_size.FLASH_CAPACITY, 1)
    if abs(float(badge.group(1)) - real) > 0.05:
        fail(problems, "README flash badge says %s%%, the real figure is %.1f%%"
             % (badge.group(1), real))


def check_released_version(problems):
    """`main` must never carry a pre-release version.

    This is written in the past tense of a failure. Publishing the landing page
    meant merging `dev` into `main`, and a merge brings everything on the
    branch -- including `include/AppVersion.h`. So `main` inherited
    5.13.0-SNAPSHOT, GitHub Pages built the installer from it, and the version
    picker offered a snapshot as `(latest)`.

    Worse than the label: `tools/gen_site.py` writes the same string into
    `firmware/latest.txt`, which every console with Wi-Fi reads daily, and
    `Board::compareVersions()` only ranks a pre-release below a release when
    the numbers are equal. 5.13.0-SNAPSHOT beats 5.12.1 on the minor number, so
    every owner on 5.12.1 was told an update was waiting and pointed at an
    unreleased build.

    Every existing check passed, and none of them was wrong: check_version()
    asserts that AppVersion.h, the README and the CHANGELOG agree with each
    other, and all three agreed -- they all said 5.13.0-SNAPSHOT. Consistency
    was checked. The policy that `main` is the released state was written in
    CLAUDE.md and nowhere a machine could read it, and `release.yml` refuses a
    -SNAPSHOT only when publishing a tag, which is far too late to stop a merge.

    So this is the check that had to exist. It runs only where the policy
    applies -- `main`, and pull requests targeting it -- because `dev` carries
    a snapshot between releases by design.
    """
    version = find_version()
    if version is None:
        fail(problems, "AppVersion.h: BRAINO_VERSION not found")
        return
    if "-" in version:
        fail(problems, "BRAINO_VERSION is '%s', a pre-release, and this is "
                       "main. Whatever main carries is what the installer "
                       "offers as `latest` and what firmware/latest.txt tells "
                       "every console to update to. Cut the release, or take "
                       "the change to main without dev's version bump."
             % version)

    changelog = read("CHANGELOG.md")
    first = re.search(r"^## (\S+)", changelog, re.M)
    if first and "-" in first.group(1):
        fail(problems, "CHANGELOG.md leads with '%s', an unreleased section, "
                       "and this is main. Unreleased notes belong on dev."
             % first.group(1))


def find_version():
    match = re.search(r'BRAINO_VERSION\s+"([^"]+)"', read("include", "AppVersion.h"))
    return match.group(1) if match else None


NUMBER_WORDS = {"one": 1, "two": 2, "three": 3, "four": 4, "five": 5, "six": 6,
                "seven": 7, "eight": 8, "nine": 9, "ten": 10, "eleven": 11,
                "twelve": 12, "thirteen": 13, "fourteen": 14, "fifteen": 15,
                "sixteen": 16, "seventeen": 17, "eighteen": 18, "nineteen": 19}
TENS_WORDS = {"twenty": 20, "thirty": 30, "forty": 40, "fifty": 50}


def number_said(word):
    """24, nine, twenty-five: the number a word says, or None if it is not one."""
    word = word.lower()
    if word.isdigit():
        return int(word)
    if word in NUMBER_WORDS:
        return NUMBER_WORDS[word]
    tens, _, ones = word.partition("-")
    if tens not in TENS_WORDS or (ones and ones not in NUMBER_WORDS):
        return None
    return TENS_WORDS[tens] + NUMBER_WORDS.get(ones, 0)


def prose_documents():
    """The documents a reader takes as the truth about the product today. The
    CHANGELOG is left out: it is a record of what was true when."""
    found = ["README.md", "PRIVACY.md", "SECURITY.md", "CONTRIBUTING.md"]
    found += rulebooks()
    for folder in ("docs", "host"):
        for dirpath, dirnames, filenames in os.walk(os.path.join(ROOT, folder)):
            dirnames[:] = [d for d in dirnames if d not in ("rocknix", "_build")]
            for name in filenames:
                if name.endswith(".md"):
                    found.append(os.path.relpath(os.path.join(dirpath, name), ROOT))
    found += ["site/index.template.html"]
    return sorted({path.replace("\\", "/") for path in found})


def theme_count():
    """How many themes there are: Board's ThemeMode is the count."""
    modes = re.search(r"enum class ThemeMode[^{]*\{[^}]*\bCount = (\d+)",
                      read("src", "hal", "Board.h"))
    return int(modes.group(1)) if modes else None


# Sentences about the themes there once were, not the ones there are.
THEMES_ONCE = ("nine themes shipped with", "visible with two themes")

# How many levels each course has, as README's "A level kept for each player"
# says it: the game's id, its course's header, what gives the number there
# (levels_counted() reads it) and the words that follow the number. A course in
# tracks has a row a track, or one row whose constant is a list. Every game
# that stores a level has a row: check_course_levels() finds those games in the
# source and fails for one that has none, so a course cannot be left out here
# without anybody being told.
COURSE_LEVELS = (
    ("math", "MathCourse.h", "LEVEL_COUNT", "levels of adding and taking away,"),
    ("multiply", "MultiplicationCourse.h", "LEVEL_COUNT", "of times tables and division"),
    ("counting", "CountingCourse.h", "LEVEL_COUNT", "of counting"),
    ("shapearith", "ShapeArithCourse.h", "LEVEL_COUNT", "of adding and taking away with shapes"),
    ("fingers", "FingersCourse.h", "LEVEL_COUNT", "of numbers to ten on the hands"),
    ("time", "TimeCourse.h", "LEVEL_COUNT", "of reading a clock"),
    ("numberline", "NumberLineCourse.h", "LEVEL_COUNT", "on the number line"),
    ("calendar", "CalendarCourse.h", "DAY_LEVELS", "of days"),
    ("calendar", "CalendarCourse.h", "MONTH_LEVELS", "of months"),
    ("colormix", "ColorMixCourse.h", "LEVEL_COUNT", "of mixing colours"),
    ("shapecolor", "ShapesCourse.h", "LEVEL_COUNT", "of shapes"),
    ("oddone", "OddOneCourse.h", "LEVEL_COUNT", "of spotting a difference"),
    ("money", "MoneyCourse.h", "LEVEL_COUNT", "of coins and change"),
    ("fractions", "FractionsCourse.h", "LEVEL_COUNT", "of fractions"),
    ("percent", "PercentCourse.h", "LEVEL_COUNT", "of percents"),
    ("roman", "RomanCourse.h", "LEVEL_COUNT", "of Roman numerals"),
    ("pencilmath", "PencilMathCourse.h", "LEVEL_COUNTS", "of written sums in four tracks"),
    ("sort", "SortCourse.h", "LEVEL_COUNT", "of putting numbers in order"),
    ("memory", "MemoryCourse.h", "LEVEL_COUNT", "of remembering where cards are"),
    ("cinnamon", "CinnamonCourse.h", "LEVEL_COUNT", "of repeating a sequence"),
    ("flags", "FlagCourse.h", "LEVEL_COUNT", "of flags and capitals"),
    ("stateflags", "StateImageCourse.h", "LEVEL_COUNT", "of state flags"),
    ("statemaps", "StateImageCourse.h", "LEVEL_COUNT", "of state outlines"),
    ("states", "StatesCourse.h", "LEVEL_COUNT", "of states, capitals"),
    ("space", "SpaceCourse.h", "LEVEL_COUNT", "of the solar system"),
    ("spanish", "SpanishCourse.h", "LEVEL_COUNT", "of first words in Spanish"),
    ("botany", "BotanyCourse.h", "LEVEL_COUNT", "of plants"),
    ("humanbody", "HumanBodyCourse.h", "LEVEL_COUNT", "of the human body"),
    ("bodysystems", "BodySystemsCourse.h", "LEVEL_COUNT", "of how the body works together"),
    ("animals", "AnimalsCourse.h", "LEVEL_COUNT", "of how animals live"),
    ("grewords", "GreCourse.h", "LEVEL_COUNT", "of vocabulary"),
    ("elements", "ElementsCourse.h", "LEVEL_COUNT", "of the periodic table"),
    ("circuits", "CircuitsCourse.h", "LEVEL_COUNT", "of electric circuits"),
    ("wordsearch", "WordSearchCourse.h", "LEVEL_COUNT", "of word searches"),
    ("crossword", "CrosswordCourse.h", "LEVEL_COUNT", "of crosswords"),
    ("mixbag", "MixBagRun.h", "LEVEL_COUNT", "of questions from every quiz"),
    ("trace", "TracingCourse.h", "TRACE_STAGE_COUNT", "stages of tracing letters"),
    ("cursive", "TracingCourse.h", "CURSIVE_STAGE_COUNT", "stages of joined-up writing"),
    ("likho", "TracingCourse.h", "LIKHO_STAGE_COUNT", "stages of writing Hindi"),
)


def levels_counted(header, name):
    """What a course's constant comes to, or None: a number written out, the
    rows of the table a sizeof counts, or the sum of a list of numbers."""
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", read("src", "games", header), flags=re.S)
    text = re.sub(r'"(?:[^"\\]|\\.)*"', '""', text)
    stated = re.search(r"\b%s\s*(?:\[\w*\])?\s*=\s*([^;]+);" % name, text)
    if not stated:
        return None
    value = stated.group(1).strip()
    if value.isdigit():
        return int(value)
    if re.fullmatch(r"\{[\d,\s]+\}", value):
        return sum(int(number) for number in re.findall(r"\d+", value))
    counted = re.fullmatch(r"sizeof\((\w+)\)\s*/\s*sizeof\(\1\[0\]\)", value)
    table = counted and re.search(r"\b%s\[\w*\]\s*=\s*\{" % counted.group(1), text)
    if not table:
        return None
    depth, rows = 1, 0
    for char in text[table.end():]:
        if char == "{":
            depth += 1
            rows += depth == 2
        elif char == "}":
            depth -= 1
            if depth == 0:
                return rows
    return None


def course_games():
    """{id: launcher label} of every game that stores a player's level."""
    own, _shared = game_libs.libraries()
    found = {}
    for app in playable_apps():
        for stem in own[app.id]:
            path = os.path.join(ROOT, "src", "games", stem + ".cpp")
            if os.path.exists(path) and "setCourseLevel(" in read("src", "games", stem + ".cpp"):
                found[app.id] = app.label
    return found


def check_course_levels(problems):
    """How many levels README gives each course, against the courses.

    Its list said nine levels of plants for as long as Botany had sixteen: the
    table of games above it was corrected and the list was not. So both are
    held, for every course: the list, and the row of a course that is not in
    tracks (Calendar's and Pencil Math's rows give no one number).
    """
    readme = guide.text()
    section = re.search(r"### A level kept for each player\n(.*?)\n### ", readme, re.S)
    if not section or " are courses" not in re.sub(r"\s+", " ", section.group(1)):
        fail(problems, "README.md: no 'A level kept for each player' section that says "
                       "which games are courses")
        return
    text = re.sub(r"\s+", " ", section.group(1))
    tables = readme.split("| Game | What it is | What it builds |", 1)[-1]
    courses = course_games()
    rows = [row[0] for row in COURSE_LEVELS]
    for game in sorted(set(courses) - set(rows)):
        fail(problems, "%s keeps a level for each player and COURSE_LEVELS has no row for "
                       "it: say in README's 'A level kept for each player' how many it has, "
                       "and add the row" % courses[game])
    named = set(re.findall(r"\*\*([^*]+)\*\*", text.split(" are courses", 1)[0]))
    for label in sorted(set(courses.values()) - named):
        fail(problems, "README.md: 'A level kept for each player' does not name %s, "
                       "which keeps one" % label)
    for label in sorted(named - set(courses.values())):
        fail(problems, "README.md: 'A level kept for each player' names %s, and no game "
                       "of that name stores a level" % label)
    for game, header, constant, words in COURSE_LEVELS:
        if game not in courses:
            fail(problems, "COURSE_LEVELS has a row for %s, and no game of that id stores "
                           "a level" % game)
            continue
        real = levels_counted(header, constant)
        said = re.search(r"([\w-]+) %s" % re.escape(words), text)
        if real is None:
            fail(problems, "src/games/%s: cannot count %s" % (header, constant))
            continue
        if not said:
            fail(problems, "README.md no longer says how many levels '%s' has; if it was "
                           "reworded, change COURSE_LEVELS with it" % words)
        elif number_said(said.group(1)) != real:
            fail(problems, "README.md says '%s %s'; %s has %d"
                 % (said.group(1), words, header, real))
        if rows.count(game) > 1 or constant == "LEVEL_COUNTS":
            continue
        row = re.search(r"^\| \*\*%s\*\* \|.*$" % re.escape(courses[game]), tables, re.M)
        count = row and re.search(r"([\w-]+) (?:levels|stages)\b", row.group(0))
        if not count:
            fail(problems, "README.md: the row of %s in the games' tables does not say how "
                           "many levels it has (%d)" % (courses[game], real))
        elif number_said(count.group(1)) != real:
            fail(problems, "README.md: the row of %s in the games' tables says '%s'; %s has %d"
                 % (courses[game], count.group(0), header, real))


def check_counted_claims(problems):
    """Facts in prose that a file in the tree states, so they cannot drift.

    Each of these went stale once with nothing to say so: LANGUAGES.md kept the
    string counts and the free flash of two releases before (956 strings and
    26 KB free, against 1,073 and about 200 KB); the Pi's README said seven
    group games when Quiz time made eight; WASM_SPIKE.md and PRIVACY.md said
    no product image ran games from a card after every ESP32 image did; the
    README said twenty-four themes and the site nine when there were
    twenty-five; and the platform table called the Attaky Core experimental
    after it became a product.
    """
    langs = read("docs", "LANGUAGES.md")

    def string_count(*parts):
        match = re.search(r"LANG_STRING_COUNT = (\d+)", read(*parts))
        return int(match.group(1)) if match else None

    boards = string_count("src", "ui", "LangStrings.cpp")
    host = string_count("host", "src", "HostLangStrings.cpp")
    for what, real, pattern in (
            ("the boards' set", boards, r"\| The boards \|[^\n]*?\| ([\d,]+) \|"),
            ("Linux and Android's set", host, r"\| Linux and Android \|[^\n]*?\| ([\d,]+) \|"),
            ("the system screens' strings", boards, r"Measured on the ([\d,]+)\s+strings")):
        match = re.search(pattern, langs)
        if real is None or not match:
            fail(problems, "docs/LANGUAGES.md: cannot find the string count for %s" % what)
            continue
        if int(match.group(1).replace(",", "")) != real:
            fail(problems, "docs/LANGUAGES.md says %s strings for %s; the generated "
                           "table has %d (LANG_STRING_COUNT) -- re-measure the "
                           "table beside it too" % (match.group(1), what, real))

    # Free flash: about N KB, against the figure the rulebook states.
    free = re.search(r"app partition is [\d,]+ KB and about ([\d,]+) KB of it is free", langs)
    stated = re.search(r"([\d,]{6,})\s*/\s*" + re.escape(FLASH_CAP), read("CLAUDE.md"))
    if not free:
        fail(problems, "docs/LANGUAGES.md: no 'about N KB of it is free'")
    elif stated:
        real_kb = (elf_size.FLASH_CAPACITY - int(stated.group(1).replace(",", ""))) / 1024.0
        said = int(free.group(1).replace(",", ""))
        if abs(said - real_kb) > max(10, real_kb * 0.1):
            fail(problems, "docs/LANGUAGES.md says about %d KB of the app partition "
                           "is free; the build figure leaves %.0f KB" % (said, real_kb))

    # Group games: the list in HostParty.cpp is the count.
    party = read("host", "src", "HostParty.cpp")
    listed = re.search(r"Game\* const list\[\] = \{(.*?)\};", party, re.S)
    group_games = len(re.findall(r"&\w+\(\)", listed.group(1))) if listed else 0
    if not group_games:
        fail(problems, "host/src/HostParty.cpp: cannot find the group games' list")
    patterns = (r"\b(\w+) (?:group )?games that take the whole television",
                r"\bThe (\w+) are Pin drop",
                r"\b(\w+) group games\b")
    for rel in prose_documents():
        text = read(*rel.split("/"))
        for pattern in patterns:
            for match in re.finditer(pattern, text, re.I):
                count = number_said(match.group(1))
                if count is not None and group_games and count != group_games:
                    fail(problems, "%s says %s group games; HostParty.cpp lists %d"
                         % (rel, match.group(1), group_games))

    # Themes. Every number standing directly before the word is held to the
    # count, so a part of them is "three of the themes" and what was true
    # once is in THEMES_ONCE.
    themes = theme_count()
    if not themes:
        fail(problems, "src/hal/Board.h: cannot find how many themes ThemeMode has")
    for rel in prose_documents() if themes else ():
        text = read(*rel.split("/"))
        for once in THEMES_ONCE:
            text = text.replace(once, "")
        for match in re.finditer(r"([\w-]+)[*_]*\s+(?:themes|palettes)\b", text, re.I):
            count = number_said(match.group(1))
            if count is not None and count != themes:
                fail(problems, "%s says %s themes; ThemeMode in src/hal/Board.h has %d"
                     % (rel, match.group(1), themes))

    # Games from a card are in every ESP32 product image while the product
    # environments compose [card_games].
    ini = read("platformio.ini")
    kinds = envs_tool.classify(ini)
    bodies = dict(envs_tool.sections(ini))
    if any("${card_games." in bodies[env] for env, kind in kinds.items()
           if kind == envs_tool.PRODUCT):
        for rel in prose_documents():
            text = read(*rel.split("/"))
            for match in re.finditer(r"in no product image|no ESP32 product image carries"
                                     r"|not in any product image", text, re.I):
                fail(problems, "%s says '%s', but every ESP32 product environment "
                               "composes [card_games]" % (rel, match.group(0)))

    # The rulebook's platform table states each board family's environment
    # kind; it must be the one platformio.ini gives.
    claude = read("CLAUDE.md")
    table = re.search(r"## One console, multiple platforms\n(.*?)\n## ", claude, re.S)
    if not table:
        fail(problems, "CLAUDE.md: no '## One console, multiple platforms' section")
        return
    for row in re.findall(r"^\| \*\*(.+?)\*\* \|(.*)$", table.group(1), re.M):
        name, rest = row
        said = re.search(r"custom_env_kind = (\w+)", rest)
        if not said:
            continue
        attaky = "Attaky" in name
        actual = {kinds[env] for env in kinds
                  if kinds[env] != envs_tool.DIAGNOSTIC
                  and envs_tool.board_name(env, ini)
                  and ("Attaky" in envs_tool.board_name(env, ini)) == attaky}
        if actual != {said.group(1)}:
            fail(problems, "CLAUDE.md's platform table says %s is custom_env_kind = "
                           "%s; platformio.ini says %s"
                 % (name, said.group(1), ", ".join(sorted(actual)) or "nothing"))


TESTS_STATUSES = ("test", "hand", "open")
TESTS_ROW_RE = re.compile(r"^\| (\d+) \|(.*)\| (\w+) \|$")
TESTS_SUMMARY_RE = re.compile(
    r"\*\*(\d+) promises: (\d+) proved by a test, (\d+) only by hand, (\d+) open\.\*\*")


def _tests_name_exists(name):
    """A check or test named in docs/TESTS.md, by its path or its bare name:
    tools/, test/host/ or .github/workflows/, where each kind lives."""
    name = name.split()[0]
    for base in ("", "tools", os.path.join("test", "host"), os.path.join(".github", "workflows")):
        if os.path.isfile(os.path.join(ROOT, base, name)):
            return True
    return False


def check_promises_have_tests(problems):
    """docs/TESTS.md: every promise, and what proves it.

    The page is a list of claims about the tree, so the tree holds it to
    them: every check and test it names exists; every tools/check_*.py and
    every test/host/*_test.cpp is named, so a new one cannot go unlisted and
    a renamed one cannot leave a row pointing nowhere; the rows are numbered
    1..N, each is test, hand or open, a row that says test names something
    that runs and a row that says hand says what a person does; and the
    summary at the top is the count of the rows.
    """
    path = os.path.join("docs", "TESTS.md")
    if not os.path.isfile(os.path.join(ROOT, path)):
        fail(problems, "docs/TESTS.md is missing: it lists every promise and what proves it")
        return
    text = read(path)
    named = {n for n in re.findall(r"`([^`\s]+\.(?:py|sh|cpp|yml))(?:[ `])", text) if "*" not in n}
    for name in sorted(named):
        if not _tests_name_exists(name):
            fail(problems, "docs/TESTS.md names %s, which is not in tools/, "
                           "test/host/ or .github/workflows/" % name)
    wanted = ["tools/" + n for n in os.listdir(os.path.join(ROOT, "tools"))
              if n.startswith("check_") and n.endswith(".py")]
    wanted += ["test/host/" + n for n in os.listdir(os.path.join(ROOT, "test", "host"))
               if n.endswith("_test.cpp")]
    for rel in sorted(wanted):
        if os.path.basename(rel) not in named and rel not in named:
            fail(problems, "docs/TESTS.md does not name %s: list the promise it "
                           "proves, or put it under 'Checks and tests that guard "
                           "how it works'" % rel)
    counts = dict.fromkeys(TESTS_STATUSES, 0)
    number = 0
    for line in text.splitlines():
        m = TESTS_ROW_RE.match(line)
        if not m:
            continue
        number += 1
        if int(m.group(1)) != number:
            fail(problems, "docs/TESTS.md: row %s should be numbered %d" % (m.group(1), number))
        status = m.group(3)
        if status not in counts:
            fail(problems, "docs/TESTS.md row %d is %r, not one of %s"
                           % (number, status, ", ".join(TESTS_STATUSES)))
            continue
        counts[status] += 1
        proof = m.group(2).split("|")[2]
        if status == "test" and "`" not in proof:
            fail(problems, "docs/TESTS.md row %d says test and names no check or test" % number)
        if status == "hand" and "By hand:" not in proof:
            fail(problems, "docs/TESTS.md row %d says hand and gives no 'By hand:' check" % number)
        if status == "open" and "none yet" not in proof:
            fail(problems, "docs/TESTS.md row %d says open and says nothing of the "
                           "test that would prove it ('none yet: ...')" % number)
    summary = TESTS_SUMMARY_RE.search(text)
    want = (number, counts["test"], counts["hand"], counts["open"])
    if not summary or tuple(int(g) for g in summary.groups()) != want:
        fail(problems, "docs/TESTS.md's summary should read '**%d promises: %d proved by "
                       "a test, %d only by hand, %d open.**'" % want)


def main():
    parser = argparse.ArgumentParser(description="Check the docs against the code.")
    parser.add_argument("--released", action="store_true",
                        help="also assert this tree is a released state: no "
                             "pre-release version, no unreleased changelog "
                             "section. Run this on main and on pull requests "
                             "targeting it, never on dev.")
    args = parser.parse_args()

    problems = []
    problems += guide.problems()
    check_version(problems)
    check_one_version(problems)
    check_release_notes(problems)
    check_release_notes_rules(problems)
    check_game_count(problems)
    check_rulebook_counts(problems)
    check_player_wording(problems)
    check_agents_index(problems)
    check_source_tree(problems)
    check_size_agreement(problems)
    check_about_is_derived(problems)
    check_credits_match_artwork(problems)
    check_games_are_documented(problems)
    check_games_out_forms(problems)
    check_where_games_play(problems)
    check_screens(problems)
    check_site(problems)
    check_badges(problems)
    check_counted_claims(problems)
    check_course_levels(problems)
    check_promises_have_tests(problems)
    check_experimental_ages(problems)
    if args.released:
        check_released_version(problems)

    if problems:
        print("Docs are out of sync with the code:\n")
        for problem in problems:
            print("  - %s" % problem)
        print("\n%d problem(s). See the standing rules at the top of CLAUDE.md."
              % len(problems))
        return 1

    print("Docs check: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
