// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

/* THE RECORD OF WHAT THIS CONSOLE ASKED THE INTERNET, KEPT ON THE CONSOLE.
 *
 * Every request the firmware makes once Wi-Fi is up -- the NTP time queries,
 * the ip-api.com time-zone lookup and the daily update check, which with the
 * Bluetooth beacon are the four flows CLAUDE.md allows and the only ones there
 * are -- is written here at the one place it is made, with what came back.
 * System Info's Traffic tab reads it. Nothing reads it to send anywhere: it is
 * a record shown to whoever holds the console, and it never leaves it. The
 * beacon is not a request and is not listed; DNS look-ups are part of the
 * request they serve and are not listed apart.
 *
 * WHAT IS KEPT, AND WHAT NEVER IS. A record is sixteen bytes: when, which
 * flow, which of five compiled-in servers, the result, the status code, the
 * size of the answer, and a four-byte summary of it -- a time-zone offset, a
 * version number. Never a reply's body, and nothing that identifies the
 * network or the person: no IP address (ours, the router's or the server's),
 * no network name, no place. ip-api.com is asked for `fields=offset` alone, so
 * it never sends a place or an address, and if it ever did it would not fit in
 * four bytes. The servers are an enum, so a server name typed into Settings is
 * not stored either; the tab shows the one set now.
 *
 * HOW LONG. Thirty-one days, then the record is dropped -- on every read and
 * every write, not on a schedule. A month of real traffic is about four rows a
 * day, because the same answer from the same server within a day is one row
 * with a count and a first and last time: lwIP's SNTP client asks every three
 * hours, the probe asks on every join, the update check daily and the
 * time-zone lookup once a boot. CAPACITY covers 32 days of that. Past it --
 * a network that fails in a different way every hour -- the oldest row goes
 * first, so the list is always the newest traffic and may cover less than a
 * month; it never grows.
 *
 * A record made before the clock is set (the time-zone lookup runs before
 * the first NTP answer, on purpose) holds seconds since start instead of a
 * date, and is dated when the clock is set. One still undated when the
 * console restarts can never be dated, so its age against the 31 days cannot
 * be known: it is dropped when the log is loaded.
 *
 * Pure C++ with no Arduino in it; test/host/traffic_log_test.cpp proves it.
 * The Board (BoardTraffic.cpp) owns the one instance and its NVS key. */

namespace Traffic {

enum class Flow : uint8_t { Ntp = 0, TimeZone = 1, Update = 2 };

/* The five places a request can go, all compiled in. NtpSet is whatever the
 * Settings NTP server is; NtpDaemon is lwIP's SNTP client, which asks the set
 * server and falls back to the two others without saying which answered. */
enum class Host : uint8_t {
    NtpSet = 0, NtpGoogle = 1, NtpCloudflare = 2, NtpDaemon = 3,
    IpApi = 4, UpdateManifest = 5,
};

enum class Result : uint8_t {
    Ok = 0,
    HttpStatus = 1,   // an HTTP status other than 200, or a client error (<0)
    BadReply = 2,     // an answer that was not what was asked for
    NoReply = 3,      // asked, and nothing came back in time
    NoName = 4,       // the server's name did not resolve
    NotSent = 5,      // the request could not be started
};

struct Entry {
    /* Unix seconds when first seen. Below EARLIEST_DATE it is seconds since
     * start instead: the clock had not been set (see above). */
    uint32_t at = 0;
    uint16_t spanMinutes = 0;   // last seen, after `at`
    uint8_t count = 0;          // stops at 255
    uint8_t kind = 0;           // flow << 6 | host << 3 | result
    int16_t code = 0;           // HTTP status or client error; 0 for NTP
    uint16_t bytes = 0;         // size of the answer that came back
    uint8_t value[4] = {0, 0, 0, 0};   // the summary; see the helpers

    Flow flow() const { return static_cast<Flow>(kind >> 6); }
    Host host() const { return static_cast<Host>((kind >> 3) & 0x07); }
    Result result() const { return static_cast<Result>(kind & 0x07); }
    bool dated() const;
    uint32_t lastAt() const { return at + static_cast<uint32_t>(spanMinutes) * 60UL; }

    /* The summaries. A time zone: its offset in minutes. An update check:
     * the newest version, a.b.c. NTP: nothing -- the result is the summary. */
    int16_t offsetMinutes() const;
    void version(uint8_t& major, uint8_t& minor, uint8_t& patch) const;
};
static_assert(sizeof(Entry) == 16, "a traffic record is sixteen bytes on every platform");

Entry make(Flow flow, Host host, Result result, int16_t code, uint16_t bytes);
Entry withOffset(Entry e, int16_t minutes);
Entry withVersion(Entry e, uint8_t major, uint8_t minor, uint8_t patch);

class Log {
public:
    static constexpr uint8_t CAPACITY = 128;
    static constexpr uint32_t KEEP_SECONDS = 31UL * 24UL * 3600UL;
    static constexpr uint32_t MERGE_SECONDS = 24UL * 3600UL;
    /* 2021-01-01. A clock that reads earlier has not been set. */
    static constexpr uint32_t EARLIEST_DATE = 1609459200UL;
    static constexpr uint8_t FORMAT = 1;

    /* Exactly what goes to NVS, and what comes back. Oldest first. */
    struct Stored {
        uint8_t format = FORMAT;
        uint8_t capacity = CAPACITY;
        uint8_t used = 0;
        uint8_t reserved = 0;
        Entry entries[CAPACITY];
    };

    void clear();

    /* Take a stored log back. Anything that is not this format and size is
     * not ours to read and the log starts empty (false). Expires as it goes,
     * and drops records left undated by an earlier start. */
    bool load(const void* bytes, size_t len, uint32_t now);
    const Stored& stored() const { return stored_; }

    /* The same, without a second copy: the caller reads the stored bytes
     * straight into storage() and then calls adopt() with how many it got.
     * A 2 KB copy on the loop task's stack is what this saves. */
    Stored& storage() { return stored_; }
    bool adopt(size_t len, uint32_t now);

    /* Record one request. `now` is the clock's Unix seconds (anything before
     * EARLIEST_DATE means unset) and `uptimeSeconds` the seconds since
     * start. The same answer from the same server as a row first seen in the
     * last day is that row again. */
    void record(Entry e, uint32_t now, uint32_t uptimeSeconds);

    /* The clock has been set: date every record made before it. */
    bool dateUndated(uint32_t now, uint32_t uptimeSeconds);

    /* Drop every dated record last seen more than KEEP_SECONDS before `now`.
     * True if anything went. Does nothing while the clock is unset. */
    bool expire(uint32_t now);

    uint8_t count() const { return stored_.used; }
    /* 0 is the newest. */
    const Entry& newest(uint8_t i) const;

private:
    void dropAt(uint8_t index);

    Stored stored_;
};

}  // namespace Traffic
