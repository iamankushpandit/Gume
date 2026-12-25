// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "PowerProbe.h"

/* The minute's `[power]` log line, composed whole and handed over in one write.
 *
 * The power task prints it, and the loop prints the console's replies, so
 * the two meet on one serial port. The line used to go out in a write per
 * detail and then the line end, and a reply could land between any two of
 * them -- `... Busiest 2="1% braino"ok key="sound" ...` -- which broke "every
 * reply is one line" for every tool reading the port. One write is one
 * line: the ESP32 core holds the UART's lock (or the USB port's) for the
 * whole of a write, and the PC build's stdout holds its own.
 *
 * Pure, with no Arduino, so test/host/power_log_line_test.cpp can count the
 * writes. The sink is whatever has `write(const uint8_t*, size_t)`: Serial
 * on every platform, a counter in the test. */
namespace PowerLogLine {

/* Room for every field and all MAX_DETAILS details at their longest, which
 * is about 420 characters. A detail that would not fit whole is left out
 * rather than cut, so a line never ends inside a quote. */
constexpr size_t CAP = 512;

/* Append to `buf` at `len`; on overflow put the end back and say so. The
 * last two bytes before the terminator are kept for the line end. */
inline bool append(char* buf, size_t cap, size_t& len, const char* fmt, ...) {
    const size_t room = cap - 2 - len;   // "\r\n" is always left room for
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(buf + len, room, fmt, ap);
    va_end(ap);
    if (n < 0 || static_cast<size_t>(n) >= room) {
        buf[len] = '\0';
        return false;
    }
    len += static_cast<size_t>(n);
    return true;
}

inline long orMinusOne(int32_t v) {
    return static_cast<long>(v == PowerReading::UNKNOWN ? -1 : v);
}

/* The whole line, "\r\n" included, into `buf` (at least 64 bytes). Returns
 * its length. */
inline size_t compose(char* buf, size_t cap, uint32_t seconds, const PowerReading& now,
                      const char* label) {
    size_t len = 0;
    buf[0] = '\0';
    append(buf, cap, len, "[power] t=%lu pct=%d mv=%ld ma=%ld charger=%d cpu=%d mhz=%ld state=\"%s\"",
           static_cast<unsigned long>(seconds), now.percent, orMinusOne(now.cellMillivolts),
           orMinusOne(now.milliamps), now.onCharger, now.cpuPercent, orMinusOne(now.cpuMhz),
           label);
    for (uint8_t i = 0; i < now.detailCount && i < PowerReading::MAX_DETAILS; ++i) {
        if (!append(buf, cap, len, " %s=\"%s\"", now.details[i].label, now.details[i].value)) break;
    }
    buf[len++] = '\r';
    buf[len++] = '\n';
    buf[len] = '\0';
    return len;
}

/* Compose into `buf` and write it to `sink` in one call. */
template <typename Sink>
size_t write(Sink& sink, char* buf, size_t cap, uint32_t seconds, const PowerReading& now,
             const char* label) {
    const size_t len = compose(buf, cap, seconds, now, label);
    sink.write(reinterpret_cast<const uint8_t*>(buf), len);
    return len;
}

}   // namespace PowerLogLine
