// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The two screens of the barakhadi that are not the tracer's: every letter to
 * pick from, and the row that was just written. The tabs stay where the tracer
 * has them, so what is left is beside them lying down and under them upright.
 * Pure: test/host/likho_rows_test.cpp holds it for every hand, both ways up. */

#include "LetterTracerLayout.h"

namespace LikhoRowLayout {

struct Screen {
    Rect heading;
    int16_t x, y;                             // the first box of either grid
    int16_t stepX, stepY, w, h;               // the letters to pick from
    uint8_t columns;
    int16_t signStepX, signStepY, signW, signH;   // the signs of a row
    uint8_t signColumns;
    Rect next, letters, again;
};

constexpr Screen screenFor(int16_t w, int16_t h, TracingHand::Hand hand) {
    const LetterTracerLayout::Layout l = LetterTracerLayout::layoutFor(w, h, hand);
    if (h > w) {
        return Screen{Rect{l.copy.x, 36, 120, 46}, 6, 90, 38, 33, 36, 31, 6,
                      57, 43, 55, 41, 4,
                      Rect{6, 264, 228, 28}, Rect{38, 296, 80, 22}, Rect{122, 296, 80, 22}};
    }
    const int16_t x = l.tabX < 100 ? 62 : 4;   // the free side of the tabs
    return Screen{Rect{x, 31, 254, 19}, x, 52, 32, 37, 30, 35, 8,
                  51, 47, 49, 45, 5,
                  Rect{x, 196, 254, 38}, Rect{l.tabX, 168, 52, 22}, Rect{l.tabX, 194, 52, 22}};
}

constexpr Rect letterBox(const Screen& s, uint8_t i) {
    return Rect{static_cast<int16_t>(s.x + i % s.columns * s.stepX),
                static_cast<int16_t>(s.y + i / s.columns * s.stepY), s.w, s.h};
}

constexpr Rect signBox(const Screen& s, uint8_t i) {
    return Rect{static_cast<int16_t>(s.x + i % s.signColumns * s.signStepX),
                static_cast<int16_t>(s.y + i / s.signColumns * s.signStepY), s.signW, s.signH};
}

/* The selector's ring takes three pixels inside a box. What is drawn in one
 * keeps clear of them, so the ring comes off by itself. */
constexpr int16_t INSIDE = 4;

/* Kept free under a letter to pick, for the bar of a row that is written. */
constexpr int16_t MARK = 5;

}   // namespace LikhoRowLayout
