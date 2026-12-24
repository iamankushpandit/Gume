// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: the levels, the words and the puzzle generator. Pure C++ --
 * no Arduino, no drawing, no clock, no random() -- so that
 * test/host/word_search_course_test.cpp can build thousands of puzzles on a
 * desk and prove each one is fair: every word placed exactly once, in a
 * direction its level allows, and nothing else in the grid a player should
 * not find there.
 *
 * A puzzle is a function of (level, seed). The game passes esp_random(). */

#include <stdint.h>
#include <string.h>

#include "ui/Lang.h"

namespace WordSearch {

constexpr uint8_t MAX_ROWS = 8;
constexpr uint8_t MAX_COLS = 10;
constexpr uint8_t MAX_WORDS = 8;
constexpr uint8_t MAX_LEN = 6;

/* The eight directions a word can run, as (row step, column step). A level
 * allows a set of them, as bits of a mask: reading the way a page reads
 * first, then down, then the two slants that still read left to right, and
 * only then every direction backwards. */
enum Dir : uint8_t { E, S, SE, NE, W, N, NW, SW, DIR_COUNT };
constexpr int8_t DR[DIR_COUNT] = {0, 1, 1, -1, 0, -1, -1, 1};
constexpr int8_t DC[DIR_COUNT] = {1, 0, 1, 1, -1, 0, -1, -1};
constexpr uint8_t dirBit(Dir d) { return static_cast<uint8_t>(1u << d); }
constexpr uint8_t ALL_DIRS = 0xFF;

struct Level {
    const char* name;      // under the level number; 11 characters at most
    uint8_t rows;
    uint8_t cols;
    uint8_t words;
    uint8_t minLen;
    uint8_t maxLen;
    uint8_t dirs;          // dirBit(Dir) for each direction allowed
};

constexpr Level LEVELS[] = {
    {Lang::key("Across"),      5, 6,  3, 3, 4, dirBit(E)},
    {Lang::key("Down too"),    6, 6,  4, 3, 4, static_cast<uint8_t>(dirBit(E) | dirBit(S))},
    {Lang::key("Longer"),      6, 7,  5, 3, 5, static_cast<uint8_t>(dirBit(E) | dirBit(S))},
    {Lang::key("Slant"),       7, 7,  5, 3, 5, static_cast<uint8_t>(dirBit(E) | dirBit(S) | dirBit(SE))},
    {Lang::key("Both slants"), 7, 8,  6, 4, 5, static_cast<uint8_t>(dirBit(E) | dirBit(S) | dirBit(SE) | dirBit(NE))},
    {Lang::key("Backwards"),   7, 9,  6, 4, 6, static_cast<uint8_t>(dirBit(E) | dirBit(S) | dirBit(SE) | dirBit(NE) |
                                                            dirBit(W) | dirBit(N))},
    {Lang::key("Every way"),   8, 9,  7, 4, 6, ALL_DIRS},
    {Lang::key("Big grid"),    8, 10, 8, 4, 6, ALL_DIRS},
};
constexpr uint8_t LEVEL_COUNT = sizeof(LEVELS) / sizeof(LEVELS[0]);

static_assert(LEVELS[LEVEL_COUNT - 2].words < MAX_WORDS,
              "below the top level the list leaves room for how many puzzles are to go");

inline const Level& levelOf(uint8_t level) {
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    return LEVELS[level - 1];
}

/* Every word a puzzle may hide: things a young player can name, three to six
 * letters. No palindrome (it would be found twice, once each way) and nothing
 * on the BLOCKED list inside a word or its reverse; the host test holds both. */
constexpr const char* WORDS[] = {
    "CAT", "DOG", "SUN", "HAT", "CUP", "BUS", "BEE", "OWL", "FOX", "PIG",
    "HEN", "COW", "ANT", "BAT", "CAR", "BOX", "JAM", "PEN", "MAP", "NET",
    "EGG", "ICE", "KEY", "LEG", "ARM", "EAR", "SEA", "SKY", "TOY", "RUG",
    "FIG", "YAK", "EMU", "ELF", "GEM", "INK", "JAR", "LOG", "MUD", "NUT",
    "OAK", "PAN", "RAT", "VAN", "WEB", "ZIP", "BED", "BUG", "CAB", "DEN",
    "FROG", "FISH", "BEAR", "LION", "DUCK", "GOAT", "MOON", "STAR", "TREE",
    "RAIN", "SNOW", "LEAF", "SEED", "BOAT", "SHIP", "KITE", "BALL", "DRUM",
    "BELL", "CAKE", "MILK", "RICE", "CORN", "PEAR", "LIME", "PLUM", "SOCK",
    "SHOE", "COAT", "DOOR", "LAMP", "DESK", "BOOK", "WOLF", "DEER", "SEAL",
    "CRAB", "MOTH", "SWAN", "HILL", "LAKE", "ROCK", "SAND", "WIND", "GOLD",
    "RING", "NEST", "FARM", "ROAD",
    "APPLE", "GRAPE", "LEMON", "MANGO", "TIGER", "ZEBRA", "HORSE", "GOOSE",
    "MOUSE", "SNAKE", "CLOUD", "RIVER", "STORM", "PLANT", "TRAIN", "TRUCK",
    "PIANO", "CHAIR", "TABLE", "CLOCK", "BREAD", "HONEY", "WATER", "BEACH",
    "OCEAN", "EARTH", "MAPLE", "ROBIN", "EAGLE", "OTTER", "CAMEL", "PANDA",
    "KOALA", "PLATE", "BRUSH", "PAINT",
    "RABBIT", "TURTLE", "MONKEY", "DONKEY", "PARROT", "PENCIL", "BUTTON",
    "GARDEN", "FOREST", "ORANGE", "CARROT", "BANANA", "CASTLE", "ROCKET",
    "PLANET", "SUMMER", "WINTER", "BASKET", "JACKET", "TOMATO", "PEANUT",
    "KITTEN", "PUPPET", "SPIDER",
};
constexpr uint16_t WORD_COUNT = sizeof(WORDS) / sizeof(WORDS[0]);

/* Strings the filler letters must never spell, in any of the eight
 * directions. A grid of random letters spells things nobody chose; on a
 * console handed to young players, a few of those are not acceptable, so a
 * filling that makes one is thrown away and made again. Short on purpose:
 * three or four letters catch every longer word built on them. */
constexpr const char* BLOCKED[] = {
    "ASS", "SEX", "FUC", "FUK", "FCK", "SHIT", "PISS", "CRAP", "DAMN", "HELL",
    "DICK", "COCK", "CUM", "TIT", "NUDE", "POO", "PEE", "BUM", "KILL", "DIE",
    "GUN", "HATE", "DUMB", "UGLY", "FAT", "NAZI", "KKK", "WTF",
};
constexpr uint8_t BLOCKED_COUNT = sizeof(BLOCKED) / sizeof(BLOCKED[0]);

struct Placed {
    uint16_t word;         // index into WORDS
    uint8_t row, col;      // the first letter
    uint8_t dir;
    uint8_t len;
    uint8_t endRow() const { return static_cast<uint8_t>(row + DR[dir] * (len - 1)); }
    uint8_t endCol() const { return static_cast<uint8_t>(col + DC[dir] * (len - 1)); }
};

struct Puzzle {
    uint8_t level = 1;
    uint8_t rows = 0;
    uint8_t cols = 0;
    uint8_t count = 0;
    char grid[MAX_ROWS][MAX_COLS] = {};
    Placed words[MAX_WORDS] = {};
};

/* xorshift32: small, and the same on every platform. */
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed != 0 ? seed : 0x9E3779B9u) {}
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    uint32_t below(uint32_t n) { return n == 0 ? 0 : next() % n; }
};

namespace detail {

inline bool contains(const char* hay, const char* needle) {
    return strstr(hay, needle) != nullptr;
}

inline void reversed(const char* in, char* out) {
    const size_t n = strlen(in);
    for (size_t i = 0; i < n; ++i) out[i] = in[n - 1 - i];
    out[n] = '\0';
}

/* Does either word read inside the other, either way round? Two such words
 * in one puzzle would let a player find one inside the other. */
inline bool overlapping(const char* a, const char* b) {
    char ra[MAX_LEN + 1];
    reversed(a, ra);
    return contains(a, b) || contains(b, a) || contains(ra, b) || contains(b, ra);
}

/* How many times `s` reads in the grid, over every start and direction. */
inline uint16_t occurrences(const Puzzle& p, const char* s) {
    const int8_t len = static_cast<int8_t>(strlen(s));
    uint16_t found = 0;
    for (int8_t r = 0; r < p.rows; ++r) {
        for (int8_t c = 0; c < p.cols; ++c) {
            if (p.grid[r][c] != s[0]) continue;
            for (uint8_t d = 0; d < DIR_COUNT; ++d) {
                const int8_t er = static_cast<int8_t>(r + DR[d] * (len - 1));
                const int8_t ec = static_cast<int8_t>(c + DC[d] * (len - 1));
                if (er < 0 || er >= p.rows || ec < 0 || ec >= p.cols) continue;
                bool all = true;
                for (int8_t i = 1; i < len && all; ++i) {
                    all = p.grid[r + DR[d] * i][c + DC[d] * i] == s[i];
                }
                if (all) ++found;
            }
        }
    }
    return found;
}

inline bool tryPlace(Puzzle& p, const char* w, uint8_t dirs, Rng& rng, Placed& out) {
    const int8_t len = static_cast<int8_t>(strlen(w));
    for (uint8_t attempt = 0; attempt < 120; ++attempt) {
        uint8_t d = static_cast<uint8_t>(rng.below(DIR_COUNT));
        if ((dirs & (1u << d)) == 0) continue;
        const int8_t r = static_cast<int8_t>(rng.below(p.rows));
        const int8_t c = static_cast<int8_t>(rng.below(p.cols));
        const int8_t er = static_cast<int8_t>(r + DR[d] * (len - 1));
        const int8_t ec = static_cast<int8_t>(c + DC[d] * (len - 1));
        if (er < 0 || er >= p.rows || ec < 0 || ec >= p.cols) continue;
        bool fits = true;
        for (int8_t i = 0; i < len && fits; ++i) {
            const char there = p.grid[r + DR[d] * i][c + DC[d] * i];
            fits = there == '\0' || there == w[i];
        }
        if (!fits) continue;
        for (int8_t i = 0; i < len; ++i) p.grid[r + DR[d] * i][c + DC[d] * i] = w[i];
        out.row = static_cast<uint8_t>(r);
        out.col = static_cast<uint8_t>(c);
        out.dir = d;
        out.len = static_cast<uint8_t>(len);
        return true;
    }
    return false;
}

/* Is the filled grid fair: each word once, nothing blocked anywhere? */
inline bool fair(const Puzzle& p) {
    for (uint8_t i = 0; i < p.count; ++i) {
        if (occurrences(p, WORDS[p.words[i].word]) != 1) return false;
    }
    for (uint8_t b = 0; b < BLOCKED_COUNT; ++b) {
        if (occurrences(p, BLOCKED[b]) != 0) return false;
    }
    return true;
}

}  // namespace detail

/* Builds a puzzle for `level` from `seed`. False only if every attempt
 * failed, which the host test shows does not happen; the game deals another
 * seed if it ever did. `words` is how many to hide, or 0 for the level's own
 * number: two players sharing a console get four at every level
 * (WordSearchTurns.h). */
inline bool make(uint8_t level, uint32_t seed, Puzzle& out, uint8_t words = 0) {
    const Level& L = levelOf(level);
    const uint8_t want = words == 0 ? L.words : words > MAX_WORDS ? MAX_WORDS : words;
    Rng rng(seed);
    for (uint8_t attempt = 0; attempt < 40; ++attempt) {
        Puzzle p;
        p.level = level < 1 ? 1 : level > LEVEL_COUNT ? LEVEL_COUNT : level;
        p.rows = L.rows;
        p.cols = L.cols;

        /* The words: distinct, the right lengths, none inside another. */
        uint16_t chosen[MAX_WORDS];
        uint8_t n = 0;
        for (uint16_t tries = 0; tries < 2000 && n < want; ++tries) {
            const uint16_t w = static_cast<uint16_t>(rng.below(WORD_COUNT));
            const size_t len = strlen(WORDS[w]);
            if (len < L.minLen || len > L.maxLen) continue;
            bool ok = true;
            for (uint8_t i = 0; i < n && ok; ++i) {
                ok = chosen[i] != w && !detail::overlapping(WORDS[chosen[i]], WORDS[w]);
            }
            if (ok) chosen[n++] = w;
        }
        if (n < want) continue;

        /* Longest first: they are the hardest to fit. */
        for (uint8_t i = 1; i < n; ++i) {
            const uint16_t w = chosen[i];
            uint8_t j = i;
            while (j > 0 && strlen(WORDS[chosen[j - 1]]) < strlen(WORDS[w])) {
                chosen[j] = chosen[j - 1];
                --j;
            }
            chosen[j] = w;
        }

        bool placed = true;
        for (uint8_t i = 0; i < n && placed; ++i) {
            p.words[i].word = chosen[i];
            placed = detail::tryPlace(p, WORDS[chosen[i]], L.dirs, rng, p.words[i]);
        }
        if (!placed) continue;
        p.count = n;

        /* Fill the rest, half from the puzzle's own letters so the hidden
         * words do not stand out against a different alphabet. */
        char own[MAX_WORDS * MAX_LEN];
        uint8_t ownCount = 0;
        for (uint8_t i = 0; i < n; ++i) {
            for (const char* c = WORDS[chosen[i]]; *c != '\0'; ++c) own[ownCount++] = *c;
        }
        for (uint8_t fill = 0; fill < 30; ++fill) {
            Puzzle f = p;
            for (uint8_t r = 0; r < f.rows; ++r) {
                for (uint8_t c = 0; c < f.cols; ++c) {
                    if (f.grid[r][c] != '\0') continue;
                    f.grid[r][c] = rng.below(2) == 0
                        ? own[rng.below(ownCount)]
                        : static_cast<char>('A' + rng.below(26));
                }
            }
            if (detail::fair(f)) {
                /* The list beside the grid reads in alphabetical order. */
                for (uint8_t i = 1; i < f.count; ++i) {
                    const Placed w = f.words[i];
                    uint8_t j = i;
                    while (j > 0 && strcmp(WORDS[f.words[j - 1].word], WORDS[w.word]) > 0) {
                        f.words[j] = f.words[j - 1];
                        --j;
                    }
                    f.words[j] = w;
                }
                out = f;
                return true;
            }
        }
    }
    return false;
}

/* Are two cells the ends of a straight line a word could run along? */
inline bool inLine(uint8_t r1, uint8_t c1, uint8_t r2, uint8_t c2) {
    const int dr = static_cast<int>(r2) - r1;
    const int dc = static_cast<int>(c2) - c1;
    if (dr == 0 && dc == 0) return false;
    return dr == 0 || dc == 0 || dr == dc || dr == -dc;
}

/* The word whose two ends are these cells, in either order; -1 for none. */
inline int8_t wordAt(const Puzzle& p, uint8_t r1, uint8_t c1, uint8_t r2, uint8_t c2) {
    for (uint8_t i = 0; i < p.count; ++i) {
        const Placed& w = p.words[i];
        const bool forward = w.row == r1 && w.col == c1 && w.endRow() == r2 && w.endCol() == c2;
        const bool back = w.row == r2 && w.col == c2 && w.endRow() == r1 && w.endCol() == c1;
        if (forward || back) return static_cast<int8_t>(i);
    }
    return -1;
}

/* A line made by taps, one letter at a time -- how a finger tapping plays,
 * and the only way the d-pad's selector can, since its press is a tap at a
 * cell's middle. The first tap holds a start; every later tap in a straight
 * line from it moves the held end there. The line is judged only when it is
 * a word, so R, E, D finds RED and so does R then D; a line that is not a
 * word yet simply stays held, and is not a slip. A tap off the line starts a
 * new one there; a tap on either end lets go of the whole line. Cells are
 * row * cols + col; `none` is the value for no cell. */
enum class Tap : uint8_t {
    Start,    // hold this cell as a new start (anything held is let go)
    LetGo,    // let go of the line
    Extend,   // the held end moves to this cell; not a word (yet)
    Word,     // start to this cell is a word: judge it
};
inline Tap tapStep(const Puzzle& p, uint8_t cols, uint8_t none,
                   uint8_t start, uint8_t end, uint8_t cell) {
    if (start == none) return Tap::Start;
    if (cell == start || cell == end) return Tap::LetGo;
    const uint8_t r1 = start / cols, c1 = start % cols;
    const uint8_t r2 = cell / cols, c2 = cell % cols;
    if (!inLine(r1, c1, r2, c2)) return Tap::Start;
    return wordAt(p, r1, c1, r2, c2) >= 0 ? Tap::Word : Tap::Extend;
}

/* Does word `i` cover this cell? */
inline bool covers(const Placed& w, uint8_t r, uint8_t c) {
    for (uint8_t k = 0; k < w.len; ++k) {
        if (w.row + DR[w.dir] * k == r && w.col + DC[w.dir] * k == c) return true;
    }
    return false;
}

}  // namespace WordSearch
