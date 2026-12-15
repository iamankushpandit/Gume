// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* One notice for the consoles that came into range together.
 *
 * Several consoles switched on in one room used to raise a notice each --
 * "0BE1 is nearby", then another five seconds later, and another -- so the
 * last one was read half a minute after it arrived, and every one of them
 * covered the title in the top bar while it waited. NearbyPlay gathers the
 * arrivals of GATHER_MS instead and raises one notice naming them all:
 *
 *   one        "0BE1 is nearby"            (NearbyPlay says what it is playing)
 *   two        "0BE1 and RAVI are nearby"
 *   three      "0BE1, RAVI and 7E09 are nearby"
 *   four on    "0BE1, RAVI and 2 more are nearby"
 *
 * Each name is whatever NearbyPlay calls that console -- the owner's label
 * when there is one, its tag otherwise -- and nothing here reads either: it is
 * handed the names. A label is up to ten characters, so the longest form does
 * not always fit the notice; fewer names are tried until one does, and "N
 * consoles are nearby" is the floor.
 *
 * Pure C++ with no Arduino, so test/host/nearby_arrivals_test.cpp compiles it
 * as it is. */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace NearbyArrivals {

/* How long the first arrival waits for others before its notice goes up.
 * Five seconds: consoles switched on together are heard within a few scan
 * cycles of each other (the scanner listens 260ms in 780), and it is the
 * same length a notice stays up, so a burst costs one notice's time rather
 * than one per console. */
constexpr uint32_t GATHER_MS = 5000;

/* Names written out before the rest are counted: up to three by name, and
 * from four on, two names and "N more". */
constexpr uint8_t NAMED_MAX = 3;

namespace detail {
inline bool append(char* out, size_t cap, size_t& len, const char* text) {
    const int n = snprintf(out + len, cap - len, "%s", text);
    if (n < 0 || static_cast<size_t>(n) >= cap - len) return false;
    len += static_cast<size_t>(n);
    return true;
}

/* `shown` of `count` names, joined, and the rest counted. False when it does
 * not fit `cap`. */
inline bool tryCompose(char* out, size_t cap, const char* const* names, uint8_t count,
                       uint8_t shown) {
    size_t len = 0;
    out[0] = '\0';
    for (uint8_t i = 0; i < shown; ++i) {
        if (i > 0) {
            const bool lastNamed = (i + 1 == shown) && (shown == count);
            if (!append(out, cap, len, lastNamed ? " and " : ", ")) return false;
        }
        if (!append(out, cap, len, names[i])) return false;
    }
    if (shown < count) {
        char more[16];
        snprintf(more, sizeof(more), " and %u more", static_cast<unsigned>(count - shown));
        if (!append(out, cap, len, more)) return false;
    }
    return append(out, cap, len, count == 1 ? " is nearby" : " are nearby");
}
}   // namespace detail

/* The notice for `count` arrivals, into `out` (`cap` bytes with the
 * terminator). False, with `out` empty, when there are none. */
inline bool compose(char* out, size_t cap, const char* const* names, uint8_t count) {
    if (cap == 0) return false;
    out[0] = '\0';
    if (count == 0) return false;
    uint8_t shown = count <= NAMED_MAX ? count : static_cast<uint8_t>(NAMED_MAX - 1);
    for (; shown >= 1; --shown) {
        if (detail::tryCompose(out, cap, names, count, shown)) return true;
    }
    snprintf(out, cap, "%u consoles are nearby", static_cast<unsigned>(count));
    return true;
}

}   // namespace NearbyArrivals
