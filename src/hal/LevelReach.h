// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether Settings' brightness and volume sliders reach the whole device,
 * and if not, the sentence that says so in their place.
 *
 * On a board, the slider is the panel's lamp and the speaker's level, and
 * nothing else has one. On Android the tablet has its own brightness and
 * volume as well, and Braino's slider is those only where Android lets an
 * app set them: the brightness needs the "Modify system settings"
 * permission (WRITE_SETTINGS), which the owner gives, and the volume a
 * device whose media volume is not fixed. Without them the slider still
 * dims Braino's own window, or scales its own sound, and Settings says so
 * in words where the slider's caption is (issue 155), rather than show a
 * slider that seems to half work.
 *
 * Each answer is null where the slider reaches everything -- the caption is
 * then "Brightness" or "Volume" as always -- or the English of the sentence
 * to draw instead, which Settings passes through Lang::tr().
 *
 * One implementation per platform: hal/LevelReachEsp32.cpp and
 * host/src/HostLevelReach.cpp (a PC, the RG40XX V and the Raspberry Pis)
 * answer null to both; host/android/src/HostLevelReachAndroid.cpp asks
 * Android, with its sentences in host/src/HostLevelNotes.h. */
namespace LevelReach {

const char* brightnessNote();
const char* volumeNote();

}  // namespace LevelReach
