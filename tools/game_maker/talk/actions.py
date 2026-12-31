# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What an answer does to the game. questions.json names the deed; this does it
to a copy and says what to fill the maker's remark with.

    do(game, deed, guess) -> Done(game, slots, label, ack)

`ack` is set when the remark in questions.json would not be true of what came
out. `label` names the kept version; it is made from the deed, never from what
was said.
"""

import copy
import re
from dataclasses import dataclass, field

from describe import edit as editing
from describe import parts

from . import first, match


@dataclass
class Done:
    slots: dict = field(default_factory=dict)
    label: str = ""
    ack: str = ""
    game: dict = None


def names(game):
    """The slots any line may use, from the description alone."""
    out, part = {"title": game["title"]}, game["parts"]["main"]
    if part == "move":
        for t in game["move"]["things"]:
            if t["moves"] == "player":
                out["player"] = t["name"].lower()
            elif first.scores(t) and "thing" not in out:
                out.update(thing(t["name"]))
                out["hits"] = "bursts" if match.one(t["name"].lower()) in ("bubble", "balloon", "water balloon") else "hits"
        if "throw" in game["move"]:
            out["tool"] = game["move"]["throw"]["name"].lower()
        if first.jumps(game):
            out.update({"bad": match.many(t["name"].lower()) for t in game["move"]["things"] if t["touch"] == "life"})
        if "thing" not in out:      # nothing to catch: what it stays away from
            out.update({"things": match.many(t["name"].lower()) for t in game["move"]["things"] if t["moves"] != "player"})
    elif part == "board":
        for t in game["board"]["legend"].values():
            if t["is"] == "player":
                out["player"] = t["name"].lower()
            elif t["is"] == "goal":
                out.update(thing(t["name"]))
    elif part == "story":
        out["player"] = _hero(game)
    elif part == "trace":
        out["count"] = len(game["trace"]["items"])
    return out


def _hero(game):
    m = re.match(r"An? (.+?) wakes", game["story"]["scenes"][0]["text"])
    return m.group(1) if m else "story"


def number(n):
    word = match.in_words(n)
    return {"n": n, "n_word": word, "N": first.up(word)}


def thing(name):
    many = match.many(name.lower())
    return {"thing": name.lower(), "things": many, "Things": first.up(many)}


def hearts(n):
    return "%d heart%s" % (n, "" if n == 1 else "s") if n else "no hearts"


def do(game, deed, guess=None):
    g = copy.deepcopy(game)
    done = globals()["_do_" + deed[0]](g, guess, *deed[1:])
    done.slots = {**names(g), **done.slots}
    done.game = g
    return done


def _do_set(g, guess, path, to):
    at = g
    steps = path.split("/")[1:]
    for s in steps[:-1]:
        at = at[s]
    at[steps[-1]] = to
    if steps[-1] == "steer":
        # Each way to steer meets what moves in its own way.
        for t in g["move"]["things"]:
            if t["moves"] != "player" and t["moves"] not in parts.MEETS[to]:
                t["moves"] = parts.comes(to, t["touch"])
                if t["moves"] == "falls" and guess and guess.way:
                    t["moves"] = guess.way
            if to != parts.JUMP and t.get("away") == "point":
                del t["away"]
        first.stands(g)
        first.steered(g)
    return Done(label={"steer": str(to), "guide": "guide: %s" % to, "tempo": "tempo %s" % to, "pattern": "a new beat",
                       "quicken": "faster and faster" if to else "always the same speed"}[steps[-1]])


# ---- tracing
def _letters(g, items):
    g["trace"]["items"] = items
    g["trace"]["round"] = min(g["trace"]["round"], len(items))
    kept = sorted({i["picture"] for i in items if "picture" in i})
    g["pictures"] = {k: g["pictures"].get(k, {"library": k}) for k in kept}


def _do_letters(g, guess, which):
    everything = first.trace_items("french letters")
    items = {"small": everything[:26], "accents": everything[26:], "both": everything}[which]
    _letters(g, items)
    return Done({"n": len(items)}, {"small": "small letters", "accents": "letters with accents", "both": "accents added"}[which])


def _do_hand(g, guess, hand):
    g["trace"]["hand"] = hand
    return Done(label="joined up" if hand == "cursive" else "each on its own")


def _do_words(g, guess, how):
    ready = {i["glyph"]: i for i in first.trace_items("french letters")}
    items = [dict(ready.get(i["glyph"], i)) for i in g["trace"]["items"]]
    for item in items:
        if how != "picture":
            item.pop("picture", None)
        if how == "none":
            item.pop("word", None)
    _letters(g, items)
    n = sum("picture" in i for i in items)
    return Done({"n": n}, {"picture": "words and pictures", "word": "words", "none": "letters only"}[how],
                "ack_words_pictures_all" if how == "picture" and n == len(items) else "")


def _do_round(g, guess, n):
    count = len(g["trace"]["items"])
    everything = n <= 0 or n >= count
    g["trace"]["round"] = count if everything else n
    return Done(number(g["trace"]["round"]), "%s in one go" % ("all" if everything else match.in_words(n)), "ack_round_all" if everything else "")


# ---- moving things
def _do_danger(g, guess, name):
    n = g["numbers"]
    first.danger(g, name, (guess.numbers.get("lives") if guess else 0) or n["lives"] or 3)
    if not name:
        if not n["goal"] and not n["seconds"]:
            n["seconds"] = 60
        return Done(label="nothing to fear", ack="" if first.counted(g) else "ack_plain")
    return Done({**thing(name), **number(n["lives"])}, "%s, %s" % (match.many(name), hearts(n["lives"])), "" if n["lives"] == 3 else "ack_danger_n")


def _do_away(g, guess, costs):
    first.away(g, costs)
    return Done(number(g["numbers"]["lives"]), "one that gets away takes a heart" if costs else "they may get away")


def _do_harder(g, guess, how):
    first.harder(g, how)
    return Done(label={"faster": "faster each stage", "more": "more each stage", "none": "always the same"}[how])


def _do_power(g, guess, name):
    first.power(g, name)
    return Done({"pick": match.one(name)} if name else {}, "%s for a power" % match.many(name) if name else "no power")


def _do_win(g, guess, how):
    n = g["numbers"]
    hurts = any("life" in (t["touch"], t.get("away")) for t in g["move"]["things"])
    if how == "clock":
        first.clock(g, n["seconds"] or 60)
        n["goal"] = 0
        done = Done(label="a clock of %d seconds" % n["seconds"], ack="ack_plain" if not first.counted(g) else "ack_win_clock_over" if first.jumped_over(g) else "")
    elif how == "never":
        n.update(goal=0, harder="faster", seconds=0 if hurts else n["seconds"] or 60)
        done = Done(label="faster and faster", ack="" if hurts else "ack_win_never_clock")
    else:
        n["goal"] = how
        done = Done(number(how), "win at %d" % how)
    if not n["goal"]:
        # Out of hearts or out of time is now simply the end of it.
        first.lost(g, None)
    first.count(g)
    return done


# ---- a board
def _do_walker(g, guess, name):
    first.beside(g, "walker", name)
    return Done(thing(name), "a %s walks about" % name)


def _do_holes(g, guess):
    first.beside(g, "danger", "hole")
    return Done(thing("hole"), "holes")


def _do_safe(g, guess):
    first.beside(g, "danger", "")
    return Done(label="no danger")


def _do_points(g, guess, name):
    first.beside(g, "point", name)
    return Done(thing(name) if name else {}, match.many(name) if name else "straight there")


def _do_map(g, guess, wide, high):
    first.redraw(g, wide, high)
    return Done(label="a map of %d by %d" % (wide, high))


# ---- what it is about
def _do_topic(g, guess, topic):
    part = g["parts"]["main"]
    if part == "cards":
        first.pairs_of(g, topic)
        return Done({"things": "the same picture twice" if topic == "same pictures" else topic}, topic)
    if part == "sort":
        first.bins_of(g, topic)
        return Done({"things": topic}, topic)
    first.ask(g, topic)
    first.call(g, "%s Quiz" % topic)
    return Done({"topic": topic}, "about %s" % topic)


def _do_pairs(g, guess, n):
    have = g["cards"]["pairs"]
    if n > len(have) and first.pairs_topic(g):
        first.pairs_of(g, first.pairs_topic(g), n)
    else:
        editing.taken_out(g, "/cards/pairs", range(max(3, n), len(have)))
        have[max(3, n):] = []
        first.drop_unused(g, list(g["pictures"]))
    n = len(g["cards"]["pairs"])
    return Done(number(n), "%d pairs" % n)


def _do_questions(g, guess, n):
    g["numbers"]["goal"] = n = min(n, len(g["choose"]["items"]))
    return Done(number(n), "%d questions" % n)


# ---- hearts and a clock
def _do_clock(g, guess, n):
    first.clock(g, n)
    return Done(number(n) if n else {}, "a clock of %d seconds" % n if n else "no clock", "" if n else "ack_clock_none")


def _do_lives(g, guess, n):
    first.lives(g, n)
    return Done(number(n), hearts(n))


# ---- a story
def _do_who(g, guess, name):
    pic, _ = first.picture(g, name, "player")
    first.call(g, "The %s's Day" % name.title())
    g["story"]["scenes"] = first.tale(name, pic)
    for page in g["pages"]:
        if "picture" in page:
            page["picture"] = pic
    first.drop_unused(g, list(g["pictures"]))
    return Done({"player": name}, "about a %s" % name)


def _do_ending(g, guess, how):
    g["story"]["scenes"] = first.tale(_hero(g), g["story"]["scenes"][0].get("picture", "robot"), how)
    return Done(label={"good": "always ends well", "both": "two endings", "surprise": "a surprise at the end"}[how])
