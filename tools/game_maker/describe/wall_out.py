# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Words out: what the model wrote, before any of it is in a game.

    said(text, game_letters, long=False)   -> the words, tidied, or None
    item(value, game_letters)              -> the thing, or None; a wrong
                                              answer that fails is left out

What fails is thrown away and its place keeps what it had. This is a wall of
plain rules, not a judgement: an adult still reads every line.
"""

import re

from . import letters

# What the maker does not make, as whole words, with the endings English gives them.
THEMES = """
kill murder slay stab strangle massacre slaughter torture execute behead assassin suicide corpse
gun rifle pistol shotgun bullet grenade bomb missile sniper bloody blood gore gory
hate racist racism nazi terrorist slave
sex sexy sexual naked nude porn kiss penis vagina breast boob erotic rape
drug cocaine heroin cannabis marijuana weed vodka whisky whiskey beer wine drunk alcohol cigarette tobacco vape
gamble gambling casino betting jackpot poker roulette lottery
damn hell crap shit fuck bitch bastard arse ass piss slut whore idiot stupid moron
""".split()
FINE = {"weeds"}       # a garden game's
_THEME = re.compile(r"\b(?:%s)(?:s|es|ed|d|ing|er|ers|y)?\b" % "|".join(THEMES))
_ADDRESS = re.compile(r"https?:|www\.|\S@\S|\b[\w-]+\.(?:com|org|net|io|co|uk|de|fr|in|app|dev|info|tv|gg|me)\b", re.I)
_DIGITS = re.compile(r"\d(?:[ .()-]?\d){4,}")


def theme(text):
    """The word in it the maker does not make games of, or None."""
    for found in _THEME.finditer(letters.tidy(text).lower()):
        if found[0] not in FINE:
            return found[0]
    return None


def why_not(text, game_letters="latin", long=False):
    """What is wrong with these words, or None. `long`: a scene of a story."""
    if not isinstance(text, str) or not letters.tidy(text):
        return "nothing"
    if re.search(r"[\r\n\t\0]", text.strip()):
        return "more than one line"
    if letters.strange(letters.tidy(text), game_letters):
        return "a letter the game cannot show"
    if re.search(r"[{}<>\\|`]", text):
        return "a sign that is not words"
    if _ADDRESS.search(text):
        return "an address"
    if _DIGITS.search(text):
        return "a long number"
    if theme(text):
        return "a theme that is not made"
    if not long and re.search(r"[.!?] +\S", letters.tidy(text).replace("...", "")):
        return "more than one sentence"
    return None


def said(text, game_letters="latin", long=False):
    return None if why_not(text, game_letters, long) else letters.tidy(text)


# What is not words but a name of the schema's own, and is held to a list there.
_NAMES = {"picture", "a_picture", "b_picture", "glyph", "moves", "touch", "hit", "away", "is", "steer", "pattern"}


def item(value, game_letters="latin"):
    """One thing of a list, as CONTENT writes them."""
    if not isinstance(value, dict):
        return None
    out = {}
    for key, v in value.items():
        if isinstance(v, str) and key not in _NAMES:
            v = said(v, game_letters, key == "text")
            if v is None:
                return None
        elif key == "wrong" and isinstance(v, list):
            v = [w for w in (said(w, game_letters) for w in v) if w]
            if not v:
                return None
        elif key == "choices" and isinstance(v, list):
            v = [item(c, game_letters) for c in v]
            if None in v:
                return None
        out[key] = v
    return out
