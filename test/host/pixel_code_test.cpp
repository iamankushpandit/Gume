// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the FNK0104B's one-pixel status light is told (src/hal/PixelCode.h):
 * green first and the highest bit first, each bit as long as a WS2812 wants
 * it, and never a second colour before the pixel has shown the last one.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/pixel_code_test.cpp -o /tmp/pixel_code && /tmp/pixel_code
 */

#include <cstdio>

#include "hal/PixelCode.h"

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                               \
    do {                                                          \
        ++checks;                                                 \
        if (!(cond)) {                                            \
            ++failures;                                           \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond); \
        }                                                         \
    } while (0)

using namespace PixelCode;

/* The three bytes a pixel would read. */
static uint32_t read(uint8_t r, uint8_t g, uint8_t b) {
    Bit bits[BITS];
    encode(r, g, b, bits);
    uint32_t word = 0;
    for (const Bit& bit : bits) {
        CHECK(bit.high + bit.low == 12);                 // 1.2 us, one bit
        word = (word << 1) | (bit.high > bit.low ? 1u : 0u);
    }
    return word;
}

int main() {
    CHECK(read(0, 0, 0) == 0);
    CHECK(read(255, 0, 0) == 0x004000);                  // green, red, blue
    CHECK(read(0, 255, 0) == 0x400000);
    CHECK(read(0, 0, 255) == 0x000040);
    CHECK(read(4, 8, 12) == 0x020103);
    CHECK(dimmed(1) == 1 && dimmed(0) == 0);

    /* The pixel keeps its colour through a restart: off is sent too. */
    Wanted w;
    CHECK(w.due(0));
    w.set(0, 0, 0);
    CHECK(w.due(5));
    w.sent(5);
    CHECK(!w.due(1000000));                              // nothing new, nothing sent

    /* Two colours in one frame: the second waits, and is not lost. */
    w.set(255, 0, 0);
    CHECK(w.due(1000));
    w.sent(1000);
    w.set(0, 255, 0);
    CHECK(!w.due(1000 + 30));
    CHECK(!w.due(1000 + APART_US - 1));
    CHECK(w.due(1000 + APART_US));
    CHECK(w.g() == 255 && w.r() == 0 && w.b() == 0);
    /* Back to what it shows: nothing to send. */
    w.set(255, 0, 0);
    CHECK(!w.due(1000 + APART_US));

    /* Over the clock's wrap, every 71 minutes. */
    w.sent(0xFFFFFF00u);
    w.set(0, 0, 9);
    CHECK(!w.due(0xFFFFFF80u));
    CHECK(w.due(0xFFFFFF00u + APART_US));

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
