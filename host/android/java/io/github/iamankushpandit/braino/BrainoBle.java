// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

package io.github.iamankushpandit.braino;

import android.bluetooth.le.AdvertiseCallback;
import android.bluetooth.le.AdvertiseSettings;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanRecord;
import android.bluetooth.le.ScanResult;

import java.util.List;

/* The only Java in Braino, and it holds no logic: Android's Bluetooth API
 * reports through callback objects, and both of its callback types are
 * abstract classes, which native code cannot make an instance of. These two
 * subclasses hand every report straight to libbraino.so, whose
 * host/android/src/HostNimBLEAndroid.cpp registers the three natives below
 * and does all the work -- what to advertise, when to scan, what a report
 * means. Android delivers them on the activity's main thread. */
public final class BrainoBle {
    private BrainoBle() {}

    /* A scan record as received, advertising data then any scan response,
     * and its signal strength. */
    static native void scanned(byte[] record, int rssi);

    static native void scanFailed(int errorCode);

    /* The answer to startAdvertising(): started, or why not. */
    static native void advertised(boolean started, int errorCode);

    public static final class Scan extends ScanCallback {
        @Override
        public void onScanResult(int callbackType, ScanResult result) {
            deliver(result);
        }

        @Override
        public void onBatchScanResults(List<ScanResult> results) {
            for (ScanResult r : results) deliver(r);
        }

        @Override
        public void onScanFailed(int errorCode) {
            scanFailed(errorCode);
        }

        private static void deliver(ScanResult result) {
            ScanRecord record = result.getScanRecord();
            byte[] bytes = record == null ? null : record.getBytes();
            if (bytes != null) scanned(bytes, result.getRssi());
        }
    }

    public static final class Advertise extends AdvertiseCallback {
        @Override
        public void onStartSuccess(AdvertiseSettings settingsInEffect) {
            advertised(true, 0);
        }

        @Override
        public void onStartFailure(int errorCode) {
            advertised(false, errorCode);
        }
    }
}
