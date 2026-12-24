// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The quizzes group play asks with a picture from map-n-flag: a country's
 * flag, a state's flag and a state's outline. The television draws the
 * picture from the same artwork the solo games show (HostPartyQuiz.cpp); the
 * phones get the names. Which places a level asks about and which may stand
 * beside them as wrong answers is the course's (FlagCourse.h,
 * StateImageCourse.h), exactly as FlagGame and StateFlagGame choose them.
 * A country's name is translated, as FlagGame draws it; a state's is not, as
 * StateFlagGame and StateMapGame draw it. */
#include "PartyQuiz.h"

#include "games/CountryData.h"
#include "games/FlagCourse.h"
#include "games/StateData.h"
#include "games/StateImageCourse.h"
#include "map_n_flag.h"
#include "ui/LangText.h"

#include <cstdio>
#include <cstring>

namespace PartyQuiz {
namespace {

uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* ---- Flags ---- */

bool flagAsked(uint8_t level, const CountryFact& f) {
    return FlagCourse::asks(level, f.tier, f.continent) && mnf_flag(f.iso2) != nullptr;
}

bool flags(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace FC = FlagCourse;
    uint32_t s = seed | 1u;
    uint16_t asked = 0;
    for (uint16_t i = 0; i < COUNTRY_FACT_COUNT; ++i) asked += flagAsked(level, COUNTRY_FACTS[i]) ? 1 : 0;
    if (asked == 0) return false;
    uint16_t k = static_cast<uint16_t>(stir(s) % asked);
    const CountryFact* answer = nullptr;
    for (uint16_t i = 0; i < COUNTRY_FACT_COUNT && !answer; ++i) {
        if (flagAsked(level, COUNTRY_FACTS[i]) && k-- == 0) answer = &COUNTRY_FACTS[i];
    }
    const CountryFact* chosen[4] = {answer, nullptr, nullptr, nullptr};
    int n = 1;
    /* FlagGame::canOffer(): the course's rule, a name it has, no twice, and
     * never a flag the same picture as one already up. */
    const uint16_t start = static_cast<uint16_t>(stir(s) % COUNTRY_FACT_COUNT);
    /* At random first, as FlagGame does; then every country in turn, so it
     * cannot fail where the course can find three. */
    for (uint32_t step = 0; step < 400u + COUNTRY_FACT_COUNT && n < 4; ++step) {
        const CountryFact* c =
            &COUNTRY_FACTS[step < 400 ? stir(s) % COUNTRY_FACT_COUNT : (start + step) % COUNTRY_FACT_COUNT];
        if (!FC::offers(level, answer->continent, c->tier, c->continent) || !mnf_name(c->iso2)) continue;
        bool ok = true;
        for (int j = 0; j < n && ok; ++j) ok = chosen[j] != c && !FC::lookalike(c->iso2, chosen[j]->iso2);
        if (ok) chosen[n++] = c;
    }
    if (n < 4) return false;
    LangText::copy(q.text, sizeof q.text, tr("Which country's flag is this?"));
    for (int i = 0; i < 4; ++i) LangText::copy(q.options[i], OPTION_MAX, tr(mnf_name(chosen[i]->iso2)));
    q.count = 4;
    q.picture = Picture::Flag;
    std::snprintf(q.code, sizeof q.code, "%s", answer->iso2);
    return true;
}

/* ---- The states: flags and outlines ---- */

/* The fifth level asks each state's capital after its picture on the solo
 * screen; here it asks the fifty, as the fourth does. */
bool state(uint8_t level, uint32_t seed, Question& q, bool outline, Lang::Words tr) {
    namespace SC = StateImageCourse;
    uint32_t s = seed | 1u;
    auto art = [outline](const StateFact& f) {
        return outline ? mnf_state_map(f.code) != nullptr : mnf_state_flag(f.code) != nullptr;
    };
    uint16_t asked = 0;
    for (uint8_t i = 0; i < STATE_COUNT; ++i) asked += SC::asks(level, STATE_FACTS[i].tier) && art(STATE_FACTS[i]) ? 1 : 0;
    if (asked == 0) return false;
    uint16_t k = static_cast<uint16_t>(stir(s) % asked);
    const StateFact* answer = nullptr;
    for (uint8_t i = 0; i < STATE_COUNT && !answer; ++i) {
        if (SC::asks(level, STATE_FACTS[i].tier) && art(STATE_FACTS[i]) && k-- == 0) answer = &STATE_FACTS[i];
    }
    const StateFact* chosen[4] = {answer, nullptr, nullptr, nullptr};
    int n = 1;
    const uint8_t start = static_cast<uint8_t>(stir(s) % STATE_COUNT);
    for (uint32_t step = 0; step < 200u + STATE_COUNT && n < 4; ++step) {
        const StateFact* c = &STATE_FACTS[step < 200 ? stir(s) % STATE_COUNT : (start + step) % STATE_COUNT];
        if (!SC::offers(level, c->tier)) continue;
        bool ok = true;
        for (int j = 0; j < n && ok; ++j) {
            ok = chosen[j] != c && !(outline && SC::outlineLookalike(c->code, chosen[j]->code));
        }
        if (ok) chosen[n++] = c;
    }
    if (n < 4) return false;
    LangText::copy(q.text, sizeof q.text, outline ? tr("Which state is this?") : tr("Which state's flag is this?"));
    for (int i = 0; i < 4; ++i) LangText::copy(q.options[i], OPTION_MAX, chosen[i]->name);
    q.count = 4;
    q.picture = outline ? Picture::StateMap : Picture::StateFlag;
    std::snprintf(q.code, sizeof q.code, "%s", answer->code);
    return true;
}

bool stateFlags(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) { return state(level, seed, q, false, tr); }
bool stateMaps(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) { return state(level, seed, q, true, tr); }

const char* flagLevel(uint8_t l) { return FlagCourse::levelName(l); }
const char* stateLevel(uint8_t l) { return StateImageCourse::levelName(l); }

const Source SOURCES[] = {
    {"flags", Lang::key("Flags"), FlagCourse::LEVEL_COUNT, flagLevel, flags},
    {"stateflags", Lang::key("State Flags"), StateImageCourse::LEVEL_COUNT, stateLevel, stateFlags},
    {"statemaps", Lang::key("State Maps"), StateImageCourse::LEVEL_COUNT, stateLevel, stateMaps},
};

}   // namespace

const Source* pictureSources(int& count) {
    count = static_cast<int>(sizeof SOURCES / sizeof SOURCES[0]);
    return SOURCES;
}

}   // namespace PartyQuiz
