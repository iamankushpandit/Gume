// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ui/Lang.h"

/* Pencil Math' worksheet: a sum written out on squared paper, and the list of
 * boxes the player fills in to work it.
 *
 * Pure C++ -- no Arduino, no drawing, no heap -- so the host test
 * (test/host/pencil_math_course_test.cpp) compiles it as it is, which is what
 * proves it stays that way.
 *
 * The sheet is in PAPER coordinates: rows top to bottom, columns left to
 * right, one digit to a box. Everything the screen draws is here: the fixed
 * glyphs (the numbers of the sum, its operator, a division's bracket), which
 * rows are small (carries, borrows), where the rules go, and the steps, in
 * the order the written method takes them. Each step names the box it fills,
 * the digit that belongs there, the boxes it is worked FROM (lit while it is
 * asked, so a player can see where the numbers come from), and the numbers
 * its words are made of. The screen knows nothing about arithmetic. */
namespace PencilMathSheet {

constexpr uint8_t MAX_ROWS = 8;
constexpr uint8_t MAX_COLS = 8;
constexpr uint8_t MAX_STEPS = 28;
constexpr uint8_t NO_CELL = 0xFF;

inline uint8_t cell(uint8_t row, uint8_t col) { return static_cast<uint8_t>((row << 4) | col); }
inline uint8_t cellRow(uint8_t packed) { return static_cast<uint8_t>(packed >> 4); }
inline uint8_t cellCol(uint8_t packed) { return static_cast<uint8_t>(packed & 0x0F); }

/* What a step is, which decides its words. */
enum class Kind : uint8_t {
    AddDigit,      // a digit of a sum
    Carry,         // the 1 carried into the next column of a sum
    CarryOut,      // the 1 carried out of the last column, the answer's first digit
    SubDigit,      // a digit of a difference
    Borrow,        // the column lent from: its digit written one less
    BorrowZero,    // a 0 that took a ten and lent one on: written 9
    MulDigit,      // a digit of a product
    MulCarry,      // the tens of a product carried into the next column
    MulCarryOut,   // the tens of the last product, written in front
    Placeholder,   // the 0 under the ones before multiplying by the tens
    DivDigit,      // a digit of a quotient
    DivSkip,       // the first digit too small to divide: carried on whole
    DivCarry,      // what is left over, carried in front of the next digit
    DivRemainder,  // what is left at the end
};

struct Step {
    Kind kind;
    uint8_t row;
    uint8_t col;
    uint8_t digit;     // what belongs in the box
    bool corner;       // written small in the box's top-left corner
    /* The numbers the step's words are made of; what each means is said
     * where the step is built (PencilMathAddSub.h, PencilMathMulDiv.h). */
    uint8_t x, y, z, v, u;
    uint8_t focus[3];  // the boxes it is worked from, NO_CELL when unused
    uint8_t strike;    // a box struck through once this is written
    uint8_t ten;       // a box given a small 1 once this is written
};

struct Row {
    bool small;        // a row of carries: half height, small digits
    uint8_t ruleFrom;  // the rule over this row runs from column...
    uint8_t ruleTo;    // ...to this one; NO_CELL in ruleFrom for none
};

enum class Op : uint8_t { Add = 0, Sub = 1, Mul = 2, Div = 3 };
constexpr uint8_t OP_COUNT = 4;

struct Problem {
    Op op;
    uint8_t level;
    uint32_t a;          // the top number, or the dividend
    uint32_t b;          // the bottom number, or the divisor
    uint32_t result;     // the sum, difference, product or quotient
    uint8_t remainder;   // a division's
    uint8_t rows;
    uint8_t cols;
    Row row[MAX_ROWS];
    /* '0'..'9', '+', '-', 'x', 'r' (a remainder follows), 'o' (a 0 written in
     * front of a shorter number so every column has a digit to work with --
     * drawn as 0 in the muted ink), or 0. */
    char fixed[MAX_ROWS][MAX_COLS];
    /* A box with a division's bracket down its left side, or NO_CELL. */
    uint8_t bracket;
    uint8_t stepCount;
    Step steps[MAX_STEPS];
};

inline uint8_t digitAt(uint32_t n, uint8_t col) {
    for (uint8_t i = 0; i < col; ++i) n /= 10;
    return static_cast<uint8_t>(n % 10);
}

/* A 0 written in front of a shorter number: 8 + 6 is set out as 08 + 06, so
 * the tens are a column like any other -- 0 + 0 + the carried 1 -- and not
 * a special case the player has to be told about. */
constexpr char PAD = 'o';

inline uint8_t digitsOf(uint32_t n) {
    uint8_t d = 1;
    while (n >= 10) {
        n /= 10;
        ++d;
    }
    return d;
}

/* The place-value name of a column counted from the ones, in English: the
 * course's words hand it to their `tr` as they write it. */
inline const char* columnName(uint8_t col) {
    static const char* const NAMES[] = {Lang::key("Ones"), Lang::key("Tens"), Lang::key("Hundreds"),
                                        Lang::key("Thousands"), Lang::key("Ten thousands")};
    return NAMES[col < 5 ? col : 4];
}
inline const char* columnNameLower(uint8_t col) {
    static const char* const NAMES[] = {Lang::key("ones"), Lang::key("tens"), Lang::key("hundreds"),
                                        Lang::key("thousands"), Lang::key("ten thousands")};
    return NAMES[col < 5 ? col : 4];
}

/* An empty sheet of the given shape. */
inline void clear(Problem& p, uint8_t rows, uint8_t cols) {
    p.rows = rows;
    p.cols = cols;
    p.stepCount = 0;
    p.remainder = 0;
    p.bracket = NO_CELL;
    for (uint8_t r = 0; r < MAX_ROWS; ++r) {
        p.row[r] = Row{false, NO_CELL, NO_CELL};
        for (uint8_t c = 0; c < MAX_COLS; ++c) p.fixed[r][c] = 0;
    }
}

/* A number written into a row right-aligned, its ones in column `onesCol`. */
inline void writeNumber(Problem& p, uint8_t row, uint8_t onesCol, uint32_t n) {
    const uint8_t d = digitsOf(n);
    for (uint8_t i = 0; i < d && i <= onesCol; ++i) {
        p.fixed[row][onesCol - i] = static_cast<char>('0' + digitAt(n, i));
    }
}

/* Adds a step; the focus boxes after it default to none. */
inline Step& push(Problem& p, Kind kind, uint8_t row, uint8_t col, uint8_t digit,
                  uint8_t x = 0, uint8_t y = 0, uint8_t z = 0, uint8_t v = 0, uint8_t u = 0) {
    static Step spare;
    if (p.stepCount >= MAX_STEPS) return spare;
    Step& s = p.steps[p.stepCount++];
    s = Step{kind, row, col, digit, false, x, y, z, v, u,
             {NO_CELL, NO_CELL, NO_CELL}, NO_CELL, NO_CELL};
    return s;
}

inline void focus(Step& s, uint8_t a, uint8_t b = NO_CELL, uint8_t c = NO_CELL) {
    s.focus[0] = a;
    s.focus[1] = b;
    s.focus[2] = c;
}

}  // namespace PencilMathSheet
