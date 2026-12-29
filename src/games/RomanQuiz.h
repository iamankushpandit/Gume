// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "RomanCourse.h"
#include "engine/QuizQuestion.h"

/* Roman's provider (engine/QuizQuestion.h). */
namespace RomanQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace RC = RomanCourse;
    RC::Question c;
    if (RC::numbered(level)) {
        const uint16_t item = Quiz::pick(s, RC::poolSize(level));
        if (!RC::make(level, item, Quiz::stir(s), c)) return false;
    } else {
        RC::makeDrawn(level, Quiz::stir(s), c);
    }
    Quiz::put(q.text, c.askNumber ? say.tr("What number is this?") : say.tr("Write this in Roman numerals"));
    Quiz::put(q.large, c.subject);
    for (uint8_t i = 0; i < 4; ++i) Quiz::put(q.options[i], c.options[i]);
    Quiz::answerFirst(q, c.correct);
    return true;
}

}   // namespace RomanQuiz
