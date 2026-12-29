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
#include "StatesCourse.h"
#include "engine/QuizQuestion.h"

/* US States' provider (engine/QuizQuestion.h), and how its wrong answers are
 * chosen, for its own screen and Mix Bag alike. */
namespace StatesQuiz {

inline const char* label(StatesCourse::Dir dir, const StateFact& f) {
    return StatesCourse::label(dir, f.name, f.capital, f.code);
}

/** May `cand` stand beside `answer` and the options already chosen? `close`
 *  asks for one whose code starts with the same letter. */
inline bool fits(uint8_t level, StatesCourse::Dir dir, const StateFact* answer, const StateFact* const (&options)[4],
                 const StateFact* cand, bool close) {
    if (cand == answer || !StatesCourse::offers(level, cand->tier)) return false;
    if (strcmp(label(dir, *cand), label(dir, *answer)) == 0) return false;
    if (close && cand->code[0] != answer->code[0]) return false;
    for (const StateFact* o : options) {
        if (o == cand) return false;
    }
    return true;
}

/** The answer in options[correct] and three wrong ones round it. `rnd(n)` is
 *  a random number below n. */
template <typename Random>
void choose(uint8_t level, StatesCourse::Dir dir, const StateFact* answer, uint8_t correct,
            const StateFact* (&options)[4], Random rnd) {
    for (auto& o : options) o = answer;
    for (uint8_t i = 0; i < 4; ++i) {
        if (i == correct) continue;
        /* Close wrong answers first where the level asks for them -- the
         * eight M states for MA -- then anything the level offers. */
        for (uint8_t pass = StatesCourse::prefersClose(level) ? 0 : 1; pass < 2 && options[i] == answer; ++pass) {
            for (uint8_t attempt = 0; attempt < 40; ++attempt) {
                const StateFact* cand = &STATE_FACTS[rnd(STATE_COUNT)];
                if (!fits(level, dir, answer, options, cand, pass == 0)) continue;
                options[i] = cand;
                break;
            }
        }
        /* Every question has three: test/host/states_course_test.cpp. */
        for (uint8_t k = 0; k < STATE_COUNT && options[i] == answer; ++k) {
            if (fits(level, dir, answer, options, &STATE_FACTS[k], false)) options[i] = &STATE_FACTS[k];
        }
    }
}

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace SC = StatesCourse;
    uint8_t asked = 0;
    for (uint8_t i = 0; i < STATE_COUNT; ++i) {
        if (SC::asks(level, STATE_FACTS[i].tier)) ++asked;
    }
    if (asked == 0) return false;
    const uint8_t dirs = SC::dirCount(level);
    const uint16_t item = Quiz::pick(s, SC::poolSize(level, asked));
    uint8_t k = static_cast<uint8_t>(item / dirs);
    const SC::Dir dir = SC::dirAt(level, static_cast<uint8_t>(item % dirs));
    const StateFact* answer = nullptr;
    for (uint8_t i = 0; answer == nullptr; ++i) {
        if (SC::asks(level, STATE_FACTS[i].tier) && k-- == 0) answer = &STATE_FACTS[i];
    }
    const StateFact* options[4];
    choose(level, dir, answer, 0, options, [&s](uint32_t n) { return Quiz::stir(s) % n; });
    /* "Austin is the capital of which state?" goes on from its subject;
     * "What is its capital?" is asked about it. */
    const bool goesOn = dir == SC::Dir::WhichState || dir == SC::Dir::StateOfCode;
    Quiz::putf(q.text, goesOn ? "%s %s" : "%s: %s", SC::subject(dir, answer->name, answer->capital, answer->code),
               SC::question(dir, say.tr));
    for (uint8_t i = 0; i < 4; ++i) Quiz::put(q.options[i], label(dir, *options[i]));
    return true;
}

}   // namespace StatesQuiz
