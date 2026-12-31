// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* No sound in the web build yet. The synthesiser runs as on every platform,
 * and i2s_write() takes its samples at the rate a speaker would -- sleeping
 * as long as they would take to play -- so the audio task paces itself as it
 * does on a board rather than spinning. See host/src/HostI2s.h. */

#include "HostI2s.h"

#include <driver/i2s.h>

#include <chrono>
#include <thread>

namespace {
int sampleRate = 16000;
uint32_t opens = 0;
}   // namespace

namespace HostI2s {
bool open(int rate) {
    sampleRate = rate > 0 ? rate : 16000;
    ++opens;
    return true;
}
void setVolume(uint8_t, uint8_t) {}
bool takeOutsideVolume(uint8_t&) { return false; }
void release() {}
void hold() {}
uint32_t openCount() { return opens; }
}   // namespace HostI2s

esp_err_t i2s_write(i2s_port_t, const void*, size_t size, size_t* written, TickType_t) {
    const uint32_t bytesPerMs = static_cast<uint32_t>(sampleRate) * 2 * sizeof(int16_t) / 1000;
    const uint32_t ms = static_cast<uint32_t>(size) / (bytesPerMs ? bytesPerMs : 1);
    if (ms) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    *written = size;
    return ESP_OK;
}

esp_err_t i2s_zero_dma_buffer(i2s_port_t) { return ESP_OK; }
