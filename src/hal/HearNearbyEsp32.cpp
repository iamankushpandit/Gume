// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to HearNearby: the radio is the firmware's, and
 * nothing stands between it and what is on the air. */

#include "HearNearby.h"

HearNearby::Can HearNearby::now() { return Can::Hear; }
bool HearNearby::mayListenNow() { return true; }
const char* HearNearby::words(Words) { return ""; }
void HearNearby::switchedOn() {}
void HearNearby::fix() {}
