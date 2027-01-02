// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* env:qemu's touch: the FT6336U the firmware asks for, answered from taps
 * sent to the second UART.
 *
 * QEMU models no touch controller, and env:qemu's profile says the touch is
 * an FT6336U at 0x38 so the resistive calibration wizard is not waited on
 * (esp32-qemu.h). The firmware reads it exactly as on the Freenove board:
 * Wire writes the status register's number and reads five bytes back, which
 * in the Arduino core is one call to i2cWriteReadNonStop(). env:qemu links
 * with --wrap for that call and its two siblings, so a transfer to 0x38
 * comes here and every other address goes on to the core as before. The
 * firmware's own code -- BoardTouch.cpp's read, its mapping, pollTouch()'s
 * rotations -- runs unchanged; only the chip is imitated.
 *
 * What it is told comes on UART1 (QEMU's second -serial), one line each:
 *
 *   tap X Y        press at X,Y for TAP_MS, then let go
 *   hold X Y MS    press at X,Y for MS milliseconds, then let go
 *   down X Y       press, and keep pressing (a drag goes on with move)
 *   move X Y       the finger moves while it is down
 *   up             let go
 *   turn           nothing: answered once a turn of the firmware's loop, and
 *                  after what that turn said about its screen
 *
 * and the gamepad's keys, which are QemuKeys.cpp's, and the data storage
 * filled up, which is QemuFiles.cpp's.
 *
 * X and Y are the screen as it shows now, the way the screendump shows it:
 * the inverse of BoardTouch.cpp's mapping for the panel model's rotation.
 * Every line is answered on the same UART -- `ok tap 160 120`, or `err ...`
 * -- and a tap or a hold is answered again, `done`, once the firmware has
 * read the press and then read it let go. That is what lets a walk wait for
 * the screen rather than for the clock.
 *
 * The serial console on UART0 is the product's and has no tap command; this
 * file is linked into env:qemu alone, and tools/check_platforms.py --elf
 * fails on a product image that carries it. */

#include <Arduino.h>
#include <HardwareSerial.h>
#include <esp32-hal-i2c.h>
#include <stdio.h>
#include <string.h>

#include "QemuFiles.h"
#include "QemuKeys.h"
#include "QemuPanel.h"

namespace {

constexpr uint16_t FT_ADDRESS = 0x38;  // esp32-qemu.h's touch.i2cAddress
constexpr uint32_t TAP_MS = 120;
constexpr int UART_RX = 35;  // unused by env:qemu's profile; RX only
constexpr int UART_TX = 27;  // unused by env:qemu's profile
constexpr uint32_t UART_BAUD = 115200;

struct Finger {
    bool down = false;
    uint16_t x = 0, y = 0;      // on the screen as shown
    uint32_t releaseAt = 0;     // 0: held until `up`
    bool releaseDue = false;
    bool owesDone = false;      // a tap or hold not yet answered `done`
    bool pressSeen = false;     // the firmware has read this press
};

Finger finger;
bool greeted = false;
char line[48];
size_t lineLen = 0;
uint8_t pointer = 0;  // register pointer for a bare read

/* Screen as shown to the FT6336U's own coordinates: the inverse of
 * Board::mapTouch() (raw to landscape) and Board::pollTouch() (landscape to
 * the rotation), for the rotation the panel model was last turned to. */
void toRaw(uint16_t sx, uint16_t sy, uint16_t& rx, uint16_t& ry) {
    const int w = TFT_WIDTH;   // the glass's short side, 240
    const int h = TFT_HEIGHT;  // its long side, 320
    int x = 0, y = 0;
    switch (GumeQemu::viewRotation()) {
        case 0: x = sx; y = sy; break;
        case 2: x = w - 1 - sx; y = h - 1 - sy; break;
        case 3: x = sy; y = h - 1 - sx; break;
        case 1:
        default: x = w - 1 - sy; y = sx; break;
    }
    rx = static_cast<uint16_t>(constrain(x, 0, w - 1));
    ry = static_cast<uint16_t>(constrain(y, 0, h - 1));
}

void reply(const char* text) {
    Serial1.print(text);
    Serial1.print('\n');
}

bool readXY(const char* args, unsigned& x, unsigned& y, unsigned* ms) {
    char tail = 0;
    if (ms != nullptr) {
        return sscanf(args, "%u %u %u %c", &x, &y, ms, &tail) == 3 && x < 1024 && y < 1024;
    }
    return sscanf(args, "%u %u %c", &x, &y, &tail) == 2 && x < 1024 && y < 1024;
}

void obey(const char* cmd) {
    char echo[64];
    snprintf(echo, sizeof(echo), "ok %s", cmd);
    unsigned x = 0, y = 0, ms = 0;
    if (strncmp(cmd, "tap ", 4) == 0 || strncmp(cmd, "hold ", 5) == 0) {
        const bool tap = cmd[0] == 't';
        if (!readXY(cmd + (tap ? 4 : 5), x, y, tap ? nullptr : &ms) || (!tap && ms == 0)) {
            reply("err usage: tap X Y | hold X Y MS");
            return;
        }
        if (finger.owesDone) {
            reply("err busy: the last tap is not done");
            return;
        }
        finger = Finger{};
        finger.down = true;
        finger.x = static_cast<uint16_t>(x);
        finger.y = static_cast<uint16_t>(y);
        finger.releaseAt = millis() + (tap ? TAP_MS : ms);
        finger.owesDone = true;
        reply(echo);
    } else if (strncmp(cmd, "down ", 5) == 0 || strncmp(cmd, "move ", 5) == 0) {
        if (!readXY(cmd + 5, x, y, nullptr)) {
            reply("err usage: down X Y | move X Y");
            return;
        }
        if (cmd[0] == 'm' && !finger.down) {
            reply("err up: move needs down first");
            return;
        }
        finger.down = true;
        finger.x = static_cast<uint16_t>(x);
        finger.y = static_cast<uint16_t>(y);
        finger.releaseAt = 0;
        reply(echo);
    } else if (strcmp(cmd, "up") == 0) {
        finger.down = false;
        finger.releaseAt = 0;
        reply(echo);
    } else if (strcmp(cmd, "turn") == 0) {
        reply(echo);
    } else if (strcmp(cmd, "still") == 0) {
        /* Hold the loop at its top, between two frames, for a photograph:
         * the panel is drawn on directly, and a picture taken at any other
         * moment may be of half a frame. Until the next line, or two
         * seconds, which is well inside the firmware's stall line. */
        reply(echo);
        const uint32_t since = millis();
        while (millis() - since < 2000) {
            if (Serial1.available() > 0) {
                if (Serial1.read() == '\n') break;
            } else {
                delay(1);
            }
        }
        reply("ok go");
    } else if (cmd[0] != 0 && !GumeQemu::keyCommand(cmd, reply) && !GumeQemu::fileCommand(cmd, reply) &&
               !GumeQemu::signCommand(cmd, reply)) {
        reply("err unknown: tap, hold, down, move, up, turn, still, key, keydown, keyup, record, has, fill, empty, signature");
    }
}

void listen() {
    if (!greeted) {
        greeted = true;
        reply("ready");
    }
    while (Serial1.available() > 0) {
        const int c = Serial1.read();
        if (c == '\r') continue;
        if (c == '\n') {
            line[lineLen] = 0;
            obey(line);
            lineLen = 0;
        } else if (lineLen + 1 < sizeof(line)) {
            line[lineLen++] = static_cast<char>(c);
        }
    }
}

/* One read of the controller, as the firmware makes it each frame: the
 * finger's state now, with a tap let go once its time is up. A tap answers
 * `done` only after a read reported it down and a later one reported it up,
 * so the firmware has seen the whole press. */
void registers(uint8_t regs[16]) {
    listen();
    memset(regs, 0, 16);
    if (finger.down && finger.releaseAt != 0 && finger.pressSeen &&
        static_cast<int32_t>(millis() - finger.releaseAt) >= 0) {
        finger.down = false;
        finger.releaseDue = true;
    }
    if (finger.down) {
        uint16_t rx = 0, ry = 0;
        toRaw(finger.x, finger.y, rx, ry);
        regs[0x02] = 1;  // TD_STATUS: one point
        regs[0x03] = static_cast<uint8_t>((2u << 6) | ((rx >> 8) & 0x0F));  // contact
        regs[0x04] = static_cast<uint8_t>(rx);
        regs[0x05] = static_cast<uint8_t>((ry >> 8) & 0x0F);
        regs[0x06] = static_cast<uint8_t>(ry);
        finger.pressSeen = true;
    } else if (finger.releaseDue) {
        finger.releaseDue = false;
        if (finger.owesDone) {
            finger.owesDone = false;
            reply("done");
        }
    }
}

}  // namespace

/* The second UART, started before setup(): the Arduino core calls this
 * (weak, and empty) once the chip is up. Its driver and queues are held for
 * as long as the emulator runs, and started at the first touch read instead
 * they were taken after the first screen had opened, so leaving that screen
 * was logged as heap it had kept. `ready` still waits for the first read,
 * which is what a walk waits for. */
extern "C" void initVariant(void) {
    Serial1.begin(UART_BAUD, SERIAL_8N1, UART_RX, UART_TX);
}

extern "C" {

esp_err_t __real_i2cWriteReadNonStop(uint8_t, uint16_t, const uint8_t*, size_t, uint8_t*,
                                     size_t, uint32_t, size_t*);
esp_err_t __real_i2cWrite(uint8_t, uint16_t, const uint8_t*, size_t, uint32_t);
esp_err_t __real_i2cRead(uint8_t, uint16_t, uint8_t*, size_t, uint32_t, size_t*);

esp_err_t __wrap_i2cWriteReadNonStop(uint8_t num, uint16_t address, const uint8_t* wbuff,
                                     size_t wsize, uint8_t* rbuff, size_t rsize,
                                     uint32_t timeOutMillis, size_t* readCount) {
    if (GumeQemu::isPad(address)) {
        if (wsize > 0) pointer = wbuff[0];
        GumeQemu::keyRead(address, pointer, rbuff, rsize, reply);
        if (readCount != nullptr) *readCount = rsize;
        return ESP_OK;
    }
    if (address != FT_ADDRESS) {
        return __real_i2cWriteReadNonStop(num, address, wbuff, wsize, rbuff, rsize,
                                          timeOutMillis, readCount);
    }
    uint8_t regs[16];
    registers(regs);
    uint8_t at = wsize > 0 ? wbuff[0] : pointer;
    for (size_t i = 0; i < rsize; ++i) {
        rbuff[i] = at < sizeof(regs) ? regs[at] : 0;
        ++at;
    }
    if (readCount != nullptr) *readCount = rsize;
    return ESP_OK;
}

esp_err_t __wrap_i2cWrite(uint8_t num, uint16_t address, const uint8_t* buff, size_t size,
                          uint32_t timeOutMillis) {
    if (address != FT_ADDRESS && !GumeQemu::isPad(address)) {
        return __real_i2cWrite(num, address, buff, size, timeOutMillis);
    }
    if (size > 0) pointer = buff[0];  // a probe or a setting: acknowledged
    return ESP_OK;
}

esp_err_t __wrap_i2cRead(uint8_t num, uint16_t address, uint8_t* buff, size_t size,
                         uint32_t timeOutMillis, size_t* readCount) {
    if (address != FT_ADDRESS && !GumeQemu::isPad(address)) {
        return __real_i2cRead(num, address, buff, size, timeOutMillis, readCount);
    }
    return __wrap_i2cWriteReadNonStop(num, address, nullptr, 0, buff, size, timeOutMillis,
                                      readCount);
}

}  // extern "C"
