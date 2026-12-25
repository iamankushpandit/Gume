// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: crossword

// Host-side test of src/games/CrosswordCourse.h: every level builds a fair
// crossword. The header is pure C++, and this file is what proves it.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/crossword_course_test.cpp -o crossword_course_test && ./crossword_course_test
//
// The word list first: every word is capitals of a length the course uses,
// none twice, and every clue a sentence short enough for the panel. Then, for
// thousands of seeds on every level: the puzzle builds and fits the screen's
// grid; it has the level's number of words, of the level's lengths, none
// twice; every word's letters are where the grid says; every square belongs to
// one word or to two crossing ones; every run of two or more letters across or
// down is exactly one of the puzzle's words; the words are all joined; and the
// clues are in reading order. Then the tiles.

#include "CrosswordCourse.h"

#include <cstdio>
#include <cstring>

namespace X = Crossword;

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

static void testEntries() {
    for (uint16_t i = 0; i < X::ENTRY_COUNT; ++i) {
        const char* w = X::ENTRIES[i].word;
        const char* clue = X::ENTRIES[i].clue;
        const size_t n = std::strlen(w);
        CHECK(n >= X::MIN_LEN && n <= X::MAX_LEN, "%s: length %zu", w, n);
        for (const char* c = w; *c; ++c) CHECK(*c >= 'A' && *c <= 'Z', "%s: not capitals", w);
        const size_t cl = std::strlen(clue);
        CHECK(cl > 0 && cl <= X::CLUE_MAX, "%s: clue '%s' is %zu characters", w, clue, cl);
        CHECK(cl > 0 && clue[cl - 1] == '.', "%s: clue '%s' has no full stop", w, clue);
        CHECK(clue[0] >= 'A' && clue[0] <= 'Z', "%s: clue '%s' starts small", w, clue);
        for (uint16_t j = 0; j < i; ++j) {
            CHECK(std::strcmp(w, X::ENTRIES[j].word) != 0, "%s twice", w);
        }
    }
    for (uint8_t l = 1; l <= X::LEVEL_COUNT; ++l) {
        const X::Level& L = X::levelOf(l);
        CHECK(std::strlen(L.name) <= 11, "level %u name '%s' too long", l, L.name);
        CHECK(L.words >= 2 && L.words <= X::MAX_WORDS, "level %u words", l);
        CHECK(L.minLen >= X::MIN_LEN && L.maxLen <= X::MAX_LEN && L.minLen <= L.maxLen, "level %u lengths", l);
        CHECK(L.extras <= X::MAX_EXTRA, "level %u extras", l);
        uint16_t usable = 0;
        for (uint16_t i = 0; i < X::ENTRY_COUNT; ++i) {
            const size_t n = std::strlen(X::ENTRIES[i].word);
            if (n >= L.minLen && n <= L.maxLen) ++usable;
        }
        CHECK(usable >= 40, "level %u has only %u words to choose from", l, usable);
    }
}

/* Is every square holding a letter reachable from the first word's? */
static bool joined(const X::Puzzle& p) {
    bool seen[X::MAX_WORDS] = {};
    seen[0] = true;
    for (bool grew = true; grew;) {
        grew = false;
        for (uint8_t a = 0; a < p.count; ++a) {
            if (!seen[a]) continue;
            for (uint8_t b = 0; b < p.count; ++b) {
                if (seen[b]) continue;
                for (uint8_t k = 0; k < p.words[b].len; ++k) {
                    if (X::letterAt(p.words[a], p.words[b].rowAt(k), p.words[b].colAt(k)) >= 0) {
                        seen[b] = true;
                        grew = true;
                        break;
                    }
                }
            }
        }
    }
    for (uint8_t i = 0; i < p.count; ++i) {
        if (!seen[i]) return false;
    }
    return true;
}

/* Every maximal run of two or more letters, across or down, must be one of
 * the puzzle's words, starting where that word starts. */
static void checkRuns(const X::Puzzle& p, uint8_t level, uint32_t seed) {
    uint8_t runs = 0;
    for (uint8_t dir = X::Across; dir <= X::Down; ++dir) {
        const uint8_t lines = dir == X::Across ? p.rows : p.cols;
        const uint8_t along = dir == X::Across ? p.cols : p.rows;
        for (uint8_t line = 0; line < lines; ++line) {
            uint8_t k = 0;
            while (k < along) {
                const auto at = [&](uint8_t i) {
                    return dir == X::Across ? p.grid[line][i] : p.grid[i][line];
                };
                if (at(k) == '\0') {
                    ++k;
                    continue;
                }
                const uint8_t start = k;
                while (k < along && at(k) != '\0') ++k;
                const uint8_t len = static_cast<uint8_t>(k - start);
                if (len < 2) continue;
                ++runs;
                bool matched = false;
                for (uint8_t i = 0; i < p.count; ++i) {
                    const X::Placed& w = p.words[i];
                    const uint8_t r = dir == X::Across ? line : start;
                    const uint8_t c = dir == X::Across ? start : line;
                    if (w.dir == dir && w.row == r && w.col == c && w.len == len) matched = true;
                }
                CHECK(matched, "level %u seed %u: a run of %u letters that is no word", level, seed, len);
            }
        }
    }
    CHECK(runs == p.count, "level %u seed %u: %u runs for %u words", level, seed, runs, p.count);
}

static void testPuzzles() {
    uint32_t built = 0;
    uint32_t sizes[X::LEVEL_COUNT + 1][2] = {};
    for (uint8_t level = 1; level <= X::LEVEL_COUNT; ++level) {
        const X::Level& L = X::levelOf(level);
        for (uint32_t seed = 1; seed <= 3000; ++seed) {
            X::Puzzle p;
            const bool ok = X::make(level, seed * 2654435761u, p);
            CHECK(ok, "level %u seed %u: no puzzle", level, seed);
            if (!ok) continue;
            ++built;
            sizes[level][0] += p.rows;
            sizes[level][1] += p.cols;
            CHECK(p.level == level, "level stored");
            CHECK(p.count == L.words, "level %u: %u words", level, p.count);
            CHECK(p.rows >= 1 && p.rows <= X::MAX_ROWS && p.cols >= 1 && p.cols <= X::MAX_COLS,
                  "level %u seed %u: %ux%u", level, seed, p.rows, p.cols);
            uint8_t cover[X::MAX_ROWS][X::MAX_COLS] = {};
            for (uint8_t i = 0; i < p.count; ++i) {
                const X::Placed& w = p.words[i];
                CHECK(w.len == std::strlen(w.word()), "length stored");
                CHECK(w.len >= L.minLen && w.len <= L.maxLen, "level %u: %s is the wrong length", level, w.word());
                for (uint8_t j = 0; j < i; ++j) CHECK(p.words[j].entry != w.entry, "%s twice", w.word());
                for (uint8_t k = 0; k < w.len; ++k) {
                    const uint8_t r = w.rowAt(k), c = w.colAt(k);
                    CHECK(r < p.rows && c < p.cols, "%s off the grid", w.word());
                    if (r >= p.rows || c >= p.cols) continue;
                    CHECK(p.grid[r][c] == w.word()[k], "%s: letter %u disagrees", w.word(), k);
                    ++cover[r][c];
                    CHECK(X::letterAt(w, r, c) == k, "letterAt");
                }
                if (i > 0) {
                    const X::Placed& q = p.words[i - 1];
                    const bool inOrder = q.dir < w.dir ||
                        (q.dir == w.dir && (q.row < w.row || (q.row == w.row && q.col < w.col)));
                    CHECK(inOrder, "level %u seed %u: clues out of order", level, seed);
                }
            }
            for (uint8_t r = 0; r < p.rows; ++r) {
                for (uint8_t c = 0; c < p.cols; ++c) {
                    CHECK((p.grid[r][c] == '\0') == (cover[r][c] == 0), "a letter no word covers");
                    CHECK(cover[r][c] <= 2, "three words in one square");
                }
            }
            // The grid is the words' bounding box: nothing wasted round it.
            bool top = false, bottom = false, left = false, right = false;
            for (uint8_t c = 0; c < p.cols; ++c) {
                top |= p.grid[0][c] != '\0';
                bottom |= p.grid[p.rows - 1][c] != '\0';
            }
            for (uint8_t r = 0; r < p.rows; ++r) {
                left |= p.grid[r][0] != '\0';
                right |= p.grid[r][p.cols - 1] != '\0';
            }
            CHECK(top && bottom && left && right, "level %u seed %u: an empty edge", level, seed);
            CHECK(joined(p), "level %u seed %u: words not all joined", level, seed);
            checkRuns(p, level, seed);
        }
    }
    std::printf("%u puzzles built\n", built);
    for (uint8_t level = 1; level <= X::LEVEL_COUNT; ++level) {
        std::printf("  level %u (%s): average %.1f x %.1f\n", level, X::levelOf(level).name,
                    sizes[level][0] / 3000.0, sizes[level][1] / 3000.0);
    }
}

static void testTiles() {
    for (uint32_t seed = 1; seed < 2000; ++seed) {
        const char* need = "PLANET";
        char tiles[X::MAX_TILES];
        const uint8_t extras = static_cast<uint8_t>(seed % (X::MAX_EXTRA + 1));
        const uint8_t n = X::makeTiles(need, 6, extras, seed, tiles);
        CHECK(n == 6 + extras, "tile count");
        // Every needed letter is there as many times as it is needed.
        for (const char* c = need; *c; ++c) {
            uint8_t want = 0, have = 0;
            for (const char* d = need; *d; ++d) want = static_cast<uint8_t>(want + (*d == *c));
            for (uint8_t i = 0; i < n; ++i) have = static_cast<uint8_t>(have + (tiles[i] == *c));
            CHECK(have >= want, "seed %u: %c missing", seed, *c);
        }
        for (uint8_t i = 0; i < n; ++i) CHECK(tiles[i] >= 'A' && tiles[i] <= 'Z', "tile not a letter");
    }
}

int main() {
    testEntries();
    testPuzzles();
    testTiles();
    if (failures == 0) {
        std::printf("crossword_course_test: all checks passed (%u words)\n", X::ENTRY_COUNT);
        return 0;
    }
    std::printf("crossword_course_test: %d failure(s)\n", failures);
    return 1;
}
