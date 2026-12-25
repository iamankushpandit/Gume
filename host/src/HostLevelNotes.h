// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The sentences Settings draws in place of "Brightness" and "Volume" where
 * the slider does not reach the whole device (src/hal/LevelReach.h). Only
 * Android says them, so they are here, in a file the translation catalogue
 * gives to the Linux and Android tables alone (tools/lang_catalog.py), and
 * no board carries their bytes.
 *
 * Each names, in the words Android's own Settings uses, what would make the
 * slider the device's. They are drawn at Caption across a panel at least
 * 427 wide (AndroidWindowFit's short side of 320, at 4:3), beside the
 * slider's percentage. */

#include "ui/Lang.h"

namespace HostLevelNotes {

inline const char* brightness() {
    return Lang::key("Brightness: Braino's screen only. Allow Modify system settings");
}

inline const char* volume() {
    return Lang::key("Volume: Braino's sound only. This device's volume is fixed");
}

}  // namespace HostLevelNotes
