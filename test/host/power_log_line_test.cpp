// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the minute's `[power]` log line (src/hal/PowerLogLine.h):
// that it goes to the port in ONE write, whole, with the line end inside it.
// It used to go out a write per detail and then the line end, and a console
// reply landed in the middle of it on the PC walk (issue 46):
// `... Busiest 2="1% braino"ok key="sound" ...`. A sink here counts the
// writes and keeps what each one said.
//
// Run by CI (tools/run_host_tests.py). From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc/hal test/host/power_log_line_test.cpp -o /tmp/power_log_line && /tmp/power_log_line

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "PowerLogLine.h"

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct CountingSink {
    std::vector<std::string> writes;
    size_t write(const uint8_t* data, size_t len) {
        writes.emplace_back(reinterpret_cast<const char*>(data), len);
        return len;
    }
};

static void addDetail(PowerReading& r, const char* label, const char* value) {
    PowerReading::Detail& d = r.details[r.detailCount++];
    std::snprintf(d.label, sizeof(d.label), "%s", label);
    std::snprintf(d.value, sizeof(d.value), "%s", value);
}

static size_t count(const std::string& s, char c) {
    size_t n = 0;
    for (char x : s) n += (x == c);
    return n;
}

/* A reading as the PC build gives one: everything answered, with details. */
static void typicalLine() {
    PowerReading r;
    r.percent = 87;
    r.cellMillivolts = 4012;
    r.milliamps = 310;
    r.onCharger = 0;
    r.cpuPercent = 12;
    r.cpuMhz = 1008;
    addDetail(r, "Busiest 1", "4% braino");
    addDetail(r, "Busiest 2", "1% braino");

    CountingSink sink;
    char buf[PowerLogLine::CAP];
    const size_t len = PowerLogLine::write(sink, buf, sizeof(buf), 61, r, "awake lamp50");
    CHECK(sink.writes.size() == 1);
    const std::string& line = sink.writes[0];
    CHECK(line.size() == len);
    CHECK(line ==
          "[power] t=61 pct=87 mv=4012 ma=310 charger=0 cpu=12 mhz=1008 state=\"awake lamp50\""
          " Busiest 1=\"4% braino\" Busiest 2=\"1% braino\"\r\n");
}

/* A board answers little: the unknowns are -1, as they always were. */
static void unknownsLine() {
    PowerReading r;
    CountingSink sink;
    char buf[PowerLogLine::CAP];
    PowerLogLine::write(sink, buf, sizeof(buf), 0, r, "asleep");
    CHECK(sink.writes.size() == 1);
    CHECK(sink.writes[0] ==
          "[power] t=0 pct=-1 mv=-1 ma=-1 charger=-1 cpu=-1 mhz=-1 state=\"asleep\"\r\n");
}

/* Every field and every detail at its longest still fits CAP whole. */
static void longestLine() {
    PowerReading r;
    r.percent = -32768;
    r.cellMillivolts = -2147483647;
    r.milliamps = -2147483647;
    r.onCharger = -128;
    r.cpuPercent = -32768;
    r.cpuMhz = -2147483647;
    const std::string label(PowerReading::DETAIL_LABEL - 1, 'L');
    const std::string value(PowerReading::DETAIL_VALUE - 1, 'v');
    for (uint8_t i = 0; i < PowerReading::MAX_DETAILS; ++i) addDetail(r, label.c_str(), value.c_str());

    CountingSink sink;
    char buf[PowerLogLine::CAP];
    PowerLogLine::write(sink, buf, sizeof(buf), 4294967295u, r, "123456789012345");
    CHECK(sink.writes.size() == 1);
    const std::string& line = sink.writes[0];
    CHECK(count(line, '\n') == 1);
    CHECK(line.size() >= 2 && line.compare(line.size() - 2, 2, "\r\n") == 0);
    CHECK(count(line, '"') == 2u + 2u * PowerReading::MAX_DETAILS);   // nothing left out
    CHECK(line.size() < PowerLogLine::CAP);
}

/* In a buffer too small for them, details are left out whole: the line still
 * ends once, after a closing quote, never inside one. */
static void smallBuffer() {
    PowerReading r;
    for (uint8_t i = 0; i < PowerReading::MAX_DETAILS; ++i) addDetail(r, "detail", "a value");
    CountingSink sink;
    char buf[140];
    PowerLogLine::write(sink, buf, sizeof(buf), 5, r, "awake");
    CHECK(sink.writes.size() == 1);
    const std::string& line = sink.writes[0];
    CHECK(line.size() < sizeof(buf));
    CHECK(count(line, '\n') == 1);
    CHECK(count(line, '"') % 2 == 0);
    CHECK(line.compare(line.size() - 3, 3, "\"\r\n") == 0);
    CHECK(count(line, '"') < 2u + 2u * PowerReading::MAX_DETAILS);
}

int main() {
    typicalLine();
    unknownsLine();
    longestLine();
    smallBuffer();
    std::printf("power_log_line_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
