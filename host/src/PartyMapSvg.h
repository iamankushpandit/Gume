// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The world map a phone taps in Pin drop, as the SVG the console serves at
 * /map.svg.
 *
 * Its opening tag was once composed in a 64-byte buffer and needs 68: it was
 * cut in the middle of the viewBox, no browser would draw the picture, and
 * the phones had no map to tap while the television's looked right. So the
 * tag is joined from strings, whose length nobody has to count.
 *
 * Pure. Tested by test/host/party_map_svg_test.cpp.
 */
#include "PartyWorldMap.h"

#include <cstdio>
#include <string>

namespace PartyMap {

/* The map's frame, the television's and the phone's alike: equirectangular,
 * and Antarctica left off, which no question asks about and which would take
 * a third of the height. */
constexpr float LAT_TOP = 84.f, LAT_BOTTOM = -58.f;

inline std::string svg() {
    std::string s = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='-180 " +
                    std::to_string(static_cast<int>(-LAT_TOP)) + " 360 " +
                    std::to_string(static_cast<int>(LAT_TOP - LAT_BOTTOM)) + "'>";
    s += "<rect x='-180' y='-90' width='360' height='180' fill='#173a5e'/><path fill='#4e8a4a' stroke='#2f5c2e' "
         "stroke-width='0.25' d='";
    char point[32];                                  // "L-180.0 -90.0"
    for (int r = 0; r < PartyWorld::RING_COUNT; ++r) {
        const PartyWorld::Ring& ring = PartyWorld::RINGS[r];
        if (std::string(PartyWorld::COUNTRIES[ring.country].iso) == "AQ") continue;
        for (int k = 0; k < ring.count; ++k) {
            const PartyWorld::Point& p = PartyWorld::POINTS[ring.start + k];
            std::snprintf(point, sizeof point, "%c%.1f %.1f", k ? 'L' : 'M', p.lon / 10.0, -p.lat / 10.0);
            s += point;
        }
        s += "Z";
    }
    return s + "'/></svg>";
}

}  // namespace PartyMap
