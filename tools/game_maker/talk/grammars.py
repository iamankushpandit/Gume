# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The only shapes the model may write in, and what it is told.

Each is a JSON schema that llama-server turns into a grammar, so a word
outside it cannot be written. The order of the properties is the order they are
written in: what unblocks the page comes first. None of them has a place for a
sentence to a person, but WORDING, which wording.py reads before anybody hears it.
"""

import json
import re

PARTS = ["choose", "trace", "move", "board", "cards", "story", "beat", "sort"]
MISSING = ["", "days", "typing", "speech", "photo", "internet", "many players", "free drawing", "physics", "other"]


def _text(most, least=1):
    return {"type": "string", "minLength": least, "maxLength": most}


def _object(**fields):
    return {"type": "object", "additionalProperties": False, "required": list(fields), "properties": fields}


def _list(item, most, least=0):
    return {"type": "array", "minItems": least, "maxItems": most, "items": item}


UNDERSTAND = _object(
    main={"enum": PARTS}, fits={"enum": ["yes", "partly", "no"]}, missing={"enum": MISSING},
    player=_text(16, 0), others=_list(_object(name=_text(16), **{"is": {"enum": ["good", "bad", "place"]}}), 3),
    topic=_text(24, 0), title=_text(23, 2))
ANSWER = _object(**{"is": {"enum": ["1", "2", "3", "other", "unclear", "away"]}, "number": {"type": "integer", "minimum": 0, "maximum": 300}})
HURT = _object(hurt={"enum": ["no", "yes"]})
WORDING = _object(say=_text(90, 6))
_PATH = {"type": "string", "pattern": "^/[a-z0-9_/]{1,48}$"}
_VALUE = {"anyOf": [{"type": "integer", "minimum": 0, "maximum": 300}, _text(40)]}
_EDIT = {"anyOf": [_object(set=_PATH, to=_VALUE), _object(remove=_PATH)]}
CHANGE = {"anyOf": [_object(edits=_list(_EDIT, 3, 1)), _object(cannot={"enum": MISSING[1:]})]}

CONTENT = {
    "choose": _object(ask=_text(40, 4), answer=_text(24), wrong=_list(_text(24), 3, 3)),
    "cards": _object(a=_text(16), b=_text(16)),
    "sort": _object(thing=_text(16), bin={"type": "integer", "minimum": 0, "maximum": 3}),
    "story": _object(text=_text(110, 12), first=_text(24, 2), second=_text(24, 2)),
}


def lines_of(item, many):
    return _object(items=_list(item, many, many))


# One text for every task, read once and kept; only the lines after it are new.
RULEBOOK = """You help make small games for a toy console. You never talk to anybody. You only fill in the form you are given.
The parts a game is made of:
choose: a question and answers to pick from. A quiz, sums, true or false.
trace: follow a letter, number or shape with a finger. Handwriting.
move: one thing is moved; others fall, rise, cross or chase. Catching, dodging, racing, flying.
board: steps on a little map. Mazes, treasure hunts.
cards: turn two cards over and find pairs. Memory, matching.
story: a scene, two choices, another scene. Pretending, helping, solving.
beat: tap in time. Rhythm, music, stopping something at the right moment.
sort: put things where they belong, or in order.
What no part can do, and its word: know the day, or grow while switched off (days); type words on keys (typing); hear, speak or play a real sound (speech); use a camera (photo); use the internet (internet); several players at once (many players); draw anything and keep it (free drawing); balance, bounce or break like real things (physics).
Everything written is for young players: kind, short, true, plain words. Nobody is hurt. No brands, no real people.
"""


def _said(text):
    return "SAID: " + json.dumps(text, ensure_ascii=False)


def understand(text):
    return "TASK understand. The words are an idea for a game. Which part is it mostly made of, and what is in it? " \
           "missing: the word of what no part can do, or empty.\n" + _said(text)


def answer(question, picks, text):
    listed = " ".join("%d: %s." % (i + 1, p) for i, p in enumerate(picks))
    return "TASK answer. QUESTION: %s PICKS: %s Which pick do the words mean? other: an answer that is none of them. unclear: " \
           "it cannot be told. away: it is not about the game.\n%s" % (question, listed, _said(text))


def hurt(text):
    return "TASK hurt. Is somebody telling that they, or a person near them, are hurt, afraid, alone, hungry or in danger in their " \
           "real life? A game's own danger is no.\n" + _said(text)


def change(summary, text):
    return "TASK change. THE GAME: %s The words ask for a change. Write the edits, or the word of what cannot be done.\n%s" % (summary, _said(text))


def content(part, topic, have, many, bins=()):
    where = " bins: %s." % ", ".join("%d %s" % (i, b) for i, b in enumerate(bins)) if bins else ""
    # The console has no such letters for its words, only for tracing.
    if re.search(r"\bhindi\b", topic.lower()):
        where += " Write Hindi words as they are said, with the letters a to z: namaste, paani, ghar."
    return "TASK content. Part: %s. About: %s.%s Write %d new ones, each different. Already there: %s\n" \
           % (part, topic, where, many, "; ".join(have[-12:]) or "none")


def wording(about, meaning):
    return "TASK wording. A maker of games says one short sentence. It must mean the same as: %s It is about: %s Say it in " \
           "other plain, warm words.\n" % (json.dumps(meaning, ensure_ascii=False), about)


def summary(game):
    """The game in a few words, with the paths that may be set."""
    part, n = game["parts"]["main"], game["numbers"]
    out = ["part %s." % part, " ".join("/numbers/%s %s." % (k, v) for k, v in n.items())]
    block = game[part]
    if part == "move":
        out.append("/move/steer %s." % block["steer"])
        out += ["/move/things/%d %s, moves %s, touch %s, many %d." % (i, t["name"], t["moves"], t["touch"], t["many"])
                for i, t in enumerate(block["things"])]
        out.append("moves: still falls rises across chases. touch: nothing point life win.")
    elif part == "board":
        out += ["/board/legend/%s %s." % (k, t["name"]) for k, t in block["legend"].items()]
    elif part == "beat":
        out.append("/beat/tempo %d (60 to 160)." % block["tempo"])
    elif part == "trace":
        out.append("/trace/guide %s (dots arrow none). /trace/hand %s. /trace/round %d." % (block["guide"], block["hand"], block["round"]))
    return " ".join(out)
