// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the games a console cannot play, shown dimmed or hidden
// from its launcher (src/engine/UnplayableGames.h, issue 465): shown, every
// game is listed as before; hidden, exactly the ones that console does not
// play are gone, in the same order otherwise; what is played is worked out
// once; and a console that plays every game has none to show or hide.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/unplayable_games_test.cpp src/engine/GameNeeds.cpp -o /tmp/unplayable_games && /tmp/unplayable_games

#include <cstdio>
#include <string>
#include <vector>

#include "engine/GameNeeds.h"
#include "engine/UnplayableGames.h"
#include "hal/PlayAbilities.h"

static int checks = 0;
static int failures = 0;
#define CHECK(cond)                                               \
    do {                                                          \
        ++checks;                                                 \
        if (!(cond)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond); \
            ++failures;                                           \
        }                                                         \
    } while (0)

/* The console this test is, for GameNeeds. */
static uint8_t gives = PlayAbilities::ALL;
uint8_t PlayAbilities::provided() { return gives; }

namespace {
/* A list as long as a registry, with games that need something, one that
 * needs nothing at each end and a bit past every byte. */
const char* const GAMES[] = {"math",  "trace", "cursive", "chess", "maze",      "whack", "memory", "spanish",
                             "piano", "roman", "money",   "go",    "crossword", "time",  "sorting"};
constexpr uint8_t N = sizeof(GAMES) / sizeof(GAMES[0]);

std::vector<std::string> launcher(bool shown, int* asked = nullptr) {
    UnplayableGames::Known<N> known;
    const auto played = [asked](uint8_t i) {
        if (asked != nullptr) ++*asked;
        return GameNeeds::playableHere(GAMES[i]);
    };
    std::vector<std::string> out;
    for (uint8_t i = 0; i < N; ++i) {
        known.learn(played);
        if (UnplayableGames::listed(!known.holds(i), shown)) out.push_back(GAMES[i]);
    }
    return out;
}

bool any() {
    UnplayableGames::Known<N> known;
    known.learn([](uint8_t i) { return GameNeeds::playableHere(GAMES[i]); });
    return known.any();
}
}   // namespace

int main() {
    using namespace PlayAbilities;
    const std::vector<std::string> all(GAMES, GAMES + N);

    /* A touchscreen plays them all: nothing to hide, and hiding hides
     * nothing. */
    CHECK(!any());
    CHECK(launcher(true) == all);
    CHECK(launcher(false) == all);

    /* The Raspberry Pi with a phone: it draws and types. */
    gives = static_cast<uint8_t>(ALL & ~(DRAGGING | QUICK_TAPS));
    CHECK(any());
    CHECK(launcher(true) == all);
    CHECK((launcher(false) == std::vector<std::string>{"math", "trace", "cursive", "chess", "memory", "spanish", "piano",
                                                       "roman", "money", "go", "crossword", "time", "sorting"}));

    /* The RG40XX V: neither. */
    gives = static_cast<uint8_t>(ALL & ~CONTROLS);
    CHECK((launcher(false) == std::vector<std::string>{"math", "chess", "memory", "spanish", "piano", "roman", "money",
                                                       "go", "time", "sorting"}));
    CHECK(launcher(true) == all);

    /* No other console in the room is no reason to hide a game. */
    gives = static_cast<uint8_t>(ALL & ~NEARBY);
    CHECK(!any());
    CHECK(launcher(false) == all);

    /* Asked once of each, however often the launcher asks. */
    int asked = 0;
    launcher(false, &asked);
    CHECK(asked == N);

    /* Past the end is nothing, rather than another entry's bit. */
    UnplayableGames::Known<9> none;
    none.learn([](uint8_t) { return false; });
    CHECK(none.holds(8));
    CHECK(!none.holds(9));
    CHECK(!none.holds(255));

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
