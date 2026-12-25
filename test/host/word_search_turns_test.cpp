// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: wordsearch

// Host-side test of src/games/WordSearchTurns.h: Word Search for two players
// passing one console.
//
// Build and run it with any host C++17 compiler, from the repository root:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games -I test/host test/host/word_search_turns_test.cpp -o word_search_turns_test && ./word_search_turns_test
//
// What a line is worth: exact, a letter too many at either end or both, two
// words in one line, part of a word, no word, a slip, a word already found.
// Then the turns, a win, a draw and who starts the next puzzle. Then four
// words on every level's grid, thousands of times, each one judged in all
// those ways where it lies, and whole matches played by guessing, which must
// always end with four points. Last, the players' two colours in every theme.

#include "WordSearchTurns.h"

#include <cstdio>
#include <cstring>

#include "Palettes.h"

namespace W = WordSearch;
using W::Verdict;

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

/* Laid by hand on 8 x 10: 0 across at (1,2)-(1,4), 1 across straight after
 * it at (1,5)-(1,7), 2 down at (3,3)-(6,3), 3 on the up slant, written
 * backwards, from (2,8) to (4,6). */
static W::Puzzle laid() {
    W::Puzzle p;
    p.rows = 8;
    p.cols = 10;
    p.count = 4;
    p.words[0] = W::Placed{0, 1, 2, W::E, 3};
    p.words[1] = W::Placed{1, 1, 5, W::E, 3};
    p.words[2] = W::Placed{2, 3, 3, W::S, 4};
    p.words[3] = W::Placed{3, 2, 8, W::SW, 3};
    return p;
}

static void is(const W::Judged& j, Verdict v, uint8_t words, const char* what) {
    CHECK(j.verdict == v && j.words == words, "%s: verdict %d words %02x", what,
          static_cast<int>(j.verdict), j.words);
}

static void testJudge() {
    const W::Puzzle p = laid();
    is(W::judge(p, 0, 1, 2, 1, 4), Verdict::Exact, 1, "exact");
    is(W::judge(p, 0, 1, 4, 1, 2), Verdict::Exact, 1, "exact, marked backwards");
    is(W::judge(p, 0, 1, 1, 1, 4), Verdict::Extra, 1, "a letter too many before it");
    is(W::judge(p, 0, 1, 2, 1, 5), Verdict::Extra, 1, "a letter too many after it");
    is(W::judge(p, 0, 1, 5, 1, 1), Verdict::Extra, 1, "a letter too many at both ends");
    is(W::judge(p, 0, 1, 2, 1, 7), Verdict::Extra, 3, "two words in one line");
    is(W::judge(p, 1, 1, 2, 1, 7), Verdict::Extra, 2, "one of the two found already");
    is(W::judge(p, 3, 1, 2, 1, 7), Verdict::NoWord, 0, "both found already");
    is(W::judge(p, 0, 2, 3, 6, 3), Verdict::Extra, 4, "down, a letter above");
    is(W::judge(p, 0, 7, 3, 3, 3), Verdict::Extra, 4, "down, marked upwards, a letter below");
    is(W::judge(p, 0, 1, 9, 4, 6), Verdict::Extra, 8, "slant, a letter before");
    is(W::judge(p, 0, 5, 5, 2, 8), Verdict::Extra, 8, "slant, marked backwards, a letter after");
    is(W::judge(p, 0, 3, 3, 5, 3), Verdict::NoWord, 0, "a word cut short");
    is(W::judge(p, 0, 1, 3, 1, 5), Verdict::NoWord, 0, "part of one word and part of the next");
    is(W::judge(p, 0, 0, 0, 0, 5), Verdict::NoWord, 0, "no word");
    is(W::judge(p, 0, 3, 0, 3, 9), Verdict::NoWord, 0, "across a word, not along it");
    is(W::judge(p, 0, 1, 2, 1, 3), Verdict::Slip, 0, "two letters");
    is(W::judge(p, 0, 1, 2, 1, 2), Verdict::Slip, 0, "one letter");
    is(W::judge(p, 0, 1, 2, 3, 3), Verdict::Slip, 0, "not a straight line");
    is(W::judge(p, 1, 1, 2, 1, 4), Verdict::FoundAlready, 0, "found already");
}

static void testTurns() {
    const W::Puzzle p = laid();
    W::Match m;
    CHECK(m.turn == 0 && m.score(0) == 0 && m.score(1) == 0, "player 1 starts, no points");
    CHECK(!m.take(W::judge(p, m.found(), 1, 2, 1, 3)) && m.turn == 0, "a slip keeps the turn");
    CHECK(m.take(W::judge(p, m.found(), 1, 2, 1, 4)), "an exact find is an answer");
    CHECK(m.score(0) == 1 && m.score(1) == 0 && m.ownerOf(0) == 0, "the finder's point");
    m.pass();
    CHECK(m.turn == 1, "player 2's turn");
    CHECK(!m.take(W::judge(p, m.found(), 1, 2, 1, 4)), "a word found already keeps the turn");
    CHECK(m.take(W::judge(p, m.found(), 2, 3, 6, 3)), "extra letters are an answer");
    CHECK(m.score(0) == 2 && m.score(1) == 0 && m.ownerOf(2) == 0, "the point goes to the other player");
    m.pass();
    CHECK(m.take(W::judge(p, m.found(), 0, 0, 0, 5)), "no word is an answer");
    CHECK(m.score(0) == 2 && m.score(1) == 0, "and nobody's point");
    m.pass();
    m.take(W::judge(p, m.found(), 1, 5, 1, 7));
    CHECK(!m.over(p.count), "one word left");
    m.pass();
    m.take(W::judge(p, m.found(), 1, 9, 4, 6));
    CHECK(m.over(p.count) && m.score(0) == 2 && m.score(1) == 2, "two each");
    CHECK(m.winner() == W::NOBODY, "two each is a draw");
    m.countPuzzle();
    CHECK(m.won[0] == 0 && m.won[1] == 0, "a draw is nobody's puzzle");
    m.nextPuzzle();
    CHECK(m.turn == 1 && m.starter == 1 && m.found() == 0, "player 2 starts the next one");
    m.owned[0] = 0x1;
    m.owned[1] = 0xE;
    CHECK(m.winner() == 1, "three to one");
    m.countPuzzle();
    m.nextPuzzle();
    CHECK(m.won[1] == 1 && m.turn == 0, "a puzzle won is kept, and player 1 starts again");
}

static void testTaps() {
    const uint8_t C = W::MAX_COLS, N = 0xFF;
    CHECK(W::twoTap(C, N, N, N, 3) == W::TwoTap::Start, "the first letter");
    CHECK(W::twoTap(C, N, 3, N, 5) == W::TwoTap::Extend, "a later letter, and no word said");
    CHECK(W::twoTap(C, N, 3, 5, 6) == W::TwoTap::Extend, "changed for a longer line");
    CHECK(W::twoTap(C, N, 3, 6, 5) == W::TwoTap::Extend, "and back");
    CHECK(W::twoTap(C, N, 3, 5, 5) == W::TwoTap::Judge, "its last letter again");
    CHECK(W::twoTap(C, N, 3, 5, 3) == W::TwoTap::LetGo, "its first letter again");
    CHECK(W::twoTap(C, N, 3, 5, static_cast<uint8_t>(2 * C + 4)) == W::TwoTap::Start, "off the line");
}

/* Every level, four words; each judged where it lies with every line that
 * runs past its ends. */
static void testPuzzles() {
    unsigned built = 0, extras = 0;
    for (uint8_t level = 1; level <= W::LEVEL_COUNT; ++level) {
        for (uint32_t seed = 1; seed <= 2000; ++seed) {
            W::Puzzle p;
            const bool ok = W::make(level, seed * 2654435761u, p, W::WORDS_FOR_TWO);
            CHECK(ok && p.count == W::WORDS_FOR_TWO, "level %u seed %u: no four words", level, seed);
            if (!ok) continue;
            ++built;
            CHECK(p.rows == W::levelOf(level).rows && p.cols == W::levelOf(level).cols, "the level's grid");
            for (uint8_t i = 0; i < p.count; ++i) {
                const W::Placed& w = p.words[i];
                CHECK(W::detail::occurrences(p, W::WORDS[w.word]) == 1, "level %u: a word reads twice", level);
                is(W::judge(p, 0, w.row, w.col, w.endRow(), w.endCol()), Verdict::Exact,
                   static_cast<uint8_t>(1u << i), "a dealt word");
                for (int before = 0; before <= 2; ++before) {
                    for (int after = before == 0 ? 1 : 0; after <= 2; ++after) {
                        const int r1 = w.row - W::DR[w.dir] * before, c1 = w.col - W::DC[w.dir] * before;
                        const int r2 = w.endRow() + W::DR[w.dir] * after, c2 = w.endCol() + W::DC[w.dir] * after;
                        if (r1 < 0 || c1 < 0 || r2 < 0 || c2 < 0 || r1 >= p.rows || r2 >= p.rows ||
                            c1 >= p.cols || c2 >= p.cols) continue;
                        const W::Judged j = W::judge(p, 0, static_cast<uint8_t>(r1), static_cast<uint8_t>(c1),
                                                     static_cast<uint8_t>(r2), static_cast<uint8_t>(c2));
                        CHECK(j.verdict == Verdict::Extra && (j.words & (1u << i)) != 0,
                              "level %u: %d before and %d after %s", level, before, after, W::WORDS[w.word]);
                        ++extras;
                    }
                }
            }
        }
    }
    std::printf("built %u puzzles of four words, %u lines with extra letters\n", built, extras);
}

/* Matches played with random lines and now and then a right one: they end,
 * with four points between the two and each word one player's. */
static void testMatches() {
    W::Rng rng(20261223);
    unsigned draws = 0, wins[2] = {0, 0};
    W::Match m;
    for (int game = 0; game < 2000; ++game) {
        W::Puzzle p;
        const uint8_t level = static_cast<uint8_t>(1 + game % W::LEVEL_COUNT);
        if (!W::make(level, rng.next(), p, W::WORDS_FOR_TWO)) continue;
        int lines = 0;
        while (!m.over(p.count) && lines++ < 5000) {
            uint8_t r1 = static_cast<uint8_t>(rng.below(p.rows)), c1 = static_cast<uint8_t>(rng.below(p.cols));
            uint8_t r2 = static_cast<uint8_t>(rng.below(p.rows)), c2 = static_cast<uint8_t>(rng.below(p.cols));
            if (rng.below(8) == 0) {
                const W::Placed& w = p.words[rng.below(p.count)];
                r1 = w.row, c1 = w.col, r2 = w.endRow(), c2 = w.endCol();
            }
            const uint8_t before = m.found();
            const W::Judged j = W::judge(p, before, r1, c1, r2, c2);
            CHECK((j.words & before) == 0, "a word given twice");
            if (m.take(j)) m.pass();
            CHECK((m.owned[0] & m.owned[1]) == 0, "a word of both players");
        }
        CHECK(m.over(p.count) && m.score(0) + m.score(1) == 4, "four words, four points");
        const uint8_t w = m.winner();
        if (w == W::NOBODY) ++draws; else ++wins[w];
        m.countPuzzle();
        const uint8_t started = m.starter;
        m.nextPuzzle();
        CHECK(m.starter == W::Match::other(started), "the other player starts");
    }
    CHECK(m.won[0] == wins[0] && m.won[1] == wins[1], "puzzles won");
    CHECK(draws > 0 && wins[0] > 0 && wins[1] > 0, "each ending is reached");
    std::printf("matches: %u and %u won, %u drawn\n", wins[0], wins[1], draws);
}

/* The two players' marks are seen on a cell in every theme (3:1, the floor
 * for a graphic), and are not one colour in any. */
static void testColours() {
    for (const Palette& p : readPalettes()) {
        const uint16_t two = W::secondColour(p.accent, p.warning, p.text);
        CHECK(W::colourGap(p.accent, two) >= 100, "%s: the players' colours are %d apart", p.name.c_str(),
              W::colourGap(p.accent, two));
        std::printf("  %-14s player 2 is the %s, %d apart\n", p.name.c_str(),
                    two == p.warning ? "warning" : "text", W::colourGap(p.accent, two));
    }
}

int main() {
    testJudge();
    testTurns();
    testTaps();
    testPuzzles();
    testMatches();
    testColours();
    if (failures != 0) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("word_search_turns_test: all passed\n");
    return 0;
}
