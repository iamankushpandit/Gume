// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: micropoly

// Host-side test of src/games/MicroPolyDeal.h: haggling with the computer.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/micropoly_deal_test.cpp src/games/MicroPolyDeal.cpp src/games/MicroPolyRules.cpp -o micropoly_deal_test && ./micropoly_deal_test
//
// What a deal may be (whose streets, no houses, the money on hand, the
// player's own turn); the tempers as the player meets them -- Easy takes the
// price on the third offer, Fair asks about a third more and gives way,
// Tough wants about double and stops after four offers; that a counter
// offer always stands on the next round and never rises; that pairs cost
// what they should; that a computer keeps its reserve; and that a deal
// moves exactly the streets and the money it says.

#include "MicroPolyDeal.h"

#include <cstdio>
#include <cstring>

using namespace Mp;
using namespace Mp::Deal;

static int failures = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            if (++failures <= 25) {                              \
                std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                        \
                std::printf("\n");                               \
            }                                                    \
        }                                                        \
    } while (0)

/* The first street of each of the first `n` colours, in board order. */
static uint8_t streetOf(uint8_t group) {
    for (uint8_t q = 0; q < SQUARES; ++q) {
        if (square(q).kind == Kind::Street && square(q).group == group) return q;
    }
    return NO_SQUARE;
}

/* Two players, the player (seat 0) to move, nothing owned. */
static State table() {
    State s;
    reset(s, 2, 0, 0);
    s.turn = 0;
    s.phase = Phase::Roll;
    return s;
}

static int32_t price(uint8_t q) { return square(q).price; }

/* How many offers of `money` it takes, at most `limit`; 0 if never. */
static uint8_t triesAt(const State& s, Offer o, Temper t, int32_t money, uint32_t seed, uint8_t limit) {
    o.money = money;
    for (uint8_t round = 0; round < limit; ++round) {
        const Reply r = respond(s, o, t, round, seed);
        if (r.answer == Answer::Yes) return static_cast<uint8_t>(round + 1);
        if (r.answer == Answer::Done) return 0;
    }
    return 0;
}

static void testValid() {
    State s = table();
    const uint8_t a = streetOf(2), b = partner(a), c = streetOf(5);
    s.owner[a] = 0;
    s.owner[b] = 1;
    s.owner[c] = 1;
    CHECK(tradeable(s, a) && tradeable(s, b), "owned bare streets are tradeable");
    CHECK(!tradeable(s, START), "a corner is not a street");
    CHECK(!tradeable(s, streetOf(7)), "an unowned street is not tradeable");

    Offer o;
    o.partner = 1;
    o.get = b;
    o.money = 100;
    CHECK(valid(s, o), "buying their street");
    o.get = a;
    CHECK(!valid(s, o), "buying your own street");
    o.get = NO_SQUARE;
    CHECK(!valid(s, o), "a deal with no street");
    o.give = a;
    o.money = -100;
    CHECK(valid(s, o), "selling yours");
    o.money = -(s.cash[1] + 1);
    CHECK(!valid(s, o), "more than they have");
    o = Offer{};
    o.partner = 0;
    o.get = b;
    CHECK(!valid(s, o), "a deal with yourself");
    o.partner = 1;
    o.money = s.cash[0] + 1;
    CHECK(!valid(s, o), "more than you have");
    o.money = 10;
    s.phase = Phase::Buy;
    CHECK(!valid(s, o), "not while a buy is open");
    s.phase = Phase::After;
    CHECK(valid(s, o), "after the roll");
    s.level[c] = 1;   // b's colour is a's; c is another colour with a house
    o.get = c;
    CHECK(!valid(s, o), "a street with a house");
    s.level[c] = 0;
    s.owner[partner(c)] = 1;
    s.level[partner(c)] = 1;
    CHECK(!tradeable(s, c), "a house on the other street of its colour");
}

/* The tempers as a player meets them, over many haggles and every street. */
static void testTempers() {
    uint32_t easyTries[4] = {0, 0, 0, 0};
    uint32_t toughNever = 0, toughHaggles = 0, fairNever = 0;
    for (uint8_t group = 0; group < GROUPS; ++group) {
        State s = table();
        const uint8_t q = streetOf(group);
        s.owner[q] = 1;   // theirs; its partner nobody's, so no pair either way
        Offer o;
        o.partner = 1;
        o.get = q;
        for (uint32_t seed = 1; seed <= 200; ++seed) {
            const uint8_t e = triesAt(s, o, Temper::Easy, price(q), seed, 10);
            CHECK(e >= 2 && e <= 3, "Easy takes the price on the 2nd or 3rd offer, not the %u", e);
            if (e < 4) ++easyTries[e];
            CHECK(triesAt(s, o, Temper::Easy, price(q) * 112 / 100, seed, 10) == 1,
                  "Easy takes 12%% over at once");

            const uint8_t f = triesAt(s, o, Temper::Fair, price(q), seed, 10);
            if (f == 0) ++fairNever;
            CHECK(triesAt(s, o, Temper::Fair, price(q) * 140 / 100, seed, 10) == 1,
                  "Fair takes 40%% over at once");
            CHECK(triesAt(s, o, Temper::Fair, price(q) * 112 / 100, seed, 10) != 0,
                  "Fair comes down to 12%% over");

            ++toughHaggles;
            if (triesAt(s, o, Temper::Tough, price(q), seed, 10) == 0) ++toughNever;
            CHECK(triesAt(s, o, Temper::Tough, price(q) * 3 / 2, seed, 10) == 0,
                  "Tough never takes half again");
            CHECK(triesAt(s, o, Temper::Tough, price(q) * 22 / 10, seed, 10) == 1,
                  "Tough takes 2.2x at once");
            o.money = price(q) * 3;
            CHECK(respond(s, o, Temper::Tough, 4, seed).answer == Answer::Done,
                  "Tough stops after four offers");
            CHECK(respond(s, o, Temper::Easy, 40, seed).answer == Answer::Yes, "Easy never stops");
        }
    }
    CHECK(toughNever == toughHaggles, "Tough took the plain price in %u of %u haggles",
          toughHaggles - toughNever, toughHaggles);
    CHECK(fairNever == GROUPS * 200, "Fair never takes the plain price");
    std::printf("Easy took the price on try 2: %u, try 3: %u\n", easyTries[2], easyTries[3]);
}

/* A counter stands on the next round, and never goes up. */
static void testCounters() {
    for (uint8_t t = 0; t < TEMPERS; ++t) {
        const Temper temper = static_cast<Temper>(t);
        for (uint8_t group = 0; group < GROUPS; ++group) {
            State s = table();
            const uint8_t q = streetOf(group);
            const uint8_t mine = streetOf(static_cast<uint8_t>((group + 3) % GROUPS));
            s.owner[q] = 1;
            s.owner[mine] = 0;
            for (int kind = 0; kind < 3; ++kind) {
                Offer o;
                o.partner = 1;
                if (kind != 1) o.get = q;      // buy, or swap
                if (kind != 0) o.give = mine;  // sell, or swap
                for (uint32_t seed = 1; seed <= 60; ++seed) {
                    int32_t last = 1 << 30;
                    for (uint8_t round = 0; round < 8; ++round) {
                        o.money = kind == 1 ? -price(mine) * 2 : 0;   // a cheeky start
                        const Reply r = respond(s, o, temper, round, seed);
                        /* A swap can be good enough for it as it stands. */
                        if (r.answer == Answer::Done || r.answer == Answer::Yes) break;
                        CHECK(r.money % STEP == 0, "a counter of $%ld is not a round sum", static_cast<long>(r.money));
                        CHECK(r.money <= last, "temper %u: the counter rose from %ld to %ld", t,
                              static_cast<long>(last), static_cast<long>(r.money));
                        last = r.money;
                        Offer take = o;
                        take.money = r.money;
                        const Reply next = respond(s, take, temper, static_cast<uint8_t>(round + 1), seed);
                        CHECK(next.answer == Answer::Yes || next.answer == Answer::Done,
                              "temper %u: its own counter refused next round", t);
                    }
                }
            }
        }
    }
}

/* Pairs: completing the player's costs more, breaking its own far more. */
static void testPairs() {
    State s = table();
    const uint8_t a = streetOf(4), b = partner(a);
    Offer o;
    o.partner = 1;
    o.get = b;
    s.owner[b] = 1;
    const int32_t plain = ask(s, o, 0);
    s.owner[a] = 0;   // the player holds the other one
    const int32_t handsPair = ask(s, o, 0);
    s.owner[a] = 1;   // they hold both
    const int32_t breaksPair = ask(s, o, 0);
    CHECK(plain == price(b), "a plain street at no margin is its price: %ld", static_cast<long>(plain));
    CHECK(handsPair == price(b) + price(b) * PAIR_GIVE / 100, "handing over a pair");
    CHECK(breaksPair == price(b) + price(b) * PAIR_BREAK / 100, "breaking its pair");

    /* Selling the player's half of a pair it holds the other half of: it
     * pays more than the price for the set it completes. */
    State t = table();
    const uint8_t c = streetOf(6), d = partner(c);
    t.owner[c] = 0;
    t.owner[d] = 1;
    Offer sell;
    sell.partner = 1;
    sell.give = c;
    const int32_t pays = -ask(t, sell, 0);
    CHECK(pays > price(c), "it pays $%ld for the street that completes its pair (price $%ld)",
          static_cast<long>(pays), static_cast<long>(price(c)));
}

/* It keeps RESERVE: a counter never asks it to pay more. */
static void testReserve() {
    State s = table();
    const uint8_t c = streetOf(7), d = partner(c);
    s.owner[c] = 0;
    s.owner[d] = 1;
    s.cash[1] = 120;
    Offer sell;
    sell.partner = 1;
    sell.give = c;
    sell.money = -s.cash[1];
    for (uint8_t t = 0; t < TEMPERS; ++t) {
        const Reply r = respond(s, sell, static_cast<Temper>(t), 0, 7);
        CHECK(r.answer == Answer::Counter && -r.money <= s.cash[1] - RESERVE,
              "temper %u asked it to pay $%ld of $%ld", t, static_cast<long>(-r.money),
              static_cast<long>(s.cash[1]));
    }
}

static void testApply() {
    State s = table();
    const uint8_t a = streetOf(1), b = streetOf(3);
    s.owner[a] = 0;
    s.owner[b] = 1;
    Offer o;
    o.partner = 1;
    o.give = a;
    o.get = b;
    o.money = 40;
    const int32_t total = s.cash[0] + s.cash[1];
    const int32_t mine = s.cash[0];
    CHECK(apply(s, o), "a swap with money");
    CHECK(s.owner[a] == 1 && s.owner[b] == 0, "the streets changed hands");
    CHECK(s.cash[0] == mine - 40 && s.cash[0] + s.cash[1] == total, "the money moved and none was made");
    CHECK(!apply(s, o), "the same deal again is not valid");
}

int main() {
    testValid();
    testTempers();
    testCounters();
    testPairs();
    testReserve();
    testApply();
    if (failures == 0) {
        std::printf("micropoly_deal_test: all checks passed\n");
        return 0;
    }
    std::printf("micropoly_deal_test: %d failure(s)\n", failures);
    return 1;
}
