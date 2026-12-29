// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "MathCourse.h"
#include "engine/QuizQuestion.h"

/* Math's provider (engine/QuizQuestion.h). The sum and its wrong answers are
 * the course's, as on Math's own screen; its stories are not asked here. */
namespace MathQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace MC = MathCourse;
    MC::Question c;
    if (MC::numbered(level)) {
        if (!MC::makeNumbered(level, Quiz::pick(s, MC::poolSize(level)), c)) return false;
    } else {
        MC::makeDrawn(level, Quiz::stir(s), c);
    }
    MC::makeOptions(level, c, Quiz::stir(s));
    Quiz::put(q.text, say.tr("Work it out"));
    MC::equation(c, q.large, sizeof(q.large));
    return Quiz::numbers(c, q);
}

}   // namespace MathQuiz
