// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: botany

// Host-side test of src/games/BotanyCourse.h: every question Botany can ask.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/botany_course_test.cpp -o botany_course_test && ./botany_course_test
//
// For every item of every level, with many seeds: the question within three
// word-wrapped lines of 36 characters (25 in portrait, 17 beside the
// picture in portrait), every option within 20, and an explanation -- every
// question has one, a sentence ending in a full stop -- within two lines of
// 48 (three of 36 in portrait); four different options. The generated ones
// right: a picture question offers all four parts with the arrowed one
// first; a seed question offers how it really travels first, what it is
// mistaken for always, and never two answers too close to tell apart; a
// group question offers all four groups with the right one first; a food
// question offers the food's real part first and the part it is mistaken
// for always. Plus the size of the course held: every level 20..40
// questions and the whole course at LEVEL_SIZES; a deck covering each level
// before repeating; and no question written twice.
#include "BotanyCourse.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace BotanyCourse;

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
        if (w > width) return 99;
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

static int indexOf(const char* const* names, int n, const char* s) {
    for (int i = 0; i < n; ++i)
        if (strcmp(names[i], s) == 0) return i;
    return -1;
}

/* The course's size, held: a question removed or a level emptied fails here
 * rather than quietly making the deck repeat sooner. Change it on purpose. */
static const int LEVEL_SIZES[LEVEL_COUNT] = {24, 24, 24, 24, 22, 22, 22, 24,
                                             28, 22, 34, 24, 22, 30, 22, 22};

static bool endsSentence(const char* s) {
    const size_t n = strlen(s);
    return n > 0 && (s[n - 1] == '.' || s[n - 1] == '!');
}

int main() {
    int total = 0;
    int expected = 0;
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        char line[64];
        CHECK(levelLine(level, line, sizeof(line)) <= LEVEL_LINE_MAX, "level line %d", level);
        const uint16_t pool = poolSize(level);
        total += pool;
        CHECK(pool >= 20 && pool <= 40, "level %d has %d questions, not 20..40", level, pool);
        CHECK(pool <= Course::QuestionDeck::MAX_ITEMS, "level %d pool %d", level, pool);
        CHECK(pool == LEVEL_SIZES[level - 1], "level %d has %d questions, LEVEL_SIZES says %d", level, pool,
              LEVEL_SIZES[level - 1]);
        expected += LEVEL_SIZES[level - 1];
        printf("level %2d  %-20s %2d questions (%d generated)\n", level, levelName(level), pool,
               generatedCount(level));
        for (uint16_t item = 0; item < pool; ++item) {
            for (uint32_t seed = 1; seed < 400; seed += 7) {
                Question q;
                make(level, item, seed * 2654435761u, q);
                CHECK(linesFor(q.text, 36) <= 3, "L%d question too long: %s", level, q.text);
                CHECK(linesFor(q.text, 25) <= 3, "L%d question too long for portrait: %s", level, q.text);
                CHECK(strlen(q.fact) >= 20 && endsSentence(q.fact), "L%d no explanation: %s", level, q.text);
                CHECK(linesFor(q.fact, 48) <= 2, "L%d fact too long: %s", level, q.fact);
                CHECK(linesFor(q.fact, 36) <= 3, "L%d fact too long for portrait: %s", level, q.fact);
                if (q.picture >= 0) {
                    /* Beside the drawn plant: BotanyGame.cpp static_asserts
                     * its picture layouts against 25 and 17 characters. */
                    CHECK(linesFor(q.text, 17) <= 3, "picture question too long: %s", q.text);
                }
                for (int o = 0; o < 4; ++o) {
                    CHECK(strlen(q.options[o]) >= 1 && strlen(q.options[o]) <= 20,
                          "L%d option '%s'", level, q.options[o]);
                    for (int p = 0; p < o; ++p)
                        CHECK(strcmp(q.options[o], q.options[p]) != 0, "L%d same option twice: %s / %s",
                              level, q.text, q.options[o]);
                }
                const bool generated = item >= rowCount(level);
                CHECK((q.picture >= 0) == (generated && level == 1), "L%d picture where it should not be",
                      level);
                if (!generated) continue;
                if (level == 1) {
                    CHECK(q.picture >= 0 && q.picture < PICTURE_PARTS, "picture part");
                    CHECK(strcmp(q.options[0], PICTURE_NAMES[q.picture]) == 0, "picture answer %s",
                          q.options[0]);
                    for (int o = 0; o < 4; ++o)
                        CHECK(indexOf(PICTURE_NAMES, PICTURE_PARTS, q.options[o]) >= 0, "picture option");
                } else if (level == 9) {
                    int seedNo = -1;
                    for (int e = 0; e < SEED_COUNT; ++e) {
                        char want[TEXT_MAX];
                        snprintf(want, sizeof(want), "How do %s travel to new places?", SEEDS[e].name);
                        if (strcmp(q.text, want) == 0) seedNo = e;
                    }
                    CHECK(seedNo >= 0, "seed question: %s", q.text);
                    if (seedNo < 0) continue;
                    const Seed& e = SEEDS[seedNo];
                    CHECK(strcmp(q.options[0], TRAVEL_NAMES[e.travel]) == 0, "%s -> %s", q.text, q.options[0]);
                    bool mistaken = false;
                    for (int o = 0; o < 4; ++o) {
                        const int t = indexOf(TRAVEL_NAMES, TRAVEL_COUNT, q.options[o]);
                        CHECK(t >= 0, "travel option %s", q.options[o]);
                        if (t < 0) continue;
                        mistaken = mistaken || t == e.mistaken;
                        CHECK(!(e.never & (1u << t)), "%s offers %s, which is half right", q.text, q.options[o]);
                        CHECK(o == 0 || !travelTooClose(e.travel, static_cast<Travel>(t)),
                              "%s offers %s, too close to %s", q.text, q.options[o], q.options[0]);
                    }
                    CHECK(mistaken, "%s does not offer what it is mistaken for", q.text);
                } else if (level == 11) {
                    int member = -1;
                    for (int m = 0; m < MEMBER_COUNT; ++m) {
                        char want[TEXT_MAX];
                        snprintf(want, sizeof(want), "Which group is %s in?", MEMBERS[m].name);
                        if (strcmp(q.text, want) == 0) member = m;
                    }
                    CHECK(member >= 0, "group question: %s", q.text);
                    if (member < 0) continue;
                    CHECK(strcmp(q.options[0], GROUP_NAMES[MEMBERS[member].group]) == 0, "%s -> %s", q.text,
                          q.options[0]);
                    for (int o = 0; o < 4; ++o)
                        CHECK(indexOf(GROUP_NAMES, GROUP_COUNT, q.options[o]) >= 0, "group option %s",
                              q.options[o]);
                } else if (level == 14) {
                    int food = -1;
                    for (int f = 0; f < FOOD_COUNT; ++f) {
                        char want[TEXT_MAX];
                        snprintf(want, sizeof(want), "Which part of %s do we eat?", FOODS[f].name);
                        if (strcmp(q.text, want) == 0) food = f;
                    }
                    CHECK(food >= 0, "food question: %s", q.text);
                    if (food < 0) continue;
                    CHECK(strcmp(q.options[0], PART_NAMES[FOODS[food].part]) == 0, "%s -> %s", q.text,
                          q.options[0]);
                    bool mistaken = false;
                    for (int o = 0; o < 4; ++o) {
                        CHECK(indexOf(PART_NAMES, PART_COUNT, q.options[o]) >= 0, "part option %s",
                              q.options[o]);
                        mistaken = mistaken || strcmp(q.options[o], PART_NAMES[FOODS[food].mistaken]) == 0;
                        const int p = indexOf(PART_NAMES, PART_COUNT, q.options[o]);
                        CHECK(p < 0 || !(FOODS[food].never & (1u << p)), "%s offers %s, which we also eat",
                              q.text, q.options[o]);
                    }
                    CHECK(mistaken, "%s does not offer what it is mistaken for", q.text);
                } else {
                    CHECK(false, "level %d generated a question it has no table for", level);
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
    CHECK(total == expected, "the course has %d questions, LEVEL_SIZES adds to %d", total, expected);
    /* Every written row is on a level and explains itself, no question is
     * written twice, and no table entry is listed twice or mistaken for what
     * it is. */
    for (uint16_t i = 0; i < ROW_COUNT; ++i) {
        CHECK(ROWS[i].level >= 1 && ROWS[i].level <= LEVEL_COUNT, "row level");
        CHECK(ROWS[i].why != nullptr && endsSentence(ROWS[i].why), "no explanation: %s", ROWS[i].question);
        for (uint16_t j = 0; j < i; ++j)
            CHECK(strcmp(ROWS[i].question, ROWS[j].question) != 0, "written twice: %s", ROWS[i].question);
    }
    for (int f = 0; f < FOOD_COUNT; ++f) {
        CHECK(FOODS[f].part != FOODS[f].mistaken, "%s mistaken for itself", FOODS[f].name);
        CHECK(!(FOODS[f].never & ((1u << FOODS[f].part) | (1u << FOODS[f].mistaken))), "%s never-mask", FOODS[f].name);
        CHECK(FOODS[f].part != FRUIT || (FOODS[f].never & FRUIT_NEVER), "%s: a fruit's seeds offered", FOODS[f].name);
        for (int g = 0; g < f; ++g) CHECK(strcmp(FOODS[f].name, FOODS[g].name) != 0, "food twice");
    }
    for (int e = 0; e < SEED_COUNT; ++e) {
        CHECK(SEEDS[e].travel != SEEDS[e].mistaken, "%s mistaken for itself", SEEDS[e].name);
        CHECK(!travelTooClose(SEEDS[e].travel, SEEDS[e].mistaken), "%s mistaken too close", SEEDS[e].name);
        CHECK(!(SEEDS[e].never & ((1u << SEEDS[e].travel) | (1u << SEEDS[e].mistaken))), "%s never-mask", SEEDS[e].name);
        for (int g = 0; g < e; ++g) CHECK(strcmp(SEEDS[e].name, SEEDS[g].name) != 0, "seed twice");
    }
    for (int m = 0; m < MEMBER_COUNT; ++m)
        for (int g = 0; g < m; ++g) CHECK(strcmp(MEMBERS[m].name, MEMBERS[g].name) != 0, "member twice");
    /* Every answer a table can give is the answer to at least one entry. */
    for (int p = 0; p < PART_COUNT; ++p) {
        bool any = false;
        for (int f = 0; f < FOOD_COUNT; ++f) any = any || FOODS[f].part == p;
        CHECK(any, "no food for part %d", p);
    }
    for (int t = 0; t < TRAVEL_COUNT; ++t) {
        bool any = false;
        for (int e = 0; e < SEED_COUNT; ++e) any = any || SEEDS[e].travel == t;
        CHECK(any, "no seed travels by %s", TRAVEL_NAMES[t]);
    }
    for (int gr = 0; gr < GROUP_COUNT; ++gr) {
        bool any = false;
        for (int m = 0; m < MEMBER_COUNT; ++m) any = any || MEMBERS[m].group == gr;
        CHECK(any, "no plant in group %s", GROUP_NAMES[gr]);
    }
    printf("%d questions over %d levels (%d written)\n", total, LEVEL_COUNT, ROW_COUNT);
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
