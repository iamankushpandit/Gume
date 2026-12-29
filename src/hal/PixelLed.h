// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include "BoardConfig.h"

/* The status LED where it is one addressable pixel (BOARD.rgb.pixel, the
 * Freenove FNK0104B's WS2812). Behind Board::setRgbColor() like the LED of
 * every other board, and in no other board's image: GUME_HAS_PIXEL_LED.
 *
 * The RMT peripheral sends the bits by itself, from its own memory, so
 * neither call waits and no interrupt is held off. */
#if GUME_HAS_PIXEL_LED
namespace PixelLed {
/* The colour from now on. Sent at once, or by the next tick() when the last
 * one is too fresh for the pixel to take another. */
void show(uint8_t r, uint8_t g, uint8_t b);
/* Every frame, and every poll while asleep: what show() had to leave. */
void tick();
}   // namespace PixelLed
#endif
