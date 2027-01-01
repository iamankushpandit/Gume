// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The PC and handheld build's answer to SleepPower: nothing to do here,
 * except on a device whose Wi-Fi is on demand (below).
 *
 * HostSleep follows the panel's Sleep In and Sleep Out and already takes three
 * of the four cores and the OS's Wi-Fi interface down (HostSleep.cpp), which
 * is the Linux way of doing what SleepPowerEsp32.cpp does on a board. Doing it
 * a second time from here would fight it. Answering false from stopStation()
 * leaves Board's network state machine exactly as it was before SleepPower
 * existed. */

#include "hal/SleepPower.h"

#include "HostAnswerAs.h"
#include "HostWifiOs.h"
#include "hal/RadioDuty.h"

namespace SleepPower {

void lowerClock() {}
void restoreClock() {}

/* On a device whose station is on demand (RadioDuty, the Raspberry Pi Zero W
 * and Zero 2 W) Board stops and starts the station itself, asleep or awake,
 * and HostSleep leaves the radio to it (HostSleep.cpp). The interface goes
 * down and comes back up exactly as it does for sleep
 * (HostWifiOs::sleepRadio()), which leaves it alone while it is kept up for
 * phones -- on a Pi, from when it is on a network. */
bool stopStation() {
    if (!RadioDuty::stationOnDemand()) return false;
    HostWifiOs::sleepRadio(true);
    return true;
}

/* The interface is down and that is all of it: an operating system keeps its
 * driver, and joins again by itself. */
void giveBackStation() {}
bool stationDriverHeld() { return true; }
void waitForRadio() {}
bool joinNeedsAskingAgain() { return false; }
uint32_t joinsRefused() { return 0; }

bool startStation() {
    if (!RadioDuty::stationOnDemand()) return false;
    HostWifiOs::sleepRadio(false);
    return true;
}

/* Never here. stopStation() answers false except where the station is on
 * demand, and there Board::tickRadioDuty() starts it again whenever the
 * clock is due, card game or not: a game from a card makes nothing wait
 * but the update check, which waits on every platform (UpdateGate.h). A test build can be
 * told to answer as a board, for the words About shows there. */
bool stationRestsForCardGames() { return HostAnswerAs::board(); }

}  // namespace SleepPower
