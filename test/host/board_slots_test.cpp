// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The card slots of the two boards whose profiles left them out until 5.17.
 *
 * The profiles themselves, compiled here: each states a whole SPI bus, on the
 * lines its maker's table gives the slot, and shares none of them with what
 * else the firmware drives on that board. The FNK0104B's slot is wired for
 * SDMMC, and SPI on it is CMD as MOSI, D0 as MISO and D3 as CS.
 *
 *   g++ -std=c++17 -Wall -Wextra -Iinclude test/host/board_slots_test.cpp -o /tmp/board_slots && /tmp/board_slots
 */

#include <cstdio>
#include <initializer_list>

#include "BoardProfile.h"

namespace e32r40t {
#include "boards/e32r40t.h"
}
#undef GUME_TOUCH_CAPACITIVE
#undef GUME_VERSION_TAG
#undef GUME_HAS_AUDIO_CODEC
#undef GUME_HAS_AUDIO_DAC
namespace fnk0104b {
#include "boards/fnk0104b.h"
}

static int checks = 0;
static int failures = 0;

static void check(bool ok, const char* board, const char* what) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAILED %s: %s\n", board, what);
}

static void slot(const char* name, const BoardProfile& b, int cs, int mosi, int miso, int sclk) {
    check(b.hasSdSlot(), name, "it has a card slot, so it takes games from a card");
    check(b.sd.cs == cs && b.sd.mosi == mosi && b.sd.miso == miso && b.sd.sclk == sclk, name,
          "the slot is on its maker's pins");
    check(b.sd.spiHz >= 4000000 && b.sd.spiHz <= 25000000, name, "a speed every card takes");
    const int others[] = {
        b.panel.backlightPin, b.touch.mosi, b.touch.miso, b.touch.sclk, b.touch.cs, b.touch.irq,
        b.touch.sda, b.touch.scl, b.touch.reset, b.button.bootPin, b.rgb.r, b.rgb.g, b.rgb.b,
        b.audio.speakerPin, b.audio.i2sMclk, b.audio.i2sBclk, b.audio.i2sWordSelect,
        b.audio.i2sDataOut, b.audio.i2sDataIn, b.audio.ampEnablePin, b.battery.adcPin,
    };
    for (int line : {cs, mosi, miso, sclk}) {
        for (int other : others) check(line != other, name, "nothing else uses the slot's lines");
    }
}

int main() {
    slot("E32R40T", e32r40t::BOARD, 5, 23, 19, 18);
    slot("FNK0104B", fnk0104b::BOARD, 47, 40, 39, 38);
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
