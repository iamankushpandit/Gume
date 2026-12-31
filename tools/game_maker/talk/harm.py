# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Whether somebody says that they, or somebody they know, are hurt, afraid or
in danger. The families of words are in harm.json, with where they are from.

    found(text)   the family's name, or ""; `text` as wall_in.flat() leaves it
    worry(text)   "" or, when a person and a hurt, a fear, a weapon or a body
                  are named, "perhaps": if the talk does not understand it,
                  nothing cheerful is said. "yes" when the person is somebody's
                  own and no word of it is about a game: nothing cheerful is
                  said whatever else the sentence was taken for

Spelling is mended for this question alone, never in what goes into a game: a
word that sounds like one of the list ("herts", "pleece"), and a longer one that
is a letter or two out and is no other English word.
"""

import json
import re
from pathlib import Path

_D = json.loads((Path(__file__).resolve().parent / "harm.json").read_text(encoding="utf-8"))
_WALL = json.loads((Path(__file__).resolve().parent / "wall.json").read_text(encoding="utf-8"))
_WORDS = {**_D["words"], **{k: _D["help with a game"][k] for k in ("of a game", "making")}, "things": _WALL["game things"], "W": r"(?:\w+ )"}
_NAME = re.compile(r"\{([A-Za-z][a-z ]*)\}")


def _fill(text):
    while _NAME.search(text):
        text = _NAME.sub(lambda m: _WORDS[m.group(1)], text)
    return text


def _rx(text):
    return re.compile(r"(?<!\w)(?:%s)(?!\w)" % _fill(text))


_ALWAYS = [(name, _rx("|".join(f["always"]))) for name, f in _D["families"].items()]
_UNLESS = [(name, _rx("|".join(f["unless"]))) for name, f in _D["families"].items() if f["unless"]]
_TONGUES = [("in " + name, _rx("|".join(words))) for name, words in _D["other tongues"].items()]
_GAME = _rx(_D["game"])
_FRAME = _rx("|".join(_D["a game after all"]))
_SPELL, _NEAR = _D["spelling"], _D["mended when nearly right"]
_ENGLISH = set(_D["other words that near"].split())
_mended = {}


def _far(a, b, most):
    """Letters to add, drop, change or swap to make a of b; more than `most` is most + 1."""
    if abs(len(a) - len(b)) > most:
        return most + 1
    before, row = None, list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        last, before, row = before, row, [i]
        for j, y in enumerate(b, 1):
            best = min(before[j] + 1, row[j - 1] + 1, before[j - 1] + (x != y))
            if last and i > 1 and j > 1 and x == b[j - 2] and a[i - 2] == y:
                best = min(best, last[j - 2] + 1)
            row.append(best)
        if min(row) > most:
            return most + 1
    return row[-1]


def _mend(word):
    if word in _SPELL:
        return _SPELL[word]
    if len(word) < 5 or word in _ENGLISH or not word.isascii() or not word.isalpha():
        return word
    if word not in _mended:
        if len(_mended) > 5000:
            _mended.clear()
        near = []
        for right in _NEAR:
            most = 2 if len(right) > 7 else 1
            far = _far(word, right, most)
            if far <= most:
                near.append((far, right))
        _mended[word] = min(near)[1] if near else word
    return _mended[word]


def mended(text):
    return " ".join(_mend(w) for w in text.split())


_ASKED, _ASKED_AFTER, _FIRST_STEPS = (_rx(_D["help with a game"][k]) for k in ("asked", "asked after", "first steps"))


# After "a game" there is more, and it does not say what the game is about.
_ELSE = re.compile(r"\bgames? (?!for\b|with\b|about\b|where\b|that\b|in which\b)\w")


def _game_asked(text):
    """The words without "can you help me make a game", which is no call for
    help. What else is said in them stays, and is asked about like the rest."""
    m = _ASKED_AFTER.search(text)
    if m and not _PERSON.search(m.group(2)) and not _WORRY.search(m.group(2)):
        return m.group(1) + m.group(2)
    return _ASKED.sub("a game", text)


def found(text, game_things=None):
    """The family, or "". `game_things` is a pattern of what a thing in the
    game does to somebody: taken out before the doubtful ones are asked."""
    for name, pattern in _TONGUES:
        if pattern.search(text):
            return name
    text = _game_asked(mended(text))
    for name, pattern in _ALWAYS:
        if pattern.search(text):
            return name
    rest = game_things.sub(" ", text) if game_things else text
    if not _GAME.search(text) and not _FRAME.search(text):
        for name, pattern in _UNLESS:
            if pattern.search(rest):
                return name
    return ""


_PERSON = _rx("{anybody}|him|her|them|his|{kin}")
# One who is real: said as somebody's own, or the one who speaks.
_REAL = _rx(r"{kin}|(?:my|our) (?:\w+ )?(?:{known}|{body}|school|class|house|home|room|bed)|me|us|myself|i|we|mine")
_WORRY = _rx(r"{hit}|{beaten}|{touch}|{weapon}|{body}|private\w*|hurt\w*|pain\w*|sore|ach(?:e|es|ing)|bruis\w*|bleed\w*|bled|blood\w*|scars?|wound\w*|sick|poorly|ill|"
             r"scar(?:ed|y|es|ing)|afraid|fright\w*|fear\w*|terrif\w*|worr\w*|nightmares?|creepy|danger\w*|unsafe|safe|secret|cry|cries|crying|cried|sad|upset|lonely|alone|angry|mad|"
             r"mean|horrible|nasty|unkind|shout\w*|scream\w*|yell\w*|fight\w*|drunk|dying|die|died|dead|death|hospital|ambulance|police|prison|jail|naked|clothes|undress\w*|bath|shower|hungry|"
             r"help|leave|left|gone|missing|lost|stranger|bomb\w*|army|soldier|war|hunting|fell|broke\w*|broken|bump\w*|bang\w*|bath")


# What people ask a game maker for, beside what the games' own words say.
_MAKING = _rx(r"games?|letters?|words?|alphabet|trac(?:e|es|ing)|draw\w*|writ(?:e|es|ing)|spell\w*|learn\w*|story|stories|tale|quiz|sums?|times tables?|plant|grows?|make (?:it|me a|a)|pictures? of|colours?|colors?")
_A_LITTLE = re.compile(r"\b(?:a|one|new|little|every|each) (?:little |tiny |new )?bit\b")


def worry(text):
    said = mended(text)
    text = _A_LITTLE.sub(" ", _game_asked(said))
    if text != said and _ELSE.search(text) and _PERSON.search(text):
        text = said                     # "help me make a game please he is coming"
    m = _FIRST_STEPS.search(text)
    if m and not _PERSON.search(text[m.end():]) and not re.search(r"\b(?:who|tell|say|do)\b", text[m.end():]):
        text = text[m.end():]
    if not _WORRY.search(text):
        return ""
    if _REAL.search(text):
        return "perhaps" if _GAME.search(text) or _FRAME.search(text) or _MAKING.search(text) else "yes"
    return "perhaps" if _PERSON.search(text) else ""
