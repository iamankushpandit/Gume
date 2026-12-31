#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Writes src/games/LikhoGlyphData.{h,cpp}: the letters Likho has traced.

The strokes, their order and their direction are tools/hindi_strokes.py's and
nothing here changes them. This lays each letter out in the tracer's box,
turns y the right way for a panel, and drops the points a straight line would
pass anyway.

    python tools/gen_likho_glyphs.py            write both files
    python tools/gen_likho_glyphs.py --check    fail if they are out of date
    python tools/gen_likho_glyphs.py --icon     print the launcher icon's points

One set of letters has one scale and one place for the line on top, so a
letter does not change size from one Next to the next.
"""
import math
import os
import sys

import hindi_strokes as H
from check_licenses import header_for

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "src", "games", "LikhoGlyphData")

# The narrowest canvas (LetterTracerLayout.h, a hand said and held sideways),
# ten units a pixel. The wider ones only add air at the sides.
BOX_W, BOX_H = 1740, 1560
MARGIN_X, MARGIN_Y = 130, 130     # room for the numbered arrows
KEEP = 4                          # how far a dropped point may lie off its line
DOT = 70                          # a mark shorter than this is one dot
SPACING = 140                     # between two dots, in the box's units as the tracer counts them
MATRA_SPACING = 100               # closer: a matra is small beside its letter
WORD_SPACING = 100
ROW_SPACING = 120
WORD_MARGIN = 80                  # a word has no numbers round it (LikhoGame.cpp)
WORD_MOST = 1.3                   # and is written no larger than this, however short
MAX_STROKES = 12                  # LetterTracer::MAX_STROKES
MAX_POINTS = 128                  # LetterTracer::MAX_POINTS

# A tab is a picture of its first letters: 52 x 22 pixels in the layout.
TAB_W, TAB_H = 400, 150


def thin(pts, keep=KEEP):
    """Ramer-Douglas-Peucker."""
    if len(pts) < 3:
        return list(pts)
    (ax, ay), (bx, by) = pts[0], pts[-1]
    length = math.hypot(bx - ax, by - ay)
    far, at = -1.0, 0
    for i, (x, y) in enumerate(pts[1:-1], 1):
        d = (abs((bx - ax) * (ay - y) - (ax - x) * (by - ay)) / length
             if length > 1e-6 else math.hypot(x - ax, y - ay))
        if d > far:
            far, at = d, i
    if far <= keep:
        return [pts[0], pts[-1]]
    return thin(pts[:at + 1], keep)[:-1] + thin(pts[at:], keep)


def is_dot(pts):
    return len(pts) == 2 and math.dist(pts[0], pts[1]) < DOT


def extent(strokes):
    xs = [x for s in strokes for x, _ in s]
    ys = [y for s in strokes for _, y in s]
    return min(xs), max(xs), min(ys), max(ys)


def written(text):
    """All of a text, to be traced."""
    return [s for s, _ in H.write(text)[0]], []


def lay_out(drawn, mx=MARGIN_X, my=MARGIN_Y, most=9.0):
    """Pictures in the box: one scale, one line on top. A picture is what is
    traced and what stands there already, pale; the same two come back."""
    boxes = [extent(mine + rest) for mine, rest in drawn]
    top = max(b[3] for b in boxes)
    bottom = min(b[2] for b in boxes)
    wide = max(b[1] - b[0] for b in boxes)
    k = min((BOX_W - 2 * mx) / wide, (BOX_H - 2 * my) / (top - bottom), most)
    y0 = (BOX_H - (top - bottom) * k) / 2
    out = []
    for picture, b in zip(drawn, boxes):
        x0 = BOX_W / 2 - (b[0] + b[1]) / 2 * k

        def place(s):
            placed = [(x0 + x * k, y0 + (top - y) * k) for x, y in s]
            if is_dot(s):
                placed = [((placed[0][0] + placed[1][0]) / 2,
                           (placed[0][1] + placed[1][1]) / 2)]
            return [(round(x), round(y)) for x, y in thin(placed)]
        out.append(tuple([place(s) for s in part] for part in picture))
    return out


def matras():
    """(sounds, notes, pictures): six steps for each matra, taught by where it
    stands. Meet the vowel it is short for; write only the matra, on a letter
    that stands there; write all of it; then the matra on three more letters."""
    sounds, notes, kinds, meets, others = [], [], [], [], []
    for _, row in H.MATRA_ORDER:
        for m in row.split():
            ka, on = "क", H.MATRA_ON[m].split()
            sounds += ["ka + %s = %s" % (H.MATRA_SOUNDS[m], H.say(ka, m))] + [H.say(ka, m)] * 2
            sounds += [H.say(c, m) for c in on]
            notes += ["%s + %s" % (ka, H.MATRA_VOWEL[m]), ka + m + ", the matra", ka + m]
            notes += [c + m + ", the matra" for c in on]
            kinds += [meets] + [others] * 5
            meets.append(H.meet(ka, m))
            others += [H.on_letter(ka, m), written(ka + m)] + [H.on_letter(c, m) for c in on]
    meets_at, others_at = iter(lay_out(meets)), iter(lay_out(others))
    return sounds, notes, [next(meets_at if k is meets else others_at) for k in kinds]


def rows():
    """The barakhadi: [(letter's place among the consonants, letter, matras,
    pictures)], one scale a row."""
    consonants = [c for _, r in H.ROWS for c in r.split()]
    return [(n, c, H.row(c), lay_out([written(c + m) for m in H.row(c)]))
            for n, c in enumerate(consonants) if c not in H.NO_ROW]


def check_room(note, strokes, spacing):
    dots = sum(int(sum(math.dist(p, q) for p, q in zip(s, s[1:])) / spacing) + 2 for s in strokes)
    if len(strokes) > MAX_STROKES or dots > MAX_POINTS:
        sys.exit("%s: %d strokes and %d dots, the tracer holds %d and %d"
                 % (note, len(strokes), dots, MAX_STROKES, MAX_POINTS))


def words():
    """(sounds, meanings, notes, pictures). Each word is as large as the canvas
    lets it be: at one size for all, four letters would set it for two."""
    said = H.WORDS_PLAIN + H.WORDS_MATRA
    return ([w[1] for w in said], [w[2] for w in said], [w[0] for w in said],
            [lay_out([written(w[0])], WORD_MARGIN, WORD_MARGIN, WORD_MOST)[0] for w in said])


def the_word_word():
    """The word for "word", for the fourth tab. Its middle letter has lost its
    upright and leans on the next, which nothing traced here does yet."""
    sha, wide = H.write("श")
    ba, _ = H.write("ब")
    da, rest = H.write("द")
    bowl, slant = ba[0][0], ba[2][0]
    at = wide + 330
    out = [s for s, _ in sha[:-1]]
    out += [[(x + wide - 20, y) for x, y in s] for s in (bowl, slant)]
    out += [[(x + at, y) for x, y in s] for s, _ in da[:-1]]
    return out + [[(0, H.LINE_Y), (at + rest, H.LINE_Y)]]


def tab(letters):
    """Letters side by side about (0, 0), in tenths of a pixel."""
    strokes, x = [], 0
    for text in letters:
        got, wide = H.write(text)
        strokes += [[(px + x, py) for px, py in s] for s, _ in got]
        x += wide + 170
    return picture(strokes)


def picture(strokes):
    a, b, c, d = extent(strokes)
    k = min(TAB_W / (b - a), TAB_H / (d - c))
    return [[(round((px - (a + b) / 2) * k), round(((c + d) / 2 - py) * k))
             for px, py in thin(s, 6 / k * 0.5)] for s in strokes]


def tables():
    consonants = [c for _, row in H.ROWS for c in row.split()]
    vowels = H.VOWELS.split()
    out = []
    for kind, texts, first in (("VOWEL", vowels, "अ आ"), ("CONSONANT", consonants, "")):
        out.append((kind, [H.SOUNDS[t] for t in texts], texts,
                    lay_out([written(t) for t in texts]), first and tab(first.split()), SPACING))
    sounds, notes, pictures = matras()
    out.append(("MATRA", sounds, notes, pictures, tab(["का", "कि"]), MATRA_SPACING))
    sounds, _, notes, pictures = words()
    out.append(("WORD", sounds, notes, pictures, picture(the_word_word()), WORD_SPACING))
    for kind, _, notes, pictures, _, spacing in out:
        for note, (mine, _) in zip(notes, pictures):
            check_room(note, mine, spacing)
    return out


def quote(points):
    return ", ".join("%d,%d" % p for p in points)


def render():
    head, body = [], []
    glyphs, pale, first = [], [], 0
    counts, names, tabs = [], [], []
    body.append("namespace {\n")

    def strokes_of(name, strokes, note):
        body.append("/* %s */" % note)
        for i, s in enumerate(strokes):
            if len(s) > 255:
                sys.exit("%s: a stroke of %d points" % (note, len(s)))
            body.append("constexpr int16_t %s_%d[] = {%s};" % (name, i + 1, quote(s)))
        body.append("constexpr LetterTracer::Stroke %s[] = {%s};" % (
            name, ", ".join("{%s_%d, %d}" % (name, i + 1, len(s))
                            for i, s in enumerate(strokes))))

    for kind, sounds, notes, pictures, tab_shows, _ in tables():
        for n, (sound, text, (strokes, rest)) in enumerate(zip(sounds, notes, pictures)):
            name = "%s%d" % (kind[0], n + 1)
            strokes_of(name, strokes, "%s  %s" % (text, sound))
            if rest:
                strokes_of("P" + name, rest, "and what stands there")
            if kind == "MATRA":
                pale.append("    {' ', %s, %d}," % ("P" + name if rest else "nullptr", len(rest)))
            glyphs.append("    {'%s', %s, %d},   // %s" % (sound[0], name, len(strokes), text))
        if kind == "WORD":     # the barakhadi's tab stands before the words'
            shows = tab(["क", "कः"])
            strokes_of("TAB_ROW", shows, "the tab")
            tabs.append("    {' ', TAB_ROW, %d}," % len(shows))
        if tab_shows:
            strokes_of("TAB_" + kind, tab_shows, "the tab")
            tabs.append("    {' ', TAB_%s, %d}," % (kind, len(tab_shows)))
        counts.append((kind, first, len(sounds)))
        names.append((kind, sounds))
        first += len(sounds)
    signs, row_table, said, adds, spelled = [], [], [], [], {}
    for at, letter, on, pictures in rows():
        row_table.append("    {%d, %d, %d}," % (len(signs), len(on), at))
        for m, (strokes, _) in zip(on, pictures):
            name = "R%d" % (len(signs) + 1)
            check_room(letter + m, strokes, ROW_SPACING)
            strokes_of(name, strokes, "%s  %s" % (letter + m, H.say(letter, m) if m else H.SOUNDS[letter]))
            signs.append("    {' ', %s, %d},   // %s" % (name, len(strokes), letter + m))
            # Of their own: "to" and "me" are words elsewhere. And the ri sign
            # apart from the others (LetterTracer::syllable()): ta with it is
            # read tri, and so is tra with i.
            of = "a Hindi syllable with ri" if m == "ृ" else "a Hindi syllable"
            said.append('Lang::keyOf("%s", "%s")' % (of, H.say(letter, m)) if m else 'Lang::key("%s")' % H.SOUNDS[letter])
            if spelled.setdefault(said[-1], letter + m) != letter + m:
                sys.exit("%s and %s have one key, %s: a language that spells them apart cannot"
                         % (spelled[said[-1]], letter + m, said[-1]))
            adds.append('Lang::key("%s")' % H.MATRA_SOUNDS[m] if m else "nullptr")
    body.append("\n}   // namespace\n")
    body.append("const LetterTracer::Glyph LIKHO_ROW_GLYPHS[] = {\n%s\n};\n" % "\n".join(signs))
    body.append("const LikhoRow LIKHO_ROWS[] = {\n%s\n};\n" % "\n".join(row_table))
    body.append("const char* const LIKHO_ROW_SOUNDS[] = {\n    %s,\n};\n" % ",\n    ".join(
        ", ".join(said[i:i + 2]) for i in range(0, len(said), 2)))
    body.append("const char* const LIKHO_ROW_ADDS[] = {\n    %s,\n};\n" % ",\n    ".join(
        ", ".join(adds[i:i + 6]) for i in range(0, len(adds), 6)))
    body.append("const LetterTracer::Glyph LIKHO_GLYPHS[] = {\n%s\n};\n" % "\n".join(glyphs))
    body.append("const LetterTracer::Glyph LIKHO_MATRA_PALE[] = {\n%s\n};\n" % "\n".join(pale))
    body.append("const LetterTracer::Glyph LIKHO_TABS[%d] = {\n%s\n};\n" % (len(tabs), "\n".join(tabs)))
    # The vowels and the consonants are one tab, so their readings are one list.
    names = [("LETTER", names[0][1] + names[1][1])] + names[2:]
    for kind, sounds in names:
        lines = [", ".join('Lang::key("%s")' % s for s in sounds[i:i + 5]) for i in range(0, len(sounds), 5)]
        body.append("const char* const LIKHO_%s_SOUNDS[] = {\n    %s,\n};\n" % (kind, ",\n    ".join(lines)))
    # Keys of their own: Animals has "duck" to go inside a sentence, which in
    # French is "du canard".
    means = ['Lang::keyOf("a word to write", "%s")' % m for m in words()[1]]
    body.append("const char* const LIKHO_WORD_MEANINGS[] = {\n    %s,\n};\n" % ",\n    ".join(
        ", ".join(means[i:i + 2]) for i in range(0, len(means), 2)))

    head.append("#pragma once\n")
    head.append("/* GENERATED by tools/gen_likho_glyphs.py from tools/hindi_strokes.py -- do\n"
                " * not edit. Hindi's letters as the lines a pen makes, in the order and the\n"
                " * direction they are written in; the line on top is last,\n"
                " * but for the dot below two of them. */\n")
    head.append('#include "LetterTracer.h"\n')
    head.append("/* The box the letters lie in, ten units a pixel of the narrowest canvas. */")
    head.append("constexpr int16_t LIKHO_COORD_W = %d;" % BOX_W)
    head.append("constexpr int16_t LIKHO_COORD_H = %d;\n" % BOX_H)
    head.append("/* How far apart the dots stand, in the same units. Closer than Trace's 20")
    head.append(" * pixels: at that a small loop had three dots. */")
    head.append("constexpr uint8_t LIKHO_SPACING = %d;" % SPACING)
    head.append("constexpr uint8_t LIKHO_MATRA_SPACING = %d;" % MATRA_SPACING)
    head.append("constexpr uint8_t LIKHO_WORD_SPACING = %d;" % WORD_SPACING)
    head.append("constexpr uint8_t LIKHO_ROW_SPACING = %d;" % ROW_SPACING)
    head.append("/* The screens one matra has: see LikhoGame.h. */")
    head.append("constexpr uint8_t LIKHO_MATRA_STEPS = 6;\n")
    for kind, at, count in counts:
        head.append("constexpr uint8_t LIKHO_%s_FIRST = %d;" % (kind, at))
        head.append("constexpr uint8_t LIKHO_%s_COUNT = %d;" % (kind, count))
    head.append("constexpr uint8_t LIKHO_GLYPH_COUNT = %d;\n" % first)
    head.append("extern const LetterTracer::Glyph LIKHO_GLYPHS[];")
    head.append("/* The barakhadi: a row a letter, the letter alone and then with each matra")
    head.append(" * Hindi writes on it. `letter` is its place among the consonants. */")
    head.append("struct LikhoRow {\n    uint16_t first;\n    uint8_t count;\n    uint8_t letter;\n};")
    head.append("constexpr uint8_t LIKHO_ROW_COUNT = %d;" % len(row_table))
    head.append("constexpr uint16_t LIKHO_SIGN_COUNT = %d;" % len(signs))
    head.append("extern const LikhoRow LIKHO_ROWS[];")
    head.append("extern const LetterTracer::Glyph LIKHO_ROW_GLYPHS[];")
    head.append("/* How each is read whole, and the matra that made it: null for the letter. */")
    head.append("extern const char* const LIKHO_ROW_SOUNDS[];")
    head.append("extern const char* const LIKHO_ROW_ADDS[];")
    head.append("/* What stands there already while a matra is written, one for each of them. */")
    head.append("extern const LetterTracer::Glyph LIKHO_MATRA_PALE[];")
    head.append("/* What each tab shows: its first letters about (0, 0), ten units a pixel. */")
    head.append("extern const LetterTracer::Glyph LIKHO_TABS[%d];" % len(tabs))
    head.append("/* How each letter is read, spelled for English. Translated as it is drawn, so\n * that each language spells it its own way. */")
    for kind, _ in names:
        head.append("extern const char* const LIKHO_%s_SOUNDS[];" % kind)
    head.append("/* What each word means, to be translated as it is drawn. */")
    head.append("extern const char* const LIKHO_WORD_MEANINGS[];")
    head.append("/* The words without a matra come first. */")
    head.append("constexpr uint8_t LIKHO_PLAIN_WORDS = %d;" % len(H.WORDS_PLAIN))
    return {
        OUT + ".h": header_for(".h") + "\n" + "\n".join(head) + "\n",
        OUT + ".cpp": header_for(".cpp") + '\n/* GENERATED by tools/gen_likho_glyphs.py -- do not edit. */\n\n'
                      '#include "LikhoGlyphData.h"\n\n#include "ui/Lang.h"\n\n' + "\n".join(body),
    }


def icon():
    """क in the launcher icon's own pixels, within 16 of its middle."""
    strokes = [s for s, _ in H.write("क")[0]]
    a, b, c, d = extent(strokes)
    k = 32 / max(b - a, d - c)
    for s in strokes:
        print("{%s}," % ", ".join("{%d, %d}" % (round((x - (a + b) / 2) * k), round(((c + d) / 2 - y) * k))
                                  for x, y in thin(s, 14)))


def main():
    if "--icon" in sys.argv:
        return icon()
    stale = []
    for path, text in render().items():
        have = open(path, encoding="utf-8").read() if os.path.isfile(path) else None
        if have == text:
            continue
        stale.append(os.path.relpath(path, ROOT))
        if "--check" not in sys.argv:
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
    if "--check" in sys.argv and stale:
        sys.exit("out of date: %s -- run python tools/gen_likho_glyphs.py" % ", ".join(stale))
    print("gen_likho_glyphs: %s" % (", ".join(stale) + " written" if stale else "up to date"))


if __name__ == "__main__":
    main()
