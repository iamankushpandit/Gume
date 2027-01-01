// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the device gives up while the panel sleeps, on top of the panel.
 *
 * Panel sleep (Board::displaySleep()) used to be all of it: the backlight and
 * the panel went dark and the rest of the device carried on exactly as if
 * somebody were playing -- the processor at full clock, polling a touch ten
 * times a second, and the Wi-Fi station associated with the router all
 * night. An E32R40T with a 3000 mAh pack went from full to about a tenth
 * overnight that way.
 *
 * Same shape as SystemSuspend: one .cpp per platform. The ESP32 boards lower
 * the processor clock and stop the station (SleepPowerEsp32.cpp). The PC and
 * handheld build answers no to both (host/src/HostSleepPower.cpp), because
 * HostSleep already takes the OS's own cores and Wi-Fi interface down when the
 * panel sleeps, and doing it twice would fight it.
 *
 * The runtime decides WHEN (BrainoApp::enterSleep(), tickStationRest(),
 * wakeFromSleep()); Board decides what the network state machine does about
 * it (Board::restWifi()); this says HOW. */

#include <stdint.h>

namespace SleepPower {

/* How long the panel has been asleep before the station is stopped. Long
 * enough that a console put down for a moment comes back still on the
 * network; short against a night. */
constexpr uint32_t STATION_REST_AFTER_MS = 5UL * 60UL * 1000UL;

/* The processor clock while the panel sleeps. 80 MHz is the lowest at which
 * the Wi-Fi and Bluetooth radios still run on an ESP32, and the APB bus stays
 * at 80 MHz either way, so the serial port, the SPI buses and the LEDC timers
 * keep their rates. */
constexpr uint32_t ASLEEP_CPU_MHZ = 80;

/* Slow the processor down, and put it back. Both are quick and do not block;
 * restoreClock() is called before anything is drawn again. Safe to call when
 * there is nothing to do. */
void lowerClock();
void restoreClock();

/* PUTTING THE STATION AWAY is two calls with a rest between them, and Board
 * keeps the rest (RadioRest.h).
 *
 * stopStation() takes it off the network and the radio off the air. True when
 * the station is down and is Board's to bring back -- one that was never up
 * included, so that nothing starts it meanwhile. False where the platform
 * looks after its own: Board then leaves everything as it is.
 *
 * giveBackStation() is WiFi.mode(WIFI_OFF): the driver goes, and its memory
 * with it. NEVER straight after the stop: the driver's timer for sharing the
 * antenna is still running then, the driver cannot take it down, and each
 * time it logs `timeout when WiFi un-init, type=4` and loses 48 bytes.
 *
 * startStation() starts one that was stopped and not given back. One that was
 * given back is started by the join itself, with WiFi.mode(WIFI_STA).
 *
 * Each blocks for some milliseconds: inside a Watchdog::Pause, never from a
 * render path. */
bool stopStation();
void giveBackStation();
bool startStation();
/* Whether the driver and its memory are there, on the air or stopped. An
 * operating system always keeps its own. */
bool stationDriverHeld();
/* A moment of the rest, where it has to be waited for. */
void waitForRadio();

/* Whether nobody but the firmware asks again after a join the router refused
 * (JoinAgain.h): yes on a board, no where an operating system joins. */
bool joinNeedsAskingAgain();
/* How many joins the platform has given up on since the start. */
uint32_t joinsRefused();

/* Whether a game from a card keeps the station away for as long as it is
 * open (WasmApp::start(), for the memory the station holds), so that the
 * clock and the update check wait for the game to close. Read by About's
 * page on games from a card, which says so only where this is true. True on
 * the ESP32 boards. False on Linux and Android: the handheld, the PC and a
 * tablet keep their Wi-Fi, and so do the Raspberry Pi Zeros, whose station
 * is on demand (RadioDuty.h) but stays up for phones once the console is on
 * a network; until then Board::tickRadioDuty() starts it for the clock, a
 * card game open or not. */
bool stationRestsForCardGames();

}  // namespace SleepPower
