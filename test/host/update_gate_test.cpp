// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of when the daily update check may run
// (src/hal/UpdateGate.h): once a day, half an hour after a failed try, only
// with a set clock and a network, never beside an open game from a card,
// only once the card watcher has stopped, and only with the heap a TLS
// handshake needs; and when a station that is up only for its work should
// be brought up for it.
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/update_gate_test.cpp -o /tmp/update_gate && /tmp/update_gate

#include <cstdio>
#include <cstdlib>

#include "hal/UpdateGate.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using namespace UpdateGate;

namespace {

constexpr int64_t NOON = 1798200000;   // some day in 2026, clock set

Schedule neverChecked() {
    Schedule s;
    s.enabled = true;
    s.nowEpoch = NOON;
    s.lastCheckEpoch = 0;
    s.nowMs = 60000;
    s.lastAttemptMs = 0;
    return s;
}

Moment ready() {
    Moment m;
    m.timeSynced = true;
    m.wifiUp = true;
    return m;
}

}   // namespace

int main() {
    // A console that has never checked, with a clock and a network, is ready.
    CHECK(due(neverChecked()));
    CHECK(next(neverChecked(), ready()) == Step::Ready);

    // Switched off, nothing is ever due, and no radio is wanted for it.
    {
        Schedule s = neverChecked();
        s.enabled = false;
        CHECK(!due(s));
        CHECK(next(s, ready()) == Step::NotDue);
        CHECK(!radioWants(s, false));
    }

    // Once a day: checked an hour ago is not due; a day and a second is.
    {
        Schedule s = neverChecked();
        s.lastCheckEpoch = NOON - 3600;
        CHECK(!due(s));
        CHECK(next(s, ready()) == Step::NotDue);
        s.lastCheckEpoch = NOON - static_cast<int64_t>(CHECK_INTERVAL_S);
        CHECK(due(s));
        s.lastCheckEpoch = NOON - static_cast<int64_t>(CHECK_INTERVAL_S) + 1;
        CHECK(!due(s));
    }

    // An unset clock cannot say a day has not passed; it waits for the clock
    // in next(), not in due() -- so the radio comes up to set it.
    {
        Schedule s = neverChecked();
        s.nowEpoch = 0;
        s.lastCheckEpoch = NOON - 60;
        CHECK(due(s));
        CHECK(next(s, ready()) == Step::Wait);
        Moment m = ready();
        CHECK(next(s, m) == Step::Wait);
    }

    // A try, made or not made, holds the next one back half an hour,
    // across the wrap of millis() too.
    {
        Schedule s = neverChecked();
        s.lastAttemptMs = s.nowMs;
        CHECK(!due(s));
        s.nowMs = s.lastAttemptMs + RETRY_INTERVAL_MS - 1;
        CHECK(!due(s));
        s.nowMs = s.lastAttemptMs + RETRY_INTERVAL_MS;
        CHECK(due(s));
        s.lastAttemptMs = 0xFFFFFF00u;
        s.nowMs = s.lastAttemptMs + RETRY_INTERVAL_MS;   // wraps past zero
        CHECK(due(s));
        s.nowMs = 0x00000100u;                           // 512 ms later
        CHECK(!due(s));
    }

    // Waits for a set clock and a network, in that order of asking.
    {
        Moment m = ready();
        m.timeSynced = false;
        CHECK(next(neverChecked(), m) == Step::Wait);
        m = ready();
        m.wifiUp = false;
        CHECK(next(neverChecked(), m) == Step::Wait);
    }

    // Never beside an open game from a card, whatever else is true, and no
    // radio is wanted for it meanwhile -- the Raspberry Pi's station is not
    // to come up for a check that cannot start.
    {
        Moment m = ready();
        m.cardGameOpen = true;
        CHECK(next(neverChecked(), m) == Step::HoldOff);
        m.cardsLooking = true;
        CHECK(next(neverChecked(), m) == Step::HoldOff);
        CHECK(!radioWants(neverChecked(), true));
        CHECK(radioWants(neverChecked(), false));
    }

    // The card watcher is stopped first, and the check waits for it.
    {
        Moment m = ready();
        m.cardsLooking = true;
        CHECK(next(neverChecked(), m) == Step::QuietCards);
        m.cardsLooking = false;
        CHECK(next(neverChecked(), m) == Step::Ready);
    }

    // Not due: the card watcher is never asked to stop.
    {
        Schedule s = neverChecked();
        s.lastCheckEpoch = NOON - 60;
        Moment m = ready();
        m.cardsLooking = true;
        CHECK(next(s, m) == Step::NotDue);
    }

    // The heap: about 50 KB at the handshake's peak and 10 KB to spare, with
    // the record buffer in one block.
    CHECK(heapCarries(60 * 1024, 20 * 1024));
    CHECK(heapCarries(200000, 110000));            // the Linux shim's answer
    CHECK(!heapCarries(60 * 1024 - 1, 48 * 1024));
    CHECK(!heapCarries(80 * 1024, 20 * 1024 - 1));
    CHECK(!heapCarries(46 * 1024, 30 * 1024));     // the 4-inch board, measured with the runtime in
    CHECK(!heapCarries(0, 0));

    // A handshake is bounded far below the two minutes it once took.
    static_assert(HANDSHAKE_TIMEOUT_S > 0 && HANDSHAKE_TIMEOUT_S <= 10,
                  "a handshake is to be a few seconds at most");

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
