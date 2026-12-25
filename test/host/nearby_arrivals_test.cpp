// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of engine/NearbyArrivals.h: the one notice raised for the
// consoles that came into range together. It is pure C++ with no Arduino, and
// this file is what proves that still holds.
//
// It is run by CI (tools/run_host_tests.py). Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/nearby_arrivals_test.cpp -o nearby_arrivals_test && ./nearby_arrivals_test
//
// What it checks: the wording for one, two, three and more consoles; that
// every notice fits the 40-byte banner whatever the names, falling back to
// fewer names and then to a count; and that nothing is written for none.
#include "engine/NearbyArrivals.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                  \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);              \
            std::printf(__VA_ARGS__);                                     \
            std::printf("\n");                                            \
        }                                                                 \
    } while (0)

// NearbyPlay::BANNER_MAX, which this header does not include.
static constexpr size_t BANNER = 40;

static void expect(const char* const* names, uint8_t count, const char* want) {
    char out[BANNER];
    const bool ok = NearbyArrivals::compose(out, sizeof(out), names, count);
    CHECK(ok, "compose(%u) said nothing", count);
    CHECK(std::strcmp(out, want) == 0, "count %u: got \"%s\", want \"%s\"", count, out, want);
}

int main() {
    const char* tags[] = {"0BE1", "7E09", "A4F2", "19C0", "FF00", "1234", "BEEF", "0001"};
    expect(tags, 1, "0BE1 is nearby");
    expect(tags, 2, "0BE1 and 7E09 are nearby");
    expect(tags, 3, "0BE1, 7E09 and A4F2 are nearby");
    expect(tags, 4, "0BE1, 7E09 and 2 more are nearby");
    expect(tags, 8, "0BE1, 7E09 and 6 more are nearby");

    // Labels are up to ten characters (Board::PEER_NAME_MAX).
    const char* labels[] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZABCD", "0BE1"};
    expect(labels, 2, "ABCDEFGHIJ and KLMNOPQRST are nearby");
    expect(labels, 3, "ABCDEFGHIJ and 2 more are nearby");
    expect(labels, 4, "ABCDEFGHIJ and 3 more are nearby");

    // Every combination of long and short names, at every count, fits.
    for (unsigned mask = 0; mask < 256; ++mask) {
        const char* mix[8];
        for (unsigned i = 0; i < 8; ++i) mix[i] = (mask >> i) & 1 ? "ABCDEFGHIJ" : "0BE1";
        for (uint8_t n = 1; n <= 8; ++n) {
            char out[BANNER];
            CHECK(NearbyArrivals::compose(out, sizeof(out), mix, n), "mask %u n %u", mask, n);
            CHECK(std::strlen(out) < BANNER && std::strstr(out, "nearby") != nullptr,
                  "mask %u n %u: \"%s\"", mask, n, out);
        }
    }

    // A cap too small for any name falls back to the count.
    char tiny[24];
    CHECK(NearbyArrivals::compose(tiny, sizeof(tiny), labels, 3), "tiny");
    CHECK(std::strcmp(tiny, "3 consoles are nearby") == 0, "tiny: \"%s\"", tiny);

    char none[BANNER] = "x";
    CHECK(!NearbyArrivals::compose(none, sizeof(none), tags, 0), "none composed");
    CHECK(none[0] == '\0', "none left \"%s\"", none);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
