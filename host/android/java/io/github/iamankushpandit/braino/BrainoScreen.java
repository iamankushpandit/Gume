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
import android.content.Context;
import android.os.Build;
import android.os.PowerManager;
import android.provider.Settings;
import android.util.Log;
import android.view.DisplayCutout;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowManager;

import java.lang.reflect.Field;

/* The real screen, for host/android/src/HostScreenPowerAndroid.cpp.
 *
 * An app cannot switch the backlight off itself, so while Braino's panel
 * sleeps it hands the screen back to Android and Android switches it off,
 * exactly as it would for any idle app: the lamp goes out and the device can
 * sleep. While Braino is awake it keeps the screen on, because Braino decides
 * when its own screen goes dark (Settings -> Power).
 *
 * Window attributes belong to the activity's main thread, so both calls post
 * their change there. */
public final class BrainoScreen {
    private BrainoScreen() {}

    /* LayoutParams.userActivityTimeout: how long Android keeps this window's
     * screen on after the last touch, in place of the system's own timeout.
     * Hidden from the SDK, but it is the one way an app's window can say "off
     * now" without a permission it cannot have. Where it is missing, the
     * screen still goes off -- at the system's own timeout. */
    private static final Field TIMEOUT = timeoutField();

    private static Field timeoutField() {
        try {
            return WindowManager.LayoutParams.class.getField("userActivityTimeout");
        } catch (Throwable t) {
            return null;
        }
    }

    private static void setTimeout(WindowManager.LayoutParams lp, long ms) {
        if (TIMEOUT == null) return;
        try {
            TIMEOUT.setLong(lp, ms);
        } catch (Throwable ignored) {
        }
    }

    /* Braino's panel has gone to sleep: Android may turn the screen off. True
     * when it can do so at once, false when it waits for its own timeout. */
    public static boolean release(final Activity activity) {
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Window w = activity.getWindow();
                w.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                WindowManager.LayoutParams lp = w.getAttributes();
                /* Counted from the last touch, which was a whole idle timeout
                 * ago, so Android turns the screen off straight away (no
                 * sooner than its own minimum, a few seconds). */
                setTimeout(lp, 0);
                w.setAttributes(lp);
            }
        });
        return TIMEOUT != null;
    }

    private static boolean toldSystem;

    /* The screen's brightness while Braino is in front, 0..1: the firmware's
     * brightness setting, made the window's. Android otherwise keeps its own
     * system brightness, which drifts (adaptive brightness, the power button)
     * while Braino's slider only dimmed the picture, so the two disagreed:
     * a dim screen with the slider at the top. A window's screenBrightness
     * overrides the system's while that window is in front and needs no
     * permission.
     *
     * The window alone still left two numbers: Android's own slider, the
     * keyguard and anything else in front of Braino kept the system's level.
     * So where the app may write system settings (WRITE_SETTINGS, which
     * build.ps1 -Install grants), Braino's slider is the system's brightness
     * too, with adaptive brightness turned off -- otherwise Android moves it
     * again under the slider. Braino's leads because on a device that is
     * Braino's alone its slider is the only one anybody can reach, and it
     * keeps the firmware's floor, so nobody can set a screen too dark to
     * find the slider again. Without the permission the window does it
     * alone, as before. */
    public static void brightness(final Activity activity, final float level) {
        final float clamped = Math.max(0.01f, Math.min(1.0f, level));
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Window w = activity.getWindow();
                WindowManager.LayoutParams lp = w.getAttributes();
                lp.screenBrightness = clamped;
                w.setAttributes(lp);
                writeSystem(activity, clamped);
            }
        });
    }

    /* Whether brightness() reaches the system's brightness as well as the
     * window's: whether Android lets Braino write system settings. Settings
     * says so beside the slider where it does not (LevelReach). */
    public static boolean systemBrightness(Activity activity) {
        try {
            return Settings.System.canWrite(activity);
        } catch (RuntimeException refused) {
            return false;
        }
    }

    private static void writeSystem(Activity activity, float level) {
        String said;
        try {
            if (!Settings.System.canWrite(activity)) {
                said = "the window's only; the system's needs WRITE_SETTINGS";
            } else {
                android.content.ContentResolver r = activity.getContentResolver();
                Settings.System.putInt(r, Settings.System.SCREEN_BRIGHTNESS_MODE,
                        Settings.System.SCREEN_BRIGHTNESS_MODE_MANUAL);
                Settings.System.putInt(r, Settings.System.SCREEN_BRIGHTNESS,
                        Math.round(level * 255.0f));
                said = "the system's brightness too";
            }
        } catch (RuntimeException refused) {
            said = "the window's only; the system refused (" + refused.getClass().getSimpleName() + ")";
        }
        if (!toldSystem) {
            toldSystem = true;
            Log.i("braino", "[display] host: brightness is " + said);
        }
    }

    /* How much of each edge of the window the system keeps for itself --
     * the navigation buttons, the accessibility button beside them, the
     * camera cutout -- in window pixels: {left, top, right, bottom}. A phone
     * draws its three buttons over the bottom of a full-screen window, so
     * Braino lays its panel out inside what is left (HostPlatformAndroid.cpp).
     * Null until the window has been laid out and Android can say. */
    public static int[] insets(Activity activity) {
        try {
            View decor = activity.getWindow().getDecorView();
            WindowInsets wi = decor.getRootWindowInsets();
            if (wi == null) return null;
            int[] r = {
                Math.max(wi.getSystemWindowInsetLeft(), wi.getStableInsetLeft()),
                Math.max(wi.getSystemWindowInsetTop(), wi.getStableInsetTop()),
                Math.max(wi.getSystemWindowInsetRight(), wi.getStableInsetRight()),
                Math.max(wi.getSystemWindowInsetBottom(), wi.getStableInsetBottom()),
            };
            if (Build.VERSION.SDK_INT >= 28 && wi.getDisplayCutout() != null) {
                DisplayCutout c = wi.getDisplayCutout();
                r[0] = Math.max(r[0], c.getSafeInsetLeft());
                r[1] = Math.max(r[1], c.getSafeInsetTop());
                r[2] = Math.max(r[2], c.getSafeInsetRight());
                r[3] = Math.max(r[3], c.getSafeInsetBottom());
            }
            /* The status bar is hidden (the window is full screen), so the
             * top is not Android's unless a cutout is there. */
            if (Build.VERSION.SDK_INT < 28 || wi.getDisplayCutout() == null
                    || wi.getDisplayCutout().getSafeInsetTop() == 0) {
                r[1] = 0;
            }
            return r;
        } catch (Throwable t) {
            return null;
        }
    }

    /* The window's size in its own pixels -- the decor view's, which is the
     * whole window and the space a touch is reported in -- or null until it
     * has been laid out. NativeActivity reports only its content view, which
     * a phone's navigation bar can make smaller (AndroidWindowFit.h). */
    public static int[] windowSize(Activity activity) {
        try {
            View decor = activity.getWindow().getDecorView();
            int w = decor.getWidth();
            int h = decor.getHeight();
            if (w <= 0 || h <= 0) return null;
            return new int[] {w, h};
        } catch (Throwable t) {
            return null;
        }
    }

    private static PowerManager power;

    /* Whether Android has the screen on. Asked while Braino sleeps, to see
     * the power button or a tap turn it back on. Not focus: the keyguard
     * takes the focus and hands it back while the screen is still off. */
    public static boolean interactive(Activity activity) {
        if (power == null) power = (PowerManager) activity.getSystemService(Context.POWER_SERVICE);
        return power == null || power.isInteractive();
    }

    /* Braino's panel is awake: the screen stays on, and is turned back on if
     * Android had switched it off -- a Nearby poke wakes the console without
     * anyone touching it. */
    @SuppressWarnings("deprecation")
    public static void hold(final Activity activity) {
        if (!interactive(activity)) {
            /* Brief: the window's own keep-screen-on flag holds it after. */
            power.newWakeLock(PowerManager.SCREEN_BRIGHT_WAKE_LOCK
                                   | PowerManager.ACQUIRE_CAUSES_WAKEUP,
                           "braino:wake").acquire(2000);
        }
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Window w = activity.getWindow();
                WindowManager.LayoutParams lp = w.getAttributes();
                setTimeout(lp, -1);
                w.setAttributes(lp);
                w.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            }
        });
    }
}
