// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "PencilMathAddSub.h"
#include "PencilMathMulDiv.h"
#include "PencilMathSheet.h"

/* The course of Pencil Math: four operations, each a ladder of its own (a
 * course track each, so a player can be on level 5 of adding and level 2 of
 * dividing), each starting from one digit.
 *
 * Levels 1 to DEMO_LEVELS of each are TAUGHT: the game works a sum through
 * first, box by box, lighting the boxes each step comes from; then the player
 * works sums with the question for each box on the screen and its sources
 * lit. From the level after, the player works every box unprompted and may
 * ask for a hint. Either way a sum counts only if every box -- every carry,
 * borrow, placeholder and remainder as well as the answer -- went in right
 * first time.
 *
 * Pure C++; test/host/pencil_math_course_test.cpp proves the arithmetic of every
 * sheet, the level shapes and the length of every word. */
namespace PencilMathCourse {

using namespace PencilMathSheet;

constexpr uint8_t DEMO_LEVELS = 3;
constexpr uint8_t LEVEL_COUNTS[OP_COUNT] = {6, 7, 7, 7};
constexpr uint8_t MAX_LEVELS = 7;

inline uint8_t levelCount(Op op) { return LEVEL_COUNTS[static_cast<uint8_t>(op)]; }
inline uint8_t clampLevel(Op op, uint8_t level) {
    const uint8_t n = levelCount(op);
    return level == 0 ? 1 : (level > n ? n : level);
}
inline bool taught(uint8_t level) { return level <= DEMO_LEVELS; }

inline const char* opName(Op op) {
    static const char* const NAMES[OP_COUNT] = {Lang::key("Add"), Lang::key("Take away"),
                                                 Lang::key("Times"), Lang::key("Divide")};
    return NAMES[static_cast<uint8_t>(op)];
}
inline char opSymbol(Op op) {
    static const char SYMBOLS[OP_COUNT] = {'+', '-', 'x', '/'};
    return SYMBOLS[static_cast<uint8_t>(op)];
}

inline const char* levelName(Op op, uint8_t level) {
    static const char* const NAMES[OP_COUNT][MAX_LEVELS] = {
        {Lang::key("One digit"), Lang::key("Make ten or more"), Lang::key("Two digits"),
         Lang::key("Carry the 1"), Lang::key("Three digits"), Lang::key("Four digits"), ""},
        {Lang::key("One digit"), Lang::key("Two take one"), Lang::key("Two digits"),
         Lang::key("Borrow a ten"), Lang::key("Three digits"), Lang::key("Borrow across a 0"), Lang::key("Four digits")},
        {Lang::key("Small tables"), Lang::key("Tables to 81"), Lang::key("Two digits"),
         Lang::key("Carry the tens"), Lang::key("Three digits"), Lang::key("Two by two"), Lang::key("Three by two")},
        {Lang::key("Small tables"), Lang::key("Share each digit"), Lang::key("Carry the first"),
         Lang::key("Carry a remainder"), Lang::key("Three digits"), Lang::key("Left over"), Lang::key("Four digits")},
    };
    return NAMES[static_cast<uint8_t>(op)][clampLevel(op, level) - 1];
}

/* The longest English line and the longest English hint; a buffer for a
 * translation is TEXT_ROOM times either, since a letter may be two bytes and
 * a language's words longer. The game draws `tr` = Lang::tr into them. */
constexpr uint8_t TEXT_ROOM = 3;
constexpr uint8_t LEVEL_LINE_MAX = 34;
inline int levelLine(Op op, uint8_t level, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    return snprintf(out, len, tr("Level %u: %s"), static_cast<unsigned>(clampLevel(op, level)),
                    tr(levelName(op, level)));
}

/* ----------------------------------------------------------------- building */

inline void build(Problem& p) {
    switch (p.op) {
        case Op::Add: buildAdd(p); break;
        case Op::Sub: buildSub(p); break;
        case Op::Mul: if (p.b >= 10) buildMulLong(p); else buildMulShort(p); break;
        case Op::Div: buildDiv(p, p.level == 6); break;
    }
}

inline uint8_t countKind(const Problem& p, Kind k) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < p.stepCount; ++i) n = static_cast<uint8_t>(n + (p.steps[i].kind == k));
    return n;
}

inline bool hasZeroDigit(uint32_t n) {
    for (uint8_t c = 0; c < digitsOf(n); ++c) {
        if (digitAt(n, c) == 0) return true;
    }
    return false;
}

/* Does this sum belong to the level? The level is the shape of the written
 * work: how many digits, and which carries, borrows and remainders happen. */
inline bool fits(Op op, uint8_t level, uint32_t a, uint32_t b) {
    Problem p{};
    p.op = op;
    p.level = level;
    p.a = a;
    p.b = b;
    if (op == Op::Sub && b > a) return false;
    if (op == Op::Div && (b < 2 || b > 9)) return false;
    build(p);
    if (p.stepCount == 0 || p.stepCount >= MAX_STEPS) return false;
    const uint8_t carries = static_cast<uint8_t>(countKind(p, Kind::Carry) + countKind(p, Kind::CarryOut));
    const uint8_t borrows = static_cast<uint8_t>(countKind(p, Kind::Borrow) + countKind(p, Kind::BorrowZero));
    const uint8_t mulCarries =
        static_cast<uint8_t>(countKind(p, Kind::MulCarry) + countKind(p, Kind::MulCarryOut));
    const uint8_t divCarries = static_cast<uint8_t>(countKind(p, Kind::DivCarry));
    const uint8_t da = digitsOf(a), db = digitsOf(b);
    switch (op) {
        case Op::Add:
            switch (level) {
                case 1: return a >= 1 && b >= 1 && da == 1 && db == 1 && carries == 0;
                case 2: return da == 1 && db == 1 && carries == 1;
                case 3: return da == 2 && db == 2 && carries == 0;
                case 4: return da == 2 && db == 2 && carries >= 1;
                case 5: return da == 3 && db == 3 && carries >= 1;
                default: return da == 4 && db == 4 && carries >= 2;
            }
        case Op::Sub:
            switch (level) {
                case 1: return da == 1 && b >= 1 && b < a;
                case 2: return da == 2 && db == 1 && b >= 1 && borrows == 0;
                case 3: return da == 2 && db == 2 && borrows == 0 && b < a;
                case 4: return da == 2 && db == 2 && borrows == 1 && b < a;
                case 5: return da == 3 && db == 3 && !hasZeroDigit(a) && borrows >= 1;
                case 6: return da == 3 && db >= 2 && digitAt(a, 1) == 0 &&
                               countKind(p, Kind::BorrowZero) >= 1;
                default: return da == 4 && db == 4 && borrows >= 2;
            }
        case Op::Mul:
            switch (level) {
                case 1: return da == 1 && db == 1 && p.result <= 9;
                case 2: return da == 1 && db == 1 && a >= 2 && b >= 2 && p.result >= 10;
                case 3: return da == 2 && db == 1 && b >= 2 && mulCarries == 0;
                case 4: return da == 2 && db == 1 && b >= 2 && mulCarries >= 1;
                case 5: return da == 3 && db == 1 && b >= 2 && mulCarries >= 2;
                case 6: return da == 2 && db == 2 && !hasZeroDigit(b) && digitAt(b, 1) >= 1;
                default: return da == 3 && db == 2 && !hasZeroDigit(b);
            }
        case Op::Div: {
            const bool exact = p.remainder == 0;
            const uint8_t dq = digitsOf(p.result);
            const bool skips = countKind(p, Kind::DivSkip) > 0;
            switch (level) {
                case 1: return da == 1 && exact && p.result >= 1;
                case 2: return da == 2 && exact && dq == 2 && divCarries == 0;
                case 3: return da == 2 && exact && skips && divCarries == 0;
                case 4: return da == 2 && exact && dq == 2 && divCarries >= 1;
                case 5: return da == 3 && exact && dq == 3 && divCarries >= 1;
                case 6: return da == 3 && !exact && dq >= 2;
                default:
                    return da == 4 && exact && hasZeroDigit(p.result) && digitsOf(p.result) >= 3;
            }
        }
    }
    return false;
}

inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

inline uint32_t between(uint32_t& s, uint32_t lo, uint32_t hi) {
    return lo + stir(s) % (hi - lo + 1);
}

/* A candidate pair for the level, drawn from about the right range; fits()
 * decides. Division draws the quotient and divisor and multiplies, since an
 * exact dividend drawn at random is rare. */
inline void draw(Op op, uint8_t level, uint32_t& s, uint32_t& a, uint32_t& b) {
    static const uint32_t LO[] = {1, 1, 10, 10, 100, 1000, 1000};
    static const uint32_t HI[] = {9, 9, 99, 99, 999, 9999, 9999};
    switch (op) {
        case Op::Add:
            a = between(s, LO[level - 1], HI[level - 1]);
            b = between(s, LO[level - 1], HI[level - 1]);
            return;
        case Op::Sub: {
            static const uint32_t TOP_LO[] = {2, 10, 20, 20, 100, 100, 1000};
            static const uint32_t TOP_HI[] = {9, 99, 99, 99, 999, 999, 9999};
            static const uint32_t BOT_LO[] = {1, 1, 10, 10, 100, 10, 1000};
            a = between(s, TOP_LO[level - 1], TOP_HI[level - 1]);
            if (level == 6) a = between(s, 1, 9) * 100 + between(s, 0, 9);
            b = between(s, BOT_LO[level - 1], a);
            return;
        }
        case Op::Mul: {
            static const uint32_t TOP_LO[] = {1, 2, 11, 12, 100, 12, 100};
            static const uint32_t TOP_HI[] = {9, 9, 99, 99, 999, 99, 999};
            a = between(s, TOP_LO[level - 1], TOP_HI[level - 1]);
            b = level >= 6 ? between(s, 11, 99) : between(s, level <= 2 ? 1 : 2, level == 3 ? 4 : 9);
            return;
        }
        case Op::Div: {
            b = between(s, 2, 9);
            static const uint32_t Q_LO[] = {1, 10, 2, 10, 100, 20, 1000};
            static const uint32_t Q_HI[] = {4, 49, 9, 49, 499, 499, 4999};
            const uint32_t q = between(s, Q_LO[level - 1], Q_HI[level - 1]);
            a = q * b + (level == 6 ? between(s, 1, b - 1) : 0);
            return;
        }
    }
}

/* A sum for the level. Every level has hundreds that fit, so a few thousand
 * draws always find one; the course test proves the draw never gives up. */
inline bool make(Op op, uint8_t level, uint32_t rnd, Problem& p) {
    level = clampLevel(op, level);
    uint32_t s = rnd ? rnd : 0x9E3779B9u;
    for (uint16_t attempt = 0; attempt < 4000; ++attempt) {
        uint32_t a = 0, b = 0;
        draw(op, level, s, a, b);
        if (!fits(op, level, a, b)) continue;
        p = Problem{};
        p.op = op;
        p.level = level;
        p.a = a;
        p.b = b;
        build(p);
        return true;
    }
    return false;
}

/* Two sums with the same token are the same sum. */
inline uint32_t token(const Problem& p) {
    return (p.a * 2654435761u) ^ (p.b * 40503u) ^ static_cast<uint32_t>(p.op);
}

/* The whole of a column worked out: 8 + 6 makes 14, and 7 x 6 + 4 makes 46,
 * of which only the last digit goes in the box. 0 for a step that is not a
 * column of a sum or a product. */
inline uint8_t columnTotal(const Step& s) {
    if (s.kind == Kind::AddDigit) return static_cast<uint8_t>(s.x + s.y + s.z);
    if (s.kind == Kind::MulDigit) return static_cast<uint8_t>(s.x * s.y + s.z);
    return 0;
}

/* A carry the player writes: into the next column, or out of the last. */
inline bool isCarry(const Step& s) {
    return s.kind == Kind::Carry || s.kind == Kind::CarryOut || s.kind == Kind::MulCarry ||
           s.kind == Kind::MulCarryOut;
}

/* ------------------------------------------------------------------- words */

/* The PROMPT asks for a box without saying what goes in it; the WORKING says,
 * after a second miss or in a worked example. Both fit two lines of font 2
 * across the screen, which the course test holds them to. */
constexpr uint8_t HINT_MAX = 88;

inline void prompt(const Step& s, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    const unsigned x = s.x, y = s.y, z = s.z, v = s.v;
    switch (s.kind) {
        case Kind::AddDigit:
            if (s.u) {
                if (z) snprintf(out, len, tr("%s: %u + the carried 1"), tr(columnName(s.v)), x);
                else snprintf(out, len, tr("%s: only the %u. What goes below it?"), tr(columnName(s.v)), x);
            } else if (z) {
                snprintf(out, len, tr("%s: %u + %u + the carried 1"), tr(columnName(s.v)), x, y);
            } else {
                snprintf(out, len, tr("%s: %u + %u"), tr(columnName(s.v)), x, y);
            }
            return;
        case Kind::Carry:
            snprintf(out, len, tr("%u is ten or more. What do you carry to the %s?"), x,
                     tr(columnNameLower(s.v)));
            return;
        case Kind::CarryOut:
            snprintf(out, len, tr("%u is ten or more, and no column is left. Write the carry."), x);
            return;
        case Kind::SubDigit:
            if (s.u) snprintf(out, len, tr("%s: nothing to take from the %u. What goes below?"), tr(columnName(s.v)), x);
            else snprintf(out, len, tr("%s: %u - %u"), tr(columnName(s.v)), x, y);
            return;
        case Kind::Borrow:
            if (s.u > s.y + 1) {
                snprintf(out, len, tr("%u is less than %u and the %s are 0. Borrow from the %s: the %u becomes?"), z, v, tr(columnNameLower(static_cast<uint8_t>(s.y + 1))),
                         tr(columnNameLower(s.u)), x);
            } else {
                snprintf(out, len, tr("%u is less than %u: borrow from the %s. What does the %u become?"),
                         z, v, tr(columnNameLower(s.u)), x);
            }
            return;
        case Kind::BorrowZero:
            snprintf(out, len, "%s", tr("The 0 took a ten and lends one on. What does it become?"));
            return;
        case Kind::MulDigit:
            if (z) snprintf(out, len, tr("%s: %u x %u + the carried %u"), tr(columnName(s.v)), x, y, z);
            else snprintf(out, len, tr("%s: %u x %u"), tr(columnName(s.v)), x, y);
            return;
        case Kind::MulCarry:
            snprintf(out, len, tr("%u: how many tens do you carry to the %s?"), x, tr(columnNameLower(s.v)));
            return;
        case Kind::MulCarryOut:
            snprintf(out, len, tr("%u, and nothing left to multiply. Write its tens in front."), x);
            return;
        case Kind::Placeholder:
            snprintf(out, len, "%s", tr("Now times the tens digit. What goes in the ones first?"));
            return;
        case Kind::DivDigit:
            snprintf(out, len, tr("How many %us make %u, or nearly?"), y, x);
            return;
        case Kind::DivSkip:
            snprintf(out, len, tr("No %us fit in %u. What do you carry in front of the %u?"), y, x, z);
            return;
        case Kind::DivCarry:
            snprintf(out, len, tr("%u x %u = %u. What is left of %u? Carry it in front of the %u."), z, y,
                     z * y, x, v);
            return;
        case Kind::DivRemainder:
            snprintf(out, len, tr("%u x %u = %u. What is left of %u at the end?"), z, y, z * y, x);
            return;
    }
}

inline void working(const Step& s, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    const unsigned x = s.x, y = s.y, z = s.z, v = s.v, d = s.digit;
    switch (s.kind) {
        case Kind::AddDigit:
            if (s.u) {
                if (z) snprintf(out, len, tr("%u + 1 = %u. Write %u."), x, x + 1, d);
                else snprintf(out, len, tr("Only the %u here. Write %u."), x, d);
            } else if (z) {
                snprintf(out, len, tr("%u + %u + 1 = %u. Write %u."), x, y, x + y + 1, d);
            } else {
                snprintf(out, len, tr("%u + %u = %u. Write %u."), x, y, x + y, d);
            }
            return;
        case Kind::Carry:
            snprintf(out, len, tr("%u is 1 ten and %u. Carry the 1 to the %s."), x, x % 10,
                     tr(columnNameLower(s.v)));
            return;
        case Kind::CarryOut:
            snprintf(out, len, tr("%u is 1 ten and %u. The carried 1 is the answer's first digit."), x,
                     x % 10);
            return;
        case Kind::SubDigit:
            if (s.u) snprintf(out, len, tr("Nothing to take away: write %u."), d);
            else snprintf(out, len, tr("%u - %u = %u. Write %u."), x, y, d, d);
            return;
        case Kind::Borrow:
            snprintf(out, len, tr("Lend 1 ten to the %s: %u becomes %u."),
                     tr(columnNameLower(static_cast<uint8_t>(s.u - 1))), x, d);
            return;
        case Kind::BorrowZero:
            snprintf(out, len, "%s", tr("The 0 became 10, then lent 1: write 9."));
            return;
        case Kind::MulDigit:
            if (z) snprintf(out, len, tr("%u x %u + %u = %u. Write %u."), x, y, z, x * y + z, d);
            else snprintf(out, len, tr("%u x %u = %u. Write %u."), x, y, x * y, d);
            return;
        case Kind::MulCarry:
            snprintf(out, len, tr("%u is %u tens and %u. Carry the %u to the %s."), x, x / 10, x % 10,
                     d, tr(columnNameLower(s.v)));
            return;
        case Kind::MulCarryOut:
            snprintf(out, len, tr("%u is %u tens and %u: write the %u in front."), x, x / 10, x % 10, d);
            return;
        case Kind::Placeholder:
            snprintf(out, len, "%s", tr("Times tens makes tens: write 0 in the ones first."));
            return;
        case Kind::DivDigit:
            if (d == 0) snprintf(out, len, tr("%u is less than %u: no %us fit. Write 0."), x, y, y);
            else if (x == d * y) snprintf(out, len, tr("%u x %u = %u. Write %u."), d, y, x, d);
            else snprintf(out, len, tr("%u x %u = %u, and %u over. Write %u."), d, y, d * y, x - d * y, d);
            return;
        case Kind::DivSkip:
            snprintf(out, len, tr("No %us in %u: carry the %u to make %u%u."), y, x, x, x, z);
            return;
        case Kind::DivCarry:
            snprintf(out, len, tr("%u - %u = %u. Carry %u to make %u%u."), x, z * y, d, d, d, v);
            return;
        case Kind::DivRemainder:
            snprintf(out, len, tr("%u - %u = %u. That is the remainder."), x, z * y, d);
            return;
    }
}

}  // namespace PencilMathCourse
