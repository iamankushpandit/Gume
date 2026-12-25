// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The administrator's answer to "keep this tablet on Braino?"
 * (src/hal/ScreenPin.h), as a device setting. Apart from Board.cpp, which is
 * long enough. One byte under "kiosk": 0 not asked, 1 yes, 2 no; anything
 * else read back is taken as not asked, so a stray value asks again rather
 * than pinning a tablet nobody agreed to. */

#include "Board.h"

ScreenPin::Choice Board::screenPinChoice() {
    if (!screenPinCached_) {
        const uint8_t v = prefs_.getUChar("kiosk", 0);
        cachedScreenPin_ = v == 1   ? ScreenPin::Choice::Yes
                           : v == 2 ? ScreenPin::Choice::No
                                    : ScreenPin::Choice::Unasked;
        screenPinCached_ = true;
    }
    return cachedScreenPin_;
}

void Board::setScreenPinChoice(ScreenPin::Choice choice) {
    prefs_.putUChar("kiosk", static_cast<uint8_t>(choice));
    cachedScreenPin_ = choice;
    screenPinCached_ = true;
}
