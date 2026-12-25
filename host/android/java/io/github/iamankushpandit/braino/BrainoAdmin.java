// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

package io.github.iamankushpandit.braino;

import android.app.admin.DeviceAdminReceiver;

/* What `adb shell dpm set-device-owner io.github.iamankushpandit.braino/.BrainoAdmin`
 * names. It asks for no policy (res/xml/device_admin.xml lists none) and does
 * nothing when told anything: being the device owner is what lets
 * BrainoKiosk lock the screen with no question, and that is all Braino uses
 * it for. docs/ANDROID-KIOSK.md says how to make it the owner and how to undo
 * it. */
public final class BrainoAdmin extends DeviceAdminReceiver {
}
