// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What Wi-Fi holds of the heap (src/hal/WifiHeld.h): a round of going and
 * coming back changes the count by nothing, and what stays is said once.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wifi_held_test.cpp -o wifi_held_test && ./wifi_held_test
 */

#include <cstdio>
#include <initializer_list>

#include "hal/WifiHeld.h"

static int failures = 0;
static void check(bool ok, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what);
}

int main() {
    /* A console with 150,000 bytes free. Wi-Fi takes 51,000 the first time
     * and 35,000 after that, gives 4,000 back as it stops and 31,000 as it
     * goes; 16,000 stay. `counted` is what the watchdog is told in all. */
    WifiHeld w;
    uint32_t free = 150000;
    int32_t counted = 0;
    auto step = [&](int32_t (WifiHeld::*call)(uint32_t, uint32_t), int32_t takes) {
        const uint32_t before = free;
        free -= takes;
        counted += (w.*call)(before, free);
    };
    auto gone = [&](int32_t gives) {
        const uint32_t before = free;
        free += gives;
        counted += w.gone(before, free, true, false);
    };

    step(&WifiHeld::started, 51000);
    check(counted == 51000 && free + counted == 150000, "on for the first time: all of it is Wi-Fi's");
    step(&WifiHeld::stopped, -4000);
    check(free + counted == 150000, "stopped: what came back is counted");
    gone(31000);
    check(counted == 16000 && w.forGood() == 16000, "gone: what stays for good is known");
    check(free + counted == 150000, "gone: no screen is short");

    for (int i = 0; i < 1000; ++i) {
        step(&WifiHeld::started, 35000);
        check(free + counted == 150000, "back: no screen is short");
        step(&WifiHeld::stopped, -4000);
        gone(31000);
        if (counted != 16000) break;
    }
    check(counted == 16000 && free + counted == 150000, "a thousand rounds come to nothing");

    /* Woken between the two steps: stopped, started again, the driver never
     * gone. */
    step(&WifiHeld::started, 35000);
    step(&WifiHeld::stopped, -4000);
    step(&WifiHeld::started, 4000);
    check(free + counted == 150000, "woken before the driver went");
    step(&WifiHeld::stopped, -4000);
    gone(31000);
    check(counted == 16000, "and then a whole round after all");

    /* Another task takes 300 bytes while the driver starts, and gives them
     * back later: not one of them stays in the count. */
    for (int i = 0; i < 100; ++i) {
        step(&WifiHeld::started, 35300);
        free += 300;
        step(&WifiHeld::stopped, -4000);
        gone(31000);
    }
    check(counted == 16000 && free + counted == 150000, "what others take meanwhile does not add up");

    /* A screen that keeps 2,000 bytes is still seen. */
    free -= 2000;
    step(&WifiHeld::started, 35000);
    step(&WifiHeld::stopped, -4000);
    gone(31000);
    check(free + counted == 148000, "a screen that keeps memory is still short by it");

    /* No driver to put away: nothing was taken, nothing is counted, and
     * nothing is learned. Wi-Fi comes later and its rounds are as ever. */
    w = WifiHeld();
    free = 150000;
    counted = 0;
    for (int i = 0; i < 3; ++i) counted += w.stopped(free, free) + w.gone(free, free, false, false);
    check(counted == 0 && w.held() == 0, "no Wi-Fi, no count");
    step(&WifiHeld::started, 51000);
    step(&WifiHeld::stopped, -4000);
    gone(31000);
    check(counted == 16000 && free + counted == 150000, "Wi-Fi came later: what stays is learned from its own first round");
    step(&WifiHeld::started, 35000);
    step(&WifiHeld::stopped, -4000);
    gone(31000);
    check(counted == 16000 && free + counted == 150000, "and the next round comes to nothing");
    counted += w.stopped(free, free) + w.gone(free, free, false, false);
    check(counted == 16000, "put away twice: still what stays");

    /* A driver that would not go is held still, before anything is known and
     * after. */
    for (bool known : {false, true}) {
        w = WifiHeld();
        free = 150000;
        counted = 0;
        step(&WifiHeld::started, 51000);
        if (known) {
            step(&WifiHeld::stopped, -4000);
            gone(31000);
            step(&WifiHeld::started, 35000);
        }
        counted += w.gone(free, free, true, true);
        check(counted == 51000 && free + counted == 150000, "would not go: all of it is still Wi-Fi's");
        step(&WifiHeld::stopped, -4000);
        gone(31000);
        check(counted == 16000 && w.forGood() == 16000, "and gone the next time");
    }

    std::printf(failures ? "%d FAILED\n" : "wifi_held_test: all passed\n", failures);
    return failures ? 1 : 0;
}
