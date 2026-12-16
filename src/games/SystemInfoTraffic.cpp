// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SystemInfoApp.h"

#include "UpdateChannel.h"
#include "hal/Board.h"
#include "hal/TrafficLog.h"
#include "ui/Lang.h"

#include <string.h>
#include <time.h>

using Lang::tr;

/* THE TRAFFIC TAB: every request this console made to the internet in the
 * last 31 days, newest first, with what came back. Read from Board's traffic
 * log (hal/TrafficLog.h), which is kept on the console and never sent. The
 * servers and paths are listed once, under the requests, from the same
 * constants the requests are made with; each request says which it went to.
 *
 * The requests come first, two rows each: when, what it said, the status and
 * the size; then how many times that day and the server. A narrow list
 * (portrait) gives the status and size a third row. The list is paged,
 * because it holds RowList::MAX_ROWS rows and a month can be over a hundred. */

namespace {
/* Requests a page. The list holds RowList::MAX_ROWS (48) rows, and 18 go
 * on everything that is not a request: 15 of two rows, or 10 of three. */
constexpr uint8_t PAGE_WIDE = 15;
constexpr uint8_t PAGE_NARROW = 10;
/* Below this the value column holds about 21 characters, and the status
 * and size go on a row of their own (portrait, 240px). */
constexpr int16_t NARROW_BELOW = 300;
constexpr int16_t VALUE_COLUMN = 96;   // labels here are at most 15 characters

/* The manifest URL, split where the host ends. Compiled in, never read from
 * an answer (include/UpdateChannel.h). */
void manifestHostAndPath(char* host, size_t hostCap, const char*& path) {
    const char* url = BRAINO_UPDATE_MANIFEST_URL;
    const char* start = strstr(url, "://");
    start = start != nullptr ? start + 3 : url;
    const char* slash = strchr(start, '/');
    path = slash != nullptr ? slash : "/";
    const size_t len = slash != nullptr ? static_cast<size_t>(slash - start) : strlen(start);
    snprintf(host, hostCap, "%.*s", static_cast<int>(len), start);
}

const char* serverName(Traffic::Host host, const char* setServer, const char* manifestHost) {
    switch (host) {
        case Traffic::Host::NtpSet:         return setServer;
        case Traffic::Host::NtpGoogle:      return "time.google.com";
        case Traffic::Host::NtpCloudflare:  return "time.cloudflare.com";
        case Traffic::Host::NtpDaemon:      return tr("SNTP client");
        case Traffic::Host::IpApi:          return "ip-api.com";
        case Traffic::Host::UpdateManifest: return manifestHost;
    }
    return "?";
}

const char* flowName(Traffic::Flow flow) {
    switch (flow) {
        case Traffic::Flow::Ntp:      return Lang::key("Clock");
        case Traffic::Flow::TimeZone: return Lang::key("Time zone");
        case Traffic::Flow::Update:   return Lang::key("Update");
    }
    return "?";
}

/* The HTTP status and the size of the answer, after `lead`; empty when
 * there is neither. */
void statusText(const Traffic::Entry& e, const char* lead, char* out, size_t cap) {
    if (e.code > 0) snprintf(out, cap, "%s%d, %u B", lead, e.code, e.bytes);
    else if (e.bytes > 0) snprintf(out, cap, "%s%u B", lead, e.bytes);
    else out[0] = '\0';
}

/* What it said: the summary when it answered, why not when it did not,
 * then -- unless the list is narrow and gives it a row -- the status. */
void describe(const Traffic::Entry& e, bool withStatus, char* out, size_t cap) {
    const char* what = tr(flowName(e.flow()));
    char status[24] = "";
    if (withStatus) statusText(e, ", ", status, sizeof(status));
    switch (e.result()) {
        case Traffic::Result::Ok:
            if (e.flow() == Traffic::Flow::TimeZone) {
                const int16_t m = e.offsetMinutes();
                const int16_t a = m < 0 ? static_cast<int16_t>(-m) : m;
                snprintf(out, cap, "%s: UTC%c%d:%02d%s", what, m < 0 ? '-' : '+', a / 60, a % 60,
                         status);
            } else if (e.flow() == Traffic::Flow::Update) {
                uint8_t ma, mi, pa;
                e.version(ma, mi, pa);
                snprintf(out, cap, tr("%s: newest %u.%u.%u%s"), what, ma, mi, pa, status);
            } else {
                snprintf(out, cap, tr("%s: time received%s"), what, status);
            }
            return;
        case Traffic::Result::HttpStatus:
            if (e.code < 0) snprintf(out, cap, tr("%s: failed (%d)"), what, e.code);
            else snprintf(out, cap, tr("%s: refused, HTTP %d"), what, e.code);
            return;
        case Traffic::Result::BadReply:
            snprintf(out, cap, tr("%s: answer not used%s"), what, status);
            return;
        case Traffic::Result::NoReply:  snprintf(out, cap, tr("%s: no answer"), what); return;
        case Traffic::Result::NoName:   snprintf(out, cap, tr("%s: name not found"), what); return;
        case Traffic::Result::NotSent:  snprintf(out, cap, tr("%s: not sent"), what); return;
    }
    snprintf(out, cap, "%s", what);
}

void stamp(uint32_t at, const char* fmt, char* out, size_t cap) {
    const time_t t = static_cast<time_t>(at);
    struct tm tmv{};
    localtime_r(&t, &tmv);
    strftime(out, cap, fmt, &tmv);
}
}  // namespace

namespace {
uint8_t pageSize(GameHost& host) {
    return host.display().width() < NARROW_BELOW ? PAGE_NARROW : PAGE_WIDE;
}
}

uint8_t SystemInfoApp::trafficPages(GameHost& host) {
    const uint8_t n = host.board().trafficLog().count();
    const uint8_t page = pageSize(host);
    return n == 0 ? 1 : static_cast<uint8_t>((n + page - 1) / page);
}

void SystemInfoApp::buildTrafficRows(GameHost& host) {
    Board& board = host.board();
    const Traffic::Log& log = board.trafficLog();

    char manifestHost[48];
    const char* manifestPath = "/";
    manifestHostAndPath(manifestHost, sizeof(manifestHost), manifestPath);
    char setServer[48];
    snprintf(setServer, sizeof(setServer), "%s", board.ntpServer().c_str());

    rows_.clear();
    rows_.setValueColumn(VALUE_COLUMN);

    const uint8_t pages = trafficPages(host);
    if (trafficPage_ >= pages) trafficPage_ = static_cast<uint8_t>(pages - 1);

    rows_.addSection("Last 31 days");
    if (log.count() == 0) {
        rows_.addRow("Nothing yet", tr("No request in 31 days"), Ui::muted());
    } else {
        const bool narrow = host.display().width() < NARROW_BELOW;
        const uint8_t page = pageSize(host);
        const uint8_t first = static_cast<uint8_t>(trafficPage_ * page);
        const uint8_t last = static_cast<uint8_t>(
            first + page < log.count() ? first + page : log.count());
        char range[RowList::VALUE_MAX];
        snprintf(range, sizeof(range), tr("%u-%u of %u, newest first"),
                 static_cast<unsigned>(first + 1), static_cast<unsigned>(last),
                 static_cast<unsigned>(log.count()));
        rows_.addRow("Showing", range, Ui::muted());

        for (uint8_t i = first; i < last; ++i) {
            const Traffic::Entry& e = log.newest(i);
            char when[RowList::LABEL_MAX];
            if (e.dated()) {
                stamp(e.at, "%m-%d %H:%M", when, sizeof(when));
            } else {
                snprintf(when, sizeof(when), "%s", tr("Clock not set"));
            }
            char said[RowList::VALUE_MAX];
            describe(e, !narrow, said, sizeof(said));
            rows_.addTextRow(when, said,
                         e.result() == Traffic::Result::Ok ? Ui::text() : Ui::warning());

            char times[RowList::LABEL_MAX] = "";
            if (e.count > 1) {
                char until[8];
                stamp(e.lastAt(), "%H:%M", until, sizeof(until));
                snprintf(times, sizeof(times), tr(" x%u to %s"), static_cast<unsigned>(e.count), until);
            }
            rows_.addTextRow(times, serverName(e.host(), setServer, manifestHost), Ui::muted());
            if (narrow) {
                char status[24];
                statusText(e, "", status, sizeof(status));
                if (status[0] != '\0') rows_.addRow("", status, Ui::muted());
            }
        }
        if (trafficPage_ + 1 < pages) rows_.addAction(tr("Older"), TRAFFIC_OLDER);
        if (trafficPage_ > 0) rows_.addAction(tr("Newer"), TRAFFIC_NEWER);
    }

    /* Where each kind of request goes, read from the constants the requests
     * are made with. After the requests, which are what the tab is opened for. */
    rows_.addSection("Where it goes");
    rows_.addRow("Time zone", "ip-api.com");
    rows_.addRow("", "/line/?fields=offset");
    rows_.addRow("Update", manifestHost);
    rows_.addRow("", manifestPath);
    rows_.addRow("Clock (NTP)", setServer);
    rows_.addRow("If no answer", "time.google.com");
    rows_.addRow("", "time.cloudflare.com");

    /* The privacy statement for this list, where the list is. */
    rows_.addSection("This list");
    rows_.addRow("Kept", tr("Here, 31 days, then dropped"));
    rows_.addRow("Sent", tr("Never"));
    rows_.addRow("Not kept", tr("Any IP address, network name,"));
    rows_.addRow("", tr("place or reply body"));
    rows_.addRow("Not listed", tr("Bluetooth beacon: not a request"));
}
