// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of engine/KeptGames.h: the table of games a player left, and
// which one the games' arena still holds. KeptGames.h is pure C++ with no
// Arduino in it, and this file is what proves that still holds, since it will
// not compile otherwise.
//
// It is run by CI (tools/run_host_tests.py), not by pio test (the folder name
// does not start with test_). Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/kept_games_test.cpp -o kept_games_test && ./kept_games_test
//
// What it checks: an index outside the table -- 0xFF, the index of a system
// app or a game from a card, or one just past the end -- reads nothing and
// writes nothing, and changes neither the entries nor which game the arena
// holds; a game left is kept for its player and forgotten for another player
// or another list of players; taking a game back says how long it was away
// and forgets it; building a different game in the arena forgets the one it
// replaced, and building the same one again does not; a game from a card run
// between two visits to a built-in game leaves that game kept; and building a
// game ends a kept one only when the arena holds another game that is kept
// (keepsAnother(), which a screen in front of a game asks before it builds
// the game to learn which way up it is played).
#include "engine/KeptGames.h"

#include <cstdint>
#include <cstdio>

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

namespace {

/* The runtime's Game::Keep, with No first: How{} is "nothing kept". */
enum class Keep : uint8_t { No, Ask, Quietly };

constexpr uint8_t GAMES = 53;
constexpr uint8_t NO_ENTRY = 0xFF;   // what keptIndex() gives a card game
using Table = KeptGames::Table<Keep, GAMES>;

constexpr uint8_t PROFILE = 2;
constexpr uint8_t EPOCH = 7;

void testOutsideTheTable() {
    Table t;
    t.built(4);
    t.left(4, Keep::Ask, PROFILE, EPOCH, 1000);
    const uint8_t outside[] = {GAMES, NO_ENTRY, 200};
    for (const uint8_t i : outside) {
        CHECK(t.at(i) == Keep::No, "at(%u) gave an entry", i);
        t.left(i, Keep::Quietly, PROFILE, EPOCH, 2000);
        CHECK(t.keptFor(i, PROFILE, EPOCH) == Keep::No, "keptFor(%u) kept something", i);
        CHECK(t.take(i, 3000) == 0, "take(%u) said it was away", i);
        t.built(i);
        CHECK(t.arena() == 4, "built(%u) moved the arena to %u", i, t.arena());
    }
    CHECK(t.keptFor(4, PROFILE, EPOCH) == Keep::Ask, "an index outside the table touched game 4");
    for (uint8_t i = 0; i < GAMES; ++i) {
        if (i == 4) continue;
        CHECK(t.at(i) == Keep::No, "an index outside the table wrote game %u", i);
    }
}

void testLastAndFirst() {
    Table t;
    CHECK(t.at(0) == Keep::No && t.at(GAMES - 1) == Keep::No, "a new table keeps a game");
    t.left(0, Keep::Ask, PROFILE, EPOCH, 5);
    CHECK(t.keptFor(0, PROFILE, EPOCH) == Keep::Ask, "the first game was not kept");
    t.left(GAMES - 1, Keep::Quietly, PROFILE, EPOCH, 10);
    CHECK(t.keptFor(GAMES - 1, PROFILE, EPOCH) == Keep::Quietly, "the last game was not kept");
    CHECK(t.arena() == NO_ENTRY, "a new table holds a game");
}

void testOnlyItsPlayer() {
    Table t;
    t.built(9);
    t.left(9, Keep::Ask, PROFILE, EPOCH, 100);
    CHECK(t.keptFor(9, PROFILE, EPOCH) == Keep::Ask, "the game was not kept for its player");
    CHECK(t.keptFor(9, PROFILE + 1, EPOCH) == Keep::No, "another player was offered it");
    CHECK(t.keptFor(9, PROFILE, EPOCH) == Keep::No, "it came back after another player asked");

    t.left(9, Keep::Quietly, PROFILE, EPOCH, 100);
    CHECK(t.keptFor(9, PROFILE, EPOCH + 1) == Keep::No, "kept across a removal of a player");
}

void testTake() {
    Table t;
    t.left(3, Keep::Ask, PROFILE, EPOCH, 1000);
    CHECK(t.take(3, 4500) == 3500, "away for the wrong time");
    CHECK(t.keptFor(3, PROFILE, EPOCH) == Keep::No, "still kept once taken");
    t.left(3, Keep::Ask, PROFILE, EPOCH, 0xFFFFFF00u);
    CHECK(t.take(3, 0x100u) == 0x200u, "the clock wrapping gave the wrong time away");
}

void testArenaReplaces() {
    Table t;
    t.built(1);
    t.left(1, Keep::Ask, PROFILE, EPOCH, 0);
    t.built(1);
    CHECK(t.keptFor(1, PROFILE, EPOCH) == Keep::Ask, "building the same game forgot it");
    t.built(2);
    CHECK(t.arena() == 2, "the arena does not hold the game just built");
    CHECK(t.keptFor(1, PROFILE, EPOCH) == Keep::No, "a game replaced in the arena is still kept");
    CHECK(t.take(1, 500) == 500 && t.take(2, 500) == 0, "a game never left says it was away");
}

/* The fault this table was made for: a card game opened between two games
 * was taken for the arena's game, and opening a built-in game then wrote
 * entry 255. A card game is not built in the arena, so it neither moves the
 * arena nor forgets the game left before it. */
void testCardGameBetween() {
    Table t;
    t.built(5);
    t.left(5, Keep::Ask, PROFILE, EPOCH, 50);
    t.built(NO_ENTRY);                       // the card game
    t.left(NO_ENTRY, Keep::Ask, PROFILE, EPOCH, 60);
    CHECK(t.arena() == 5, "a card game took the arena");
    CHECK(t.keptFor(5, PROFILE, EPOCH) == Keep::Ask, "a card game forgot the game left before it");
    t.built(6);                              // a different built-in game
    CHECK(t.keptFor(5, PROFILE, EPOCH) == Keep::No, "the game replaced after a card game is still kept");
    CHECK(t.arena() == 6, "the arena does not hold the game just built");
}

/* A screen in front of a game may build it to ask which way up it is played
 * only where that ends nothing kept (issue 168). */
void testKeepsAnother() {
    Table t;
    CHECK(!t.keepsAnother(3), "an empty arena keeps a game");
    t.built(3);
    CHECK(!t.keepsAnother(7), "a game in the arena that nobody left with anything is kept");
    t.left(3, Keep::Ask, PROFILE, EPOCH, 10);
    CHECK(t.keepsAnother(7), "building another game would end the kept one, and keepsAnother() says no");
    CHECK(!t.keepsAnother(3), "the kept game itself is another");
    t.left(3, Keep::Quietly, PROFILE + 1, EPOCH, 20);
    CHECK(t.keepsAnother(7), "a game kept for another player is not counted as kept");
    t.take(3, 30);
    CHECK(!t.keepsAnother(7), "a game taken up again is still counted as kept");
}

}  // namespace

int main() {
    testOutsideTheTable();
    testLastAndFirst();
    testOnlyItsPlayer();
    testTake();
    testArenaReplaces();
    testCardGameBetween();
    testKeepsAnother();
    if (failures) {
        std::printf("%d of %d checks FAILED\n", failures, checks);
        return 1;
    }
    std::printf("kept_games_test: %d checks passed\n", checks);
    return 0;
}
