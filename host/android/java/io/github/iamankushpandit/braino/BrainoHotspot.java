// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

package io.github.iamankushpandit.braino;

import android.content.Context;
import android.net.wifi.SoftApConfiguration;
import android.net.wifi.WifiConfiguration;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;

import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/* Party mode's own network on a tablet: Android's local-only hotspot
 * (Android 8 and later), which an app may start for itself. The system
 * chooses its name and password -- random each time -- and gives it no way
 * out to the internet, which is what party mode wants. Phones join it by
 * scanning the code on the screen.
 *
 * host/android/src/HostHotspotAndroid.cpp calls start() from a thread of
 * its own and waits; Android answers on the main thread. Anything that
 * goes wrong -- an older Android, location switched off, the radio busy as
 * a hotspot already, a device that does not offer it -- is null, and the
 * phones use the network the tablet is on instead. */
public final class BrainoHotspot {
    private BrainoHotspot() {}

    private static Object reservation;   // WifiManager.LocalOnlyHotspotReservation

    /* "ssid\npassword" once the hotspot is up, or null. Blocks up to 10 s. */
    public static synchronized String start(Context context) {
        if (Build.VERSION.SDK_INT < 26) return null;
        stop();
        final WifiManager wifi = (WifiManager) context.getApplicationContext().getSystemService(Context.WIFI_SERVICE);
        if (wifi == null) return null;
        final CountDownLatch done = new CountDownLatch(1);
        final String[] answer = {null};
        try {
            wifi.startLocalOnlyHotspot(new WifiManager.LocalOnlyHotspotCallback() {
                @Override
                public void onStarted(WifiManager.LocalOnlyHotspotReservation r) {
                    reservation = r;
                    answer[0] = describe(r);
                    done.countDown();
                }

                @Override
                public void onFailed(int reason) {
                    android.util.Log.i("braino", "[hotspot] Android refused the local-only hotspot: " + reason);
                    done.countDown();
                }

                @Override
                public void onStopped() {
                    reservation = null;
                }
            }, new Handler(Looper.getMainLooper()));
            done.await(10, TimeUnit.SECONDS);
        } catch (SecurityException | IllegalStateException | InterruptedException e) {
            android.util.Log.i("braino", "[hotspot] no local-only hotspot: " + e);
            return null;
        }
        return answer[0];
    }

    public static synchronized void stop() {
        if (reservation != null && Build.VERSION.SDK_INT >= 26) {
            ((WifiManager.LocalOnlyHotspotReservation) reservation).close();
        }
        reservation = null;
    }

    @SuppressWarnings("deprecation")
    private static String describe(WifiManager.LocalOnlyHotspotReservation r) {
        if (Build.VERSION.SDK_INT >= 30) {
            SoftApConfiguration c = r.getSoftApConfiguration();
            if (c != null && c.getSsid() != null) {
                return c.getSsid() + "\n" + (c.getPassphrase() == null ? "" : c.getPassphrase());
            }
        }
        WifiConfiguration c = r.getWifiConfiguration();
        if (c == null || c.SSID == null) return null;
        return c.SSID + "\n" + (c.preSharedKey == null ? "" : c.preSharedKey);
    }
}
