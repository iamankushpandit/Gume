# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What can be told from a person's own words before anything is written: the
questions worth asking.

A game that needs more of a console than pressing is dimmed where that is
missing, so the need has to be known before the game is written (needs.py).
Asking seven questions of everybody for it is six too many: only a need the
words hint at is asked about, and each answer can be changed.
"""

import re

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


# The two lines the launcher shows with a game, until the person writes their
# own on the page. They go wherever the game goes, so they are not made from
# what was typed: that may hold a name or a street, and it stays here.
WORDS = {"subtitle": "A game to play.", "blurb": "A game made with Braino's game maker."}
