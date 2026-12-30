// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Every part of a list's chip that can be seen takes a press.
 *
 * The d-pad's selector rings the part of a chip inside its list and presses
 * the middle of it, so for every way a chip can stand across an edge that
 * middle has to find the chip, and nothing outside the list may.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/list_chips_test.cpp -o /tmp/list_chips_test && /tmp/list_chips_test
 */

#include <cstdio>

#include "ui/ListChips.h"

namespace {

int failures = 0;

void check(bool ok, const char* what, int at) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s (scrolled %d)\n", what, at);
}

constexpr int16_t TOP = 60;       // the list's first row on the panel
constexpr int16_t SHOWN = 100;    // and how many it shows
constexpr int16_t CHIP_H = 18;
constexpr int16_t PITCH = 22;     // RowList's row for a chip
constexpr int16_t SLOP = 6;
constexpr int CHIPS = 8;

}   // namespace

int main() {
    // A list of eight chips, scrolled a row at a time from end to end.
    for (int16_t offset = 0; offset <= CHIPS * PITCH - SHOWN; ++offset) {
        ListChips::Hit hits[CHIPS];
        uint8_t count = 0;
        for (int i = 0; i < CHIPS; ++i) {
            const ListChips::Hit part = ListChips::seen(
                {6, static_cast<int16_t>(TOP - offset + i * PITCH), 150, CHIP_H, static_cast<int8_t>(i)},
                TOP, SHOWN);
            if (part.h > 0) hits[count++] = part;
        }
        int seen = 0;
        for (int i = 0; i < CHIPS; ++i) {
            const int y = TOP - offset + i * PITCH;
            const bool shows = y + CHIP_H > TOP && y < TOP + SHOWN;
            seen += shows;
            for (int row = 0; row < CHIP_H; ++row) {
                if (y + row < TOP || y + row >= TOP + SHOWN) continue;
                check(ListChips::at(hits, count, 80, static_cast<int16_t>(y + row), SLOP) == i,
                      "a row of a chip that can be seen presses another, or nothing", offset);
            }
        }
        check(count == seen, "a chip out of sight is kept, or one in sight is not", offset);
        for (uint8_t i = 0; i < count; ++i) {
            check(hits[i].y >= TOP && hits[i].y + hits[i].h <= TOP + SHOWN, "a chip is kept past the list", offset);
            check(ListChips::at(hits, count, 80, static_cast<int16_t>(hits[i].y + hits[i].h / 2), SLOP) == hits[i].id,
                  "the selector's press on a ringed chip does nothing", offset);
        }
    }
    check(ListChips::at(nullptr, 0, 80, 80, SLOP) == -1, "an empty list has a chip", 0);

    if (failures) return 1;
    std::printf("list_chips_test: OK\n");
    return 0;
}
