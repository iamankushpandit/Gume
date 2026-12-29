// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ColorMixCourse.h"
#include "engine/QuizQuestion.h"

/* Color Mix's provider (engine/QuizQuestion.h). */
namespace ColorMixQuiz {

/* The two swatches with their names, and the sign between them. */
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    ColorMixCourse::Question c;
    const uint16_t item = Quiz::pick(s, ColorMixCourse::poolSize(level));
    if (!ColorMixCourse::make(level, item, Quiz::stir(s), c)) return false;
    Quiz::put(q.text, c.prompt(say.tr));
    for (uint8_t i = 0; i < 4; ++i) Quiz::put(q.options[i], say.colour(c.options[i]));
    q.pictured = q.wide = true;
    q.a = c.left;
    q.b = c.right;
    q.c = c.backwards ? 1 : 0;
    Quiz::answerFirst(q, c.correct);
    return true;
}

}   // namespace ColorMixQuiz
