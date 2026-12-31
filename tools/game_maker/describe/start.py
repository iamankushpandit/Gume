# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A whole game to begin with, for any part, from the few words that are known.

    game(main, also, title=, player=, others=[{"name", "is"}], topic=, words=,
         numbers={"lives": 5}, tables=[6, 7], examples=["b", "d"], by=,
         steer="tap to jump")

What nobody has said yet is something that works: the game this gives passes
check.py as it is, can be played at once and is what every question of the talk
then changes. The names are UNDERSTAND's. No model is needed: what a thing
looks like comes from the picture library and what a quiz asks from the ready
sets.
"""

import copy
import re
import unicodedata

from . import check, edit, letters, parts, pictures, ready, strokes

SAYS = {   # subtitle, blurb, when no set says better
    "choose": ("Pick the right answer.", "Questions with answers to pick from."),
    "trace": ("Trace each letter.", "Letters to follow with a finger."),
    "move": ("Catch the good, dodge the bad.", "Move about, catch things and stay out of trouble."),
    "board": ("Find the way.", "A map to cross, one step at a time."),
    "cards": ("Find the pairs.", "Cards face down: turn two that belong together."),
    "story": ("You choose what happens.", "A story that goes the way you pick."),
    "beat": ("Tap to the beat.", "Listen to the beat and tap along."),
    "sort": ("Put things where they go.", "Every thing has a box it belongs in."),
}
SET = {"choose": "animals", "trace": "letters", "cards": "animals", "sort": "animals"}
SOUNDS = {"good": "correct", "bad": "wrong", "win": "victory", "lose": "game over"}


def _fit(text, room):
    """`text` in `room` letters, whole words where it can be."""
    text = letters.tidy(text)
    text = "".join(c for c in text if not letters.strange(c, "latin"))
    if len(text) <= room:
        return text.strip()
    cut = text[:room + 1].rsplit(" ", 1)[0] if " " in text[:room + 1] else text[:room]
    return cut[:room].strip()


def name_of(title):
    """The game's folder, from its title."""
    plain = unicodedata.normalize("NFD", title.lower().replace("œ", "oe").replace("æ", "ae"))
    plain = re.sub(r"[^a-z0-9]", "", plain).lstrip("0123456789")[:15]
    return plain if len(plain) > 1 else "mygame"


def _cast(player, others):
    """[(name, picture, is)]: the player, what was said, and something good. A
    thing the library has no picture for is a coloured shape with its name."""
    cast = [(_fit(player, 16) or "Player", pictures.find(player) or "circle" if player else "person", "player")]
    for one in others:
        fallback = {"good": "diamond", "bad": "triangle", "place": "square"}[one["is"]]
        name = _fit(one["name"], 16)
        if name and check.same(name) not in [check.same(c[0]) for c in cast]:
            cast.append((name, pictures.find(name) or fallback, one["is"]))
    have = {c[2] for c in cast}
    names = {check.same(c[0]) for c in cast}
    if "good" not in have and "place" not in have:
        cast.append(("Coin", "coin", "good") if "star" in names else ("Star", "star", "good"))
    # One picture for two things would make them the same thing: the later is a shape.
    used, out = set(), []
    for name, pic, what in cast:
        if pic in used:
            pic = next(p for p in ("diamond", "triangle", "square", "circle", "heart", "gem") if p not in used)
        used.add(pic)
        out.append((name[:1].upper() + name[1:], pic, what))
    return out


def _bad(cast):
    """What is in the way on a map or in a story, when nobody said."""
    return next((c for c in cast if c[2] == "bad"), ("Storm", "storm_cloud", "bad") if "rain_cloud" in [c[1] for c in cast] else
                ("Rain cloud", "rain_cloud", "bad"))


def _own_letters(examples, words):
    """Tracing of just the letters somebody named."""
    hand = (ready.find(words, "trace") or ready.SETS["letters"]).blocks["trace"]["hand"]
    found = [g for g in dict.fromkeys(letters.tidy(e) for e in examples) if strokes.glyph(hand, g)][:40]
    return {"hand": hand, "guide": "dots", "care": 2, "round": min(5, len(found)), "items": [{"glyph": g} for g in found]} if found else None


JUMPS = ("Tap to jump.", "Jump over what comes along the ground.")


def _jump(cast):
    """The player on the ground, what to jump over, and good things in the air.
    A place is not among them: on the road it could come after the first jump.
    It is the picture of the last screen, got to by jumping over enough."""
    if not any(c[2] == "bad" for c in cast):
        cast = cast[:1] + [("Puddle", "puddle", "bad") if "puddle" not in [c[1] for c in cast] else ("Rock", "rock", "bad")] + \
            cast[1:]
    how = {"good": ("across", "point", 1), "bad": ("along", "life", 2)}
    things = [{"name": cast[0][0], "picture": cast[0][1], "moves": "player", "touch": "nothing", "many": 1, "big": 2}]
    for name, pic, what in [c for c in cast[1:] if c[2] != "place"][:5]:
        moves, touch, many = how[what]
        things.append(dict({"name": name, "picture": pic, "moves": moves, "touch": touch, "many": many, "big": 2 if what == "bad" else 1},
                           **({"away": "point"} if what == "bad" else {})))
    return {"steer": parts.JUMP, "ground": "leaf", "things": things}


def _move(cast):
    how = {"good": ("falls", "point", 3), "bad": ("falls", "life", 2), "place": ("still", "win", 1)}
    things = [{"name": cast[0][0], "picture": cast[0][1], "moves": "player", "touch": "nothing", "many": 1, "big": 2}]
    for name, pic, what in cast[1:6]:
        moves, touch, many = how[what]
        things.append({"name": name, "picture": pic, "moves": moves, "touch": touch, "many": many, "big": 1})
    return {"steer": "follow finger", "things": things}


MAP = ["P.C..#..", ".#.#...C", "...#.#..", "C#...D#.", "...#..C.", ".#C.#..G"]


def _board(cast):
    good = next((c for c in cast if c[2] == "good"), ("Coin", "coin", "good"))
    bad = _bad(cast)
    place = next((c for c in cast if c[2] == "place"), ("Treasure", "chest", "place"))
    return {"rows": list(MAP), "legend": {c: {"name": who[0], "picture": who[1], "is": what} for c, who, what in (
        ("P", cast[0], "player"), ("G", place, "goal"), ("C", good, "point"), ("D", bad, "danger"))}}


def _story(cast):
    who, pic, _is = cast[0]
    place = next((c for c in cast if c[2] == "place"), ("Treasure", "chest", "place"))
    bad = _bad(cast)
    rows = [(1, "%s finds an old map. Two ways lead on." % who, pic, (("Over the hill", 2), ("Through the forest", 3))),
            (2, "It is windy up here. Far off, something shines.", "mountain", (("Go and look", 4), ("Wait for night", 5))),
            (3, "It is dark between the trees. Something moves!", "forest", (("Say hello", 5), ("Walk on", 4))),
            (4, "Here it is: %s! What a day." % place[0], place[1], ()),
            (5, "%s! It only wanted a friend. They walk home together." % bad[0], bad[1], ())]
    return {"scenes": [dict({"n": n, "text": text, "choices": [{"say": s, "to": to} for s, to in choices]}, picture=p)
                       for n, text, p, choices in rows]}


def _pages(game):
    """The screens a game with these parts and numbers needs, in order."""
    chosen, (_won, lost) = parts.of(game), parts.ends(game)
    cover = next((n for part in chosen for n in _seen(game[part])), None)

    def page(kind, words, button=None, picture=None):
        out = {"kind": kind, "words": words, "buttons": [button] if button else []}
        return dict(out, picture=picture) if picture else out
    top = {"choose": "{n} of {of}", "trace": "{n} of {of}", "sort": "{n} of {of}", "cards": "Find the pairs",
           "board": "Find the way", "story": None, "beat": "{score} of {goal}",
           "move": "{score} of {goal}" if game["numbers"]["goal"] else "Get there!"}
    again, on = {"label": "Again", "goes": "again"}, {"label": "Next", "goes": "play"}
    pages = [page("start", ["{title}"], {"label": "Start", "goes": "play"}, cover)]
    pages += [page("play", [top[p]] if top[p] else []) for p in chosen]
    if {"choose", "trace"} & set(chosen):
        pages.append(page("right", ["{it}", "Well done!"], on))
    if "choose" in chosen:
        pages.append(page("wrong", ["It was", "{it}"], on))
    if game["numbers"]["stages"] > 1:
        pages.append(page("between", ["Stage {stage} is done!"], on))
    pages.append(page("end", ["You did it!"], again, cover))
    if lost:
        pages.append(page("lost", ["Try again!"], again))
    while len(pages) > 8:                 # three parts and every screen: play goes straight on
        pages.remove(next(p for p in pages if p["kind"] in ("right", "wrong")))
    return pages


def _seen(block):
    return [name for path, name in check.strings(block) if path.rsplit("/", 1)[1] in ("picture", "a_picture", "b_picture")]


def game(main, also=(), title="", player="", others=(), topic="", words="", by="model", numbers=None, tables=(), examples=(), steer=None):
    """A game that passes. `words`: what the person said, for the ready sets;
    `by`: who wrote the title and the names. `numbers` are what somebody asked
    for: one this game cannot have is left as it was. `steer`: "tap to jump" for
    a player who jumps over things; any other is a change like the rest."""
    chosen = list(dict.fromkeys([main] + list(also)))[:3]
    cast = _cast(player, others)
    out, used = {}, None
    for part in chosen:
        if part in SET:
            mine = ready.find("%s %s" % (words, topic), part) or ready.SETS[SET[part]]
            own = ready.tables(tables) if part == "choose" and tables else _own_letters(examples, words) if part == "trace" and examples else None
            out[part] = copy.deepcopy(own or mine.blocks[part])
            for key in ("items", "pairs"):       # three parts share the room for pictures
                if len(chosen) > 1 and key in out[part] and part != "sort":
                    out[part][key] = out[part][key][:12]
            used = used or (mine if mine.name != SET[part] or part == main else None)
        elif part == "story" and ready.find("%s %s" % (words, topic), part):
            mine = ready.find("%s %s" % (words, topic), part)
            used = used or mine
            out[part] = copy.deepcopy(mine.blocks[part])
        else:
            out[part] = {"move": _jump if steer == parts.JUMP else _move, "board": _board, "story": _story}[part](cast) if part != "beat" else \
                {"pattern": "x...x...x.x.x...", "tempo": 90, "quicken": True}
    says = JUMPS if main == "move" and steer == parts.JUMP else SAYS[main]
    title = _fit(title, 23)
    title = title if len(title) > 1 else (used.title if used else says[0].rstrip("."))[:23]
    asked, numbers = numbers or {}, dict(parts.IDLE)
    uses = set().union(*(parts.USES[p] for p in chosen))
    if "move" in chosen or "beat" in chosen:
        numbers["speed"] = 2
        if "beat" in chosen or any(parts.gives(t, "point") for t in out["move"]["things"]):
            numbers["goal"] = 10 if len(chosen) > 1 else 20
    game_ = {"braino_game": 1, "id": name_of(title), "title": title, "subtitle": says[0], "blurb": says[1],
             "letters": "plain", "look": {"ground": "night", "ink": "white", "accent": "sun"},
             "parts": {"main": main, "also": chosen[1:]}, "pages": [], "numbers": numbers, "sounds": dict(SOUNDS),
             "pictures": {}, **out, "written_by": {}, "fits": {"how": "yes"}}
    if "lives" in uses and parts.takes_hearts(game_):
        numbers["lives"] = 3
    for part in ("choose", "sort"):       # with hearts, as many right as can be reached
        if part in chosen and numbers["goal"] > len(out[part]["items"]):
            numbers["goal"] = len(out[part]["items"])
    game_["pages"] = _pages(game_)
    there = next((c[1] for c in cast if c[2] == "place"), None)
    if there and main == "move" and steer == parts.JUMP:
        next(p for p in game_["pages"] if p["kind"] == "end")["picture"] = there
    game_["pictures"] = {n: {"library": n} for n in dict.fromkeys(_seen(game_))}
    game_["written_by"] = dict({"/" + k: "set" for k in ["subtitle", "blurb", "pages"] + chosen}, **{"/title": by if title else "set"})
    for part in {"move", "board", "story"} & set(chosen):
        game_["written_by"]["/" + part] = by
    if any(letters.strange(text, "plain") for _path, text in check.shown(game_)):
        game_["letters"] = "latin"
    for key, value in asked.items():
        try:
            game_ = edit.change(game_, [{"set": "/numbers/" + key, "to": value}], "person", settle=True).game
        except edit.Refused:
            pass
    return game_
