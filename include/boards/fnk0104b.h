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

/* Which touch controller this board wires, as a macro so the preprocessor can
 * act on it. It has to be a macro and not just the profile field: `if
 * constexpr` does not discard in a non-template function, so a capacitive
 * branch mentioning Wire links the whole I2C library into a resistive board.
 * The TouchKind below is derived from this macro rather than stated alongside
 * it, so there is still exactly one statement of the fact. */
#define GUME_TOUCH_CAPACITIVE 1
/* The device part of this image's version: FIRMWARE_VERSION is
 * BRAINO_VERSION "+" this, as semver build metadata, so it names the
 * device without changing which release it is (include/FirmwareVersion.h). */
#define GUME_VERSION_TAG "fnk0104b"

/* This board has an ES8311 codec. Same reasoning as the macro above:
 * preprocessor, not `if constexpr`, so boards without one carry neither
 * Wire nor driver/i2s.h. */
#define GUME_HAS_AUDIO_CODEC 1

/* Freenove FNK0104B -- 2.8-inch ESP32-S3 display board. ILI9341 240x320 IPS
 * panel, FT6336U CAPACITIVE touch over I2C, ES8311 audio codec with a speaker
 * connector, one WS2812 pixel, SDMMC card slot, and an MX1.25 battery header.
 *
 * The A variant is the same board without the touch controller populated. It
 * cannot run Braino -- touch is the only input this firmware has -- and the
 * static_asserts in BoardConfig.h are what say so.
 *
 * Pins are Freenove's own, cross-checked against the hardware with env:s3diag
 * rather than trusted: the display setup from
 * Libraries/FNK0104AB/TFT_eSPI_Setups_v1.3.zip, the touch and audio pins from
 * Tutorial_With_Touch/Sketches. Chip identity was read off the part itself --
 * ESP32-S3 rev v0.2, 16 MB quad flash, 8 MB embedded octal PSRAM (N16R8).
 *
 * The display's own SPI pins are NOT here: TFT_eSPI is configured entirely
 * through `-D` flags in platformio.ini and reads them from there. BoardConfig.h
 * cross-checks the two descriptions so they cannot drift.
 */
inline constexpr BoardProfile BOARD = {
    "Freenove-FNK0104B",
    "FNK",

    /* panel.
     *
     * This board breaks an assumption the other three share: its USB-C sits on
     * a SHORT edge, so rotation 0 -- portrait -- is the orientation with the
     * socket at the bottom, and NO landscape rotation puts it there. Measured
     * on the device: rot 0 is USB-bottom, rot 1 is USB-right, so rot 3 is
     * USB-left. 3 is chosen so the cable exits on the left, away from the hand
     * doing most of the work for a right-handed player. It is an ergonomic
     * choice between two equally correct values, not a derivation. */
    PanelProfile{
        /* nativeWidth          */ 240,
        /* nativeHeight         */ 320,
        /* landscapeRotation    */ 3,
        /* portraitRotation     */ 0,
        /* backlightPin         */ 45,
        /* backlightActiveHigh  */ true,
        /* invertColours        */ false,
    },

    /* touch: FT6336U on I2C, SHARED with the ES8311 audio codec at 0x18. The
     * bus is not private to touch, which matters if anything here ever grows a
     * long transaction.
     *
     * The controller reports the panel's native portrait frame and knows
     * nothing about setRotation(); BoardTouch.cpp owns the rotation into
     * screen space. `reset` must be released before the first transaction or a
     * chip that is present reports as absent. */
    TouchProfile{
        /* kind               */ (GUME_TOUCH_CAPACITIVE
                                     ? TouchKind::CapacitiveFt6336u
                                     : TouchKind::ResistiveXpt2046),
        /* mosi               */ PIN_NONE,
        /* miso               */ PIN_NONE,
        /* sclk               */ PIN_NONE,
        /* cs                 */ PIN_NONE,
        /* irq                */ 17,
/* irqUsable         */ true,
        /* sda                */ 16,
        /* scl                */ 15,
        /* reset              */ 18,
        /* resetExpanderAddress */ 0,
        /* resetExpanderPort    */ 0,
        /* i2cAddress         */ 0x38,
        /* i2cHz              */ 400000,
        /* pressureThreshold  */ 0,
        /* hitSlop            */ 8,
    },

    /* BOOT (IO0), the key the ROM uses to enter serial download mode. Read
     * only at runtime, where it is an ordinary input with an internal
     * pull-up. On this board it sits beside RESET on the long edge. */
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

    /* No SD, deliberately, for now.
     *
     * The slot exists, but it is SDMMC 4-bit (CLK 38, CMD 40, D0 39, D1 41,
     * D2 48, D3 47) and SdProfile describes an SPI card: cs/mosi/miso/sclk.
     * Half-wiring it would be a lie in the profile. PIN_NONE is a supported
     * configuration -- sdReady() is false and optional SD content simply is
     * not loaded, which everything already has defaults for. An SDMMC backend
     * is its own change. */
    SdProfile{
        /* cs    */ PIN_NONE,
        /* mosi  */ PIN_NONE,
        /* miso  */ PIN_NONE,
        /* sclk  */ PIN_NONE,
        /* spiHz */ 0,
    },

    /* No Expand modules share this board's SD lines; nothing to look for. */
    ExpandProbeProfile{
        /* fmRadioAddress */ 0,
        /* fmSda          */ PIN_NONE,
        /* fmScl          */ PIN_NONE,
        /* gpsRx          */ PIN_NONE,
        /* gpsBaud        */ 0,
    },

    /* No RGB LED that this firmware can drive, for now.
     *
     * The board has ONE WS2812 addressable pixel on GPIO42 -- a timed
     * bitstream, not three PWM channels, so RgbLedProfile cannot express it.
     * PIN_NONE means beepOk()/beepError() become no-ops and the screen saver
     * loses its rally colour; nothing else changes. A WS2812 driver behind the
     * same feedback API is its own change. */
    RgbLedProfile{
        /* r           */ PIN_NONE,
        /* g           */ PIN_NONE,
        /* b           */ PIN_NONE,
        /* commonAnode */ false,
        /* expander    */ 0,
    },

    /* ES8311 codec on the SAME I2C bus as touch, at 0x18, plus a five-wire
     * I2S path and an active-LOW amplifier enable on GPIO1.
     *
     * There is no bare speaker pin, and there must not be one: the transducer
     * hangs off the codec's amplifier, not off a GPIO. Three things about this
     * part were established on hardware with env:s3diag and are easy to get
     * wrong -- the amplifier enable is active LOW, MCLK must come from the
     * APLL because 160 MHz will not divide to 6.144 MHz, and the ADC volume
     * register resets to minimum. See src/hal/BoardFeedback.cpp. */
    AudioProfile{
        /* speakerPin          */ PIN_NONE,
        /* codecI2cAddress     */ 0x18,
        /* i2sMclk             */ 4,
        /* i2sBclk             */ 5,
        /* i2sWordSelect       */ 7,
        /* i2sDataOut          */ 8,
        /* i2sDataIn           */ 6,
        /* ampEnablePin        */ 1,
        /* ampEnableActiveLow  */ true,
        /* maxVolume           */ 85,
    },

    /* Battery sense on GPIO9 = ADC1_CH8 on the S3, which matters: ADC2 is
     * unusable while Wi-Fi is associated and this radio comes up for NTP.
     * Freenove's own sketch states the divider as x2.0.
     *
     * Measured here: 3.93 V with a pack fitted on USB, against 4.09-4.16 V on
     * USB with NO pack. The no-pack case reads HIGHER, exactly as on the
     * E32R28T-1 -- so no threshold separates them and this board must not grow
     * an isBatteryPresent() either. The charge-inference constants in
     * BoardPower.cpp were tuned against a different charger and have NOT been
     * validated here. */
    BatteryProfile{
        /* adcPin        */ 9,
        /* dividerRatio  */ 2.0f,
        /* sensorMaxVolts*/ 4.50f,
        /* fuelGaugeAddress */ 0,
    },

    /* 16 MB part, read off the chip. Partitioned partitions.csv for now, which
     * uses 4 MB of it -- consistent with the other boards, and one fewer
     * variable during bring-up. */
    MemoryProfile{
        /* flashBytes */ 16u * 1024u * 1024u,
    },

    /* No expander to park: nothing on this board is behind one. */
    ParkedExpanderProfile{
        /* parkedExpander */ 0,
    },
};
