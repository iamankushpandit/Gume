// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "hal/PixelLed.h"

#if GUME_HAS_PIXEL_LED

#include <Arduino.h>
#include <driver/rmt.h>

#include "hal/PixelCode.h"

namespace {

constexpr rmt_channel_t CHANNEL = RMT_CHANNEL_0;
constexpr uint8_t CLOCK_DIVIDER = 8;   // the 80 MHz bus clock, which sleep keeps: 0.1 us a tick

PixelCode::Wanted wanted;

bool begin() {
    static bool tried = false;
    static bool up = false;
    if (tried) return up;
    tried = true;
    rmt_config_t config = RMT_DEFAULT_CONFIG_TX(static_cast<gpio_num_t>(BOARD.rgb.pixel), CHANNEL);
    config.clk_div = CLOCK_DIVIDER;
    up = rmt_config(&config) == ESP_OK && rmt_driver_install(CHANNEL, 0, 0) == ESP_OK;
    if (!up) Serial.println("[led] the pixel's driver did not start");
    return up;
}

}   // namespace

void PixelLed::show(uint8_t r, uint8_t g, uint8_t b) {
    wanted.set(r, g, b);
    tick();
}

void PixelLed::tick() {
    const uint32_t nowUs = micros();
    if (!wanted.due(nowUs) || !begin()) return;
    PixelCode::Bit bits[PixelCode::BITS];
    PixelCode::encode(wanted.r(), wanted.g(), wanted.b(), bits);
    static rmt_item32_t items[PixelCode::BITS];   // fits the channel's own memory
    for (uint8_t i = 0; i < PixelCode::BITS; ++i) {
        items[i].level0 = 1;
        items[i].duration0 = bits[i].high;
        items[i].level1 = 0;
        items[i].duration1 = bits[i].low;
    }
    if (rmt_write_items(CHANNEL, items, PixelCode::BITS, false) == ESP_OK) wanted.sent(nowUs);
}

#endif   // GUME_HAS_PIXEL_LED
