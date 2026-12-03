// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* Mosaic, as rules and nothing else.
 *
 * Pure C++ -- no Arduino, no drawing, no clock -- so that the rules can be
 * tested off the device (test/host/mosaic_rules_test.cpp), which is also what
 * proves this file stays pure: the test will not build if an Arduino header
 * leaks in. Every random choice is a function of State::rng, so a game is
 * reproducible from its seed.
 *
 * ------------------------------------------------------------------------
 * The game, as played here
 * ------------------------------------------------------------------------
 * A tile-drafting game for two. There are 100 tiles, 20 in each of five
 * colours, in a bag.
 *
 *   - A round starts by dealing four tiles from the bag onto each of five
 *     plates. When the bag runs dry, the tiles discarded so far go back into
 *     it; if both are empty, the plates are dealt short.
 *   - On a turn a player takes EVERY tile of ONE colour, either from one plate
 *     -- whose other tiles slide into the middle -- or from the middle. The
 *     first player to take from the middle in a round also takes the start
 *     token, which goes on their floor and makes them start the next round.
 *   - The tiles go into one of five rows, which hold 1 to 5 tiles. A row holds
 *     one colour at a time, and cannot take a colour already on the matching
 *     row of that player's wall. What does not fit falls to the floor; a
 *     player may also put the whole take on the floor.
 *   - The round ends when the plates and the middle are empty. Each full row
 *     then moves ONE tile to its colour's place on the wall (the rest are
 *     discarded) and scores: 1 for a tile with no neighbours, else the length
 *     of the horizontal run through it plus the vertical run through it
 *     (counting each run only if it is longer than one). The floor then costs
 *     1, 1, 2, 2, 2, 3, 3 for its first seven places; more are lost free.
 *     A score never goes below zero.
 *   - The game ends after the round in which somebody completes a horizontal
 *     row of their wall. Then each full wall row is worth 2, each full column
 *     7 and each colour placed five times 10. Highest score wins; a tie goes
 *     to more full rows, and is otherwise shared.
 *
 * The wall's pattern is fixed: colour c sits in row r at column (c + r) % 5,
 * so every row and every column holds each colour once.
 */
namespace Mo {

constexpr uint8_t COLOURS = 5;
constexpr uint8_t PER_COLOUR = 20;
constexpr uint8_t TOTAL_TILES = COLOURS * PER_COLOUR;
constexpr uint8_t ROWS = 5;
constexpr uint8_t FLOOR_SLOTS = 7;
constexpr uint8_t PLAYERS = 2;
constexpr uint8_t PLATES = 5;
constexpr uint8_t PER_PLATE = 4;

constexpr uint8_t NONE = 0xFF;
/* A floor slot holding the start token rather than a tile. */
constexpr uint8_t TOKEN = 0xFE;
/* Move::source for the middle; 0..PLATES-1 are the plates. */
constexpr uint8_t MIDDLE = PLATES;
/* Move::row for the floor; 0..ROWS-1 are the rows. */
constexpr uint8_t FLOOR = ROWS;

constexpr int16_t BONUS_ROW = 2;
constexpr int16_t BONUS_COLUMN = 7;
constexpr int16_t BONUS_COLOUR = 10;

struct Player {
    uint8_t rowColour[ROWS];     // NONE when the row is empty
    uint8_t rowCount[ROWS];
    uint8_t wall[ROWS];          // bit c set: column c of that wall row is filled
    uint8_t floor[FLOOR_SLOTS];  // a colour, TOKEN, or NONE
    uint8_t floorCount;
    int16_t score;
};

struct State {
    uint8_t bag[COLOURS];
    uint8_t box[COLOURS];              // discarded, back into the bag when it runs dry
    uint8_t plate[PLATES][PER_PLATE];  // a colour or NONE
    uint8_t middle[COLOURS];
    bool tokenInMiddle;
    Player p[PLAYERS];
    uint8_t turn;
    uint8_t starter;                   // who starts the next round
    uint8_t round;                     // 1-based
    bool over;
    uint32_t rng;
};

struct Move {
    uint8_t source;   // a plate, or MIDDLE
    uint8_t colour;
    uint8_t row;      // a row, or FLOOR
};

/* The most legal moves a turn can have: four colours on each of five plates
 * and five in the middle, each to any of five rows or the floor. */
constexpr uint8_t MAX_MOVES = (PLATES * PER_PLATE + COLOURS) * (ROWS + 1);

/* What placing on a row would be refused for. */
enum class Refusal : uint8_t { None, NoTiles, RowFull, OtherColour, OnWall };

/** The wall column colour `c` takes in row `r`. */
constexpr uint8_t wallColumn(uint8_t r, uint8_t c) {
    return static_cast<uint8_t>((c + r) % COLOURS);
}
/** The colour that belongs in wall cell (r, col). */
constexpr uint8_t wallColour(uint8_t r, uint8_t col) {
    return static_cast<uint8_t>((col + COLOURS - r) % COLOURS);
}
/** What floor slot `i` costs. */
int16_t floorCost(uint8_t i);
/** What a floor of `count` tiles costs in all. */
int16_t floorPenalty(uint8_t count);

/** A new game. `starter` is who moves first in round one. */
void newGame(State& s, uint32_t seed, uint8_t starter = 0);
/** Deal the plates and put the token in the middle. False when the bag and
 *  the box were both empty, so nothing could be dealt. */
bool startRound(State& s);

/** How many tiles of `colour` taking from `source` would get. */
uint8_t available(const State& s, uint8_t source, uint8_t colour);
/** Why `player` cannot put `colour` on `row`, or Refusal::None. The floor
 *  always takes tiles. */
Refusal refusal(const Player& pl, uint8_t colour, uint8_t row);
bool legal(const State& s, const Move& m);
/** Every legal move for the player whose turn it is. Returns the count. */
uint8_t legalMoves(const State& s, Move* out, uint8_t cap);
/** Plays `m` for the player whose turn it is and passes the turn. Refuses an
 *  illegal move and changes nothing. */
bool play(State& s, const Move& m);
/** The plates and the middle are empty. */
bool roundOver(const State& s);

/** Points for a tile just placed at (r, col) on `wall`. */
int16_t placementPoints(const uint8_t wall[ROWS], uint8_t r, uint8_t col);
/** If `player`'s row `r` is full, move one tile to the wall, discard the rest,
 *  score it and return the points; `col` is where it went. -1 when the row is
 *  not full. */
int16_t tileRow(State& s, uint8_t player, uint8_t r, uint8_t& col);
/** Empty `player`'s floor, charge it, and give them the next round if the
 *  token was there. Returns the points lost (positive). */
int16_t clearFloor(State& s, uint8_t player);
/** Somebody has a complete wall row. */
bool gameEnds(const State& s);

struct Bonus {
    uint8_t rows;
    uint8_t columns;
    uint8_t colours;
    int16_t points() const {
        return static_cast<int16_t>(rows * BONUS_ROW + columns * BONUS_COLUMN +
                                    colours * BONUS_COLOUR);
    }
};
Bonus bonusFor(const Player& pl);
/** Adds every player's bonus and sets `over`. */
void finishGame(State& s);
/** The winner, or NONE for a shared game. Ties go to more full rows. */
uint8_t winner(const State& s);

/** The whole end of a round at once: every row tiled, every floor cleared,
 *  then either the game finished or the next round dealt. The screen does the
 *  same steps one at a time so they can be watched. */
void endRound(State& s);

/** Count of tiles of each colour anywhere: bag, box, plates, middle, rows,
 *  walls and floors. Always PER_COLOUR each; the test checks it. */
void census(const State& s, uint8_t out[COLOURS]);

/** The computer's move for the player whose turn it is. Deterministic in
 *  (state, seed). It plays greedily with a little noise: rows it can finish,
 *  tiles that join up on the wall, and a strong dislike of the floor. */
Move chooseMove(const State& s, uint32_t seed);

/* ------------------------------------------------------------------------
 * Across two consoles
 * ------------------------------------------------------------------------
 * Nothing about the tiles goes on the air. Both consoles start the game from
 * tableSeed(session, both tags) -- the same number whichever console asked --
 * so they deal the same plates every round, and the only thing either sends
 * is a move: a source, a colour and a row, in the nearby turn's two six-bit
 * fields.
 *
 *   from = source * 8 + colour      0..44
 *   to   = TO_BASE + row            48..53
 *
 * `to` is always above any `from`, so a move can never be from == to, which
 * is the service's reserved ending, and never the 0/0 a console says before
 * its first move. A move received is played only if legal() says so in the
 * receiver's own position. */
uint32_t tableSeed(uint8_t session, const char* idA, const char* idB);

namespace Net {
constexpr uint8_t TO_BASE = 48;
constexpr uint8_t encodeFrom(const Move& m) { return static_cast<uint8_t>(m.source * 8 + m.colour); }
constexpr uint8_t encodeTo(const Move& m) { return static_cast<uint8_t>(TO_BASE + m.row); }
static_assert(MIDDLE * 8 + (COLOURS - 1) < TO_BASE, "a move's from could equal its to");
static_assert(TO_BASE + FLOOR < 63, "a move's to must fit six bits and miss the reserved 63");
/** False for anything that is not a move's shape; legality is still legal()'s. */
bool decode(uint8_t from, uint8_t to, Move& out);
}   // namespace Net

}   // namespace Mo
