// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Linux host's answer to ScreenPin (src/hal/ScreenPin.h): nothing to
 * pin. On a card image Braino is the whole device already, and on a PC it is
 * a window, which is the desktop's to manage. The Android build replaces this
 * file with host/android/src/HostScreenPinAndroid.cpp. */

#include "hal/ScreenPin.h"

bool ScreenPin::available() { return false; }
bool ScreenPin::owned() { return false; }
void ScreenPin::pin(bool) {}
bool ScreenPin::pinned() { return false; }
bool ScreenPin::giveBack() { return false; }
const char* ScreenPin::words(Words) { return ""; }
