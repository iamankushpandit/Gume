// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to TypeZoom: all of it. A board's fonts are
 * bitmaps, drawn at whole sizes, so ScaledRenderer never zooms their text
 * and never asks. */

#include "ui/TypeZoom.h"

uint16_t TypeZoom::onStretch(uint8_t) {
    return 1000;
}

bool TypeZoom::placesGrownCell() {
    return false;
}
