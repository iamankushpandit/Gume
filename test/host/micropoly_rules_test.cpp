// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: micropoly

// Host-side test of the MicroPoly rules engine, compiled against the real
// src/games/MicroPolyRules.cpp -- which therefore has to stay pure C++ with
// no Arduino in it, or this will not build.
//
// Run by CI (tools/run_host_tests.py). Build and run it with any host C++17
// compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src/games test/host/micropoly_rules_test.cpp src/games/MicroPolyRules.cpp -o micropoly_rules_test && ./micropoly_rules_test
//
// What it checks: the board (sixteen streets in eight pairs, the corners
// where they belong), each rule on a hand-built position (rent and the full
// colour, building evenly, Jail and its fine, the bank selling to cover a
// debt, going out), then 4,000 seeded games of two to four computers with
// invariants after every choice -- no negative money, nothing owned by a
// player who is out, houses only on a full colour and never two ahead,
// every illegal choice refused with the state untouched, the computer never
// choosing an illegal one, a Short game always finishing -- and that a copy
// fed the same choices through the air's encoding stays identical.
#include "MicroPolyRules.h"

#include <cstdio>
#include <cstring>

using namespace Mp;

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                  \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);              \
            std::printf(__VA_ARGS__);                                     \
            std::printf("\n");                                            \
        }                                                                 \
    } while (0)

static bool same(const State& a, const State& b) { return std::memcmp(&a, &b, sizeof(State)) == 0; }

static void testBoard() {
    uint8_t perGroup[GROUPS] = {};
    uint8_t streets = 0, lucky = 0, toll = 0;
    for (uint8_t q = 0; q < SQUARES; ++q) {
        const Square& sq = square(q);
        if (sq.kind == Kind::Street) {
            ++streets;
            CHECK(sq.group < GROUPS, "square %u group %u", q, sq.group);
            ++perGroup[sq.group];
            CHECK(sq.price >= 60 && sq.price <= 220, "square %u price %u", q, sq.price);
            CHECK(square(partner(q)).group == sq.group && partner(q) != q, "partner of %u", q);
        }
        if (sq.kind == Kind::Lucky) ++lucky;
        if (sq.kind == Kind::Toll) ++toll;
        CHECK(std::strlen(sq.shortName) <= 10, "short name %s", sq.shortName);
    }
    CHECK(streets == 16 && lucky == 2 && toll == 2, "streets %u lucky %u toll %u", streets, lucky, toll);
    for (uint8_t g = 0; g < GROUPS; ++g) CHECK(perGroup[g] == 2, "group %u has %u", g, perGroup[g]);
    CHECK(square(START).kind == Kind::Start && square(JAIL).kind == Kind::Jail &&
              square(REST).kind == Kind::Rest && square(GO_TO_JAIL).kind == Kind::GoToJail,
          "corners");
    /* The Lucky deck: every card once per sixteen draws. */
    for (uint32_t seed = 1; seed < 50; ++seed) {
        for (uint8_t pass = 0; pass < 3; ++pass) {
            uint16_t seen = 0;
            for (uint8_t i = 0; i < LUCKY_CARDS; ++i) seen |= 1U << luckyCard(seed, pass * LUCKY_CARDS + i);
            CHECK(seen == 0xFFFF, "seed %u pass %u deck %04x", seed, pass, seen);
        }
    }
    /* The dice are fair enough and both stay in 1..6. */
    uint32_t count[7] = {};
    for (uint16_t k = 0; k < 6000; ++k) {
        uint8_t d[2];
        dice(1234, k, d);
        CHECK(d[0] >= 1 && d[0] <= 6 && d[1] >= 1 && d[1] <= 6, "die %u %u", d[0], d[1]);
        ++count[d[0]];
        ++count[d[1]];
    }
    for (uint8_t f = 1; f <= 6; ++f) CHECK(count[f] > 1700 && count[f] < 2300, "face %u %u", f, count[f]);
}

static void testRules() {
    State s;
    reset(s, 2, 0, 0);
    /* Rent: base, the full colour, houses. */
    s.owner[1] = 1;
    CHECK(rent(s, 1) == 6, "base rent %d", rent(s, 1));
    s.owner[2] = 1;
    CHECK(rent(s, 1) == 12, "full colour %d", rent(s, 1));
    s.level[1] = 1;
    CHECK(rent(s, 1) == 6 * RENT_TIMES[1] && RENT_TIMES[1] == 4, "one house %d", rent(s, 1));
    s.level[1] = 0;

    /* Building is the owner's, on a full colour, evenly. */
    s.turn = 1;
    CHECK(canBuild(s, 1) && canBuild(s, 2), "can build");
    Event ev;
    CHECK(apply(s, 7, Act::Build, 1, ev) && s.level[1] == 1, "build");
    CHECK(!canBuild(s, 1), "two ahead refused");
    CHECK(canBuild(s, 2), "the other street may catch up");
    s.turn = 0;
    CHECK(!canBuild(s, 2), "not the owner's turn");

    /* Jail: the fine before a roll; a third miss pays it. */
    reset(s, 2, 0, 0);
    s.pos[0] = JAIL;
    s.jail[0] = 1;
    CHECK(legal(s, Act::PayFine), "fine legal in Jail");
    State before = s;
    CHECK(apply(s, 3, Act::PayFine, NO_SQUARE, ev) && s.jail[0] == 0 && s.cash[0] == START_CASH - FINE &&
              s.pot == FINE,
          "fine paid into the pot");
    s = before;
    s.jail[0] = 3;   // two misses already
    /* Find a seed whose first roll is not doubles. */
    uint32_t seed = 1;
    for (;; ++seed) {
        uint8_t d[2];
        dice(seed, 0, d);
        if (d[0] != d[1]) break;
    }
    CHECK(apply(s, seed, Act::Roll, NO_SQUARE, ev) && s.jail[0] == 0 && ev.freed, "third miss walks out");
    CHECK(s.cash[0] <= START_CASH - FINE + PASS_START, "and paid the fine");

    /* The bank sells, then the player goes out. */
    reset(s, 3, 0, 0);
    s.owner[22] = 1;
    s.owner[23] = 1;
    s.level[22] = s.level[23] = 4;
    s.cash[0] = 30;
    s.owner[1] = 0;
    s.pos[0] = 20;
    for (seed = 1;; ++seed) {
        uint8_t d[2];
        dice(seed, 0, d);
        if (d[0] + d[1] == 3 && d[0] != d[1]) break;
    }
    const int32_t ownerBefore = s.cash[1];
    CHECK(apply(s, seed, Act::Roll, NO_SQUARE, ev), "roll onto a tower");
    CHECK(s.pos[0] == 23 || ev.passedStart, "landed");
    CHECK(!isAlive(s, 0) && ev.outPlayer == 0, "out");
    CHECK(s.owner[1] == NOBODY && s.cash[0] == 0, "nothing left");
    CHECK(s.cash[1] > ownerBefore, "the owner was paid what there was");
    CHECK(s.turn == 1 && s.phase == Phase::Roll, "the turn moved on");

    /* Last one standing wins. */
    reset(s, 2, 0, 0);
    s.owner[22] = 1;
    s.owner[23] = 1;
    s.level[23] = 4;
    s.level[22] = 4;
    s.cash[0] = 10;
    s.pos[0] = 20;
    CHECK(apply(s, seed, Act::Roll, NO_SQUARE, ev) && s.phase == Phase::Over && s.winner == 1, "winner");
}

/* Every set of names: sixteen distinct streets, each name short enough for
 * the panel, the cards that name a street naming it, and the rules (prices,
 * colours) untouched by a change of names. */
static void testNames() {
    for (uint8_t n = 0; n < NAME_SETS; ++n) {
        useNames(static_cast<Names>(n));
        CHECK(currentNames() == static_cast<Names>(n), "set %u not in use", n);
        const char* seen[SQUARES] = {};
        uint8_t streets = 0;
        for (uint8_t q = 0; q < SQUARES; ++q) {
            const Square& sq = square(q);
            if (sq.kind != Kind::Street) continue;
            CHECK(sq.name != nullptr && sq.name[0] != 0, "set %u square %u has no name", n, q);
            CHECK(std::strlen(sq.shortName) <= 10, "set %u: %s is too long for the panel", n, sq.shortName);
            CHECK(std::strlen(sq.name) <= 16, "set %u: %s is too long for the card", n, sq.name);
            for (uint8_t k = 0; k < streets; ++k) {
                CHECK(std::strcmp(seen[k], sq.name) != 0, "set %u names %s twice", n, sq.name);
            }
            seen[streets++] = sq.name;
        }
        CHECK(streets == 16, "set %u has %u streets", n, streets);
        CHECK(std::strstr(luckyText(11), square(23).name) != nullptr, "the bike-trip card names the last street");
        CHECK(std::strstr(luckyText(15), square(4).name) != nullptr, "the kite card names its street");
        CHECK(std::strchr(luckyText(11), '%') == nullptr, "a card left a format");
    }
    useNames(Names::Classic);
    CHECK(namesForOffset(-300) == Names::UsEast && namesForOffset(-360) == Names::UsCentral &&
              namesForOffset(-480) == Names::UsWest && namesForOffset(-420) == Names::UsWest &&
              namesForOffset(330) == Names::India && namesForOffset(0) == Names::Classic &&
              namesForOffset(60) == Names::Classic,
          "names for a time zone");
    CHECK(std::strcmp(square(1).name, "Pebble Path") == 0, "Vepoly's own names back");
}

/* Short of a street's price but with streets to borrow on: the buy is
 * offered, the loan is allowed while it is, and the street can be bought on
 * the same turn. */
static void testBorrowToBuy() {
    State s;
    reset(s, 2, 0, 0);
    s.turn = 0;
    s.owner[1] = 0;   // Pebble Path, $60 -- the bank lends $30
    s.owner[5] = 0;   // Cloud Court, $90 -- the bank lends $45
    s.cash[0] = 50;
    s.pos[0] = 4;     // Kite Hill; a roll of 4 lands on Cupcake Row ($110)
    s.phase = Phase::Roll;
    uint32_t seed = 1;
    for (; seed < 200000; ++seed) {
        uint8_t d[2];
        dice(seed, 0, d);
        if (d[0] != d[1] && d[0] + d[1] == 4) break;
    }
    Event ev;
    CHECK(apply(s, seed, Act::Roll, NO_SQUARE, ev) && s.pos[0] == 8, "onto Cupcake Row");
    CHECK(s.phase == Phase::Buy, "offered with $%ld and $75 of loans for $110", static_cast<long>(s.cash[0]));
    CHECK(!legal(s, Act::Buy), "not yet affordable");
    CHECK(canMortgage(s, 5) && apply(s, seed, Act::Mortgage, 5, ev), "borrowing while the buy is open");
    CHECK(s.phase == Phase::Buy, "still offered");
    CHECK(apply(s, seed, Act::Mortgage, 1, ev), "and on the other street");
    CHECK(legal(s, Act::Buy) && apply(s, seed, Act::Buy, NO_SQUARE, ev) && s.owner[8] == 0,
          "bought on the same turn");

    /* With nothing to borrow on and too little money, no buy is offered. */
    State t;
    reset(t, 2, 0, 0);
    t.turn = 0;
    t.cash[0] = 50;
    t.pos[0] = 4;
    t.phase = Phase::Roll;
    CHECK(apply(t, seed, Act::Roll, NO_SQUARE, ev) && t.phase == Phase::After, "no buy without the means");
}

/* The bank's loans: half the price out, that and ten percent back. */
static void testMortgages() {
    State s;
    reset(s, 2, 0, 0);
    s.owner[1] = 0;
    s.owner[2] = 0;
    s.turn = 0;
    const int32_t price = square(1).price;
    CHECK(mortgageValue(1) == price / 2, "the loan is half the price");
    CHECK(liftCost(1) == price / 2 + (price / 2 * MORTGAGE_INTEREST + 99) / 100, "lifting costs ten percent more");
    CHECK(canMortgage(s, 1) && !canUnmortgage(s, 1), "a bare street of one's own");
    Event ev;
    const int32_t cash = s.cash[0];
    CHECK(apply(s, 3, Act::Mortgage, 1, ev) && isMortgaged(s, 1) && ev.mortgaged, "mortgaged");
    CHECK(s.cash[0] == cash + price / 2 && ev.got == price / 2, "the loan paid out");
    CHECK(rent(s, 1) == 0, "no rent on a mortgaged street");
    CHECK(rent(s, 2) == square(2).price / 10 * 2, "the colour's other street still doubles");
    CHECK(!canBuild(s, 2), "no building on a colour with a mortgage");
    CHECK(!canMortgage(s, 1), "not twice");
    CHECK(worth(s, 0) == s.cash[0] + price - price / 2 + square(2).price, "worth counts what is owed");
    CHECK(apply(s, 3, Act::Unmortgage, 1, ev) && !isMortgaged(s, 1) && ev.unmortgaged, "lifted");
    CHECK(s.cash[0] == cash + price / 2 - liftCost(1), "for the loan and its interest");
    CHECK(canBuild(s, 2), "building again once it is lifted");
    s.level[2] = 1;
    CHECK(!canMortgage(s, 1) && !canMortgage(s, 2), "no loan on a colour with a house");
    s.level[2] = 0;
    s.turn = 1;
    CHECK(!canMortgage(s, 1), "not on somebody else's turn");
    s.turn = 0;
    s.phase = Phase::Buy;
    CHECK(canMortgage(s, 1), "while a buy is open too: borrowing to buy");
    s.phase = Phase::Roll;
    s.cash[0] = 0;
    s.mortgaged |= 1UL << 1;
    CHECK(!canUnmortgage(s, 1), "not without the money");

    /* Owing: houses go, then the bank lends on streets -- they stay the
     * player's, cheapest mortgaged first. */
    reset(s, 2, 0, 0);
    s.owner[1] = 0;
    s.owner[22] = 1;
    s.owner[23] = 1;
    s.level[22] = s.level[23] = 1;
    /* Short of the rent by less than the loan on street 1. */
    s.cash[0] = rent(s, 23) - mortgageValue(1) / 2;
    s.pos[0] = 20;
    uint32_t seed = 1;
    for (;; ++seed) {
        uint8_t d[2];
        dice(seed, 0, d);
        if (d[0] + d[1] == 3 && d[0] != d[1]) break;
    }
    CHECK(apply(s, seed, Act::Roll, NO_SQUARE, ev) && s.pos[0] == 23, "onto a house");
    CHECK(isAlive(s, 0) && s.owner[1] == 0 && isMortgaged(s, 1) && ev.sold, "the bank lent on the street");
}

static void testGames() {
    int finished = 0, unlimitedDone = 0, unlimited = 0, outs = 0;
    for (uint32_t g = 0; g < 4000; ++g) {
        const uint32_t seed = mix(g * 2654435761U + 17);
        const uint8_t players = static_cast<uint8_t>(2 + g % 3);
        const bool shortGame = g % 4 != 0;
        State s, twin;
        reset(s, players, static_cast<uint8_t>(seed % players), shortGame ? SHORT_ROUNDS : 0);
        twin = s;
        unlimited += shortGame ? 0 : 1;
        int choices = 0;
        while (s.phase != Phase::Over && choices < 6000) {
            uint8_t sq = NO_SQUARE;
            const Act act = botChoose(s, seed, sq);
            CHECK(legal(s, act, sq), "game %u choice %d: bot chose illegal %u", g, choices,
                  static_cast<unsigned>(act));
            /* Every other choice is refused untouched, or legal. */
            for (uint8_t a = 1; a <= 8; ++a) {
                const bool onSquare = a == 5 || a == 7 || a == 8;
                for (uint8_t q = 0; q < (onSquare ? SQUARES : 1); ++q) {
                    const uint8_t arg = onSquare ? q : NO_SQUARE;
                    if (legal(s, static_cast<Act>(a), arg)) continue;
                    State copy = s;
                    Event ev;
                    CHECK(!apply(copy, seed, static_cast<Act>(a), arg, ev) && same(copy, s),
                          "illegal %u applied", a);
                }
            }
            Event ev;
            if (!apply(s, seed, act, sq, ev)) break;
            if (ev.outPlayer != NOBODY) {
                const uint8_t o = ev.outPlayer;
                CHECK(ev.outOwed > 0 && ev.outShort > 0 && ev.outShort <= ev.outOwed,
                      "game %u: an out with no reason", g);
                CHECK(s.outRound[o] != 0, "game %u: no round recorded for an out", g);
                /* What it had is kept for the out card and the standings:
                 * never negative, the same in the event as in the state,
                 * and what the bank raised came out of that property. */
                CHECK(ev.outCash >= 0 && ev.outProperty >= 0 && ev.outCash == s.outCash[o] &&
                          ev.outProperty == s.outProperty[o],
                      "game %u: what an out player had was not kept", g);
                CHECK(ev.raisedFor != o || ev.raised <= ev.outProperty,
                      "game %u: the bank raised more than the property was worth", g);
                ++outs;
            }
            /* The twin hears the same choice through the air's encoding --
             * except a mortgage, which is one console's alone and never on
             * the air: decode() must refuse it. */
            uint8_t from = 0, to = 0, sq2 = NO_SQUARE;
            Act act2 = Act::None;
            Net::encode(act, sq, from, to);
            CHECK(!(from == 63 && to == 63), "reserved word");
            Event ev2;
            if (act == Act::Mortgage || act == Act::Unmortgage) {
                CHECK(!Net::decode(from, to, act2, sq2), "a mortgage decoded off the air");
                CHECK(apply(twin, seed, act, sq, ev2) && same(twin, s), "game %u twin differs", g);
            } else {
                CHECK(Net::decode(from, to, act2, sq2), "decode");
                CHECK(apply(twin, seed, act2, sq2, ev2) && same(twin, s), "game %u twin differs", g);
            }
            ++choices;
            for (uint8_t p = 0; p < s.players; ++p) {
                CHECK(s.cash[p] >= 0, "game %u negative cash", g);
            }
            CHECK(s.pot >= 0, "pot");
            for (uint8_t q = 0; q < SQUARES; ++q) {
                if (s.owner[q] == NOBODY) {
                    CHECK(s.level[q] == 0 && !isMortgaged(s, q), "houses or a loan on the bank's street");
                    continue;
                }
                CHECK(isAlive(s, s.owner[q]), "owned by a player who is out");
                if (isMortgaged(s, q)) {
                    CHECK(s.level[q] == 0 && s.level[partner(q)] == 0, "houses beside a mortgage");
                }
                if (s.level[q] > 0) {
                    CHECK(ownsGroup(s, s.owner[q], square(q).group), "houses without the colour");
                    const int d = s.level[q] - s.level[partner(q)];
                    CHECK(d <= 1 && d >= -1, "uneven %d", d);
                }
            }
            CHECK(s.phase == Phase::Over || isAlive(s, s.turn), "turn with a player who is out");
        }
        if (s.phase == Phase::Over) {
            ++finished;
            if (!shortGame) ++unlimitedDone;
            CHECK(s.winner != NOBODY && isAlive(s, s.winner), "game %u winner", g);
        } else {
            CHECK(!shortGame, "short game %u did not finish in %d choices", g, choices);
        }
    }
    std::printf("games: %d of 4000 finished; %d of %d with no round limit; %d players out\n", finished,
                unlimitedDone, unlimited, outs);
    CHECK(unlimitedDone * 2 > unlimited, "most games with no limit should still end");
}

int main() {
    testBoard();
    testRules();
    testMortgages();
    testNames();
    testBorrowToBuy();
    testGames();
    std::printf("micropoly rules: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
