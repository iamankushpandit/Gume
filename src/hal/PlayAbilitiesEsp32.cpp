// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to PlayAbilities: every board has a touchscreen,
 * which draws, drags, taps and types (BoardConfig.h refuses a board without
 * one). */

#include "hal/PlayAbilities.h"

uint8_t PlayAbilities::provided() {
    return PlayAbilities::ALL;
}
