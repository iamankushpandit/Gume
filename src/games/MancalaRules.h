// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Mancala, in its Kalah form: two rows of six pits, four seeds in each, a
 * store at either end. Pure C++ with no Arduino in it, so the host test in
 * test/host/mancala_rules_test.cpp compiles the very same rules the console
 * plays by.
 *
 * The board is fourteen slots, counter-clockwise from the bottom player's
 * left-hand pit:
 *
 *        12 11 10  9  8  7          top row: player 1's pits
 *    13                    6        13 is player 1's store, 6 player 0's
 *         0  1  2  3  4  5          bottom row: player 0's pits
 *
 * so sowing is always "the next slot up", skipping the other player's store,
 * and the pit opposite slot p is 12 - p.
 *
 * The rules, as the screen teaches them:
 *   - Pick up every seed in one of your own pits and drop one in each slot
 *     after it, your own store included, the other player's store skipped.
 *   - Last seed in your own store: go again.
 *   - Last seed in an empty pit on your side, with seeds opposite: both the
 *     last seed and the seeds opposite go to your store.
 *   - When either row is empty the game is over, and each player keeps the
 *     seeds still on their own side.
 *
 * A move is sown one seed at a time (startSow / stepSow / finishSow) because
 * the screen shows it that way -- the counting is the point -- and play()
 * does the same thing whole, for the computer's search and the test. */

#include <cstdint>

namespace Mancala {

constexpr uint8_t PITS = 6;
constexpr uint8_t START_SEEDS = 4;
constexpr uint8_t SLOTS = 2 * PITS + 2;
constexpr uint8_t STORE0 = PITS;              // 6
constexpr uint8_t STORE1 = 2 * PITS + 1;      // 13
constexpr uint8_t TOTAL_SEEDS = 2 * PITS * START_SEEDS;

constexpr uint8_t DRAW = 2;                   // winner() when the stores are level

struct Board {
    uint8_t seeds[SLOTS];
    uint8_t turn;     // 0 = bottom row, 1 = top row
    bool over;
};

/* A move under way: `left` seeds still in hand, the last one dropped in `at`. */
struct Sow {
    uint8_t player;
    uint8_t from;
    uint8_t at;
    uint8_t left;
};

struct Outcome {
    bool extraTurn;       // the last seed landed in the mover's own store
    uint8_t captureFrom;  // the pit emptied by a capture, or SLOTS for none
    uint8_t captured;     // seeds moved to the store by it, the last seed included
    bool ended;
};

constexpr uint8_t storeOf(uint8_t player) {
    return player == 0 ? STORE0 : STORE1;
}

constexpr uint8_t opposite(uint8_t pit) {
    return static_cast<uint8_t>(2 * PITS - pit);
}

/* Is this slot one of `player`'s six pits (not a store)? */
constexpr bool ownsPit(uint8_t player, uint8_t slot) {
    return player == 0 ? slot < STORE0 : (slot > STORE0 && slot < STORE1);
}

void setUp(Board& board);

bool legal(const Board& board, uint8_t pit);
/* Bit p set when pit p may be played now. 0 once the game is over. */
uint16_t legalMask(const Board& board);

/* Lifts the pit's seeds. The pit must be legal. */
Sow startSow(Board& board, uint8_t pit);
/* Drops one seed in the next slot; true once the hand is empty. */
bool stepSow(Board& board, Sow& sow);
/* The rest of the move once the hand is empty: capture, the turn, the end. */
Outcome finishSow(Board& board, const Sow& sow);

/* A whole move at once. The pit must be legal. */
Outcome play(Board& board, uint8_t pit);

/* 0 or 1, or DRAW. Meaningful once the game is over; before that it says
 * who is ahead in the stores. */
uint8_t winner(const Board& board);

uint8_t seedsOnSide(const Board& board, uint8_t player);

/* The computer's choice for the player to move. depth 1 looks only at its own
 * move; every level looks a few moves ahead. `rng` breaks ties, so two equal
 * moves are not always resolved the same way. `nodes`, if given, counts the
 * positions searched -- the test uses it to bound the cost of one call. */
uint8_t chooseMove(const Board& board, uint8_t depth, uint32_t rng,
                   uint32_t* nodes = nullptr);

}  // namespace Mancala
