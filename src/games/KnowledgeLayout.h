// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The layout of Space, Botany and Animals: counters, the question's box, a
 * strip for the prompt or what is said of the answer, four answers. One
 * function for the three, so a row moved in one of them is moved in all and
 * the image carries it once.
 *
 * Lying down the answers are the four rects Math uses. Upright they are four
 * full-width rows: 34 tall under three lines of Caption, or, for a game whose
 * fact is Text there (Space), 30 tall with more room above them. In a language
 * with tall letters the numbers are TallNote.h's. */

#include "TallNote.h"
#include "ui/Lang.h"
#include "ui/Ui.h"

namespace KnowledgeLayout {

struct Layout {
    int16_t panelX, panelY, panelW, panelH;   // the question panel
    int16_t buttonX, buttonTop, buttonW, buttonH;
    uint8_t cols;                             // answers per row
    int16_t colStep, rowStep;
    int16_t noteX;                            // the strip between panel and answers
    uint8_t factLines;                        // lines the fact may take there
    uint8_t factType;                         // and the role it is set in
    int16_t headerW;                          // each half of the counters
    bool centreNote;                          // the note centred in its strip, or at its top
};

/* `upright` is the role of the fact when the canvas is held upright. */
constexpr Layout layoutFor(int16_t w, int16_t h, bool tall, uint8_t upright) {
    if (h > w) {
        const bool low = tall || upright == Ui::Type::Text;
        return Layout{12, 66, static_cast<int16_t>(w - 24), 62,
                      12, low ? TallNote::PORT_TOP : int16_t{168}, static_cast<int16_t>(w - 24),
                      low ? TallNote::PORT_H : int16_t{34}, 1, 0, low ? TallNote::PORT_STEP : int16_t{38},
                      12, 3, upright, static_cast<int16_t>(w / 2 - 10), true};
    }
    return Layout{20, 66, 280, tall ? TallNote::LAND_PANEL_H : int16_t{58},
                  18, tall ? TallNote::LAND_TOP : int16_t{144}, 132, 38, 2, 152,
                  tall ? TallNote::LAND_STEP : int16_t{46},
                  14, 2, Ui::Type::Caption, 150, tall};
}

/* The layout for the canvas and the language of now. Not inlined: fifteen
 * callers, on a board with no flash to spare. */
__attribute__((noinline)) inline Layout layoutNow(int16_t w, int16_t h, uint8_t upright) {
    return layoutFor(w, h, Lang::tall(), upright);
}

/* The counters' clear rect ends two rows above the question panel. It was
 * a typed-in 36 rows from y=33, which reached y=68 while the panel starts
 * at y=66: every answer redrew the counters and took the top of the panel
 * with them, so the question looked cut off under the header. Level is
 * font 2 at y=35 and Correct font 1 at y=52, 8 rows tall. */
constexpr int16_t HEADER_Y = 33;
constexpr int16_t headerH(const Layout& l) { return static_cast<int16_t>(l.panelY - 2 - HEADER_Y); }
/* The note strip runs from the panel's bottom edge to the first answer, so
 * the panel may not grow downwards without the strip moving -- which is why
 * it is derived rather than typed in twice. */
constexpr int16_t noteTop(const Layout& l) { return static_cast<int16_t>(l.panelY + l.panelH + 1); }
constexpr int16_t noteH(const Layout& l) { return static_cast<int16_t>(l.buttonTop - noteTop(l) - 1); }

/* Rows between a fact's lines: its role's height, plus 2 in Caption and 1 in
 * Text; a language with taller letters has its own line height. */
constexpr int16_t factPitch(uint8_t type, int16_t lineHeight) {
    const int16_t own = static_cast<int16_t>(Ui::Type::height(type) + (type == Ui::Type::Text ? 1 : 2));
    return own > lineHeight ? own : lineHeight;
}
/* Rows a fact of `lines` lines takes, the last of them only its letters. */
constexpr int16_t factRows(uint8_t lines, int16_t pitch, uint8_t type) {
    return static_cast<int16_t>((lines - 1) * pitch + Ui::Type::height(type));
}

/* One canvas in one kind of language: the answers clear of each other and of
 * its foot, and room for the counters, three lines of question in Text, the
 * prompt and the fact. */
constexpr bool holds(int16_t w, int16_t h, bool tall, uint8_t upright) {
    const Layout l = layoutFor(w, h, tall, upright);
    const int16_t lastTop = static_cast<int16_t>(l.buttonTop + (4 / l.cols - 1) * l.rowStep);
    return lastTop + l.buttonH + Ui::BUTTON_SHADOW_DY <= h && l.rowStep >= l.buttonH + Ui::BUTTON_SHADOW_DY &&
           HEADER_Y + headerH(l) >= 52 + 8 && l.panelH >= 3 * 18 && l.factLines <= 3 && noteH(l) >= 16 &&
           noteH(l) >= factRows(l.factLines, factPitch(l.factType, 0), l.factType) &&
           (!tall || noteH(l) >= TallNote::rows(l.factLines));
}
constexpr bool holdsAll(uint8_t upright) {
    return holds(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT, false, upright) &&
           holds(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH, false, upright) &&
           holds(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT, true, upright) &&
           holds(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH, true, upright);
}
static_assert(holdsAll(Ui::Type::Caption) && holdsAll(Ui::Type::Text),
              "an answer, the question or what is said of it has no room");

}   // namespace KnowledgeLayout
