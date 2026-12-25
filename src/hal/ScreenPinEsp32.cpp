// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to ScreenPin: there is nothing to pin. Braino is
 * the whole firmware, and no other program is on the board to leave it for. */

#include "ScreenPin.h"

bool ScreenPin::available() { return false; }
bool ScreenPin::owned() { return false; }
void ScreenPin::pin(bool) {}
bool ScreenPin::pinned() { return false; }
bool ScreenPin::giveBack() { return false; }
const char* ScreenPin::words(Words) { return ""; }
