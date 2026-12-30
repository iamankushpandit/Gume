# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What can be told from a person's own words before anything is written: the
questions worth asking, and first words for the launcher.

A game that needs more of a console than pressing is dimmed where that is
missing, so the need has to be known before the game is written (needs.py).
Asking seven questions of everybody for it is six too many: only a need the
words hint at is asked about, and each answer can be changed.
"""

import re

import card
import scaffold

HINTS = {
    "drawing": r"\b(draw(s|ing)?|trac(e|es|ing)|sketch\w*|paint(s|ing)?|scribbl\w*|handwrit\w*)\b",
    "dragging": r"\b(drag\w*|pull(s|ing)?|slid(e|es|ing)|swip\w*|steer\w*)\b",
    "quick-taps": r"\b(as (fast|quickly|often) as|quick(ly)? tap\w*|tap(s|ping)? (fast|quickly)|"
                  r"before (it|they) (vanish|disappear|go|goes|hide)\w*|whack\w*)\b",
    "typing": r"\b(typ(e|es|ing)|keyboard|spell(s|ing)? (it|them|the word)\w*)\b",
    "colour": r"\b(match\w* (the )?colou?rs?|which colou?r|same colou?r|mix\w* colou?rs?)\b",
    "nearby": r"\b(two consoles|another console|other console|both consoles)\b",
}


def questions(text):
    """The words of needs.py to ask about, at most two."""
    low = text.lower()
    return [word for word, hint in HINTS.items() if re.search(hint, low)][:2]


def _cut(text, most):
    if len(text) <= most:
        return text
    text = text[:most + 1].rsplit(" ", 1)[0][:most]
    while re.search(r"([,;:-]| (and|or|the|a|an|of|to|in|on|with|its?|is|are|has|for|from|then|that))$", text):
        text = re.sub(r"([,;:-]| \w+)$", "", text)
    return text


def words(text):
    """A subtitle and a line for the launcher, from the first sentence. Both
    can be changed; neither has to be thought of before a game exists."""
    plain = "".join(c for c in " ".join(text.split()) if 32 <= ord(c) < 127 and c not in "=#")
    first = re.split(r"(?<=[.!?])\s", plain, maxsplit=1)[0].rstrip(".!? ") or "A new game"
    first = first[0].upper() + first[1:]
    lim = card.limits()
    return {"subtitle": _cut(first, lim["subtitle_max"] - 1) + ".",
            "blurb": _cut(first, min(scaffold.BLURB_SHOWN, lim["blurb_max"]) - 1) + "."}
