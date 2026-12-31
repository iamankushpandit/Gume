# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What must be true of each part of a game besides its shape: one function a
part, named as the schema names it, each giving Faults. check.py calls them."""

import functools
import re
import unicodedata
from collections import namedtuple

from . import colours, letters, parts, ready, strokes
from .words import up

# path: where; why: a sentence; fix: edits that settle it, or []; warn: said, not refused.
Fault = namedtuple("Fault", "path why fix warn", defaults=([], False))

MOST_ON_SCREEN = 24    # what the engine moves at once
TOLD = 1.5             # contrast below which a colour is lost on its ground
SUM = re.compile(r"(\d{1,4}) ?([-+x*/]) ?(\d{1,4})(?: ?=)? ?\??")


def same(text):
    """Two answers a player would take for one come out alike."""
    text = letters.tidy(text).casefold().strip(".!?\u00a1\u00bf")
    return str(int(text)) if re.fullmatch(r"[0-9]+", text) else text


def _twice(items, path, key, name):
    """A fault for each item that is what an earlier one was."""
    seen, out = set(), []
    for i, item in enumerate(items):
        k = key(item)
        if k in seen:
            out.append(Fault("%s/%d" % (path, i), "%s is there twice." % name(item), [{"remove": "%s/%d" % (path, i)}]))
        seen.add(k)
    return out


def _plain(text):
    text = unicodedata.normalize("NFD", same(text))
    return re.sub(r"[^a-z]", "", "".join(c for c in text if not unicodedata.combining(c)))


@functools.lru_cache(None)
def _capitals():
    return {_plain(country): town for country, town in ready.capitals()}


def capital(ask):
    """The capital somebody asks for, as Braino's own Flags has it, or None."""
    m = re.fullmatch(r"(?:what is |what's |which city is |name )?the capital(?: city)? of (?:the )?(.+)", same(ask).rstrip(" :="))
    return _capitals().get(_plain(m[1])) if m else None


def answer_to(ask):
    """What a sum comes to, as it would be written, or None for any other
    question: the one kind whose answer can be checked here."""
    m = SUM.fullmatch(letters.tidy(ask))
    if not m:
        return None
    a, sign, b = int(m[1]), m[2], int(m[3])
    if sign == "/":
        return str(a // b) if b and a % b == 0 else None
    return str({"+": a + b, "-": a - b, "x": a * b, "*": a * b}[sign])


def choose(game, block):
    out, items = [], block["items"]
    for i, it in enumerate(items):
        where, ask, right = "/choose/items/%d" % i, it["ask"], same(it["answer"])
        if same(ask) == right:
            out.append(Fault(where, '"%s" gives its own answer away: the question and the answer are the same words.' % ask,
                             [{"remove": where}]))
        said = [same(w) for w in it["wrong"]]
        for j, w in enumerate(said):
            here = "%s/wrong/%d" % (where, j)
            if w == right:
                out.append(Fault(here, 'In "%s", %s is both the right answer and a wrong one.' % (ask, it["wrong"][j]),
                                 [{"remove": here if len(said) > 1 else where}]))
            elif w in said[:j]:
                out.append(Fault(here, 'In "%s", %s is there twice.' % (ask, it["wrong"][j]), [{"remove": here}]))
        true = answer_to(ask)
        if true is not None and true != right:
            out.append(Fault(where + "/answer", "%s is %s, not %s." % (ask.rstrip(" =?"), true, it["answer"]),
                             [{"remove": where}] if true in said else [{"set": where + "/answer", "to": true}]))
        town = capital(ask)
        if town and _plain(town) != _plain(it["answer"]):
            out.append(Fault(where + "/answer", '"%s": Braino has %s, not %s.' % (ask, town, it["answer"]),
                             [{"remove": where}] if _plain(town) in [_plain(w) for w in it["wrong"]] else
                             [{"set": where + "/answer", "to": town}]))
        if "count" in it and "picture" not in it:
            out.append(Fault(where + "/count", 'In "%s" there is no picture to count.' % ask,
                             [{"remove": where + "/count"}]))
        elif "count" in it and right.isdigit() and int(right) != it["count"]:
            out.append(Fault(where + "/count", 'In "%s" %d are shown, and the answer says %s.'
                             % (ask, it["count"], it["answer"]),
                             [{"set": where + "/count", "to": int(right)}] if 1 <= int(right) <= 12 else []))
    return out + _twice(items, "/choose/items", lambda it: (same(it["ask"]), it.get("picture"), it.get("count")),
                        lambda it: 'The question "%s"' % it["ask"])


def trace(game, block):
    out, hand, items = [], block["hand"], block["items"]
    kind = {"cursive": "joined writing", "print": "print letter", "hindi": "Hindi letter", "shapes": "shape to trace"}[hand]
    for i, it in enumerate(items):
        where, letter = "/trace/items/%d" % i, it["glyph"]
        if not strokes.glyph(hand, letter):
            out.append(Fault(where + "/glyph", "Braino has no %s for %s." % (kind, letter), [{"remove": where}]))
        elif hand in ("cursive", "print") and letter.isalpha() and letter.casefold() not in it.get("word", letter).casefold():
            out.append(Fault(where + "/word", "There is no %s in %s." % (letter, it["word"]), [{"remove": where + "/word"}]))
    if block["round"] > len(items):
        out.append(Fault("/trace/round", "%d letters in one go, and there are only %d." % (block["round"], len(items)),
                         [{"set": "/trace/round", "to": len(items)}]))
    return out + _twice(items, "/trace/items", lambda it: (it["glyph"], it.get("word")), lambda it: it["glyph"])


def move(game, block):
    out, things, steer = [], block["things"], block["steer"]
    players = [i for i, t in enumerate(things) if t["moves"] == "player"]
    if len(players) != 1:
        out.append(Fault("/move/things", "One thing is the player, and here %s."
                         % ("%d are" % len(players) if players else "none is")))
    for i, t in enumerate(things):
        where = "/move/things/%d" % i
        if i in players:
            if t["touch"] != "nothing":
                out.append(Fault(where + "/touch", "%s is the player: what touching does is said of the other things."
                                 % t["name"], [{"set": where + "/touch", "to": "nothing"}]))
            if t["many"] != 1:
                out.append(Fault(where + "/many", "%s is the player, so there is one." % t["name"],
                                 [{"set": where + "/many", "to": 1}]))
        elif steer == parts.JUMP or t["moves"] == "along":
            out += _jumped(steer, t, where)
        elif {t["touch"], t.get("hit", "nothing"), t.get("away", "nothing")} == {"nothing"}:
            out.append(Fault(where + "/touch", "Nothing happens when the player touches %s." % t["name"]))
        elif t["touch"] != "nothing" and t["moves"] not in parts.MEETS[steer]:
            out.append(Fault(where + "/moves", "%s %s, and a player who %s would never meet it."
                             % (t["name"], parts.MOVES[t["moves"]], parts.STEERS[steer]),
                             [{"set": where + "/moves", "to": parts.comes(steer)}]))
    out += _ground(game, block) + _thrown(block, players)
    others = [t for i, t in enumerate(things) if i not in players]
    if game["numbers"]["goal"] and not any(parts.gives(t, "point") for t in others) and len(parts.of(game)) == 1:
        out.append(Fault("/numbers/goal", "%d are needed to win, and nothing in the game counts." % game["numbers"]["goal"],
                         [{"set": "/numbers/goal", "to": 0}]))
    if others and all(t["touch"] == "wall" and "hit" not in t for t in others):
        out.append(Fault("/move/things", "There is nothing to catch, to reach or to stay away from."))
    many = sum(t["many"] for t in things)
    if many > MOST_ON_SCREEN:
        out.append(Fault("/move/things", "There are %d things at once, and there is room for %d." % (many, MOST_ON_SCREEN)))
    return out + _twice(things, "/move/things", lambda t: same(t["name"]), lambda t: t["name"])


def _ground(game, block):
    """The ground a player jumps from: there, and seen."""
    jumps, ground = block["steer"] == parts.JUMP, block.get("ground")
    behind = game["look"]["ground"]
    if ground and not jumps:
        return [Fault("/move/ground", "There is ground only for a player who jumps from it.", [{"remove": "/move/ground"}])]
    if not jumps or ground and colours.contrast(ground, behind) >= TOLD:
        return []
    fix = [{"set": "/move/ground", "to": next(c for c in ("leaf", "sand", "night") if colours.contrast(c, behind) >= TOLD)}]
    return [Fault("/move/ground", "%s cannot be told from the %s behind it." % (up(ground), behind) if ground else
                  "A player who jumps needs ground to stand on, and no colour is said for it.", fix)]


def _jumped(steer, t, where):
    """One thing of a game where the player jumps."""
    name, moves, touch, away = t["name"], t["moves"], t["touch"], t.get("away", "nothing")
    if steer != parts.JUMP:
        return [Fault(where + "/moves", "%s comes along the ground, and there is ground only for a player who jumps." % name,
                      [{"set": where + "/moves", "to": parts.comes(steer)}])]
    if moves not in parts.MEETS[steer]:
        return [Fault(where + "/moves", "%s %s, and a player who jumps meets only what comes along the ground or across the air."
                      % (name, parts.MOVES[moves]), [{"set": where + "/moves", "to": parts.comes(steer, touch)}])]
    if touch == "wall":
        return [Fault(where + "/touch", "%s is a wall, and a player who jumps cannot walk round it." % name,
                      [{"set": where + "/moves", "to": "along"}, {"set": where + "/touch", "to": "life"}])]
    if moves == "across" and touch == "life":
        return [Fault(where + "/moves", "%s takes a heart in the air, where a player who has jumped cannot turn away." % name,
                      [{"set": where + "/moves", "to": "along"}])]
    if away == "life":
        return [Fault(where + "/away", "%s takes a heart when it gets by, and with one jump at a time nobody stops them all." % name,
                      [{"remove": where + "/away"}])]
    if away == "point" and touch in ("point", "nothing"):
        return [Fault(where + "/away", "%s gives a point whatever the player does." % name,
                      [{"remove": where + "/away"}] if touch == "point" else [{"set": where + "/touch", "to": "life"}])]
    if touch == "nothing":
        return [Fault(where + "/touch", "Nothing happens when the player touches %s." % name)]
    return []


def _thrown(block, players):
    """What is thrown, what it hits, what must not get away, and the power."""
    out, things, thrown, power = [], block["things"], block.get("throw"), block.get("power")
    for i, t in enumerate(things):
        where = "/move/things/%d" % i
        for key in ("hit", "away", "rare"):
            if i in players and t.get(key, "nothing") not in ("nothing", False):
                out.append(Fault(where + "/" + key, "%s is the player: this is said of the other things." % t["name"],
                                 [{"remove": where + "/" + key}]))
        if i in players:
            continue
        if t.get("hit", "nothing") != "nothing" and not thrown:
            out.append(Fault(where + "/hit", "%s is to be hit, and the player throws nothing." % t["name"],
                             [{"remove": where + "/hit"}] if t["touch"] != "nothing" else []))
        if t.get("away") == "point" and t["moves"] != "along":
            out.append(Fault(where + "/away", "%s gives a point when it has been jumped over, and it does not come along the ground."
                             % t["name"], [{"remove": where + "/away"}]))
        if t.get("away") == "life" and block["steer"] != parts.JUMP:
            if t["moves"] not in ("falls", "rises", "across"):
                out.append(Fault(where + "/away", "%s %s, so it never gets away." % (t["name"], parts.MOVES[t["moves"]]),
                                 [{"remove": where + "/away"}]))
            elif not any(parts.gives(t, w) for w in ("point", "power")) and t["touch"] != "win":
                out.append(Fault(where + "/away", "%s takes a heart when it gets away, and the player has no way to stop it."
                                 % t["name"], [{"set": where + "/touch", "to": "point"}]))
        if t.get("rare") and t["many"] != 1:
            out.append(Fault(where + "/many", "%s comes now and then, so one at a time." % t["name"],
                             [{"set": where + "/many", "to": 1}]))
    if thrown and block["steer"] in ("tap to rise", parts.JUMP):
        out.append(Fault("/move/throw", "A player who %s has no tap left to throw with." % parts.STEERS[block["steer"]],
                         [{"set": "/move/steer", "to": "side to side"}] if block["steer"] == "tap to rise" else [{"remove": "/move/throw"}]))
    if thrown and thrown["way"] == "right" and block["steer"] == "side to side":
        out.append(Fault("/move/throw/way", "A player who goes from side to side throws up or down.",
                         [{"set": "/move/throw/way", "to": "down" if "rises" in [t["moves"] for t in things] else "up"}]))
    if thrown and all(t.get("hit", "nothing") == "nothing" for t in things):
        out.append(Fault("/move/throw", "%s hits nothing in this game." % thrown["name"], [{"remove": "/move/throw"}]))
    gives = [i for i, t in enumerate(things) if i not in players and parts.gives(t, "power")]
    if power and not gives:
        out.append(Fault("/move/power", "Nothing in the game gives the power.", [{"remove": "/move/power"}]))
    if gives and not power:
        out.append(Fault("/move/things/%d" % gives[0], "%s gives a power, and the game does not say which."
                         % things[gives[0]]["name"], [{"set": "/move/power", "to": {"does": "slow", "seconds": 8}}]))
    if power and gives:
        dead = {"throw more": not thrown and "nothing is thrown" or thrown and thrown["many"] == 3 and
                "three are thrown already",
                "safe": not any("life" in (t["touch"], t.get("away")) for t in things) and "nothing takes a heart",
                "slow": all(t["moves"] in ("still", "player") for t in things) and "nothing moves"}[power["does"]]
        if dead:
            out.append(Fault("/move/power/does", "The power would do nothing: %s." % dead,
                             [{"set": "/move/power/does", "to": "slow"}] if power["does"] != "slow" else []))
    return out


def board(game, block):
    out, rows, legend, found = [], block["rows"], block["legend"], {}
    if len({len(r) for r in rows}) > 1:
        return [Fault("/board/rows", "The rows of the map are not all of one length.")]
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c not in ".#":
                found.setdefault(c, []).append((x, y))
    for c in found:
        if c not in legend:
            out.append(Fault("/board/rows", "The map has a %s, and nothing says what it is." % c))
    for c, what in legend.items():
        if c not in found:
            out.append(Fault("/board/legend/" + c, "%s is nowhere on the map." % what["name"],
                             [{"remove": "/board/legend/" + c}]))
    spots = {kind: [p for c, w in legend.items() if w["is"] == kind for p in found.get(c, ())]
             for kind in ("player", "goal", "point", "danger", "walker")}
    for kind, say in (("player", "player"), ("goal", "goal to reach")):
        if len(spots[kind]) != 1:
            out.append(Fault("/board/rows", "The map needs one %s, and has %d." % (say, len(spots[kind]))))
    if out:
        return out
    goal, shut = spots["goal"][0], set(spots["danger"])
    seen, todo = set(spots["player"]), list(spots["player"])
    while todo:
        x, y = todo.pop()
        for p in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= p[0] < len(rows[0]) and 0 <= p[1] < len(rows) and rows[p[1]][p[0]] != "#" and p not in shut | seen:
                seen.add(p)
                if p != goal:          # reaching it ends the game: no way leads on through it
                    todo.append(p)
    if goal not in seen:
        out.append(Fault("/board/rows", "There is no safe way to %s on this map." % legend[rows[goal[1]][goal[0]]]["name"]))
    for x, y in spots["point"]:
        if (x, y) not in seen:
            out.append(Fault("/board/rows", "%s in row %d of the map cannot be reached safely."
                             % (legend[rows[y][x]]["name"], y + 1)))
    if game["numbers"]["speed"] > 1 and not spots["walker"] and not {"move", "beat"} & set(parts.of(game)):
        out.append(Fault("/numbers/speed", "Nothing on this board moves by itself, so speed changes nothing.",
                         [{"set": "/numbers/speed", "to": 1}]))
    return out


def cards(game, block):
    out, seen = [], set()
    for i, pair in enumerate(block["pairs"]):
        faces = {(same(pair[s]), pair.get(s + "_picture")) for s in "ab"}
        if faces & seen:
            twice = min(faces & seen, key=str)[0]
            out.append(Fault("/cards/pairs/%d" % i, "%s is in two pairs, so nobody could tell which it belongs to."
                             % next(pair[s] for s in "ab" if same(pair[s]) == twice), [{"remove": "/cards/pairs/%d" % i}]))
        seen |= faces
    return out


def _spread(start, steps):
    got, todo = set(start), list(start)
    while todo:
        for m in steps(todo.pop()):
            if m not in got:
                got.add(m)
                todo.append(m)
    return got


def story(game, block):
    out, scenes = [], block["scenes"]
    leads = {s["n"]: [c["to"] for c in s["choices"]] for s in scenes}
    if len(leads) < len(scenes):
        return [Fault("/story/scenes", "Two scenes have the same number.")]
    if 1 not in leads:
        return [Fault("/story/scenes", "The story begins at scene 1, and there is none.")]
    if not leads[1]:
        return [Fault("/story/scenes", "The story has nothing to choose, so it is over at once.")]
    for i, s in enumerate(scenes):
        where, said = "/story/scenes/%d/choices" % i, s["choices"]
        for j, c in enumerate(said):
            if c["to"] not in leads:
                out.append(Fault("%s/%d/to" % (where, j), '"%s" leads to scene %d, and there is none.' % (c["say"], c["to"])))
        if len(said) == 2 and same(said[0]["say"]) == same(said[1]["say"]):
            out.append(Fault(where, "Both choices of scene %d say the same." % s["n"], [{"remove": where + "/1"}]))
        elif len(said) == 2 and said[0]["to"] == said[1]["to"]:
            out.append(Fault(where, "Both choices of scene %d lead to the same place." % s["n"], [], True))
    if [f for f in out if not f.warn]:
        return out
    seen = _spread([1], lambda k: leads[k])
    over = _spread([k for k, v in leads.items() if not v], lambda k: [m for m, v in leads.items() if k in v])
    for i, s in enumerate(scenes):
        if s["n"] not in seen:
            out.append(Fault("/story/scenes/%d" % i, "Nothing leads to scene %d." % s["n"],
                             [{"remove": "/story/scenes/%d" % i}]))
        elif s["n"] not in over:
            out.append(Fault("/story/scenes/%d" % i, "From scene %d the story never comes to an end." % s["n"]))
    return out


def beat(game, block):
    if block["pattern"].count("x") < 2 or "." not in block["pattern"]:
        return [Fault("/beat/pattern", "A beat needs two taps at the least, and a rest.")]
    return []


def sort(game, block):
    out, bins, items = [], block["bins"], block["items"]
    for i, it in enumerate(items):
        if it["bin"] >= len(bins):
            out.append(Fault("/sort/items/%d/bin" % i, "%s goes into box %d, and there are %d."
                             % (it["thing"], it["bin"] + 1, len(bins)), [{"remove": "/sort/items/%d" % i}]))
    for i, b in enumerate(bins):
        if i not in {it["bin"] for it in items}:
            out.append(Fault("/sort/bins/%d" % i, "Nothing goes into %s." % b["name"]))
    return (out + _twice(bins, "/sort/bins", lambda b: same(b["name"]), lambda b: b["name"]) +
            _twice(items, "/sort/items", lambda t: same(t["thing"]), lambda t: t["thing"]))
