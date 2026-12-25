// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to RadioDuty: the station stays joined while the
 * panel is awake, as it always has. Sleep stops it (SleepPower). */

#include "RadioDuty.h"

namespace RadioDuty {

bool stationOnDemand() { return false; }

}  // namespace RadioDuty
