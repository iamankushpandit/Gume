# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""An answer that was said or typed, matched to a question by code alone.

    match(entry, text) -> Took(deed, ack, pick, marks), or None

A pick by its words, its number ("the second one"), yes and no; else a thing
or a number in range where the question takes one. None: say
it was not understood.
"""

import re
from dataclasses import dataclass, field

from . import match as words

_PLACES = {"first": 0, "second": 1, "middle": 1, "third": 2, "last": 2, "1st": 0, "2nd": 1, "3rd": 2}
_NTH = {"one": 0, "1": 0, "two": 1, "2": 1, "three": 2, "3": 2}
_YES = {"yes", "yeah", "yep", "yup", "sure", "please", "oui", "si"}
_NO = {"no", "nope", "nah", "none", "nothing", "non"}
_SMALL = {"a", "an", "the", "with", "to", "of", "and", "it", "is", "in", "on", "for", "just", "only", "one", "my", "yes", "no",
          "i", "want", "like", "please", "some", "that", "this", "me", "your", "when", "you", "its", "or", "about", "they", "goes"}
_UNSURE = re.compile(r"\b(?:know|don't|dunno|whatever|what|why|how|you|anything|something|can't|sure|mind|decide|cannot|i'm|hello)\b")
_LEAD = re.compile(r"^(?:(?:um+|uh+|maybe|perhaps|i think|i want|it should be|they should be|it's|its|a lot of|lots of|some|the|a|an|make it|"
                   r"about|yes|no|questions|on|just|please) )+")


@dataclass
class Took:
    deed: list
    ack: str
    pick: int = -1                 # which pick it was; -1 is an answer of their own
    marks: list = field(default_factory=list)


def _has(phrase, text):
    """Also "20" for "twenty", and the other way round."""
    return any(re.search(r"(?<!\w)%s(?!\w)" % re.escape(p), t) for p, t in ((phrase, text), (words.figures(phrase), words.figures(text))))


def _at(phrase, text):
    """Where it was said."""
    at = text.find(phrase)
    return at if at >= 0 else words.figures(text).find(words.figures(phrase))


def _asks_number(entry):
    return (entry.get("free") or [""])[0] == "number" or any(p["text"][:1].isdigit() for p in entry["picks"])


def took(entry, i, marks=()):
    pick = entry["picks"][i]
    return Took(pick["do"], pick["ack"], i, list(marks))


def match(entry, text):
    text = re.sub(r"\s+", " ", re.sub(r"[,.:]", " ", words.plain(text))).strip()
    text = words.counted(text, _asks_number(entry))
    said = text.split()
    if not said:
        return None
    # "no wait, the clock": what comes after a change of mind is the answer.
    later = re.split(r"\b(?:no wait|wait no|i mean|or actually|actually)\b", text)
    if len(later) > 1 and later[-1].strip():
        got = match(entry, later[-1])
        if got:
            return got
    picks, free = entry["picks"], entry.get("free")
    m = re.search(r"\b(?:not|no|don't|without)\s+(?:the |a |any )?(\w+)", text)
    not_this = m.group(1) if m else ""

    n = words.number_in(text)
    if free and free[0] == "number" and n is not None:
        marks = [w for w in said if w.isdigit() or w in words.NUMBERS]
        n *= 60 if re.search(r"\bminutes?\b", text) else 1
        for i, p in enumerate(picks):
            if n and n in p["do"]:
                return took(entry, i, marks)
        if n > free[2]:
            n = free[2]
        if n >= free[1]:
            return Took(free[3] + [n], free[4], -1, marks)

    scores = []
    for i, p in enumerate(picks):
        best = [w for w in p["words"] if w != not_this and _has(w, text)]
        own = [w for w in re.findall(r"[^\W\d_]+", p["text"].lower())
               if w not in _SMALL and w not in best and w != not_this and _has(w, text)]
        scores.append((2 * sum(1 + w.count(" ") for w in best) + len(own), i, best + own))
    top = max(s[0] for s in scores)
    if top:
        # Two picks fit alike: the one said first ("rain, or maybe rocks").
        i = min((min(_at(w, text) for w in marks), i) for score, i, marks in scores if score == top)[1]
        return took(entry, i, scores[i][2])
    if len(said) <= 6:
        for w, i in _PLACES.items():
            if _has(w, text):
                return took(entry, i, [w])
        m = re.search(r"\b(?:number|option|answer|the) (one|two|three|1|2|3|(?:won|to|too)$)\b", text)
        if m:
            return took(entry, _NTH[words.counted(m.group(1), True)], [m.group(1)])
    for flag, group in (("yes", _YES), ("no", _NO)):
        if any(w in group for w in said[:2]):
            for i, p in enumerate(picks):
                if p.get(flag):
                    return took(entry, i, said[:1])
    if free and free[0] in ("thing", "topic") and len(said) <= 12 and not _UNSURE.search(text):
        rest = _LEAD.sub("", text + " ").strip()
        if free[0] == "thing":
            name = words.thing_at(rest)
        else:
            topic = rest.split()
            name = " ".join(topic) if 1 <= len(topic) <= 4 and 2 < len(rest) <= 24 and rest not in _SMALL else ""
        if name:
            return Took(free[1] + [name], free[2], -1, name.split())
    return None
