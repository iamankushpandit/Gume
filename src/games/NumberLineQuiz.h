// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "NumberLineCourse.h"
#include "engine/QuizQuestion.h"

/* Number Line's provider (engine/QuizQuestion.h), and the line with its frog
 * and hops that its own screen and Mix Bag both draw (NumberLineQuiz.cpp). */
namespace NumberLineQuiz {

/* Where a line goes and how large everything on it is. */
struct Sizes {
    int16_t lineY;                  // the line itself
    int16_t lineX0, lineSpan;       // where lo and hi sit
    int16_t arcH;                   // how high a hop rises
    int16_t frogR, frogDy;          // the frog, and how far above the line
};

/** How many hops are drawn: two through ten, else the count. */
uint8_t arcs(const NumberLineCourse::Question& q);
/** The line, its ticks and labels, the first `step` hops and the frog.
 *  `solved` rings the ten a number is nearest. */
void drawLine(Ui::Renderer& tft, const Sizes& l, const NumberLineCourse::Question& q, uint8_t step, bool solved,
              uint16_t ground);

/* a: the item, which decides the whole question but its options. */
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace NLC = NumberLineCourse;
    NLC::Question c;
    const uint16_t item = Quiz::pick(s, NLC::poolSize(level));
    if (!NLC::make(level, item, Quiz::stir(s), c)) return false;
    Quiz::put(q.text, c.watchFirst                 ? say.tr("Where did the frog land?")
                      : c.ask == NLC::Ask::Hops    ? say.tr("How many hops to the ring?")
                      : c.ask == NLC::Ask::Nearest ? say.tr("Which ten is it nearest?")
                                                   : say.tr("Where will the frog land?"));
    c.text(q.large, sizeof(q.large), say.tr);
    q.pictured = q.wide = true;
    q.a = item;
    return Quiz::numbers(c, q);
}

}   // namespace NumberLineQuiz
