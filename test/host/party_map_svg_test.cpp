// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of host/src/PartyMapSvg.h: the world map the phones tap in
// Pin drop is a whole SVG a browser will draw. In 5.16.0 its first tag was
// cut short and no phone showed the map. Run by CI through
// tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I host/src test/host/party_map_svg_test.cpp host/src/PartyWorldMap.cpp -o party_map_svg_test && ./party_map_svg_test
#include "PartyMapSvg.h"

#include <algorithm>
#include <cstdio>
#include <string>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

int main() {
    const std::string s = PartyMap::svg();
    const std::string open = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='-180 -84 360 142'><rect ";
    CHECK(s.compare(0, open.size(), open) == 0);

    // Every tag that opens closes before the next one, with its quotes
    // paired: what a browser asks for before it draws anything.
    int tags = 0;
    for (size_t at = s.find('<'); at != std::string::npos; at = s.find('<', at + 1)) {
        const size_t end = s.find('>', at), next = s.find('<', at + 1);
        CHECK(end != std::string::npos);
        CHECK(next == std::string::npos || end < next);
        CHECK(std::count(s.begin() + at, s.begin() + std::min(end, s.size()), '\'') % 2 == 0);
        ++tags;
    }
    CHECK(tags == 4);                                // svg, rect, path, /svg
    CHECK(s.size() > 50000);                         // the countries are in it
    CHECK(s.compare(s.size() - 9, 9, "'/></svg>") == 0);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
