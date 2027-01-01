// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The boards' answer to SleepPower. See SleepPower.h for why each of these is
 * what it is; the comments here are about the calls themselves. */

#include "SleepPower.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <esp_heap_caps.h>
#include <esp_wifi.h>

#include <atomic>

namespace SleepPower {

namespace {
/* The clock to go back to, or 0 while it has not been lowered. Kept rather
 * than assumed to be 240, because a board's default is the build's choice. */
uint32_t savedCpuMhz = 0;
}  // namespace

void lowerClock() {
    if (savedCpuMhz != 0) return;
    const uint32_t current = getCpuFrequencyMhz();
    if (current <= ASLEEP_CPU_MHZ) return;
    if (setCpuFrequencyMhz(ASLEEP_CPU_MHZ)) {
        savedCpuMhz = current;
        Serial.printf("[sleep] cpu %u -> %u MHz\n",
                      (unsigned)current, (unsigned)ASLEEP_CPU_MHZ);
    }
}

void restoreClock() {
    if (savedCpuMhz == 0) return;
    setCpuFrequencyMhz(savedCpuMhz);
    Serial.printf("[sleep] cpu back to %u MHz\n", (unsigned)savedCpuMhz);
    savedCpuMhz = 0;
}

namespace {
std::atomic<uint32_t> refused_{0};

/* The one the core does not ask again after (WiFiGeneric.cpp,
 * _isReconnectableReason()). After any other it does so itself, and a second
 * voice would only break off its try. */
void countRefusals() {
    static bool listening = false;
    if (listening) return;
    listening = true;
    WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
        if (info.wifi_sta_disconnected.reason == WIFI_REASON_AUTH_FAIL) refused_.fetch_add(1);
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
}
}  // namespace

bool stopStation() {
    /* No driver: no network was ever set up, or it is away already. */
    wifi_mode_t mode = WIFI_MODE_NULL;
    if (esp_wifi_get_mode(&mode) != ESP_OK || (mode & WIFI_MODE_STA) == 0) return true;
    /* Nothing may ask the network for the time while it goes. */
    if (sntp_enabled()) sntp_stop();
    /* A disconnect we asked for arrives as ASSOC_LEAVE, which is the one
     * reason the core never answers with a reconnect of its own. */
    esp_wifi_disconnect();
    return esp_wifi_stop() == ESP_OK;
}

/* The core's mode() stops the driver once more, which does nothing to one
 * that is stopped, and then takes it down. */
void giveBackStation() { WiFi.mode(WIFI_OFF); }

bool stationDriverHeld() {
    wifi_mode_t mode = WIFI_MODE_NULL;
    return esp_wifi_get_mode(&mode) == ESP_OK;   // not initialised: there is none
}

bool startStation() {
    /* STA_START, which this raises, is where the core re-applies modem sleep
     * (WiFi.setSleep()'s stored choice) and resets the status to
     * disconnected. */
    wifi_mode_t mode = WIFI_MODE_NULL;
    if (esp_wifi_get_mode(&mode) != ESP_OK || (mode & WIFI_MODE_STA) == 0) return true;   // there was none
    return esp_wifi_start() == ESP_OK;
}

void waitForRadio() { vTaskDelay(pdMS_TO_TICKS(5)); }

bool joinNeedsAskingAgain() {
    countRefusals();
    return true;
}
uint32_t joinsRefused() { return refused_.load(); }

/* A board with extra memory has megabytes for a game and nothing to win. */
bool stationRestsForCardGames() { return heap_caps_get_total_size(MALLOC_CAP_SPIRAM) == 0; }

}  // namespace SleepPower
