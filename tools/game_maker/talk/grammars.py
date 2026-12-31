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


def _text(most, least=1):
    return {"type": "string", "minLength": least, "maxLength": most}


def _object(**fields):
    return {"type": "object", "additionalProperties": False, "required": list(fields), "properties": fields}


def _list(item, most, least=0):
    return {"type": "array", "minItems": least, "maxItems": most, "items": item}


TITLE = _object(title=_text(23, 2))
WORDING = _object(say=_text(90, 6))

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
Everything written is for young players: kind, short, true, plain words. Nobody is hurt. No brands, no real people.
"""


def title(about):
    return "TASK title. A name for this game, of two or three words: %s\n" % json.dumps(about, ensure_ascii=False)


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
