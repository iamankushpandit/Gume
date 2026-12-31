# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The strokes a tracing game draws, read from the firmware's own tables:
Trace's print letters and digits, Cursive's joined letters and Likho's Hindi.

A letter with a mark is its base letter's strokes and then the mark's, because
no table holds one. The base stays exactly what the project checked; the marks
are here, and `python -m describe.sheets letters` draws them all to be looked
at.
"""

import functools
import math
import re
import unicodedata

from . import ROOT
from .letters import ACCENTED

HANDS = ("cursive", "print", "hindi", "shapes")
GAMES = ROOT / "src" / "games"
# The box each hand's points lie in.
BOX = {"cursive": (200, 156), "print": (200, 220), "hindi": (1740, 1560), "shapes": (200, 160)}
# Shapes and lines to follow, by a sign that stands for each, from easy to hard.
SHAPES = (("|", "line"), ("/", "slope"), ("~", "wave"), ("^", "zigzag"), ("○", "circle"), ("□", "square"), ("△", "triangle"),
          ("◇", "diamond"), ("☆", "star"), ("@", "spiral"))


def _numbers(text):
    v = [int(n) for n in text.replace("\n", " ").split(",") if n.strip()]
    return tuple(zip(v[::2], v[1::2]))


def _tables(name):
    text = (GAMES / name).read_text(encoding="utf-8")
    points = {n: _numbers(body) for n, body in re.findall(r"int16_t (\w+)\[\] = \{([^}]*)\}", text)}
    glyphs = {n: tuple(points[p] for p in re.findall(r"\{\s*(\w+)\s*,\s*\d+\s*\}", body))
              for n, body in re.findall(r"Stroke (\w+)\[\] = \{(.*?)\};", text, re.S)}
    return text, glyphs


def _shapes():
    """{sign: strokes}: each drawn in one go, starting where a hand would."""
    def round_(n, r, turns=1.0, grow=False):
        out = []
        for i in range(n + 1):
            angle, far = math.radians(-90 - 360 * turns * i / n), r * i / n if grow else r
            out.append((round(100 + far * math.cos(angle)), round(80 + far * math.sin(angle))))
        return tuple(out)
    wave = tuple((round(10 + 1.8 * i), round(80 - 40 * math.sin(i * math.pi / 25))) for i in range(0, 101, 2))
    tips = [(math.radians(-90 + 144 * i), 72) for i in range(6)]          # a star in one line, over its own middle
    star = tuple((round(100 + r * math.cos(a)), round(86 + r * math.sin(a))) for a, r in tips)
    drawn = (((100, 12), (100, 148)), ((40, 140), (160, 20)), wave,
             ((10, 120), (46, 40), (82, 120), (118, 40), (154, 120), (190, 40)), round_(48, 66),
             ((40, 20), (40, 140), (160, 140), (160, 20), (40, 20)), ((100, 15), (25, 140), (175, 140), (100, 15)),
             ((100, 10), (40, 80), (100, 150), (160, 80), (100, 10)), star, round_(72, 68, 2.5, grow=True))
    return {sign: (line,) for (sign, _name), line in zip(SHAPES, drawn, strict=True)}


@functools.lru_cache(None)
def _base(hand):
    """{letter: its strokes} as the firmware has them."""
    if hand == "shapes":
        return _shapes()
    if hand == "hindi":
        text, glyphs = _tables("LikhoGlyphData.cpp")
        body = text[text.index("LIKHO_GLYPHS[] = {"):]
        count = sum(int(n) for n in re.findall(r"LIKHO_(?:VOWEL|CONSONANT)_COUNT = (\d+)",
                                               (GAMES / "LikhoGlyphData.h").read_text(encoding="utf-8")))
        rows = re.findall(r"\{'.', (\w+), \d+\},\s*// (\S+)", body)[:count]
        return {letter: glyphs[n] for n, letter in rows}
    text, glyphs = _tables("TraceGlyphData.cpp" if hand == "print" else "CursiveGlyphData.cpp")
    # Cursive's table goes on with whole words, W_<word> each.
    return {c: glyphs[n] for c, n in re.findall(r"\{'(.)',\s*(\w+),\s*\d+\}", text)
            if not n.startswith("W_") or hand == "print"}


# A mark about (0, 0), its lowest point at y = 0; the cedilla hangs from it.
_MARKS = {
    "\u0301": (((9, -16), (-5, 0)),),
    "\u0300": (((-9, -16), (5, 0)),),
    "\u0302": (((-11, 0), (0, -14), (11, 0)),),
    "\u0308": (((-9, -3), (-9, 0)), ((9, -3), (9, 0))),
    "\u0303": (((-13, -2), (-9, -8), (-4, -8), (4, -2), (9, -2), (13, -8)),),
    "\u030a": (((0, -16), (-6, -14), (-8, -8), (-6, -2), (0, 0), (6, -2), (8, -8), (6, -14), (0, -16)),),
    "\u0327": (((0, 0), (-1, 5), (6, 7), (8, 12), (3, 17), (-7, 16)),),
}
_SIZE = {"cursive": 1.0, "print": 1.6}
_GAP = {"cursive": 9, "print": 14}
_PAIRS = {"œ": "oe", "æ": "ae", "Œ": "OE", "Æ": "AE"}


def _marked(hand, letter, mark):
    base = _base(hand).get(letter)
    if not base or mark not in _MARKS:
        return None
    if letter in "ij":
        base = base[:-1]                      # its dot gives way to the mark
    dots = [p for s in base for p in s]
    top, foot = min(y for _x, y in dots), max(y for _x, y in dots)
    if mark == "\u0327":
        low = [x for x, y in dots if y >= foot - 2]
        x0, y0 = (min(low) + max(low)) / 2, foot
    else:
        high = [x for x, y in dots if y <= top + (foot - top) * 0.4]
        x0, y0 = (min(high) + max(high)) / 2, top - _GAP[hand]
    k = _SIZE[hand]
    return _inside(base + tuple(tuple((x0 + x * k, y0 + y * k) for x, y in s) for s in _MARKS[mark]), BOX[hand])


def _joined(hand, first, second):
    """Two letters written as one: the second set against the first."""
    a, b = _base(hand).get(first), _base(hand).get(second)
    if not a or not b:
        return None
    if hand == "print":
        ax, bx = [[x for s in g for x, _y in s] for g in (a, b)]
        shift = max(ax) - min(bx)
    elif first.isupper():
        return None                           # two joined capitals run over each other
    else:
        shift = a[-1][-1][0] - b[0][0][0]
    return _inside(a + tuple(tuple((x + shift, y) for x, y in s) for s in b), BOX[hand])


def _inside(strokes, box):
    """The letter in its box: as it is where it fits, moved where it does not,
    and made smaller only where moving is not enough."""
    edge = 6
    spans = [(min(p[i] for s in strokes for p in s), max(p[i] for s in strokes for p in s)) for i in (0, 1)]
    k = min([1] + [(room - 2 * edge) / (high - low) for (low, high), room in zip(spans, box) if high > low])

    def move(span, room):
        low, high = span[0] * k, span[1] * k
        if k < 1:
            return (room - high - low) / 2
        return edge - low if low < edge else min(0, room - edge - high)
    dx, dy = (move(span, room) for span, room in zip(spans, box))
    return tuple(tuple((round(x * k + dx), round(y * k + dy)) for x, y in s) for s in strokes)


@functools.lru_cache(None)
def glyph(hand, letter):
    """The strokes of `letter` in `hand`, each a run of (x, y); None where the
    project has none."""
    if letter in _base(hand):
        return _base(hand)[letter]
    if hand in ("hindi", "shapes"):
        return None
    if letter in _PAIRS:
        return _joined(hand, *_PAIRS[letter])
    parts = unicodedata.normalize("NFD", letter)
    return _marked(hand, *parts) if len(parts) == 2 else None


def letters(hand):
    """Every letter the hand has: the tables' own and those made with a mark."""
    return list(_base(hand)) + ([] if hand in ("hindi", "shapes") else [c for c in ACCENTED if glyph(hand, c)])
