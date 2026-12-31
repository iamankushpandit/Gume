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
#include "AppImage.h"
#include "ui/Lang.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <esp_spi_flash.h>

namespace {

/* The app partition this code is running from, and how much of it the image
 * fills. Worked out once: neither changes while the firmware runs.
 *
 * It was ESP.getSketchSize() and ESP.getFreeSketchSpace(), and the first
 * hashed the whole image on every build of the Board tab's rows -- see
 * AppImage.h. The partition is the app partition that holds this function's
 * own code, found from the partition table and the cache's mapping, not
 * asked of the OTA API, which no image carries (check_privacy.py). */
struct RunningApp {
    uint32_t partitionSize = 0;
    uint32_t imageLength = 0;  // 0: not worked out
};

bool readPartition(uint32_t offset, uint8_t* out, uint32_t length, void* context) {
    return esp_partition_read(static_cast<const esp_partition_t*>(context), offset, out, length) == ESP_OK;
}

const RunningApp& runningApp() {
    static RunningApp app;
    static bool looked = false;
    if (looked) {
        return app;
    }
    looked = true;
    const size_t here = spi_flash_cache2phys(reinterpret_cast<const void*>(&runningApp));
    esp_partition_iterator_t it =
        esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, nullptr);
    for (; it != nullptr; it = esp_partition_next(it)) {
        const esp_partition_t* part = esp_partition_get(it);
        if (here == SPI_FLASH_CACHE2PHYS_FAIL || here < part->address ||
            here >= part->address + part->size) {
            continue;
        }
        app.partitionSize = part->size;
        app.imageLength = AppImage::length(0, part->size, readPartition, const_cast<esp_partition_t*>(part));
        break;
    }
    esp_partition_iterator_release(it);
    return app;
}

}  // namespace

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
    /* An image that could not be read says so rather than showing 0 B. */
    const RunningApp& app = runningApp();
    if (app.imageLength == 0) {
        out.add(Lang::key("Sketch"), "%s", Lang::tr("Not measured"));
        return;
    }
    formatSize(app.imageLength, size, sizeof(size));
    out.add(Lang::key("Sketch"), "%s", size);
    formatSize(app.partitionSize - app.imageLength, size, sizeof(size));
    out.add(Lang::key("Free app"), "%s", size);
}

void memory(Section& out) {
    /* Of the heap, not ESP.getPsramSize(): see BrainoApp::logIdentity(). */
    if (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0) {
        char size[16];
        formatSize(heap_caps_get_free_size(MALLOC_CAP_SPIRAM), size, sizeof(size));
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
