// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

package io.github.iamankushpandit.braino;

import android.app.Activity;
import android.app.NativeActivity;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.os.BatteryManager;

/* The system's NativeActivity, plus the Home key.
 *
 * Android never gives an app the Home key: it keeps it, and asks the home
 * screen to come forward. Braino is the home screen, so the press arrives
 * here as a new HOME intent, which NativeActivity drops. It goes to
 * libbraino.so instead, where host/android/src/HostPlatformAndroid.cpp presses
 * BOOT -- what Home is on a board: it goes Home, and wakes a sleeping Braino.
 * It also tells BrainoKiosk when Braino is in front. Everything else is
 * NativeActivity's own. */
public class BrainoActivity extends NativeActivity {
    /* Registered by host/android/src/HostScreenPowerAndroid.cpp. */
    static native void homePressed();
    /* Registered there too: whether a charger is in, as Android says it. */
    static native void batteryPlugged(boolean plugged);

    /* Called once by libbraino.so after it has bound batteryPlugged(). The
     * battery broadcast is what Android's own status bar draws its bolt
     * from; Braino read sysfs instead, and a Galaxy Tab A's usb/online stays
     * 1 after the cable is pulled. Nothing is sent anywhere: this is a read
     * of the device's own state, handed to the firmware in-process. */
    static void watchBattery(Activity activity) {
        BroadcastReceiver receiver = new BroadcastReceiver() {
            @Override
            public void onReceive(Context context, Intent intent) {
                report(intent);
            }
        };
        report(activity.registerReceiver(receiver,
                new IntentFilter(Intent.ACTION_BATTERY_CHANGED)));
    }

    private static void report(Intent intent) {
        if (intent == null) return;
        try {
            batteryPlugged(intent.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0);
        } catch (UnsatisfiedLinkError notYet) {
            // Before the firmware has bound it: the next broadcast will do.
        }
    }

    /* Back that reached the activity rather than libbraino.so -- a phone's
     * back swipe can, on some versions -- goes Home like the Home key,
     * instead of closing Braino. Normally the native side takes Back first
     * (HostPlatformAndroid.cpp) and this is never called. */
    @Override
    public void onBackPressed() {
        try {
            homePressed();
        } catch (UnsatisfiedLinkError notYet) {
            // Before the firmware has started: nothing to go home from.
        }
    }

    /* Keeping the tablet on Braino (BrainoKiosk.java): the home screen is
     * offered once, at the first start; a pin waits until Braino is in
     * front, which is the only time Android takes one. */
    @Override
    protected void onCreate(android.os.Bundle saved) {
        super.onCreate(saved);
        BrainoKiosk.offerHome(this);
    }

    @Override
    protected void onResume() {
        super.onResume();
        BrainoKiosk.onResume(this);
    }

    @Override
    protected void onPause() {
        BrainoKiosk.onPause();
        super.onPause();
    }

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
