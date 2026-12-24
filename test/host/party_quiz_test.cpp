// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the group quiz: PartyRules.h's bands and shuffle, and
// every level of every quiz in host/src/PartyQuizzes.cpp asked through its
// adapter, as HostPartyQuiz.cpp asks it. The flags and the states
// (PartyQuizMaps.cpp) need map-n-flag, which is fetched by CMake and not in
// this tree; they are played by the scripted phones instead. Run by CI
// through tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I host/src -I src -I src/games -I host/shim test/host/party_quiz_test.cpp host/src/PartyQuizzes.cpp src/games/ElementData.cpp src/games/ElementDataTable.cpp src/games/GreWordTable.cpp src/ui/LangText.cpp src/ui/LangGlyphs.cpp -o party_quiz_test && ./party_quiz_test
#include "PartyQuiz.h"
#include "PartyRules.h"

#include <cstdio>
#include <cstring>
#include <random>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

using namespace PartyRules;

/* The three bands cover a course's levels once each, in order, and the
 * fourth is all of them; the questions climb from a band's first level to
 * its last. */
static void bands() {
    for (int levels = 1; levels <= 20; ++levels) {
        int next = 1;
        for (int b = 0; b < 3; ++b) {
            int lo, hi;
            quizBand(levels, b, lo, hi);
            CHECK(lo >= 1 && hi <= levels && lo <= hi);
            if (levels >= 3) {
                CHECK(lo == next);
                next = hi + 1;
            }
            CHECK(quizLevel(levels, b, 0) == lo);
            CHECK(quizLevel(levels, b, QUIZ_QUESTIONS - 1) == hi);
            for (int n = 1; n < QUIZ_QUESTIONS; ++n) CHECK(quizLevel(levels, b, n) >= quizLevel(levels, b, n - 1));
        }
        if (levels >= 3) CHECK(next == levels + 1);
        int lo, hi;
        quizBand(levels, 3, lo, hi);
        CHECK(lo == 1 && hi == levels);
    }
    int lo, hi;
    quizBand(9, 0, lo, hi);
    CHECK(lo == 1 && hi == 3);
    quizBand(9, 2, lo, hi);
    CHECK(lo == 7 && hi == 9);
    quizBand(16, 1, lo, hi);   // Botany: 1-6, 7-11, 12-16
    CHECK(lo == 7 && hi == 11);
    CHECK(std::strcmp(quizBandName(3), "All the way up") == 0 && std::strcmp(quizBandName(9), quizBandName(0)) == 0);
}

/* A shuffle of the options shown, and where the answer went. */
static void shuffle() {
    std::mt19937 rng(7);
    int seen[4] = {};
    for (int count = 2; count <= 4; ++count) {
        for (int t = 0; t < 400; ++t) {
            int order[4];
            const int right = quizShuffle(count, rng, order);
            CHECK(right >= 0 && right < count && order[right] == 0);
            int used = 0;
            for (int i = 0; i < count; ++i) used |= 1 << order[i];
            CHECK(used == (1 << count) - 1);
            for (int i = count; i < 4; ++i) CHECK(order[i] == i);
            if (count == 4) ++seen[right];
        }
    }
    for (int i = 0; i < 4; ++i) CHECK(seen[i] > 50);   // the answer is not always on one button
}

/* Every level of every quiz gives questions the stage can ask, often enough
 * that HostPartyQuiz's redraws never run out, and each is whole. */
static void quizzes() {
    int count = 0;
    const PartyQuiz::Source* src = PartyQuiz::textSources(count);
    CHECK(count >= 10);
    std::mt19937 rng(11);
    for (int i = 0; i < count; ++i) {
        const PartyQuiz::Source& s = src[i];
        CHECK(s.id && *s.id && s.title && *s.title && s.levels >= 3 && s.make && s.levelName);
        for (int j = 0; j < i; ++j) CHECK(std::strcmp(s.id, src[j].id) != 0);
        for (uint8_t level = 1; level <= s.levels; ++level) {
            CHECK(s.levelName(level) && *s.levelName(level));
            int asked = 0;
            constexpr int TRIES = 300;
            for (int t = 0; t < TRIES; ++t) {
                PartyQuiz::Question q{};
                if (!s.make(level, static_cast<uint32_t>(rng()), q, Lang::asIs)) continue;
                ++asked;
                bool ok = q.count >= 2 && q.count <= 4 && q.text[0] != '\0';
                ok = ok && std::strlen(q.text) < sizeof q.text - 1 && std::strlen(q.subject) < sizeof q.subject - 1;
                for (int a = 0; a < q.count && ok; ++a) {
                    ok = q.options[a][0] != '\0' && std::strlen(q.options[a]) < PartyQuiz::OPTION_MAX - 1;
                    for (int b = 0; b < a && ok; ++b) ok = std::strcmp(q.options[a], q.options[b]) != 0;
                }
                if (q.picture == PartyQuiz::Picture::Clock) ok = ok && q.a < 720;
                if (q.picture == PartyQuiz::Picture::Pie) ok = ok && q.b > 0 && q.a <= q.b;
                if (q.picture == PartyQuiz::Picture::TwoPies) ok = ok && q.b > 0 && q.d > 0 && q.count == 2;
                ok = ok && q.picture != PartyQuiz::Picture::Flag && q.picture != PartyQuiz::Picture::StateFlag &&
                     q.picture != PartyQuiz::Picture::StateMap;
                if (!ok) {
                    std::printf("  %s level %u: \"%s\" [%s] %d options: %s | %s | %s | %s\n", s.id, level, q.text,
                                q.subject, q.count, q.options[0], q.options[1], q.options[2], q.options[3]);
                }
                CHECK(ok);
            }
            /* One in five at the least: the game draws 160 times. */
            if (asked * 5 < TRIES) std::printf("  %s level %u: only %d of %d asked\n", s.id, level, asked, TRIES);
            CHECK(asked * 5 >= TRIES);
        }
    }
}

int main() {
    bands();
    shuffle();
    quizzes();
    std::printf("party_quiz_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
