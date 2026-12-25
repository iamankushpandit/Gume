// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What System Info says about the machine Braino is running on.
 *
 * The screen used to ask the ESP32 for all of it -- chip model, SDK, flash
 * chip, sketch size, PSRAM -- and on a Linux handheld or an Android device
 * those rows were filled from a shim's stand-in values: a "Host" chip with
 * one core at 0 MHz, a 16 MB flash chip that does not exist, a heap of a
 * size nobody measured. A diagnostic screen that shows made-up numbers is
 * worse than one with fewer rows.
 *
 * So the screen asks here, and each platform answers with its own facts in
 * its own words: one .cpp per platform, like PowerProbe and SystemSuspend
 * (hal/SystemFactsEsp32.cpp, host/src/HostSystemFacts.cpp). A platform that
 * cannot answer a row leaves it out; it never fills one in. */

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

namespace SystemFacts {

constexpr uint8_t MAX_ROWS = 6;
/* The same widths as Ui::RowList's, which is where these rows end up;
 * SystemInfoApp.cpp static_asserts the two against each other. Titles and
 * labels are English, marked Lang::key(): the screen translates them as it
 * draws. A value that is words is translated where it is made. */
constexpr uint8_t LABEL_MAX = 30;
constexpr uint8_t VALUE_MAX = 48;

struct Row {
    char label[LABEL_MAX];
    char value[VALUE_MAX];
};

/* One titled group of rows. An empty title means the rows belong under the
 * section the screen is already in. */
struct Section {
    const char* title = "";
    uint8_t count = 0;
    Row rows[MAX_ROWS];

    void add(const char* label, const char* format, ...) __attribute__((format(printf, 3, 4))) {
        if (count >= MAX_ROWS) return;
        Row& row = rows[count++];
        snprintf(row.label, sizeof(row.label), "%s", label);
        va_list args;
        va_start(args, format);
        vsnprintf(row.value, sizeof(row.value), format, args);
        va_end(args);
    }
};

/* "1.5 MB", "12.0 GB": a size, in the largest unit that keeps it readable. */
inline void formatSize(uint64_t bytes, char* out, size_t size) {
    constexpr uint64_t K = 1024;
    if (bytes >= K * K * K) {
        snprintf(out, size, "%.1f GB", static_cast<double>(bytes) / static_cast<double>(K * K * K));
    } else if (bytes >= K * K) {
        snprintf(out, size, "%.1f MB", static_cast<double>(bytes) / static_cast<double>(K * K));
    } else if (bytes >= K) {
        snprintf(out, size, "%.1f KB", static_cast<double>(bytes) / static_cast<double>(K));
    } else {
        snprintf(out, size, "%u B", static_cast<unsigned>(bytes));
    }
}

/* What the device is and what runs it: the chip, its clock and the SDK on a
 * board; the device, its operating system and its processor elsewhere. */
void device(Section& out);

/* Where the program and what it saves are kept: the flash chip on a board,
 * the storage the data directory is on elsewhere. */
void storage(Section& out);

/* Memory beyond the firmware's own heap figures: PSRAM on a board (rows for
 * the Heap section, so no title), the device's memory and this program's
 * share of it elsewhere. */
void memory(Section& out);

/* Whether the heap figures the watchdog publishes are measurements. On a
 * board they are, and they are the reason the Memory tab exists; where the
 * operating system owns memory there is no fixed heap to report. */
bool heapMeasured();

/* Whether the battery is read through an ADC pin whose raw reading is worth
 * a row. No where the operating system reports the battery. */
bool batteryIsAdc();

/* What the Battery row says where no battery is fitted. */
const char* noBatteryText();

/* What the saved-settings section is called: "NVS" on a board. */
const char* savedDataTitle();

/* Whose counters the network traffic rows read: "lwIP" on a board. */
const char* trafficSource();

}  // namespace SystemFacts
