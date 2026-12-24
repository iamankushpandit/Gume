// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the setup and Settings say about keeping a tablet on Braino
 * (src/hal/ScreenPin.h). Only Android keeps a tablet on Braino, so the
 * words are here, in a file the translation catalogue gives to the Linux and
 * Android tables alone (tools/lang_catalog.py), and no board carries their
 * bytes: on a board ScreenPin::words() answers "" and the step is never
 * asked. Each is a Lang::key(), translated by whoever draws it. */

#include "hal/ScreenPin.h"
#include "ui/Lang.h"

namespace HostKioskWords {

inline const char* of(ScreenPin::Words w) {
    using W = ScreenPin::Words;
    switch (w) {
        case W::Heading:       return Lang::key("Keep on Braino");
        case W::Question:      return Lang::key("Keep this tablet on Braino?");
        case W::WhatYesDoes:   return Lang::key("Yes pins Braino to the screen, so other apps are not opened by mistake. Android asks first, at every start.");
        case W::WayOut:        return Lang::key("Android's own way out of a pinned screen still works. Settings can change this later.");
        case W::KeptYes:       return Lang::key("Keep on Braino: Yes");
        case W::KeptNo:        return Lang::key("Keep on Braino: No");
        case W::GiveBack:      return Lang::key("Give the tablet back to Android");
        case W::GiveBackAgain: return Lang::key("Tap again to give it back");
    }
    return "";
}

}   // namespace HostKioskWords
