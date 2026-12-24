// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: spanish

// Host-side test of src/games/SpanishCourse.h.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/spanish_course_test.cpp -o spanish_course_test && ./spanish_course_test
//
// Every word folds to ASCII with nothing left over and fits where it is
// drawn: a button (16 characters at font 2, falling back to font 1), the
// panel at font 4 (17), and the pair line and the tip at font 1 (52). Every
// topic has at least four words with no two the same either way round. For
// every question of every level, with many seeds: four different options,
// none showing the same text, the answer where it says, every wrong option
// from the answer's topic, and the answer on every button about as often.
#include "SpanishCourse.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace SpanishCourse;

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            if (failures <= 20) {                                             \
                printf("FAIL %s:%d: ", __FILE__, __LINE__);                   \
                printf(__VA_ARGS__);                                          \
                printf("\n");                                                 \
            }                                                                 \
        }                                                                     \
    } while (0)

static size_t foldedLen(const char* s) {
    Folded f;
    fold(s, f);
    CHECK(f.clean, "folds cleanly: %s", s);
    for (uint8_t i = 0; i < f.marks; ++i) {
        CHECK(f.at[i] < strlen(f.text), "mark inside the word: %s", s);
        const char c = f.text[f.at[i]];
        CHECK(c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'n',
              "mark on a vowel or n: %s", s);
    }
    return strlen(f.text);
}

int main() {
    /* The folding itself. */
    {
        Folded f;
        fold("el pájaro", f);
        CHECK(strcmp(f.text, "el pajaro") == 0 && f.marks == 1 && f.at[0] == 4 &&
                  f.mark[0] == Mark::Acute,
              "pajaro: %s", f.text);
        fold("mañana", f);
        CHECK(strcmp(f.text, "manana") == 0 && f.marks == 1 && f.at[0] == 2 &&
                  f.mark[0] == Mark::Tilde,
              "manana: %s", f.text);
        fold("pingüino", f);
        CHECK(strcmp(f.text, "pinguino") == 0 && f.mark[0] == Mark::Diaeresis, "diaeresis");
        fold("¿qué?", f);
        CHECK(!f.clean, "an inverted question mark is refused");
        fold("Él", f);
        CHECK(!f.clean, "a capital accented letter is refused");
    }

    CHECK(WORD_COUNT * 2 <= Course::QuestionDeck::MAX_ITEMS, "the mixed level fits a deck");

    for (uint16_t w = 0; w < WORD_COUNT; ++w) {
        CHECK(WORDS[w].topic >= 1 && WORDS[w].topic < LEVEL_COUNT, "topic of %s", WORDS[w].en);
        CHECK(foldedLen(WORDS[w].es) <= 16, "button: %s", WORDS[w].es);
        CHECK(foldedLen(WORDS[w].en) <= 16, "button: %s", WORDS[w].en);
        char line[96];
        pairLine(w, line, sizeof(line));
        CHECK(foldedLen(line) <= 52, "pair line: %s", line);
        CHECK(tipFor(w) != nullptr && strlen(tipFor(w)) <= 52, "tip for %s", WORDS[w].en);
        for (uint16_t v = 0; v < w; ++v) {
            if (WORDS[v].topic != WORDS[w].topic) continue;
            CHECK(strcmp(WORDS[v].es, WORDS[w].es) != 0, "twice: %s", WORDS[w].es);
            CHECK(strcmp(WORDS[v].en, WORDS[w].en) != 0, "twice: %s", WORDS[w].en);
        }
    }

    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        char line[64];
        CHECK(levelLine(level, line, sizeof(line)) <= LEVEL_LINE_MAX, "level line %d", level);
        CHECK(wordCount(level) >= 4, "level %d has four words", level);
        const uint16_t pool = poolSize(level);
        CHECK(pool <= Course::QuestionDeck::MAX_ITEMS, "pool %d", level);
        uint32_t place[4] = {};
        for (uint16_t item = 0; item < pool; ++item) {
            for (uint32_t seed = 1; seed < 80; seed += 3) {
                Question q;
                make(level, item, seed * 2654435761u + item * 40503u, q);
                CHECK(q.correct < 4 && q.options[q.correct] == q.word, "answer placed");
                CHECK(inLevel(level, q.word), "word in level");
                CHECK(q.ask == (item % 2 == 0 ? Ask::Meaning : Ask::Say), "direction");
                ++place[q.correct];
                for (int i = 0; i < 4; ++i) {
                    CHECK(WORDS[q.options[i]].topic == WORDS[q.word].topic, "same topic");
                    for (int j = 0; j < i; ++j) {
                        CHECK(q.options[i] != q.options[j], "L%d %s twice", level, WORDS[q.word].en);
                        CHECK(strcmp(optionText(q, i), optionText(q, j)) != 0, "same text");
                    }
                }
            }
        }
        /* Every button carries the answer about a quarter of the time. */
        uint32_t total = place[0] + place[1] + place[2] + place[3];
        for (int i = 0; i < 4; ++i) {
            CHECK(place[i] * 100 >= total * 20 && place[i] * 100 <= total * 30,
                  "level %d button %d has the answer %u of %u", level, i,
                  static_cast<unsigned>(place[i]), static_cast<unsigned>(total));
        }
        /* Each word comes up exactly twice in a pass: once each way. */
        for (uint16_t w = 0; w < WORD_COUNT; ++w) {
            if (!inLevel(level, w)) continue;
            int meaning = 0, say = 0;
            for (uint16_t item = 0; item < pool; ++item) {
                Question q;
                make(level, item, 7, q);
                if (q.word != w) continue;
                q.ask == Ask::Meaning ? ++meaning : ++say;
            }
            CHECK(meaning == 1 && say == 1, "L%d %s asked %d/%d", level, WORDS[w].en, meaning, say);
        }
    }
    printf("%u words, %u levels\n", static_cast<unsigned>(WORD_COUNT),
           static_cast<unsigned>(LEVEL_COUNT));
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
