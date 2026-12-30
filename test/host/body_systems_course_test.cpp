// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: bodysystems

// Host-side test of src/games/BodySystemsCourse.h and BodySystemsLayout.h:
// every question Body Systems can ask, and where its screen puts them.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/body_systems_course_test.cpp -o body_systems_course_test && ./body_systems_course_test
//
// For every item of all twelve levels, with many seeds: four different
// answers, as many right ones as are asked for, a question and a fact that
// fit their room, an order whose four steps are the way's own in its order,
// a place to tap that is the next one of the way and stands apart from the
// other three, an odd one out that is in no way part of the system named, and
// for a job or a named part no wrong system that is true of it too
// (ALSO_TRUE). No question about where blood is made calls a bone wrong, and
// nothing travels the way while it is being put in order. A deck covers each level before
// it repeats. The four lettered places stand clear of each other beside the
// body, both ways up.
#include "BodySystemsCourse.h"
#include "BodySystemsLayout.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

using namespace BodySystemsCourse;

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
    for (const char* p = text; *p;) {
        while (*p == ' ') ++p;
        int w = 0;
        while (p[w] && p[w] != ' ') ++w;
        if (w == 0) break;
        if (w > width) return 99;
        if (col > 0 && col + 1 + w > width) {
            ++lines;
            col = 0;
        }
        col += (col > 0 ? 1 : 0) + w;
        p += w;
    }
    return lines;
}

static const Part* partCalled(const char* name, uint8_t system) {
    for (const Part& p : PARTS) {
        if (p.system == system && strcmp(p.name, name) == 0) return &p;
    }
    return nullptr;
}

static void words() {
    /* The room, in letters of Text at its widest common advance: the
     * question has three lines, the fact three beside its mark, an answer
     * two lines upright. */
    auto sentence = [](const char* t) {
        const char last = t[strlen(t) - 1];
        return last == '.' || last == '?' || last == '!';
    };
    for (const LevelText& l : LEVELS) CHECK(linesFor(l.intro, 14) <= 8, "the opening is long: %s", l.intro);
    for (const Part& p : PARTS) {
        CHECK(linesFor(p.ask, 25) <= 3 && sentence(p.ask), "ask: %s", p.ask);
        CHECK(linesFor(p.fact, 23) <= 3 && sentence(p.fact), "fact: %s", p.fact);
        CHECK(linesFor(p.name, 12) <= 2, "name: %s", p.name);
        CHECK(p.fits & in(p.system), "%s does not fit its own system", p.name);
        for (const Part& o : PARTS) {
            if (&o == &p) continue;
            CHECK(strcmp(o.ask, p.ask) != 0, "asked twice: %s", p.ask);
            CHECK(o.system != p.system || strcmp(o.name, p.name) != 0, "twice: %s", p.name);
        }
    }
    for (const Journey& j : JOURNEYS) {
        CHECK(linesFor(j.text, 25) <= 3 && sentence(j.text), "text: %s", j.text);
        CHECK(linesFor(j.fact, 23) <= 3 && sentence(j.fact), "fact: %s", j.fact);
        CHECK(j.count >= 4 && j.count <= STEPS_MAX, "%s", j.text);
        const bool mapped = somewhere(j.steps[0].spot);
        for (uint8_t i = 0; i < STEPS_MAX; ++i) {
            CHECK((j.steps[i].name != nullptr) == (i < j.count), "%s: step %d", j.text, i);
            if (i >= j.count) continue;
            CHECK(linesFor(j.steps[i].name, 12) <= 2, "step: %s", j.steps[i].name);
            CHECK(somewhere(j.steps[i].spot) == mapped, "%s: %s has no place", j.text, j.steps[i].name);
        }
    }
    for (const Job& j : JOBS) {
        CHECK(linesFor(j.ask, 25) <= 3, "ask: %s", j.ask);
        CHECK(linesFor(j.fact, 23) <= 3, "fact: %s", j.fact);
    }
    for (const Row& r : ROWS) {
        CHECK(linesFor(r.text, 25) <= 3, "text: %s", r.text);
        CHECK(linesFor(r.fact, 23) <= 3, "fact: %s", r.fact);
        for (const char* o : r.options) CHECK(linesFor(o, 12) <= 2, "option: %s", o);
    }
    for (const Team& t : TEAMS) {
        CHECK(linesFor(t.text, 25) <= 3, "text: %s", t.text);
        CHECK(linesFor(t.fact, 23) <= 3, "fact: %s", t.fact);
    }
}

/* Written here by hand, not taken from the table: systems that a part lit at
 * level 1 is also in, or could well be said to be. */
struct Also {
    const char* part;
    uint8_t system;
};
static const Also ALSO_TRUE[] = {
    {"Ribs", BREATHING},       {"Nose", SENSES},           {"Nose", DEFENCES},
    {"Nose", NERVES},          {"Windpipe", DEFENCES},     {"Air tubes", DEFENCES},
    {"Air sacs", BLOOD},       {"Diaphragm", MUSCLES},     {"Heart", MUSCLES},
    {"Teeth", BONES},          {"Food pipe", MUSCLES},     {"Stomach", MUSCLES},
    {"Stomach", DEFENCES},     {"Small intestine", MUSCLES}, {"Large intestine", MUSCLES},
    {"Large intestine", WATER}, {"Liver", BLOOD},          {"Liver", WATER},
    {"Brain", SENSES},         {"Brain", HORMONES},        {"Spinal cord", SENSES},
    {"Leg nerve", SENSES},     {"Skin", DEFENCES},         {"Skin", WATER},
    {"Skin", NERVES},          {"Eyes", NERVES},           {"Ears", NERVES},
    {"Ears", BONES},           {"Tongue", NERVES},         {"Tongue", DIGESTION},
    {"Tongue", MUSCLES},       {"Kidneys", BLOOD},         {"Kidneys", HORMONES},
    {"Ureters", MUSCLES},      {"Bladder", MUSCLES},       {"Lymph nodes", BLOOD},
    {"Pituitary", NERVES},     {"Pituitary", WATER},       {"Adrenal glands", NERVES},
    {"Adrenal glands", WATER}, {"Pancreas", DIGESTION},
};
/* Words other games and screens say with a meaning, or a case, of their own:
 * using one here changes what they say in another language. */
static const char* const NOT_OURS[] = {
    "Listening", "Your bones", "While asleep", "While eating", "While reading",
    "Asleep", "Veins", "Breathing", "Hearing",
};
static const Part* partNamed(const char* name) {
    for (const Part& p : PARTS) if (name && strcmp(p.name, name) == 0) return &p;
    return nullptr;
}

static int kinds[LEVEL_COUNT + 1][3];

static void questions() {
    int all = 0;
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        const uint16_t pool = poolSize(level);
        all += pool;
        CHECK(pool >= 14 && pool <= 256, "level %d has %d questions", level, pool);
        for (uint16_t item = 0; item < pool; ++item) {
            for (uint32_t seed = 1; seed <= 200; ++seed) {
                Question q;
                make(level, item, seed * 2654435761u, q);
                if (seed == 1) ++kinds[level][static_cast<int>(q.kind)];
                CHECK(q.text && q.fact && *q.text && *q.fact, "level %d item %d says nothing", level, item);
                int right = 0;
                for (int i = 0; i < 4; ++i) {
                    CHECK(q.option[i] && *q.option[i], "level %d item %d: no answer %d", level, item, i);
                    if (!q.option[i]) continue;
                    right += q.rank[i] != WRONG;
                    for (int k = 0; k < i; ++k) {
                        CHECK(q.option[k] && strcmp(q.option[i], q.option[k]) != 0,
                              "level %d item %d: %s twice", level, item, q.option[i]);
                    }
                }
                for (int i = 0; i < 4; ++i) {
                    for (const char* w : NOT_OURS) {
                        CHECK(!q.option[i] || strcmp(q.option[i], w) != 0, "level %d: \"%s\" is another screen's word", level, w);
                    }
                    /* White blood cells and antibodies fight germs in an eye
                     * too, so what tears do has to be something else. */
                    CHECK(q.rank[i] == WRONG || !q.option[i] || strcmp(q.option[i], "Tears") != 0 || q.odd ||
                          !strstr(q.text, "germ"), "%s: not only tears", q.text);
                }
                CHECK(right == q.need, "level %d item %d: %d right, %d asked for", level, item, right, q.need);

                CHECK((strstr(q.text, "%s") != nullptr) == (q.about != nullptr), "level %d: %s names nothing",
                      level, q.text);
                if (q.about) {
                    char said[120];
                    snprintf(said, sizeof(said), q.text, q.about);
                    CHECK(linesFor(said, 25) <= 3, "text: %s", said);
                }
                /* One part on the body, lit before it is answered, is named. */
                CHECK(!q.litFirst || (partNamed(q.about) && somewhere(q.lit)), "level %d item %d lights what it does not name",
                      level, item);
                CHECK(mayGoRound(q, false) == (q.kind == Kind::Pick) && mayGoRound(q, true),
                      "level %d item %d: what travels gives it away", level, item);
                if (strstr(q.text, "blood cells")) {
                    for (int i = 0; i < 4; ++i) {
                        const Part* p = partNamed(q.option[i]);
                        CHECK(q.rank[i] == 0 || !p || p->system != BONES, "%s: %s is right too", q.text, q.option[i]);
                    }
                }

                if (q.kind == Kind::Order) {
                    const Journey& j = JOURNEYS[q.journey];
                    const char* in[4] = {};
                    for (int i = 0; i < 4; ++i) if (q.rank[i] < 4) in[q.rank[i]] = q.option[i];
                    int at = -1;
                    for (int s = 0; s + 4 <= j.count; ++s) if (in[0] == j.steps[s].name) at = s;
                    CHECK(at >= 0, "level %d item %d is not from its way", level, item);
                    for (int i = 0; at >= 0 && i < 4; ++i) {
                        CHECK(in[i] == j.steps[at + i].name, "level %d item %d: step %d", level, item, i);
                    }
                } else if (q.kind == Kind::Next) {
                    const Journey& j = JOURNEYS[q.journey];
                    CHECK(q.reached + 1 < j.count, "level %d item %d is past the end", level, item);
                    for (int i = 0; i < 4; ++i) {
                        CHECK(somewhere(q.spot[i]), "%s has no place", q.option[i]);
                        CHECK(strcmp(q.option[i], j.steps[q.reached].name) != 0, "%s: it is there already", j.text);
                        if (q.rank[i] == 0) CHECK(q.option[i] == j.steps[q.reached + 1].name, "%s", j.text);
                        for (int k = 0; k < i; ++k) {
                            const int dx = q.spot[i].x - q.spot[k].x, dy = q.spot[i].y - q.spot[k].y;
                            CHECK(dx * dx + dy * dy >= 36, "%s: %s and %s are one place", j.text,
                                  q.option[i], q.option[k]);
                        }
                    }
                    BodySystemsLayout::Pin pin[4];
                    BodySystemsLayout::pins(q.spot, pin);
                    for (const auto& L : {BodySystemsLayout::LANDSCAPE, BodySystemsLayout::PORTRAIT}) {
                        for (int i = 0; i < 4; ++i) {
                            const auto a = BodySystemsLayout::pinBox(L, pin[i]);
                            CHECK(a.x >= L.body.x && a.y >= L.body.y && a.x + a.w <= L.body.x + L.body.w &&
                                  a.y + a.h <= L.body.y + L.body.h, "%s: a letter leaves the column", j.text);
                            for (int k = 0; k < i; ++k) {
                                const auto b = BodySystemsLayout::pinBox(L, pin[k]);
                                CHECK(a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h + 2 <= b.y ||
                                      b.y + b.h + 2 <= a.y, "%s: two letters on each other", j.text);
                                CHECK(pin[i].letter != pin[k].letter, "%s: a letter twice", j.text);
                            }
                        }
                    }
                } else if (q.odd) {
                    const uint8_t system = systemOf(level);
                    CHECK(q.about && strcmp(q.about, systemName(system)) == 0, "level %d does not say which system", level);
                    /* "Muscles" alone could mean that a tendon is not one. */
                    CHECK(strstr(q.text, "system") != nullptr, "%s: a system, or a kind of part?", q.text);
                    for (int i = 0; i < 4; ++i) {
                        if (q.rank[i] == 0) {
                            CHECK(q.after < SYSTEM_COUNT && partCalled(q.option[i], q.after) &&
                                  !(partCalled(q.option[i], q.after)->fits & in(system)),
                                  "%s is in %s", q.option[i], systemName(system));
                        } else {
                            CHECK(partCalled(q.option[i], system), "%s is not", q.option[i]);
                        }
                    }
                } else if (level == 1 && q.about) {
                    const Part* p = partNamed(q.about);
                    for (int i = 0; p && i < 4; ++i) {
                        for (uint8_t s = 0; s < SYSTEM_COUNT; ++s) {
                            if (systemName(s) != q.option[i]) continue;
                            CHECK((q.rank[i] == 0) == (s == p->system), "%s: %s", q.about, q.option[i]);
                            if (q.rank[i] == 0) continue;
                            CHECK(!(p->fits & in(s)), "%s is in %s too", q.about, q.option[i]);
                            for (const Also& a : ALSO_TRUE) {
                                CHECK(a.system != s || strcmp(a.part, q.about) != 0, "%s is in %s too", q.about, q.option[i]);
                            }
                        }
                    }
                } else if (level == 1) {
                    for (const Job& j : JOBS) {
                        if (j.ask != q.text) continue;
                        for (int i = 0; i < 4; ++i) {
                            for (uint8_t s = 0; s < SYSTEM_COUNT; ++s) {
                                if (systemName(s) != q.option[i]) continue;
                                CHECK((q.rank[i] == 0) == (s == j.system), "%s: %s", j.ask, q.option[i]);
                                CHECK(!(j.also & in(s)) , "%s: %s could be right", j.ask, q.option[i]);
                            }
                        }
                    }
                }
            }
        }
        /* The deck deals a level without repeating until it has gone round. */
        Course::QuestionDeck deck;
        deck.reset(pool);
        bool seen[256] = {};
        int fresh = 0;
        uint32_t r = 12345;
        for (int i = 0; i < pool * 7 / 8; ++i) {
            r = r * 1103515245u + 12345u;
            const uint16_t item = deck.next(r >> 8);
            CHECK(item < pool, "level %d dealt %d", level, item);
            if (item < pool && !seen[item]) {
                seen[item] = true;
                ++fresh;
            }
        }
        CHECK(fresh == pool * 7 / 8, "level %d repeated in its first %d", level, pool * 7 / 8);
        printf("level %2d %-18s %3d questions: %d picked, %d put in order, %d on the body\n", level,
               levelName(level), pool, kinds[level][0], kinds[level][1], kinds[level][2]);
    }
    printf("%d questions\n", all);
    CHECK(all >= 200, "only %d questions", all);
}

int main() {
    words();
    questions();
    if (failures) {
        printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    printf("body systems: %d checks passed\n", checks);
    return 0;
}
