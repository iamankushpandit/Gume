// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "AnimalsCourse.h"
#include "engine/QuizQuestion.h"

/* Animals' provider (engine/QuizQuestion.h): the course says the question whole, for its
 * own screen and for this alike. */
namespace AnimalsQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    AnimalsCourse::Question c;
    const uint16_t item = Quiz::pick(s, AnimalsCourse::poolSize(level));
    AnimalsCourse::make(level, item, Quiz::stir(s), c, say.tr);
    return Quiz::words(c, q, say);
}

}   // namespace AnimalsQuiz
