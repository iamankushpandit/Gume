# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which games each kind of console plays, worked out from the code.

Two things take a game away from a console, and both are read here, never
restated:

  * the image leaves its code out: an environment's `custom_games_out` in
    platformio.ini (tools/games_out.py), or the Linux build's
    BRAINO_GAMES_OUT, which no published image sets;
  * the console does not give what the game needs, so its tile is dimmed and
    it opens the Compatibility screen instead: src/engine/GameNeeds.cpp
    against src/hal/PlayAbilities.h, with each Linux console's answer from
    its profile's `plays` (host/consoles/), read by tools/game_maker/needs.py.

The site and the README say which games a console does not play; gen_site.py
fills its counts and lists from here, and check_docs.py holds the README to
the same answer. A sentence that says "every game, on every device" is the
failure this exists to stop.
"""

from __future__ import annotations

import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "game_maker"))

import envs  # noqa: E402
import repo_files  # noqa: E402
from app_registry_parser import playable_apps  # noqa: E402
import needs as play_needs  # noqa: E402  (tools/game_maker/needs.py)


def _read(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as handle:
        return handle.read()


def game_needs():
    """{game id: what it needs}, from GameNeeds.cpp's table. A game that is
    not listed needs nothing beyond pressing what is on the screen."""
    bits = play_needs.bits()
    text = _read("src", "engine", "GameNeeds.cpp")
    body = re.search(r"constexpr Entry ENTRIES\[\]\s*=\s*\{(.*?)\n\};", text, re.S)
    if not body:
        raise SystemExit("console_games: GameNeeds.cpp: ENTRIES was not found")
    plain = re.sub(r"/\*.*?\*/", "", body.group(1), flags=re.S)
    out = {}
    for game_id, expr in re.findall(r'\{"([a-z0-9]+)",\s*([^,}]+)', plain):
        out[game_id] = play_needs._value(" ".join(expr.split()), bits)
    return out


def esp32_gives():
    """What every ESP32 board gives: src/hal/PlayAbilitiesEsp32.cpp's answer."""
    text = _read("src", "hal", "PlayAbilitiesEsp32.cpp")
    found = re.search(r"provided\(\)\s*\{\s*return\s+([^;]+);", text)
    if not found:
        raise SystemExit("console_games: PlayAbilitiesEsp32.cpp: provided() was not read")
    return play_needs._value(found.group(1), play_needs.bits())


def esp32_left_out():
    """The game ids every published ESP32 image leaves out. Every product
    environment has to leave out the same ones: the site speaks of "the
    ESP32 boards" as one, and a board that differed would make that untrue."""
    ini = envs.read_ini()
    shared = {}
    for name, body in re.findall(r"^\[(\w+)\](.*?)(?=^\[|\Z)", ini, re.M | re.S):
        value = re.search(r"^custom_games_out\s*=\s*(.*)$", body, re.M)
        if value:
            shared[name] = value.group(1).strip()
    bodies = dict(envs.sections(ini))
    answers = {}
    for env in envs.of_kind(envs.PRODUCT, ini):
        value = re.search(r"^custom_games_out\s*=\s*(.*)$", bodies[env], re.M)
        raw = value.group(1).strip() if value else ""
        ref = re.fullmatch(r"\$\{(\w+)\.custom_games_out\}", raw)
        if ref:
            raw = shared.get(ref.group(1), "")
        answers[env] = tuple(i.strip() for i in re.split(r"[,\s]+", raw) if i.strip())
    kinds = set(answers.values())
    if len(kinds) != 1:
        raise SystemExit("console_games: the ESP32 product images leave out different games "
                         "(%s); the site and the README speak of them as one"
                         % "; ".join("%s: %s" % (e, ", ".join(v) or "none")
                                     for e, v in answers.items()))
    return list(kinds.pop())


# How a build file leaves games out of the PC build: -DBRAINO_GAMES_OUT=, which
# may name a CMake type and may be quoted, as a list with semicolons has to be
# in a shell or a makefile.
GAMES_OUT = re.compile(r"""-DBRAINO_GAMES_OUT(?::\w+)?=(?:
    (\\?["'])([\w,;\ ]*)\1 |
    ((?:[\w,]|\\?;)*)(?=$|[\s"')]))""", re.X)

# The workflows that make what people download. What an image leaves out is
# said in platformio.ini or under host/, where it is read here, never in them.
PUBLISHING = tuple(".github/workflows/%s.yml" % name
                   for name in ("release", "pages", "card-image", "pi-image"))


def games_out_in(text, where):
    """The game ids one build file leaves out. Comments aside, the name in any
    form but the one above stops this: the answer would be "none", and the
    site would go on saying that the console plays every game."""
    out = set()

    def take(match):
        out.update(re.findall(r"\w+", match.group(2) or match.group(3) or ""))
        return ""

    for number, line in enumerate(text.splitlines(), 1):
        if "BRAINO_GAMES_OUT" not in line or re.match(r"\s*(?:#|//)", line):
            continue
        if where in PUBLISHING or "BRAINO_GAMES_OUT" in GAMES_OUT.sub(take, line):
            raise SystemExit("console_games: %s:%d names BRAINO_GAMES_OUT in a way that is not read "
                             "here, so which games that image leaves out is not known; write "
                             "-DBRAINO_GAMES_OUT=<ids> in a build file under host/, or "
                             "custom_games_out in platformio.ini" % (where, number))
    return out


def linux_left_out():
    """What a published Linux image leaves out: what the build files under
    host/ give the PC build, which is nothing today. The images share one
    package (host/buildroot/package/braino/), so the answer is all of theirs."""
    out = set()
    for path in repo_files.tracked(ROOT):
        if path not in PUBLISHING and (not path.startswith("host/") or path.endswith(".md")
                                       or path == "host/CMakeLists.txt"):
            continue
        with open(os.path.join(ROOT, path), "rb") as handle:
            data = handle.read()
        if b"BRAINO_GAMES_OUT" in data:
            out |= games_out_in(data.decode("utf-8", "replace"), path)
    return sorted(out)


# The kinds of console the site and the README name, and where each one's
# answer comes from: a published image and what its controls give. Several
# profiles under one name must agree, or the name says something untrue of
# one of them.
KINDS = (
    {"key": "esp32", "name": "the ESP32 boards and the Attaky deck", "plural": True,
     "esp32": True},
    {"key": "rg40xxv", "name": "the RG40XX V", "profiles": ("anbernic-rg40xx-v.conf",)},
    {"key": "pi", "name": "the Raspberry Pi",
     "profiles": ("raspberrypi-zero-2-w.conf", "raspberrypi-zero-w.conf")},
    {"key": "touch", "name": "Android tablets and the PC build", "plural": True,
     "profiles": ()},
)


def kinds():
    """Every kind of console, with what it does not play:
    [{key, name, total, played, left_out: [title], dimmed: [title]}]."""
    apps = playable_apps()
    title = {a.id: a.title for a in apps}
    want = game_needs()
    bits = play_needs.bits()
    profiles = {os.path.basename(c["file"]): c["gives"] for c in play_needs.consoles()}
    out = []
    for kind in KINDS:
        if kind.get("esp32"):
            gives, left = esp32_gives(), esp32_left_out()
        else:
            answers = {profiles[p] for p in kind["profiles"]}
            if len(answers) > 1:
                raise SystemExit("console_games: %s give different things (%s); name them apart"
                                 % (" and ".join(kind["profiles"]), kind["name"]))
            gives = answers.pop() if answers else bits["ALL"]
            left = linux_left_out()
        unknown = [g for g in left if g not in title]
        if unknown:
            raise SystemExit("console_games: %s leave out %s, which is not a game"
                             % (kind["name"], ", ".join(unknown)))
        # In GameNeeds.cpp's order, which groups the games by what they need.
        dimmed = [g for g in want if g in title and g not in left
                  and (want[g] & gives) != want[g]]
        lacking = 0
        for g in dimmed:
            lacking |= want[g] & ~gives
        # The Compatibility screen's own words for what is missing, in its order.
        lacks = [n["label"][0].lower() + n["label"][1:]
                 for n in play_needs.all_needs() if n["bit"] & lacking]
        out.append({"key": kind["key"], "name": kind["name"],
                    "plural": kind.get("plural", False), "total": len(apps),
                    "played": len(apps) - len(left) - len(dimmed),
                    "left_out": [title[g] for g in left],
                    "dimmed": [title[g] for g in dimmed],
                    "lacks": lacks})
    return out


def by_key():
    return {k["key"]: k for k in kinds()}


def spoken(titles, last="and"):
    """'A', 'A and B', 'A, B and C'."""
    titles = list(titles)
    if len(titles) <= 1:
        return "".join(titles)
    return ", ".join(titles[:-1]) + " " + last + " " + titles[-1]


if __name__ == "__main__":
    for k in kinds():
        print("%-36s %2d of %d   left out: %s   dimmed: %s"
              % (k["name"], k["played"], k["total"], spoken(k["left_out"]) or "-",
                 spoken(k["dimmed"]) or "-"))
