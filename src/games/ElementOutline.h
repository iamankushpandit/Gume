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
 * The outline a gas and a liquid wear on the Explore chart (issue 192), as
 * strokes inside a square's own box. Pure C++, held by
 * test/host/element_atom_test.cpp.
 *
 * Told apart by shape, never by colour: a gas fills whatever it is in, so its
 * frame goes all the way round; a liquid lies in the bottom of a cup, so its
 * frame is open at the top. A solid has none, being most of the chart.
 *
 * The frame stands a pixel in from the square's edge. On the edge it would be
 * a dark line beside the dark gutter, which reads as a smaller square and not
 * as a frame. It gives way to the writing: `Keep` says which corner the
 * atomic number has, and between which rows a side would touch the symbol.
 */
namespace ElementOutline {

enum class Shape : uint8_t { None, Gas, Liquid };

struct Stroke { int16_t x, y, w, h; };

/* What the frame leaves alone, in the box's own pixels: a corner `cornerW` by
 * `cornerH` at the top left, and the sides from row `from` up to `to`. */
struct Keep { int16_t cornerW, cornerH, from, to; };

constexpr uint8_t MAX_STROKES = 6;

/* How far in from the edge, and how thick, where the canvas is drawn `scale`
 * times its size. */
constexpr int16_t atLeastOne(float v) { return v < 1.5f ? 1 : static_cast<int16_t>(v + 0.5f); }
constexpr int16_t inset(float scale) { return atLeastOne(scale * 0.55f); }
constexpr int16_t thickness(float scale) { return atLeastOne(scale * 0.5f); }

/** The strokes of `shape` in a box `w` by `h`; how many there are. */
inline uint8_t strokes(Shape shape, int16_t w, int16_t h, int16_t in, int16_t thick,
                       const Keep& keep, Stroke (&out)[MAX_STROKES]) {
    if (shape == Shape::None) return 0;
    uint8_t n = 0;
    const auto add = [&](int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
        if (x1 > x0 && y1 > y0) {
            out[n++] = Stroke{x0, y0, static_cast<int16_t>(x1 - x0), static_cast<int16_t>(y1 - y0)};
        }
    };
    const int16_t left = in, right = static_cast<int16_t>(w - in);
    const int16_t top = in, bottom = static_cast<int16_t>(h - in);
    const int16_t foot = static_cast<int16_t>(bottom - thick);
    const auto side = [&](int16_t x, int16_t from) {
        const int16_t x1 = static_cast<int16_t>(x + thick);
        if (keep.to <= keep.from) {
            add(x, from, x1, foot);
            return;
        }
        add(x, from, x1, keep.from < foot ? keep.from : foot);
        add(x, from > keep.to ? from : keep.to, x1, foot);
    };
    const bool gas = shape == Shape::Gas;
    const int16_t rim = gas ? top : static_cast<int16_t>(h * 2 / 5);
    if (gas) {
        add(keep.cornerW > left ? keep.cornerW : left, top, right, static_cast<int16_t>(top + thick));
    }
    side(left, keep.cornerH > rim ? keep.cornerH : rim);
    side(static_cast<int16_t>(right - thick), gas ? static_cast<int16_t>(top + thick) : rim);
    add(left, foot, right, bottom);
    return n;
}

}  // namespace ElementOutline
