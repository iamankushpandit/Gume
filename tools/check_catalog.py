#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check the playable app registry still lines up internally.

`APP_REGISTRY[]` (src/engine/AppRegistry.cpp) binds metadata functions to
concrete game instances. Each playable game declares its own `AppMetadata` once
in its own `.cpp`, including launcher order, icon and default visibility.

It is still possible to drift: a merge can duplicate an index, leave registry
order mismatched with metadata order, point the wrong icon at a game, expose a
playable game to the privileged host API, give two tiles one icon, register a system app without its
capabilities, or leave `PLAYABLE_APP_COUNT` out of sync with the actual
registry entries. This check keeps that from shipping silently.

    python tools/check_catalog.py

Exit 0 = aligned, 1 = something has drifted.

What this can and cannot know
-----------------------------
There is no derivable rule mapping a catalog id to a launcher icon name -- the
pairing is still a human decision ("slide" uses `LauncherIcon::SlidingPuzzle`).
So the check normalises both sides and accepts an exact match or a common
prefix, which covers every pair added since the project started naming them
consistently. The handful of older pairs that do not match are listed in
EXCEPTIONS below, explicitly, one line each. That is the point: a *new*
mismatch is a bug, an *old* one is a documented fact, and the two are told
apart by this table rather than by whoever is reading the diff.
"""

import os
import re
import sys

from app_registry_parser import playable_apps, playable_apps_in_registry_order, system_apps

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Catalog id -> LauncherIcon enumerator, for pairs whose names genuinely differ.
# Every entry here is a deliberate historical naming choice, not a bug. Adding
# a line is a decision; do not add one to silence a real misalignment.
EXCEPTIONS = {
    "multiply":   "Multiplication",
    "slide":      "SlidingPuzzle",
    "shapearith": "ObjectAdd",
    "fingers":    "FingerCount",
    "calendar":   "Sequence",
}


# What a splash can carry on the 320px game canvas less 8px a side: font 2
# is at most ~10px a character, font 1 6px.
SPLASH_TITLE_MAX = 30
SPLASH_SUBTITLE_MAX = 50


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
        return handle.read()


def normalise(name):
    return re.sub(r"[^a-z0-9]", "", name.lower())


def pair_ok(game_id, kind):
    if EXCEPTIONS.get(game_id) == kind:
        return True
    a, b = normalise(game_id), normalise(kind)
    return a == b or a.startswith(b) or b.startswith(a)


def course_key(game_id):
    """The key a game's level is stored under: courseKey() in
    src/engine/AppRuntimeKeep.cpp, track 0. Keep the two in step."""
    h = 2166136261
    for byte in game_id.encode("utf-8"):
        h ^= byte
        h = (h * 16777619) & 0xFFFFFFFF
    return (((h >> 16) ^ (h & 0xFFFF)) & 0x3FFF) or 1


# The entry a card's game is played in: neverATile() in AppRegistry.cpp keeps
# it off the launcher in every build, so its icon is never beside another.
NEVER_A_TILE = ("wasm",)


def system_icons(registry):
    """(id, icon) of every system app, the two that only a build with games
    from a card has included: system_apps() leaves those out, and it was one
    of them, Expansions, that shipped with System Info's icon."""
    table = registry.split("const AppDefinition APP_REGISTRY", 1)[1]
    return re.findall(r'systemApp\(\s*"(\w+)"[^;]*?LauncherIcon::(\w+)', table)


def shared_icons(tiles):
    """The icons more than one of these (id, icon) pairs has."""
    by_icon = {}
    for app_id, icon in tiles:
        by_icon.setdefault(icon, []).append(app_id)
    return {icon: ids for icon, ids in by_icon.items() if len(ids) > 1}


def check(problems):
    registry = read("src", "engine", "AppRegistry.cpp")
    registry_h = read("src", "engine", "AppRegistry.h")
    # The ARRAY order, not the sorted view. appVisibleAt() walks APP_REGISTRY
    # in array order, so that is the order every alignment claim here is about.
    # Checking the sorted list instead makes "launcherIndex == position" a
    # tautology, and this check passed a registry whose array order disagreed
    # with every metadata index in it.
    apps = playable_apps_in_registry_order()
    systems = system_apps()

    declared = re.search(r"PLAYABLE_APP_COUNT\s*=\s*(\d+)", registry_h)
    if not declared:
        problems.append("AppRegistry.h: PLAYABLE_APP_COUNT not found")
        return
    declared = int(declared.group(1))

    if not apps:
        problems.append("AppRegistry.cpp: could not parse any playable app entries")
        return
    system_ids = [app.id for app in systems]

    # 1. Lengths.
    if len(apps) != declared:
        problems.append(
            "APP_REGISTRY has %d playable entries but PLAYABLE_APP_COUNT is %d"
            % (len(apps), declared))

    # 2. Duplicates. Two tiles pointing at one game is the classic merge result.
    registry_indices = [app.index for app in apps]
    for label, seq in (("AppMetadata id", [app.id for app in apps]),
                       ("AppMetadata launcher index", registry_indices)):
        seen = set()
        for i, item in enumerate(seq):
            if item in seen:
                problems.append("%s '%s' appears twice (index %d)" % (label, item, i))
            seen.add(item)

    # 2b. Course keys. A player's level in each game is stored under a 14-bit
    # hash of the game's id (AppContext::courseLevel). Two ids with one key
    # would share a level, silently: a player promoted in one game would find
    # the other one harder. Forty ids collide about one time in twenty, so a
    # new id can; rename it when this fires.
    keys = {}
    for app in apps:
        keys.setdefault(course_key(app.id), []).append(app.id)
    for key, ids in sorted(keys.items()):
        if len(ids) > 1:
            problems.append(
                "game ids %s share course key %d: their players' levels would "
                "be one number. Rename the newer id."
                % (" and ".join("'%s'" % i for i in ids), key))
    seen = set()
    for i, item in enumerate(system_ids):
        if item in seen:
            problems.append("system app id '%s' appears twice (index %d)" % (item, i))
        seen.add(item)

    # 3. The alignment itself, index by index.
    for i, app in enumerate(apps):
        if app.index != i:
            problems.append(
                "index %d: APP_REGISTRY has '%s' in that slot but its "
                "AppMetadata declares launcherIndex %d. The launcher paints "
                "the ARRAY order and stores per-profile visibility under the "
                "metadata index, so these two disagreeing means tiles and "
                "hidden-game settings refer to different games. Move the "
                "registry entry, do not just renumber the metadata."
                % (i, app.id, app.index))
        if not pair_ok(app.id, app.icon):
            problems.append(
                "index %d: app '%s' declares LauncherIcon::%s -- "
                "if that pairing is intended, add it to EXCEPTIONS in "
                "tools/check_catalog.py; otherwise the metadata has drifted and "
                "this tile launches the wrong game" % (i, app.id, app.icon))
        # 3b. Every game opens on a splash made of its metadata alone
        # (src/engine/SplashScreen.h): its icon, its title at font 4 (font 2
        # when that is too wide) and its subtitle at font 2 (font 1). One
        # missing, or too long for the 304px the canvas leaves, is a splash
        # with a hole in it or a line cut short.
        if not app.icon:
            problems.append("index %d: app '%s' has no launcher icon for its splash" % (i, app.id))
        if not app.title or len(app.title) > SPLASH_TITLE_MAX:
            problems.append(
                "index %d: app '%s' title %r must be 1..%d characters to fit its splash"
                % (i, app.id, app.title, SPLASH_TITLE_MAX))
        if not app.subtitle or len(app.subtitle) > SPLASH_SUBTITLE_MAX \
                or not app.subtitle.endswith("."):
            problems.append(
                "index %d: app '%s' subtitle %r must be a sentence ending in a full "
                "stop, 1..%d characters, to fit its splash"
                % (i, app.id, app.subtitle, SPLASH_SUBTITLE_MAX))
        if not app.default_visible:
            problems.append(
                "index %d: app '%s' is hidden by default; make that an explicit "
                "documented product decision before shipping" % (i, app.id))

    # 4. APP_REGISTRY count should match its declared total.
    total = re.search(r"APP_REGISTRY_COUNT\s*=\s*PLAYABLE_APP_COUNT\s*\+\s*SYSTEM_APP_COUNT",
                      registry_h)
    if total:
        system_count = re.search(r"SYSTEM_APP_COUNT\s*=\s*(\d+)", registry_h)
        expected_total = declared + int(system_count.group(1))
        actual_total = len(apps) + len(system_ids)
        if actual_total != expected_total:
            problems.append(
                "APP_REGISTRY declares %d total entries but AppRegistry.cpp has %d"
                % (expected_total, actual_total))

    # 5. Score metadata should either match the app id or be intentionally absent.
    known = {app.id for app in apps}
    for app in apps:
        if app.score is None:
            continue
        if app.score.game_id not in known:
            problems.append(
                "score metadata for '%s' records game id '%s', which is not a playable app id"
                % (app.id, app.score.game_id))

    # 6. Playable games should not receive the privileged GameHost surface.
    for app in apps:
        header = app.source_file[:-4] + ".h"
        try:
            header_text = read(header)
        except FileNotFoundError:
            problems.append("%s: metadata source has no matching header" % app.source_file)
            continue
        if ": public AppGame" not in header_text:
            problems.append(
                "%s: playable app '%s' must derive from AppGame, not Game, "
                "so it receives AppContext instead of the full GameHost"
                % (header, app.id))

    # 7. System apps are privileged by declaration. An empty capability set is
    # usually a forgotten permission review rather than an intentional state.
    for app in systems:
        if "APP_CAP_" not in app.capabilities or app.capabilities == "APP_CAP_NONE":
            problems.append(
                "system app '%s' has no explicit capability declaration" % app.id)

    # 7b. No two tiles have one icon: a player finds a tile by its shape. (A
    # game from a card is not in the registry. It has the Dice icon and the
    # card mark in the tile's corner, and is not judged here.)
    icons = system_icons(registry)
    entries = len(re.findall(r'\bsystemApp\(\s*"', registry))
    if len(icons) != entries or not {app.id for app in systems} <= {i for i, _ in icons}:
        problems.append("AppRegistry.cpp: read %d of %d system apps' icons" % (len(icons), entries))
    for app_id in NEVER_A_TILE:
        if 'strcmp(app.systemId, "%s") == 0) return true;' % app_id not in registry:
            problems.append(
                "'%s' is left out of the icon check as never a tile, and neverATile() "
                "in AppRegistry.cpp no longer says so" % app_id)
    tiles = [(app.id, app.icon) for app in apps] + [t for t in icons if t[0] not in NEVER_A_TILE]
    for icon, ids in sorted(shared_icons(tiles).items()):
        problems.append(
            "%s share LauncherIcon::%s: two tiles that look the same. Draw one of "
            "them an icon of its own in src/ui/LauncherIcons.cpp."
            % (" and ".join("'%s'" % i for i in ids), icon))

    # 8. Every game has one subject, or the first-time setup's sets of games
    # leave it out of the one it belongs in (GameSubjects::of() files a game
    # it does not know under Puzzles, so nothing is ever unreachable).
    filed = re.findall(r'\{"([a-z0-9]+)", Subject::\w+\}',
                       read("src", "engine", "GameSubjects.cpp"))
    for game_id in sorted(set(filed)):
        if filed.count(game_id) > 1:
            problems.append("GameSubjects.cpp: '%s' has more than one subject" % game_id)
        if game_id not in known:
            problems.append("GameSubjects.cpp: '%s' is not a playable game" % game_id)
    for app in apps:
        if app.id not in filed:
            problems.append("GameSubjects.cpp: '%s' has no subject" % app.id)

    # 9. What a game needs (GameNeeds.cpp) names a real game, once. A typo
    # there leaves the real game in on a console that cannot play it well.
    needs = re.findall(r'\{"([a-z0-9]+)", (?:0|PlayAbilities::)',
                       read("src", "engine", "GameNeeds.cpp"))
    for game_id in sorted(set(needs)):
        if needs.count(game_id) > 1:
            problems.append("GameNeeds.cpp: '%s' is listed more than once" % game_id)
        if game_id not in known:
            problems.append("GameNeeds.cpp: '%s' is not a playable game" % game_id)

    # 10. Every game states its own version, and docs/GAME-VERSIONS.md says
    # what each one changed (issue 191).
    check_versions(apps, problems)

    # 11. Every quiz feeds Mix Bag, or says why it does not (issue 288).
    check_quizzes(apps, problems)

    # 12. A first version says so in its blurb, and no other game does.
    for app in apps:
        if app.first_version != app.blurb.startswith("First version"):
            problems.append("%s: its listing says it is %sa first version and its blurb does not agree"
                            % (app.id, "" if app.first_version else "not "))


VERSIONS_DOC = ("docs", "GAME-VERSIONS.md")
# | <id> | <game> | <version> | <release> | <what changed> |
VERSION_ROW = re.compile(r"^\|\s*`?([a-z0-9]+)`?\s*\|[^|]*\|\s*(\d+)\s*\|[^|]*\|\s*([^|]*?)\s*\|\s*$")


def check_versions(apps, problems):
    """A game's version is a whole number from 1 in its listing, and the
    table in docs/GAME-VERSIONS.md has one row for each of its versions, 1 up
    to that number, saying what changed -- and none for a game that is not
    in the catalogue or a version it has not reached. The listing is what
    the opening card and About show; the table is the only place the
    reasons are written, so the two cannot be allowed to drift."""
    for app in apps:
        if not 1 <= app.version <= 255:
            problems.append("%s: version %d -- a game's version is a whole number from 1 to 255"
                            % (app.id, app.version))
    path = os.path.join(ROOT, *VERSIONS_DOC)
    if not os.path.exists(path):
        problems.append("%s is missing: it says what each game's version changed"
                        % "/".join(VERSIONS_DOC))
        return
    rows = {}
    with open(path, encoding="utf-8") as fh:
        for n, line in enumerate(fh, 1):
            m = VERSION_ROW.match(line.rstrip("\n"))
            if not m:
                continue
            game_id, version, words = m.group(1), int(m.group(2)), m.group(3)
            if not words:
                problems.append("%s:%d: %s version %d says nothing about what changed"
                                % ("/".join(VERSIONS_DOC), n, game_id, version))
            if version in rows.setdefault(game_id, []):
                problems.append("%s:%d: %s version %d is in the table twice"
                                % ("/".join(VERSIONS_DOC), n, game_id, version))
            rows[game_id].append(version)
    known = {app.id: app.version for app in apps}
    for game_id in sorted(rows):
        if game_id not in known:
            problems.append("%s: '%s' is not a playable game" % ("/".join(VERSIONS_DOC), game_id))
    for game_id, version in sorted(known.items()):
        have = sorted(rows.get(game_id, []))
        if have != list(range(1, version + 1)):
            problems.append("%s: %s is version %d in its listing, and the table has %s for it "
                            "(one row for each version from 1)"
                            % ("/".join(VERSIONS_DOC), game_id, version,
                               ", ".join(map(str, have)) or "no row"))



LONG_TABLE = 60     # lines


def check_quizzes(apps, problems):
    """Mix Bag's rules: a quiz added later joins by itself, and is not left out."""
    known = {app.id for app in apps}
    # Every game either gives its questions in the shared form, so Mix
    # Bag asks them, or says why it does not (QuizProviders.cpp).
    providers = re.sub(r"#define.*(?:\\\n.*)*", "",
                       read("src", "engine", "QuizProviders.cpp"))
    given = re.findall(r'GUME_QUIZ\("([a-z0-9]+)"', providers)
    reasons = re.findall(r'GUME_NO_QUIZ\("([a-z0-9]+)",\s*"([^"]*)"\)', providers)
    answered = given + [game_id for game_id, _ in reasons]
    for game_id in sorted(set(answered)):
        if answered.count(game_id) > 1:
            problems.append("QuizProviders.cpp: '%s' is there more than once" % game_id)
        if game_id not in known:
            problems.append("QuizProviders.cpp: '%s' is not a playable game" % game_id)
    for game_id, why in reasons:
        if len(why.strip()) < 5:
            problems.append("QuizProviders.cpp: '%s' has no reason beside it" % game_id)
    for app in apps:
        if app.id not in answered:
            problems.append(
                "QuizProviders.cpp: '%s' has neither a quiz provider (GUME_QUIZ) "
                "nor a reason it has none (GUME_NO_QUIZ)" % app.id)

    # And Mix Bag knows none of them: a quiz named in its files is one a
    # new quiz would have to be added beside.
    games = os.path.join(ROOT, "src", "games")
    for name in sorted(os.listdir(games)):
        if not name.startswith("MixBag"):
            continue
        text = read("src", "games", name)
        for header in re.findall(r'#include "(?:games/)?(\w+(?:Course|Quiz|Data))\.h"', text):
            problems.append("%s includes %s.h: Mix Bag asks providers and names no quiz"
                            % (name, header))
        for game_id in sorted(known - {"mixbag"}):
            if '"%s"' % game_id in text:
                problems.append("%s names the game '%s': Mix Bag names no quiz" % (name, game_id))

    # A course a provider uses is compiled into the quiz and into
    # QuizProviders.cpp. A long table that is not inline is then in the image
    # twice: five of them cost the ESP32 boards 26 KB before anybody looked.
    askers = [name for name in os.listdir(games) if name.endswith("Quiz.h") or name == "ElementsQuestions.h"]
    courses = {header for name in askers
               for header in re.findall(r'#include "(?:games/)?(\w+Course\.h)"', read("src", "games", name))}
    for header in sorted(courses):
        for table in re.finditer(r"^(?:static )?constexpr [^=\n(]*?(\w+)\[\w*\] = \{\n(.*?)^\};",
                                 read("src", "games", header), re.M | re.S):
            if table.group(2).count("\n") > LONG_TABLE:
                problems.append("%s: %s[] is a long table and not `inline constexpr`, so an image "
                                "would carry it twice" % (header, table.group(1)))


def main():
    problems = []
    check(problems)
    if problems:
        print("Catalog or registry has drifted:\n")
        for problem in problems:
            print("  - %s" % problem)
        print("\n%d problem(s). Re-verify APP_REGISTRY[] and the per-game "
              "AppMetadata declarations before doing anything else."
              % len(problems))
        return 1
    print("Catalog check: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
