// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * When a console that listens for phones only once somebody asks stops again:
 * after IDLE_MS (HostPhones.h) with no phone.
 *
 * What counts is a phone with the page open, and the join card, which has a
 * limit of its own. A screen of the group games does not: the one their tile
 * opens says how to join and stays for as long as nobody does, and it kept the
 * page, and the console's own network under it, open to the room for ever.
 * PRIVACY.md promises ten minutes with no phone, whatever is on the screen.
 * Stopping puts the group games away with the page.
 *
 * Pure; test/host/phone_idle_test.cpp.
 */

#include <cstdint>

class PhoneIdle {
public:
    explicit PhoneIdle(uint32_t limitMs) : limit_(limitMs) {}

    /* Somebody asked for the page: the whole time is ahead again. */
    void asked(uint32_t now) { since_ = now; }

    /* Once a turn while the page listens. True: nobody has been there for the
     * whole time, and it stops. */
    bool over(uint32_t now, unsigned phones, bool card) {
        if (phones > 0 || card) since_ = now;
        return now - since_ >= limit_;
    }

private:
    uint32_t limit_;
    uint32_t since_ = 0;
};
