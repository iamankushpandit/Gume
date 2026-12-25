// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Android's answer to LevelReach (src/hal/LevelReach.h).
 *
 * The brightness reaches the tablet's own where Android lets Braino write
 * system settings: BrainoScreen.systemBrightness(), Settings.System.canWrite.
 * The owner can give that permission while Braino runs, so it is asked
 * again, at most every two seconds -- Settings asks as it draws, which is
 * not every frame.
 *
 * The volume reaches the tablet's own once Android's media volume carries
 * it (HostAndroidVolume::control()): false on a device whose volume is
 * fixed, where the samples are scaled instead. */

#include "hal/LevelReach.h"

#include "HostAndroid.h"
#include "HostLevelNotes.h"

const char* LevelReach::brightnessNote() {
    return HostAndroidScreen::brightnessIsSystems() ? nullptr : HostLevelNotes::brightness();
}

const char* LevelReach::volumeNote() {
    return HostAndroidVolume::control() ? nullptr : HostLevelNotes::volume();
}
