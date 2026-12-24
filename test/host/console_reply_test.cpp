// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the console's reply gatherer (src/engine/ConsoleReply.h):
// a reply written a field at a time reaches the port as one write per line,
// so a line another task logs meanwhile -- the power task's `[power]`, the
// watchdog's -- falls between replies and never inside one. The Print here
// is a stand-in with Arduino's shape: write(uint8_t) and write(buf, len)
// virtual, print and println on top of them.
//
// Run by CI (tools/run_host_tests.py). From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/console_reply_test.cpp -o /tmp/console_reply && /tmp/console_reply

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "engine/ConsoleReply.h"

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

class Print {
public:
    virtual ~Print() = default;
    virtual size_t write(uint8_t c) = 0;
    virtual size_t write(const uint8_t* data, size_t len) {
        size_t n = 0;
        for (size_t i = 0; i < len; ++i) n += write(data[i]);
        return n;
    }
    size_t write(const char* s) { return write(reinterpret_cast<const uint8_t*>(s), std::strlen(s)); }
    size_t print(const char* s) { return write(s); }
    size_t print(char c) { return write(static_cast<uint8_t>(c)); }
    size_t println() { return print("\r\n"); }
    size_t println(const char* s) { return print(s) + println(); }
};

/* The port: keeps each write as it came. */
class Port : public Print {
public:
    std::vector<std::string> writes;
    size_t write(uint8_t c) override {
        writes.emplace_back(1, static_cast<char>(c));
        return 1;
    }
    size_t write(const uint8_t* data, size_t len) override {
        writes.emplace_back(reinterpret_cast<const char*>(data), len);
        return len;
    }
};

/* A reply the way the console's commands write one: a field at a time. */
static void piecesBecomeOneWrite() {
    Port port;
    WholeLines<Print, 256> reply(port);
    reply.print("ok source=\"probe\"");
    reply.print(' ');
    reply.print("pct=\"87\"");
    CHECK(port.writes.empty());          // nothing until the line ends
    reply.println();
    CHECK(port.writes.size() == 1);
    CHECK(port.writes[0] == "ok source=\"probe\" pct=\"87\"\r\n");
    reply.finish();
    CHECK(port.writes.size() == 1);      // nothing left over
}

/* A log line from another task between two fields lands outside the reply. */
static void logLineFallsBetweenReplies() {
    Port port;
    WholeLines<Print, 256> reply(port);
    reply.print("ok key=\"sound\"");
    port.print("[power] t=60 pct=87\r\n");   // the power task, meanwhile
    reply.print(" value=\"on\"");
    reply.println();
    CHECK(port.writes.size() == 2);
    CHECK(port.writes[0] == "[power] t=60 pct=87\r\n");
    CHECK(port.writes[1] == "ok key=\"sound\" value=\"on\"\r\n");
}

/* Two lines in one call are two writes, each whole. */
static void eachLineIsItsOwnWrite() {
    Port port;
    WholeLines<Print, 256> reply(port);
    reply.print("ok a=\"1\"\r\nok b=\"2\"\r\n");
    CHECK(port.writes.size() == 2);
    CHECK(port.writes[0] == "ok a=\"1\"\r\n");
    CHECK(port.writes[1] == "ok b=\"2\"\r\n");
}

/* A reply with no line end still goes out at finish(). */
static void finishWritesTheRest() {
    Port port;
    WholeLines<Print, 256> reply(port);
    reply.print("ok partial");
    reply.finish();
    CHECK(port.writes.size() == 1);
    CHECK(port.writes[0] == "ok partial");
}

/* Longer than the buffer: CAP-sized writes, nothing lost. */
static void overlongLineIsChunked() {
    Port port;
    WholeLines<Print, 16> reply(port);
    const std::string text = "ok commands=\"identify get set power help\"";
    reply.println(text.c_str());
    std::string all;
    for (const std::string& w : port.writes) {
        CHECK(w.size() <= 16);
        all += w;
    }
    CHECK(all == text + "\r\n");
}

int main() {
    piecesBecomeOneWrite();
    logLineFallsBetweenReplies();
    eachLineIsItsOwnWrite();
    finishWritesTheRest();
    overlongLineIsChunked();
    std::printf("console_reply_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
