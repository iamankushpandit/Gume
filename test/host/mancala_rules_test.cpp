// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: mancala

// Host-side test of the Mancala rules and computer player, compiled against
// the real src/games/MancalaRules.cpp. It is pure C++ with no Arduino in it;
// this file is what proves it, since it will not compile otherwise. Run by CI
// (tools/run_host_tests.py); build it by hand with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src/games test/host/mancala_rules_test.cpp src/games/MancalaRules.cpp -o mancala_test && ./mancala_test
//
// What it checks: the start, sowing past the other store, the extra turn, a
// capture and the empty-opposite case, the end sweep; that sowing a seed at a
// time ends where play() does; then, over thousands of random and
// computer-played games, that 48 seeds are always on the board, every game
// ends, the computer only plays legal pits and stays under its node ceiling,
// and that the deeper level beats a random player.
#include "MancalaRules.h"

#include <cstdio>
#include <cstring>

using namespace Mancala;

static int failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static uint32_t rngState = 12345;
static uint32_t nextRand() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

static unsigned total(const Board& b) {
    unsigned sum = 0;
    for (uint8_t i = 0; i < SLOTS; ++i) sum += b.seeds[i];
    return sum;
}

static void testStart() {
    Board b;
    setUp(b);
    CHECK(total(b) == TOTAL_SEEDS);
    CHECK(b.seeds[STORE0] == 0 && b.seeds[STORE1] == 0);
    CHECK(b.turn == 0 && !b.over);
    CHECK(legalMask(b) == 0x3F);
    CHECK(!legal(b, 7));
    CHECK(opposite(0) == 12 && opposite(5) == 7);
}

static void testExtraTurn() {
    Board b;
    setUp(b);
    // Pit 2 has four seeds: 3, 4, 5, store. Last in own store.
    const Outcome o = play(b, 2);
    CHECK(o.extraTurn);
    CHECK(b.turn == 0);
    CHECK(b.seeds[STORE0] == 1);
    CHECK(b.seeds[2] == 0 && b.seeds[3] == 5);
}

static void testSkipsOtherStore() {
    Board b;
    setUp(b);
    for (uint8_t i = 0; i < SLOTS; ++i) b.seeds[i] = 0;
    b.seeds[5] = 8;   // 6 (store), 7..12, skip 13, then 0
    b.seeds[0] = 1;   // not empty, so the last seed captures nothing
    b.seeds[9] = 1;
    const Outcome o = play(b, 5);
    CHECK(b.seeds[STORE1] == 0);
    CHECK(b.seeds[STORE0] == 1);
    CHECK(b.seeds[0] == 2);
    CHECK(b.seeds[9] == 2 && b.seeds[12] == 1);
    CHECK(o.captureFrom == SLOTS && !o.extraTurn);
    CHECK(total(b) == 10);
}

static void testCapture() {
    Board b;
    setUp(b);
    for (uint8_t i = 0; i < SLOTS; ++i) b.seeds[i] = 0;
    b.seeds[0] = 2;   // sows 1, 2: lands in empty pit 2
    b.seeds[10] = 5;  // opposite of 2
    b.seeds[8] = 1;
    const Outcome o = play(b, 0);
    CHECK(o.captureFrom == 10);
    CHECK(o.captured == 6);
    CHECK(b.seeds[STORE0] == 6);
    CHECK(b.seeds[2] == 0 && b.seeds[10] == 0);
    CHECK(b.turn == 1);

    // Same landing with nothing opposite: no capture, the seed stays.
    Board c;
    setUp(c);
    for (uint8_t i = 0; i < SLOTS; ++i) c.seeds[i] = 0;
    c.seeds[0] = 2;
    c.seeds[8] = 1;
    const Outcome p = play(c, 0);
    CHECK(p.captureFrom == SLOTS);
    CHECK(c.seeds[2] == 1);
}

static void testEndSweep() {
    Board b;
    setUp(b);
    for (uint8_t i = 0; i < SLOTS; ++i) b.seeds[i] = 0;
    b.seeds[5] = 1;      // last seed into the store empties row 0
    b.seeds[7] = 3;
    b.seeds[12] = 2;
    b.seeds[STORE1] = 4;
    const Outcome o = play(b, 5);
    CHECK(o.ended && b.over);
    CHECK(b.seeds[STORE0] == 1);
    CHECK(b.seeds[STORE1] == 9);
    CHECK(winner(b) == 1);
    CHECK(legalMask(b) == 0);
}

static void testSowMatchesPlay() {
    for (int g = 0; g < 500; ++g) {
        Board a;
        setUp(a);
        while (!a.over) {
            const uint16_t mask = legalMask(a);
            uint8_t pit;
            do { pit = static_cast<uint8_t>(nextRand() % SLOTS); } while (!(mask & (1u << pit)));
            Board b = a;
            const Outcome oa = play(a, pit);
            Sow sow = startSow(b, pit);
            unsigned steps = 0;
            while (!stepSow(b, sow)) ++steps;
            const Outcome ob = finishSow(b, sow);
            CHECK(std::memcmp(a.seeds, b.seeds, sizeof(a.seeds)) == 0);
            CHECK(a.turn == b.turn && a.over == b.over);
            CHECK(oa.extraTurn == ob.extraTurn && oa.captured == ob.captured);
            CHECK(total(a) == TOTAL_SEEDS);
        }
    }
}

static uint8_t randomMove(const Board& b) {
    const uint16_t mask = legalMask(b);
    uint8_t pit;
    do { pit = static_cast<uint8_t>(nextRand() % SLOTS); } while (!(mask & (1u << pit)));
    return pit;
}

static void testComputer() {
    uint32_t worstNodes = 0;
    static const uint8_t DEPTHS[] = {1, 5};
    for (const uint8_t depth : DEPTHS) {
        int wins = 0, losses = 0;
        for (int g = 0; g < 400; ++g) {
            Board b;
            setUp(b);
            const uint8_t cpu = static_cast<uint8_t>(g & 1);
            int moves = 0;
            while (!b.over && moves < 400) {
                uint8_t pit;
                if (b.turn == cpu) {
                    uint32_t nodes = 0;
                    pit = chooseMove(b, depth, nextRand(), &nodes);
                    if (nodes > worstNodes) worstNodes = nodes;
                    CHECK(legal(b, pit));
                } else {
                    pit = randomMove(b);
                }
                play(b, pit);
                CHECK(total(b) == TOTAL_SEEDS);
                ++moves;
            }
            CHECK(b.over);
            const uint8_t w = winner(b);
            if (w == cpu) ++wins;
            else if (w != DRAW) ++losses;
        }
        std::printf("depth %u: %d wins, %d losses of 400 against random\n",
                    static_cast<unsigned>(depth), wins, losses);
        CHECK(wins > losses * 3);
    }
    std::printf("worst search: %u nodes\n", static_cast<unsigned>(worstNodes));
    CHECK(worstNodes <= 6000);
}

int main() {
    testStart();
    testExtraTurn();
    testSkipsOtherStore();
    testCapture();
    testEndSweep();
    testSowMatchesPlay();
    testComputer();
    if (failures == 0) {
        std::printf("mancala_rules_test: all passed\n");
        return 0;
    }
    std::printf("mancala_rules_test: %d failure(s)\n", failures);
    return 1;
}
