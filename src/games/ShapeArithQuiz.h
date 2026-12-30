// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ShapeArithCourse.h"
#include "ui/Renderer.h"
#include "engine/QuizQuestion.h"

/* Shape Arith's provider (engine/QuizQuestion.h). The moving picture of its own screen
 * becomes one still: what comes in the second colour, what goes crossed out,
 * what is missing an empty place. */
namespace ShapeArithQuiz {

/* One shape: circle, square, triangle, star. Its own screen's and this. */
void drawShape(Ui::Renderer& tft, uint8_t shape, int16_t cx, int16_t cy, int16_t r, uint16_t color, bool filled);

/* Take a shape off again: all drawShape() paints at that place and size, and
 * nothing past the pixel round it. In cells, whose edges land where the
 * triangle's do: a rectangle's height is rounded by itself, and on a stretched
 * canvas it could end a row short, so a triangle left its foot behind. */
inline void eraseShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint16_t ground) {
    tft.fillCells(cx - r - 1, cy - r - 1, 2 * r + 3, 2 * r + 3, ground);
}

constexpr uint16_t COL_FIRST = 0x24BD;      // blue
constexpr uint16_t COL_SECOND = 0x37F0;     // green
constexpr uint16_t COL_REMOVED = 0xF9EA;    // red, what is taken away

void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace AC = ShapeArithCourse;
    AC::Question c;
    const uint16_t item = Quiz::pick(s, AC::poolSize(level));
    if (!AC::make(level, item, Quiz::stir(s), c)) return false;
    q.pictured = q.wide = true;
    q.kind = static_cast<uint8_t>(c.op);
    q.c = static_cast<uint16_t>(Quiz::stir(s) % 4);     // which shape
    q.a = c.a;
    q.b = c.b;
    if (c.op == AC::Op::Add) {
        Quiz::put(q.text, say.tr("How many in all?"));
    } else if (c.op == AC::Op::TakeAway) {
        Quiz::put(q.text, say.tr("How many are left?"));
    } else {
        Quiz::putf(q.text, say.tr("How many more make %u?"), static_cast<unsigned>(c.whole));
        q.b = c.whole;
    }
    return Quiz::numbers(c, q);
}

}   // namespace ShapeArithQuiz
