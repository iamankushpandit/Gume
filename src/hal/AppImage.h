// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* How long an ESP32 app image is, read from its headers.
 *
 * System Info's Sketch row used to be ESP.getSketchSize(). The Arduino core
 * answers that with esp_image_verify() on the running partition, and outside
 * the bootloader that always reads the whole image through SHA-256: about
 * 3.4 MB of flash, every time the Board tab's rows were built -- when the
 * screen opens and on every telemetry tick after (issue 64). In QEMU it was
 * 3.7 s (issue 34). The bootloader verified this image before it started it,
 * so the app does not need to verify it again to know how long it is.
 *
 * The length is worked out as ESP-IDF's image_load() works it out, which is
 * also how esptool writes firmware.bin: a 24-byte image header, each
 * segment's 8-byte header and its data, one checksum byte, padding to a
 * multiple of 16, and a 32-byte SHA-256 when the header's hash_appended byte
 * says there is one. So the answer equals firmware.bin's size.
 *
 * Pure, with no ESP-IDF, so test/host/app_image_test.cpp can build images
 * and check the sum. The reader is given an address and fills `out`; the
 * boards pass the flash (SystemFactsEsp32.cpp). */
namespace AppImage {

constexpr uint8_t MAGIC = 0xE9;                 // ESP_IMAGE_HEADER_MAGIC
constexpr uint32_t HEADER_LEN = 24;             // sizeof(esp_image_header_t)
constexpr uint32_t SEGMENT_HEADER_LEN = 8;      // sizeof(esp_image_segment_header_t)
constexpr uint32_t MAX_SEGMENTS = 16;           // ESP_IMAGE_MAX_SEGMENTS
constexpr uint32_t HASH_LEN = 32;               // ESP_IMAGE_HASH_LEN
constexpr uint32_t SEGMENT_COUNT_AT = 1;        // esp_image_header_t::segment_count
constexpr uint32_t HASH_APPENDED_AT = 23;       // esp_image_header_t::hash_appended

using Read = bool (*)(uint32_t address, uint8_t* out, uint32_t length, void* context);

inline uint32_t little32(const uint8_t* b) {
    return static_cast<uint32_t>(b[0]) | (static_cast<uint32_t>(b[1]) << 8) |
           (static_cast<uint32_t>(b[2]) << 16) | (static_cast<uint32_t>(b[3]) << 24);
}

/* The image's length in bytes, or 0 when what is at `start` is not an image
 * that fits in `room` bytes: a read failed, the magic is wrong, there are
 * more segments than ESP-IDF allows, or a segment runs past the room. A
 * caller that gets 0 says it does not know; it never shows 0 as a size. */
inline uint32_t length(uint32_t start, uint32_t room, Read read, void* context) {
    if (read == nullptr || room < HEADER_LEN) {
        return 0;
    }
    uint8_t header[HEADER_LEN];
    if (!read(start, header, HEADER_LEN, context) || header[0] != MAGIC ||
        header[SEGMENT_COUNT_AT] > MAX_SEGMENTS) {
        return 0;
    }
    uint32_t used = HEADER_LEN;
    for (uint32_t i = 0; i < header[SEGMENT_COUNT_AT]; ++i) {
        if (room - used < SEGMENT_HEADER_LEN) {
            return 0;
        }
        uint8_t segment[SEGMENT_HEADER_LEN];
        if (!read(start + used, segment, SEGMENT_HEADER_LEN, context)) {
            return 0;
        }
        used += SEGMENT_HEADER_LEN;
        const uint32_t data = little32(segment + 4);  // data_len, after load_addr
        if (data > room - used) {
            return 0;
        }
        used += data;
    }
    uint64_t total = static_cast<uint64_t>(used) + 1;  // the checksum byte
    total = (total + 15) & ~static_cast<uint64_t>(15);
    if (header[HASH_APPENDED_AT] != 0) {
        total += HASH_LEN;
    }
    return total > room ? 0 : static_cast<uint32_t>(total);
}

}  // namespace AppImage
