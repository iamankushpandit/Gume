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
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.storage.StorageManager;
import android.os.storage.StorageVolume;

import java.io.File;
import java.lang.reflect.Method;

/* The removable volumes, for host/android/src/HostCardFoldersAndroid.cpp:
 * where a card's games can be.
 *
 * A tablet with a microSD slot, or a USB stick on its port, has a removable
 * volume while a card or stick is in; a device with neither has none, and
 * then Braino has no card games -- which is how "this tablet has no slot" is
 * decided, from the device and not from a list of models. Android mounts the
 * volume, never Braino.
 *
 * watch() answers with the volumes mounted now and registers a receiver for
 * Android's media broadcasts; every one of them sends the list again through
 * cardsChanged(), on the main thread. A volume is a root path, one a line:
 * the native side adds "/apps" and keeps no other part of it.
 *
 * After the root, a tab and Braino's own folder on that volume,
 * Android/data/<package>, when Android gives it one. Since Android 4.4 an
 * app may write on a removable volume only there, so that is where a card
 * game's saves go on a tablet (HostCardFolders::savesRoot()): still on the
 * card, but not in the card's own apps/<id>/saves/, which other consoles
 * read, and Android deletes it when Braino is uninstalled. The folder is
 * Android's answer (getExternalFilesDirs()), its package Android's
 * (getPackageName()); nothing here names either. A volume with no such
 * folder is sent alone, and its games then play and save nothing. */
public final class BrainoCards {
    private BrainoCards() {}

    /* Bound by HostCardFoldersAndroid.cpp with RegisterNatives. */
    static native void cardsChanged(String roots);

    private static BroadcastReceiver receiver;

    /* Once, from the firmware's thread. Registering a receiver may be done
     * from any thread; its broadcasts arrive on the main thread. */
    public static synchronized String watch(final Activity activity) {
        final Context context = activity.getApplicationContext();
        if (receiver == null) {
            receiver = new BroadcastReceiver() {
                @Override
                public void onReceive(Context c, Intent intent) {
                    /* On an eject or a pull the volume may still read as
                     * mounted for a moment: leave out the one this is about. */
                    String gone = null;
                    final String action = intent.getAction();
                    if (!Intent.ACTION_MEDIA_MOUNTED.equals(action)) {
                        final Uri data = intent.getData();
                        if (data != null) gone = data.getPath();
                    }
                    cardsChanged(roots(context, gone));
                }
            };
            final IntentFilter filter = new IntentFilter();
            filter.addAction(Intent.ACTION_MEDIA_MOUNTED);
            filter.addAction(Intent.ACTION_MEDIA_UNMOUNTED);
            filter.addAction(Intent.ACTION_MEDIA_EJECT);
            filter.addAction(Intent.ACTION_MEDIA_REMOVED);
            filter.addAction(Intent.ACTION_MEDIA_BAD_REMOVAL);
            filter.addDataScheme("file");
            context.registerReceiver(receiver, filter);
        }
        return roots(context, null);
    }

    /* Each removable volume that is mounted, but `gone`. */
    static String roots(Context context, String gone) {
        final StringBuilder out = new StringBuilder();
        final StorageManager sm = (StorageManager) context.getSystemService(Context.STORAGE_SERVICE);
        if (sm == null) return "";
        final File[] own = ownFolders(context);
        for (StorageVolume v : sm.getStorageVolumes()) {
            if (!v.isRemovable()) continue;
            final String state = v.getState();
            if (!Environment.MEDIA_MOUNTED.equals(state)
                    && !Environment.MEDIA_MOUNTED_READ_ONLY.equals(state)) continue;
            final File dir = directory(v);
            if (dir == null) continue;
            final String path = dir.getAbsolutePath();
            if (path.equals(gone)) continue;
            out.append(path);
            final String mine = ownFolderOn(path, own, context.getPackageName());
            if (mine != null) out.append('\t').append(mine);
            out.append('\n');
        }
        return out.toString();
    }

    /* Braino's own folder on every volume Android will give it one on:
     * <volume>/Android/data/<package>/files, which Android creates. An entry
     * is null for a volume it cannot give one on just now. */
    private static File[] ownFolders(Context context) {
        try {
            final File[] dirs = context.getExternalFilesDirs(null);
            return dirs != null ? dirs : new File[0];
        } catch (Throwable ignored) {
            return new File[0];
        }
    }

    /* Of `own`, the one on the volume at `root`, as the folder above its
     * files/: <root>/Android/data/<package>. Null when there is none, so a
     * card's saves never go anywhere but onto that card. */
    private static String ownFolderOn(String root, File[] own, String pkg) {
        final String expected = root + "/Android/data/" + pkg;
        for (File f : own) {
            if (f == null) continue;
            final File parent = f.getAbsoluteFile().getParentFile();
            if (parent != null && parent.getPath().equals(expected)) return expected;
        }
        return null;
    }

    /* Where a volume is mounted. Public from Android 11; before that the
     * method every version has had is hidden from the SDK, and is asked by
     * name. Where neither answers, the volume is passed over. */
    private static File directory(StorageVolume v) {
        if (Build.VERSION.SDK_INT >= 30) return v.getDirectory();
        try {
            final Method m = StorageVolume.class.getMethod("getPathFile");
            final Object f = m.invoke(v);
            if (f instanceof File) return (File) f;
        } catch (Throwable ignored) {
        }
        try {
            final Method m = StorageVolume.class.getMethod("getPath");
            final Object p = m.invoke(v);
            if (p instanceof String) return new File((String) p);
        } catch (Throwable ignored) {
        }
        return null;
    }
}
