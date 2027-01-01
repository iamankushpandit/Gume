// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CardProbe.h"

#include <Arduino.h>
#include <SPI.h>
#include <ff.h>
#include <diskio.h>
#include <sd_diskio.h>

/* The core's own card driver, and no file system on top of it: nothing is
 * registered that would have to be taken down again but the driver, which
 * sdcard_uninit() does in the right order. */
CardFormat::Slot CardProbe::look(SPIClass& bus, int8_t cs, uint32_t hz) {
    const uint8_t drive = sdcard_init(static_cast<uint8_t>(cs), &bus, static_cast<int>(hz));
    if (drive == 0xFF) return CardFormat::Slot::Empty;
    CardFormat::Slot slot = CardFormat::Slot::Empty;
    if ((disk_initialize(drive) & STA_NOINIT) == 0) {
        uint8_t sector[CardFormat::SECTOR];
        const bool ok = CardFormat::readable(
            sector, [drive](uint32_t at, uint8_t* out) { return sd_read_raw(drive, out, at); });
        slot = ok ? CardFormat::Slot::Readable : CardFormat::Slot::Unreadable;
    }
    sdcard_uninit(drive);
    return slot;
}
