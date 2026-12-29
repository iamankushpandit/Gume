// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "CalendarCourse.h"
#include "engine/QuizQuestion.h"

/* Calendar's provider (engine/QuizQuestion.h): the days and the months, a
 * track each, as on its own screen. */
namespace CalendarQuiz {

inline bool make(uint8_t track, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace CC = CalendarCourse;
    CC::Question c;
    const uint16_t item = Quiz::pick(s, CC::poolSize(track, level));
    if (!CC::make(track, level, item, Quiz::stir(s), c, say.tr)) return false;
    Quiz::put(q.text, c.prompt);
    Quiz::put(q.large, c.subject);
    for (uint8_t i = 0; i < 4; ++i) CC::format(c.label, c.options[i], q.options[i], Quiz::OPTION_SIZE, say.tr);
    Quiz::answerFirst(q, c.correct);
    return true;
}

}   // namespace CalendarQuiz
