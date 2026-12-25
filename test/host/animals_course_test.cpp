// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: animals

// Host-side test of src/games/AnimalsCourse.h: every question Animals can ask.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/animals_course_test.cpp -o animals_course_test && ./animals_course_test
//
// For every item of every level, with many seeds: the question within three
// word-wrapped lines of 36 characters (25 in portrait), every option within
// 20, the fact within two lines of 48 (three of 36 in portrait) -- the
// budgets SpaceGame's layout is static_asserted against, which AnimalsGame
// shares; four different options, none of them a "?" placeholder; and the
// generated ones right -- the group named really is the animal's and no
// wrong one is, the baby's name is the animal's and no wrong one is also
// right (no "Chick" for a bird, no "Pup" for a puppy), a diet question's
// wrong animals eat something else (and never an omnivore for "only"), and
// a habitat question's wrong animals do not live there or anywhere that
// could honestly be called there. Every question, written or generated, has
// its explanation: a sentence saying WHY, shown after any answer, so a wrong
// answer still teaches. Every level holds 20 to 40 questions, so the deck
// does not come round again quickly and no level is a token one; and
// a deck covering each level before repeating, and no question written
// twice.
#include "AnimalsCourse.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace AnimalsCourse;

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            if (failures <= 25) {                                             \
                printf("FAIL %s:%d: ", __FILE__, __LINE__);                   \
                printf(__VA_ARGS__);                                          \
                printf("\n");                                                 \
            }                                                                 \
        }                                                                     \
    } while (0)

/* Lines `text` needs when wrapped by word at `width` characters. */
static int linesFor(const char* text, int width) {
    int lines = 1, col = 0;
    const char* p = text;
    while (*p) {
        while (*p == ' ') ++p;
        int w = 0;
        while (p[w] && p[w] != ' ') ++w;
        if (w == 0) break;
        if (col == 0) {
            col = w;
        } else if (col + 1 + w <= width) {
            col += 1 + w;
        } else {
            ++lines;
            col = w;
        }
        p += w;
    }
    return lines;
}

static int groupOf(const char* s) {
    for (int i = 0; i < GROUP_COUNT; ++i)
        if (strcmp(GROUP_NAMES[i], s) == 0) return i;
    return -1;
}
static int babyOf(const char* s) {
    for (int i = 0; i < BABY_COUNT; ++i)
        if (strcmp(BABY_NAMES[i], s) == 0) return i;
    return -1;
}
static int dietAnimal(const char* s) {
    for (int i = 0; i < DIET_ANIMAL_COUNT; ++i)
        if (strcmp(DIET_ANIMALS[i].name, s) == 0) return i;
    return -1;
}
static int homeAnimal(const char* s) {
    for (int i = 0; i < HOME_ANIMAL_COUNT; ++i)
        if (strcmp(HOME_ANIMALS[i].name, s) == 0) return i;
    return -1;
}

int main() {
    int total = 0;
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        char line[64];
        CHECK(levelLine(level, line, sizeof(line)) <= LEVEL_LINE_MAX, "level line %d", level);
        const uint16_t pool = poolSize(level);
        total += pool;
        CHECK(pool >= 20 && pool <= 40 && pool <= Course::QuestionDeck::MAX_ITEMS, "level %d pool %d", level, pool);
        for (uint16_t item = 0; item < pool; ++item) {
            for (uint32_t seed = 1; seed < 400; seed += 7) {
                Question q;
                make(level, item, seed * 2654435761u, q);
                CHECK(linesFor(q.text, 36) <= 3, "L%d question too long: %s", level, q.text);
                /* The explanation: a real sentence, ending in a full stop,
                 * that says more than the question did. */
                const size_t factLen = strlen(q.fact);
                CHECK(factLen >= 30 && q.fact[factLen - 1] == '.', "L%d no explanation: %s -> '%s'", level,
                      q.text, q.fact);
                CHECK(strcmp(q.fact, q.text) != 0, "L%d explanation repeats the question", level);
                CHECK(strlen(q.text) > 0 && q.text[strlen(q.text) - 1] == '?', "L%d not a question: %s", level,
                      q.text);
                CHECK(linesFor(q.fact, 48) <= 2, "L%d fact too long: %s", level, q.fact);
                CHECK(linesFor(q.text, 25) <= 3, "L%d question too long for portrait: %s", level, q.text);
                CHECK(linesFor(q.fact, 36) <= 3, "L%d fact too long for portrait: %s", level, q.fact);
                for (int o = 0; o < 4; ++o) {
                    CHECK(strlen(q.options[o]) >= 1 && strlen(q.options[o]) <= 20,
                          "L%d option '%s'", level, q.options[o]);
                    CHECK(strcmp(q.options[o], "?") != 0, "L%d ran out of options: %s", level, q.text);
                    for (int p = 0; p < o; ++p)
                        CHECK(strcmp(q.options[o], q.options[p]) != 0, "L%d same option twice: %s / %s",
                              level, q.text, q.options[o]);
                }
                if (item < rowCount(level)) continue;
                const uint8_t g = static_cast<uint8_t>(item - rowCount(level));
                if (level == GROUPS_LEVEL) {
                    const GroupAnimal& a = GROUP_ANIMALS[g];
                    CHECK(groupOf(q.options[0]) == a.group, "%s -> %s", q.text, q.options[0]);
                    for (int o = 1; o < 4; ++o) {
                        const int b = groupOf(q.options[o]);
                        CHECK(b >= 0 && b != a.group, "%s: wrong %s", q.text, q.options[o]);
                    }
                    if (a.mixup != NONE)
                        CHECK(strcmp(q.options[1], GROUP_NAMES[a.mixup]) == 0, "%s: mix-up %s not offered",
                              q.text, GROUP_NAMES[a.mixup]);
                } else if (level == BABIES_LEVEL) {
                    const BabyAnimal& a = BABY_ANIMALS[g];
                    CHECK(babyOf(q.options[0]) == a.baby, "%s -> %s", q.text, q.options[0]);
                    const bool bird = BABY_KIND[a.baby] == 1;
                    for (int o = 1; o < 4; ++o) {
                        const int b = babyOf(q.options[o]);
                        CHECK(b >= 0 && b != a.baby, "%s: wrong %s", q.text, q.options[o]);
                        CHECK(!(bird && b == CHICK), "%s: Chick is also right", q.text);
                        CHECK(!(a.baby == PUPPY && b == PUP) && !(a.baby == PUP && b == PUPPY),
                              "%s: %s is also right", q.text, q.options[o]);
                    }
                } else if (level == DIET_LEVEL) {
                    const DietAnimal& a = DIET_ANIMALS[g];
                    CHECK(dietAnimal(q.options[0]) == g, "%s -> %s", q.text, q.options[0]);
                    for (int o = 1; o < 4; ++o) {
                        const int b = dietAnimal(q.options[o]);
                        CHECK(b >= 0 && DIET_ANIMALS[b].diet != a.diet, "%s: %s eats that too", q.text,
                              q.options[o]);
                        CHECK(b < 0 || a.diet == BOTH || DIET_ANIMALS[b].diet != BOTH,
                              "%s: %s, an omnivore, eats some of it", q.text, q.options[o]);
                    }
                } else if (level == HOMES_LEVEL) {
                    const HomeAnimal& a = HOME_ANIMALS[g];
                    CHECK(homeAnimal(q.options[0]) == g, "%s -> %s", q.text, q.options[0]);
                    for (int o = 1; o < 4; ++o) {
                        const int b = homeAnimal(q.options[o]);
                        CHECK(b >= 0 && !homesConflict(a.home, HOME_ANIMALS[b].home), "%s: %s lives there too",
                              q.text, q.options[o]);
                    }
                }
            }
        }
        Course::QuestionDeck deck;
        deck.reset(pool);
        bool seen[256] = {};
        int distinct = 0;
        uint32_t s = 11u + level;
        for (uint16_t k = 0; k < pool; ++k) {
            s = s * 1664525u + 1013904223u;
            const uint16_t d = deck.next(s);
            if (d < 256 && !seen[d]) {
                seen[d] = true;
                ++distinct;
            }
        }
        CHECK(distinct >= pool - pool / 8, "level %d deck %d of %d", level, distinct, pool);
    }
    /* Every written row is on a level, no option repeats, no question is
     * written twice, and no table names an animal twice. */
    for (uint16_t i = 0; i < ROW_COUNT; ++i) {
        CHECK(ROWS[i].level >= 1 && ROWS[i].level <= LEVEL_COUNT, "row level");
        for (uint16_t j = 0; j < i; ++j)
            CHECK(strcmp(ROWS[i].question, ROWS[j].question) != 0, "written twice: %s", ROWS[i].question);
    }
    for (int i = 0; i < GROUP_ANIMAL_COUNT; ++i)
        for (int j = 0; j < i; ++j) CHECK(strcmp(GROUP_ANIMALS[i].name, GROUP_ANIMALS[j].name) != 0, "group twice");
    for (int i = 0; i < BABY_ANIMAL_COUNT; ++i)
        for (int j = 0; j < i; ++j) CHECK(strcmp(BABY_ANIMALS[i].name, BABY_ANIMALS[j].name) != 0, "baby twice");
    for (int i = 0; i < DIET_ANIMAL_COUNT; ++i)
        for (int j = 0; j < i; ++j) CHECK(strcmp(DIET_ANIMALS[i].name, DIET_ANIMALS[j].name) != 0, "diet twice");
    for (int i = 0; i < HOME_ANIMAL_COUNT; ++i)
        for (int j = 0; j < i; ++j) CHECK(strcmp(HOME_ANIMALS[i].name, HOME_ANIMALS[j].name) != 0, "home twice");
    /* The course as a whole is a ladder of fourteen, not a light quiz. */
    CHECK(LEVEL_COUNT == 14, "level count %d", LEVEL_COUNT);
    CHECK(total >= 14 * 20, "only %d questions", total);
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level)
        printf("  level %2u %-22s %3u questions\n", static_cast<unsigned>(level), levelName(level),
               static_cast<unsigned>(poolSize(level)));
    printf("%d questions over %d levels (%d written)\n", total, LEVEL_COUNT, ROW_COUNT);
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
