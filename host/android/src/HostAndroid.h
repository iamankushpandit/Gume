// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the Android build's own files share: the NativeActivity the system
 * started Braino in. The activity is the system's own
 * android.app.NativeActivity, and everything from here down is the same src/
 * and host/ every other host build compiles; the only Java is a few small
 * classes in java/, for the Home key, Bluetooth's callbacks and the screen.
 *
 * Main thread only: android_main()'s thread, which is the firmware's loop. */

#include <cstdint>

struct android_app;

namespace HostAndroid {

/* Set once by android_main() before HostPlatform::begin(). */
void setApp(android_app* app);
android_app* app();

/* Pump the activity's looper once, waiting at most `timeoutMs` (0: don't
 * wait). Delivers window and input events to HostPlatform. False once the
 * system has asked the activity to go. */
bool pump(int timeoutMs);

/* Android has just delivered something a Bluetooth scan heard, whoever sent
 * it (HostHearNearbyAndroid.cpp). From any thread. */
void bluetoothHeard();

}   // namespace HostAndroid

/* The screen while the firmware sleeps (HostScreenPowerAndroid.cpp). */
namespace HostAndroidScreen {

/* True once, when Android turns the screen back on -- the power button, or
 * the Portal+'s tap -- after it had switched it off for a sleeping Braino.
 * Asks Android at most every 200 ms; cheap to call from every asleep poll. */
bool cameBackOn(uint32_t nowMs);

/* True once per press of the device's Home key, which Android delivers to
 * the home screen as a HOME intent (java/.../BrainoActivity.java). */
bool takeHomePress();

/* What the system keeps of each edge of the window -- on-screen navigation
 * buttons, the accessibility button, a camera cutout -- in window pixels,
 * {left, top, right, bottom} (BrainoScreen.insets()). False, with zeros,
 * until the window has been laid out and Android can say. */
bool systemInsets(int out[4]);

/* The window's size in its own pixels, which are a touch's: the decor
 * view's (BrainoScreen.windowSize()). False until Android has laid it out. */
bool windowSize(int& w, int& h);

/* The firmware's brightness, 0..1, as the window's screen brightness
 * (BrainoScreen.brightness()). Called only when it changes. */
void setBrightness(float level);

/* True where setBrightness() is the system's brightness as well as the
 * window's: Android lets Braino write system settings
 * (BrainoScreen.systemBrightness()). Asked again at most every two seconds,
 * because the owner can give the permission while Braino runs. True where
 * Android cannot be asked, so nothing is said that is not known. */
bool brightnessIsSystems();

}   // namespace HostAndroidScreen

/* Braino's volume as Android's media volume (HostSystemVolumeAndroid.cpp),
 * behind HostI2s's volume calls. */
namespace HostAndroidVolume {

/* Braino's level, 0..`ceiling` (the board's slider travel). Returns at once;
 * the media volume follows within a third of a second. */
void set(uint8_t percent, uint8_t ceiling);
/* True once Android's media volume carries the level, so the samples go
 * out at full scale. False where Android will not let an app set it. */
bool control();
/* True once per level set outside Braino -- the volume keys, the system's
 * slider -- and at start, with the device's own level, in Braino's terms. */
bool takeOutside(uint8_t& percent);

}   // namespace HostAndroidVolume

/* The accelerometer behind DevicePose (HostDevicePoseAndroid.cpp). Its
 * events come in on the looper's LOOPER_ID_USER, so pump() hands them over. */
namespace HostAndroidPose {

/* Once, on android_main()'s thread, before hostMain(). */
void begin();
/* From pump(), when the looper says there are sensor events. */
void drain();
/* From the app-command handler, when the window or the configuration may
 * have turned: reads the display's rotation again. */
void displayChanged();

}   // namespace HostAndroidPose
