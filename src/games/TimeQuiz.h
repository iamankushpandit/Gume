// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "TimeCourse.h"
#include "engine/QuizQuestion.h"

/* Time's provider (engine/QuizQuestion.h), and the clock face its own screen
 * and Mix Bag both draw (TimeQuiz.cpp). */
namespace TimeQuiz {

/* The face `radius` across from its middle, one ring wider for the old
 * hands. `shown` is minutes past twelve. */
constexpr int16_t RIM = 4;
void drawClock(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint16_t shown, bool minuteMarks);

/* a: minutes past twelve; b: 1 for a mark every minute. */
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace TC = TimeCourse;
    TC::Question c;
    if (TC::numbered(level)) {
        const uint16_t item = Quiz::pick(s, TC::poolSize(level));
        if (!TC::makeNumbered(level, item, Quiz::stir(s), c)) return false;
    } else {
        TC::makeDrawn(level, Quiz::stir(s), c);
    }
    TC::prompt(c, q.text, sizeof(q.text), say.tr);
    for (uint8_t i = 0; i < 4; ++i) TC::format(c.label, c.options[i], q.options[i], Quiz::OPTION_SIZE, say.tr);
    Quiz::answerFirst(q, c.correct);
    q.pictured = true;
    q.a = static_cast<uint16_t>(c.shown);
    q.b = c.minuteMarks ? 1 : 0;
    return true;
}

}   // namespace TimeQuiz
