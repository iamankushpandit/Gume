// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

package io.github.iamankushpandit.braino;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.location.LocationManager;
import android.net.Uri;
import android.os.Build;
import android.os.PowerManager;
import android.provider.Settings;
import android.util.Log;

/* Whether Android lets Braino listen for other consoles, for
 * host/android/src/HostHearNearbyAndroid.cpp (src/hal/HearNearby.h).
 *
 * Android delivers no Bluetooth scan result without the location permission,
 * nor -- told to nobody -- while the device's location is off. So this asks
 * whether location is switched ON, and never where the device is: the
 * LocationManager is asked only the three questions below, and
 * tools/check_privacy.py refuses any other, here and everywhere. */
public final class BrainoHear {
    private BrainoHear() {}

    private static final String TAG = "braino";
    private static final int REQUEST = 437;   // the answer is looked for, not waited for
    /* look()'s bits, which the native side reads by the same names. */
    private static final int PERMISSION = 1;
    private static final int LOCATION_ON = 2;
    private static final int MISSING_KIND = 4;
    private static final int SCREEN_ON = 8;
    private static final int PAUSES = 16;

    private static volatile boolean asked;

    private static boolean permitted(Activity a) {
        return a.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION)
                == PackageManager.PERMISSION_GRANTED;
    }

    static int look(Activity a) {
        int out = 0;
        if (permitted(a)) out |= PERMISSION;
        LocationManager manager = (LocationManager) a.getSystemService(Context.LOCATION_SERVICE);
        boolean on;
        if (manager == null) {
            on = false;
        } else if (Build.VERSION.SDK_INT >= 28) {
            on = manager.isLocationEnabled();   // what its Bluetooth service asks
        } else {
            on = false;
            for (String kind : manager.getAllProviders()) {
                if (real(kind) && manager.isProviderEnabled(kind)) on = true;
            }
        }
        if (on) {
            out |= LOCATION_ON;
        } else if (Build.VERSION.SDK_INT < 29 && somethingChosen(a)) {
            out |= MISSING_KIND;
        }
        PowerManager power = (PowerManager) a.getSystemService(Context.POWER_SERVICE);
        if (power == null || power.isInteractive()) out |= SCREEN_ON;
        /* Android 8.1 and later pause a scan with no filter under a dark
         * screen, and 9 for location too. */
        if (Build.VERSION.SDK_INT >= 27) out |= PAUSES;
        return out;
    }

    /* The two kinds that are no kind of their own: they pass on what another
     * one found. */
    private static boolean real(String kind) {
        return !kind.isEmpty() && !kind.equals("passive") && !kind.equals("fused");
    }

    /* The settings name a kind, though location counts as off: the device
     * does not have it. "GPS only" on a Portal+, which has no GPS. */
    @SuppressWarnings("deprecation")
    private static boolean somethingChosen(Activity a) {
        String chosen = Settings.Secure.getString(a.getContentResolver(),
                Settings.Secure.LOCATION_PROVIDERS_ALLOWED);
        if (chosen == null) return false;
        for (String kind : chosen.split(",")) {
            if (real(kind.trim())) return true;
        }
        return false;
    }

    /* Android's own question. It answers "no" by itself, with nothing on the
     * screen, once somebody has told it not to ask again; then Android's page
     * about Braino is where the permission is given. */
    static void askPermission(final Activity a, final boolean pressed) {
        a.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (permitted(a)) return;
                if (pressed && asked && !a.shouldShowRequestPermissionRationale(
                        Manifest.permission.ACCESS_FINE_LOCATION)) {
                    open(a, new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
                            Uri.fromParts("package", a.getPackageName(), null)));
                    return;
                }
                asked = true;
                a.requestPermissions(
                        new String[] {Manifest.permission.ACCESS_FINE_LOCATION}, REQUEST);
            }
        });
    }

    static void openLocation(final Activity a) {
        a.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                open(a, new Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS));
            }
        });
    }

    private static void open(Activity a, Intent page) {
        try {
            a.startActivity(page);
        } catch (Exception e) {
            Log.w(TAG, "[hear] android: the page did not open: " + e);
        }
    }
}
