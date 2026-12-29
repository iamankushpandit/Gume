// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "SpanishCourse.h"
#include "engine/QuizQuestion.h"

/* Spanish's provider (engine/QuizQuestion.h). The Spanish is what is taught, so it is never
 * translated; only the question round it is. */
namespace SpanishQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace SC = SpanishCourse;
    SC::Question c;
    const uint16_t item = Quiz::pick(s, SC::poolSize(level));
    SC::make(level, item, Quiz::stir(s), c);
    Quiz::put(q.text, SC::prompt(c.ask, say.tr));
    Quiz::put(q.large, SC::subject(c));
    for (uint8_t i = 0; i < 4; ++i) Quiz::put(q.options[i], SC::optionText(c, i));
    Quiz::answerFirst(q, c.correct);
    return true;
}

}   // namespace SpanishQuiz
