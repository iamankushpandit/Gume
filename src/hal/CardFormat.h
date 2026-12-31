// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* CAN THIS CARD BE READ, FROM ITS FIRST SECTORS. A card with no file system
 * Braino knows (exFAT, NTFS, a Raspberry Pi's, none at all) is told apart from
 * an empty slot before anything mounts it: mounting it cannot succeed, and the
 * Arduino core's way out of a mount that failed reads memory it has freed
 * (CardProbe.h).
 *
 * It looks where FatFs looks: the first sector is the file system's own, or a
 * table whose four entries say where one begins. More lenient than FatFs, not
 * less: what this lets through FatFs may still refuse, and a card FatFs would
 * read is never kept from it.
 *
 * Pure: test/host/card_format_test.cpp. */

#include <stdint.h>
#include <string.h>

namespace CardFormat {

constexpr uint32_t SECTOR = 512;

enum class Slot : uint8_t { Empty, Unreadable, Readable };

inline bool marked(const uint8_t* s) { return s[510] == 0x55 && s[511] == 0xAA; }

/* The first sector of a FAT12, FAT16 or FAT32 file system. */
inline bool fat(const uint8_t* s) {
    return marked(s) && (memcmp(s + 54, "FAT", 3) == 0 || memcmp(s + 82, "FAT32", 5) == 0);
}

/* `read(sector, buffer)` fills SECTOR bytes and says whether it could. */
template <typename Read>
bool readable(uint8_t* buffer, Read read) {
    if (!read(0, buffer)) return false;
    if (fat(buffer)) return true;
    if (!marked(buffer)) return false;
    uint32_t begins[4];
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t* at = buffer + 446 + 16 * i + 8;
        begins[i] = at[0] | at[1] << 8 | at[2] << 16 | static_cast<uint32_t>(at[3]) << 24;
    }
    for (uint32_t sector : begins) {
        if (sector != 0 && read(sector, buffer) && fat(buffer)) return true;
    }
    return false;
}

}  // namespace CardFormat
