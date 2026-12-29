// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Which size a button's label takes so that it is whole (issue 194).
 *
 * Human Body chose font 2 for "Part with a job" because it was at most the
 * button's width less 10, and Ui::drawButton() then cut it to the width less
 * 12: on the 2.8-inch board the answer read "Part with a j". Every quiz had
 * a measure of its own and the button had another, so the one place that
 * says what a label takes is here, and drawButton() is its only caller on
 * the panel. A game passes the size it would like; this answers the size
 * and the lines that hold the label whole, in this order:
 *
 *   the size asked for, on one line;
 *   from Display, Text on one line;
 *   Text on two lines, where the button is tall enough for two;
 *   Caption on one line, then on two;
 *   then the two sizes on two lines again without the room a tall language
 *     asks for, for a label with none of its letters: an English word's
 *     meaning on a Hindi screen.
 *
 * Text wraps before it shrinks, which is the type scale's rule (src/ui/
 * CLAUDE.md, "Type"); a label is a word or two, never a sentence, so Caption
 * is allowed it as the last way to keep it whole. Only when none of those
 * holds it is it cut, and test/host/answers_whole_test.cpp fails on any
 * answer a course can deal that gets that far.
 *
 * Pure: the caller hands in how wide a stretch of text is and how tall a
 * line is at a font, so the host test measures with the boards' own glyph
 * advances. Two lines are split where the longer line is shortest: at a
 * space, which is not drawn, or after a hyphen, which stays on the first
 * line -- "Saint-Vincent-et-les-Grenadines" has no space at all. Both are
 * found by character (LangText::next()), never by byte. */

#include <cstddef>
#include <cstdint>

#include "LangText.h"

namespace ButtonText {

/* The room a label has: the button's width less this. drawButton()'s own,
 * kept since the bevel and the corners take that much. */
constexpr int16_t INSET = 12;
/* Two lines need this much of the button's height beyond the lines. */
constexpr int16_t TWO_LINE_MARGIN = 4;

struct Fit {
    uint8_t font = 2;
    /* 1 or 2. */
    uint8_t lines = 1;
    /* Where the second line starts, in bytes. 0 on one line. */
    size_t breakAt = 0;
    /* How many bytes the first line draws: breakAt less the space, or
     * breakAt itself after a hyphen. */
    size_t firstEnd = 0;
    /* Two lines at the font's own cell, whatever the language: see plain. */
    bool plain = false;
    /* False only when no size held the label whole: the caller cuts it. */
    bool whole = true;
};

/* The step from one line to the next at a font: its cell, which already has
 * rows clear above and below the letters, or the language's taller line
 * where that is more. So two lines of Text take 32 rows, and a quiz's
 * 38-row answer button holds them: Text wraps there before it shrinks. */
template <class LineHeight>
int16_t lineStep(uint8_t font, LineHeight lineHeight) {
    const int16_t cell = static_cast<int16_t>(font == 1 ? 8 : (font == 2 ? 16 : 26));
    const int16_t tall = lineHeight(font);
    return static_cast<int16_t>(tall > cell ? tall : cell);
}

/* No language's extra rows: lineStep() is then the cell alone. */
inline int16_t cellOnly(uint8_t) { return 0; }

/* Whether two lines at `font` hold the label, and where the second starts. */
template <class Width>
bool fitsTwo(const char* label, size_t length, int16_t room, uint8_t font, Width width,
             size_t& breakAt, size_t& firstEnd) {
    int16_t best = -1;
    const char* p = label;
    const char* end = label + length;
    while (p < end) {
        const char* at = p;
        const uint16_t c = LangText::next(p);
        if (c == 0) break;
        if ((c != ' ' && c != '-') || at == label) continue;
        const size_t first = static_cast<size_t>((c == '-' ? p : at) - label);
        const size_t second = static_cast<size_t>(p - label);
        if (second >= length) continue;
        const int16_t a = width(label, first, font);
        const int16_t b = width(label + second, length - second, font);
        const int16_t wider = a > b ? a : b;
        if (wider <= room && (best < 0 || wider < best)) {
            best = wider;
            breakAt = second;
            firstEnd = first;
        }
    }
    return best >= 0;
}

/* width(text, bytes, font) -> pixels; lineHeight(font) -> rows. */
template <class Width, class LineHeight>
Fit choose(const char* label, int16_t w, int16_t h, uint8_t font, Width width,
           LineHeight lineHeight) {
    Fit fit;
    size_t length = 0;
    while (label[length] != '\0') ++length;
    const int16_t room = static_cast<int16_t>(w - INSET);

    if (width(label, length, font) <= room) {
        fit.font = font;
        return fit;
    }
    static const uint8_t STEPS[] = {2, 1};
    for (uint8_t i = 0; i < 2; ++i) {
        const uint8_t f = STEPS[i];
        if (f > font) continue;
        fit.font = f;
        fit.lines = 1;
        fit.breakAt = 0;
        fit.firstEnd = 0;
        if (f != font && width(label, length, f) <= room) return fit;
        if (h >= 2 * lineStep(f, lineHeight) + TWO_LINE_MARGIN &&
            fitsTwo(label, length, room, f, width, fit.breakAt, fit.firstEnd)) {
            fit.lines = 2;
            return fit;
        }
    }
    if (LangText::plain(label)) {
        for (uint8_t i = 0; i < 2; ++i) {
            fit.font = STEPS[i];
            if (fit.font <= font && h >= 2 * lineStep(fit.font, cellOnly) + TWO_LINE_MARGIN &&
                fitsTwo(label, length, room, fit.font, width, fit.breakAt, fit.firstEnd)) {
                fit.lines = 2;
                fit.plain = true;
                return fit;
            }
        }
    }
    fit.font = 1;
    fit.lines = 1;
    fit.breakAt = 0;
    fit.firstEnd = 0;
    fit.whole = false;
    return fit;
}

}   // namespace ButtonText
