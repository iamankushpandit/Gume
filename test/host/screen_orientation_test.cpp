// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of which way up the screen is read and turned
// (src/hal/ScreenOrientation.h): the stored layout and flip, the device's
// pose while Auto decides, and a screen that cannot turn at all -- a
// television, the Raspberry Pi's only screen -- which is landscape and
// unflipped whatever was stored (issue 62).
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/screen_orientation_test.cpp -o /tmp/screen_orientation && /tmp/screen_orientation

#include <cstdio>
#include <cstdlib>

#include "hal/ScreenOrientation.h"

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

using ScreenOrientation::Reading;
using ScreenOrientation::rotation;
using ScreenOrientation::seen;

static bool same(Reading a, Reading b) { return a.portrait == b.portrait && a.flipped == b.flipped; }

int main() {
    const Reading positions[4] = {{false, false}, {true, false}, {false, true}, {true, true}};

    // A screen that turns: the stored choice, unless a pose is deciding.
    for (const Reading stored : positions) {
        for (const Reading pose : positions) {
            CHECK(same(seen(true, false, pose, stored), stored));
            CHECK(same(seen(true, true, pose, stored), pose));
        }
    }

    // A screen that cannot turn: landscape and unflipped, whatever was
    // stored and whatever a pose says. This is the Pi that kept Portrait or a
    // flip from the old Settings control.
    for (const Reading stored : positions) {
        for (const Reading pose : positions) {
            CHECK(same(seen(false, false, pose, stored), Reading{false, false}));
            CHECK(same(seen(false, true, pose, stored), Reading{false, false}));
        }
    }

    // The quarter-turn, on every pair of profile rotations a board could
    // state (landscape and portrait a quarter apart, either way round).
    for (uint8_t land = 0; land < 4; ++land) {
        const uint8_t ports[2] = {static_cast<uint8_t>((land + 1) & 3),
                                  static_cast<uint8_t>((land + 3) & 3)};
        for (const uint8_t port : ports) {
            // A screen that turns: four distinct positions, exactly the old
            // sum -- the profile's rotation, plus half a turn when flipped.
            CHECK(rotation(true, true, false, land, port) == land);
            CHECK(rotation(true, false, false, land, port) == port);
            CHECK(rotation(true, true, true, land, port) == ((land + 2) & 3));
            CHECK(rotation(true, false, true, land, port) == ((port + 2) & 3));
            // A screen that cannot turn: the profile's landscape rotation,
            // whatever a caller asked for.
            for (int l = 0; l < 2; ++l) {
                for (int f = 0; f < 2; ++f) {
                    CHECK(rotation(false, l != 0, f != 0, land, port) == land);
                }
            }
        }
    }

    // The two together, as the runtime uses them: a Pi with Portrait and a
    // flip stored, profile rotations as the host's (landscape 1, portrait 0).
    {
        const Reading r = seen(false, false, Reading{false, false}, Reading{true, true});
        CHECK(rotation(false, !r.portrait, r.flipped, 1, 0) == 1);
        const Reading b = seen(true, false, Reading{false, false}, Reading{true, true});
        CHECK(rotation(true, !b.portrait, b.flipped, 1, 0) == 2);
    }

    // constexpr, so it costs nothing on the hot path that reads it.
    static_assert(rotation(false, false, true, 3, 0) == 3, "a fixed screen is landscape");
    static_assert(seen(false, false, Reading{}, Reading{true, true}).portrait == false,
                  "a fixed screen is never portrait");

    std::printf("screen_orientation_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
