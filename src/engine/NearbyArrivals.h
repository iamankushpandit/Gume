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

/* The sentences, whole, each printf()'s format with the names and the count in
 * this order -- so that a translation can say them its own way and never has
 * to be put together from an "and" and an "are nearby". NearbyPlay passes the
 * current language's; these are the English. */
struct Words {
    const char* one = "%s is nearby";
    const char* two = "%s and %s are nearby";
    const char* three = "%s, %s and %s are nearby";
    const char* oneMore = "%s and %u more are nearby";
    const char* twoMore = "%s, %s and %u more are nearby";
    const char* many = "%u consoles are nearby";
};

namespace detail {
/* `shown` of `count` names, and the rest counted. False when it does not fit
 * `cap`. */
inline bool tryCompose(char* out, size_t cap, const Words& w, const char* const* names,
                       uint8_t count, uint8_t shown) {
    const unsigned rest = static_cast<unsigned>(count - shown);
    int n = -1;
    if (rest == 0) {
        n = shown == 1   ? snprintf(out, cap, w.one, names[0])
            : shown == 2 ? snprintf(out, cap, w.two, names[0], names[1])
                         : snprintf(out, cap, w.three, names[0], names[1], names[2]);
    } else if (shown == 1) {
        n = snprintf(out, cap, w.oneMore, names[0], rest);
    } else {
        n = snprintf(out, cap, w.twoMore, names[0], names[1], rest);
    }
    return n >= 0 && static_cast<size_t>(n) < cap;
}
}   // namespace detail

/* The notice for `count` arrivals, into `out` (`cap` bytes with the
 * terminator). False, with `out` empty, when there are none. */
inline bool compose(char* out, size_t cap, const char* const* names, uint8_t count,
                    const Words& words = Words{}) {
    if (cap == 0) return false;
    out[0] = '\0';
    if (count == 0) return false;
    uint8_t shown = count <= NAMED_MAX ? count : static_cast<uint8_t>(NAMED_MAX - 1);
    for (; shown >= 1; --shown) {
        if (detail::tryCompose(out, cap, words, names, count, shown)) return true;
    }
    snprintf(out, cap, words.many, static_cast<unsigned>(count));
    return true;
}

}   // namespace NearbyArrivals
