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
import android.bluetooth.le.AdvertiseData;
import android.bluetooth.le.AdvertiseSettings;
import android.bluetooth.le.AdvertisingSetParameters;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanRecord;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.os.Binder;
import android.os.IBinder;
import android.os.Parcel;
import android.os.RemoteException;
import android.util.Log;

import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/* Bluetooth's half of Braino's Java (BrainoScreen is the other). Android's
 * Bluetooth API reports through callback
 * objects, and both of its callback types are abstract classes, which native
 * code cannot make an instance of. Scan and Advertise hand every report
 * straight to libbraino.so, whose host/android/src/HostNimBLEAndroid.cpp
 * registers the three natives below and decides everything -- what to
 * advertise, when to scan, what a report means. Android delivers them on the
 * activity's main thread.
 *
 * Direct is the one piece with a mechanism of its own, and it exists for one
 * kind of device: see its comment. */
public final class BrainoBle {
    private BrainoBle() {}

    /* A scan record as received, advertising data then any scan response,
     * and its signal strength. */
    static native void scanned(byte[] record, int rssi);

    static native void scanFailed(int errorCode);

    /* The answer to a start: started, or why not. */
    static native void advertised(boolean started, int errorCode);

    static void deliver(ScanResult result) {
        ScanRecord record = result.getScanRecord();
        byte[] bytes = record == null ? null : record.getBytes();
        if (bytes != null) scanned(bytes, result.getRssi());
    }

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

    /* Bluetooth LE on an Android that does not declare it.
     *
     * Android 9 connects an app's BluetoothLeAdvertiser and BluetoothLeScanner
     * to the Bluetooth stack's GATT service only when the device declares the
     * android.hardware.bluetooth_le feature. The Meta Portal+ does not, though
     * its controller speaks LE and the stack's GattService runs -- so every
     * app's advertiser and scanner fail inside the framework on a null service.
     *
     * The GattService itself is published to apps: an intent filter, and no
     * permission of its own beyond BLUETOOTH and BLUETOOTH_ADMIN, which it
     * checks. This binds to it and makes the calls the framework's own
     * advertiser and scanner make, with public Parcelables and Binder
     * transactions: startAdvertisingSet / stopAdvertisingSet, and
     * registerScanner / startScan / stopScan / unregisterScanner. Their numbers
     * are Android 9's IBluetoothGatt. The native side takes this path only
     * where the feature is missing, and a stack that answers differently simply
     * fails to start, which reads as "Bluetooth unavailable" -- what it said
     * before. Only the calls are ours: the Bluetooth stack still lays out the
     * advertisement and checks every permission, the location one included,
     * as it does for the framework's own path. */
    public static final class Direct {
        private Direct() {}

        private static final String GATT = "android.bluetooth.IBluetoothGatt";
        private static final String ADV_CB = "android.bluetooth.le.IAdvertisingSetCallback";
        private static final String SCAN_CB = "android.bluetooth.le.IScannerCallback";
        private static final int START_ADVERTISING_SET = 9;
        private static final int STOP_ADVERTISING_SET = 10;
        private static final int REGISTER_SCANNER = 2;
        private static final int UNREGISTER_SCANNER = 3;
        private static final int START_SCAN = 4;
        private static final int STOP_SCAN = 7;
        private static final int ON_ADVERTISING_SET_STARTED = 1;
        private static final int ON_SCANNER_REGISTERED = 1;
        private static final int ON_SCAN_RESULT = 2;
        private static final int ON_BATCH_SCAN_RESULTS = 3;
        private static final int ON_SCAN_MANAGER_ERROR = 5;

        private static volatile IBinder gatt;
        private static String packageName;
        private static volatile CountDownLatch registered;
        private static volatile int scannerId = -1;
        private static volatile int registerStatus = -1;

        /* The stack calls back on these. Calls this does not need are
         * acknowledged and dropped. */
        private static final class Callback extends Binder {
            private final String descriptor;

            Callback(String descriptor) {
                this.descriptor = descriptor;
                attachInterface(null, descriptor);
            }

            @Override
            protected boolean onTransact(int code, Parcel data, Parcel reply, int flags)
                    throws RemoteException {
                if (code < FIRST_CALL_TRANSACTION || code > LAST_CALL_TRANSACTION) {
                    return super.onTransact(code, data, reply, flags);
                }
                data.enforceInterface(descriptor);
                if (descriptor.equals(ADV_CB)) {
                    if (code == ON_ADVERTISING_SET_STARTED) {
                        data.readInt();                  // advertiser id
                        data.readInt();                  // tx power
                        final int status = data.readInt();
                        advertised(status == 0, status);
                    }
                } else if (code == ON_SCANNER_REGISTERED) {
                    registerStatus = data.readInt();
                    scannerId = data.readInt();
                    CountDownLatch l = registered;
                    if (l != null) l.countDown();
                } else if (code == ON_SCAN_RESULT) {
                    if (data.readInt() != 0) deliver(ScanResult.CREATOR.createFromParcel(data));
                } else if (code == ON_BATCH_SCAN_RESULTS) {
                    List<ScanResult> results = data.createTypedArrayList(ScanResult.CREATOR);
                    if (results != null) for (ScanResult r : results) deliver(r);
                } else if (code == ON_SCAN_MANAGER_ERROR) {
                    scanFailed(data.readInt());
                }
                return true;
            }
        }

        private static final Callback advertiseCallback = new Callback(ADV_CB);
        private static final Callback scanCallback = new Callback(SCAN_CB);

        public static boolean bound() {
            IBinder g = gatt;
            return g != null && g.isBinderAlive();
        }

        /* Ask to bind to the stack's GattService, without waiting: Android
         * answers on the activity's main thread, which at start-up is itself
         * waiting on the firmware's thread, so the native side pumps the
         * activity's events until bound() says yes. */
        public static boolean connect(Context context) {
            if (bound()) return true;
            packageName = context.getPackageName();
            Intent intent = new Intent(GATT);
            intent.setComponent(new ComponentName("com.android.bluetooth",
                                                  "com.android.bluetooth.gatt.GattService"));
            ServiceConnection connection = new ServiceConnection() {
                @Override
                public void onServiceConnected(ComponentName name, IBinder service) {
                    gatt = service;
                }

                @Override
                public void onServiceDisconnected(ComponentName name) {
                    gatt = null;
                    scannerId = -1;
                }
            };
            try {
                return context.getApplicationContext().bindService(intent, connection,
                                                                   Context.BIND_AUTO_CREATE);
            } catch (Exception e) {
                return false;
            }
        }

        /* One call, as an AIDL proxy makes it. */
        private static boolean call(int code, Parcel data) {
            IBinder g = gatt;
            Parcel reply = Parcel.obtain();
            try {
                if (g == null) return false;
                if (!g.transact(code, data, reply, 0)) {
                    Log.w("braino", "[ble] host: Bluetooth knows no call " + code);
                    return false;
                }
                reply.readException();
                return true;
            } catch (Exception e) {
                Log.w("braino", "[ble] host: Bluetooth refused call " + code + ": " + e);
                return false;
            } finally {
                reply.recycle();
                data.recycle();
            }
        }

        private static Parcel request() {
            Parcel p = Parcel.obtain();
            p.writeInterfaceToken(GATT);
            return p;
        }

        /* A legacy advertisement, which a Bluetooth 4 board can hear. The
         * answer comes back through advertised(). */
        public static boolean startAdvertising(AdvertiseData advertiseData, boolean connectable,
                                               int intervalUnits) {
            AdvertisingSetParameters parameters = new AdvertisingSetParameters.Builder()
                    .setLegacyMode(true)
                    .setConnectable(connectable)
                    .setScannable(false)
                    .setInterval(Math.max(AdvertisingSetParameters.INTERVAL_MIN, intervalUnits))
                    .setTxPowerLevel(AdvertisingSetParameters.TX_POWER_MEDIUM)
                    .build();
            Parcel p = request();
            p.writeInt(1);
            parameters.writeToParcel(p, 0);
            p.writeInt(1);
            advertiseData.writeToParcel(p, 0);
            p.writeInt(0);                       // no scan response
            p.writeInt(0);                       // no periodic parameters
            p.writeInt(0);                       // no periodic data
            p.writeInt(0);                       // duration: until stopped
            p.writeInt(0);                       // no event limit
            p.writeStrongBinder(advertiseCallback);
            return call(START_ADVERTISING_SET, p);
        }

        public static void stopAdvertising() {
            Parcel p = request();
            p.writeStrongBinder(advertiseCallback);
            call(STOP_ADVERTISING_SET, p);
        }

        /* Register a scanner, wait for its id, and start it. */
        public static boolean startScan(ScanSettings settings) {
            if (scannerId < 0) {
                registered = new CountDownLatch(1);
                registerStatus = -1;
                Parcel p = request();
                p.writeStrongBinder(scanCallback);
                p.writeInt(0);                   // no WorkSource
                if (!call(REGISTER_SCANNER, p)) return false;
                try {
                    registered.await(2, TimeUnit.SECONDS);
                } catch (InterruptedException e) {
                    return false;
                }
                if (registerStatus != 0 || scannerId < 0) {
                    scannerId = -1;
                    return false;
                }
            }
            Parcel p = request();
            p.writeInt(scannerId);
            p.writeInt(1);
            settings.writeToParcel(p, 0);
            p.writeInt(-1);                      // no filters
            p.writeInt(-1);                      // no storages
            p.writeString(packageName);
            return call(START_SCAN, p);
        }

        /* Whether the stop arrived. Android keeps a scan it has paused for
         * ever if the app dies first (src/hal/HearNearby.h), so one that did
         * not arrive keeps its id and is asked for again. A service that has
         * gone took its scans with it. */
        public static boolean stopScan() {
            if (scannerId < 0 || !bound()) {
                scannerId = -1;
                return true;
            }
            Parcel p = request();
            p.writeInt(scannerId);
            if (!call(STOP_SCAN, p)) return !bound();
            p = request();
            p.writeInt(scannerId);
            call(UNREGISTER_SCANNER, p);
            scannerId = -1;
            return true;
        }
    }
}
