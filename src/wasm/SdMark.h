// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* SPIKE: the little SD card drawn in the launcher header (is a card in the
 * slot?) and on the Apps tile and the Apps list (this game comes from the
 * card, not from the firmware).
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

/* The card's outline with its left (x, y) top corner; `filled` paints the
 * inside too; `crossed` strikes it through, for an empty slot. */
inline void draw(Ui::Renderer& d, int16_t x, int16_t y, uint16_t ink, uint16_t ground, bool filled,
                 bool crossed) {
    const int16_t r = static_cast<int16_t>(x + W - 1), b = static_cast<int16_t>(y + H - 1);
    const int16_t cut = 3;
    for (int16_t row = y; row <= b; ++row) {   // the inside, a row at a time
        const int16_t right = static_cast<int16_t>(row < y + cut ? r - (cut - (row - y)) : r);
        d.drawFastHLine(static_cast<int16_t>(x + 1), row, static_cast<int16_t>(right - x - 1),
                        filled ? ink : ground);
    }
    d.drawLine(x, y, static_cast<int16_t>(r - cut), y, ink);
    d.drawLine(static_cast<int16_t>(r - cut), y, r, static_cast<int16_t>(y + cut), ink);
    d.drawLine(r, static_cast<int16_t>(y + cut), r, b, ink);
    d.drawLine(x, b, r, b, ink);
    d.drawLine(x, y, x, b, ink);
    if (filled) {   // the contacts, in the ground's colour
        for (int16_t cx = static_cast<int16_t>(x + 2); cx <= r - 2; cx += 2) {
            d.drawLine(cx, static_cast<int16_t>(y + 2), cx, static_cast<int16_t>(y + 4), ground);
        }
    }
    if (crossed) {
        d.drawLine(static_cast<int16_t>(x - 1), static_cast<int16_t>(b + 1), static_cast<int16_t>(r + 1),
                   static_cast<int16_t>(y - 1), ink);
    }
}

}  // namespace SdMark

#endif  // GUME_CARD_GAMES
