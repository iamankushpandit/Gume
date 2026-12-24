// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of src/hal/AppImage.h: an app image's length worked out from
// its headers, which is what System Info's Sketch row shows on the boards. It
// builds images laid out as esptool writes firmware.bin -- header, segments,
// checksum byte, padding to 16, and the SHA-256 when hash_appended is set --
// and checks the length is the file's, and that anything that is not such an
// image, or does not fit its partition, gives 0 rather than a size.
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/app_image_test.cpp -o /tmp/app_image && /tmp/app_image

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "hal/AppImage.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

namespace {

struct Flash {
    std::vector<uint8_t> bytes;
    uint32_t reads = 0;
    uint32_t failAt = 0;  // 1-based read number to fail, 0 for none
};

bool readFlash(uint32_t address, uint8_t* out, uint32_t length, void* context) {
    Flash& flash = *static_cast<Flash*>(context);
    ++flash.reads;
    if (flash.failAt != 0 && flash.reads == flash.failAt) {
        return false;
    }
    if (address + static_cast<uint64_t>(length) > flash.bytes.size()) {
        return false;
    }
    std::memcpy(out, flash.bytes.data() + address, length);
    return true;
}

void put32(std::vector<uint8_t>& b, uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>(v >> (8 * i)));
}

/* An image as esptool's elf2image writes it, placed `at` bytes into a flash
 * of `flashSize`. Returns the length of the image itself, which is what
 * firmware.bin's size would be. */
uint32_t build(Flash& flash, uint32_t at, const std::vector<uint32_t>& segments, bool hash,
               uint32_t flashSize) {
    std::vector<uint8_t> image;
    image.push_back(AppImage::MAGIC);
    image.push_back(static_cast<uint8_t>(segments.size()));
    image.push_back(2);       // spi_mode
    image.push_back(0x20);    // spi_speed / spi_size
    put32(image, 0x40080000); // entry_addr
    while (image.size() < AppImage::HASH_APPENDED_AT) image.push_back(0);
    image.push_back(hash ? 1 : 0);
    CHECK(image.size() == AppImage::HEADER_LEN);
    uint32_t load = 0x3f400020;
    for (uint32_t len : segments) {
        put32(image, load);
        put32(image, len);
        for (uint32_t i = 0; i < len; ++i) image.push_back(static_cast<uint8_t>(i * 7));
        load += len;
    }
    // esptool: pad so that the checksum byte ends a 16-byte block.
    while ((image.size() + 1) % 16 != 0) image.push_back(0);
    image.push_back(0xEF);  // checksum
    if (hash) {
        for (uint32_t i = 0; i < AppImage::HASH_LEN; ++i) image.push_back(0xAA);
    }
    flash.bytes.assign(flashSize, 0xFF);
    CHECK(at + image.size() <= flashSize);
    std::memcpy(flash.bytes.data() + at, image.data(), image.size());
    return static_cast<uint32_t>(image.size());
}

}  // namespace

int main() {
    const uint32_t at = 0x10000;
    const uint32_t room = 0x380000;  // app0 in partitions.csv

    // A product-shaped image: six segments, hash appended. The answer is
    // the file's size, and it is read from headers alone: one read for the
    // image header and one per segment header, never the segments.
    {
        Flash flash;
        const uint32_t expected =
            build(flash, at, {0x2C2F0, 0x5E08, 0x1A4, 0x2E39C8, 0x13, 0x18D00}, true, at + room);
        CHECK(AppImage::length(at, room, readFlash, &flash) == expected);
        CHECK(flash.reads == 1 + 6);
        CHECK(expected % 16 == 0);
    }

    // No hash: the length stops at the padded checksum.
    {
        Flash flash;
        const uint32_t expected = build(flash, at, {100, 3}, false, at + room);
        CHECK(AppImage::length(at, room, readFlash, &flash) == expected);
        CHECK(expected % 16 == 0);
    }

    // Every padding case: segment lengths that put the checksum at each
    // place in its 16-byte block.
    for (uint32_t extra = 0; extra < 32; ++extra) {
        Flash flash;
        const uint32_t expected = build(flash, at, {64 + extra}, true, at + 0x1000);
        CHECK(AppImage::length(at, 0x1000, readFlash, &flash) == expected);
    }

    // No segments at all is still an image: header, checksum, padding.
    {
        Flash flash;
        const uint32_t expected = build(flash, at, {}, false, at + 0x100);
        CHECK(expected == 32);
        CHECK(AppImage::length(at, 0x100, readFlash, &flash) == 32);
    }

    // Not an image: an erased partition, or a wrong magic.
    {
        Flash flash;
        flash.bytes.assign(at + room, 0xFF);
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
        build(flash, at, {16}, true, at + room);
        flash.bytes[at] = 0xE8;
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
    }

    // More segments than ESP-IDF allows.
    {
        Flash flash;
        build(flash, at, {16}, true, at + room);
        flash.bytes[at + AppImage::SEGMENT_COUNT_AT] = AppImage::MAX_SEGMENTS + 1;
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
    }

    // A segment that claims more than the partition holds, and one whose
    // length would wrap a 32-bit sum.
    {
        Flash flash;
        build(flash, at, {16}, true, at + room);
        uint8_t* len = flash.bytes.data() + at + AppImage::HEADER_LEN + 4;
        const uint32_t huge = room;
        std::memcpy(len, &huge, 4);
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
        const uint32_t wraps = 0xFFFFFFF0u;
        std::memcpy(len, &wraps, 4);
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
    }

    // An image that fits only without its hash, in a partition just too small.
    {
        Flash flash;
        const uint32_t whole = build(flash, at, {48}, true, at + 0x1000);
        CHECK(AppImage::length(at, whole, readFlash, &flash) == whole);
        CHECK(AppImage::length(at, whole - 1, readFlash, &flash) == 0);
        CHECK(AppImage::length(at, AppImage::HEADER_LEN - 1, readFlash, &flash) == 0);
    }

    // A read that fails, at the header and at a segment header.
    {
        Flash flash;
        build(flash, at, {16, 16}, true, at + room);
        flash.failAt = 1;
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
        flash.reads = 0;
        flash.failAt = 3;
        CHECK(AppImage::length(at, room, readFlash, &flash) == 0);
        CHECK(AppImage::length(at, room, nullptr, &flash) == 0);
    }

    std::printf("app_image_test: all passed\n");
    return 0;
}
