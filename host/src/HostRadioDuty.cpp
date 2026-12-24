// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to RadioDuty (src/hal/RadioDuty.h): what the device's
 * profile says (`wifi = on-demand` in host/consoles/<device>.conf). A PC has
 * no profile and keeps the station joined, which on a desktop means leaving
 * the computer's own Wi-Fi alone. */

#include "hal/RadioDuty.h"

#include "HostConsole.h"

namespace RadioDuty {

bool stationOnDemand() { return HostConsole::detect().wifi == HostConsole::Wifi::OnDemand; }

}  // namespace RadioDuty
