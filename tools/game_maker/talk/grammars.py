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

# What the console has letters for. Left free, the 7B wrote Chinese into every
# third English question.
SIGNS = "A-Za-z0-9 ,.!?'()+=:&%/-"
ACCENTS = "\u00c0-\u00d6\u00d8-\u00f6\u00f8-\u00ff\u0152\u0153\u00bf\u00a1"


def _shown(most, least, letters):
    signs = SIGNS[:-1] + (ACCENTS if letters == "latin" else "") + "-"
    return {"type": "string", "pattern": "^[%s]{%d,%d}$" % (signs, least, most)}


def content_shape(part, many, letters="plain"):
    def s(most, least=1):
        return _shown(most, least, letters)
    item = {"choose": lambda: _object(ask=s(40, 4), answer=s(24), wrong=_list(s(24), 3, 3)),
            "cards": lambda: _object(a=s(16), b=s(16)),
            "sort": lambda: _object(thing=s(16), bin={"type": "integer", "minimum": 0, "maximum": 3}),
            "story": lambda: _object(text=s(110, 12), first=s(24, 2), second=s(24, 2))}[part]()
    return _object(items=_list(item, many, many))


# The console's screen is small, and a line that is too long is cut by the form.
LENGTHS = {"choose": "A question has 3 to 7 words and ends with a question mark. An answer is 1 to 3 words, never a sentence. "
                     "Only what every schoolbook says. The wrong answers are clearly wrong.",
           "cards": "Each side is 1 or 2 words.", "sort": "Each thing is 1 or 2 words.", "story": "A scene is one or two short sentences. A choice is 2 to 4 words."}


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
    return "TASK content. Part: %s. About: %s.%s %s Write %d new ones, each different. Already there: %s\n" \
           % (part, topic, where, LENGTHS[part], many, "; ".join(have[-12:]) or "none")


def wording(about, meaning):
    return "TASK wording. A maker of games says one short sentence. It must mean the same as: %s It is about: %s Say it in " \
           "other plain, warm words.\n" % (json.dumps(meaning, ensure_ascii=False), about)
