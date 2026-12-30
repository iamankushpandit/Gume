// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* Whether this console may listen for other consoles' Bluetooth, and why not.
 *
 * On a board, and on Linux, the radio is ours and the answer is always yes.
 * Android puts location in front of it: an app hears no Bluetooth device
 * without the location permission, nor while the device's location is off,
 * and Android says nothing when it stops a scan for that. A Portal+ sent its
 * beacon and heard nobody for six days, and Nearby said "Listening: Yes"
 * (issue 437): its location stood on GPS only, and it has no GPS.
 *
 * Nothing here reads where the device is. A platform answers from whether
 * location is switched on, which is all Facts can hold; tools/check_privacy.py
 * refuses a call that would read a place.
 *
 * One .cpp per platform: HearNearbyEsp32.cpp, host/src/HostHearNearby.cpp and
 * host/android/src/HostHearNearbyAndroid.cpp. The decisions are here, pure,
 * and test/host/hear_nearby_test.cpp runs them against a stand-in for
 * Android's Bluetooth service. */
namespace HearNearby {

/** Can it hear, and if not, what is in the way. */
enum class Can : uint8_t {
    Hear,
    NoPermission,   // Android has not given Braino the location permission
    LocationOff,    // the device's location is switched off
    MissingKind,    // switched on, but only to a kind this device does not have
};

/** What a platform can see. The defaults are a console nobody holds back. */
struct Facts {
    bool asks = false;         // the platform wants location before listening
    bool permission = true;    // it has been given to Braino
    bool locationOn = true;    // on, with a kind the device has
    bool missingKind = false;  // on in the settings, with none it has
    bool heardLately = false;  // a Bluetooth device was heard all the same
    bool pauses = false;       // it pauses a scan it will not deliver, and
                               // forgets a paused one if Braino dies
    bool screenOn = true;      // which counts only where `pauses`
};

constexpr Can decide(const Facts& f) {
    if (!f.asks) return Can::Hear;
    if (!f.permission) return Can::NoPermission;
    /* Older Androids differ in whether they look at the switch. Where one
     * delivers with location off, what was heard is the better witness. */
    if (f.locationOn || f.heardLately) return Can::Hear;
    return f.missingKind ? Can::MissingKind : Can::LocationOff;
}

/** Whether a scan may be running at all just now.
 *
 * Where Android pauses one (9 on the Portal+, for location and for a dark
 * screen), it cleans up after an app that dies only among the scans that are
 * running: a paused one stays for ever, and every install or restart under a
 * dark screen left another -- 22 started and none stopped. So none is left
 * there to be paused. */
constexpr bool mayListen(const Facts& f) {
    return !f.pauses || (decide(f) == Can::Hear && f.screenOn);
}

enum class Step : uint8_t { Stay, Start, Stop };

/** What to do about the scan. A stop is asked for until it has arrived,
 * because `running` stays true until then. */
constexpr Step next(bool wanted, bool may, bool running) {
    if (wanted && may) return running ? Step::Stay : Step::Start;
    return running ? Step::Stop : Step::Stay;
}

/* What the screens say, for the reason now(). Every one is a Lang::key(),
 * and "" where nothing is ever in the way: no board carries the words. */
enum class Words : uint8_t {
    Short,    // beside "Listening"
    Line,     // the same as a sentence of its own
    Why,      // what Android wants, a sentence that is wrapped
    Never,    // that Braino never reads where the device is
    Admin,    // for anybody else: who can put it right, and where
    Button,   // what fix() does, for the administrator alone
    About,    // for About's page on the radios, whatever now() says
};

/** What is in the way now. Kept for a second, so it may be asked each frame. */
Can now();
/** mayListen() of what the platform sees now. */
bool mayListenNow();
const char* words(Words w);
/** Somebody has just switched Nearby on: the only time Android's own
 * question about the permission comes up without being pressed for. */
void switchedOn();
/** The button: Android's question, or the page with the switch on it, which
 * leads on to all of Android's settings. So a screen that a player may be
 * given asks isAdminProfile() before this and before switchedOn(). */
void fix();

}   // namespace HearNearby
