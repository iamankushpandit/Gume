// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether a signature holds: ECDSA over the curve P-256, checked by Mbed TLS
 * on every platform -- the Arduino core's on a board, Buildroot's in a card
 * image, and the same version built from source for the PC and Android
 * (host/cmake/BrainoSources.cmake). The calls used are the same in its
 * versions 2.28 and 3.6, so one file serves them all.
 *
 * Anything that is not a valid signature does not hold, malformed input
 * included. CouldNot is a console with no memory for it just then: nothing
 * is known, so nothing is said against the game. Mbed TLS takes heap while it works and gives it all back; so it
 * is asked only where a card's folder is read and hashed (WasmFiles.cpp),
 * never while a screen is drawn. On the ESP32 that is 5 KB for about as long
 * as the check lasts, 2.7 KB of stack, and 212 bytes that stay from the first
 * one on, the lock of the chip's big-number unit (esp32_qemu.py storage). */

#include <stdint.h>

#include "wasm/CardSign.h"

namespace SignCheck {

/* `point`: 04, X, Y. `signature`: r, then s, 32 bytes each. */
CardSign::Held holds(const uint8_t (&hash)[32], const uint8_t (&point)[65], const uint8_t (&signature)[64]);

}  // namespace SignCheck
