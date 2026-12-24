// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The little SD card on a card game's tile: this game comes from the card, not
 * from the firmware. The header's card, which says whether one is in, is a
 * sign like the others there: Ui::drawSdSign() (ui/HeaderSigns.h).
 *
 * Lines only, never a fill and an outline of one rectangle: that shape is
 * what the d-pad's selector records as a control (FocusRecorder), and a
 * mark is nothing to press. */

#if GUME_CARD_GAMES

#include <stdint.h>

#include "ui/Renderer.h"

namespace SdMark {

constexpr int16_t W = 9;    // the card, with its corner cut on the top right
constexpr int16_t H = 12;

/* The card with its left top corner at (x, y). */
inline void draw(Ui::Renderer& d, int16_t x, int16_t y, uint16_t ink, uint16_t ground) {
    const int16_t r = static_cast<int16_t>(x + W - 1), b = static_cast<int16_t>(y + H - 1);
    const int16_t cut = 3;
    for (int16_t row = y; row <= b; ++row) {   // the inside, a row at a time
        const int16_t right = static_cast<int16_t>(row < y + cut ? r - (cut - (row - y)) : r);
        d.drawFastHLine(static_cast<int16_t>(x + 1), row, static_cast<int16_t>(right - x - 1),
                        ink);
    }
    d.drawLine(x, y, static_cast<int16_t>(r - cut), y, ink);
    d.drawLine(static_cast<int16_t>(r - cut), y, r, static_cast<int16_t>(y + cut), ink);
    d.drawLine(r, static_cast<int16_t>(y + cut), r, b, ink);
    d.drawLine(x, b, r, b, ink);
    d.drawLine(x, y, x, b, ink);
    for (int16_t cx = static_cast<int16_t>(x + 2); cx <= r - 2; cx += 2) {   // the contacts
        d.drawLine(cx, static_cast<int16_t>(y + 2), cx, static_cast<int16_t>(y + 4), ground);
    }
}

}  // namespace SdMark

#endif  // GUME_CARD_GAMES
