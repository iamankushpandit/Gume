// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "MultiplicationCourse.h"
#include "engine/QuizQuestion.h"

/* Multiplication's provider (engine/QuizQuestion.h). */
namespace MultiplicationQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace XC = MultiplicationCourse;
    const uint16_t item = Quiz::pick(s, XC::poolSize(level));
    const XC::Question c = XC::makeQuestion(level, item, Quiz::stir(s));
    char left[8], right[16];
    c.sides(left, sizeof(left), right, sizeof(right));
    Quiz::put(q.text, say.tr(c.prompt()));
    /* An x and a slash: the panel's large font has no times sign. */
    Quiz::putf(q.large, "%s %s %s", left, c.op == XC::Op::Times ? "x" : "/", right);
    return Quiz::numbers(c, q);
}

}   // namespace MultiplicationQuiz
