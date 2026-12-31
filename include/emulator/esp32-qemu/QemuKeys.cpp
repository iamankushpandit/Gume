// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* env:qemu's gamepad, its screen in words and its random numbers.
 *
 * THE KEYS. The profile says a clip-on gamepad of the Attaky Core's is there:
 * two TCA9555 expanders, a half each, whose first port holds eight keys that
 * read low when pressed (hal/modules/GamepadModule.cpp). Those reads are
 * answered here from lines on the second serial port, so the module driver,
 * the job table and the selector run as they do on that board:
 *
 *   key NAME      down until the firmware has read it so for KEY_MS, then up
 *   keydown NAME  down until keyup
 *   keyup NAME
 *
 * NAME is a letter of the profile's layouts: U D L R, A B X Y, < > { }, S T M
 * O. `key` is answered `ok key A`, and then `done` once the firmware has read
 * the key down and read it up again.
 *
 * THE SCREEN. gumeSayControls() is what engine/AppRuntimeControlsLog.cpp calls
 * with each line about the controls on the screen. It goes to the same serial
 * port, apart from the console's, where another task's log line could land
 * inside it.
 *
 * THE RANDOM NUMBERS. The hardware's are the host's here, so a game dealt
 * another board every run and a failure could not be seen again. Every number
 * comes from one fixed start instead. Only here: a die on a board is the
 * hardware's (engine/Entropy.h). */

#include "QemuKeys.h"

#include <Arduino.h>
#include <HardwareSerial.h>
#include <string.h>

#include "QemuPad.h"

namespace {

constexpr uint32_t KEY_MS = 70;

uint8_t held[2] = {0, 0};      // a bit a key, set while it is down
char pressing = 0;             // the key of a `key` not yet let go
uint32_t readDownAt = 0;       // when the firmware first read it down, or 0
bool owesDone = false;         // it is up again and the firmware has not read that

bool find(char name, int& half, uint8_t& bit) {
    for (half = 0; half < 2; ++half) {
        const char* at = name != 0 ? strchr(GumeQemuPad::LAYOUT[half], name) : nullptr;
        if (at == nullptr) continue;
        bit = static_cast<uint8_t>(1u << (at - GumeQemuPad::LAYOUT[half]));
        return true;
    }
    return false;
}

}  // namespace

namespace GumeQemu {

bool isPad(uint16_t address) {
    return address == GumeQemuPad::ADDRESS[0] || address == GumeQemuPad::ADDRESS[1];
}

bool keyCommand(const char* line, void (*say)(const char*)) {
    const bool down = strncmp(line, "keydown ", 8) == 0;
    const bool up = strncmp(line, "keyup ", 6) == 0;
    if (!down && !up && strncmp(line, "key ", 4) != 0) return false;
    const char* name = strchr(line, ' ') + 1;
    int half = 0;
    uint8_t bit = 0;
    if (strlen(name) != 1 || !find(name[0], half, bit)) {
        say("err usage: key NAME | keydown NAME | keyup NAME, one letter of the gamepad's layouts");
        return true;
    }
    if (pressing != 0 || owesDone) {
        say("err busy: the last key is not done");
        return true;
    }
    if (up) {
        held[half] &= static_cast<uint8_t>(~bit);
    } else {
        held[half] |= bit;
    }
    if (!down && !up) {
        pressing = name[0];
        readDownAt = 0;
    }
    char answer[24];
    snprintf(answer, sizeof(answer), "ok %s", line);
    say(answer);
    return true;
}

bool keyRead(uint16_t address, uint8_t reg, uint8_t* into, size_t size, void (*say)(const char*)) {
    if (!isPad(address)) return false;
    const int half = address == GumeQemuPad::ADDRESS[0] ? 0 : 1;
    int of = -1;
    uint8_t bit = 0;
    if (reg == 0 && (pressing != 0 || owesDone)) {
        static char last = 0;
        if (pressing != 0) last = pressing;
        find(last, of, bit);
    }
    if (of == half) {
        if (owesDone) {
            owesDone = false;
            say("done");
        } else if (readDownAt == 0) {
            readDownAt = millis() | 1;
        } else if (millis() - readDownAt >= KEY_MS) {
            /* Let go now, and this read says so. The next one, a turn of the
             * loop later, is where the firmware has acted on it. */
            held[half] &= static_cast<uint8_t>(~bit);
            pressing = 0;
            owesDone = true;
        }
    }
    for (size_t i = 0; i < size; ++i) {
        into[i] = reg + i == 0 ? static_cast<uint8_t>(~held[half]) : 0xFF;
    }
    return true;
}

}  // namespace GumeQemu

extern "C" {

void gumeSayControls(const char* text, size_t length, bool last) {
    Serial1.write(reinterpret_cast<const uint8_t*>(text), length);
    if (last) Serial1.write('\n');
}

uint32_t __wrap_esp_random(void) {
    static uint32_t state = 0x9E3779B9u * 7u;   // xorshift32, never 0
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

void __wrap_esp_fill_random(void* into, size_t length) {
    uint8_t* at = static_cast<uint8_t*>(into);
    for (size_t i = 0; i < length; ++i) at[i] = static_cast<uint8_t>(__wrap_esp_random() >> 11);
}

}  // extern "C"
