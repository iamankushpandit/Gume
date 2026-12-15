// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The boards' answer to SystemFacts: the chip, its flash and its PSRAM, as
 * the Arduino core reports them. These are the rows System Info always had;
 * they are here so that no other platform has to pretend to have them. */

#include "SystemFacts.h"
#include "ui/Lang.h"

#include <Arduino.h>

namespace SystemFacts {

void device(Section& out) {
    out.title = Lang::key("Chip");
    out.add(Lang::key("Chip"), "%s r%u", ESP.getChipModel(), static_cast<unsigned>(ESP.getChipRevision()));
    out.add(Lang::key("CPU"), "%ux %lu MHz", static_cast<unsigned>(ESP.getChipCores()),
            static_cast<unsigned long>(ESP.getCpuFreqMHz()));
    out.add(Lang::key("SDK"), "%s", ESP.getSdkVersion());
}

void storage(Section& out) {
    char size[16];
    out.title = Lang::key("Flash");
    formatSize(ESP.getFlashChipSize(), size, sizeof(size));
    out.add(Lang::key("Chip size"), "%s", size);
    out.add(Lang::trc("chip speed", "Clock"), "%lu MHz", static_cast<unsigned long>(ESP.getFlashChipSpeed() / 1000000UL));
    formatSize(ESP.getSketchSize(), size, sizeof(size));
    out.add(Lang::key("Sketch"), "%s", size);
    formatSize(ESP.getFreeSketchSpace(), size, sizeof(size));
    out.add(Lang::key("Free app"), "%s", size);
}

void memory(Section& out) {
    if (ESP.getPsramSize() > 0) {
        char size[16];
        formatSize(ESP.getFreePsram(), size, sizeof(size));
        out.add(Lang::key("PSRAM"), Lang::tr("%s free"), size);
    } else {
        out.add(Lang::key("PSRAM"), "%s", Lang::tr("Not present"));
    }
}

bool heapMeasured() { return true; }
bool batteryIsAdc() { return true; }
const char* noBatteryText() { return Lang::key("None - use USB power"); }
const char* savedDataTitle() { return Lang::key("NVS"); }
const char* trafficSource() { return "lwIP"; }

}  // namespace SystemFacts
