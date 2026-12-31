# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Changes in known words, done by code at once: "faster", "call it Ember",
"take out w", "undo". Anything else is None: it was not understood.

    match(text, game) -> Quick(what, game, key, slots, label), or None

what: change, undo, redo, show (the whole game), make, card (both of these
are for the adult to press, so the talk only says so), or no (understood, and
this game cannot do it: key says why).
"""

import copy
import re
from dataclasses import dataclass, field

from describe import edit as editing

from . import actions, first, match as words
from .table import Refused, change

COLOURS = {"black": "ink", "dark": "night", "night": "night", "white": "white", "yellow": "sun", "orange": "orange", "red": "red",
           "pink": "pink", "purple": "violet", "violet": "violet", "blue": "blue", "light blue": "sky", "sky": "sky", "green": "green",
           "light green": "green", "dark green": "leaf", "brown": "sand", "sand": "sand", "grey": "grey", "gray": "grey", "teal": "teal", "turquoise": "teal"}
_LIGHT = {"white", "sun", "sky", "green", "sand", "pink", "orange"}
_COLOUR = "|".join(sorted(COLOURS, key=len, reverse=True))
_FILL = re.compile(r"^(?:(?:um+|uh+|no|yes|ok|okay|and|now|but|please|can you|could you|can we|could we|i want you to|let's|i want|"
                   r"hey|hmm|oh|just|maybe|actually) )+")


@dataclass
class Quick:
    what: str
    game: dict = None
    key: str = ""
    slots: dict = field(default_factory=dict)
    label: str = ""


def _is(pattern, text):
    return re.search(r"(?<!\w)(?:%s)(?!\w)" % pattern, text)


def match(text, game):
    text = re.sub(r"\s+", " ", re.sub(r"[,.:]", " ", words.plain(text))).strip()
    text = words.counted(text)
    bare = _FILL.sub("", text + " ").strip()
    bare = re.sub(r" please$", "", bare)
    if _is(r"undo|take (?:it|that) back|put (?:it|that) back|back to how it was|like it was(?: before)?|how it was", text):
        return Quick("undo")
    if _is(r"redo|bring it back|do it again", text) and len(bare.split()) <= 4:
        return Quick("redo")
    if re.fullmatch(r"(?:show (?:me|us)(?: (?:it|the (?:whole )?game|everything|all of it))?|let me see(?: it)?|that's (?:it|all|enough)|"
                    r"(?:no more|stop the) questions|(?:i am|i'm) done|(?:it is|it's) (?:done|finished))", bare):
        return Quick("show")
    if re.fullmatch(r"(?:make|build|finish) (?:it|the game|my game)(?: now)?|(?:it is|it's) ready|ready", bare):
        return Quick("make")
    if _is(r"(?:put|write|save) it on (?:a|the|my) (?:sd )?card|(?:write|make) the card", text):
        return Quick("card")
    for look in (_title, _speed, _hearts, _clock, _goal, _swap, _out, _in, _more, _colour):
        got = look(text, bare, game)
        if got:
            return got
    return None


def _changed(g, key, slots, label):
    return Quick("change", g, key, {**actions.names(g), **slots}, label)


def _title(text, bare, game):
    m = re.search(r"\b(?:call (?:it|the game|my game|this(?: game)?)|name (?:it|the game)|change the (?:name|title) to|"
                  r"the (?:name|title|game) (?:should be|is|should be called|is called)|it(?: is|'s| should be) called) (.+)", text)
    if not m or not 2 <= len(m.group(1)) <= 40:
        return None
    g = copy.deepcopy(game)
    first.call(g, re.sub(r"\b\w", lambda c: c.group().upper(), m.group(1)).replace("'S", "'s"))
    g["written_by"]["/title"] = "person"
    return _changed(g, "change_title", {}, "called %s" % g["title"])


def _speed(text, bare, game):
    up, down = _is(r"faster|quicker|speed (?:it )?up|too slow|(?:more|bit) speed", text), _is(r"slower|slow (?:it )?down|too fast|less speed", text)
    if not (up or down):
        return None
    if _is(r"when|if|every time|only|until", text):
        return None         # a rule, not a speed
    part = game["parts"]["main"]
    if part not in ("move", "beat", "board"):
        return Quick("no", key="change_only_faster_move")
    g = copy.deepcopy(game)
    n, step = g["numbers"], 2 if _is("much|lots?|way", text) else 1
    was = n["speed"]
    n["speed"] = now = min(5, was + step) if up else max(1, was - step)
    if now == was:
        return Quick("no", key="change_fastest" if up else "change_slowest")
    if part == "beat":
        g["beat"]["tempo"] = min(160, max(60, g["beat"]["tempo"] + 15 * (now - was)))
    return _changed(g, "change_faster" if up else "change_slower", {"n": now}, "speed %d to %d" % (was, now))


def _hearts(text, bare, game):
    m = _is(r"hearts?|lives|life", text)
    if not m or not (_is("more|another|extra|fewer|less|no", text) or words.number_in(text) is not None):
        return None
    if _is(r"when|if|costs?|loses?|takes?", text):
        return None
    was = game["numbers"]["lives"]
    if not was and game["parts"]["main"] in ("move", "board", "trace", "story"):
        return None         # nothing in it takes a heart
    n = words.number_in(text)
    if _is("fewer|less", text):
        n = was - (n or 1)
    elif _is("more|another|extra", text):
        n = was + (n or 1)
    elif _is("no", text):
        n = 0
    if n > 9:
        return Quick("no", key="change_most")
    if n < 1 and game["parts"]["main"] in ("move", "board") or n < 0:
        return Quick("no", key="change_least")
    if n == was:
        return Quick("no", key="already")
    g = copy.deepcopy(game)
    if g["parts"]["main"] in ("move", "board"):
        g["numbers"]["lives"] = n
    else:
        first.lives(g, n)
    return _changed(g, "change_heart_one" if n == 1 else "change_hearts", actions.number(n), "hearts %d to %d" % (was, n))


def _clock(text, bare, game):
    part = game["parts"]["main"]
    if part in ("trace", "story"):
        return None
    m = re.search(r"([\w-]+(?: [\w-]+)?) (second|minute)s?\b", text)
    n = words.number_in(m.group(1)) if m else None
    if n:
        n = max(10, min(300, n * (60 if m.group(2) == "minute" else 1)))
    elif _is(r"(?:no|without a|take (?:out|away) the|remove the) (?:clock|timer|time limit)", text):
        n = 0
    elif _is(r"(?:add|with|put in|give it|i want) an? (?:clock|timer)|(?:a )?(?:clock|timer)", bare) and len(bare.split()) <= 5:
        n = 60
    else:
        return None
    g = copy.deepcopy(game)
    if g["numbers"]["seconds"] == n:
        return Quick("no", key="already")
    first.clock(g, n)
    if not n and part == "move" and not g["numbers"]["goal"] and not g["numbers"]["lives"]:
        return Quick("no", key="refused")
    return _changed(g, "change_clock" if n else "change_no_clock", {"n": n}, "a clock of %d seconds" % n if n else "no clock")


def _goal(text, bare, game):
    part = game["parts"]["main"]
    n = words.number_in(text)
    if n is None or not _is(r"to win|wins?|win (?:at|after|with)|in one go|questions|pairs|points", text) or not n:
        return None
    if part == "trace":
        done = actions.do(game, ["round", n])
        return Quick("change", done.game, done.ack or "ack_round", done.slots, done.label)
    if part == "cards":
        done = actions.do(game, ["pairs", n])
        return Quick("change", done.game, "ack_cards_many", done.slots, done.label)
    if part in ("move", "beat", "choose", "sort"):
        most = len(game[part]["items"]) if part in ("choose", "sort") else 50
        g = copy.deepcopy(game)
        g["numbers"]["goal"] = n = min(n, most)
        if part == "move":
            if not first.counted(g):
                return None
            first.count(g)
        return _changed(g, "change_goal", actions.number(n), "win at %d" % n)
    return None


def _items(game):
    """(name said, list, index) of everything a word can point at."""
    part = game["parts"]["main"]
    block = game[part]
    if part == "trace":
        for i, item in enumerate(block["items"]):
            yield item["glyph"].lower(), block["items"], i
            if "word" in item:
                yield item["word"].lower(), block["items"], i
    elif part == "move":
        for i, t in enumerate(block["things"]):
            yield t["name"].lower(), block["things"], i
    elif part in ("choose", "sort"):
        for i, q in enumerate(block["items"]):
            yield q.get("thing", q.get("ask", "")).lower(), block["items"], i
    elif part == "cards":
        for i, p in enumerate(block["pairs"]):
            yield p["a"].lower(), block["pairs"], i
            yield p["b"].lower(), block["pairs"], i


def _find(game, said):
    said = re.sub(r"^(?:the |all |any |my |a |an |letter )+", "", said).strip()
    for name, where, i in _items(game):
        if said in (name, words.many(name)) or words.one(said) == name:
            return where, i
    return None


def _swap(text, bare, game):
    """"make the star a cheese", "koala should be kiwi"."""
    m = re.search(r"\b(?:make|change|turn|swap) (?:the |my )?([\w' ]+?) (?:into|to|for|be|with) (?:an? |the |some )?([\w' ]+)$", bare) or \
        re.search(r"\bmake (?:the |my )([\w']+(?: [\w']+)?) an? ([\w' ]+)$", bare) or \
        re.search(r"^(?:the |my )?([\w']+(?: [\w']+)?) (?:should be|is now|->) (?:an? )?([\w' ]+)$", bare)
    if not m or m.group(2) in COLOURS:
        return None
    was, now = m.group(1).strip(), m.group(2).strip()
    at = _find(game, was)
    if not at or len(now) > 16 or len(now.split()) > 3:
        return None
    g = copy.deepcopy(game)
    where, i = _find(g, was)
    item, part = where[i], g["parts"]["main"]
    if part == "trace":
        old = item.get("word", item["glyph"])
        item["word"] = now
        # Its picture was of the old word.
        found, real = first.picture(g, now)
        item.pop("picture", None)
        if real:
            item["picture"] = found
        first.drop_unused(g, list(g["pictures"]))
        pick = "%s: %s is %s now" % (item["glyph"], old, now)
        return _changed(g, "change_swap", {"pick": first.up(pick)}, "%s: %s" % (item["glyph"], now))
    if part == "move":
        name = words.one(now)
        role = {"point": "point", "life": "life"}.get(item["touch"], "player")
        old, item["name"] = item["name"], first.up(name)
        item["picture"], _ = first.picture(g, name, role)
        _say_again(g, old, name, item["picture"], role)
        first.drop_unused(g, list(g["pictures"]))
        if role == "player":
            return _changed(g, "change_player", {"player": name}, "a %s" % name)
        return _changed(g, "change_swap", {"pick": "%s is %s now" % (first.up(old), name)}, "%s for %s" % (name, old.lower()))
    return None


def _say_again(g, old, new, pic, role):
    """The game's own words, true of the new thing. A title somebody chose,
    or the model wrote, stays as it is."""
    ours = first.up(actions.names({**g, "title": ""}).get("player", ""))
    if role == "life":
        hearts = g["numbers"]["lives"]
        first.danger(g, new, hearts)
    first.count(g)
    for page in g["pages"]:
        if role == "player" and page["kind"] in ("start", "end") and "picture" in page:
            page["picture"] = pic
    if old in g["title"] and "/title" not in g["written_by"]:
        first.call(g, g["title"].replace(old, first.up(new)))
    return ours


def _out(text, bare, game):
    m = re.search(r"\b(?:take out|remove|delete|take away|get rid of|without|leave out|lose|drop) (?:the |all the |all |any )?(.+)$", bare) or \
        re.search(r"^(?:and |but |please )?no (?:more )?(.+)$", text)
    if not m:
        return None
    said = m.group(1).strip()
    at = _find(game, said)
    if not at:
        return None
    part = game["parts"]["main"]
    g = copy.deepcopy(game)
    where, i = _find(g, said)
    if part == "trace":
        if len(where) < 2:
            return Quick("no", key="change_least")
        glyph = where.pop(i)["glyph"]
        editing.taken_out(g, "/trace/items", [i])
        g["trace"]["round"] = min(g["trace"]["round"], len(where))
        first.drop_unused(g, list(g["pictures"]))
        return _changed(g, "change_out_letter", {"pick": first.up(glyph), "n": len(where)}, "%s out" % glyph)
    if part == "move":
        t = where[i]
        if t["moves"] == "player" or t["touch"] == "point":
            return Quick("no", key="refused")
        done = actions.do(game, ["danger", ""])
        return Quick("change", done.game, "change_out", {**done.slots, "pick": t["name"]}, "%s out" % words.many(t["name"].lower()))
    least = {"choose": 2, "sort": 4, "cards": 3}.get(part)
    if not least or len(where) <= least:
        return Quick("no", key="change_least")
    item = where.pop(i)
    editing.taken_out(g, "/%s/%s" % (part, "pairs" if part == "cards" else "items"), [i])
    if part in ("choose", "sort") and g["numbers"]["goal"] > len(where):
        g["numbers"]["goal"] = len(where)
    first.drop_unused(g, list(g["pictures"]))
    name = item.get("thing") or item.get("a") or "That one"
    return _changed(g, "change_out", {"pick": first.up(name)}, "%s out" % name.lower())


def _in(text, bare, game):
    m = re.search(r"\b(?:add|put in|with) (?:an? |the |some |more )?(.+)$", bare)
    part = game["parts"]["main"]
    if not m or part not in ("trace", "move"):
        return None
    said = re.sub(r"^letter ", "", m.group(1).strip())
    if part == "trace":
        known = {i["glyph"]: i for name in first.SETS for i in first.trace_items(name)}
        if said not in known or _find(game, said) or len(game["trace"]["items"]) >= 40:
            return None
        g = copy.deepcopy(game)
        g["trace"]["items"].append(known[said])
        if "picture" in known[said]:
            g["pictures"][known[said]["picture"]] = {"library": known[said]["picture"]}
        if ord(said[0]) > 127 and g["letters"] == "plain":
            g["letters"] = "latin"
        return _changed(g, "change_in", {"pick": first.up(said)}, "%s in" % said)
    # Something new that falls: whether it hurts is not said by its name, so
    # only what is plainly a danger is added here.
    m = re.match(r"(.+?) (?:that|which|who) (?:hurts?|you must (?:avoid|dodge)|kills?|costs? a heart|is dangerous)", said)
    name = words.thing_at(m.group(1)) if m else ""
    if name:
        done = actions.do(game, ["danger", name])
        return Quick("change", done.game, done.ack or "ack_danger", done.slots, done.label)
    return None


def _more(text, bare, game):
    m = re.search(r"\b(more|fewer|less|not so many|too many) (\w+(?: \w+)?)", text)
    if not m or game["parts"]["main"] != "move":
        return None
    at = _find(game, m.group(2)) or _find(game, m.group(2).split()[0])
    if not at or at[0][at[1]]["moves"] == "player":
        return None
    g = copy.deepcopy(game)
    where, i = _find(g, m.group(2)) or _find(g, m.group(2).split()[0])
    t, more = where[i], m.group(1) == "more"
    was, t["many"] = t["many"], min(6, t["many"] + 1) if more else max(1, t["many"] - 1)
    if t["many"] == was:
        return Quick("no", key="change_most" if more else "change_least")
    name = words.many(t["name"].lower())
    return _changed(g, "change_more" if more else "change_fewer", {"things": name}, "%s %s" % ("more" if more else "fewer", name))


def _colour(text, bare, game):
    m = re.search(r"\b(?:make|turn|paint|change|set|colou?r) (?:it|the (?:game|screen|background|colou?r|sky|ground)|everything)(?: to| all)? (%s)\b" % _COLOUR, text) \
        or re.fullmatch(r"(%s) (?:background|screen)|an? (%s) (?:background|screen)" % (_COLOUR, _COLOUR), bare)
    if not m:
        return None
    ground = COLOURS[next(x for x in m.groups() if x)]
    ground = {"blue": "indigo"}.get(ground, ground)     # words can be read on this one
    if game["look"]["ground"] == ground:
        return Quick("no", key="already")
    inks = ("ink", "white") if ground in _LIGHT else ("white", "ink")
    for ink, accent in [(i, a) for i in inks for a in ("sun", "indigo", "white", "ink", "red", "night")]:
        g = copy.deepcopy(game)
        g["look"] = {"ground": ground, "ink": ink, "accent": accent}
        first.stands(g)
        try:
            change(g, [])
        except Refused:
            continue        # it could not be read
        return _changed(g, "change_colour", {}, "a new colour")
    return Quick("no", key="refused")
