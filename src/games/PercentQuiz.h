// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "PercentCourse.h"
#include "PieArt.h"
#include "engine/QuizQuestion.h"

/* Percent's provider (engine/QuizQuestion.h). Shading a circle needs its own screen and is
 * not asked here. */
namespace PercentQuiz {

/* The circle, a parts in a hundred of it shaded. */
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace PC = PercentCourse;
    PC::Question c;
    const uint16_t item = Quiz::pick(s, PC::poolSize(level));
    if (!PC::make(level, item, Quiz::stir(s), c) || c.mode == PC::Mode::Shade) return false;
    if (c.mode == PC::Mode::Read) {
        Quiz::put(q.text, say.tr("What percent is shaded?"));
        q.pictured = true;
        q.a = c.percent;
    } else {
        Quiz::put(q.text, say.tr("Work it out"));
        PC::prompt(c, q.large, sizeof(q.large), say.tr);
    }
    for (uint8_t i = 0; i < 4; ++i) PC::optionText(c, c.options[i], q.options[i], Quiz::OPTION_SIZE);
    Quiz::answerFirst(q, c.correct);
    return true;
}

}   // namespace PercentQuiz
