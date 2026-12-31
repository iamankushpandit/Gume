# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What makes a game a good one to play, beyond being a game at all: that it
does not win or end by itself, that there is time for it, that good and bad can
be told apart, and that it holds what it says it holds. check.py runs these."""

import re

from . import colours, parts, pictures, ready, strokes
from .check_parts import TOLD, Fault
from .words import place, up

SOON = 10              # seconds: a clock shorter than this is over before anybody has looked
CROWD = 12             # things that hurt, by how big they are, across a screen of 20
# The least seconds one of each takes somebody quick.
TAKES = {"choose": 2, "sort": 2, "trace": 2, "cards": 3, "move": 1, "beat": 0.5}


def faults(game):
    out = _time(game) + _told_apart(game) + _seen(game) + _fixed_numbers(game) + promised(game, _says(game))
    if "move" in parts.of(game):
        out += _by_itself(game)
    return out


def _by_itself(game):
    """Things that win for the player, or that nobody could get past."""
    out, things, n = [], game["move"]["things"], game["numbers"]
    danger = any(t["moves"] == "along" and t["touch"] == "life" for t in things)
    for i, t in enumerate(things):
        if t["moves"] == "chases" and t["touch"] in ("point", "win", "power"):
            out.append(Fault("/move/things/%d/moves" % i, "%s comes after the player, so it is caught without doing anything."
                             % t["name"], [{"set": "/move/things/%d/moves" % i, "to": parts.comes(game["move"]["steer"])}]))
        elif t["moves"] == "along" and (t["touch"] in ("point", "power") and not danger or
                                        t["touch"] == "win" and not (danger and t.get("rare"))):
            out.append(Fault("/move/things/%d/moves" % i, "%s comes along the ground to the player, so it is caught without doing anything."
                             % t["name"], [{"set": "/move/things/%d/moves" % i, "to": "across"}]))
    hurt = [(i, t) for i, t in enumerate(things) if t["touch"] == "life"]
    if sum(t["many"] * t.get("big", 1) for _i, t in hurt) > CROWD:
        out.append(Fault("/move/things", "There is so much that hurts that nobody could get past it.",
                         [{"set": "/move/things/%d/%s" % (i, k), "to": 1 if k == "big" else min(t["many"], 2)}
                          for i, t in hurt for k in ("many", "big") if k in t]))
    ends = any(t["touch"] == "win" for t in things)
    if ends and not n["goal"] and not n["seconds"] and not parts.takes_hearts(game) and \
            not any(t["touch"] == "wall" for t in things):
        out.append(Fault("/move/things", "Nothing stands in the player's way.", [], True))
    return out


def _time(game):
    n, chosen = game["numbers"], parts.of(game)
    if not n["seconds"] or "seconds" not in parts.uses(game):
        return []
    need = 0
    for part in chosen:
        if part in ("move", "beat"):
            many = n["goal"]
        elif part in ("choose", "sort"):
            many = n["goal"] or len(game[part]["items"])
        else:
            many = {"trace": lambda: game["trace"]["round"], "cards": lambda: len(game["cards"]["pairs"])}.get(part, int)()
        need += many * TAKES.get(part, 0)
    if n["seconds"] >= max(SOON, need):
        return []
    better = min(300, int(max(30, need * 2) + 9) // 10 * 10)
    return [Fault("/numbers/seconds", "%d seconds is too short to win this game." % n["seconds"],
                  [{"set": "/numbers/seconds", "to": better}])]


def _told_apart(game):
    """Two things that look the same and do not do the same."""
    out, seen = [], {}
    rows = []
    if "move" in game:
        rows += [("/move/things/%d" % i, t, "player" if t["moves"] == "player" else t["touch"]) for i, t in enumerate(game["move"]["things"])]
    if "board" in game:
        rows += [("/board/legend/" + c, t, t["is"]) for c, t in game["board"]["legend"].items()]
    for where, t, does in rows:
        key = where.split("/")[1], _drawn(game, t["picture"])
        name, did = seen.setdefault(key, (t["name"], does))
        if did != does:
            spare = next((p for p in ("triangle", "diamond", "square", "circle") if p not in game["pictures"]), None)
            out.append(Fault(where + "/picture", "%s and %s look the same, and do not do the same." % (up(name), t["name"]),
                             [{"set": where + "/picture", "to": spare}] if spare else []))
    return out


def _drawn(game, name):
    try:
        return tuple(pictures.grid(game, name))
    except KeyError:                   # not there: check.py says so
        return name


def _seen(game):
    out = []
    for name in game["pictures"]:
        grid = _drawn(game, name)
        used = {colours.NAMES[int(c, 16)] for row in grid for c in row if c != "."} if isinstance(grid, tuple) else ()
        if used and all(colours.contrast(c, game["look"]["ground"]) < TOLD for c in used):
            out.append(Fault("/pictures/" + name, "The picture %s cannot be seen on %s." % (name.replace("_", " "), game["look"]["ground"])))
    return out


def _fixed_numbers(game):
    """"You got 7 right!" says 7 to everybody."""
    out = []
    for i, page in enumerate(game["pages"]):
        for j, line in enumerate(page["words"] if page["kind"] != "start" else ()):
            found = re.search(r"\d+", line)
            if found and line not in (game["title"], "{title}"):
                path = "/pages/%d/words/%d" % (i, j)
                out.append(Fault(path, "%s says %s every time, however the game went." % (up(place(game, path)), found[0]), [], True))
    return out


def _says(game):
    said = " ".join(game[k] for k in ("title", "subtitle", "blurb"))
    return said if re.search(r"\b(alphabet|a to z|a-z)\b", said, re.I) else ""


def promised(game, said):
    """Letters somebody asked for that are not there. The talk calls this with
    what was said; the checker with what the game says of itself."""
    if "trace" not in game or not said:
        return []
    wanted = ready.find(said, "trace")
    said_all = re.search(r"\b(a to z|a-z)\b", said, re.I)
    wanted = wanted or (ready.SETS["letters"] if said_all else None)
    if not wanted:
        return []
    block, have = game["trace"], {i["glyph"].casefold() for i in game["trace"]["items"]}
    source = wanted.blocks["trace"]
    if source["hand"] != block["hand"] and wanted.name in ("letters", "capital letters") and block["hand"] != "hindi":
        source = dict(source, hand=block["hand"])
    missing = [i for i in source["items"] if i["glyph"].casefold() not in have and strokes.glyph(source["hand"], i["glyph"])]
    if not missing or source["hand"] != block["hand"]:
        return []
    names = " ".join(i["glyph"] for i in missing[:6]) + (" and %d more" % (len(missing) - 6) if len(missing) > 6 else "")
    room = 40 - len(block["items"])
    return [Fault("/trace/items", "These letters are missing: %s." % names,
                  [{"add": "/trace/items", "item": i} for i in missing] if len(missing) <= room else [])]
