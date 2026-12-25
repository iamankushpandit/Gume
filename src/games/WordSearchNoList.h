// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search with no word list: the rules. Pure C++ like WordSearchCourse.h,
 * and proved by test/host/word_search_no_list_test.cpp.
 *
 * The grid is a puzzle as ever, but nobody says what is hidden in it. The
 * player marks whatever words they can see and is told how many they have
 * found; Done, or the last hidden word, ends it, and the ones they missed
 * light up.
 *
 *  - Any real word of three letters or more counts, hidden there or not: CAR
 *    inside CARROT, TAR in RAT read backwards, one the other letters happen
 *    to spell. A player who can see a word is never told it is not there.
 *  - A line reads the way it was marked; only if that is no word, the other
 *    way. A hidden word still to be found is found from either end.
 *  - Each word counts once. RAT and TAR on one line are two words; DAD reads
 *    the same from both ends, so marked from the other one it is found
 *    already.
 *  - The course asks about the hidden words alone, because only they are the
 *    same for everybody: all but one of them is right. It is a course of its
 *    own (NO_LIST_TRACK), so the two ways of playing alone each keep their
 *    own level. */

#include <stdint.h>

#include "WordSearchTurns.h"

namespace WordSearch {

constexpr uint8_t NO_LIST_TRACK = 1;
constexpr uint8_t MISSED_ALLOWED = 1;
/* Far more than a grid of 80 letters gives anybody. */
constexpr uint8_t MAX_FINDS = 40;

/* Is `len` letters at `text`, upper case, a word? */
using IsWord = bool (*)(const char* text, uint8_t len);

/* A word found, as the two cells it reads from and to (row * MAX_COLS + col). */
struct Find {
    uint8_t from = 0, to = 0;
};

struct Finds {
    Find list[MAX_FINDS];
    uint8_t count = 0;
    bool has(const Find& f) const {
        for (uint8_t i = 0; i < count; ++i) {
            if (list[i].from == f.from && list[i].to == f.to) return true;
        }
        return false;
    }
    void add(const Find& f) {
        if (count < MAX_FINDS) list[count++] = f;
    }
};

/* The letters from one cell to another, into `out` (MAX_COLS + 1), and how
 * many; 0 if the two are not in a line. */
inline uint8_t readLine(const Puzzle& p, const Find& f, char* out) {
    const int r1 = f.from / MAX_COLS, c1 = f.from % MAX_COLS, r2 = f.to / MAX_COLS, c2 = f.to % MAX_COLS;
    out[0] = '\0';
    if (!inLine(static_cast<uint8_t>(r1), static_cast<uint8_t>(c1), static_cast<uint8_t>(r2),
                static_cast<uint8_t>(c2))) return 0;
    const int dr = (r2 > r1) - (r2 < r1), dc = (c2 > c1) - (c2 < c1);
    uint8_t n = 0;
    for (int r = r1, c = c1;; r += dr, c += dc) {
        out[n++] = p.grid[r][c];
        if (r == r2 && c == c2) break;
    }
    out[n] = '\0';
    return n;
}

enum class Seen : uint8_t { Slip, NoWord, Already, Hidden, Extra };
struct Look1 {
    Seen what = Seen::Slip;
    int8_t word = -1;       // which hidden one, for Hidden
    Find find;              // the way it reads, for Hidden and Extra
};

/* What a line marked with no list is. `found` has a bit for each hidden word
 * found already. */
inline Look1 lookAt(const Puzzle& p, uint8_t found, const Finds& finds, const Find& line, IsWord isWord) {
    Look1 out;
    char text[MAX_COLS + 1];
    const uint8_t n = readLine(p, line, text);
    if (n < SHORTEST) return out;
    out.word = wordAt(p, static_cast<uint8_t>(line.from / MAX_COLS), static_cast<uint8_t>(line.from % MAX_COLS),
                      static_cast<uint8_t>(line.to / MAX_COLS), static_cast<uint8_t>(line.to % MAX_COLS));
    if (out.word >= 0 && (found & (1u << out.word)) == 0) {
        const Placed& w = p.words[out.word];
        out.what = Seen::Hidden;
        out.find.from = static_cast<uint8_t>(w.row * MAX_COLS + w.col);
        out.find.to = static_cast<uint8_t>(w.endRow() * MAX_COLS + w.endCol());
        return out;
    }
    out.word = -1;
    out.what = Seen::NoWord;
    bool same = true;           // DAD: it reads the same from both ends
    for (uint8_t i = 0; i < n / 2; ++i) same = same && text[i] == text[n - 1 - i];
    if (same && finds.has(Find{line.to, line.from})) {
        out.what = Seen::Already;
        out.find = Find{line.to, line.from};
        return out;
    }
    for (uint8_t way = 0; way < 2; ++way) {
        out.find.from = way == 0 ? line.from : line.to;
        out.find.to = way == 0 ? line.to : line.from;
        readLine(p, out.find, text);
        /* A hidden word is a word whatever the dictionary holds. */
        if (!finds.has(out.find) && !isWord(text, n)) continue;
        out.what = finds.has(out.find) ? Seen::Already : Seen::Extra;
        return out;
    }
    return out;
}

/* The hidden word a find is, or -1 for a word nobody hid. */
inline int8_t hiddenAt(const Puzzle& p, const Find& f) {
    for (uint8_t i = 0; i < p.count; ++i) {
        const Placed& w = p.words[i];
        if (f.from == w.row * MAX_COLS + w.col && f.to == w.endRow() * MAX_COLS + w.endCol()) return static_cast<int8_t>(i);
    }
    return -1;
}
inline uint8_t bitsIn(uint8_t bits) {
    uint8_t n = 0;
    for (; bits != 0; bits = static_cast<uint8_t>(bits & (bits - 1))) ++n;
    return n;
}
/* The panel has a line for each hidden word, and they fill in the order the
 * words are found, so that an empty one says nothing about its word. Which
 * hidden word is on `line`: the found ones first and then, for the end, the
 * missed ones. `count` lines in all, and -1 past them. */
inline int8_t wordOnLine(const Puzzle& p, const Finds& finds, uint8_t found, uint8_t line) {
    for (uint8_t i = 0; i < finds.count; ++i) {
        const int8_t word = hiddenAt(p, finds.list[i]);
        if (word >= 0 && line-- == 0) return word;
    }
    for (uint8_t i = 0; i < p.count; ++i) {
        if ((found & (1u << i)) == 0 && line-- == 0) return static_cast<int8_t>(i);
    }
    return -1;
}
/* The words nobody hid, newest first; false past the last of them. */
inline bool extraAt(const Puzzle& p, const Finds& finds, uint8_t which, Find& out) {
    for (uint8_t i = finds.count; i-- > 0;) {
        if (hiddenAt(p, finds.list[i]) >= 0 || which-- != 0) continue;
        out = finds.list[i];
        return true;
    }
    return false;
}

/* Is what was found a right answer to the course? */
inline bool rightWithNoList(uint8_t found, uint8_t count) {
    uint8_t missed = 0;
    for (uint8_t i = 0; i < count; ++i) missed = static_cast<uint8_t>(missed + ((found & (1u << i)) == 0));
    return missed <= MISSED_ALLOWED;
}

}  // namespace WordSearch
