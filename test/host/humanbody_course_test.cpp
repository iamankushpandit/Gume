// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: humanbody

// Host-side test of src/games/HumanBodyCourse.h: every question Human Body
// can ask.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/humanbody_course_test.cpp -o humanbody_course_test && ./humanbody_course_test
//
// The whole course is held to: twelve levels of at least 20 questions
// each and 300 in all. For every item of every level, with many seeds: an
// explanation of at least a sentence after every answer; the question
// within three word-wrapped lines of 25 characters, every option within 16,
// the fact within two lines of 36 (HumanBodyGame.cpp static_asserts its
// layout against those numbers); the skeleton drawn exactly for the bones
// levels and for a bone or joint; two or four different options; a part lit
// before the answer only for a where-is-it question. The generated ones
// right: the part named is the part lit, its wrong answers the nearest
// three of its kind; a job is that part's job; the step after or before
// really is. Plus a deck covering each level before repeating, no question
// written twice, and no two parts of a kind sharing a job.
#include "HumanBodyCourse.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace HumanBodyCourse;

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

static int partNamed(const char* s) {
    for (int p = 1; p < PART_COUNT; ++p)
        if (strcmp(PARTS[p].name, s) == 0) return p;
    return -1;
}

static int indexOf(const char* const* names, int n, const char* s) {
    for (int i = 0; i < n; ++i)
        if (strcmp(names[i], s) == 0) return i;
    return -1;
}

int main() {
    int total = 0;
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        char line[64];
        CHECK(levelLine(level, line, sizeof(line)) <= LEVEL_LINE_MAX, "level line %d", level);
        const uint16_t pool = poolSize(level);
        total += pool;
        /* A level is a whole topic: at least 20 questions, so the deck does
         * not come round again quickly, and room for the deck to hold. */
        CHECK(pool >= 20 && pool <= Course::QuestionDeck::MAX_ITEMS, "level %d pool %d", level, pool);
        printf("  level %2d  %-21s %3d questions (%d written, %d generated)\n", level, levelName(level),
               pool, rowCount(level), generatedCount(level));
        for (uint16_t item = 0; item < pool; ++item) {
            for (uint32_t seed = 1; seed < 400; seed += 7) {
                Question q;
                make(level, item, seed * 2654435761u, q);
                CHECK(linesFor(q.text, 25) <= 3, "L%d question too long: %s", level, q.text);
                CHECK(linesFor(q.fact, 36) <= 2, "L%d fact too long: %s", level, q.fact);
                /* Every question explains itself: a sentence, not a word. */
                CHECK(strlen(q.fact) >= 30 && q.fact[strlen(q.fact) - 1] == '.', "L%d no explanation: %s",
                      level, q.text);
                CHECK(q.count == 2 || q.count == 4, "L%d count %d", level, q.count);
                CHECK(q.part < PART_COUNT, "part");
                for (int o = 0; o < q.count; ++o) {
                    CHECK(strlen(q.options[o]) >= 1 && strlen(q.options[o]) <= 16,
                          "L%d option '%s' (%s)", level, q.options[o], q.text);
                    for (int p = 0; p < o; ++p)
                        CHECK(strcmp(q.options[o], q.options[p]) != 0, "L%d same option twice: %s / %s",
                              level, q.text, q.options[o]);
                }
                if (q.count == 2) {
                    CHECK((strcmp(q.options[0], "True") == 0 && strcmp(q.options[1], "False") == 0) ||
                              (strcmp(q.options[0], "False") == 0 && strcmp(q.options[1], "True") == 0),
                          "two options are true and false: %s", q.text);
                    CHECK(strncmp(q.text, "True or false:", 14) == 0, "says it is true or false: %s", q.text);
                }
                /* The skeleton is drawn for the whole bones level and for
                 * any bone or joint, and never for an organ alone. */
                CHECK(q.skeleton == (skeletonLevel(level) || onSkeleton(q.part)), "L%d skeleton: %s", level,
                      q.text);
                const bool generated = item >= rowCount(level);
                const Plan& plan = PLANS[level - 1];
                const bool where = generated && plan.whereKind != NO_KIND &&
                                   item - rowCount(level) < kindCount(plan.whereKind);
                CHECK(q.showFirst == where, "L%d lit before the answer: %s", level, q.text);
                if (q.showFirst) {
                    const int a = partNamed(q.options[0]);
                    CHECK(a == q.part, "%s: %s is not the part lit", q.text, q.options[0]);
                    CHECK(strcmp(q.fact, PARTS[a].fact) == 0, "fact of the part");
                    /* The three wrong answers: the same kind, and no other
                     * part of that kind nearer to the answer than they are. */
                    int far = 0;
                    for (int o = 1; o < 4; ++o) {
                        const int b = partNamed(q.options[o]);
                        CHECK(b > 0 && PARTS[b].kind == PARTS[a].kind, "%s: %s is another kind",
                              q.text, q.options[o]);
                        if (b > 0) {
                            const int d = detail::dist(PARTS[b].y, PARTS[a].y);
                            if (d > far) far = d;
                        }
                    }
                    for (int p = 1; p < PART_COUNT; ++p) {
                        if (p == a || PARTS[p].kind != PARTS[a].kind) continue;
                        bool offered = false;
                        for (int o = 1; o < 4; ++o) offered = offered || partNamed(q.options[o]) == p;
                        CHECK(offered || detail::dist(PARTS[p].y, PARTS[a].y) >= far,
                              "%s: %s is nearer than the answers offered", PARTS[a].name, PARTS[p].name);
                    }
                }
                /* A job question: the job really is that part's, and the
                 * three others belong to parts of the same kind. */
                if (generated && !where && strstr(q.text, "job") != nullptr) {
                    const bool askJob = strncmp(q.text, "What is the job", 15) == 0;
                    const int a = askJob ? -1 : partNamed(q.options[0]);
                    if (askJob) {
                        for (int p = 1; p < PART_COUNT; ++p)
                            if (PARTS[p].job && strcmp(PARTS[p].job, q.options[0]) == 0) {
                                char name[OPTION_MAX];
                                detail::withFirst(name, sizeof(name), PARTS[p].name, false);
                                CHECK(strstr(q.text, name) != nullptr, "%s -> %s", q.text, q.options[0]);
                                CHECK(q.part == p, "job question lights its part");
                            }
                    } else {
                        CHECK(a > 0 && PARTS[a].job != nullptr, "%s -> %s", q.text, q.options[0]);
                        if (a > 0 && PARTS[a].job) {
                            char job[OPTION_MAX];
                            detail::withFirst(job, sizeof(job), PARTS[a].job, false);
                            CHECK(strstr(q.text, job) != nullptr, "%s -> %s", q.text, q.options[0]);
                        }
                    }
                }
                /* A step question: the step after or before really is. */
                for (uint8_t ji = 0; ji < JOURNEY_COUNT && generated; ++ji) {
                    const Journey& jn = JOURNEYS[ji];
                    if (jn.level != level || strncmp(q.text, jn.intro, strlen(jn.intro)) != 0) continue;
                    const int a = indexOf(jn.steps, jn.count, q.options[0]);
                    CHECK(a >= 0, "step answer %s", q.options[0]);
                    for (int o = 1; o < 4; ++o) CHECK(indexOf(jn.steps, jn.count, q.options[o]) >= 0, "step option");
                    bool matched = false;
                    for (int x = 0; x < jn.count; ++x) {
                        char tail[64];
                        snprintf(tail, sizeof(tail), "what comes after the %s?", jn.lower[x]);
                        if (strstr(q.text, tail)) {
                            matched = true;
                            CHECK(a == x + 1, "%s -> %s", q.text, q.options[0]);
                        }
                        snprintf(tail, sizeof(tail), "what comes just before the %s?", jn.lower[x]);
                        if (strstr(q.text, tail)) {
                            matched = true;
                            CHECK(a == x - 1, "%s -> %s", q.text, q.options[0]);
                        }
                    }
                    CHECK(matched, "step question not recognised: %s", q.text);
                }
            }
        }
        /* The generated questions of a level are all different. */
        for (uint16_t i = rowCount(level); i < pool; ++i) {
            for (uint16_t j = rowCount(level); j < i; ++j) {
                Question a, b;
                make(level, i, 5, a);
                make(level, j, 5, b);
                CHECK(strcmp(a.text, b.text) != 0 || strcmp(a.options[0], b.options[0]) != 0,
                      "L%d generated twice: %s %s", level, a.text, a.options[0]);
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
    /* Every written row is on a level, and no question is written twice. */
    for (uint16_t i = 0; i < ROW_COUNT; ++i) {
        CHECK(ROWS[i].level >= 1 && ROWS[i].level <= LEVEL_COUNT, "row level");
        for (uint16_t j = 0; j < i; ++j)
            CHECK(strcmp(ROWS[i].question, ROWS[j].question) != 0, "written twice: %s", ROWS[i].question);
    }
    /* The skeleton has its sixteen bones, and every joint lit on it is a
     * place where two of them meet. */
    CHECK(kindCount(BONE) == 16, "bones %d", kindCount(BONE));
    for (int p = 1; p < PART_COUNT; ++p)
        CHECK(onSkeleton(p) == (PARTS[p].kind == BONE || p == SHOULDER || p == ELBOW || p == HIP || p == KNEE || p == ANKLE),
              "on the skeleton: %s", PARTS[p].name);
    /* Every part with a job has one no other part of its kind shares, and
     * every journey's steps are different words that fit a button. */
    for (int p = 1; p < PART_COUNT; ++p) {
        if (!PARTS[p].job) continue;
        CHECK(strlen(PARTS[p].job) <= 16, "job too long: %s", PARTS[p].job);
        for (int o = 1; o < p; ++o)
            CHECK(!PARTS[o].job || PARTS[o].kind != PARTS[p].kind || strcmp(PARTS[o].job, PARTS[p].job) != 0,
                  "two parts with one job: %s", PARTS[p].job);
    }
    for (uint8_t ji = 0; ji < JOURNEY_COUNT; ++ji) {
        const Journey& jn = JOURNEYS[ji];
        CHECK(jn.count >= 4 && jn.count <= STEPS_MAX, "journey %s", jn.intro);
        for (int x = 0; x < jn.count; ++x) {
            CHECK(strlen(jn.steps[x]) <= 16, "step %s", jn.steps[x]);
            for (int y = 0; y < x; ++y) CHECK(strcmp(jn.steps[x], jn.steps[y]) != 0, "step twice %s", jn.steps[x]);
        }
    }
    CHECK(total >= 300, "the whole course is %d questions", total);
    /* Every part has a name that fits a button and a fact that fits the strip. */
    for (int p = 1; p < PART_COUNT; ++p) {
        CHECK(strlen(PARTS[p].name) >= 1 && strlen(PARTS[p].name) <= 16, "part name %s", PARTS[p].name);
        CHECK(linesFor(PARTS[p].fact, 36) <= 2, "part fact too long: %s", PARTS[p].fact);
    }
    printf("%d questions over %d levels (%d written)\n", total, LEVEL_COUNT, ROW_COUNT);
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
