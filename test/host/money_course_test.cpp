// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: money

// Host-side test of src/games/MoneyCourse.h: the six currencies of Money,
// their levels and the rounds each one asks. The header is pure C++, and
// this file is what proves it, since it will not compile otherwise.
//
// Not run by CI and not picked up by pio test. Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/money_course_test.cpp -o money_course_test && ./money_course_test
//
// For every currency, every numbered item and many drawn rounds: a pile adds
// up to what the round says, uses only the level's pieces and fits its box;
// Make asks an amount the tray can build in the box; More's two piles differ
// and the more valuable one often has fewer pieces; Change is paid minus the
// prices and what is paid is a handful of pieces; four different amounts,
// exactly one right, the commonest slip among them, every one a multiple of
// the level's step, short enough for a button, and the right one in each slot
// about a quarter of the time. Fewest pieces is checked against a search.
#include "MoneyCourse.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace MoneyCourse;

static int failures = 0;
static int checks = 0;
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

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
};

static bool has(const Round& r, long v) {
    for (int i = 0; i < 4; ++i) {
        if (r.options[i] == v) return true;
    }
    return false;
}

static void pileOk(uint8_t cur, uint8_t level, const uint8_t* pieces, uint8_t n, uint8_t maxN,
                   const PileBox& box) {
    const Level& l = levelOf(cur, level);
    CHECK(n >= 1 && n <= maxN, "%s level %u pile of %u", currency(cur).code, level, n);
    CHECK(pileFits(cur, pieces, n, box), "%s level %u pile fits its box",
          currency(cur).code, level);
    for (uint8_t i = 0; i < n; ++i) {
        CHECK(pieces[i] >= l.from && pieces[i] < l.from + l.kinds, "%s level %u piece %u in play",
              currency(cur).code, level, pieces[i]);
        if (i > 0) CHECK(pieces[i] <= pieces[i - 1], "largest first");
    }
}

struct Tally {
    int slot[4] = {};
    int total = 0;
};

static void checkOptions(const Round& r, uint16_t step, Tally& t) {
    int right = 0;
    for (int i = 0; i < 4; ++i) {
        CHECK(r.options[i] >= 1, "positive");
        CHECK(r.options[i] % step == 0, "%s level %u: %u in steps of %u", currency(r.currency).code,
              r.level, r.options[i], step);
        char text[16];
        amountText(r.currency, r.options[i], text, sizeof(text));
        CHECK(std::strlen(text) <= 6, "fits a button: %s", text);
        for (int j = i + 1; j < 4; ++j) CHECK(r.options[i] != r.options[j], "distinct");
        if (r.options[i] == r.target) ++right;
    }
    CHECK(right == 1 && r.options[r.correct] == r.target, "one right");
    ++t.slot[r.correct];
    ++t.total;
}

/* The least number of pieces of a window for every amount to `top`, by search. */
static void leastBySearch(uint8_t cur, uint8_t from, uint8_t kinds, int top, int* best) {
    best[0] = 0;
    for (int v = 1; v <= top; ++v) {
        best[v] = 1000;
        for (int k = from; k < from + kinds; ++k) {
            const int d = denom(cur, static_cast<uint8_t>(k));
            if (d <= v && best[v - d] + 1 < best[v]) best[v] = best[v - d] + 1;
        }
    }
}

static int best[12000];

static void checkCurrency(uint8_t cur) {
    const Currency& c = currency(cur);
    CHECK(c.count <= MAX_DENOMS && c.firstNote < c.count, "%s table", c.code);
    for (uint8_t i = 1; i < c.count; ++i) CHECK(c.denoms[i] > c.denoms[i - 1], "%s ascending", c.code);
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        const Level& l = levelOf(cur, level);
        char line[64];
        CHECK(levelLine(cur, level, line, sizeof(line)) <= LEVEL_LINE_MAX, "line fits: %s", line);
        CHECK(l.kinds >= 2 && l.kinds <= MAX_KINDS && l.from + l.kinds <= c.count, "%s level %u window",
              c.code, level);
        if (makesIn(l) > 0) {
            leastBySearch(cur, l.from, l.kinds, l.hi, best);
            for (int v = l.lo; v <= l.hi; v += l.step) {
                CHECK(fewestPieces(cur, l.from, l.kinds, v) == best[v], "%s level %u fewest for %d", c.code,
                      level, v);
            }
        }
        if (l.mix == Mix::Change || l.mix == Mix::ChangeDrawn || l.mix == Mix::Shop) {
            for (uint8_t i = 0; i < 3; ++i) {
                uint8_t out[MAX_PILE];
                const uint8_t n = paidPieces(cur, l.paid[i], out, MAX_PILE);
                CHECK(n >= 1 && n <= 3, "%s level %u pays %u in %u pieces", c.code, level, l.paid[i], n);
                CHECK(l.paid[i] % l.priceStep == 0 && l.paid[i] / l.priceStep >= 2, "%s paid in steps", c.code);
            }
        }
        Tally t;
        int trap = 0;
        int mores = 0;
        Rng rng(level * 7919U + cur * 104729U);
        if (numbered(cur, level)) {
            CHECK(poolSize(cur, level) >= 10 && poolSize(cur, level) <= Course::QuestionDeck::MAX_ITEMS,
                  "%s level %u pool %u", c.code, level, poolSize(cur, level));
            for (uint16_t item = 0; item < poolSize(cur, level); ++item) {
                for (int k = 0; k < 24; ++k) {
                    Round r;
                    CHECK(make(cur, level, item, rng.next(), r), "%s level %u item %u", c.code, level, item);
                    CHECK(r.currency == cur && r.level == level, "round says where it is");
                    switch (r.mode) {
                        case Mode::Total:
                            CHECK(value(cur, r.a, r.aCount) == r.target, "total adds up");
                            CHECK(r.target >= l.lo && r.target <= l.hi, "total in range");
                            pileOk(cur, level, r.a, r.aCount, MAX_PILE, TOTAL_BOX);
                            if (r.aCount >= 2) CHECK(has(r, static_cast<long>(r.target) - denom(cur, r.a[0])), "a piece missed");
                            checkOptions(r, detail::gcd(l.step, denom(cur, l.from)), t);
                            break;
                        case Mode::Make:
                            CHECK(r.target >= l.lo && r.target <= l.hi, "make in range");
                            CHECK(fewestPieces(cur, level, r.target) <= MAX_BUILT, "%s level %u: %u buildable",
                                  c.code, level, r.target);
                            CHECK(r.fewest == (l.mix == Mix::Fewest), "fewest only on its level");
                            break;
                        case Mode::More: {
                            const uint32_t a = value(cur, r.a, r.aCount);
                            const uint32_t b = value(cur, r.b, r.bCount);
                            CHECK(a != b, "piles differ");
                            CHECK(r.more == (a > b ? 0 : 1), "more is right");
                            pileOk(cur, level, r.a, r.aCount, MAX_PILE, MORE_BOX);
                            pileOk(cur, level, r.b, r.bCount, MAX_PILE, MORE_BOX);
                            const bool fewerWins = a > b ? r.aCount < r.bCount : r.bCount < r.aCount;
                            if (fewerWins) ++trap;
                            ++mores;
                            break;
                        }
                        case Mode::Change:
                            CHECK(r.target == r.paid - r.price - r.price2, "change");
                            CHECK(r.price % l.priceStep == 0, "price in steps");
                            CHECK(has(r, r.price), "the price given back");
                            checkOptions(r, l.priceStep, t);
                            break;
                    }
                }
            }
            Round none;
            CHECK(!make(cur, level, poolSize(cur, level), 1, none), "past the pool");
        } else {
            for (int k = 0; k < 6000; ++k) {
                Round r;
                makeDrawn(cur, level, rng.next(), r);
                CHECK(r.mode == Mode::Change && r.price + r.price2 < r.paid, "drawn change");
                CHECK(r.target == r.paid - r.price - r.price2, "change adds up");
                CHECK(r.price % l.priceStep == 0 && r.price2 % l.priceStep == 0, "prices in steps");
                if (l.mix == Mix::Shop) {
                    CHECK(r.price2 > 0 && has(r, r.paid - r.price), "a price left out");
                } else {
                    CHECK(r.price2 == 0 && has(r, r.price), "the price given back");
                }
                checkOptions(r, l.priceStep, t);
            }
        }
        if (t.total > 0) {
            for (int i = 0; i < 4; ++i) {
                CHECK(t.slot[i] * 100 > t.total * 18 && t.slot[i] * 100 < t.total * 32,
                      "%s level %u slot %d %d of %d", c.code, level, i, t.slot[i], t.total);
            }
        }
        if (mores > 0) {
            CHECK(trap * 100 > mores * 30, "%s level %u fewer pieces worth more %d of %d", c.code, level, trap,
                  mores);
        }
        std::printf("%s level %u %-20s pool %3u  trap %d/%d\n", c.code, level, levelName(cur, level),
                    numbered(cur, level) ? poolSize(cur, level) : 0, trap, mores);
    }
}

int main() {
    CHECK(clampLevel(0) == 1 && clampLevel(99) == LEVEL_COUNT, "clamp");
    CHECK(clampCurrency(200) == 0, "an unknown currency is the first");
    char buf[16];
    CHECK(amountText(0, 125, buf, sizeof(buf)) && std::strcmp(buf, "1.25") == 0, "dollars: %s", buf);
    CHECK(!amountText(0, 35, buf, sizeof(buf)) && std::strcmp(buf, "35c") == 0, "cents: %s", buf);
    CHECK(amountText(2, 1765, buf, sizeof(buf)) && std::strcmp(buf, "1,765") == 0, "yen: %s", buf);
    CHECK(!amountText(3, 40, buf, sizeof(buf)) && std::strcmp(buf, "40p") == 0, "pence: %s", buf);
    CHECK(amountText(4, 50, buf, sizeof(buf)) && std::strcmp(buf, "0.50") == 0, "jiao: %s", buf);
    CHECK(amountText(5, 167, buf, sizeof(buf)) && std::strcmp(buf, "167") == 0, "rupees: %s", buf);
    pieceText(4, 1, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "0.5") == 0, "five jiao: %s", buf);
    pieceText(1, 9, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "10") == 0, "a ten-euro note: %s", buf);
    pieceText(0, 3, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "25c") == 0, "a quarter: %s", buf);
    for (uint8_t cur = 0; cur < CURRENCY_COUNT; ++cur) checkCurrency(cur);

    Course::Ladder ladder;
    ladder.start(LEVEL_COUNT, 0);
    for (int i = 0; i < 200; ++i) ladder.answer(true);
    CHECK(ladder.level() == LEVEL_COUNT, "climbs to the top");
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
