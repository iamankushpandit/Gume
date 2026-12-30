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

/* Every rectangle of the Progress app, against the panel it is on, from the
 * foot up: the lines at the foot take what they need, the rows stand on them,
 * and the suggestion has the rest. The smallest panel, 320x240, is the tight
 * one: a game's name and two lines, five subjects and two lines fill it. */
namespace ProgressLayout {

constexpr int16_t MARGIN = 8;
constexpr int16_t HEAD_Y = 33;
constexpr int16_t HEAD_H = 17;
constexpr int16_t TIP_Y = 51;
constexpr int16_t TIP_MOST = 110;    // no taller on a subject's page: words, not a field
constexpr int16_t LINE = 16;
constexpr int16_t BIG = 26;          // the game's name, in Display
constexpr int16_t TURN_W = 40;
constexpr int16_t BACK_W = 60;
constexpr int16_t WHY_W = 28;
constexpr int16_t INDENT = 10;

inline bool tall(int16_t h) { return h >= 300; }
inline int16_t pitch(int16_t h) { return tall(h) ? 25 : 17; }

inline Rect leftRect(int16_t w) { return Rect{MARGIN, HEAD_Y, w, HEAD_H}; }
inline Rect rightRect(int16_t w) {
    return Rect{static_cast<int16_t>(w - MARGIN - TURN_W), HEAD_Y, TURN_W, HEAD_H};
}
/* The question mark, where the foot has no room for what it opens. */
inline Rect whyRect(int16_t w) {
    return Rect{static_cast<int16_t>(rightRect(w).x - 6 - WHY_W), HEAD_Y, WHY_W, HEAD_H};
}
/* A row of `rows`, standing on `foot`. */
inline Rect rowRect(uint8_t row, uint8_t rows, int16_t foot, int16_t w, int16_t h) {
    return Rect{MARGIN, static_cast<int16_t>(foot - 2 - (rows - row) * pitch(h)), static_cast<int16_t>(w - 2 * MARGIN),
                static_cast<int16_t>(pitch(h) - 1)};
}
/* The suggestion, down to `bottom`. */
inline Rect tipRect(int16_t bottom, int16_t w) {
    return Rect{MARGIN, TIP_Y, static_cast<int16_t>(w - 2 * MARGIN), static_cast<int16_t>(bottom - 2 - TIP_Y)};
}

}  // namespace ProgressLayout
