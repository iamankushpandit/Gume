// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* WHERE THE WI-FI STATION IS ON DEMAND, IT IS UP ONLY FOR ITS WORK.
 *
 * RadioDuty.h says where (the Raspberry Pi Zero W and Zero 2 W, on a
 * television, with no clock of their own) and why. This is when. The work is
 * exactly what the station was always for -- the time at start-up, the resync
 * on the owner's cadence, the daily update check -- plus any screen holding
 * it up for itself (Wi-Fi's scan and join). With none of that due and the
 * station up for RadioDuty::MIN_UP_MS, it is stopped; when any of it falls
 * due, it is started again, and the time-sync state machine joins as it does
 * after a wake.
 *
 * It reuses the station rest the panel's sleep already has
 * (restWifi() / wakeWifi()): one record of who wants it away, one
 * way down and one way up, and tickTimeSync() already sits still while it is
 * set. While the panel sleeps the rule is the same; the runtime leaves
 * the radio to this on such a device rather than wake it with the panel.
 *
 * A station that cannot finish its work -- no network in range, a password
 * that changed -- is stopped after RadioDuty::MAX_UP_MS and tried again
 * RETRY_AFTER_MS later, so a box on a shelf does not search all day. */

#include "Board.h"
#include "RadioDuty.h"

bool Board::radioWorkDue(uint32_t nowMs) {
    if (wifiHolds_ > 0) return true;
    if (!hasWifiCredentials()) return false;
    if (ntpEnabled()) {
        if (timeSyncState_ != TimeSyncState::Synced) return true;
        if (nowMs - lastResyncMs_ >= ntpResyncIntervalMs()) return true;
    }
    return updateCheckWanted();
}

void Board::tickRadioDuty() {
    if (!RadioDuty::stationOnDemand()) return;
    const uint32_t now = millis();
    const bool due = radioWorkDue(now);

    if (wifiResting()) {
        if (!due) return;
        if (wifiHolds_ == 0 && radioRetryAtMs_ != 0 &&
            static_cast<int32_t>(now - radioRetryAtMs_) < 0) {
            return;
        }
        radioRetryAtMs_ = 0;
        Serial.println(wifiHolds_ > 0 ? "[radio] held up by a screen: starting the station"
                                      : "[radio] network work due: starting the station");
        wakeWifi(WifiAway::Any);
        radioUpSinceMs_ = now;
        return;
    }

    /* The first frame after start-up: the OS brought the station up. */
    if (radioUpSinceMs_ == 0) radioUpSinceMs_ = now;
    if (wifiHolds_ > 0) return;
    const uint32_t up = now - radioUpSinceMs_;
    if (due) {
        if (up < RadioDuty::MAX_UP_MS) return;
        radioRetryAtMs_ = now + RadioDuty::RETRY_AFTER_MS;
        Serial.printf("[radio] network work not done after %lu s: stopping, again in %lu min\n",
                      static_cast<unsigned long>(up / 1000UL),
                      static_cast<unsigned long>(RadioDuty::RETRY_AFTER_MS / 60000UL));
    } else {
        if (hasWifiCredentials() && up < RadioDuty::MIN_UP_MS) return;
        Serial.println(hasWifiCredentials() ? "[radio] network work done: stopping the station"
                                            : "[radio] no network saved: the station stays off");
    }
    restWifi(WifiAway::Duty);
}

void Board::holdWifi(bool on) {
    if (on) {
        if (wifiHolds_ < 255) ++wifiHolds_;
        /* At once rather than at the next tick: the screen holding it is
         * about to scan. */
        if (wifiResting() && RadioDuty::stationOnDemand()) {
            Serial.println("[radio] held up by a screen: starting the station");
            radioRetryAtMs_ = 0;
            wakeWifi(WifiAway::Any);
            radioUpSinceMs_ = millis();
        }
    } else if (wifiHolds_ > 0) {
        --wifiHolds_;
    }
}
