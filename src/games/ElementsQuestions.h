// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ElementsCourse.h"
#include "ElementData.h"
#include "engine/QuizQuestion.h"

/* Elements' provider (engine/QuizQuestion.h). "Find it in the table" needs the table and
 * is not asked here. (ElementsQuiz.cpp is the Elements screen's own Quiz tab.) */
namespace ElementsQuestions {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace EC = ElementsCourse;
    const uint8_t tier = EC::tierFor(level);
    const uint8_t e = elementFromPool(Quiz::pick(s, elementPoolSize(tier)), tier);
    if (e == 0xFF) return false;
    EC::Question c;
    const uint8_t which = static_cast<uint8_t>(Quiz::stir(s) % 8);
    EC::make(level, e, which, Quiz::stir(s), c);
    if (c.count != 4) return false;
    EC::prompt(c, q.text, sizeof(q.text), say.tr);
    char line[160];
    for (uint8_t i = 0; i < 4; ++i) {
        EC::label(c, c.values[i], line, sizeof(line), say.tr);
        Quiz::put(q.options[i], line);
    }
    return true;
}

}   // namespace ElementsQuestions
