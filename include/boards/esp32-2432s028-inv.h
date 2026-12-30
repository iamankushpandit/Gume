// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "BoardProfile.h"

/* Resistive XPT2046 on its own bit-banged bus. See e32r28t1.h for why this is
 * a macro and not only a profile field. */
#define GUME_TOUCH_CAPACITIVE 0
/* The device part of this image's version: FIRMWARE_VERSION is
 * BRAINO_VERSION "+" this, as semver build metadata, so it names the
 * device without changing which release it is (include/FirmwareVersion.h). */
#define GUME_VERSION_TAG "2432s028-inv"

#define GUME_HAS_AUDIO_CODEC 0
/* DAC audio on GPIO26, with the touch clock on the other DAC pad, GPIO25.
 * That is the combination 5.5.0 got wrong; beginAudio() now hands GPIO25 back
 * once the driver is up. Same arrangement as the E32R28T-1 -- see e32r28t1.h
 * for the full account. */
#define GUME_HAS_AUDIO_DAC   1

/* ESP32-2432S028, dual-USB, INVERTING PANEL. 2.8-inch, 240x320.
 *
 * The one CYD variant this firmware supports, and the reason it has its own
 * file rather than a generic CYD profile. The 2.8-inch "cheap yellow display" ships with at
 * least three different combinations of panel and backlight behind the same
 * silkscreen, and they are not distinguishable by looking at the board:
 *
 *   micro-USB, ILI9341, backlight IO21, no inversion  (ESP32-2432S028R)
 *   dual-USB, ST7789, backlight IO27                   (the Rv3)
 *   this file: dual-USB, ILI9341 sequence + runtime inversion,
 *              backlight IO21                          (MEASURED)
 *
 * Only this one is supported. Profiles for the other two existed until
 * 5.10.0 and were removed unrun: nobody here owns either board.
 *
 * HOW THIS ONE WAS ESTABLISHED. Every combination was flashed onto one board
 * and the screen looked at:
 *
 *   ILI9341, no inversion          draws perfectly, every colour flipped --
 *                                  dark theme white, green purple, blue salmon
 *   ILI9341 + TFT_INVERT_COLORS    identical; the macro does nothing here
 *   ILI9341 + invertColours        CORRECT
 *   ST7789 + TFT_INVERT_COLORS     wrong colours
 *   ST7789 (its own profile, IO27) completely dark screen
 *
 * TWO TRAPS WORTH CARRYING AWAY. TFT_eSPI's `TFT_INVERT_COLORS` macro is read
 * ONLY by its ST7789 and ST7735 init sequences, so on an ILI9341 build it is
 * silently inert -- it was tried twice here and read as the flag being
 * ignored. `invertColours` below is a runtime invertDisplay() in
 * Board::begin() and works under any driver. And a wrong backlight pin gives a
 * dark panel while Wi-Fi, BLE, NVS, touch and the screen saver all run
 * perfectly, so the serial log looks healthy and it reads as a dead board.
 *
 * WHAT IS MEASURED AND WHAT IS NOT:
 *
 *   measured   panel, colour inversion, backlight IO21, touch, rotation,
 *              4MB flash and no PSRAM (from the chip, see the [boot] lines)
 *   published  RGB LED red IO4 / green IO16 / blue IO17, and GPIO34 as the
 *              light sensor (LDR) -- Random Nerd Tutorials' CYD guide, which
 *              is the reference for this family (docs/boards/)
 *   inherited  SD pins, taken from the E32R28T-1
 *
 * Until 5.10.0 the LED and battery were inherited from the E32R28T-1 too,
 * and both were wrong for a CYD: the LED had red and green crossed, and
 * GPIO34 was read as a battery through a 2:1 divider when on this board it
 * is a photoresistor -- so the gauge showed a light level as a charge. This
 * board has no battery sense line, and the gauge now says so by showing no
 * digits. Neither the LED order nor the absence of a battery line has been
 * checked on the board here yet; both follow the published pin map.
 *
 * The display's own SPI pins are not here -- TFT_eSPI reads them from the `-D`
 * flags in platformio.ini, and BoardConfig.h cross-checks the two.
 */
inline constexpr BoardProfile BOARD = {
    "ESP32-2432S028-inv",
    "CYDINV",

    /* 3 is landscape with the USB edge at the bottom, as on the E32R28T-1.
     * Board::pollTouch() compensates for every rotation, so don't hand-correct
     * in game code. */
    PanelProfile{
        /* nativeWidth          */ 240,
        /* nativeHeight         */ 320,
        /* landscapeRotation    */ 3,
        /* portraitRotation     */ 0,
        /* backlightPin         */ 21,
        /* backlightActiveHigh  */ true,
        /* invertColours        */ true,
    },

    /* Measured working on this board. */
    TouchProfile{
        /* kind               */ (GUME_TOUCH_CAPACITIVE
                                     ? TouchKind::CapacitiveFt6336u
                                     : TouchKind::ResistiveXpt2046),
        /* mosi               */ 32,
        /* miso               */ 39,
        /* sclk               */ 25,
        /* cs                 */ 33,
        /* irq                */ 36,
        /* irqUsable          */ true,
        /* sda                */ PIN_NONE,
        /* scl                */ PIN_NONE,
        /* reset              */ PIN_NONE,
        /* resetExpanderAddress */ 0,
        /* resetExpanderPort    */ 0,
        /* i2cAddress         */ 0,
        /* i2cHz              */ 0,
        /* pressureThreshold  */ 350,
        /* hitSlop            */ 8,
    },

    ButtonProfile{
        /* bootPin   */ 0,
        /* activeLow */ true,
    },

    /* keys: none. Touch and the BOOT key are the whole of the input. */
    KeysProfile{
        /* keyExpander   */ 0,
        /* keyUp         */ PIN_NONE,
        /* keyDown       */ PIN_NONE,
        /* keyLeft       */ PIN_NONE,
        /* keyRight      */ PIN_NONE,
        /* keyEnter      */ PIN_NONE,
        /* keyBack       */ PIN_NONE,
        /* keyPower      */ PIN_NONE,
        /* keysActiveLow */ true,
    },

    /* keyboard: none. */
    KeyboardProfile{
        /* keyboardLeft  */ 0,
        /* keyboardRight */ 0,
        /* leftLayout    */ nullptr,
        /* rightLayout   */ nullptr,
    },

    /* gamepad: none. */
    GamepadProfile{
        /* padLeftExpander  */ 0,
        /* padRightExpander */ 0,
        /* padLeftLayout    */ nullptr,
        /* padRightLayout   */ nullptr,
        /* faceLayout       */ nullptr,
        /* faceShapes       */ nullptr,
    },

    /* Inherited from the E32R28T-1; not exercised on this board. */
    SdProfile{
        /* cs    */ 5,
        /* mosi  */ 23,
        /* miso  */ 19,
        /* sclk  */ 18,
        /* spiHz */ 16000000,
    },

    /* No Expand modules share this board's SD lines; nothing to look for. */
    ExpandProbeProfile{
        /* fmRadioAddress */ 0,
        /* fmSda          */ PIN_NONE,
        /* fmScl          */ PIN_NONE,
        /* gpsRx          */ PIN_NONE,
        /* gpsBaud        */ 0,
    },

    /* The CYD's published order -- see the note above. Common anode. */
    RgbLedProfile{
        /* r           */ 4,
        /* g           */ 16,
        /* b           */ 17,
        /* commonAnode */ true,
        /* expander    */ 0,
        /* pixel       */ PIN_NONE,
    },

    /* GPIO26 (DAC channel 2) feeds an onboard SC8002B amplifier and the JST
     * 1.25 speaker connector. The amplifier has no enable line to drive --
     * confirmed by the owner. maxVolume 75 is the CYD ceiling set by ear. */
    AudioProfile{
        /* speakerPin          */ 26,
        /* codecI2cAddress     */ 0,
        /* i2sMclk             */ PIN_NONE,
        /* i2sBclk             */ PIN_NONE,
        /* i2sWordSelect       */ PIN_NONE,
        /* i2sDataOut          */ PIN_NONE,
        /* i2sDataIn           */ PIN_NONE,
        /* ampEnablePin        */ PIN_NONE,
        /* ampEnableActiveLow  */ false,
        /* maxVolume           */ 75,
    },

    /* No battery sense. GPIO34 on a CYD is the light sensor, not a battery
     * divider; reading it as one showed a light level as a charge. PIN_NONE
     * makes the gauge show no digits, which is the honest answer. */
    BatteryProfile{
        /* adcPin        */ PIN_NONE,
        /* dividerRatio  */ 0.0f,
        /* sensorMaxVolts*/ 0.0f,
        /* fuelGaugeAddress */ 0,
    },

    /* 4 MB part, partitions.csv: 3.5 MB for the app. Read back from the chip at
     * boot -- see the [boot] mac=... flash= line. */
    MemoryProfile{
        /* flashBytes */ 4u * 1024u * 1024u,
    },

    /* No expander to park: nothing on this board is behind one. */
    ParkedExpanderProfile{
        /* parkedExpander */ 0,
    },
};
