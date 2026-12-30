// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>

#include "BoardProfile.h"

/* Selects the one board this build targets, and checks that its description
 * agrees with TFT_eSPI's.
 *
 * `GUME_BOARD_HEADER` comes from platformio.ini -- one flag per `[board_*]`
 * section, naming a header in `include/boards/`. Nothing else here is
 * board-specific: the constants below are *derived* from the selected profile
 * so that a new board changes one header and one ini section, never this file.
 */
#ifndef GUME_BOARD_HEADER
#error "No board selected. Define GUME_BOARD_HEADER (see platformio.ini and docs/PORTING.md)."
#endif

/* SCons reads no name out of a macro, so it does not follow this include:
 * tools/board_signature.py is what builds the sources again when the board's
 * header changes. */
#include GUME_BOARD_HEADER

/* Audio backend defaults, so every translation unit can test these without
 * knowing which board it is compiling for. A board header states the backend
 * it has; a board with no speaker path states neither and gets zero for both.
 * Kept here rather than in BoardAudio.cpp because Board.cpp tests them too --
 * the DAC owns its pad and must not have it configured as a plain GPIO first. */
#ifndef GUME_HAS_AUDIO_CODEC
#define GUME_HAS_AUDIO_CODEC 0
#endif
#ifndef GUME_HAS_AUDIO_DAC
#define GUME_HAS_AUDIO_DAC 0
#endif
/* A bare I2S amplifier: no codec to configure and no built-in DAC, just BCLK,
 * word select and data into a part such as the NS4168 that decodes standard
 * I2S on its own. The Attaky Core's Media I/O module is the first. */
#ifndef GUME_HAS_AUDIO_I2S
#define GUME_HAS_AUDIO_I2S 0
#endif

/* "Does this board have an audio path at all", as one macro, so that the
 * synthesiser and the Board:: entry points guard on the question they mean
 * rather than on a list of backends that has to grow in a dozen places. */
#define GUME_HAS_AUDIO (GUME_HAS_AUDIO_CODEC || GUME_HAS_AUDIO_DAC || GUME_HAS_AUDIO_I2S)

static_assert((GUME_HAS_AUDIO_CODEC ? 1 : 0) + (GUME_HAS_AUDIO_DAC ? 1 : 0) +
                  (GUME_HAS_AUDIO_I2S ? 1 : 0) <= 1,
    "A board states at most one audio backend: GUME_HAS_AUDIO_CODEC, "
    "GUME_HAS_AUDIO_DAC or GUME_HAS_AUDIO_I2S. They drive the same I2S port.");

/* ---- Code only some boards carry ------------------------------------------
 *
 * A board header defines these to 1 for what it has; every other board gets 0
 * here, and the code behind each one -- whole files, members, virtuals, the
 * runtime's routing -- is preprocessed out of its image rather than switched
 * off inside it. A profile field alone cannot do that: `if (BOARD.hasX())` on
 * a constant still compiles both arms, and the declarations they need stay in
 * every class. The Attaky Core is the only board that defines any of them
 * today; see include/boards/attaky-core.h for what each covers.
 *
 * The profile and the macro state one fact twice, so they are checked against
 * each other below in both directions -- a macro with nothing in the profile
 * is code with nothing to drive, and a profile entry with no macro is
 * hardware the image silently cannot see. */
#ifndef GUME_HAS_IO_EXPANDER
#define GUME_HAS_IO_EXPANDER 0
#endif
#ifndef GUME_HAS_PIXEL_LED
#define GUME_HAS_PIXEL_LED 0
#endif
#ifndef GUME_HAS_NAV_KEYS
#define GUME_HAS_NAV_KEYS 0
#endif
#ifndef GUME_HAS_KEYBOARD
#define GUME_HAS_KEYBOARD 0
#endif
#ifndef GUME_HAS_ATTAKY_MODULES
#define GUME_HAS_ATTAKY_MODULES 0
#endif
/* Whether the image says which controls are on its screen, for a test that
 * reads them (engine/AppRuntimeControlsLog.cpp). Never a board's: env:qemu's
 * profile alone turns it on, and check_platforms.py reads every product
 * image to see that none carries it. */
#ifndef GUME_SAYS_CONTROLS
#define GUME_SAYS_CONTROLS 0
#endif
static_assert(!GUME_SAYS_CONTROLS || GUME_HAS_NAV_KEYS,
    "GUME_SAYS_CONTROLS reads the controls the d-pad's selector keeps, so it "
    "needs GUME_HAS_NAV_KEYS");

/* Fields spelled out rather than read through the has...() members, for the
 * GCC 8 -Os reason given at the Expand-probe assert further down. */
static_assert(((BOARD.touch.resetExpanderAddress != 0 || BOARD.rgb.expander != 0 ||
                BOARD.keys.keyExpander != 0 || BOARD.parked.parkedExpander != 0) ? 1 : 0) ==
                  (GUME_HAS_IO_EXPANDER ? 1 : 0),
    "GUME_HAS_IO_EXPANDER must be 1 exactly when the profile puts the touch "
    "reset, the RGB LED or the navigation keys on an AW9523, or names one to "
    "park as inputs");
static_assert((BOARD.rgb.pixel != PIN_NONE ? 1 : 0) == (GUME_HAS_PIXEL_LED ? 1 : 0),
    "GUME_HAS_PIXEL_LED must be 1 exactly when the profile's status LED is an "
    "addressable pixel");
static_assert(BOARD.rgb.pixel == PIN_NONE
                  || (BOARD.rgb.r == PIN_NONE && BOARD.rgb.g == PIN_NONE
                      && BOARD.rgb.b == PIN_NONE && BOARD.rgb.expander == 0),
    "a pixel LED has one data line: r, g and b are PIN_NONE and expander is 0");
static_assert(((BOARD.keys.keyExpander != 0 || BOARD.gamepad.padLeftExpander != 0) ? 1 : 0) ==
                  (GUME_HAS_NAV_KEYS ? 1 : 0),
    "GUME_HAS_NAV_KEYS must be 1 exactly when the profile has navigation keys "
    "or a gamepad that could be clipped on");
static_assert((BOARD.keyboard.keyboardLeft != 0 ? 1 : 0) == (GUME_HAS_KEYBOARD ? 1 : 0),
    "GUME_HAS_KEYBOARD must be 1 exactly when the profile has a keyboard");
static_assert(((BOARD.keyboard.keyboardLeft != 0 || BOARD.gamepad.padLeftExpander != 0 ||
                BOARD.battery.fuelGaugeAddress != 0 || BOARD.expandProbe.fmRadioAddress != 0 ||
                BOARD.expandProbe.gpsRx != PIN_NONE) ? 1 : 0) ==
                  (GUME_HAS_ATTAKY_MODULES ? 1 : 0),
    "GUME_HAS_ATTAKY_MODULES must be 1 exactly when the profile names a module "
    "that may be clipped on: a keyboard, a gamepad, a fuel gauge or an Expand "
    "module to look for");
static_assert(!(GUME_HAS_IO_EXPANDER || GUME_HAS_ATTAKY_MODULES) || GUME_TOUCH_CAPACITIVE,
    "expanders and modules ride the capacitive touch controller's I2C bus, "
    "which only a capacitive build brings up");

#if GUME_HAS_AUDIO_I2S
static_assert(BOARD.audio.i2sBclk != PIN_NONE && BOARD.audio.i2sWordSelect != PIN_NONE &&
                  BOARD.audio.i2sDataOut != PIN_NONE,
    "GUME_HAS_AUDIO_I2S needs i2sBclk, i2sWordSelect and i2sDataOut in the "
    "board's AudioProfile -- an amplifier with no codec is clocked by those "
    "three lines and nothing else.");
static_assert(!BOARD.audio.hasCodec(),
    "GUME_HAS_AUDIO_I2S is the backend for an amplifier with NO codec. A board "
    "with codecI2cAddress set wants GUME_HAS_AUDIO_CODEC.");
#endif

/* ---- The built-in DAC claims BOTH of its pads, not just the one you asked for
 *
 * GPIO25 is DAC channel 1 and GPIO26 is DAC channel 2. Bringing I2S up in
 * I2S_MODE_DAC_BUILT_IN routes the DAC subsystem onto those pads and takes
 * them off the GPIO matrix -- narrowing the channel with i2s_set_dac_mode()
 * chooses which one carries the samples, NOT which one is claimed.
 *
 * 5.5.0 shipped with DAC audio enabled on the E32R28T-1 and ESP32-2432S028R,
 * whose resistive touch clock is GPIO25. Board::begin() configures touch and
 * then calls beginAudio() forty lines later, so audio quietly took the touch
 * clock: a console that drew perfectly and could not be touched. It reached a
 * public release because the only board the audio work was tested on was the
 * 4-inch, whose touch is on GPIO14 -- the board that would have shown the
 * fault was the one nobody flashed.
 *
 * A board may put its SPEAKER on a DAC pad -- that is the whole point. Since
 * 5.10.0 the OTHER pad may carry a touch pin: beginAudio() switches the unused
 * DAC channel off and returns its pad to the GPIO matrix once the driver is up
 * (and logs the pad's state either side), and Board::begin() re-applies the
 * resistive touch pin setup after beginAudio(). That is what gives the two
 * 2.8-inch boards their sound back. Touch on the speaker's own pad, and
 * anything else on either pad, is still a compile error: nothing re-asserts
 * those after audio comes up. */
#if GUME_HAS_AUDIO_DAC
constexpr bool gumeOnDacPad(int8_t pin) { return pin == 25 || pin == 26; }
constexpr bool gumeOnSpeakerPad(int8_t pin) { return pin == BOARD.audio.speakerPin; }

static_assert(!gumeOnSpeakerPad(BOARD.touch.sclk) && !gumeOnSpeakerPad(BOARD.touch.mosi) &&
              !gumeOnSpeakerPad(BOARD.touch.miso) && !gumeOnSpeakerPad(BOARD.touch.cs) &&
              !gumeOnSpeakerPad(BOARD.touch.irq),
    "GUME_HAS_AUDIO_DAC: a touch pin is on the speaker's DAC pad. The DAC "
    "drives that pad for as long as audio is up.");
static_assert(!gumeOnDacPad(BOARD.panel.backlightPin),
    "GUME_HAS_AUDIO_DAC: the backlight is on a DAC pad (GPIO25/26).");
static_assert(!gumeOnDacPad(BOARD.sd.cs) && !gumeOnDacPad(BOARD.sd.mosi) &&
              !gumeOnDacPad(BOARD.sd.miso) && !gumeOnDacPad(BOARD.sd.sclk),
    "GUME_HAS_AUDIO_DAC: an SD pin is on a DAC pad (GPIO25/26).");
static_assert(!gumeOnDacPad(BOARD.rgb.r) && !gumeOnDacPad(BOARD.rgb.g) &&
              !gumeOnDacPad(BOARD.rgb.b),
    "GUME_HAS_AUDIO_DAC: an RGB LED pin is on a DAC pad (GPIO25/26).");
static_assert(!gumeOnDacPad(BOARD.battery.adcPin),
    "GUME_HAS_AUDIO_DAC: battery sense is on a DAC pad (GPIO25/26).");
static_assert(!gumeOnDacPad(BOARD.button.bootPin),
    "GUME_HAS_AUDIO_DAC: the BOOT key is on a DAC pad (GPIO25/26).");
static_assert(BOARD.audio.speakerPin == 25 || BOARD.audio.speakerPin == 26,
    "GUME_HAS_AUDIO_DAC needs a speakerPin on GPIO25 or GPIO26 -- those are the "
    "only two pins the ESP32 built-in DAC reaches.");
#endif

/* The canvas the playable games are drawn on. This is a property of the
 * *games*, not of any board -- they were authored against it and position
 * things by arithmetic on it. It is the floor a panel has to clear to be
 * supportable at all, which is why it is stated here rather than derived. */
constexpr int16_t GAME_CANVAS_WIDTH = 320;
constexpr int16_t GAME_CANVAS_HEIGHT = 240;

/* TFT_eSPI is configured through its own `-D` flags, so the panel is described
 * twice: once for the driver, once for us. These asserts are what stops the
 * two from drifting.
 *
 * The backlight one earns its keep on its own. With the wrong TFT_BL the panel
 * is completely dark while Wi-Fi, BLE, NVS, the LED and the screen saver all
 * run perfectly, so the serial log looks healthy and it reads as a dead
 * screen. Catching it at compile time costs nothing; catching it on the bench
 * costs an afternoon. */
#if defined(TFT_WIDTH) && defined(TFT_HEIGHT)
static_assert(BOARD.panel.nativeWidth == TFT_WIDTH,
              "board profile disagrees with TFT_WIDTH in platformio.ini");
static_assert(BOARD.panel.nativeHeight == TFT_HEIGHT,
              "board profile disagrees with TFT_HEIGHT in platformio.ini");
#endif
#if defined(TFT_BL)
static_assert(BOARD.panel.backlightPin == TFT_BL,
              "board profile disagrees with TFT_BL in platformio.ini");
#endif

/* WHICH PANEL DRIVER THIS BINARY WAS BUILT WITH, as a string.
 *
 * TFT_eSPI picks its driver from a `-D` in platformio.ini and nothing in the
 * firmware could previously say which one it got. That is the single fact that
 * distinguishes two boards which are otherwise pin-for-pin identical, and
 * getting it wrong does not fail: an ILI9341 build on an ST7789 panel draws
 * everything perfectly with every colour inverted, and an ST7789 build on an
 * ILI9341 panel does the same in reverse. Both look like a theme bug.
 *
 * So the boot log states it, and a photograph of a wrong-coloured screen plus
 * one line of serial is then enough to name the mistake. */
#if defined(ST7789_DRIVER)
#define GUME_PANEL_DRIVER "ST7789"
#elif defined(ST7796_DRIVER)
#define GUME_PANEL_DRIVER "ST7796"
#elif defined(ILI9341_2_DRIVER)
#define GUME_PANEL_DRIVER "ILI9341_2"
#elif defined(ILI9341_DRIVER)
#define GUME_PANEL_DRIVER "ILI9341"
#elif defined(ILI9488_DRIVER)
#define GUME_PANEL_DRIVER "ILI9488"
#else
#define GUME_PANEL_DRIVER "unknown"
#endif

#if defined(TFT_INVERT_COLORS)
#define GUME_PANEL_INVERTED 1
#else
#define GUME_PANEL_INVERTED 0
#endif

/* ---- What a board must have to be supported at all --------------------
 *
 * Not every ESP32 display board can run this firmware, and the honest place to
 * say so is here, at the compiler, rather than in a build that flashes and
 * then cannot be read or pressed. Each assert below is a hard requirement;
 * a board failing one is out of scope, not a porting task.
 *
 * Everything NOT asserted here is optional: SD slot, RGB LED, speaker and
 * battery sense are all `PIN_NONE`-able and the firmware does without them.
 * Keep that line clear -- "degrades" and "cannot work" are different answers.
 */

/* A panel, and enough of one. The playable games are drawn on a fixed
 * landscape canvas; a smaller panel would clip controls off the edge, and a
 * player cannot press what is not there. */
static_assert(BOARD.panel.nativeWidth > 0 && BOARD.panel.nativeHeight > 0,
              "board profile has no panel size");
static_assert(BOARD.panel.landscapeRotation < 4 && BOARD.panel.portraitRotation < 4,
              "board rotations must be 0..3");
static_assert((BOARD.panel.landscapeRotation & 1) != (BOARD.panel.portraitRotation & 1),
              "landscape and portrait rotations must be a quarter-turn apart");
static_assert(BOARD.screenWidth() >= GAME_CANVAS_WIDTH
                  && BOARD.screenHeight() >= GAME_CANVAS_HEIGHT,
              "panel is smaller than the canvas the games are drawn on; this "
              "board cannot be supported");

/* Touch is the input this firmware is designed around, and the only one it
 * requires. A board may also wire the BOOT key (`ButtonProfile`), which the
 * runtime reads as a shortcut to Home -- but it is optional, guarded by
 * `BOARD.hasBootButton()`, and nothing can be reached only through it. That
 * is why there is no assert for it below and why the touch asserts stay
 * unconditional: a board with no key is supported, a board with no touch
 * controller is not.
 *
 * Which lines a board must bring out depends on its controller kind, so these
 * assert per arm rather than demanding every line of every board. Asserting
 * the union would have forced a capacitive board to invent an SPI chip select
 * -- and a made-up pin that satisfies a checker is worse than a missing one,
 * because it stops anybody noticing. */
static_assert(BOARD.touch.kind == TouchKind::ResistiveXpt2046
                  || BOARD.touch.kind == TouchKind::CapacitiveFt6336u,
              "board profile does not say which touch controller it wires");

static_assert(!BOARD.touch.isCapacitive()
                  ? (BOARD.touch.cs != PIN_NONE && BOARD.touch.mosi != PIN_NONE
                     && BOARD.touch.miso != PIN_NONE && BOARD.touch.sclk != PIN_NONE)
                  : true,
              "resistive touch board is missing an XPT2046 bus line");
static_assert(!BOARD.touch.isCapacitive() ? BOARD.touch.pressureThreshold > 0 : true,
              "resistive touch board needs a positive pressure threshold");

static_assert(BOARD.touch.isCapacitive()
                  ? (BOARD.touch.sda != PIN_NONE && BOARD.touch.scl != PIN_NONE
                     && BOARD.touch.i2cAddress != 0 && BOARD.touch.i2cHz > 0)
                  : true,
              "capacitive touch board is missing an I2C line, address or rate");

/* A touch reset is a GPIO or an expander port, never both -- two owners of
 * one line is a reset that one of them releases while the other holds it. */
static_assert(BOARD.touch.resetExpanderAddress == 0
                  || (BOARD.touch.isCapacitive() && BOARD.touch.reset == PIN_NONE
                      && BOARD.touch.resetExpanderPort < 16),
              "touch reset on an expander needs a capacitive board, no GPIO "
              "reset as well, and a port in 0..15");

/* Navigation keys ride the touch controller's I2C bus, so only a capacitive
 * board has one to put them on; and every key is a port of that expander or
 * absent. */
constexpr bool gumeKeyPortOk(int8_t port) { return port == PIN_NONE || (port >= 0 && port < 16); }
static_assert(!BOARD.hasNavKeys()
                  || (BOARD.touch.isCapacitive()
                      && gumeKeyPortOk(BOARD.keys.keyUp) && gumeKeyPortOk(BOARD.keys.keyDown)
                      && gumeKeyPortOk(BOARD.keys.keyLeft) && gumeKeyPortOk(BOARD.keys.keyRight)
                      && gumeKeyPortOk(BOARD.keys.keyEnter) && gumeKeyPortOk(BOARD.keys.keyBack)
                      && gumeKeyPortOk(BOARD.keys.keyPower)),
              "navigation keys need a capacitive board's I2C bus and ports in 0..15");

/* An LED on an expander rides the same bus, and must keep off the touch
 * reset: the LED driver rewrites its own ports' bits, and a reset port among
 * them would be a touch controller held in reset by a colour. */
constexpr bool gumeLedPortOk(int8_t port) {
    return port == PIN_NONE ||
           (port >= 0 && port < 16 &&
            !(BOARD.rgb.expander == BOARD.touch.resetExpanderAddress &&
              port == BOARD.touch.resetExpanderPort));
}
static_assert(BOARD.rgb.expander == 0
                  || (BOARD.touch.isCapacitive() && gumeLedPortOk(BOARD.rgb.r)
                      && gumeLedPortOk(BOARD.rgb.g) && gumeLedPortOk(BOARD.rgb.b)),
              "an RGB LED on an expander needs a capacitive board's I2C bus, "
              "ports in 0..15, and none of them the touch reset");

/* A parked expander is one the firmware drives no port of: Board::begin()
 * makes all sixteen inputs. Naming the touch reset's expander or the LED's
 * there would let go of the reset and put the LED out for good, so it has to
 * be a different part. The keys' expander is inputs already and needs no
 * parking; naming it twice would only be a second statement to keep true. */
static_assert(BOARD.parked.parkedExpander == 0
                  || (BOARD.touch.isCapacitive()
                      && BOARD.parked.parkedExpander != BOARD.touch.resetExpanderAddress
                      && BOARD.parked.parkedExpander != BOARD.rgb.expander
                      && BOARD.parked.parkedExpander != BOARD.keys.keyExpander),
              "a parked expander needs a capacitive board's I2C bus and must "
              "not be the expander the touch reset, the RGB LED or the keys "
              "are on -- parking makes every port an input");

/* The Expand-module probe guards an SD slot, uses Wire1 -- which only the
 * capacitive builds link -- and needs each half it names complete.
 *
 * The fields are spelled out rather than read through hasExpandProbe() and
 * hasSdSlot() ON PURPOSE. The toolchain's GCC 8, at -Os and only in a full
 * translation unit, reported "non-constant condition" for those member
 * calls here, and for the same expression wrapped in a constexpr function --
 * while the comparisons written straight into the assert pass, and the
 * members pass in a three-line test. Bisected to -Os and not further. */
static_assert((BOARD.expandProbe.fmRadioAddress == 0 && BOARD.expandProbe.gpsRx == PIN_NONE)
                  || (BOARD.touch.kind == TouchKind::CapacitiveFt6336u
                      && BOARD.sd.cs != PIN_NONE
                      && (BOARD.expandProbe.fmRadioAddress == 0
                          || (BOARD.expandProbe.fmSda != PIN_NONE
                              && BOARD.expandProbe.fmScl != PIN_NONE))
                      && (BOARD.expandProbe.gpsRx == PIN_NONE
                          || BOARD.expandProbe.gpsBaud != 0)),
              "an Expand-module probe needs a capacitive build, an SD slot to "
              "guard, both lines of the radio's bus and a GPS baud rate");

/* A keyboard rides the same I2C bus, and each layout is exactly the 25
 * positions of one half's matrix -- a short string would read past its end
 * at the first key in a row it did not cover. */
constexpr int gumeLayoutLength(const char* s) { return (s == nullptr || *s == 0) ? 0 : 1 + gumeLayoutLength(s + 1); }
static_assert(!BOARD.hasKeyboard()
                  || (BOARD.touch.isCapacitive() && BOARD.keyboard.keyboardRight != 0
                      && gumeLayoutLength(BOARD.keyboard.leftLayout) == 25
                      && gumeLayoutLength(BOARD.keyboard.rightLayout) == 25),
              "a keyboard needs a capacitive board's I2C bus, both halves' addresses "
              "and two 25-character layouts");

/* The one thing both kinds owe, and the thing that decides supportability: a
 * controller at all. `irq` is common to both -- pen-down on the XPT2046, INT
 * on the FT6336U. */
static_assert(BOARD.touch.irq != PIN_NONE,
              "board has no touch controller; it is the only input the "
              "firmware has, so this board cannot be supported");
static_assert(BOARD.touch.hitSlop >= 0, "touch hit slop cannot be negative");

/* A backlight the firmware can drive. Brightness is a setting with a
 * readability floor, and the idle path blanks the screen rather than only
 * dimming it; neither works on a backlight wired permanently on. */
static_assert(BOARD.hasBacklightControl(),
              "board does not bring the backlight out to a GPIO; brightness "
              "and screen blanking both need it, so this board cannot be "
              "supported");

/* Flash. The app partition is 3.5 MB (partitions.csv), and the firmware is most of
 * it -- a 2 MB part cannot hold this build however it is partitioned. */
static_assert(BOARD.memory.flashBytes >= 4u * 1024u * 1024u,
              "board has less than 4 MB of flash; the 3.5 MB app partition does "
              "not fit, so this board cannot be supported");

/* ---- Optional hardware: stated so the guards cannot be forgotten ------- */
static_assert(!BOARD.hasBatteryAdc() || BOARD.battery.dividerRatio > 0.0f,
              "a board with ADC battery sense must state its divider ratio");
static_assert(!(BOARD.hasBatteryAdc() && BOARD.hasFuelGauge()),
              "a board states its battery as an ADC divider or a fuel gauge, "
              "not both -- the badge can only believe one of them");
static_assert(!BOARD.hasFuelGauge() || GUME_TOUCH_CAPACITIVE,
              "a fuel gauge sits on the capacitive touch controller's I2C bus, "
              "and only a capacitive build brings that bus up");
static_assert(!BOARD.hasSdSlot()
                  || (BOARD.sd.mosi != PIN_NONE && BOARD.sd.miso != PIN_NONE
                      && BOARD.sd.sclk != PIN_NONE),
              "a board with an SD slot must state its whole SD bus");

/* The landscape canvas the playable games are authored against, derived from
 * the panel and its rotation rather than stated. A 320x480 board gets 480x320
 * here without touching a line of this file. */
constexpr int16_t SCREEN_WIDTH = BOARD.screenWidth();
constexpr int16_t SCREEN_HEIGHT = BOARD.screenHeight();

/* Product chrome, not hardware: the same everywhere. */
constexpr int16_t TOP_BAR_HEIGHT = 30;

/* Named here because every game hit-tests with it; it is the profile's value,
 * not a second opinion about it. */
constexpr int16_t TOUCH_HIT_SLOP = BOARD.touch.hitSlop;
/* How soon a contact that dropped out is still the same finger
 * (engine/TouchSwallow.h). A held press on a resistive panel reads as no
 * finger for a read or two, and this is shorter than anyone lifts a finger
 * and puts it back; a capacitive panel has no such gaps. */
constexpr uint32_t TOUCH_DROPOUT_MS =
    BOARD.touch.kind == TouchKind::ResistiveXpt2046 ? 60 : 0;
