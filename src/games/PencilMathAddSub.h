// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "PencilMathSheet.h"

/* Adding and taking away in columns, as written on squared paper.
 *
 *     row 0   carries and borrows, small
 *     row 1     3 7         the top number
 *     row 2   + 2 4         the operator in column 0, then the bottom number
 *     row 3   ---------     the rule, then the answer
 *
 * Steps run right to left, a column at a time, and every carry and borrow is
 * a box of its own that comes BEFORE the digit that needs it: the 1 over the
 * tens is written, and checked, before the tens are added. The numbers a step
 * carries, for its words:
 *
 *   AddDigit   x, y the column's two digits, z the carry in (0 or 1), v the
 *              column (0 = ones), u 1 when only x is there to add
 *   Carry      x the column's total, v the column carried into
 *   CarryOut   x the last column's total, v the new column
 *   SubDigit   x the top digit as it stands after any borrow, y the bottom,
 *              v the column, u 1 when there is no bottom digit
 *   Borrow     x the lending digit, y the column that needs the ten, z, v
 *              that column's top and bottom digits, u the lending column
 *   BorrowZero a 0 crossed on the way: it takes a ten and lends one on */
namespace PencilMathSheet {

/* The column counted from the ones, as a paper column. */
inline uint8_t paperCol(uint8_t width, uint8_t fromRight) {
    return static_cast<uint8_t>(width - fromRight);
}

inline void buildAdd(Problem& p) {
    p.result = p.a + p.b;
    const uint8_t w = digitsOf(p.a > p.b ? p.a : p.b);
    const uint8_t d = digitsOf(p.result);
    const uint8_t width = d > w ? d : w;   // digit columns; column 0 is the operator
    clear(p, 4, static_cast<uint8_t>(width + 1));
    p.row[0].small = true;
    p.row[3].ruleFrom = 0;
    p.row[3].ruleTo = width;
    writeNumber(p, 1, width, p.a);
    writeNumber(p, 2, width, p.b);
    p.fixed[2][0] = '+';

    /* Every column of the answer is worked, the ones a shorter number does
     * not reach included: those get a 0 written in front of it. */
    uint8_t carry = 0;
    for (uint8_t c = 0; c < width; ++c) {
        const uint8_t pc = paperCol(width, c);
        if (c >= digitsOf(p.a)) p.fixed[1][pc] = PAD;
        if (c >= digitsOf(p.b)) p.fixed[2][pc] = PAD;
        const uint8_t a = digitAt(p.a, c);
        const uint8_t b = digitAt(p.b, c);
        const uint8_t s = static_cast<uint8_t>(a + b + carry);
        Step& st = push(p, Kind::AddDigit, 3, pc, static_cast<uint8_t>(s % 10), a, b, carry, c);
        focus(st, cell(1, pc), cell(2, pc), carry ? cell(0, pc) : NO_CELL);
        carry = static_cast<uint8_t>(s / 10);
        if (!carry) continue;
        if (c + 1 < width) {
            Step& k = push(p, Kind::Carry, 0, static_cast<uint8_t>(pc - 1), 1, s, 0, 0,
                           static_cast<uint8_t>(c + 1));
            focus(k, cell(3, pc));
        } else {
            /* Not reached: the answer always has a column for its carry. */
            Step& k = push(p, Kind::CarryOut, 3, static_cast<uint8_t>(pc - 1), 1, s, 0, 0,
                           static_cast<uint8_t>(c + 1));
            focus(k, cell(3, pc));
        }
    }
}

inline void buildSub(Problem& p) {
    p.result = p.a - p.b;
    const uint8_t width = digitsOf(p.a);
    clear(p, 4, static_cast<uint8_t>(width + 1));
    p.row[0].small = true;
    p.row[3].ruleFrom = 0;
    p.row[3].ruleTo = width;
    writeNumber(p, 1, width, p.a);
    writeNumber(p, 2, width, p.b);
    p.fixed[2][0] = '-';

    const uint8_t resultDigits = digitsOf(p.result);
    const uint8_t bottomDigits = digitsOf(p.b);
    uint8_t t[8] = {};
    bool marked[8] = {};
    for (uint8_t c = 0; c < width; ++c) {
        t[c] = digitAt(p.a, c);
        /* A shorter bottom number gets 0s in front: 47 - 5 is 47 - 05. */
        if (c >= bottomDigits) p.fixed[2][paperCol(width, c)] = PAD;
    }

    for (uint8_t c = 0; c < width; ++c) {
        const uint8_t pc = paperCol(width, c);
        const uint8_t b = c < bottomDigits ? digitAt(p.b, c) : 0;
        if (t[c] < b) {
            /* Borrow from the nearest column with something to lend, every 0
             * between becoming 10 and lending one on, as 9. */
            uint8_t k = static_cast<uint8_t>(c + 1);
            while (k < width && t[k] == 0) ++k;
            if (k >= width) return;   // a < b: not a problem this course makes
            const uint8_t pk = paperCol(width, k);
            Step* last = &push(p, Kind::Borrow, 0, pk, static_cast<uint8_t>(t[k] - 1), t[k], c,
                               t[c], b, k);
            last->strike = cell(1, pk);
            focus(*last, marked[k] ? cell(0, pk) : cell(1, pk), marked[c] ? cell(0, pc) : cell(1, pc));
            marked[k] = true;
            t[k] = static_cast<uint8_t>(t[k] - 1);
            for (uint8_t j = static_cast<uint8_t>(k - 1); j > c; --j) {
                const uint8_t pj = paperCol(width, j);
                last = &push(p, Kind::BorrowZero, 0, pj, 9, 0, c, 0, 0, j);
                last->strike = cell(1, pj);
                focus(*last, cell(1, pj));
                marked[j] = true;
                t[j] = 9;
            }
            /* The small 1 that says this column took a ten: in the corner of
             * the digit in use, the rewritten one if it was rewritten. */
            last->ten = marked[c] ? cell(0, pc) : cell(1, pc);
            t[c] = static_cast<uint8_t>(t[c] + 10);
        }
        /* Not the zeros in front of a shorter answer: 52 - 47 is 5, not 05. */
        if (c < resultDigits) {
            Step& s = push(p, Kind::SubDigit, 3, pc, static_cast<uint8_t>(t[c] - b), t[c], b, 0, c);
            focus(s, marked[c] ? cell(0, pc) : cell(1, pc), cell(2, pc));
        }
    }
}

}  // namespace PencilMathSheet
