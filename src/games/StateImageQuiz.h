// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "StateData.h"
#include "StateImageCourse.h"
#include "engine/QuizQuestion.h"

/* State Flags' and State Maps' providers (engine/QuizQuestion.h): one course
 * and one form, told apart by the picture. */
namespace StateImageQuiz {

void drawFlag(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);
void drawMap(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

/** May `cand` stand beside `answer` and the options already chosen? */
inline bool fits(uint8_t level, bool outline, const StateFact* answer, const StateFact* const (&options)[4],
                 const StateFact* cand) {
    namespace SC = StateImageCourse;
    if (cand == answer || !SC::offers(level, cand->tier)) return false;
    if (outline && SC::outlineLookalike(cand->code, answer->code)) return false;
    // Capitals must be distinct too, since the bonus round reuses these.
    if (strcmp(cand->capital, answer->capital) == 0) return false;
    for (const StateFact* o : options) {
        if (o == cand) return false;
    }
    return true;
}

/** The answer in options[correct] and three wrong ones round it, for both
 *  games' screens and Mix Bag. `rnd(n)` is a random number below n. */
template <typename Random>
void choose(uint8_t level, bool outline, const StateFact* answer, uint8_t correct, const StateFact* (&options)[4],
            Random rnd) {
    for (auto& o : options) o = answer;
    for (uint8_t i = 0; i < 4; ++i) {
        if (i == correct) continue;
        for (uint8_t attempt = 0; attempt < 60; ++attempt) {
            const StateFact* cand = &STATE_FACTS[rnd(STATE_COUNT)];
            if (!fits(level, outline, answer, options, cand)) continue;
            options[i] = cand;
            break;
        }
        /* Every question of every level has three to find:
         * test/host/state_image_course_test.cpp. */
        if (options[i] == answer) {
            const uint8_t start = static_cast<uint8_t>(rnd(STATE_COUNT));
            for (uint8_t k = 0; k < STATE_COUNT; ++k) {
                const StateFact* cand = &STATE_FACTS[(start + k) % STATE_COUNT];
                if (!fits(level, outline, answer, options, cand)) continue;
                options[i] = cand;
                break;
            }
        }
    }
}

/* A state's flag or its outline. The level that asks capitals after the
 * picture on its own screen asks the picture here. */
inline bool statePicture(uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say, bool outline) {
    namespace SC = StateImageCourse;
    uint8_t asked = 0;
    for (uint8_t i = 0; i < STATE_COUNT; ++i) {
        if (SC::asks(level, STATE_FACTS[i].tier)) ++asked;
    }
    if (asked == 0) return false;
    uint8_t k = static_cast<uint8_t>(Quiz::stir(s) % asked);
    const StateFact* answer = nullptr;
    for (uint8_t i = 0; answer == nullptr; ++i) {
        if (SC::asks(level, STATE_FACTS[i].tier) && k-- == 0) answer = &STATE_FACTS[i];
    }
    const StateFact* options[4];
    choose(level, outline, answer, 0, options, [&s](uint32_t n) { return Quiz::stir(s) % n; });
    Quiz::put(q.text, outline ? say.tr("Which state is this?") : say.tr("Which state's flag is this?"));
    for (uint8_t i = 0; i < 4; ++i) Quiz::put(q.options[i], options[i]->name);
    q.pictured = true;
    Quiz::put(q.code, answer->code);
    return true;
}

inline bool makeFlag(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    return statePicture(level, s, q, say, false);
}
inline bool makeMap(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    return statePicture(level, s, q, say, true);
}

}   // namespace StateImageQuiz
