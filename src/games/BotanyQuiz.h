// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "BotanyCourse.h"
#include "engine/QuizQuestion.h"

/* Botany's provider (engine/QuizQuestion.h). A question that points at a part of a
 * plant needs Botany's own drawing and is not asked here. */
namespace BotanyQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    BotanyCourse::Question c;
    const uint16_t item = Quiz::pick(s, BotanyCourse::poolSize(level));
    BotanyCourse::make(level, item, Quiz::stir(s), c, say.tr);
    return c.picture < 0 && Quiz::words(c, q, say);
}

}   // namespace BotanyQuiz
