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

/* Where a list's chips take a press. Pure: test/host/list_chips_test.cpp.
 *
 * A chip that straddles the edge of its list is drawn cut, and the part that
 * can be seen is a stop for the d-pad's selector, which rings it and presses
 * its middle. So that part takes a press. It took none once, because only
 * whole chips were kept: "Rename" stood half under the edge as soon as a
 * console had a name, with the ring on it and OK doing nothing. */
namespace ListChips {

struct Hit {
    int16_t x = 0;
    int16_t y = 0;
    int16_t w = 0;
    int16_t h = 0;      // 0: nothing of it can be seen
    int8_t id = -1;

    bool contains(int16_t px, int16_t py, int16_t pad) const {
        return px >= x - pad && px < x + w + pad && py >= y - pad && py < y + h + pad;
    }
};

/** The part of a chip inside a list that shows rows `top` to `top + height`. */
inline Hit seen(Hit chip, int16_t top, int16_t height) {
    const int16_t from = chip.y > top ? chip.y : top;
    const int16_t chipEnd = static_cast<int16_t>(chip.y + chip.h);
    const int16_t listEnd = static_cast<int16_t>(top + height);
    const int16_t to = chipEnd < listEnd ? chipEnd : listEnd;
    chip.y = from;
    chip.h = to > from ? static_cast<int16_t>(to - from) : static_cast<int16_t>(0);
    return chip;
}

/** The id of the chip at (x, y), or -1. The chip the press is on comes before
 *  one that is only within `slop` of it: a strip a few rows high at the top of
 *  the list would otherwise take presses meant for the chip below. */
inline int8_t at(const Hit* hits, uint8_t count, int16_t x, int16_t y, int16_t slop) {
    for (uint8_t i = 0; i < count; ++i) {
        if (hits[i].contains(x, y, 0)) return hits[i].id;
    }
    for (uint8_t i = 0; i < count; ++i) {
        if (hits[i].contains(x, y, slop)) return hits[i].id;
    }
    return -1;
}

}   // namespace ListChips
