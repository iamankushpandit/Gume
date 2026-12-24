// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether a Wi-Fi network is saved in the console's settings: the one
 * question the hotspot asks of them (HotspotPolicy::Inputs::saved). Read
 * from the firmware's own store, as HostLed reads whether the LED is on, and
 * only for being there: the name itself is sealed, and is never copied,
 * logged or compared here. */

#include <Preferences.h>

namespace HostSavedWifi {

inline bool any() {
    Preferences prefs;
    if (!prefs.begin("cydkids", true)) return false;
    const bool saved = prefs.isKey("wifiSsid") && prefs.getString("wifiSsid", "").length() > 0;
    prefs.end();
    return saved;
}

}   // namespace HostSavedWifi
