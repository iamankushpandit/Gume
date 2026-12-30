// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "BodySystemsCourse.h"
#include "engine/QuizQuestion.h"

/* Body Systems' provider (engine/QuizQuestion.h): its questions with one
 * right answer out of four. An order, two or three to find, a place to tap on
 * the body, a part lit on it and the part that does not belong to the system
 * on show need its own screen, and are not asked here. */
namespace BodySystemsQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    BodySystemsCourse::Question c;
    const uint16_t item = Quiz::pick(s, BodySystemsCourse::poolSize(level));
    BodySystemsCourse::make(level, item, Quiz::stir(s), c);
    if (c.kind != BodySystemsCourse::Kind::Pick || c.need != 1 || c.litFirst || c.odd) return false;
    Quiz::put(q.text, say.tr(c.text));
    Quiz::put(q.fact, c.fact);
    uint8_t correct = 0;
    for (uint8_t i = 0; i < 4; ++i) {
        Quiz::put(q.options[i], say.tr(c.option[i]));
        if (c.rank[i] == 0) correct = i;
    }
    Quiz::answerFirst(q, correct);
    return true;
}

}   // namespace BodySystemsQuiz
