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

/*
 * What Elements' Explore chart says without a press (issue 192): a line round
 * each family's area, and a mark in the squares that are a gas or a liquid.
 * Pure C++, held by test/host/element_atom_test.cpp.
 *
 * The lines stand in the gaps between the squares, so no square is smaller
 * and no letter is touched. A gas's corner is folded over and a liquid
 * lies in waves along the foot: told apart by shape and place, never by colour, and whole
 * on a square of 16 pixels, where a frame was broken by the symbol. A solid
 * has none, being most of the chart.
 */
namespace ElementMarks {

enum class Shape : uint8_t { None, Gas, Liquid };

constexpr int16_t rounded(float v) { return static_cast<int16_t>(v + 0.5f); }

/** Whether pixel (x, y) of a square `w` by `h` is in `shape`'s mark, on a
 *  panel where the canvas is drawn `scale` times its size. A gas's is the
 *  folded corner, a liquid's a pool along the foot with three waves on it. */
constexpr bool covers(Shape shape, int16_t x, int16_t y, int16_t w, int16_t h, float scale) {
    if (shape == Shape::Gas) return y >= 0 && x < w && x - y >= w - rounded(scale * 5.0f);
    if (shape != Shape::Liquid) return false;
    const float along = (x + 0.5f) * 3.0f / w;
    const float in = along - static_cast<int16_t>(along);   // 0 to 1 over a wave
    const float crest = in < 0.5f ? 2.0f * in : 2.0f - 2.0f * in;
    return y < h && h - y <= rounded(scale * (0.9f + 1.4f * crest));
}
/** The rows a mark may be in, counted from its own edge of the square. */
constexpr int16_t depth(Shape shape, float scale) {
    return shape == Shape::Gas ? rounded(scale * 5.0f) : shape == Shape::Liquid ? rounded(scale * 2.3f) : 0;
}

/* The families of a square and the eight round it, NOBODY where there is no
 * square, [row][col] with the square itself at [1][1]. */
constexpr uint8_t NOBODY = 0xFF;
struct Around { uint8_t at[3][3]; };

enum Edge : uint8_t { TOP = 1, RIGHT = 2, BOTTOM = 4, LEFT = 8 };

/** The sides of the square with another family, or nobody, across them. */
constexpr uint8_t edges(const Around& a) {
    return static_cast<uint8_t>((a.at[0][1] != a.at[1][1] ? TOP : 0) | (a.at[1][2] != a.at[1][1] ? RIGHT : 0) |
                                (a.at[2][1] != a.at[1][1] ? BOTTOM : 0) | (a.at[1][0] != a.at[1][1] ? LEFT : 0));
}

/** Whether a line passes the corner between the square and the three across
 *  it, `dx` and `dy` each 0 (left, top) or 1: every one of the four works out
 *  the same answer, so a corner is whole whichever was drawn last. */
constexpr bool corner(const Around& a, uint8_t dx, uint8_t dy) {
    return !(a.at[dy][dx] == a.at[dy][dx + 1] && a.at[dy + 1][dx] == a.at[dy + 1][dx + 1] &&
             a.at[dy][dx] == a.at[dy + 1][dx]);
}

/* The whole chart for a full paint: the family at every place, NOBODY round
 * the outside and in a row of its own between the chart and the two rows
 * lifted out below it, so a line never crosses from one to the other. */
constexpr uint8_t GRID_ROWS = 12;
constexpr uint8_t GRID_COLS = 20;
struct Grid { uint8_t at[GRID_ROWS][GRID_COLS]; };
constexpr uint8_t gridRow(uint8_t row) { return static_cast<uint8_t>(row <= 7 ? row : row + 1); }

/** Every line of the chart once, a straight run as one piece:
 *  `draw(down, gap, first, last)` is the line in the gap after column `gap`
 *  (`down`) or after row `gap`, along places `first` to `last` of it. Taken
 *  from the gap before `first` to the end of the line in the gap after
 *  `last`, a run closes both its corners. */
template <typename Draw>
void lines(const Grid& g, Draw draw) {
    for (uint8_t down = 0; down < 2; ++down) {
        const uint8_t gaps = static_cast<uint8_t>((down ? GRID_COLS : GRID_ROWS) - 1);
        const uint8_t places = down ? GRID_ROWS : GRID_COLS;
        for (uint8_t gap = 0; gap < gaps; ++gap) {
            uint8_t first = 0;   // 0: no run open; the outside has no line along it
            for (uint8_t i = 1; i < places; ++i) {
                const bool on = down ? g.at[i][gap] != g.at[i][gap + 1] : g.at[gap][i] != g.at[gap + 1][i];
                if (on && first == 0) first = i;
                if (!on && first != 0) {
                    draw(down != 0, gap, first, static_cast<uint8_t>(i - 1));
                    first = 0;
                }
            }
        }
    }
}

}  // namespace ElementMarks
