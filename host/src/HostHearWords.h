// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the screens say when Android will not let Braino listen for other
 * consoles (src/hal/HearNearby.h). Only Android does that, so the words are
 * here, in a file the translation catalogue gives to the Linux and Android
 * tables alone (tools/lang_catalog.py), and no board carries their bytes.
 * Each is a Lang::key(), translated by whoever draws it. */

#include "hal/HearNearby.h"
#include "ui/Lang.h"

namespace HostHearWords {

inline const char* of(HearNearby::Words w, HearNearby::Can can) {
    using C = HearNearby::Can;
    using W = HearNearby::Words;
    if (w == W::About) return Lang::key("Android wants location on before an app may listen. Braino never reads where you are.");
    if (can == C::Hear) return "";
    const bool permission = can == C::NoPermission;
    switch (w) {
        case W::Short:
            return permission ? Lang::key("No, not allowed yet") : Lang::key("No, location is off");
        case W::Line:
            return permission ? Lang::key("Not listening: not allowed yet.") : Lang::key("Not listening: location is off.");
        case W::Why:
            if (permission) return Lang::key("Android needs you to allow location before an app may listen for other consoles.");
            return can == C::MissingKind
                ? Lang::key("Android's location is set to a kind this device does not have. An app may listen for other consoles once location is on.")
                : Lang::key("Android needs its location switched on before an app may listen for other consoles.");
        case W::Never:
            return Lang::key("Braino never reads where you are.");
        case W::Admin:
            return Lang::key("The administrator can put this right in Settings.");
        case W::Button:
            return permission ? Lang::key("Allow listening") : Lang::key("Location settings");
        case W::About:
            break;
    }
    return "";
}

}   // namespace HostHearWords
