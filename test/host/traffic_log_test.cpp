// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: systeminfo

// Host-side test of hal/TrafficLog: the record of every request the console
// makes, kept on the console for 31 days. TrafficLog is pure C++ with no
// Arduino in it, and this file is what proves that still holds.
//
// It is run by CI (tools/run_host_tests.py). Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src src/hal/TrafficLog.cpp test/host/traffic_log_test.cpp -o traffic_log_test && ./traffic_log_test
//
// What it checks. The same answer from the same server within a day is one
// row with a count and a span, and a different answer or a new day is a new
// row. Past CAPACITY the oldest goes first. A row last seen more than 31 days
// ago is dropped on a write and on a load, and nothing is dropped while the
// clock is unset. A row made before the clock is set is dated when it is, and
// one left undated by an earlier start is dropped at load. The stored bytes
// load back into the same log, and anything of another shape loads as empty.
// And the size: 2,052 bytes on every platform, so a log written on one is
// read on the next.

#include "hal/TrafficLog.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace Traffic;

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

static constexpr uint32_t DAY = 24UL * 3600UL;
static constexpr uint32_t T0 = 1796083200UL;   // 2026-12-01 00:00 UTC

static Entry ntpOk() { return make(Flow::Ntp, Host::NtpDaemon, Result::Ok, 0, 48); }
static Entry updateOk(uint8_t minor) {
    return withVersion(make(Flow::Update, Host::UpdateManifest, Result::Ok, 200, 120), 5, minor, 0);
}

static void testSize() {
    CHECK(sizeof(Entry) == 16, "entry is %zu bytes", sizeof(Entry));
    CHECK(sizeof(Log::Stored) == 2052, "stored log is %zu bytes", sizeof(Log::Stored));
}

static void testKindRoundTrip() {
    const Entry e = withOffset(make(Flow::TimeZone, Host::IpApi, Result::HttpStatus, -11, 7), -330);
    CHECK(e.flow() == Flow::TimeZone, "flow");
    CHECK(e.host() == Host::IpApi, "host");
    CHECK(e.result() == Result::HttpStatus, "result");
    CHECK(e.code == -11, "code");
    CHECK(e.offsetMinutes() == -330, "offset %d", e.offsetMinutes());
    uint8_t a, b, c;
    updateOk(14).version(a, b, c);
    CHECK(a == 5 && b == 14 && c == 0, "version %u.%u.%u", a, b, c);
}

static void testMerging() {
    Log log;
    log.clear();
    for (int h = 0; h < 8; ++h) log.record(ntpOk(), T0 + h * 3 * 3600, 100);
    CHECK(log.count() == 1, "eight polls in a day are one row, got %u", log.count());
    CHECK(log.newest(0).count == 8, "count %u", log.newest(0).count);
    CHECK(log.newest(0).spanMinutes == 21 * 60, "span %u", log.newest(0).spanMinutes);
    CHECK(log.newest(0).at == T0, "first time kept");

    log.record(updateOk(14), T0 + 3600, 100);
    CHECK(log.count() == 2, "a different flow is a new row");
    log.record(ntpOk(), T0 + 22 * 3600, 100);
    CHECK(log.count() == 2 && log.newest(1).count == 9, "merges past a row of another kind");
    log.record(updateOk(15), T0 + 2 * 3600, 100);
    CHECK(log.count() == 3, "a different answer is a new row");
    log.record(ntpOk(), T0 + DAY, 100);
    CHECK(log.count() == 4, "a new day is a new row");

    Entry fail = make(Flow::Ntp, Host::NtpDaemon, Result::NoReply, 0, 0);
    log.record(fail, T0 + DAY + 60, 100);
    CHECK(log.count() == 5 && log.newest(0).result() == Result::NoReply, "a failure is its own row");

    /* The count stops rather than wrapping, and the next one starts a row. */
    Log many;
    many.clear();
    for (int i = 0; i < 300; ++i) many.record(ntpOk(), T0 + i * 60, 100);
    CHECK(many.count() == 2, "255 then a new row, got %u", many.count());
    CHECK(many.newest(1).count == 255 && many.newest(0).count == 45, "counts %u %u",
          many.newest(1).count, many.newest(0).count);
}

static void testRollover() {
    Log log;
    log.clear();
    /* Distinct answers so nothing merges: CAPACITY + 10 rows in one day. */
    for (uint32_t i = 0; i < Log::CAPACITY + 10u; ++i) {
        Entry e = make(Flow::Update, Host::UpdateManifest, Result::HttpStatus,
                       static_cast<int16_t>(300 + i), 0);
        log.record(e, T0 + i, 100);
    }
    CHECK(log.count() == Log::CAPACITY, "never grows past capacity, %u", log.count());
    CHECK(log.newest(0).code == static_cast<int16_t>(300 + Log::CAPACITY + 9), "newest kept");
    CHECK(log.newest(Log::CAPACITY - 1).code == 310, "the ten oldest went first, oldest is %d",
          log.newest(Log::CAPACITY - 1).code);
    CHECK(log.newest(Log::CAPACITY).count == 0, "past the end is an empty row");
}

static void testExpiry() {
    Log log;
    log.clear();
    for (uint32_t d = 0; d < 40; ++d) log.record(updateOk(14), T0 + d * DAY + 10, 100);
    const uint32_t now = T0 + 39 * DAY + 10;
    CHECK(log.count() == 32, "31 days kept on write, got %u", log.count());
    for (uint8_t i = 0; i < log.count(); ++i) {
        CHECK(log.newest(i).lastAt() + Log::KEEP_SECONDS >= now, "row %u too old", i);
    }

    /* A merged row is judged by when it was last seen, not first. */
    Log span;
    span.clear();
    span.record(ntpOk(), T0, 100);
    span.record(ntpOk(), T0 + DAY - 60, 100);
    CHECK(!span.expire(T0 + Log::KEEP_SECONDS + 3600), "last seen within 31 days stays");
    CHECK(span.count() == 1, "still there");
    CHECK(span.expire(T0 + DAY + Log::KEEP_SECONDS + 60), "then goes");
    CHECK(span.count() == 0, "gone");

    /* Nothing goes while the clock is unset. */
    Log unset;
    unset.clear();
    unset.record(ntpOk(), T0, 100);
    CHECK(!unset.expire(500), "an unset clock drops nothing");
    unset.record(ntpOk(), 600, 600);
    CHECK(unset.count() == 2, "and records undated");
}

static void testUndated() {
    Log log;
    log.clear();
    Entry tz = withOffset(make(Flow::TimeZone, Host::IpApi, Result::Ok, 200, 6), -300);
    log.record(tz, 40, 40);      // clock unset: 40 s after start
    log.record(tz, 45, 45);      // undated rows never merge
    CHECK(log.count() == 2 && !log.newest(0).dated(), "two undated rows");
    CHECK(log.dateUndated(T0 + 1000, 100), "dated once the clock is set");
    CHECK(log.newest(1).at == T0 + 1000 - 60 && log.newest(0).at == T0 + 1000 - 55,
          "dated by their age: %u %u", log.newest(1).at, log.newest(0).at);
    CHECK(!log.dateUndated(T0 + 2000, 1100), "nothing left to date");

    /* One left undated when the console restarts cannot be dated: dropped. */
    Log before;
    before.clear();
    before.record(updateOk(14), T0, 10);
    before.record(tz, 30, 30);
    Log after;
    CHECK(after.load(&before.stored(), sizeof(Log::Stored), T0 + 100), "loads");
    CHECK(after.count() == 1 && after.newest(0).flow() == Flow::Update, "undated row dropped");
}

static void testPersistence() {
    Log log;
    log.clear();
    for (uint32_t d = 0; d < 20; ++d) {
        log.record(ntpOk(), T0 + d * DAY, 100);
        log.record(updateOk(static_cast<uint8_t>(d)), T0 + d * DAY + 50, 100);
    }
    std::vector<uint8_t> bytes(sizeof(Log::Stored));
    std::memcpy(bytes.data(), &log.stored(), bytes.size());

    Log back;
    CHECK(back.load(bytes.data(), bytes.size(), T0 + 20 * DAY), "round trip loads");
    CHECK(back.count() == log.count(), "same count %u %u", back.count(), log.count());
    CHECK(std::memcmp(&back.stored(), &log.stored(), sizeof(Log::Stored)) == 0, "same bytes");

    /* Read in place, as the board does: the same log, and a short read is
     * refused. */
    Log inPlace;
    std::memcpy(&inPlace.storage(), bytes.data(), bytes.size());
    CHECK(inPlace.adopt(bytes.size(), T0 + 20 * DAY), "adopt in place");
    CHECK(std::memcmp(&inPlace.stored(), &log.stored(), sizeof(Log::Stored)) == 0, "same bytes in place");
    CHECK(!inPlace.adopt(0, T0) && inPlace.count() == 0, "nothing read is empty");

    /* Loading late expires what has aged out meanwhile. */
    Log late;
    CHECK(late.load(bytes.data(), bytes.size(), T0 + 45 * DAY), "late load");
    CHECK(late.count() == 2 * 6, "only the last 6 days' rows within 31 days, got %u", late.count());

    /* Not ours: wrong length, wrong format, a count past capacity. */
    Log bad;
    CHECK(!bad.load(bytes.data(), bytes.size() - 1, T0), "short blob refused");
    CHECK(bad.count() == 0, "and empty");
    std::vector<uint8_t> wrong = bytes;
    wrong[0] = 99;
    CHECK(!bad.load(wrong.data(), wrong.size(), T0), "other format refused");
    wrong = bytes;
    wrong[2] = Log::CAPACITY + 1;
    CHECK(!bad.load(wrong.data(), wrong.size(), T0), "count past capacity refused");
    CHECK(!bad.load(nullptr, 0, T0) && bad.count() == 0, "nothing stored is empty");
}

int main() {
    testSize();
    testKindRoundTrip();
    testMerging();
    testRollover();
    testExpiry();
    testUndated();
    testPersistence();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
