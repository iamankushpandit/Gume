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

}  // namespace ElementMarks
