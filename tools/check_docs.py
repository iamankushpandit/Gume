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
import io
import os
import re
import sys

import elf_size
import envs as envs_tool
import doc_pages
import gen_site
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

    readme = read("README.md")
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


def check_game_count(problems):
    """The headline game count is the fact that has gone stale most often."""
    count = str(len(playable_apps()))

    readme = read("README.md")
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
# players, the administrator. Never children, kids or adults -- the console
# does not know anybody's age and its documents do not guess.
PLAYER_WORDS = re.compile(r"(?<![-\w])(child|children|childs|kids?|adults?)\b", re.I)
# Places those words mean something else, each with its reason.
PLAYER_WORDS_ALLOWED = (
    # The NVS key for the number of players. It is persisted on every device,
    # so renaming it would orphan every player's profile.
    '"kids"',
    # A three-letter word to trace (a young goat as much as anything).
    '"kid"',
)
CODE_STRING = re.compile(r'"(?:[^"\\\n]|\\.)*"')


def check_player_wording(problems):
    """No "child", "kids" or "adult" where a reader will see it.

    Checked: every rulebook, the README, docs/*.md, the site template and
    every string literal under src/ (the words on the screen). Not checked:
    CHANGELOG.md, which records the change away from those words, quoted
    coverage in site/featured.json, and identifiers in code.
    """
    docs = list(rulebooks()) + ["README.md"]
    docs += sorted("docs/" + n for n in os.listdir(os.path.join(ROOT, "docs"))
                   if n.endswith(".md"))
    docs += ["PRIVACY.md", "site/index.template.html",
             "site/featured.template.html", "site/doc.template.html"]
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
    readme = read("README.md")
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
    readme = read("README.md")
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
    for symbol in ("playableAppAt", "playableAppCount", "FIRMWARE_VERSION",
                   "BRAINO_COPYRIGHT",
                   "BOARD_NAME", "BleBeacon::active"):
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
        text = read(doc)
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
    """
    titles = [app.title for app in playable_apps()]
    if not titles:
        fail(problems, "AppRegistry metadata: could not parse any game titles")
        return

    readme = read("README.md")
    for title in titles:
        if title not in readme:
            fail(problems, "game '%s' is in the playable app registry but never named in "
                           "README.md" % title)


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

    readme = read("README.md")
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
    reimplementing it, so the two cannot drift apart.
    """
    template = read("site", "index.template.html")
    featured_template = read("site", "featured.template.html")
    experimental_template = read("site", "experimental.template.html")
    android_template = read("site", "android.template.html")
    doc_template = read("site", "doc.template.html")
    generator = read("tools", "gen_site.py")

    # Five templates share one generator. A placeholder the generator fills
    # has to appear in at least one of them, or it is a value computed for
    # nobody; one that appears in a template without being filled is caught
    # at generation time, so this is the other half.
    templates = (template, featured_template, experimental_template,
                 android_template, doc_template)
    for placeholder in sorted(set(re.findall(r'\("(\{\{[A-Z_]+\}\})"', generator))):
        if not any(placeholder in text for text in templates):
            fail(problems, "gen_site.py substitutes %s but none of site/"
                           "index.template.html, site/featured.template.html, "
                           "site/experimental.template.html, "
                           "site/android.template.html and "
                           "site/doc.template.html contains it"
                           % placeholder)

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
    check_site_screens(problems)
    check_featured(problems)
    check_doc_pages(problems)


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
            gen_site.validate_experimental()
    except SystemExit:
        message = captured.getvalue().strip() or "gen_site.py rejected site/experimental.json"
        for line in message.splitlines():
            fail(problems, line.replace("gen_site.py: ", "", 1) +
                 " -- fix site/experimental.json, or the Pages build fails on main")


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
    readme = read("README.md")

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


def main():
    parser = argparse.ArgumentParser(description="Check the docs against the code.")
    parser.add_argument("--released", action="store_true",
                        help="also assert this tree is a released state: no "
                             "pre-release version, no unreleased changelog "
                             "section. Run this on main and on pull requests "
                             "targeting it, never on dev.")
    args = parser.parse_args()

    problems = []
    check_version(problems)
    check_one_version(problems)
    check_game_count(problems)
    check_rulebook_counts(problems)
    check_player_wording(problems)
    check_agents_index(problems)
    check_source_tree(problems)
    check_size_agreement(problems)
    check_about_is_derived(problems)
    check_credits_match_artwork(problems)
    check_games_are_documented(problems)
    check_screens(problems)
    check_site(problems)
    check_badges(problems)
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
