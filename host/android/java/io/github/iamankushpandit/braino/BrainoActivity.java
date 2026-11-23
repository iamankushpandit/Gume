// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

package io.github.iamankushpandit.braino;

import android.app.NativeActivity;
import android.content.Intent;

/* The system's NativeActivity, plus the Home key.
 *
 * Android never gives an app the Home key: it keeps it, and asks the home
 * screen to come forward. Braino is the home screen, so the press arrives
 * here as a new HOME intent, which NativeActivity drops. It goes to
 * libbraino.so instead, where host/android/src/HostPlatformAndroid.cpp presses
 * BOOT -- what Home is on a board: it goes Home, and wakes a sleeping Braino.
 * Everything else is NativeActivity's own. */
public class BrainoActivity extends NativeActivity {
    /* Registered by host/android/src/HostScreenPowerAndroid.cpp. */
    static native void homePressed();

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        if (intent != null && intent.hasCategory(Intent.CATEGORY_HOME)) {
            try {
                homePressed();
            } catch (UnsatisfiedLinkError notYet) {
                // Before the firmware has started: nothing to wake.
            }
        }
    }
}
