// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A radio given back a step at a time (src/hal/RadioRest.h): never without a
 * rest after it went quiet, never started within a rest of being given back,
 * and one that was not given back yet starts at once.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/radio_rest_test.cpp -o radio_rest_test && ./radio_rest_test
 */

#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "hal/RadioRest.h"

static int failures = 0;
static void check(bool ok, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what);
}

int main() {
    constexpr uint32_t REST = RadioRest::REST_MS;
    static_assert(REST >= 100, "50 ms was measured and was not enough");

    /* From every place in the clock's round, its end included. */
    for (uint32_t from : {0u, 1000u, 0xFFFFFFFFu, 0xFFFFFFC0u}) {
        RadioRest r;
        check(r.stage() == RadioRest::Stage::Here, "a radio begins here");
        check(!r.mayGiveBack(from + 10 * REST), "one on the air is never given back");
        check(r.mayStart(from), "one that is here may start");

        r.quiet(from);
        for (uint32_t ms = 0; ms < REST; ++ms)
            check(!r.mayGiveBack(from + ms) && r.mayStart(from + ms), "quiet: not given back yet, may go back on the air");
        check(r.mayGiveBack(from + REST), "quiet for a rest: may be given back");

        /* Back on the air before it was given back: no longer waiting to go. */
        r.started();
        check(!r.mayGiveBack(from + 10 * REST), "on the air again: not given back");

        r.quiet(from);
        r.givenBack(from + REST);
        check(r.stage() == RadioRest::Stage::Away, "given back");
        for (uint32_t ms = 0; ms < REST; ++ms) check(!r.mayStart(from + REST + ms), "no start within the rest");
        check(r.mayStart(from + 2 * REST), "a start after it");
        check(!r.mayGiveBack(from + 9 * REST), "what is away is not given back twice");
        r.started();
        check(r.stage() == RadioRest::Stage::Here && r.mayStart(from), "here again");
    }
    if (!failures) std::puts("radio_rest_test: ok");
    return failures ? 1 : 0;
}
