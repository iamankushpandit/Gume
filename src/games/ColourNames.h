// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ColorMixCourse.h"
#include "ui/Lang.h"

/* A swatch's name in the current language, asked for as a colour: "orange",
 * "peach", "olive" and "navy" are other words too. Spelled out beside its
 * context so the tools find each; ColorMixCourse::SWATCHES keeps the English,
 * and a colour added there and not here is drawn in English rather than
 * wrongly. Shared by Color Mix and Mix Bag. */
inline const char* colourName(uint8_t c) {
    namespace CMC = ColorMixCourse;
    using Lang::trc;
    switch (c) {
        case CMC::RED: return trc("a colour", "red");
        case CMC::BLUE: return trc("a colour", "blue");
        case CMC::YELLOW: return trc("a colour", "yellow");
        case CMC::WHITE: return trc("a colour", "white");
        case CMC::BLACK: return trc("a colour", "black");
        case CMC::PURPLE: return trc("a colour", "purple");
        case CMC::GREEN: return trc("a colour", "green");
        case CMC::ORANGE: return trc("a colour", "orange");
        case CMC::PINK: return trc("a colour", "pink");
        case CMC::LIGHT_BLUE: return trc("a colour", "light blue");
        case CMC::GRAY: return trc("a colour", "gray");
        case CMC::BROWN: return trc("a colour", "brown");
        case CMC::LIGHT_GREEN: return trc("a colour", "light green");
        case CMC::LILAC: return trc("a colour", "lilac");
        case CMC::PEACH: return trc("a colour", "peach");
        case CMC::CREAM: return trc("a colour", "cream");
        case CMC::TAN: return trc("a colour", "tan");
        case CMC::MAROON: return trc("a colour", "maroon");
        case CMC::NAVY: return trc("a colour", "navy");
        case CMC::DARK_GREEN: return trc("a colour", "dark green");
        case CMC::OLIVE: return trc("a colour", "olive");
        case CMC::RED_ORANGE: return trc("a colour", "red-orange");
        case CMC::YELLOW_ORANGE: return trc("a colour", "yellow-orange");
        case CMC::YELLOW_GREEN: return trc("a colour", "yellow-green");
        case CMC::BLUE_GREEN: return trc("a colour", "blue-green");
        case CMC::BLUE_PURPLE: return trc("a colour", "blue-purple");
        case CMC::RED_PURPLE: return trc("a colour", "red-purple");
        case CMC::CYAN: return trc("a colour", "cyan");
        case CMC::MAGENTA: return trc("a colour", "magenta");
        default: return c < CMC::COLOUR_COUNT ? CMC::SWATCHES[c].name : "";
    }
}
static_assert(ColorMixCourse::COLOUR_COUNT == 29, "a new colour wants a line in colourName()");
