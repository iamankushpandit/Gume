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

/* What a WS2812 is told, and when: PixelLed.cpp without the ESP32 in it.
 * Pure, so test/host/pixel_code_test.cpp holds it.
 *
 * The pixel reads 24 bits off one line, green first, each a high and then a
 * low whose lengths say which bit it is. It shows them once the line has been
 * quiet for a while. A second colour sent sooner is taken for the next pixel's
 * -- there is none on this board -- and is lost, so one that comes too soon
 * waits here for the next frame: nothing ever waits for the pixel. */
namespace PixelCode {

constexpr uint8_t BITS = 24;
/* In ticks of 0.1 us: 0 is 0.4 high and 0.8 low, 1 is 0.8 and 0.4. Within
 * 0.15 us of what every maker of these states. */
constexpr uint16_t SHORT_TICKS = 4;
constexpr uint16_t LONG_TICKS = 8;
/* 24 bits take 29 us, and the newest of them want 280 us of quiet. */
constexpr uint32_t APART_US = 400;
/* A pixel at full is a torch behind the panel; the same colours at a quarter
 * are a status light. */
constexpr uint8_t DIM = 4;

struct Bit {
    uint16_t high;
    uint16_t low;
};

/* A level that was lit stays lit. */
constexpr uint8_t dimmed(uint8_t level) {
    return level == 0 ? 0 : static_cast<uint8_t>((level + DIM - 1) / DIM);
}

inline void encode(uint8_t r, uint8_t g, uint8_t b, Bit (&out)[BITS]) {
    const uint32_t word = (static_cast<uint32_t>(dimmed(g)) << 16) |
                          (static_cast<uint32_t>(dimmed(r)) << 8) | dimmed(b);
    for (uint8_t i = 0; i < BITS; ++i) {
        const bool one = (word >> (BITS - 1 - i)) & 1u;
        out[i] = one ? Bit{LONG_TICKS, SHORT_TICKS} : Bit{SHORT_TICKS, LONG_TICKS};
    }
}

/* The colour wanted, and the one the pixel is known to have. It keeps its
 * colour through a restart, so until something has been sent it is not known
 * to be dark. */
class Wanted {
public:
    void set(uint8_t r, uint8_t g, uint8_t b) {
        want_ = (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | b;
    }
    bool due(uint32_t nowUs) const {
        return want_ != shown_ && (shown_ == UNKNOWN || nowUs - sentUs_ >= APART_US);
    }
    void sent(uint32_t nowUs) {
        shown_ = want_;
        sentUs_ = nowUs;
    }
    uint8_t r() const { return static_cast<uint8_t>(want_ >> 16); }
    uint8_t g() const { return static_cast<uint8_t>(want_ >> 8); }
    uint8_t b() const { return static_cast<uint8_t>(want_); }

private:
    static constexpr uint32_t UNKNOWN = 0xFFFFFFFFu;
    uint32_t want_ = 0;
    uint32_t shown_ = UNKNOWN;
    uint32_t sentUs_ = 0;
};

}   // namespace PixelCode
