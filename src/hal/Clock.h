// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>

namespace Clock {
void begin();
String timeText();
/** "Tue Aug 11 2026", or "--" while the clock is unsynced. */
String dateText();
/* The same date into a fixed buffer, "--" before NTP has run: for a
 * screen that must not build a String (the savers). */
void dateText(char* out, size_t cap);
/** Bytes a date needs in any language. */
constexpr size_t DATE_MAX = 64;
/** "Aug" for 7, in the language the screens are in. */
void monthName(uint8_t month, char* out, size_t cap);

/** "Nov 3", or "3 nov" where the day comes first. */
void monthDay(uint8_t month, uint8_t day, char* out, size_t cap);
uint32_t minuteKey();
/* The time of day as three numbers, 24-hour: NTP's where it has run, the
 * build-time estimate's otherwise -- the same answer timeText() formats. For
 * the clocks drawn on the lock screen and the savers, which want the seconds
 * and lay the digits out themselves. */
void now(uint8_t& hour24, uint8_t& minute, uint8_t& second);
/** True when the console has a date at all: from the internet, or kept through
 * a restart -- a board's clock runs on through a reset, and a Raspberry Pi
 * puts back the time it saved. For what needs a day to file something under,
 * and never for the check mark. */
bool synced();
/** True once the time has been checked with a time server since this start:
 * what the check mark beside the clock says. It came up on a new console
 * with no Wi-Fi, because it asked synced(). */
bool checked();
/** A time server has answered. Board says it, where every answer comes in. */
void noteChecked();
}

