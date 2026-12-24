// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Android tablets' answer to TypeZoom (src/ui/TypeZoom.h): the larger
 * sizes take less of a stretched canvas's growth, so a quiz's help, question
 * and answers are one family of sizes (host/src/TypeZoomTablet.h). */

#include "ui/TypeZoom.h"

#include "TypeZoomTablet.h"

uint16_t TypeZoom::onStretch(uint8_t role) {
    return TypeZoomTablet::share(role);
}

bool TypeZoom::placesGrownCell() {
    return TypeZoomTablet::PLACES_GROWN_CELL;
}
