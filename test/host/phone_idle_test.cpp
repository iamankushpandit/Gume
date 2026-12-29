// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/*
 * A console with controls of its own stops listening for phones after ten
 * minutes with none, whatever it is showing (host/src/PhoneIdle.h).
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I host/src test/host/phone_idle_test.cpp -o phone_idle_test && ./phone_idle_test
 */

#include <cstdio>

#include "HostPhones.h"
#include "PhoneIdle.h"

static int checks = 0, failures = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

/* Turns of a second from `from` on; when it stops, or 0. */
static uint32_t stops(PhoneIdle& idle, uint32_t from, uint32_t forMs, unsigned phones, bool card) {
    for (uint32_t t = 0; t <= forMs; t += 1000) {
        if (idle.over(from + t, phones, card)) return t;
    }
    return 0;
}

int main() {
    constexpr uint32_t MIN = 60000u;
    CHECK(HostPhones::IDLE_MS == 10 * MIN);   // what PRIVACY.md says

    /* Asked for by the button or the tile hours after the start, and nobody
     * comes. */
    PhoneIdle idle(HostPhones::IDLE_MS);
    uint32_t now = 300 * MIN;
    idle.asked(now);
    CHECK(stops(idle, now, 30 * MIN, 0, false) == HostPhones::IDLE_MS);

    /* A phone with the page open keeps it for as long as it is there, and the
     * time runs from when the last one went. */
    idle.asked(now);
    CHECK(stops(idle, now, 60 * MIN, 1, false) == 0);
    now += 60 * MIN;
    CHECK(stops(idle, now, 30 * MIN, 0, false) == HostPhones::IDLE_MS);

    /* The card does the same while it is up; asking again begins afresh. */
    idle.asked(now);
    CHECK(stops(idle, now, 12 * MIN, 0, true) == 0);
    now += 12 * MIN;
    CHECK(stops(idle, now, 9 * MIN, 0, false) == 0);
    now += 9 * MIN;
    idle.asked(now);
    CHECK(stops(idle, now, 9 * MIN, 0, false) == 0);

    /* Across the 49 days at which the clock begins again. */
    now = 0u - 5 * MIN;
    idle.asked(now);
    CHECK(stops(idle, now, 30 * MIN, 0, false) == HostPhones::IDLE_MS);

    std::printf("phone_idle_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
