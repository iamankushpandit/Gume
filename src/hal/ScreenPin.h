// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Keeping a tablet on Braino: Android's screen pinning, and the full kiosk a
 * device owner gets. One .cpp per platform, like SystemSuspend: the ESP32
 * boards and Linux have nothing to pin -- Braino is already all there is on
 * them -- so they answer that they cannot, and nothing about it is drawn or
 * asked there. Android does it (host/android/src/HostScreenPinAndroid.cpp,
 * java/.../BrainoKiosk.java); docs/ANDROID-KIOSK.md is the owner's guide.
 *
 * Two levels, and Braino must never claim the second when it has the first:
 *
 *   Pinned  Android's screen pinning. Android asks the person in front of
 *           it, in its own words, every time Braino asks, and Android's own
 *           way out (it says which) still leaves Braino.
 *   Owned   Braino was made the device owner over a cable on a tablet with
 *           no accounts on it. Then pinning needs no question and no gesture
 *           leaves it; only Braino's own Settings, behind the PIN, gives the
 *           tablet back (giveBack()).
 *
 * The administrator's answer -- keep the tablet on Braino or not -- is a
 * device setting in Board (screenPinChoice()), asked once in the first-time
 * setup and changed in Settings' Admin tab. The runtime pins at every start
 * when it is yes, or when Braino is the owner. */

#include <stdint.h>

namespace ScreenPin {

/* The administrator's answer, as stored. Unasked is a console that has not
 * been asked: nothing is pinned, and the setup asks. */
enum class Choice : uint8_t { Unasked = 0, Yes = 1, No = 2 };

/* Whether this platform can keep the screen on Braino at all. Fixed for the
 * life of the program, so cheap to ask from a render path. */
bool available();

/* Whether Braino is the device's owner: the full kiosk. Fixed until
 * giveBack() succeeds. Cheap. */
bool owned();

/* Ask to pin (true) or to stop (false). Returns at once; Android shows its
 * own question for a pin unless Braino is the owner, and the person may say
 * no, so ask pinned() for what happened. */
void pin(bool on);

/* Whether the screen is pinned now, as the platform last said. Cheap. */
bool pinned();

/* The owner only: stop pinning and stop being the device's owner, so the
 * tablet is Android's again with no reset. True if it was done. */
bool giveBack();

/* What the setup's step and Settings' button say, as a Lang::key() for the
 * caller to translate. Only a platform that can pin says anything: the
 * words are its own (host/src/HostKioskWords.h on Android), so a board
 * carries none of them, and answers "". */
enum class Words : uint8_t {
    Heading,        // the setup step's title
    Question,       // the step's headline
    WhatYesDoes,    // the step's first sentence
    WayOut,         // its second
    KeptYes,        // Settings' button, answered yes
    KeptNo,         // and no
    GiveBack,       // Settings' button for the device owner
    GiveBackAgain,  // the same, armed by a first press
};
const char* words(Words w);

}   // namespace ScreenPin
