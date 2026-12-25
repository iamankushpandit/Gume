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

/* WHAT MONEY TEACHES, LEVEL BY LEVEL, IN SIX CURRENCIES.
 *
 * The player picks the money they use -- the US dollar, the euro, the
 * Japanese yen, the British pound, the Chinese yuan or the Indian rupee --
 * and every question is asked in it: its coins, and from level 3 or 4 its
 * notes. Each currency has the same eight steps: the smallest coins; more
 * coins, and making an amount; all the coins (or the first notes), and which
 * of two piles is worth more -- built so the pile with more pieces is often
 * worth less; notes; change in round steps; change exactly; making an amount
 * with the fewest pieces; and change from two prices at the shop.
 *
 * Amounts are whole numbers of the currency's smallest unit: cents, pence,
 * fen or whole yen and rupees. A pile is a list of DENOMINATION INDICES into
 * the currency's table, not of values, so a note and a coin are told apart
 * by what they are. Only one denomination of each value is used -- the
 * rupee's 10 and 20 are its coins, the yuan's 1 is its coin -- so no two
 * pieces on a screen have the same value and a different look.
 *
 * Wrong amounts are the slips players make: a piece missed, a piece counted
 * twice, every piece counted as one, the price given back as the change, a
 * step out either way.
 *
 * Pure C++, no Arduino and no heap: test/host/money_course_test.cpp compiles
 * this file as it is. Randomness comes in as a number. */
namespace MoneyCourse {

constexpr uint8_t LEVEL_COUNT = 8;
constexpr uint8_t CURRENCY_COUNT = 6;
constexpr uint8_t MAX_DENOMS = 14;
/* What a level has in play at once, and so the most buttons Make's tray
 * shows. */
constexpr uint8_t MAX_KINDS = 5;
constexpr uint8_t MAX_PILE = 12;
/* Make holds up to two rows of eight. */
constexpr uint8_t MAX_BUILT = 16;
/* What a box shows, which is what a pile may hold (MoneyLayout.h): a row of
 * notes over the coins, or coins alone in more rows. */
struct PileBox {
    uint8_t notes;          // with notes: at most this many of them
    uint8_t coins;          // ... and this many coins under them
    uint8_t coinsAlone;     // with no notes, this many coins
};
/* How much is this?: four notes over a row of eight, or two rows of eight. */
constexpr PileBox TOTAL_BOX = {4, 8, MAX_PILE};
/* A pile to compare has half the width: three notes over two rows of four,
 * or three rows of four. */
constexpr PileBox MORE_BOX = {3, 8, 12};

enum class Mode : uint8_t { Total, Make, More, Change };

/* What a level asks. */
enum class Mix : uint8_t {
    Totals,             // How much is this?
    TotalsMakes,        // ... and Make this amount
    TotalsMakesMores,   // ... and Which is worth more?
    Change,             // change from what is paid, every price numbered
    ChangeDrawn,        // change to the smallest unit, drawn at random
    Fewest,             // make an amount with the fewest pieces
    Shop,               // change from two prices, drawn
};

struct Level {
    const char* name;
    Mix mix;
    uint8_t from;           // the denominations in play: `kinds` of them from `from`
    uint8_t kinds;
    uint16_t lo;            // amounts asked run lo..hi in steps of `step`
    uint16_t hi;
    uint16_t step;
    uint16_t moreLo;        // More: the left pile's least value
    uint16_t moreHi;        // ... and its most
    uint16_t paid[3];       // Change, ChangeDrawn and Shop: what is paid
    uint16_t priceStep;     // ... and prices are whole multiples of this
};

/* Signs are drawn, not typeset: the panel fonts have none but the dollar.
 * The letters are ClockArt's figures for them. */
enum Sign : char { DOLLAR = 'D', EURO = 'E', YEN = 'Y', POUND = 'L', RUPEE = 'R' };

struct Currency {
    const char* code;       // "INR"
    const char* name;       // "Indian Rupee"
    char sign;              // a ClockArt figure (Sign)
    uint8_t decimals;       // 2: hundredths shown, 0: whole units
    char minor;             // 'c', 'p' or 0: an amount under one unit as "35c"
    uint16_t denoms[MAX_DENOMS];   // ascending: the coins, then the notes
    uint8_t count;
    uint8_t firstNote;      // denoms[firstNote..] are notes
    Level levels[LEVEL_COUNT];
};

constexpr uint16_t NONE[3] = {0, 0, 0};

/* The order the picker offers them in, which is also the number stored for
 * a player's choice: append, never reorder. */
constexpr Currency CURRENCIES[CURRENCY_COUNT] = {
    {"USD", Lang::key("US Dollar"), DOLLAR, 2, 'c',
     {1, 5, 10, 25, 50, 100, 500, 1000, 2000, 5000, 10000}, 11, 5,
     {{Lang::key("Ones and fives"), Mix::Totals, 0, 2, 3, 15, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Tens"), Mix::TotalsMakes, 0, 3, 3, 35, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Quarters"), Mix::TotalsMakesMores, 0, 4, 4, 75, 1, 14, 75, {0, 0, 0}, 0},
      {Lang::key("Dollar notes"), Mix::TotalsMakesMores, 2, 5, 100, 975, 25, 150, 700, {0, 0, 0}, 0},
      {Lang::key("Change in fives"), Mix::Change, 0, 5, 0, 0, 0, 0, 0, {25, 50, 100}, 5},
      {Lang::key("Change to the cent"), Mix::ChangeDrawn, 0, 5, 0, 0, 0, 0, 0, {50, 100, 150}, 1},
      {Lang::key("Fewest coins"), Mix::Fewest, 0, 5, 1, 99, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("At the shop"), Mix::Shop, 0, 5, 0, 0, 0, 0, 0, {500, 1000, 2000}, 25}}},
    {"EUR", Lang::key("Euro"), EURO, 2, 'c',
     {1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000}, 14, 8,
     {{Lang::key("Small coins"), Mix::Totals, 0, 3, 3, 15, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Up to twenty cents"), Mix::TotalsMakes, 0, 5, 3, 50, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Up to a euro"), Mix::TotalsMakesMores, 2, 5, 20, 300, 5, 50, 300, {0, 0, 0}, 0},
      {Lang::key("Euro notes"), Mix::TotalsMakesMores, 5, 5, 500, 2000, 50, 700, 2000, {0, 0, 0}, 0},
      {Lang::key("Change"), Mix::Change, 0, 5, 0, 0, 0, 0, 0, {500, 1000, 2000}, 50},
      {Lang::key("Change to the cent"), Mix::ChangeDrawn, 0, 5, 0, 0, 0, 0, 0, {1000, 2000, 5000}, 1},
      {Lang::key("Fewest coins"), Mix::Fewest, 3, 5, 10, 400, 10, 0, 0, {0, 0, 0}, 0},
      {Lang::key("At the shop"), Mix::Shop, 0, 5, 0, 0, 0, 0, 0, {2000, 5000, 10000}, 50}}},
    {"JPY", Lang::key("Japanese Yen"), YEN, 0, 0,
     {1, 5, 10, 50, 100, 500, 1000, 5000, 10000}, 9, 6,
     {{Lang::key("One and five yen"), Mix::Totals, 0, 2, 3, 15, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Ten yen"), Mix::TotalsMakes, 0, 3, 3, 40, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Up to five hundred"), Mix::TotalsMakesMores, 1, 5, 20, 800, 10, 100, 800, {0, 0, 0}, 0},
      {Lang::key("Yen notes"), Mix::TotalsMakesMores, 3, 5, 1000, 8000, 100, 2000, 7000, {0, 0, 0}, 0},
      {Lang::key("Change"), Mix::Change, 0, 5, 0, 0, 0, 0, 0, {100, 500, 1000}, 10},
      {Lang::key("Change to the yen"), Mix::ChangeDrawn, 0, 5, 0, 0, 0, 0, 0, {500, 1000, 5000}, 1},
      {Lang::key("Fewest pieces"), Mix::Fewest, 2, 5, 10, 2500, 10, 0, 0, {0, 0, 0}, 0},
      {Lang::key("At the shop"), Mix::Shop, 0, 5, 0, 0, 0, 0, 0, {1000, 5000, 10000}, 10}}},
    {"GBP", Lang::key("British Pound"), POUND, 2, 'p',
     {1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000}, 12, 8,
     {{Lang::key("Small coins"), Mix::Totals, 0, 3, 3, 15, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Up to twenty pence"), Mix::TotalsMakes, 0, 5, 3, 50, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Up to a pound"), Mix::TotalsMakesMores, 2, 5, 20, 300, 5, 50, 300, {0, 0, 0}, 0},
      {Lang::key("Pound notes"), Mix::TotalsMakesMores, 5, 5, 500, 2000, 50, 700, 2000, {0, 0, 0}, 0},
      {Lang::key("Change"), Mix::Change, 0, 5, 0, 0, 0, 0, 0, {500, 1000, 2000}, 50},
      {Lang::key("Change to the penny"), Mix::ChangeDrawn, 0, 5, 0, 0, 0, 0, 0, {1000, 2000, 5000}, 1},
      {Lang::key("Fewest coins"), Mix::Fewest, 3, 5, 10, 400, 10, 0, 0, {0, 0, 0}, 0},
      {Lang::key("At the shop"), Mix::Shop, 0, 5, 0, 0, 0, 0, 0, {1000, 2000, 5000}, 50}}},
    {"CNY", Lang::key("Chinese Yuan"), YEN, 2, 0,
     {10, 50, 100, 500, 1000, 2000, 5000, 10000}, 8, 3,
     {{Lang::key("Jiao coins"), Mix::Totals, 0, 2, 30, 150, 10, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Yuan coins"), Mix::TotalsMakes, 0, 3, 30, 500, 10, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Yuan notes"), Mix::TotalsMakesMores, 1, 4, 200, 3000, 50, 500, 3000, {0, 0, 0}, 0},
      {Lang::key("Bigger notes"), Mix::TotalsMakesMores, 2, 5, 1000, 9500, 100, 2000, 7000, {0, 0, 0}, 0},
      {Lang::key("Change"), Mix::Change, 0, 5, 0, 0, 0, 0, 0, {500, 1000, 2000}, 50},
      {Lang::key("Change to the jiao"), Mix::ChangeDrawn, 0, 5, 0, 0, 0, 0, 0, {1000, 2000, 5000}, 10},
      {Lang::key("Fewest pieces"), Mix::Fewest, 0, 5, 10, 2500, 10, 0, 0, {0, 0, 0}, 0},
      {Lang::key("At the shop"), Mix::Shop, 0, 5, 0, 0, 0, 0, 0, {2000, 5000, 10000}, 50}}},
    {"INR", Lang::key("Indian Rupee"), RUPEE, 0, 0,
     {1, 2, 5, 10, 20, 50, 100, 200, 500}, 9, 5,
     {{Lang::key("Small coins"), Mix::Totals, 0, 3, 3, 15, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Tens and twenties"), Mix::TotalsMakes, 0, 5, 3, 60, 1, 0, 0, {0, 0, 0}, 0},
      {Lang::key("Rupee notes"), Mix::TotalsMakesMores, 2, 5, 20, 300, 5, 50, 300, {0, 0, 0}, 0},
      {Lang::key("Bigger notes"), Mix::TotalsMakesMores, 4, 5, 200, 1000, 50, 250, 700, {0, 0, 0}, 0},
      {Lang::key("Change"), Mix::Change, 0, 5, 0, 0, 0, 0, 0, {50, 100, 500}, 5},
      {Lang::key("Change to the rupee"), Mix::ChangeDrawn, 0, 5, 0, 0, 0, 0, 0, {100, 200, 500}, 1},
      {Lang::key("Fewest pieces"), Mix::Fewest, 2, 5, 5, 500, 5, 0, 0, {0, 0, 0}, 0},
      {Lang::key("At the shop"), Mix::Shop, 0, 5, 0, 0, 0, 0, 0, {200, 500, 1000}, 5}}},
};

inline uint8_t clampCurrency(uint8_t c) { return c < CURRENCY_COUNT ? c : 0; }
inline const Currency& currency(uint8_t c) { return CURRENCIES[clampCurrency(c)]; }
inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
inline const Level& levelOf(uint8_t cur, uint8_t level) {
    return currency(cur).levels[clampLevel(level) - 1];
}
inline uint16_t denom(uint8_t cur, uint8_t index) { return currency(cur).denoms[index]; }
inline bool isNote(uint8_t cur, uint8_t index) { return index >= currency(cur).firstNote; }

inline uint16_t rangeCount(uint16_t lo, uint16_t hi, uint16_t step) {
    return step == 0 || hi < lo ? 0 : static_cast<uint16_t>((hi - lo) / step + 1);
}
inline uint16_t totalsIn(const Level& l) {
    return l.mix == Mix::Totals || l.mix == Mix::TotalsMakes || l.mix == Mix::TotalsMakesMores
        ? rangeCount(l.lo, l.hi, l.step) : 0;
}
inline uint16_t makesIn(const Level& l) {
    return l.mix == Mix::TotalsMakes || l.mix == Mix::TotalsMakesMores || l.mix == Mix::Fewest
        ? rangeCount(l.lo, l.hi, l.step) : 0;
}
inline uint16_t moresIn(const Level& l) {
    return l.mix == Mix::TotalsMakesMores ? rangeCount(l.moreLo, l.moreHi, l.step) : 0;
}
inline uint16_t changesIn(const Level& l) {
    if (l.mix != Mix::Change) return 0;
    uint16_t n = 0;
    for (uint8_t i = 0; i < 3; ++i) n = static_cast<uint16_t>(n + l.paid[i] / l.priceStep - 1);
    return n;
}
inline uint16_t poolSize(uint8_t cur, uint8_t level) {
    const Level& l = levelOf(cur, level);
    return static_cast<uint16_t>(totalsIn(l) + makesIn(l) + moresIn(l) + changesIn(l));
}
inline bool numbered(uint8_t cur, uint8_t level) {
    const Mix m = levelOf(cur, level).mix;
    return m != Mix::ChangeDrawn && m != Mix::Shop;
}
inline const char* levelName(uint8_t cur, uint8_t level) { return levelOf(cur, level).name; }
/* The eight steps by what they teach in any money, for lists drawn before
 * a currency is known -- Practice's list of levels. */
inline const char* stepName(uint8_t level) {
    static constexpr const char* NAMES[LEVEL_COUNT] = {
        Lang::key("Small coins"), Lang::key("More coins"), Lang::key("All the coins"), Lang::key("Notes"),
        Lang::key("Change"), Lang::key("Change exactly"), Lang::key("Fewest pieces"), Lang::key("At the shop")};
    return NAMES[clampLevel(level) - 1];
}
/* Notes are in play on a level. */
inline bool notesInPlay(uint8_t cur, uint8_t level) {
    const Level& l = levelOf(cur, level);
    return l.from + l.kinds > currency(cur).firstNote;
}

/* The longest English level line, in characters: what the test holds every
 * one to. A buffer for a translated one takes three times this. */
constexpr uint8_t LEVEL_LINE_MAX = 28;
inline int levelLine(uint8_t cur, uint8_t level, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    return snprintf(out, len, tr("Level %u: %s"), static_cast<unsigned>(clampLevel(level)),
                    tr(levelName(cur, level)));
}

/* An amount as a player reads it, without the sign: "35" and true for 35c
 * (the minor letter follows, and no sign goes before), "1.25", "1,765". The
 * return is whether the sign goes in front. */
inline bool amountText(uint8_t cur, uint32_t v, char* out, size_t len) {
    const Currency& c = currency(cur);
    if (c.decimals == 2) {
        if (v < 100 && c.minor != 0) {
            snprintf(out, len, "%u%c", static_cast<unsigned>(v), c.minor);
            return false;
        }
        snprintf(out, len, "%u.%02u", static_cast<unsigned>(v / 100), static_cast<unsigned>(v % 100));
        return true;
    }
    if (v >= 1000) {
        snprintf(out, len, "%u,%03u", static_cast<unsigned>(v / 1000), static_cast<unsigned>(v % 1000));
    } else {
        snprintf(out, len, "%u", static_cast<unsigned>(v));
    }
    return true;
}

/* What is written on a piece: its value in the units a player says it in --
 * "25" for a quarter, "5" for a five-euro note, "0.5" for the yuan's 5 jiao. */
inline void pieceText(uint8_t cur, uint8_t index, char* out, size_t len) {
    const Currency& c = currency(cur);
    const uint16_t v = c.denoms[index];
    if (c.decimals == 2 && v >= 100) {
        snprintf(out, len, "%u", static_cast<unsigned>(v / 100));
    } else if (c.decimals == 2 && c.minor == 0) {
        snprintf(out, len, "0.%u", static_cast<unsigned>(v / 10));
    } else if (c.decimals == 2) {
        snprintf(out, len, "%u%c", static_cast<unsigned>(v), c.minor);
    } else {
        snprintf(out, len, "%u", static_cast<unsigned>(v));
    }
}

struct Round {
    uint8_t currency = 0;
    uint8_t level = 1;
    Mode mode = Mode::Total;
    /* Total: the pile. More: the left pile and the right. Denomination
     * indices, largest first. */
    uint8_t a[MAX_PILE] = {};
    uint8_t aCount = 0;
    uint8_t b[MAX_PILE] = {};
    uint8_t bCount = 0;
    /* Total and Make: the amount. Change: the change. */
    uint16_t target = 0;
    /* Change: one price, or two added; and what is paid. */
    uint16_t price = 0;
    uint16_t price2 = 0;
    uint16_t paid = 0;
    /* Make on a Fewest level: Done is right only with the fewest pieces. */
    bool fewest = false;
    /* More: 0 if the left pile is worth more, 1 the right. */
    uint8_t more = 0;
    uint16_t options[4] = {};
    uint8_t correct = 0;
};

inline uint32_t value(uint8_t cur, const uint8_t* pieces, uint8_t n) {
    uint32_t t = 0;
    for (uint8_t i = 0; i < n; ++i) t += denom(cur, pieces[i]);
    return t;
}

/* The fewest pieces of the level's kinds that make `v` -- largest first,
 * which is the least for every window these tables use (the test searches).
 * `out`, if given, receives them. 255 when `v` cannot be made. */
inline uint8_t fewestPieces(uint8_t cur, uint8_t from, uint8_t kinds, uint32_t v, uint8_t* out = nullptr,
                            uint8_t room = 0) {
    uint8_t n = 0;
    for (int8_t k = static_cast<int8_t>(from + kinds - 1); k >= static_cast<int8_t>(from); --k) {
        const uint16_t d = denom(cur, static_cast<uint8_t>(k));
        while (v >= d) {
            v -= d;
            if (out != nullptr && n < room) out[n] = static_cast<uint8_t>(k);
            ++n;
        }
    }
    return v == 0 ? n : 255;
}
inline uint8_t fewestPieces(uint8_t cur, uint8_t level, uint32_t v) {
    const Level& l = levelOf(cur, level);
    return fewestPieces(cur, l.from, l.kinds, v);
}

/* What is paid, as the pieces a player would hand over: the fewest of all
 * the currency's denominations. */
inline uint8_t paidPieces(uint8_t cur, uint32_t v, uint8_t* out, uint8_t room) {
    return fewestPieces(cur, 0, currency(cur).count, v, out, room);
}

/* A pile holds no more notes and coins than its box shows. */
inline bool pileFits(uint8_t cur, const uint8_t* pieces, uint8_t n, const PileBox& box) {
    uint8_t notes = 0;
    for (uint8_t i = 0; i < n; ++i) notes = static_cast<uint8_t>(notes + (isNote(cur, pieces[i]) ? 1 : 0));
    const uint8_t coins = static_cast<uint8_t>(n - notes);
    return notes == 0 ? coins <= box.coinsAlone : notes <= box.notes && coins <= box.coins;
}

/* The question line. */
inline const char* prompt(const Round& r, Lang::Words tr = Lang::asIs) {
    switch (r.mode) {
        case Mode::Make:
            if (!r.fewest) return tr("Make this amount");
            return notesInPlay(r.currency, r.level) ? tr("Use the fewest coins and notes")
                                                    : tr("Make it with the fewest coins");
        case Mode::More: return tr("Which is worth more?");
        case Mode::Change: return tr("How much change?");
        case Mode::Total:
        default: return tr("How much is this?");
    }
}

namespace detail {

inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* A pile worth exactly `total`, of between `minN` and `maxN` pieces of the
 * level's kinds that fits its box, larger pieces chosen at random first.
 * False when none was found -- the caller tries other numbers. */
inline bool pileOf(uint8_t cur, const Level& l, uint32_t total, uint8_t minN, uint8_t maxN, const PileBox& box,
                   uint32_t& s, uint8_t* out, uint8_t& n) {
    for (uint8_t attempt = 0; attempt < 60; ++attempt) {
        n = 0;
        uint32_t left = total;
        while (left > 0 && n < MAX_PILE) {
            uint8_t fit[MAX_KINDS];
            uint8_t f = 0;
            for (uint8_t k = l.from; k < l.from + l.kinds; ++k) {
                if (denom(cur, k) <= left) fit[f++] = k;
            }
            if (f == 0) break;
            /* One of the three largest that fit: small pieces only, and a
             * pile is a fistful nobody counts. */
            const uint8_t k = fit[f - 1 - stir(s) % (f < 3 ? f : 3)];
            out[n++] = k;
            left -= denom(cur, k);
        }
        if (left == 0 && n >= minN && n <= maxN && pileFits(cur, out, n, box)) {
            /* Largest first, as a player would lay them out. */
            for (uint8_t i = 1; i < n; ++i) {
                for (uint8_t j = i; j > 0 && out[j] > out[j - 1]; --j) {
                    const uint8_t t = out[j];
                    out[j] = out[j - 1];
                    out[j - 1] = t;
                }
            }
            return true;
        }
    }
    /* Chance found nothing: the fewest pieces, largest first, if they do. */
    n = fewestPieces(cur, l.from, l.kinds, total, out, MAX_PILE);
    return n != 255 && n >= minN && n <= maxN && n <= MAX_PILE && pileFits(cur, out, n, box);
}

/* The amounts a slip can come to share a step with the answer: a quarter
 * missed from $1.25 is $1.00, which steps of 10 would refuse. */
inline uint16_t gcd(uint16_t a, uint16_t b) {
    while (b != 0) {
        const uint16_t t = static_cast<uint16_t>(a % b);
        a = b;
        b = t;
    }
    return a == 0 ? 1 : a;
}

struct Options {
    uint16_t v[4] = {};
    uint8_t n = 0;
    uint16_t lo = 1;
    uint16_t hi = 60000;
    uint16_t step = 1;

    bool add(long value) {
        if (n >= 4 || value < lo || value > hi || value % step != 0) return false;
        for (uint8_t i = 0; i < n; ++i) {
            if (v[i] == value) return false;
        }
        v[n++] = static_cast<uint16_t>(value);
        return true;
    }
};

inline void place(Round& r, Options& o, long key, const long* more, uint8_t moreCount, uint32_t& s) {
    const long answer = r.target;
    o.add(answer);
    o.add(key);
    long pick[6];
    for (uint8_t i = 0; i < moreCount; ++i) pick[i] = more[i];
    for (uint8_t i = moreCount; i > 1; --i) {
        const uint8_t j = static_cast<uint8_t>(stir(s) % i);
        const long t = pick[i - 1];
        pick[i - 1] = pick[j];
        pick[j] = t;
    }
    for (uint8_t i = 0; i < moreCount && o.n < 4; ++i) o.add(pick[i]);
    const bool up = (stir(s) & 1U) != 0;
    for (long d = o.step; o.n < 4 && d < 400L * o.step; d += o.step) {
        o.add(answer + (up ? d : -d));
        o.add(answer + (up ? -d : d));
    }
    for (uint8_t i = 3; i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>(stir(s) % (i + 1));
        const uint16_t t = o.v[i];
        o.v[i] = o.v[j];
        o.v[j] = t;
    }
    for (uint8_t i = 0; i < 4; ++i) {
        r.options[i] = o.v[i];
        if (o.v[i] == r.target) r.correct = i;
    }
}

inline void totalOptions(Round& r, const Level& l, uint32_t& s) {
    /* A piece missed -- the biggest is the one most often skipped -- a piece
     * counted twice, every piece counted as one. Steps of the level's
     * smallest piece, so a slip is an amount the pile could have been. */
    Options o;
    o.step = gcd(l.step, denom(r.currency, l.from));
    o.lo = o.step;
    const long t = r.target;
    const long big = denom(r.currency, r.a[0]);
    const long small = denom(r.currency, r.a[r.aCount - 1]);
    long more[5];
    uint8_t m = 0;
    more[m++] = t + small;
    more[m++] = static_cast<long>(r.aCount) * o.step;
    more[m++] = t - small;
    more[m++] = t + big;
    place(r, o, t - big, more, m, s);
}

inline void changeOptions(Round& r, const Level& l, uint32_t& s) {
    /* The price given back, a step or ten out either way; from two prices,
     * one of them left out. */
    Options o;
    o.step = l.priceStep;
    o.lo = l.priceStep;
    const long t = r.target;
    const long out = l.priceStep == 1 ? 10 : 2L * l.priceStep;
    long more[5];
    uint8_t m = 0;
    more[m++] = t + out;
    more[m++] = t - out;
    if (l.priceStep == 1) {
        more[m++] = t + 1;
        more[m++] = t - 1;
    }
    long key = r.price;
    if (r.price2 > 0) {
        key = static_cast<long>(r.paid) - r.price;
        more[m++] = static_cast<long>(r.price) + r.price2;
    }
    place(r, o, key, more, m, s);
}

}   // namespace detail

/* Question `item` of a numbered level, in currency `cur`. */
inline bool make(uint8_t cur, uint8_t level, uint16_t item, uint32_t rnd, Round& r) {
    cur = clampCurrency(cur);
    level = clampLevel(level);
    const Level& l = levelOf(cur, level);
    if (!numbered(cur, level) || item >= poolSize(cur, level)) return false;
    uint32_t s = rnd ^ 0x2C1B3C6DUL;
    if (s == 0) s = 1;
    detail::stir(s);
    r = Round{};
    r.currency = cur;
    r.level = level;

    if (item < totalsIn(l)) {
        r.mode = Mode::Total;
        r.target = static_cast<uint16_t>(l.lo + item * l.step);
        const uint8_t minN = level <= 2 ? 3 : (level == 3 ? 4 : 2);
        const uint8_t maxN = level <= 3 ? 6 : 8;
        if (!detail::pileOf(cur, l, r.target, minN, maxN, TOTAL_BOX, s, r.a, r.aCount)) {
            /* Largest first: the fewest pieces, which always fits. */
            r.aCount = fewestPieces(cur, l.from, l.kinds, r.target, r.a, MAX_PILE);
        }
        detail::totalOptions(r, l, s);
        return true;
    }
    item = static_cast<uint16_t>(item - totalsIn(l));
    if (item < makesIn(l)) {
        r.mode = Mode::Make;
        r.target = static_cast<uint16_t>(l.lo + item * l.step);
        r.fewest = l.mix == Mix::Fewest;
        return true;
    }
    item = static_cast<uint16_t>(item - makesIn(l));
    if (item < moresIn(l)) {
        /* Two piles a little apart, and half the time the one with more
         * pieces is worth less: "more pieces is more money" is the trap. */
        r.mode = Mode::More;
        const long left = static_cast<long>(l.moreLo) + static_cast<long>(item) * l.step;
        for (uint8_t attempt = 0; attempt < 80; ++attempt) {
            const long delta = (1 + static_cast<long>(detail::stir(s) % 10)) * l.step;
            const long right = (detail::stir(s) & 1U) ? left + delta : left - delta;
            if (right < 2L * denom(cur, l.from) || right > static_cast<long>(l.moreHi) + 10L * l.step) continue;
            uint8_t na = 0;
            uint8_t nb = 0;
            if (!detail::pileOf(cur, l, static_cast<uint32_t>(left), 2, MAX_PILE, MORE_BOX, s, r.a, na)) {
                continue;
            }
            if (!detail::pileOf(cur, l, static_cast<uint32_t>(right), 2, MAX_PILE, MORE_BOX, s, r.b, nb)) {
                continue;
            }
            r.aCount = na;
            r.bCount = nb;
            const bool leftMore = left > right;
            const bool trap = (detail::stir(s) & 1U) != 0;
            const bool morePiecesWins = leftMore ? na > nb : nb > na;
            if (trap && morePiecesWins && attempt < 60) continue;
            r.more = leftMore ? 0 : 1;
            r.target = static_cast<uint16_t>(left);
            return true;
        }
        return false;
    }
    item = static_cast<uint16_t>(item - moresIn(l));
    /* Change in round steps: each of the three amounts paid, every price
     * below it in steps of priceStep. */
    r.mode = Mode::Change;
    uint8_t row = 0;
    while (row < 2 && item >= l.paid[row] / l.priceStep - 1) {
        item = static_cast<uint16_t>(item - (l.paid[row] / l.priceStep - 1));
        ++row;
    }
    r.paid = l.paid[row];
    r.price = static_cast<uint16_t>(l.priceStep * (1 + item));
    r.target = static_cast<uint16_t>(r.paid - r.price);
    detail::changeOptions(r, l, s);
    return true;
}

/* A question of a drawn level: change exactly, or from two prices. */
inline void makeDrawn(uint8_t cur, uint8_t level, uint32_t rnd, Round& r) {
    cur = clampCurrency(cur);
    level = clampLevel(level);
    const Level& l = levelOf(cur, level);
    uint32_t s = rnd ^ 0x19E3779BUL;
    if (s == 0) s = 1;
    detail::stir(s);
    r = Round{};
    r.currency = cur;
    r.level = level;
    r.mode = Mode::Change;
    r.paid = l.paid[detail::stir(s) % 3];
    const uint32_t steps = r.paid / l.priceStep;
    if (l.mix == Mix::Shop) {
        /* Two prices, each up to half of what is paid, and less together. */
        const uint32_t half = steps / 2 > 1 ? steps / 2 : 1;
        do {
            r.price = static_cast<uint16_t>(l.priceStep * (1 + detail::stir(s) % half));
            r.price2 = static_cast<uint16_t>(l.priceStep * (1 + detail::stir(s) % half));
        } while (r.price + r.price2 >= r.paid);
        r.target = static_cast<uint16_t>(r.paid - r.price - r.price2);
    } else {
        r.price = static_cast<uint16_t>(l.priceStep * (1 + detail::stir(s) % (steps - 1)));
        r.target = static_cast<uint16_t>(r.paid - r.price);
    }
    detail::changeOptions(r, l, s);
}

inline uint32_t token(const Round& r) {
    return (static_cast<uint32_t>(r.paid) << 16) ^ (static_cast<uint32_t>(r.price) << 8) ^ r.price2;
}

}   // namespace MoneyCourse
