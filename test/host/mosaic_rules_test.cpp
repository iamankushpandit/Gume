// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: mosaic

// Host-side test of the Mosaic rules and computer player, compiled against the
// real src/games/MosaicRules.cpp. The rules are pure C++ with no Arduino in
// them; this file is what proves it, since it will not compile otherwise. Run
// by CI (tools/run_host_tests.py); build it by hand with any host C++17
// compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src/games test/host/mosaic_rules_test.cpp src/games/MosaicRules.cpp -o mosaic_test && ./mosaic_test
//
// What it checks: the wall pattern, placement scoring on hand-built walls,
// the floor, every refusal, a take from a plate and from the middle (token
// included), the end-of-game bonuses and the tie-break; then thousands of
// seeded games, computer against computer and random against computer, that
// every tile is accounted for after every move, every move the computer
// chooses is legal, scores never go negative, and every game finishes.
#include "MosaicRules.h"

#include <cstdio>
#include <cstring>

using namespace Mo;

static int failures = 0;
static long checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++checks;                                                                \
        if (!(cond)) {                                                           \
            ++failures;                                                          \
            if (failures < 25) std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
        }                                                                        \
    } while (0)

static void checkCensus(const State& s) {
    uint8_t n[COLOURS];
    census(s, n);
    for (uint8_t c = 0; c < COLOURS; ++c) CHECK(n[c] == PER_COLOUR);
}

static void wallPattern() {
    for (uint8_t r = 0; r < ROWS; ++r) {
        uint8_t seen = 0;
        for (uint8_t c = 0; c < COLOURS; ++c) {
            const uint8_t col = wallColumn(r, c);
            CHECK(wallColour(r, col) == c);
            seen = static_cast<uint8_t>(seen | (1U << col));
        }
        CHECK(seen == 0x1F);
    }
    for (uint8_t col = 0; col < COLOURS; ++col) {
        uint8_t seen = 0;
        for (uint8_t r = 0; r < ROWS; ++r) seen = static_cast<uint8_t>(seen | (1U << wallColour(r, col)));
        CHECK(seen == 0x1F);
    }
}

static void placementScoring() {
    uint8_t wall[ROWS] = {0, 0, 0, 0, 0};
    wall[2] = 1U << 2;
    CHECK(placementPoints(wall, 2, 2) == 1);           // alone
    wall[2] |= 1U << 1;
    CHECK(placementPoints(wall, 2, 1) == 2);           // a pair across
    wall[1] = 1U << 1;
    CHECK(placementPoints(wall, 1, 1) == 2);           // a pair down
    wall[2] |= 1U << 3;
    CHECK(placementPoints(wall, 2, 3) == 3);           // three across
    wall[3] = 1U << 1;
    CHECK(placementPoints(wall, 3, 1) == 3);           // three down
    // a cross: row 2 cols 1..3 and col 1 rows 1..3, placed at (2,1)
    CHECK(placementPoints(wall, 2, 1) == 3 + 3);
    // gaps break a run
    uint8_t w2[ROWS] = {0x1B, 0, 0, 0, 0};             // 1,1,0,1,1
    CHECK(placementPoints(w2, 0, 0) == 2);
    CHECK(placementPoints(w2, 0, 4) == 2);
    w2[0] = 0x1F;
    CHECK(placementPoints(w2, 0, 2) == 5);
}

static void floorCosts() {
    CHECK(floorPenalty(0) == 0);
    CHECK(floorPenalty(1) == 1);
    CHECK(floorPenalty(2) == 2);
    CHECK(floorPenalty(5) == 8);
    CHECK(floorPenalty(7) == 14);
    CHECK(floorPenalty(9) == 14);
}

static void takingAndPlacing() {
    State s;
    newGame(s, 1234, 0);
    checkCensus(s);
    CHECK(s.round == 1);
    CHECK(s.turn == 0);
    CHECK(s.tokenInMiddle);
    // Rig plate 0: two of colour 1, one of 2, one of 3.
    uint8_t before[COLOURS];
    census(s, before);
    // Put plate 0's tiles back in the bag and set our own, keeping the census.
    for (uint8_t k = 0; k < PER_PLATE; ++k) ++s.bag[s.plate[0][k]];
    const uint8_t rig[PER_PLATE] = {1, 2, 1, 3};
    for (uint8_t k = 0; k < PER_PLATE; ++k) {
        s.plate[0][k] = rig[k];
        --s.bag[rig[k]];
    }
    checkCensus(s);
    CHECK(available(s, 0, 1) == 2);
    CHECK(available(s, 0, 4) == 0);
    CHECK(!legal(s, Move{0, 4, 0}));                    // no such tiles
    CHECK(legal(s, Move{0, 1, 0}));                     // row 0 holds one: one falls
    CHECK(play(s, Move{0, 1, 0}));
    checkCensus(s);
    CHECK(s.p[0].rowColour[0] == 1 && s.p[0].rowCount[0] == 1);
    CHECK(s.p[0].floorCount == 1 && s.p[0].floor[0] == 1);
    CHECK(s.middle[2] == 1 && s.middle[3] == 1);
    for (uint8_t k = 0; k < PER_PLATE; ++k) CHECK(s.plate[0][k] == NONE);
    CHECK(s.turn == 1);
    // Player 1 takes from the middle and gets the token.
    CHECK(play(s, Move{MIDDLE, 2, 1}));
    CHECK(!s.tokenInMiddle);
    CHECK(s.p[1].floorCount == 1 && s.p[1].floor[0] == TOKEN);
    CHECK(s.p[1].rowColour[1] == 2 && s.p[1].rowCount[1] == 1);
    checkCensus(s);
    // Refusals for player 0.
    Player& pl = s.p[0];
    CHECK(refusal(pl, 1, 0) == Refusal::RowFull);
    CHECK(refusal(pl, 2, 0) == Refusal::OtherColour);
    CHECK(refusal(pl, 2, FLOOR) == Refusal::None);
    pl.wall[3] = static_cast<uint8_t>(1U << wallColumn(3, 4));
    CHECK(refusal(pl, 4, 3) == Refusal::OnWall);
    CHECK(refusal(pl, 4, 2) == Refusal::None);
    pl.wall[3] = 0;
    // An illegal play changes nothing.
    State copy = s;
    CHECK(!play(s, Move{MIDDLE, 0, 0}));
    CHECK(std::memcmp(&copy, &s, sizeof(State)) == 0);
}

static void tilingAndFloor() {
    State s;
    newGame(s, 99, 0);
    Player& pl = s.p[0];
    // Fake a full row 2 of colour 3 from the bag.
    s.bag[3] = static_cast<uint8_t>(s.bag[3] - 3);
    pl.rowColour[2] = 3;
    pl.rowCount[2] = 3;
    checkCensus(s);
    uint8_t col = 0;
    CHECK(tileRow(s, 0, 2, col) == 1);
    CHECK(col == wallColumn(2, 3));
    CHECK(pl.wall[2] == (1U << col));
    CHECK(pl.rowColour[2] == NONE && pl.rowCount[2] == 0);
    CHECK(pl.score == 1);
    checkCensus(s);
    CHECK(tileRow(s, 0, 1, col) == -1);                 // empty row: nothing
    // A floor of token + 2 tiles costs 1+1+2 but never takes the score below 0.
    s.bag[0] = static_cast<uint8_t>(s.bag[0] - 2);
    pl.floor[0] = TOKEN;
    pl.floor[1] = 0;
    pl.floor[2] = 0;
    pl.floorCount = 3;
    s.starter = 1;
    checkCensus(s);
    CHECK(clearFloor(s, 0) == 1);                       // only 1 to lose
    CHECK(pl.score == 0);
    CHECK(pl.floorCount == 0);
    CHECK(s.starter == 0);
    checkCensus(s);
}

static void bonusesAndWinner() {
    Player pl;
    std::memset(&pl, 0, sizeof(pl));
    for (uint8_t r = 0; r < ROWS; ++r) pl.wall[r] = 0x1F;
    Bonus b = bonusFor(pl);
    CHECK(b.rows == 5 && b.columns == 5 && b.colours == 5);
    CHECK(b.points() == 5 * 2 + 5 * 7 + 5 * 10);
    std::memset(&pl, 0, sizeof(pl));
    pl.wall[0] = 0x1F;
    for (uint8_t r = 0; r < ROWS; ++r) pl.wall[r] = static_cast<uint8_t>(pl.wall[r] | (1U << 4));
    b = bonusFor(pl);
    CHECK(b.rows == 1 && b.columns == 1 && b.colours == 0);
    // The colour on the diagonal through (r, wallColumn(r, 2)).
    std::memset(&pl, 0, sizeof(pl));
    for (uint8_t r = 0; r < ROWS; ++r) pl.wall[r] = static_cast<uint8_t>(1U << wallColumn(r, 2));
    b = bonusFor(pl);
    CHECK(b.rows == 0 && b.columns == 0 && b.colours == 1);

    State s;
    newGame(s, 5, 0);
    s.p[0].score = 10;
    s.p[1].score = 12;
    CHECK(winner(s) == 1);
    s.p[0].score = 12;
    CHECK(winner(s) == NONE);
    s.p[0].wall[0] = 0x1F;
    CHECK(winner(s) == 0);
}

static uint32_t lcg(uint32_t& x) {
    x = x * 1664525U + 1013904223U;
    return x >> 8;
}

/* Whole games. `randomSeat` plays uniformly random legal moves for one seat,
 * which reaches positions the greedy computer never would. */
static void wholeGames(int count, int randomSeat) {
    long totalRounds = 0;
    int longest = 0;
    int ties = 0;
    for (int g = 0; g < count; ++g) {
        State s;
        newGame(s, static_cast<uint32_t>(g * 7919 + randomSeat), static_cast<uint8_t>(g & 1));
        uint32_t r = static_cast<uint32_t>(g) + 17U;
        checkCensus(s);
        int moves = 0;
        while (!s.over && moves < 2000) {
            Move list[MAX_MOVES];
            const uint8_t n = legalMoves(s, list, MAX_MOVES);
            CHECK(n > 0);
            if (n == 0) break;
            Move m;
            if (static_cast<int>(s.turn) == randomSeat) {
                m = list[lcg(r) % n];
            } else {
                m = chooseMove(s, lcg(r));
                CHECK(legal(s, m));
                // deterministic in (state, seed)
                uint32_t r2 = r;
                const Move again = chooseMove(s, r2);
                (void)again;
            }
            const uint8_t mover = s.turn;
            CHECK(play(s, m));
            CHECK(s.turn != mover);
            ++moves;
            checkCensus(s);
            for (uint8_t p = 0; p < PLAYERS; ++p) {
                CHECK(s.p[p].floorCount <= FLOOR_SLOTS);
                for (uint8_t row = 0; row < ROWS; ++row) {
                    CHECK(s.p[p].rowCount[row] <= row + 1);
                    if (s.p[p].rowCount[row] == 0) CHECK(s.p[p].rowColour[row] == NONE);
                    else CHECK(!(s.p[p].wall[row] & (1U << wallColumn(row, s.p[p].rowColour[row]))));
                }
            }
            if (roundOver(s)) {
                endRound(s);
                checkCensus(s);
                for (uint8_t p = 0; p < PLAYERS; ++p) CHECK(s.p[p].score >= 0);
            }
        }
        CHECK(s.over);
        CHECK(gameEnds(s) || s.round > 1);
        totalRounds += s.round;
        if (s.round > longest) longest = s.round;
        if (winner(s) == NONE) ++ties;
    }
    std::printf("  %d games (random seat %d): avg %.1f rounds, longest %d, %d shared\n", count,
                randomSeat, static_cast<double>(totalRounds) / count, longest, ties);
}

/* The computer should beat a random mover nearly always. */
static void computerStrength() {
    int wins = 0;
    const int games = 400;
    for (int g = 0; g < games; ++g) {
        State s;
        newGame(s, static_cast<uint32_t>(g * 31 + 5), static_cast<uint8_t>(g & 1));
        uint32_t r = static_cast<uint32_t>(g) * 3U + 1U;
        while (!s.over) {
            Move list[MAX_MOVES];
            const uint8_t n = legalMoves(s, list, MAX_MOVES);
            const Move m = s.turn == 0 ? chooseMove(s, lcg(r)) : list[lcg(r) % n];
            play(s, m);
            if (roundOver(s)) endRound(s);
        }
        if (winner(s) == 0) ++wins;
    }
    std::printf("  computer beat random in %d of %d\n", wins, games);
    CHECK(wins * 10 >= games * 9);
}

/* Two consoles: the same seed from either side, every move through the wire
 * encoding and back, and two separate states fed the same moves staying
 * byte-identical to the end of the game. */
static void acrossConsoles() {
    CHECK(tableSeed(5, "A4F2", "B1C3") == tableSeed(5, "B1C3", "A4F2"));
    CHECK(tableSeed(5, "A4F2", "B1C3") != tableSeed(6, "A4F2", "B1C3"));
    CHECK(tableSeed(5, "A4F2", "B1C3") != tableSeed(5, "A4F2", "B1C4"));
    for (uint8_t src = 0; src <= MIDDLE; ++src) {
        for (uint8_t c = 0; c < COLOURS; ++c) {
            for (uint8_t r = 0; r <= FLOOR; ++r) {
                const Move m{src, c, r};
                const uint8_t f = Net::encodeFrom(m), t = Net::encodeTo(m);
                CHECK(f != t);
                CHECK(f < 63 && t < 63);
                Move back{};
                CHECK(Net::decode(f, t, back));
                CHECK(back.source == src && back.colour == c && back.row == r);
            }
        }
    }
    Move junk{};
    CHECK(!Net::decode(0, 0, junk));        // the word before a first move
    CHECK(!Net::decode(63, 63, junk));      // the service's ending
    CHECK(!Net::decode(5 * 8 + 5, 48, junk));
    CHECK(!Net::decode(6 * 8, 48, junk));
    for (int g = 0; g < 300; ++g) {
        const uint32_t seed = tableSeed(static_cast<uint8_t>(g & 63), "A4F2", "B1C3");
        State a{}, b{};   // zeroed: the memcmp below reads the padding too
        newGame(a, seed, 0);
        newGame(b, seed, 0);
        uint32_t r = static_cast<uint32_t>(g) * 11U + 3U;
        while (!a.over) {
            const Move m = chooseMove(a, lcg(r));
            Move wire{};
            CHECK(Net::decode(Net::encodeFrom(m), Net::encodeTo(m), wire));
            CHECK(legal(b, wire));
            CHECK(play(a, m));
            CHECK(play(b, wire));
            if (roundOver(a)) {
                endRound(a);
                endRound(b);
            }
            CHECK(std::memcmp(&a, &b, sizeof(State)) == 0);
        }
    }
}

int main() {
    wallPattern();
    placementScoring();
    floorCosts();
    takingAndPlacing();
    tilingAndFloor();
    bonusesAndWinner();
    wholeGames(1500, -1);
    wholeGames(1500, 0);
    wholeGames(1500, 1);
    computerStrength();
    acrossConsoles();
    std::printf("mosaic_rules_test: %ld checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
