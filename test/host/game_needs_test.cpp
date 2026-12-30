// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of what each game needs (src/engine/GameNeeds.cpp): which
// games each kind of console does not play, written out, so that a change
// to a game's needs or to a console's profile that moves a game in or out
// fails here until the list is changed on purpose. And that what a game is
// only better with never dims it.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/game_needs_test.cpp src/engine/GameNeeds.cpp -o /tmp/game_needs && /tmp/game_needs

#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

#include "engine/GameNeeds.h"
#include "hal/PlayAbilities.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

/* The console this test is, for playableHere() and missingHere(). */
static uint8_t here = PlayAbilities::ALL;
uint8_t PlayAbilities::provided() { return here; }

/* The listed games a console giving `gives` does not play. A game that is
 * not listed needs nothing and plays everywhere. */
static std::set<std::string> dimmed(uint8_t gives) {
    std::set<std::string> out;
    for (uint8_t i = 0; i < GameNeeds::listedCount(); ++i) {
        if (!GameNeeds::playableWith(GameNeeds::listedId(i), gives)) out.insert(GameNeeds::listedId(i));
    }
    return out;
}

int main() {
    using namespace PlayAbilities;
    using Set = std::set<std::string>;

    /* A touchscreen console -- every ESP32 board, a tablet -- plays all. */
    CHECK(dimmed(ALL).empty());
    /* And still does with nobody else in the room. */
    CHECK(dimmed(CONTROLS | PANEL).empty());

    /* A Raspberry Pi connected to a TV, driven by a phone:
     * host/consoles/raspberrypi-*.conf. */
    CHECK(dimmed(DRAWING | TYPING | PANEL | EXTRAS) == (Set{"maze", "whack"}));

    /* An Anbernic RG40XX V: host/consoles/anbernic-rg40xx-v.conf. */
    CHECK(dimmed(PANEL | EXTRAS) == (Set{"trace", "cursive", "maze", "whack", "crossword"}));

    /* A console with every control and a panel of two slow colours. */
    CHECK(dimmed(CONTROLS | EXTRAS) ==
          (Set{"trace", "cursive", "likho", "maze", "whack", "colormix", "shapecolor", "flags", "stateflags",
               "mosaic", "ludo", "cinnamon", "piano"}));

    /* What a game is only better with is never part of what it needs. */
    for (uint8_t i = 0; i < GameNeeds::listedCount(); ++i) {
        const char* id = GameNeeds::listedId(i);
        CHECK((GameNeeds::of(id) & EXTRAS) == 0);
        CHECK((GameNeeds::niceOf(id) & ~EXTRAS) == 0);
        CHECK(GameNeeds::of(id) != 0 || GameNeeds::niceOf(id) != 0);
    }
    CHECK(GameNeeds::listedId(GameNeeds::listedCount()) == nullptr);

    /* Chess plays with no other console, and says what it is missing. */
    here = CONTROLS | PANEL;
    CHECK(GameNeeds::playableHere("chess"));
    CHECK(GameNeeds::missingHere("chess") == NEARBY);
    CHECK(GameNeeds::missingHere("math") == 0);
    here = ALL;
    CHECK(GameNeeds::missingHere("chess") == 0);
    CHECK(GameNeeds::niceOf(nullptr) == 0 && GameNeeds::of("nosuchgame") == 0);

    std::printf("game_needs_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
