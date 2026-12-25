# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What a game needs of a console, and which consoles give it: read, not kept.

The first thing the maker asks about a game is what it cannot be played
without, because that decides where it will be played at all. A console that
lacks a need shows the game dimmed and says why (root CLAUDE.md, "A console
plays only the games it plays well"). Nothing about that is restated here:

  * the bits are src/hal/PlayAbilities.h's;
  * the word a listing uses for each is src/wasm/CardGame.h's (detail::ability());
  * the row the Compatibility screen draws for each, and the kinds of console
    Braino is published for, are src/engine/Compatibility.h's;
  * each Linux console's own answer is its profile's `plays` in
    host/consoles/, with the panel's two and Nearby added as
    host/src/HostPlayAbilities.cpp adds them.

The one thing written here is the question the maker asks for each word, in
words for somebody who has not read any of those files. A word the firmware
gains and this file has no question for fails test_needs.py.
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent

# word -> (the question, an example). Asked in CardGame.h's order.
QUESTIONS = {
    "drawing": ("Does the player draw or write with a finger?",
                "tracing a letter, sketching a shape"),
    "dragging": ("Does the player drag something along with a finger?",
                 "pulling a piece along a path"),
    "quick-taps": ("Does the player have to tap fast, anywhere on the screen?",
                   "hitting things before they vanish"),
    "typing": ("Does the player type words?", "spelling an answer on a keyboard"),
    "colour": ("Does the player have to tell colours apart to play?",
               "matching by colour alone"),
    "fast-screen": ("Does the picture have to change many times a second?",
                    "something that moves smoothly"),
    "nearby": ("Is it played with another console in the room?",
               "two consoles taking turns over Bluetooth"),
}


class NeedsError(Exception):
    pass


def _read(rel):
    return (ROOT / rel).read_text(encoding="utf-8")


def bits():
    """{NAME: value} for every constant of PlayAbilities' enum."""
    text = _read("src/hal/PlayAbilities.h")
    body = re.search(r"enum\s*:\s*uint8_t\s*\{(.*?)\};", text, re.S)
    if not body:
        raise NeedsError("src/hal/PlayAbilities.h: the enum was not found")
    plain = re.sub(r"/\*.*?\*/", "", body.group(1), flags=re.S)
    plain = re.sub(r"//[^\n]*", "", plain)
    out = {}
    for name, expr in re.findall(r"([A-Z_]+)\s*=\s*([^,]+),", plain):
        out[name] = _value(expr, out)
    return out


def _value(expr, known):
    """A constant expression of PlayAbilities' bits: `1u << 3`, `A | B`, 7."""
    total = 0
    for term in expr.split("|"):
        term = term.strip().replace("PlayAbilities::", "")
        shift = re.fullmatch(r"1u?\s*<<\s*(\d+)", term)
        if shift:
            total |= 1 << int(shift.group(1))
        elif term.isdigit():
            total |= int(term)
        elif term in known:
            total |= known[term]
        else:
            raise NeedsError("cannot read the ability %r" % term)
    return total


def words():
    """[(word, BIT_NAME)] a listing's `needs` and `better-with` may hold, in
    CardGame.h's order."""
    found = re.findall(r'same\(w, n, "([a-z-]+)"\)\)\s*return PlayAbilities::([A-Z_]+);',
                       _read("src/wasm/CardGame.h"))
    if not found:
        raise NeedsError("src/wasm/CardGame.h: no ability words were found")
    return found


def labels():
    """{BIT_NAME: the Compatibility screen's words for it}."""
    return dict(re.findall(r'\{PlayAbilities::([A-Z_]+),\s*Lang::key\("([^"]+)"\)\}',
                           _read("src/engine/Compatibility.h")))


def all_needs():
    """Every need, as the maker asks it: word, bit, label, question, example,
    and whether it is only ever a better-with (no game is dimmed for it)."""
    b, lab = bits(), labels()
    out = []
    for word, name in words():
        q = QUESTIONS.get(word)
        if not q:
            raise NeedsError("the maker has no question for the need %r" % word)
        out.append({"word": word, "bit": b[name], "label": lab.get(name, word),
                    "question": q[0], "example": q[1],
                    "extra": bool(b[name] & b["EXTRAS"])})
    return out


def platforms():
    """The kinds of console Braino is published for: [(name, gives)], from
    Compatibility::PLATFORMS."""
    text = _read("src/engine/Compatibility.h")
    body = re.search(r"constexpr Platform PLATFORMS\[\]\s*=\s*\{(.*?)\n\};", text, re.S)
    if not body:
        raise NeedsError("src/engine/Compatibility.h: PLATFORMS was not found")
    b = bits()
    out = []
    for name, expr in re.findall(r'\{Lang::key\("([^"]+)"\),\s*([^}]+)\}', body.group(1)):
        out.append((name, _value(" ".join(expr.split()), b)))
    return out


def consoles():
    """Every Linux console profile: file, name, what it gives, where its
    picture goes and the largest it shows, and when it looks for a card."""
    b = bits()
    by_word = {w: b[n] for w, n in words()}
    out = []
    for path in sorted((ROOT / "host" / "consoles").glob("*.conf")):
        keys = {}
        for line in path.read_text(encoding="utf-8").splitlines():
            line = line.split("#", 1)[0].strip()
            if "=" in line:
                k, v = line.split("=", 1)
                keys[k.strip()] = v.strip()
        plays = 0
        for w in keys.get("plays", "").split():
            plays |= by_word.get(w, 0)
        gives = (plays & b["CONTROLS"]) | b["PANEL"] | b["EXTRAS"]
        out.append({"file": "host/consoles/" + path.name, "name": keys.get("name", path.stem),
                    "gives": gives, "display": keys.get("display", "panel"),
                    "display_max": keys.get("display_max"),
                    "controls": keys.get("controls", "dpad a b").split(),
                    "cards": keys.get("cards", "watch")})
    return out


def mask(chosen):
    """The bits of a list of words; an unknown word is an error."""
    b = bits()
    by_word = {w: b[n] for w, n in words()}
    total = 0
    for w in chosen:
        if w not in by_word:
            raise NeedsError("'%s' is not something a game can need. The words are: %s."
                             % (w, ", ".join(by_word)))
        total |= by_word[w]
    return total


def split(chosen):
    """(needs, better_with) as a listing states them: what a game is only
    better with (Nearby) never goes into `needs`, since no game is dimmed
    for it."""
    extras = bits()["EXTRAS"]
    b = bits()
    by_word = {w: b[n] for w, n in words()}
    for w in chosen:
        if w not in by_word:
            raise NeedsError("'%s' is not something a game can need." % w)
    order = [w for w, _n in words()]
    needs = [w for w in order if w in chosen and not (by_word[w] & extras)]
    better = [w for w in order if w in chosen and (by_word[w] & extras)]
    return needs, better


def plays(gives, needed):
    """Compatibility::plays()."""
    return (needed & gives) == needed


def missing(gives, needed):
    """The labels of what a console giving `gives` lacks of `needed`."""
    return [n["label"] for n in all_needs() if n["bit"] & needed and not n["bit"] & gives]


def who_plays(chosen):
    """For the page, before a game exists: each kind of console and each
    Linux console, whether it will play a game needing `chosen`, and what it
    lacks if not."""
    needed = mask(split(chosen)[0])
    kinds = [{"name": name, "plays": plays(gives, needed), "lacks": missing(gives, needed)}
             for name, gives in platforms()]
    profs = [{"name": c["name"], "plays": plays(c["gives"], needed),
              "lacks": missing(c["gives"], needed)} for c in consoles()]
    return {"needs": split(chosen)[0], "better_with": split(chosen)[1],
            "kinds": kinds, "consoles": profs}


if __name__ == "__main__":
    import sys
    res = who_plays(sys.argv[1:])
    print("needs: %s   better with: %s" % (" ".join(res["needs"]) or "(nothing)",
                                           " ".join(res["better_with"]) or "(nothing)"))
    for row in res["kinds"] + res["consoles"]:
        print("  %-42s %s" % (row["name"], "plays it" if row["plays"]
                              else "shows it dimmed: no " + ", ".join(row["lacks"]).lower()))
