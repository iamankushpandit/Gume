// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: wordsearch

// Host-side test of src/games/WordSearchNoList.h: Word Search with no word
// list, where any real word a player can see in the grid counts.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/word_search_no_list_test.cpp src/games/MirabbleRules.cpp src/games/MirabbleWordTable.cpp src/games/MirabbleEasyWordTable.cpp -o word_search_no_list_test && ./word_search_no_list_test
//
// On 800 dealt puzzles: every hidden word is found from either end and only
// once; no line of two letters, or of one that is not straight, is an answer;
// every line that spells a word counts, whichever way it was marked, and one
// that spells none does not. On a grid written out here: a word inside a
// word, a word that reads as another backwards, and the same one twice, DAD
// from its other end among them. A line for each hidden word fills in the
// order they are found, and a word nobody hid fills none. And the course's answer: all of the hidden words, or all but one.

#include "MirabbleWords.h"
#include "WordSearchNoList.h"

#include <cstdio>
#include <cstring>

namespace W = WordSearch;

static int failures = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            if (++failures <= 20) {                              \
                std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                        \
                std::printf("\n");                               \
            }                                                    \
        }                                                        \
    } while (0)

static bool real(const char* t, uint8_t n) { return n <= Mb::MAX_WORD_LEN && Mb::isWord(t, n); }

static W::Find line(int r1, int c1, int r2, int c2) {
    W::Find f;
    f.from = static_cast<uint8_t>(r1 * W::MAX_COLS + c1);
    f.to = static_cast<uint8_t>(r2 * W::MAX_COLS + c2);
    return f;
}
static W::Find turned(const W::Find& f) {
    W::Find b;
    b.from = f.to;
    b.to = f.from;
    return b;
}

int main() {
    unsigned extras = 0, puzzles = 0;
    for (uint8_t level = 1; level <= W::LEVEL_COUNT; ++level) {
        for (uint32_t seed = 1; seed <= 100; ++seed) {
            W::Puzzle p;
            CHECK(W::make(level, seed * 7919u, p), "level %u seed %u: no puzzle", level, static_cast<unsigned>(seed));
            ++puzzles;
            W::Finds finds;
            uint8_t found = 0;
            CHECK(W::bitsIn(found) == 0 && p.count == W::levelOf(level).words, "level %u hides %u words", level, p.count);
            for (uint8_t i = 0; i < p.count; ++i) {
                const W::Placed& w = p.words[i];
                const W::Find ends = line(w.row, w.col, w.endRow(), w.endCol());
                const W::Look1 a = W::lookAt(p, found, finds, ends, real);
                const W::Look1 b = W::lookAt(p, found, finds, turned(ends), real);
                CHECK(a.what == W::Seen::Hidden && a.word == i, "%s is not found from its start", W::WORDS[w.word]);
                CHECK(b.what == W::Seen::Hidden && b.word == i, "%s is not found from its end", W::WORDS[w.word]);
                char text[W::MAX_COLS + 1];
                CHECK(W::readLine(p, b.find, text) == w.len && std::strcmp(text, W::WORDS[w.word]) == 0,
                      "%s reads %s", W::WORDS[w.word], text);
                found = static_cast<uint8_t>(found | (1u << i));
                finds.add(a.find);
                const W::Look1 again = W::lookAt(p, found, finds, ends, real);
                CHECK(again.what == W::Seen::Already, "%s counts twice", W::WORDS[w.word]);
            }
            CHECK(W::bitsIn(found) == p.count, "%u of %u at the end", W::bitsIn(found), p.count);
            /* Found last first, with two of three words left: each on the
             * next line, and the missed ones after them. */
            W::Finds late;
            uint8_t some = 0;
            for (uint8_t i = p.count; i-- > 1;) {
                const W::Placed& w = p.words[i];
                late.add(line(w.row, w.col, w.endRow(), w.endCol()));
                some = static_cast<uint8_t>(some | (1u << i));
                const uint8_t n = W::bitsIn(some);
                CHECK(n == p.count - i, "%u found, %u said", p.count - i, n);
                unsigned seen = 0;
                for (uint8_t k = 0; k < p.count; ++k) {
                    const int8_t word = W::wordOnLine(p, late, some, k);
                    CHECK(word >= 0 && (k < n ? word == p.count - 1 - k : (some & (1u << word)) == 0),
                          "line %u has word %d with %u found", k, word, n);
                    seen |= 1u << word;
                }
                CHECK(seen == (1u << p.count) - 1, "a hidden word has no line");
                CHECK(W::wordOnLine(p, late, some, p.count) == -1, "a line too many");
            }
            /* Every other line on the grid. */
            for (int from = 0; from < p.rows * W::MAX_COLS; ++from) {
                for (int to = 0; to < p.rows * W::MAX_COLS; ++to) {
                    const int r1 = from / W::MAX_COLS, c1 = from % W::MAX_COLS;
                    const int r2 = to / W::MAX_COLS, c2 = to % W::MAX_COLS;
                    if (c1 >= p.cols || c2 >= p.cols) continue;
                    const W::Find f = line(r1, c1, r2, c2);
                    const W::Look1 s = W::lookAt(p, found, finds, f, real);
                    char t[W::MAX_COLS + 1], u[W::MAX_COLS + 1];
                    const uint8_t n = W::readLine(p, f, t);
                    W::readLine(p, turned(f), u);
                    if (n < W::SHORTEST) {
                        CHECK(s.what == W::Seen::Slip, "a line of %u letters is an answer", n);
                    } else if (finds.has(f) || ((!real(t, n) || std::strcmp(t, u) == 0) && finds.has(turned(f)))) {
                        CHECK(s.what == W::Seen::Already, "%s is not known", t);
                    } else if (real(t, n) || real(u, n)) {
                        CHECK(s.what == W::Seen::Extra, "%s / %s is a word and does not count", t, u);
                        ++extras;
                    } else {
                        CHECK(s.what == W::Seen::NoWord, "%s counts", t);
                    }
                }
            }
        }
    }
    CHECK(extras > 0, "no grid held a word nobody hid");

    /* CARROT hidden across, with RAT down from its second R. */
    W::Puzzle p;
    p.level = 8;
    p.rows = 3;
    p.cols = 6;
    p.count = 1;
    const char* rows[3] = {"CARROT", "XQZAXQ", "QXQTZX"};
    for (int r = 0; r < 3; ++r) std::memcpy(p.grid[r], rows[r], 6);
    for (uint16_t i = 0; i < W::WORD_COUNT; ++i) {
        if (std::strcmp(W::WORDS[i], "CARROT") == 0) p.words[0].word = i;
    }
    p.words[0].dir = W::E;
    p.words[0].len = 6;
    W::Finds finds;
    CHECK(W::lookAt(p, 0, finds, line(0, 0, 0, 2), real).what == W::Seen::Extra, "CAR inside CARROT does not count");
    finds.add(line(0, 0, 0, 2));
    CHECK(W::lookAt(p, 0, finds, line(0, 5, 0, 0), real).what == W::Seen::Hidden, "CARROT after CAR");
    CHECK(W::lookAt(p, 0, finds, line(0, 3, 2, 3), real).what == W::Seen::Extra, "RAT does not count");
    finds.add(line(0, 3, 2, 3));
    W::Find extra;
    CHECK(W::hiddenAt(p, line(0, 0, 0, 5)) == 0 && W::hiddenAt(p, line(0, 0, 0, 2)) == -1, "CAR is CARROT");
    CHECK(W::extraAt(p, finds, 0, extra) && extra.to == 2 * W::MAX_COLS + 3 && W::extraAt(p, finds, 1, extra) &&
              extra.to == 2 && !W::extraAt(p, finds, 2, extra),
          "the extra words are not RAT and then CAR");
    CHECK(W::wordOnLine(p, finds, 0, 0) == 0 && W::wordOnLine(p, finds, 0, 1) == -1, "a word nobody hid has a line");
    CHECK(W::lookAt(p, 0, finds, line(0, 3, 2, 3), real).what == W::Seen::Already, "RAT counts twice");
    CHECK(W::lookAt(p, 0, finds, line(2, 3, 0, 3), real).what == W::Seen::Extra, "TAR, RAT backwards, does not count");
    CHECK(W::lookAt(p, 0, finds, line(0, 0, 1, 2), real).what == W::Seen::Slip, "a crooked line is an answer");
    CHECK(W::lookAt(p, 0, finds, line(1, 0, 1, 5), real).what == W::Seen::NoWord, "XQZAXQ is a word");

    /* DAD reads the same from both ends: marked from the other one it is the
     * same find. A second DAD somewhere else is another. */
    const char* dads[3] = {"DADQXZ", "XQZXQZ", "ZXQDAD"};
    for (int r = 0; r < 3; ++r) std::memcpy(p.grid[r], dads[r], 6);
    p.count = 0;
    for (int way = 0; way < 2; ++way) {
        const W::Find dad = way == 0 ? line(0, 0, 0, 2) : line(0, 2, 0, 0);
        W::Finds one;
        CHECK(W::lookAt(p, 0, one, dad, real).what == W::Seen::Extra, "DAD does not count");
        one.add(dad);
        CHECK(W::lookAt(p, 0, one, dad, real).what == W::Seen::Already, "DAD counts twice");
        CHECK(W::lookAt(p, 0, one, turned(dad), real).what == W::Seen::Already, "DAD counts again from its other end");
        CHECK(W::lookAt(p, 0, one, line(2, 3, 2, 5), real).what == W::Seen::Extra, "another DAD does not count");
    }

    /* However many are found, the list never runs over. */
    for (unsigned i = 0; i < 300; ++i) finds.add(line(0, 0, 0, static_cast<int>(i % 6)));
    CHECK(finds.count == W::MAX_FINDS, "%u finds kept", finds.count);

    CHECK(W::rightWithNoList(0x07, 3) && W::rightWithNoList(0x05, 3) && !W::rightWithNoList(0x01, 3),
          "three hidden: all or two are right, one is not");
    CHECK(W::rightWithNoList(0xFF, 8) && W::rightWithNoList(0x7F, 8) && !W::rightWithNoList(0x3F, 8),
          "eight hidden: all or seven are right, six are not");

    if (failures != 0) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("ok: %u puzzles, %u lines spelling a word nobody hid\n", puzzles, extras);
    return 0;
}
