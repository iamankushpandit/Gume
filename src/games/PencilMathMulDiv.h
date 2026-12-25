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
#include "PencilMathAddSub.h"

/* Multiplying and dividing on squared paper.
 *
 * TIMES A ONE-DIGIT NUMBER is laid out like a sum: carries small in row 0,
 * the top number, "x" and the multiplier, the rule, the product. The carry of
 * a times table can be anything up to 8, and it is written over the next
 * column and checked before that column is multiplied.
 *
 * TIMES A TWO-DIGIT NUMBER is long multiplication:
 *
 *     row 0   carries for the tens' line, small
 *     row 1   carries for the ones' line, small
 *     row 2       4 7
 *     row 3     x 2 6
 *     row 4   ------- carries for adding the two lines, small
 *     row 5     2 8 2      47 x 6
 *     row 6   + 9 4 0      47 x 2 tens: the 0 placeholder is its own step
 *     row 7   ------- 1 2 2 2
 *
 * DIVIDING by a one-digit number is short division, the "bus stop": the
 * divisor, a bracket, the dividend under a rule, the quotient over it. What
 * is left over at each digit is carried as a small digit in the corner of the
 * NEXT box of the dividend -- 7 / 4 is 1, and the 3 left over goes in front
 * of the 2 to make 32 -- which is a division's carry, and is checked the same
 * way.
 *
 *     row 0         1 8   r 1      the quotient; 'r' and the remainder only
 *     row 1     4 ) 7 3 3          at a level that has one
 *
 * The numbers each step carries, for its words:
 *
 *   MulDigit     x the top digit, y the multiplier digit, z the carry in,
 *                v the column (0 = ones)
 *   MulCarry     x the column's product, v the column carried into
 *   MulCarryOut  x the last column's product
 *   Placeholder  (none)
 *   DivDigit     x the number being divided, y the divisor
 *   DivSkip      x the first digit, y the divisor, z the next digit
 *   DivCarry     x the number divided, y the divisor, z the quotient digit,
 *                v the next digit of the dividend
 *   DivRemainder x the number divided, y the divisor, z the quotient digit */
namespace PencilMathSheet {

/* One line of a multiplication: `top` times the digit in `multCell`, into
 * `row` with its ones `shift` columns left of the last, carrying in `markRow`.
 *
 * A carry out of the top number's last digit is not written in front as a
 * special case: the top number gets a 0 in front (16 is 016) and that column
 * is worked like any other -- 0 x 9 + the carried 1. */
inline void multiplyLine(Problem& p, uint8_t width, uint32_t top, uint8_t multiplier,
                         uint8_t multCell, uint8_t row, uint8_t markRow, uint8_t topRow,
                         uint8_t shift) {
    const uint8_t w = digitsOf(top);
    uint8_t carry = 0;
    for (uint8_t c = 0; c < w || carry; ++c) {
        const uint8_t topCol = paperCol(width, c);
        if (topCol < 1 + shift) break;   // no column left: the product has none
        const uint8_t pc = static_cast<uint8_t>(topCol - shift);
        if (c >= w) p.fixed[topRow][topCol] = PAD;
        const uint8_t a = digitAt(top, c);
        const uint8_t prod = static_cast<uint8_t>(a * multiplier + carry);
        Step& s = push(p, Kind::MulDigit, row, pc, static_cast<uint8_t>(prod % 10), a, multiplier,
                       carry, static_cast<uint8_t>(c + shift));
        focus(s, cell(topRow, topCol), multCell, carry ? cell(markRow, topCol) : NO_CELL);
        carry = static_cast<uint8_t>(prod / 10);
        if (!carry) continue;
        if (topCol - 1 >= 1 + shift) {
            /* Over the top digit it will be added to. */
            Step& k = push(p, Kind::MulCarry, markRow, static_cast<uint8_t>(topCol - 1), carry, prod,
                           0, 0, static_cast<uint8_t>(c + 1 + shift));
            focus(k, cell(row, pc));
        } else {
            /* Not reached: the product always has a column for its carry. */
            Step& k = push(p, Kind::MulCarryOut, row, static_cast<uint8_t>(pc - 1), carry, prod);
            focus(k, cell(row, pc));
            break;
        }
    }
}

inline void buildMulShort(Problem& p) {
    p.result = p.a * p.b;
    const uint8_t width = digitsOf(p.result);
    clear(p, 4, static_cast<uint8_t>(width + 1));
    p.row[0].small = true;
    p.row[3].ruleFrom = 0;
    p.row[3].ruleTo = width;
    writeNumber(p, 1, width, p.a);
    writeNumber(p, 2, width, p.b);
    p.fixed[2][0] = 'x';
    multiplyLine(p, width, p.a, static_cast<uint8_t>(p.b), cell(2, width), 3, 0, 1, 0);
}

inline void buildMulLong(Problem& p) {
    p.result = p.a * p.b;
    const uint32_t first = p.a * digitAt(p.b, 0);
    const uint32_t second = p.a * digitAt(p.b, 1) * 10;
    const uint8_t width = digitsOf(p.result);
    clear(p, 8, static_cast<uint8_t>(width + 1));
    p.row[0].small = true;
    p.row[1].small = true;
    p.row[4].small = true;
    p.row[4].ruleFrom = 0;
    p.row[4].ruleTo = width;
    p.row[7].ruleFrom = 0;
    p.row[7].ruleTo = width;
    writeNumber(p, 2, width, p.a);
    writeNumber(p, 3, width, p.b);
    p.fixed[3][0] = 'x';
    p.fixed[6][0] = '+';

    /* The ones' line, then the placeholder, then the tens' line. */
    multiplyLine(p, width, p.a, digitAt(p.b, 0), cell(3, width), 5, 1, 2, 0);
    Step& zero = push(p, Kind::Placeholder, 6, width, 0);
    focus(zero, cell(3, static_cast<uint8_t>(width - 1)));
    multiplyLine(p, width, p.a, digitAt(p.b, 1), cell(3, static_cast<uint8_t>(width - 1)), 6, 0, 2, 1);

    /* And the two lines added, carrying small over the first line. A line
     * shorter than the answer gets 0s in front, as any added number does. */
    const uint8_t w = digitsOf(p.result);
    for (uint8_t c = 0; c < w; ++c) {
        const uint8_t pc = paperCol(width, c);
        if (c >= digitsOf(first)) p.fixed[5][pc] = PAD;
        if (c >= digitsOf(second)) p.fixed[6][pc] = PAD;
    }
    uint8_t carry = 0;
    for (uint8_t c = 0; c < w; ++c) {
        const uint8_t pc = paperCol(width, c);
        const uint8_t x = digitAt(first, c);
        const uint8_t y = digitAt(second, c);
        const uint8_t s = static_cast<uint8_t>(x + y + carry);
        Step& st = push(p, Kind::AddDigit, 7, pc, static_cast<uint8_t>(s % 10), x, y, carry, c);
        focus(st, cell(5, pc), cell(6, pc), carry ? cell(4, pc) : NO_CELL);
        carry = static_cast<uint8_t>(s / 10);
        if (!carry) continue;
        if (c + 1 < w) {
            Step& k = push(p, Kind::Carry, 4, static_cast<uint8_t>(pc - 1), 1, s, 0, 0,
                           static_cast<uint8_t>(c + 1));
            focus(k, cell(7, pc));
        } else {
            Step& k = push(p, Kind::CarryOut, 7, static_cast<uint8_t>(pc - 1), 1, s, 0, 0,
                           static_cast<uint8_t>(c + 1));
            focus(k, cell(7, pc));
        }
    }
}

/* `withRemainder`: the level's sums leave one, so the sheet has room for it.
 * The divisor is in column 0 and the dividend starts in column 1, with the
 * bracket down that box's left side and the rule over the dividend. */
inline void buildDiv(Problem& p, bool withRemainder) {
    const uint8_t n = digitsOf(p.a);
    clear(p, 2, static_cast<uint8_t>(1 + n + (withRemainder ? 2 : 0)));
    p.result = p.a / p.b;
    p.remainder = static_cast<uint8_t>(p.a % p.b);
    p.row[1].ruleFrom = 1;
    p.row[1].ruleTo = n;
    p.fixed[1][0] = static_cast<char>('0' + p.b);
    p.bracket = cell(1, 1);
    writeNumber(p, 1, n, p.a);
    if (withRemainder) p.fixed[0][1 + n] = 'r';

    const uint8_t divisor = static_cast<uint8_t>(p.b);
    uint8_t cur = 0;
    bool leading = true;
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t col = static_cast<uint8_t>(1 + i);
        const uint8_t next = i + 1 < n ? digitAt(p.a, static_cast<uint8_t>(n - 2 - i)) : 0;
        cur = static_cast<uint8_t>(cur * 10 + digitAt(p.a, static_cast<uint8_t>(n - 1 - i)));
        const uint8_t q = static_cast<uint8_t>(cur / divisor);
        const uint8_t r = static_cast<uint8_t>(cur % divisor);
        if (leading && q == 0 && i + 1 < n) {
            Step& s = push(p, Kind::DivSkip, 1, static_cast<uint8_t>(col + 1), cur, cur, divisor, next);
            s.corner = true;
            focus(s, cell(1, col), cell(1, 0));
            cur = r;
            continue;
        }
        leading = false;
        Step& s = push(p, Kind::DivDigit, 0, col, q, cur, divisor);
        focus(s, cell(1, col), cell(1, 0));
        if (i + 1 < n) {
            if (r > 0) {
                Step& k = push(p, Kind::DivCarry, 1, static_cast<uint8_t>(col + 1), r, cur, divisor,
                               q, next);
                k.corner = true;
                focus(k, cell(0, col), cell(1, col));
            }
        } else if (r > 0 && withRemainder) {
            Step& k = push(p, Kind::DivRemainder, 0, static_cast<uint8_t>(2 + n), r, cur, divisor, q);
            focus(k, cell(0, col), cell(1, col));
        }
        cur = r;
    }
}

}  // namespace PencilMathSheet
