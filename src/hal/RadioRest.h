// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* GIVING A RADIO BACK, A STEP AT A TIME, WITH A REST BETWEEN THE STEPS.
 *
 * An ESP32's Wi-Fi and Bluetooth share one antenna, and a timer of the Wi-Fi
 * driver's shares it out. Either radio stopped and given back at once leaves
 * that timer running over something that is no longer there: Wi-Fi logged
 * `timeout when WiFi un-init, type=4` and lost 48 bytes each time, and
 * Bluetooth's end was a call through a null pointer, which restarted the
 * console. Measured on the 2.8-inch board, on a real network, 200 rounds
 * each: with REST_MS between the stop and the giving back neither happened
 * once, whatever the other radio was doing; 50 ms was not enough.
 *
 * So the order is: off the air, a rest, given back, a rest before a new
 * start. This keeps the times and nothing else. BleBeacon.cpp uses one for
 * Bluetooth and Board one for Wi-Fi, each from its own tick on the loop task,
 * so that no frame waits for a rest. Pure: test/host/radio_rest_test.cpp. */

#include <stdint.h>

class RadioRest {
public:
    static constexpr uint32_t REST_MS = 100;

    enum class Stage : uint8_t {
        Here,      // the radio's software is there, on the air or free to go on it
        Quiet,     // off the air, and still there
        Away,      // given back, with its memory
    };

    Stage stage() const { return stage_; }

    /* Off the air: the first step has been made. */
    void quiet(uint32_t now) { set(Stage::Quiet, now); }
    /* It may be given back now. */
    bool mayGiveBack(uint32_t now) const { return stage_ == Stage::Quiet && rested(now); }
    void givenBack(uint32_t now) { set(Stage::Away, now); }
    /* It may start again now. One that was not given back yet has nothing to
     * wait for: it only goes back on the air. */
    bool mayStart(uint32_t now) const { return stage_ != Stage::Away || rested(now); }
    void started() { stage_ = Stage::Here; }

private:
    void set(Stage stage, uint32_t now) {
        stage_ = stage;
        sinceMs_ = now;
    }
    bool rested(uint32_t now) const { return now - sinceMs_ >= REST_MS; }

    Stage stage_ = Stage::Here;
    uint32_t sinceMs_ = 0;
};
