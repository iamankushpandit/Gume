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

/* The SDL audio device behind host/shim/driver/i2s.h. */
namespace HostI2s {

/* Open a signed 16-bit stereo device at `rate`. False when the host has no
 * audio output, in which case the firmware runs silent, as a board with no
 * audio path does. */
bool open(int rate);

/* The firmware's volume, 0..`ceiling` (the board's slider travel). The
 * desktop applies it to every sample written, 100 being unity. Android
 * hands it to the device's media volume instead and writes the samples at
 * full scale, so the system's volume and Braino's are one number rather
 * than two that multiply (android/src/HostSystemVolumeAndroid.cpp). */
void setVolume(uint8_t percent, uint8_t ceiling);

/* True once per volume set outside Braino -- a device's volume keys or its
 * own slider -- with that level in the firmware's terms, so the setting
 * follows it. The desktop has none and always answers false. */
bool takeOutsideVolume(uint8_t& percent);

/* The firmware's amplifier enable, which on a handheld is the audio device
 * itself: an open device keeps the codec, its transfers and the speaker
 * amplifier running, silent or not. release() closes it, off the caller's
 * thread because closing waits out the last buffer; the next sound reopens
 * it. hold() cancels a release that has not happened yet. */
void release();
void hold();

/* The end of the program, before SDL_Quit(). SDL closes whatever device is
 * still open as it quits, and release()'s thread may be closing the same one
 * at that moment, or the audio task opening another: two closes of one
 * device wait on each other for ever. So it is closed here, under the lock
 * they all take, and nothing opens it again. On return SDL has no device of
 * ours. The desktop's alone: Android and the browser close their own. */
void shutdown();

/* Times the device has been opened since start, for the battery diagnostic. */
uint32_t openCount();

}   // namespace HostI2s
