// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: wordsearch

// Host-side test of src/games/WordSearchCourse.h: every level builds a fair
// puzzle. The header is pure C++, and this file is what proves it.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/word_search_course_test.cpp -o word_search_course_test && ./word_search_course_test
//
// For thousands of seeds on every level: the puzzle builds; each word is
// placed in a direction its level allows, has a length its level allows, and
// reads exactly once in the finished grid; no word sits inside another; no
// blocked string reads anywhere; and wordAt() finds every word from either
// end. Then the word list itself: no palindromes, nothing blocked inside a
// word or its reverse, every letter A-Z, and each level's names fit.

#include "WordSearchCourse.h"

#include <cstdio>
#include <cstring>

namespace W = WordSearch;

static int failures = 0;
#define CHECK(cond, ...)                                       \
    do {                                                       \
        if (!(cond)) {                                         \
            if (++failures <= 20) {                            \
                std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                      \
                std::printf("\n");                             \
            }                                                  \
        }                                                      \
    } while (0)

static void testWordList() {
    for (uint16_t i = 0; i < W::WORD_COUNT; ++i) {
        const char* w = W::WORDS[i];
        const size_t n = std::strlen(w);
        CHECK(n >= 3 && n <= W::MAX_LEN, "%s: length %zu", w, n);
        char rev[W::MAX_LEN + 1];
        W::detail::reversed(w, rev);
        CHECK(std::strcmp(w, rev) != 0, "%s is a palindrome", w);
        for (size_t k = 0; k < n; ++k) CHECK(w[k] >= 'A' && w[k] <= 'Z', "%s: not A-Z", w);
        for (uint8_t b = 0; b < W::BLOCKED_COUNT; ++b) {
            CHECK(!W::detail::contains(w, W::BLOCKED[b]) && !W::detail::contains(rev, W::BLOCKED[b]),
                  "%s contains %s", w, W::BLOCKED[b]);
        }
        for (uint16_t j = 0; j < i; ++j) CHECK(std::strcmp(w, W::WORDS[j]) != 0, "%s twice", w);
    }
}

static void testLevels() {
    for (uint8_t level = 1; level <= W::LEVEL_COUNT; ++level) {
        const W::Level& L = W::levelOf(level);
        CHECK(std::strlen(L.name) <= 11, "level %u name too long", level);
        CHECK(L.rows <= W::MAX_ROWS && L.cols <= W::MAX_COLS && L.words <= W::MAX_WORDS,
              "level %u too big", level);
        uint16_t pool = 0;
        for (uint16_t i = 0; i < W::WORD_COUNT; ++i) {
            const size_t n = std::strlen(W::WORDS[i]);
            if (n >= L.minLen && n <= L.maxLen) ++pool;
        }
        CHECK(pool >= 4 * L.words, "level %u: only %u words to draw from", level, pool);
    }
}

static void testPuzzles() {
    unsigned built = 0;
    for (uint8_t level = 1; level <= W::LEVEL_COUNT; ++level) {
        const W::Level& L = W::levelOf(level);
        for (uint32_t seed = 1; seed <= 3000; ++seed) {
            W::Puzzle p;
            const bool ok = W::make(level, seed * 2654435761u, p);
            CHECK(ok, "level %u seed %u did not build", level, seed);
            if (!ok) continue;
            ++built;
            CHECK(p.rows == L.rows && p.cols == L.cols && p.count == L.words,
                  "level %u seed %u: shape", level, seed);
            for (uint8_t r = 0; r < p.rows; ++r) {
                for (uint8_t c = 0; c < p.cols; ++c) {
                    CHECK(p.grid[r][c] >= 'A' && p.grid[r][c] <= 'Z', "empty cell");
                }
            }
            for (uint8_t i = 0; i < p.count; ++i) {
                const W::Placed& w = p.words[i];
                const char* s = W::WORDS[w.word];
                CHECK(std::strlen(s) == w.len && w.len >= L.minLen && w.len <= L.maxLen,
                      "level %u: %s has the wrong length", level, s);
                CHECK((L.dirs & (1u << w.dir)) != 0, "level %u: %s runs a way not allowed", level, s);
                CHECK(w.endRow() < p.rows && w.endCol() < p.cols, "%s runs off the grid", s);
                for (uint8_t k = 0; k < w.len; ++k) {
                    CHECK(p.grid[w.row + W::DR[w.dir] * k][w.col + W::DC[w.dir] * k] == s[k],
                          "%s is not where it says", s);
                }
                CHECK(W::detail::occurrences(p, s) == 1, "level %u seed %u: %s reads %u times",
                      level, seed, s, W::detail::occurrences(p, s));
                CHECK(W::wordAt(p, w.row, w.col, w.endRow(), w.endCol()) == i, "%s not found forward", s);
                CHECK(W::wordAt(p, w.endRow(), w.endCol(), w.row, w.col) == i, "%s not found backward", s);
                CHECK(W::inLine(w.row, w.col, w.endRow(), w.endCol()), "%s not in a line", s);
                for (uint8_t j = 0; j < i; ++j) {
                    CHECK(!W::detail::overlapping(s, W::WORDS[p.words[j].word]), "%s inside another", s);
                    CHECK(std::strcmp(W::WORDS[p.words[j].word], s) < 0, "list not alphabetical");
                }
            }
            for (uint8_t b = 0; b < W::BLOCKED_COUNT; ++b) {
                CHECK(W::detail::occurrences(p, W::BLOCKED[b]) == 0, "level %u seed %u spells %s",
                      level, seed, W::BLOCKED[b]);
            }
        }
    }
    std::printf("built %u puzzles\n", built);
}

static void testLines() {
    CHECK(W::inLine(0, 0, 0, 3), "across");
    CHECK(W::inLine(0, 0, 3, 3), "slant");
    CHECK(W::inLine(3, 0, 0, 3), "up slant");
    CHECK(!W::inLine(0, 0, 1, 2), "knight");
    CHECK(!W::inLine(2, 2, 2, 2), "one cell");
}

/* A line made by taps, on a puzzle of one word laid by hand: RED across the
 * top row from (0,0). Cells are row * MAX_COLS + col. */
static void testTaps() {
    W::Puzzle p;
    p.rows = 5;
    p.cols = 5;
    p.count = 1;
    p.words[0] = W::Placed{0, 0, 0, 0, 3};   // dir 0 is across
    const uint8_t N = 0xFF, C = W::MAX_COLS;
    const uint8_t R = 0, E = 1, D = 2, below = C, knight = static_cast<uint8_t>(C + 2);
    CHECK(W::tapStep(p, C, N, N, N, R) == W::Tap::Start, "first tap holds a start");
    CHECK(W::tapStep(p, C, N, R, N, E) == W::Tap::Extend, "R then E is held, not wrong");
    CHECK(W::tapStep(p, C, N, R, E, D) == W::Tap::Word, "R, E, D finds RED");
    CHECK(W::tapStep(p, C, N, R, N, D) == W::Tap::Word, "R then D finds RED");
    CHECK(W::tapStep(p, C, N, D, N, R) == W::Tap::Word, "D then R finds RED backwards");
    CHECK(W::tapStep(p, C, N, R, N, R) == W::Tap::LetGo, "the start again lets go");
    CHECK(W::tapStep(p, C, N, R, E, E) == W::Tap::LetGo, "the held end again lets go");
    CHECK(W::tapStep(p, C, N, R, E, below) == W::Tap::Extend, "a turn along another line moves the end");
    CHECK(W::tapStep(p, C, N, R, E, knight) == W::Tap::Start, "off every line starts again");
}

int main() {
    testWordList();
    testLevels();
    testLines();
    testTaps();
    testPuzzles();
    if (failures != 0) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("word_search_course_test: all passed\n");
    return 0;
}
