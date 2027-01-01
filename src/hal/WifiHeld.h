// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>

/* HOW MUCH MEMORY WI-FI HOLDS, FOR THE COMPARISON THAT NAMES A SCREEN WHICH
 * KEEPS SOME (Watchdog::heldOutsideScreens()).
 *
 * The driver gives its memory back in two steps: about 4 KB as the station
 * stops, the rest as the driver goes. Only the second was counted, so the
 * count rose by 3.4 KB each time Wi-Fi went and came back, and a screen that
 * kept that much while it did was never named: a rising count hides what is
 * kept, it cannot invent any.
 *
 * So both steps are counted, and a whole round comes to nothing whatever else
 * moved in the heap meanwhile: what is still held the first time a driver has
 * gone is what Wi-Fi never gives back, and each later time the count goes back
 * to exactly that. Only a driver that was there and has gone says so. With
 * none there was nothing to learn from; one that would not go is still held.
 * Each call answers by how much the count changes.
 *
 * NOT COUNTED: what a join takes after WiFi.begin(), at least about 1 KB,
 * until the driver has gone; and the driver taken down and up again for the
 * scan on the Wi-Fi screen (Board::freshStation()). Where that scan was the
 * first start of Wi-Fi, its memory was never counted, so the figure learned
 * as kept for good is too low until the console starts again.
 *
 * Pure, so a host test can hold it: test/host/wifi_held_test.cpp. That Board
 * says each step is internet_requests_test.cpp's. */
class WifiHeld {
public:
    /* The station started: free memory before and after. */
    int32_t started(uint32_t before, uint32_t after) { return change(before, after); }
    /* The station stopped, its driver still there. */
    int32_t stopped(uint32_t before, uint32_t after) { return change(before, after); }
    /* The driver was given back: was there one before, and is it still there? */
    int32_t gone(uint32_t before, uint32_t after, bool was, bool still) {
        if (still) return change(before, after);
        if (!known_) {
            if (!was) return 0;
            const int32_t by = change(before, after);
            known_ = true;
            forGood_ = held_;
            return by;
        }
        const int32_t by = forGood_ - held_;
        held_ = forGood_;
        return by;
    }
    int32_t held() const { return held_; }
    /* What stays for good; 0 until a driver has gone once. */
    int32_t forGood() const { return forGood_; }

private:
    int32_t change(uint32_t before, uint32_t after) {
        const int32_t by = static_cast<int32_t>(before - after);
        held_ += by;
        return by;
    }
    int32_t held_ = 0;
    int32_t forGood_ = 0;
    bool known_ = false;
};
