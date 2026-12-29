// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "HumanBodyCourse.h"
#include "engine/QuizQuestion.h"

/* Human Body's provider (engine/QuizQuestion.h). A question that lights a part of the
 * body, or is true or false, needs its own screen and is not asked here. */
namespace HumanBodyQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    HumanBodyCourse::Question c;
    const uint16_t item = Quiz::pick(s, HumanBodyCourse::poolSize(level));
    HumanBodyCourse::make(level, item, Quiz::stir(s), c, say.tr);
    return !c.showFirst && c.count == 4 && Quiz::words(c, q, say);
}

}   // namespace HumanBodyQuiz
