// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whose level counts on Android, Braino's or the tablet's: the decision that
 * HostSystemVolumeAndroid.cpp carries out, apart from the JNI so that it can
 * be tested off the device (test/host/android_volume_test.cpp).
 *
 *   - The level Braino starts with is nobody's choice of this moment: the
 *     tablet's own stands, and Braino takes it over.
 *   - Every level set after that is a choice, and goes to the tablet however
 *     soon it comes. A new console's medium is set a moment after the start
 *     (src/hal/StartLevels.h), mostly before the tablet's level has been read.
 *   - A level changed on the tablet -- its keys, its own slider -- is Braino's
 *     from then on, unless a chosen one is still on its way there.
 *
 * So the two always end on the same level, and it is the one set last. Levels
 * are Braino's, 0 to the top of its slider. Whoever owns one of these locks
 * it: it is used by the firmware's loop and by the thread that talks to
 * Android. */
class AndroidVolumeLevel {
public:
    /* Braino's level: the first time the one it starts with, and a choice
     * from then on. */
    void set(int level) {
        if (!started_) {
            started_ = true;
            return;
        }
        wanted_ = level;
        outside_ = NONE;
    }

    /* The level the tablet is at: as it is first read, and whenever something
     * other than Braino has changed it. */
    void tabletAt(int level) {
        if (wanted_ == NONE) outside_ = level;
    }

    /* A level to put on the tablet, once. */
    bool takeWanted(int& level) { return take(wanted_, level); }

    /* A level of the tablet's for Braino to take over, once. */
    bool takeOutside(int& level) { return take(outside_, level); }

private:
    static constexpr int NONE = -1;

    static bool take(int& from, int& to) {
        if (from == NONE) return false;
        to = from;
        from = NONE;
        return true;
    }

    bool started_ = false;
    int wanted_ = NONE;
    int outside_ = NONE;
};
