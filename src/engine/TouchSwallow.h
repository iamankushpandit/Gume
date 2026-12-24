// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Which touches belong to the screen that is up. Pure, header-only, tested by
 * test/host/touch_swallow_test.cpp; BrainoApp::loop() is its one user.
 *
 * The press that opened a tile, woke the console, put the saver or a notice
 * away or pressed Lock must not go on to press something on what came up. So
 * a change of screen swallows the contact that was on the panel when it was
 * made, until that finger is off.
 *
 * Only that contact. The panel is read once a frame and a screen's first
 * paint is one long frame, so a press made while it draws is found by the
 * first read after it. The rule used to be "nothing until a read finds no
 * finger", which threw that whole press away: Home, pressed while a game was
 * still appearing, did nothing however long it was held (issue 109).
 *
 * It keeps the contact itself rather than asking TouchPoint::justPressed.
 * Turning the panel makes the board forget the last touch
 * (Board::setDisplayRotation()), so a finger held from a portrait launcher
 * reads as justPressed on the landscape game its own press opened.
 *
 * `dropoutMs` is for a resistive panel, where a held press reads as no finger
 * for a read or two: a contact that comes back sooner is the same finger. A
 * capacitive panel has no such gaps, and there it is 0.
 *
 * Two reads cannot tell a finger held through a paint from one lifted and put
 * back inside it. Both are taken as held: a press lost is better than a press
 * on something nobody saw. */

#include <cstdint>

class TouchSwallow {
public:
    explicit constexpr TouchSwallow(uint32_t dropoutMs) : dropoutMs_(dropoutMs) {}

    /* Every read of the panel, once a frame. True when this frame's touch is
     * not the screen's to see. */
    bool read(bool down, uint32_t now) {
        const bool gone = off_ && now - offSinceMs_ >= dropoutMs_;
        if (down) {
            if (gone) lifted();
            contact_ = true;
            off_ = false;
            return swallowing_;
        }
        const bool withheld = swallowing_;   // the release goes with its press
        if (!off_) {
            off_ = true;
            offSinceMs_ = now;
        }
        if (now - offSinceMs_ >= dropoutMs_) lifted();
        return withheld;
    }

    /* The screen changed, or a press was used up above it. */
    void change() {
        if (!contact_) return;   // nobody is touching: the next press is a real one
        swallowing_ = true;
        /* A gap that began before the change says nothing about after it: the
         * paint in between would make any dropout look long. */
        off_ = false;
    }

private:
    void lifted() {
        contact_ = false;
        swallowing_ = false;
    }

    uint32_t dropoutMs_;
    uint32_t offSinceMs_ = 0;
    bool contact_ = false;      // a finger is on the panel, dropouts bridged
    bool off_ = false;          // the last read found none, since offSinceMs_
    bool swallowing_ = false;   // and that finger is not this screen's
};
