// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: profiles

// Host-side test of a player's own theme and screen saver
// (src/hal/PlayerLook.h): how the pair is stored in one number, what is
// used when the player has none or has one that no longer exists, the order
// the Profiles screen steps through, who may carry one, and that the screen
// that asks who is playing is in the console's theme whoever played last.
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/player_look_test.cpp -o /tmp/player_look && /tmp/player_look

#include <cstdio>
#include <cstdlib>

#include "hal/PlayerLook.h"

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

using namespace PlayerLook;

int main() {
    // Nothing given is stored as 0, which is also what a missing key reads.
    CHECK(pack(Look{}) == 0);
    CHECK(unpack(0).theme == NONE && unpack(0).saver == NONE);

    // Every pair survives a reboot, each half on its own.
    for (int t = -1; t < 254; ++t) {
        for (int s = -1; s < 254; s += 7) {
            Look l;
            l.theme = t < 0 ? NONE : static_cast<uint8_t>(t);
            l.saver = s < 0 ? NONE : static_cast<uint8_t>(s);
            const Look back = unpack(pack(l));
            CHECK(back.theme == l.theme);
            CHECK(back.saver == l.saver);
        }
    }
    Look only;
    only.saver = 3;
    CHECK(unpack(pack(only)).theme == NONE);

    // The console's is used when the player has none, or one past the end
    // (a theme a later build removed).
    CHECK(effective(NONE, 4, 25) == 4);
    CHECK(effective(7, 4, 25) == 7);
    CHECK(effective(0, 4, 25) == 0);
    CHECK(effective(25, 4, 25) == 4);

    // The screen that asks who is playing is the console's, whoever played
    // last. Only while the administrator is giving a player a theme does it
    // show the one being picked, and the console's again where that is none.
    CHECK(onPicker(false, NONE, 4, 25) == 4);
    CHECK(onPicker(false, 7, 4, 25) == 4);
    CHECK(onPicker(true, 7, 4, 25) == 7);
    CHECK(onPicker(true, 0, 4, 25) == 0);
    CHECK(onPicker(true, NONE, 4, 25) == 4);
    CHECK(onPicker(true, 25, 4, 25) == 4);

    // Stepping goes the console's, 0 .. count-1, and round, both ways.
    const uint8_t n = 7;
    uint8_t v = NONE;
    for (uint8_t i = 0; i < n; ++i) {
        v = step(v, n, false);
        CHECK(v == i);
    }
    CHECK(step(v, n, false) == NONE);
    v = NONE;
    for (int i = n - 1; i >= 0; --i) {
        v = step(v, n, true);
        CHECK(v == i);
    }
    CHECK(step(v, n, true) == NONE);
    CHECK(step(200, n, false) == 0);      // a stale value counts as none
    CHECK(step(NONE, 0, false) == NONE);

    // Guest and the administrator see the console's.
    CHECK(!hasOwn(5, 5, 0));
    CHECK(!hasOwn(0, 5, 0));
    CHECK(hasOwn(1, 5, 0));
    CHECK(hasOwn(0, 5, 5));               // no administrator yet

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
