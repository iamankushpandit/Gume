// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: pencilmath

// Host-side test of src/games/PencilMathCourse.h and the sheets under it: the
// written methods of Pencil Math. The headers are pure C++, and this file is
// what proves it, since it will not compile otherwise.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/pencil_math_course_test.cpp -o pencil_math_course_test && ./pencil_math_course_test
//
// For EVERY pair of numbers up to three digits added and taken away (every
// seventh bottom number once both have three), every number to 999 times
// every one- and two-digit one, every number to 9999 divided by 2..9 with and
// without a remainder column, and a sample of four-digit sums: the boxes the
// steps fill spell the true answer -- and in long multiplication both lines
// as well -- with no leading 0; answer rows fill right to left (a division's
// left to right); a step is only ever worked from boxes already on the paper,
// which is what makes every carry, borrow, placeholder and remainder come
// BEFORE the box that uses it; no box is written twice; and each step's digit
// is its own arithmetic; and a shorter number has 0s in front, so no carry
// is ever written out in front as a special case. For every level of every
// operation: the draw never gives up and what it draws fits the level. Every
// prompt and working fits
// HINT_MAX and no prompt ends by giving its digit. And the ladder climbs to
// the top of each track.
#include "PencilMathCourse.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace PencilMathCourse;

static int failures = 0;
static long checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            if (failures < 40) {                                              \
                std::printf("FAIL %s:%d: %s -- ", __FILE__, __LINE__, #cond); \
                std::printf(__VA_ARGS__);                                     \
                std::printf("\n");                                            \
            }                                                                 \
        }                                                                     \
    } while (0)

/* What row `r` reads once every step is written, as a number: fixed digits
 * and step digits left to right, blanks and signs skipped. Corner marks are
 * not part of the row. */
static uint32_t rowValue(const Problem& p, const char paper[MAX_ROWS][MAX_COLS], uint8_t r,
                         uint8_t from, uint8_t to, bool* leadingZero) {
    uint32_t n = 0;
    bool first = true;
    *leadingZero = false;
    for (uint8_t c = from; c <= to && c < p.cols; ++c) {
        const char ch = paper[r][c];
        if (ch < '0' || ch > '9') continue;
        if (first && ch == '0' && c != to) *leadingZero = true;
        first = false;
        n = n * 10 + static_cast<uint32_t>(ch - '0');
    }
    return n;
}

static void checkProblem(const Problem& p) {
    char where[48];
    std::snprintf(where, sizeof(where), "%u %c %u", static_cast<unsigned>(p.a), opSymbol(p.op),
                  static_cast<unsigned>(p.b));
    CHECK(p.rows <= MAX_ROWS && p.cols <= MAX_COLS, "%s: %ux%u sheet", where, p.rows, p.cols);
    CHECK(p.stepCount > 0 && p.stepCount < MAX_STEPS, "%s: %u steps", where, p.stepCount);

    char paper[MAX_ROWS][MAX_COLS];
    bool corner[MAX_ROWS][MAX_COLS] = {};
    std::memcpy(paper, p.fixed, sizeof(paper));
    int lastCol[MAX_ROWS];
    for (uint8_t r = 0; r < MAX_ROWS; ++r) lastCol[r] = -1;

    for (uint8_t i = 0; i < p.stepCount; ++i) {
        const Step& s = p.steps[i];
        CHECK(s.digit <= 9, "%s: step %u digit %u", where, i, s.digit);
        CHECK(s.row < p.rows && s.col < p.cols, "%s: step %u at %u,%u", where, i, s.row, s.col);
        for (uint8_t f = 0; f < 3; ++f) {
            if (s.focus[f] == NO_CELL) continue;
            const uint8_t fr = cellRow(s.focus[f]), fc = cellCol(s.focus[f]);
            CHECK(fr < p.rows && fc < p.cols && (paper[fr][fc] != 0 || corner[fr][fc]),
                  "%s: step %u worked from an empty box %u,%u", where, i, fr, fc);
        }
        if (s.corner) {
            CHECK(paper[s.row][s.col] >= '0' && paper[s.row][s.col] <= '9' && !corner[s.row][s.col],
                  "%s: corner mark %u on %u,%u", where, i, s.row, s.col);
            corner[s.row][s.col] = true;
        } else {
            CHECK(paper[s.row][s.col] == 0, "%s: step %u writes over %u,%u", where, i, s.row, s.col);
            paper[s.row][s.col] = static_cast<char>('0' + s.digit);
        }

        const bool answerRow = !p.row[s.row].small && !s.corner && s.kind != Kind::DivRemainder;
        if (answerRow) {
            if (p.op == Op::Div) {
                CHECK(static_cast<int>(s.col) > lastCol[s.row], "%s: quotient out of order", where);
            } else {
                CHECK(lastCol[s.row] < 0 || static_cast<int>(s.col) < lastCol[s.row],
                      "%s: row %u not right to left", where, s.row);
            }
            lastCol[s.row] = s.col;
        }

        switch (s.kind) {
            case Kind::AddDigit:
                CHECK(s.digit == (s.x + s.y + s.z) % 10, "%s: add digit", where); break;
            case Kind::Carry: case Kind::CarryOut:
                CHECK(s.digit == 1 && s.x >= 10 && s.x <= 19, "%s: carry", where); break;
            case Kind::SubDigit:
                CHECK(s.x >= s.y && s.digit == s.x - s.y, "%s: take-away digit", where); break;
            case Kind::Borrow:
                CHECK(s.x >= 1 && s.digit == s.x - 1 && s.z < s.v && s.strike != NO_CELL,
                      "%s: borrow", where); break;
            case Kind::BorrowZero:
                CHECK(s.digit == 9 && s.strike != NO_CELL, "%s: zero crossed", where); break;
            case Kind::MulDigit:
                CHECK(s.digit == (s.x * s.y + s.z) % 10, "%s: product digit", where); break;
            case Kind::MulCarry: case Kind::MulCarryOut:
                CHECK(s.digit == s.x / 10 && s.digit > 0, "%s: product carry", where); break;
            case Kind::Placeholder:
                CHECK(s.digit == 0, "%s: placeholder", where); break;
            case Kind::DivDigit:
                CHECK(s.y >= 2 && s.digit == s.x / s.y && s.digit <= 9, "%s: quotient digit", where); break;
            case Kind::DivSkip:
                CHECK(s.corner && s.x < s.y && s.digit == s.x, "%s: skip", where); break;
            case Kind::DivCarry:
                CHECK(s.corner && s.digit == s.x - s.z * s.y && s.digit > 0 && s.digit < s.y,
                      "%s: carry of what is left", where); break;
            case Kind::DivRemainder:
                CHECK(s.digit == s.x - s.z * s.y && s.digit == p.remainder, "%s: remainder", where); break;
        }

        char a[HINT_MAX + 16], b[HINT_MAX + 16];
        prompt(s, a, sizeof(a));
        working(s, b, sizeof(b));
        CHECK(std::strlen(a) < HINT_MAX && std::strlen(b) < HINT_MAX,
              "%s: step %u hint lengths %zu and %zu: \"%s\"", where, i, std::strlen(a),
              std::strlen(b), std::strlen(a) >= HINT_MAX ? a : b);
        CHECK(std::strcmp(a, b) != 0, "%s: prompt is the working", where);
        char giveaway[16];
        std::snprintf(giveaway, sizeof(giveaway), "Write %u.", s.digit);
        CHECK(std::strstr(a, giveaway) == nullptr, "%s: the prompt says the digit", where);
    }

    /* Every column is worked as a column: a shorter number has 0s in front, so
     * there is never a carry written out in front as a special case. */
    for (uint8_t i = 0; i < p.stepCount; ++i) {
        CHECK(p.steps[i].kind != Kind::CarryOut && p.steps[i].kind != Kind::MulCarryOut,
              "%s: a carry written out in front", where);
    }
    bool lz = false;
    switch (p.op) {
        case Op::Add:
            CHECK(p.result == p.a + p.b, "%s", where);
            CHECK(rowValue(p, paper, 3, 0, p.cols - 1, &lz) == p.result && !lz, "%s: answer", where);
            break;
        case Op::Sub:
            CHECK(p.result == p.a - p.b, "%s", where);
            CHECK(rowValue(p, paper, 3, 0, p.cols - 1, &lz) == p.result && !lz, "%s: answer", where);
            break;
        case Op::Mul:
            CHECK(p.result == p.a * p.b, "%s", where);
            if (p.b >= 10) {
                CHECK(rowValue(p, paper, 5, 0, p.cols - 1, &lz) == p.a * digitAt(p.b, 0) && !lz,
                      "%s: first line", where);
                CHECK(rowValue(p, paper, 6, 0, p.cols - 1, &lz) == p.a * digitAt(p.b, 1) * 10,
                      "%s: second line", where);
                CHECK(rowValue(p, paper, 7, 0, p.cols - 1, &lz) == p.result && !lz, "%s: product", where);
            } else {
                CHECK(rowValue(p, paper, 3, 0, p.cols - 1, &lz) == p.result && !lz, "%s: product", where);
            }
            break;
        case Op::Div: {
            const uint8_t n = digitsOf(p.a);
            CHECK(p.result == p.a / p.b && p.remainder == p.a % p.b, "%s", where);
            CHECK(rowValue(p, paper, 0, 1, n, &lz) == p.result && !lz, "%s: quotient", where);
            CHECK(p.bracket == cell(1, 1) && p.fixed[1][0] == static_cast<char>('0' + p.b), "%s: divisor and bracket", where);
            if (p.cols > 1 + n) {
                const char r = paper[0][2 + n];
                CHECK((p.remainder == 0 && r == 0) || r == '0' + p.remainder, "%s: remainder box", where);
            }
            break;
        }
    }
}

static void one(Op op, uint32_t a, uint32_t b, uint8_t level = 1) {
    Problem p{};
    p.op = op;
    p.level = level;
    p.a = a;
    p.b = b;
    build(p);
    checkProblem(p);
}

int main() {
    for (uint32_t a = 1; a <= 999; ++a) {
        for (uint32_t b = 1; b <= 999; b += (a > 99 && b > 99) ? 7 : 1) {
            one(Op::Add, a, b);
            if (b <= a) one(Op::Sub, a, b);
        }
        for (uint32_t b = 1; b <= 99; ++b) {
            if (b >= 10 && digitAt(b, 0) == 0) continue;   // the course never multiplies by a ten
            one(Op::Mul, a, b);
        }
    }
    for (uint32_t a = 1; a <= 9999; ++a) {
        for (uint32_t b = 2; b <= 9; ++b) {
            if (a < b) continue;
            one(Op::Div, a, b, 6);                    // with room for a remainder
            if (a % b == 0) one(Op::Div, a, b, 1);    // exact
        }
    }
    {
        uint32_t s = 12345;
        for (int i = 0; i < 200000; ++i) {
            const uint32_t a = between(s, 1000, 9999), b = between(s, 1000, 9999);
            one(Op::Add, a, b);
            if (b <= a) one(Op::Sub, a, b);
        }
    }

    for (uint8_t o = 0; o < OP_COUNT; ++o) {
        const Op op = static_cast<Op>(o);
        for (uint8_t level = 1; level <= levelCount(op); ++level) {
            char line[LEVEL_LINE_MAX + 8];
            CHECK(levelLine(op, level, line, sizeof(line)) < LEVEL_LINE_MAX &&
                      std::strlen(levelName(op, level)) > 0,
                  "%s level %u name", opName(op), level);
            uint32_t made = 0;
            for (uint32_t i = 1; i <= 3000; ++i) {
                Problem p{};
                const bool ok = make(op, level, i * 2654435761u, p);
                CHECK(ok, "%s level %u: draw %u gave up", opName(op), level, i);
                if (!ok) continue;
                ++made;
                CHECK(fits(op, level, p.a, p.b), "%s level %u: %u, %u does not fit", opName(op), level,
                      static_cast<unsigned>(p.a), static_cast<unsigned>(p.b));
                CHECK(p.level == level, "level not recorded");
                checkProblem(p);
                if (op == Op::Div && level == 6) CHECK(p.remainder > 0, "level 6 leaves nothing");
                if (op == Op::Mul && level >= 6) CHECK(p.rows == 8, "long multiplication sheet");
            }
            std::printf("%-12s level %u %-20s %u made\n", opName(op), level, levelName(op, level), made);
        }
        Course::Ladder ladder;
        ladder.start(levelCount(op), 0);
        for (int i = 0; i < 400 && !ladder.atTop(); ++i) ladder.answer(true);
        CHECK(ladder.atTop(), "%s: the ladder did not reach the top", opName(op));
    }

    std::printf("%ld checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
