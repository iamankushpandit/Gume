// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The desktop's, the Raspberry Pi's and the RG40XX V's answer to TypeZoom
 * (src/ui/TypeZoom.h): every size grows with the canvas, as before.
 * BRAINO_TYPE_ZOOM=tablet previews the Android tablets' sizes. */

#include "ui/TypeZoom.h"

#include <cstdlib>
#include <cstring>

#include "TypeZoomTablet.h"

namespace {

bool tablet() {
    static const bool asked = [] {
        const char* v = std::getenv("BRAINO_TYPE_ZOOM");
        return v != nullptr && std::strcmp(v, "tablet") == 0;
    }();
    return asked;
}

}  // namespace

uint16_t TypeZoom::onStretch(uint8_t role) {
    return tablet() ? TypeZoomTablet::share(role) : 1000;
}

bool TypeZoom::placesGrownCell() {
    return tablet() && TypeZoomTablet::PLACES_GROWN_CELL;
}
