// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: how a found word's pictures come out, like a scratch card's.
 * Box after box along the word, in the order it is read, the letter is rubbed
 * away in a few strokes and the picture under it shows; all of them out, they
 * stay a while; then the letters come back. Pure: when a stroke is due and
 * which pixels it takes, for the game and test/host/word_search_pictures_test.cpp
 * alike. */

#include <stdint.h>

namespace WordSearch {

/* A word's own cells, in the order it is read, whichever of the eight ways
 * it runs: the first, how far on the next is, and how many. A cell is its row
 * times `cols` and its column, as the game numbers them. */
struct Run {
    uint8_t first;
    int8_t step;
    uint8_t boxes;
    uint8_t cell(uint8_t i) const { return static_cast<uint8_t>(first + i * step); }
};
constexpr int8_t sign(int v) { return static_cast<int8_t>((v > 0) - (v < 0)); }
constexpr Run runOf(uint8_t from, uint8_t to, uint8_t cols) {
    const int8_t step = static_cast<int8_t>(sign(to / cols - from / cols) * cols + sign(to % cols - from % cols));
    return {from, step, static_cast<uint8_t>(step == 0 ? 1 : (to - from) / step + 1)};
}

/* The word turns green first, and is seen to. */
constexpr uint32_t SCRATCH_AFTER_MS = 220;
constexpr uint32_t STROKE_MS = 45;
constexpr uint8_t STROKES = 5;             // to a box
constexpr uint32_t ENJOY_MS = 2400;        // all of them out

constexpr uint32_t scratchedAt(uint8_t boxes) {
    return SCRATCH_AFTER_MS + (boxes * STROKES - 1u) * STROKE_MS;
}
/* Strokes made by now, over the whole word. */
constexpr uint8_t strokesDue(uint32_t ran, uint8_t boxes) {
    return ran < SCRATCH_AFTER_MS     ? 0
           : ran >= scratchedAt(boxes) ? static_cast<uint8_t>(boxes * STROKES)
                                       : static_cast<uint8_t>(1 + (ran - SCRATCH_AFTER_MS) / STROKE_MS);
}

/* Where row `y` of a box `w` by `h` is once `strokes` have been made: rubbed
 * clean from its left edge up to here. A slanting line, and a ragged one, as
 * a coin leaves it; each stroke takes what lies between two of them, so no
 * pixel is painted twice. */
constexpr int16_t scratchedTo(uint8_t strokes, int16_t y, int16_t w, int16_t h) {
    if (strokes == 0) return 0;
    if (strokes >= STROKES) return w;
    constexpr int8_t RAGGED[8] = {0, 2, 1, -1, 1, -2, 0, -1};     // twentieths of the box
    const int32_t lean = w / 2;
    const int32_t at = strokes * (w + lean) / STROKES - y * lean / h + RAGGED[(y * 10 / h + strokes * 3) & 7] * w / 20;
    return static_cast<int16_t>(at < 0 ? 0 : at > w ? w : at);
}

}  // namespace WordSearch
