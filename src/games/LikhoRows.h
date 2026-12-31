// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Where a player is in the barakhadi: which rows are written, and the row and
 * the sign they are on, so that whoever leaves in the middle of a row comes
 * back to that sign, and whoever looks at another letter loses nothing. A row is one letter with each of its matras.
 *
 * Kept whole in one blob per player, KEY; Guest's is dropped like every Guest
 * write. Pure: test/host/likho_rows_test.cpp. */

#include <stdint.h>

namespace LikhoRows {

constexpr const char* KEY = "rows";
constexpr uint8_t VERSION = 1;
constexpr uint8_t MOST_ROWS = 40;
constexpr uint8_t MOST_SIGNS = 16;
constexpr uint8_t NO_SIGN = 0xFF;

struct Place {
    uint8_t version;
    uint8_t row;                     // the row being written, or written last
    uint8_t sign;                    // the sign of it that is up
    uint8_t open;                    // left in the middle of it
    uint16_t written[MOST_ROWS];     // each row's signs written this time round, a bit each
    uint8_t done[MOST_ROWS / 8];     // rows written whole, ever
    uint8_t spare[3];
};
static_assert(sizeof(Place) == 92, "a saved place changed its size");

constexpr uint16_t whole(uint8_t signs) { return static_cast<uint16_t>((1u << signs) - 1); }

inline bool isDone(const Place& p, uint8_t row) { return (p.done[row / 8] >> (row % 8) & 1) != 0; }

inline uint8_t doneCount(const Place& p, uint8_t rows) {
    uint8_t n = 0;
    for (uint8_t r = 0; r < rows; ++r) n = static_cast<uint8_t>(n + (isDone(p, r) ? 1 : 0));
    return n;
}

inline Place fresh() {
    Place p{};
    p.version = VERSION;
    return p;
}

/* What was read back. Nothing, or another version, is a fresh start; a place
 * this table does not have is the first row again, with the rows written kept.
 * `signsIn` gives how many signs a row has. */
template <class SignsIn>
Place restored(const Place& read, uint8_t rows, SignsIn signsIn) {
    if (read.version != VERSION) return fresh();
    Place p = read;
    for (uint8_t r = 0; r < MOST_ROWS; ++r) {
        if (r >= rows || (p.written[r] & ~whole(signsIn(r))) != 0) p.written[r] = 0;
    }
    if (p.row >= rows || p.sign >= signsIn(p.row)) p.row = p.sign = p.open = 0;
    return p;
}

/** Some of the row is written and some is not. */
inline bool underWay(const Place& p, uint8_t signs) { return p.written[p.row] != 0 && p.written[p.row] != whole(signs); }


/** A sign written. True when that made the row whole. */
inline bool wrote(Place& p, uint8_t sign, uint8_t signs) {
    uint16_t& written = p.written[p.row];
    const uint16_t before = written;
    written = static_cast<uint16_t>(written | 1u << sign);
    if (written != whole(signs) || before == written) return false;
    p.done[p.row / 8] = static_cast<uint8_t>(p.done[p.row / 8] | 1u << (p.row % 8));
    return true;
}

/* Past the last sign: the first one passed by, or NO_SIGN when the row is
 * written whole. */
inline uint8_t missed(const Place& p, uint8_t signs) {
    for (uint8_t s = 0; s < signs; ++s) {
        if ((p.written[p.row] >> s & 1) == 0) return s;
    }
    return NO_SIGN;
}

/** Open a row: the sign it was left at if it was the last one open, its first
 *  sign not written if another was, and from the start when it is whole. */
inline void openRow(Place& p, uint8_t row, uint8_t signs) {
    const bool same = row == p.row;
    p.row = row;
    p.open = 1;
    if (underWay(p, signs)) {
        if (!same) p.sign = missed(p, signs);
        return;
    }
    p.sign = 0;
    p.written[row] = 0;
}

/** The row to write next: the first after `row` not written yet, round to the
 *  beginning; with every other one written, simply the next. */
inline uint8_t after(const Place& p, uint8_t row, uint8_t rows) {
    for (uint8_t i = 1; i < rows; ++i) {
        const uint8_t r = static_cast<uint8_t>((row + i) % rows);
        if (!isDone(p, r)) return r;
    }
    return static_cast<uint8_t>((row + 1) % rows);
}

/** The row the picker offers: the one under way, else the first not written. */
inline uint8_t offered(const Place& p, uint8_t rows, uint8_t signs) {
    if (underWay(p, signs) || !isDone(p, p.row)) return p.row;
    return after(p, p.row, rows);
}

}   // namespace LikhoRows
