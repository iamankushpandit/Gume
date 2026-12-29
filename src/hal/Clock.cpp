// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Clock.h"
#include <time.h>

#include "ui/Lang.h"

namespace {
uint32_t baseSeconds_ = 0;
uint32_t bootMillis_ = 0;
bool ready_ = false;
bool checked_ = false;

uint8_t twoDigit(const char* text) {
    return static_cast<uint8_t>((text[0] - '0') * 10 + (text[1] - '0'));
}

void ensureReady() {
    if (ready_) {
        return;
    }
    const char* buildTime = __TIME__;
    const uint8_t hour = twoDigit(buildTime);
    const uint8_t minute = twoDigit(buildTime + 3);
    const uint8_t second = twoDigit(buildTime + 6);
    baseSeconds_ = static_cast<uint32_t>(hour) * 3600UL + static_cast<uint32_t>(minute) * 60UL + second;
    bootMillis_ = millis();
    ready_ = true;
}

uint32_t secondsToday() {
    struct tm timeinfo;
    // Prefer NTP-synced time; year > 2020 confirms sync has happened
    if (getLocalTime(&timeinfo, 0) && timeinfo.tm_year > (2020 - 1900)) {
        return static_cast<uint32_t>(timeinfo.tm_hour) * 3600UL
             + static_cast<uint32_t>(timeinfo.tm_min)  * 60UL
             + static_cast<uint32_t>(timeinfo.tm_sec);
    }
    ensureReady();
    return (baseSeconds_ + (millis() - bootMillis_) / 1000UL) % 86400UL;
}
}

namespace Clock {

void begin() {
    ensureReady();
}

String timeText() {
    const uint32_t seconds = secondsToday();
    uint8_t hour24 = static_cast<uint8_t>(seconds / 3600UL);
    const uint8_t minute = static_cast<uint8_t>((seconds / 60UL) % 60UL);
    const bool pm = hour24 >= 12;
    uint8_t hour12 = hour24 % 12;
    if (hour12 == 0) {
        hour12 = 12;
    }

    /* "12:41P", not "12:41 PM": one letter says morning or afternoon as well
     * as two and a space do, and every header this sits in is short of width
     * -- the space and the M were most of what the launcher needed to show a
     * player's whole name. */
    char buffer[8];
    snprintf(buffer, sizeof(buffer), "%u:%02u%c", hour12, minute, pm ? 'P' : 'A');
    return String(buffer);
}

String dateText() {
    char buf[DATE_MAX];
    dateText(buf, sizeof(buf));
    return String(buf);
}

void dateText(char* out, size_t cap) {
    if (out == nullptr || cap == 0) return;
    struct tm t;
    // Only meaningful once NTP has run; the build-time fallback has no date.
    if (!getLocalTime(&t, 0) || t.tm_year <= (2020 - 1900)) {
        snprintf(out, cap, "--");
        return;
    }
    char weekday[20];
    char month[24];
    Lang::nthWord(Lang::tr("Sun Mon Tue Wed Thu Fri Sat"), static_cast<uint8_t>(t.tm_wday % 7),
               weekday, sizeof(weekday));
    monthName(static_cast<uint8_t>(t.tm_mon % 12), month, sizeof(month));
    /* Every language here but English says the day before the month. */
    if (Lang::current() == Lang::Id::English) {
        snprintf(out, cap, "%s %s %d %d", weekday, month, t.tm_mday, t.tm_year + 1900);
    } else {
        snprintf(out, cap, "%s %d %s %d", weekday, t.tm_mday, month, t.tm_year + 1900);
    }
}

void monthName(uint8_t month, char* out, size_t cap) {
    Lang::nthWord(Lang::tr("Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec"), month, out, cap);
}

void monthDay(uint8_t month, uint8_t day, char* out, size_t cap) {
    char name[16];
    monthName(month, name, sizeof(name));
    if (Lang::current() == Lang::Id::English) {
        snprintf(out, cap, "%s %u", name, static_cast<unsigned>(day));
    } else {
        snprintf(out, cap, "%u %s", static_cast<unsigned>(day), name);
    }
}

void now(uint8_t& hour24, uint8_t& minute, uint8_t& second) {
    const uint32_t seconds = secondsToday();
    hour24 = static_cast<uint8_t>(seconds / 3600UL);
    minute = static_cast<uint8_t>((seconds / 60UL) % 60UL);
    second = static_cast<uint8_t>(seconds % 60UL);
}

uint32_t minuteKey() {
    return secondsToday() / 60UL;
}

bool synced() {
    struct tm timeinfo;
    // Same gate secondsToday() uses to prefer NTP over the build-time estimate.
    return getLocalTime(&timeinfo, 0) && timeinfo.tm_year > (2020 - 1900);
}

bool checked() { return checked_; }

void noteChecked() { checked_ = true; }

}

