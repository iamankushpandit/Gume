// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include "ui/Ui.h"

/* The Scores app's geometry, shared by its two files (ScoresApp.cpp and
 * ScoresPractice.cpp) so the Practice tab's rows and footer are the other
 * tabs' rows and footer, not a copy of them. */
namespace ScoresLayout {

/* The footer sits a fixed distance off the bottom; rows fill what is left
 * between the tab baseline and it. */
constexpr int16_t ROWS_TOP = 56;
constexpr int16_t FOOTER_H = 32;
constexpr int16_t MARGIN = 8;

/* The widest value this screen draws, measured rather than guessed: the
 * longest is a six-character score like "250pts" at font 2. */
constexpr int16_t VALUE_W = 68;
/* Below this there is no room for a game name beside two numbers. */
constexpr int16_t LABEL_MIN_W = 96;

/* Where the value columns go, derived from the row they sit in.
 *
 * They used to be typed in: x = 244 and x = 306 on the Mine tab, x = 236 and
 * x = 312 on the Device tab. All four are off the right-hand edge of a 240px
 * portrait panel, and TFT_eSPI simply stops drawing at the viewport edge with
 * no mark and no mid-word warning -- so in portrait every score on this
 * screen was cut in half or missing altogether, and the rows carried a game
 * name and blank space. The rows themselves were fine, because rowRect has
 * always been derived from screenW; only the things drawn inside them were
 * not, which is why it looked like a working screen with no numbers on it.
 *
 * The second column is offered only when the row can hold two numbers AND a
 * name. A truncated score is not a smaller score, it is a wrong one, so a
 * narrow panel drops the second column rather than squeezing both. */
struct Columns {
    int16_t firstRight;    // best (Mine) / device best (Device) / accuracy (Practice)
    int16_t secondRight;   // worst (Mine) / holder (Device) / pace (Practice)
    int16_t labelMaxW;
    bool showSecond;
};

inline Columns columns(const Rect& r) {
    Columns c{};
    c.secondRight = static_cast<int16_t>(r.x + r.w - 6);
    c.showSecond = static_cast<int16_t>(r.w - VALUE_W * 2 - 14) >= LABEL_MIN_W;
    c.firstRight = c.showSecond ? static_cast<int16_t>(c.secondRight - VALUE_W) : c.secondRight;
    c.labelMaxW = static_cast<int16_t>(c.firstRight - VALUE_W - (r.x + 8) - 6);
    return c;
}

}  // namespace ScoresLayout
