// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether the Wi-Fi station stays joined, or is started only for the
 * firmware's own network work.
 *
 * The ESP32 boards and the handheld keep the station joined while the panel
 * is awake (RadioDutyEsp32.cpp answers no). A device that is plugged into a
 * television and has no clock of its own -- the Raspberry Pi Zero W and Zero
 * 2 W -- is offline by default instead: the station is started to set the
 * clock at start-up, for the resync on the owner's cadence (six hours unless
 * changed in Settings), and for the daily update check, and stopped again
 * once that work is done. Board::tickRadioDuty() decides when; SleepPower's
 * stopStation()/startStation() do it, as they do while the panel sleeps. On
 * those two the platform leaves up a station that phones reach the console
 * over, whatever is decided here (HostWifiOs::keepStationUp()).
 *
 * Nothing new is sent. The station is up for exactly the work it was up for
 * before -- the same four outbound flows -- and for less of the day.
 *
 * One .cpp per platform: hal/RadioDutyEsp32.cpp, host/src/HostRadioDuty.cpp
 * (which asks the device's profile, host/consoles/). */

#include <stdint.h>

namespace RadioDuty {

/* True where the station is to be stopped whenever no work needs it. */
bool stationOnDemand();

/* How long the station stays up after a start before it may be stopped
 * again, so SNTP's answer and the update check's request have time to
 * complete. Longer than the time sync's own connect timeout. */
constexpr uint32_t MIN_UP_MS = 45UL * 1000UL;

/* The longest the station stays up when the work keeps failing (no network
 * in range, a wrong password), and how long it then rests before trying
 * again. A box on a shelf must not leave its radio on all day searching. */
constexpr uint32_t MAX_UP_MS = 3UL * 60UL * 1000UL;
constexpr uint32_t RETRY_AFTER_MS = 15UL * 60UL * 1000UL;

}  // namespace RadioDuty
