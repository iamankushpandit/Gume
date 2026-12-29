// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "FractionsCourse.h"
#include "PieArt.h"
#include "engine/QuizQuestion.h"

/* Fractions' provider (engine/QuizQuestion.h). Picking a pie, and the larger of two, are
 * not four written answers and are not asked here. */
namespace FractionsQuiz {

/* The pie, a of b. */
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace FC = FractionsCourse;
    FC::Question c;
    if (FC::numbered(level)) {
        const uint16_t item = Quiz::pick(s, FC::poolSize(level));
        if (!FC::make(level, item, Quiz::stir(s), c)) return false;
    } else {
        FC::makeDrawn(level, Quiz::stir(s), c);
    }
    if (c.mode == FC::Mode::FindThePie || c.mode == FC::Mode::Compare) return false;
    Quiz::put(q.text, FC::prompt(c, say.tr));
    if (c.mode == FC::Mode::NameThePie) {
        if (c.a.whole > 0) return false;
        q.pictured = true;
        q.a = c.a.n;
        q.b = c.a.d;
    } else {
        FC::questionText(c, q.large, sizeof(q.large), say.tr);
    }
    for (uint8_t i = 0; i < 4; ++i) FC::text(c.options[i], q.options[i], Quiz::OPTION_SIZE);
    Quiz::answerFirst(q, c.correct);
    return true;
}

}   // namespace FractionsQuiz
