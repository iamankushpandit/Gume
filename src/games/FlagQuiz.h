// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "CountryData.h"
#include "FlagCourse.h"
#include "engine/QuizQuestion.h"

/* Flags' provider (engine/QuizQuestion.h), and how its wrong answers are
 * chosen, for its own screen and Mix Bag alike. */
namespace FlagQuiz {

void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);
/** A country's name in English, from map-n-flag; null for one it has not. */
const char* countryName(const char* iso2);

/** May `cand` stand beside `answer` and the options already chosen? A slot
 *  not chosen yet holds the answer. */
inline bool fits(uint8_t level, const CountryFact* answer, const CountryFact* const (&options)[4],
                 const CountryFact* cand) {
    namespace FC = FlagCourse;
    if (cand == answer || !FC::offers(level, answer->continent, cand->tier, cand->continent)) return false;
    if (FC::lookalike(cand->iso2, answer->iso2)) return false;
    // Capitals must be distinct too, since Flags' bonus round reuses these.
    if (strcmp(cand->capital, answer->capital) == 0) return false;
    for (const CountryFact* o : options) {
        if (o == cand) return false;
        if (o != answer && FC::lookalike(cand->iso2, o->iso2)) return false;
    }
    return true;
}

/** The answer in options[correct] and three wrong ones round it. `rnd(n)` is
 *  a random number below n. */
template <typename Random>
void choose(uint8_t level, const CountryFact* answer, uint8_t correct, const CountryFact* (&options)[4], Random rnd) {
    for (auto& o : options) o = answer;
    for (uint8_t i = 0; i < 4; ++i) {
        if (i == correct) continue;
        for (uint8_t attempt = 0; attempt < 80; ++attempt) {
            const CountryFact* cand = &COUNTRY_FACTS[static_cast<uint16_t>(rnd(COUNTRY_FACT_COUNT))];
            if (!fits(level, answer, options, cand)) continue;
            options[i] = cand;
            break;
        }
        /* Deterministic fallback: random sampling can in principle exhaust its
         * attempts, and leaving the slot as the answer would show the same
         * country on two buttons. host test flag_course_test proves every
         * question of every level has three to find. */
        if (options[i] == answer) {
            const uint16_t start = static_cast<uint16_t>(rnd(COUNTRY_FACT_COUNT));
            for (uint16_t k = 0; k < COUNTRY_FACT_COUNT; ++k) {
                const CountryFact* cand = &COUNTRY_FACTS[(start + k) % COUNTRY_FACT_COUNT];
                if (!fits(level, answer, options, cand)) continue;
                options[i] = cand;
                break;
            }
        }
    }
}

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    uint16_t asked = 0;
    for (uint16_t i = 0; i < COUNTRY_FACT_COUNT; ++i) {
        if (FlagCourse::asks(level, COUNTRY_FACTS[i].tier, COUNTRY_FACTS[i].continent)) ++asked;
    }
    if (asked == 0) return false;
    uint16_t k = Quiz::pick(s, asked);
    const CountryFact* answer = nullptr;
    for (uint16_t i = 0; answer == nullptr; ++i) {
        const CountryFact& f = COUNTRY_FACTS[i];
        if (FlagCourse::asks(level, f.tier, f.continent) && k-- == 0) answer = &f;
    }
    const CountryFact* options[4];
    choose(level, answer, 0, options, [&s](uint32_t n) { return Quiz::stir(s) % n; });
    Quiz::put(q.text, say.tr("Which country's flag is this?"));
    for (uint8_t i = 0; i < 4; ++i) {
        const char* name = say.country(options[i]->iso2);
        Quiz::put(q.options[i], name != nullptr ? say.tr(name) : options[i]->iso2);
    }
    q.pictured = true;
    Quiz::put(q.code, answer->iso2);
    return true;
}

}   // namespace FlagQuiz
