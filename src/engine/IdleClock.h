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
 * When the console goes idle, and when an administrator's session ends.
 *
 * Two times, because a console can be in use with nobody at its controls. A
 * room playing on its phones (hal/PhoneLink.h) is use: the screen saver,
 * sleep and the lock screen stay away for as long as it plays (issue 50). It
 * is not the administrator. A phone needs no code to take a seat, so with one
 * time for both a phone that had never typed the television's code kept a
 * session open for as long as it sent moves, and whoever picked the console
 * up had every switch on it (issue 83). So a session is counted from the
 * controls alone -- a touch, a key, the remote of a phone that typed the code
 * -- and ends on time, whatever the room is playing.
 *
 * The room's play is remembered by itself as well, for a console that went
 * idle before the room played on: the saver under a group game does not go on
 * to sleep, and the lock screen under one does not go dark, while the room is
 * still playing over them. Play wakes nothing and unlocks nothing.
 *
 * On a board nothing says a room is playing, so the two times are one and the
 * saver or sleep always comes first.
 *
 * Pure, and every time is passed in: millis() on the device and the host
 * alike, which starts again from nothing every 49 days.
 * test/host/idle_clock_test.cpp.
 */

#include <stdint.h>

#include "hal/PhoneLink.h"

class IdleClock {
public:
    /* In use from now: the console has started, or somebody has come back to
     * it from the saver, sleep or the lock screen. */
    void start(uint32_t now) { used_ = session_ = now; }

    /* Once a loop. `console` is a touch or a key the firmware saw. */
    void note(bool console, const PhoneLink::Use& phones, uint32_t now) {
        if (console || phones.controls) used_ = session_ = now;
        if (phones.room) {
            used_ = played_ = now;
            everPlayed_ = true;
        } else if (everPlayed_ && now - played_ > FORGET_PLAY_MS) {
            everPlayed_ = false;   // long before millis() comes round to it again
        }
    }

    /* Nobody has used the console for the idle time, in any way. 0 is never. */
    bool idle(uint32_t now, uint32_t idleMs) const { return idleMs > 0 && now - used_ > idleMs; }

    /* Nobody has been at its controls for the idle time, whether or not a
     * room is playing. */
    bool sessionOver(uint32_t now, uint32_t idleMs) const { return idleMs > 0 && now - session_ > idleMs; }

    /* That session has been ended, and the next is counted from here: a first
     * run of the setup carries on as the administrator's. */
    void sessionEnded(uint32_t now) { session_ = now; }

    /* The room has played within the last `withinMs`. Only its play counts: a
     * key pressed on the lock screen does not hold that screen up. */
    bool playing(uint32_t now, uint32_t withinMs) const { return everPlayed_ && now - played_ <= withinMs; }

private:
    static constexpr uint32_t FORGET_PLAY_MS = 60UL * 60UL * 1000UL;

    uint32_t used_ = 0;      // anybody: a control, or the room
    uint32_t session_ = 0;   // the console's controls, or a paired phone's remote
    uint32_t played_ = 0;    // the room, once everPlayed_
    bool everPlayed_ = false;
};
