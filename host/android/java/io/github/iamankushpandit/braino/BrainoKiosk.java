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
import android.app.ActivityManager;
import android.app.admin.DevicePolicyManager;
import android.app.role.RoleManager;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.os.Build;
import android.provider.Settings;
import android.util.Log;

import java.io.File;

/* Keeping the tablet on Braino, for host/android/src/HostScreenPinAndroid.cpp
 * (src/hal/ScreenPin.h). docs/ANDROID-KIOSK.md is the owner's guide.
 *
 * Three things, all Android's own and none of them a permission:
 *
 *   The home screen. Braino's manifest offers it as one; offerHome() asks
 *   the person, once, to choose it, where Android has not chosen it already.
 *
 *   Screen pinning. pin(true) calls startLockTask(). For an app that is not
 *   the device owner Android asks the person in its own words, every time,
 *   and its own gesture still leaves.
 *
 *   The device owner. Made over a cable (`dpm set-device-owner`), never from
 *   here. Then pin(true) allows Braino's own package first, so Android asks
 *   nothing and no gesture leaves, and keeps Braino the home screen for good.
 *   giveBack() undoes all of it, the device owner too.
 *
 * startLockTask() is only taken while the activity is in front, so a pin
 * asked for before then waits for BrainoActivity.onResume(). It is tried once
 * per pin(true): a person who said no to Android's question is not asked
 * again until Braino asks again.
 *
 * Compiled against android-36 with a minimum of API 24 (build.ps1): every
 * newer call is behind a version check, and RoleManager is in a class of its
 * own so that older Androids never load it. */
public final class BrainoKiosk {
    private BrainoKiosk() {}

    private static final String TAG = "braino";
    /* In the app's own folder, beside nothing else: it says only that the
     * home screen was offered once. */
    private static final String HOME_OFFERED = "home-offered";

    private static volatile boolean wanted;
    private static volatile boolean resumed;

    private static ComponentName admin(Context c) {
        return new ComponentName(c, BrainoAdmin.class);
    }

    private static DevicePolicyManager policy(Context c) {
        return (DevicePolicyManager) c.getSystemService(Context.DEVICE_POLICY_SERVICE);
    }

    /* Whether Braino is the device owner. */
    static boolean owned(Activity a) {
        DevicePolicyManager dpm = policy(a);
        return dpm != null && dpm.isDeviceOwnerApp(a.getPackageName());
    }

    /* Whether the screen is pinned or locked to Braino now. */
    static boolean pinned(Activity a) {
        ActivityManager am = (ActivityManager) a.getSystemService(Context.ACTIVITY_SERVICE);
        return am != null && am.getLockTaskModeState() != ActivityManager.LOCK_TASK_MODE_NONE;
    }

    static void pin(final Activity a, boolean on) {
        if (!on) {
            wanted = false;
            a.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    try {
                        a.stopLockTask();
                    } catch (Throwable t) {
                        Log.i(TAG, "[kiosk] android: not pinned");
                    }
                }
            });
            return;
        }
        wanted = true;
        if (resumed) {
            a.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    startIfWanted(a);
                }
            });
        }
    }

    /* From BrainoActivity, on the main thread. */
    static void onResume(Activity a) {
        resumed = true;
        startIfWanted(a);
    }

    static void onPause() {
        resumed = false;
    }

    private static void startIfWanted(Activity a) {
        if (!wanted) return;
        wanted = false;
        if (pinned(a)) return;
        if (owned(a)) keepAsOwner(a);
        /* Android 7's own question looks the app up among the recent ones,
         * where the home app never is, and System UI crashes on it (seen on a
         * Galaxy Tab A, 7.1.1). Home leads to Braino there anyway. */
        else if (Build.VERSION.SDK_INT < 28 && isHome(a)) {
            Log.i(TAG, "[kiosk] android: not pinned, Braino is the home app and this Android cannot pin that");
            return;
        }
        try {
            a.startLockTask();
            Log.i(TAG, owned(a) ? "[kiosk] android: locked to Braino (device owner)"
                                : "[kiosk] android: asked Android to pin Braino");
        } catch (Throwable t) {
            Log.w(TAG, "[kiosk] android: Android refused to pin: " + t);
        }
    }

    /* As the device owner: Braino's package may lock the screen with no
     * question, and Braino is the home screen whatever is chosen later.
     * The default lock task features are kept, so the power menu still
     * works and the tablet can still be turned off. */
    private static void keepAsOwner(Activity a) {
        DevicePolicyManager dpm = policy(a);
        ComponentName who = admin(a);
        try {
            dpm.setLockTaskPackages(who, new String[] {a.getPackageName()});
            IntentFilter home = new IntentFilter(Intent.ACTION_MAIN);
            home.addCategory(Intent.CATEGORY_HOME);
            home.addCategory(Intent.CATEGORY_DEFAULT);
            dpm.addPersistentPreferredActivity(who, home,
                    new ComponentName(a, BrainoActivity.class));
        } catch (Throwable t) {
            Log.w(TAG, "[kiosk] android: could not keep Braino as the owner: " + t);
        }
    }

    /* Stop being the device owner, so the tablet is Android's again with no
     * reset. The caller has stored No already. The owner is cleared before
     * anything touches the lock: on Android 7 to 9 taking Braino's package
     * off the lock task list while the screen is locked may close Braino,
     * and a Braino closed there would still be the owner. Clearing the owner
     * takes its policies with it; the list is emptied after only in case one
     * is left, which Android refuses once Braino is not the owner, and
     * stopLockTask() follows on the main thread. */
    static boolean giveBack(final Activity a) {
        if (!owned(a)) return false;
        DevicePolicyManager dpm = policy(a);
        ComponentName who = admin(a);
        wanted = false;
        try {
            dpm.clearPackagePersistentPreferredActivities(who, a.getPackageName());
            dpm.clearDeviceOwnerApp(a.getPackageName());
        } catch (Throwable t) {
            Log.w(TAG, "[kiosk] android: could not give the tablet back: " + t);
            return false;
        }
        try {
            dpm.setLockTaskPackages(who, new String[0]);
        } catch (Throwable ignored) {
            // Not the owner any more, as intended.
        }
        a.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    a.stopLockTask();
                } catch (Throwable ignored) {
                }
            }
        });
        Log.i(TAG, "[kiosk] android: no longer the device owner");
        return true;
    }

    /* Whether Android opens Braino for Home now. */
    private static boolean isHome(Activity a) {
        Intent home = new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME);
        ResolveInfo r = a.getPackageManager().resolveActivity(home, PackageManager.MATCH_DEFAULT_ONLY);
        return r != null && r.activityInfo != null
                && a.getPackageName().equals(r.activityInfo.packageName);
    }

    /* Once in Braino's life on this tablet, at its first start: if Android
     * does not open Braino for Home already, ask the person to choose it,
     * with Android's own question -- the role dialog from Android 10, the
     * page of home apps before that. Nothing is chosen for them. Called from
     * BrainoActivity.onCreate(), so it comes before any pinning, which would
     * keep that page from opening. */
    static void offerHome(Activity a) {
        File mark = new File(a.getFilesDir(), HOME_OFFERED);
        if (mark.exists()) return;
        try {
            mark.createNewFile();
        } catch (Throwable t) {
            return;   // Nowhere to remember it: never ask at every start.
        }
        if (owned(a) || isHome(a)) return;
        if (Build.VERSION.SDK_INT >= 29 && Roles.ask(a)) return;
        Intent[] pages = {
                new Intent(Settings.ACTION_HOME_SETTINGS),
                new Intent(Settings.ACTION_MANAGE_DEFAULT_APPS_SETTINGS),
                new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME),
        };
        for (Intent page : pages) {
            if (page.resolveActivity(a.getPackageManager()) == null) continue;
            try {
                a.startActivity(page);
                Log.i(TAG, "[kiosk] android: offered the home screen (" + page.getAction() + ")");
                return;
            } catch (Throwable ignored) {
            }
        }
        Log.i(TAG, "[kiosk] android: no page to choose the home screen on");
    }

    /* Android 10 and later only; never loaded before. */
    private static final class Roles {
        static boolean ask(Activity a) {
            try {
                RoleManager roles = a.getSystemService(RoleManager.class);
                if (roles == null || !roles.isRoleAvailable(RoleManager.ROLE_HOME)) return false;
                if (roles.isRoleHeld(RoleManager.ROLE_HOME)) return true;
                a.startActivityForResult(roles.createRequestRoleIntent(RoleManager.ROLE_HOME), 0);
                Log.i(TAG, "[kiosk] android: asked to be the home app");
                return true;
            } catch (Throwable t) {
                return false;
            }
        }
    }
}
