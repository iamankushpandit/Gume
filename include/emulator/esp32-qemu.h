// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The board env:qemu is built for: an ESP32 in Espressif's QEMU, which
 * models the chip, its flash and its serial port and nothing on the board
 * around them. Not a board anybody owns, so it is not in include/boards/ --
 * a header there is a claim of support -- and it names no GPIO of its own.
 *
 * It is the E32R28T-1's profile, the reference board env:app is built for,
 * with five things taken away because QEMU cannot answer them; each of the
 * first three stops Braino before it reaches its loop, the fourth stops
 * it every time it makes a sound, and with the fifth it never goes idle:
 *
 *   - the battery sense line. QEMU has no ADC: the first conversion waits
 *     for a done bit that never comes, and the interrupt watchdog reboots
 *     the chip from inside Board::begin().
 *   - the SD slot. There is no card on QEMU's SPI bus to answer a mount.
 *   - the resistive touch panel. With no calibration stored, boot runs the
 *     calibration wizard, which waits for three presses nobody can make.
 *     A capacitive controller needs no calibration, so this profile says the
 *     panel has one, on the resistive controller's own MOSI and CS lines; it
 *     is answered by env:qemu's own touch, which takes its presses from
 *     QEMU's second serial port (include/emulator/esp32-qemu/QemuTouch.cpp).
 *   - the speaker. QEMU has no I2S, and with the speaker on every press
 *     held the loop for three to four seconds -- the watchdog's stall line,
 *     each time a cue played -- while with sound switched off no press did.
 *     The audio task runs above the loop on the loop's core and, with no
 *     DMA to wait for, does not let go of it. With no speaker,
 *     Board::playSound() has nothing to play; the mute logic is the same.
 *   - the BOOT key. QEMU reads its pin low with nothing on it, which is the
 *     key held down for ever, so the saver, sleep and the end of an
 *     administrator's session never came. Home is the gamepad's B.
 *
 * Everything else -- the LED, the panel's own flags -- is the
 * E32R28T-1's, so env:qemu compiles the same firmware the product does for
 * that board, and drives outputs QEMU quietly ignores. The panel is drawn by
 * TFT_eSPI as on the board, into QEMU's virtual RGB panel
 * (include/emulator/esp32-qemu/QemuPanel.h). Its version says +qemu, so no
 * build of it can be taken for the board's.
 *
 * Selected by env:qemu's build_src_flags (platformio.ini), never by a
 * [board_*] section: nothing publishes it, and the web installer must never
 * offer it. tools/esp32_qemu.py is what boots it. */

#include "BoardProfile.h"
#include "emulator/esp32-qemu/QemuPad.h"

/* The E32R28T-1's profile, in a namespace of its own so that this file can
 * define BOARD. Its macros (the audio backend, the touch kind) come with it. */
namespace gume_qemu_base {
#include "boards/e32r28t1.h"
}

#undef GUME_TOUCH_CAPACITIVE
#define GUME_TOUCH_CAPACITIVE 1
#undef GUME_VERSION_TAG
#define GUME_VERSION_TAG "qemu"
#undef GUME_HAS_AUDIO_DAC
#define GUME_HAS_AUDIO_DAC 0

/* What a test in QEMU needs and no board of this kind has: the clip-on
 * gamepad of the Attaky Core, answered from the second serial port
 * (esp32-qemu/QemuKeys.cpp), so that the d-pad's selector is there and is
 * played by its keys through the same driver as on that board; and the
 * controls on the screen said in words (engine/AppRuntimeControlsLog.cpp). */
#undef GUME_HAS_NAV_KEYS
#define GUME_HAS_NAV_KEYS 1
#undef GUME_HAS_ATTAKY_MODULES
#define GUME_HAS_ATTAKY_MODULES 1
#define GUME_SAYS_CONTROLS 1

inline constexpr BoardProfile BOARD = [] {
    BoardProfile board = gume_qemu_base::BOARD;
    board.name = "QEMU ESP32";
    board.idTag = "QEMU";

    board.battery.adcPin = PIN_NONE;
    board.sd.cs = PIN_NONE;
    board.audio.speakerPin = PIN_NONE;
    board.audio.ampEnablePin = PIN_NONE;
    board.audio.maxVolume = 0;
    board.button.bootPin = PIN_NONE;

    board.touch.kind = TouchKind::CapacitiveFt6336u;
    board.touch.sda = board.touch.mosi;
    board.touch.scl = board.touch.cs;
    board.touch.i2cAddress = 0x38;      // the FT6336U's, as the S3 boards state it
    board.touch.i2cHz = 400000;

    board.gamepad.padLeftExpander = GumeQemuPad::ADDRESS[0];
    board.gamepad.padRightExpander = GumeQemuPad::ADDRESS[1];
    board.gamepad.padLeftLayout = GumeQemuPad::LAYOUT[0];
    board.gamepad.padRightLayout = GumeQemuPad::LAYOUT[1];
    board.gamepad.faceLayout = "STOM";
    board.gamepad.faceShapes = "UDOS";
    return board;
}();
