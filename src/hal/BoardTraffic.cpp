// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Board.h"

#include <atomic>
#include <esp_sntp.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

/* THE TRAFFIC LOG'S HALF THAT KNOWS ABOUT THE BOARD: where it is kept, what
 * time it is, and lwIP's SNTP client. The log itself, and everything it
 * promises about what is and is not kept, is hal/TrafficLog.h.
 *
 * Recording is one call at the place each request is made -- detectTimezone()
 * and ntpUdpProbe() in BoardNetwork.cpp, fetchUpdateManifest() in
 * BoardUpdate.cpp -- and adds no request of its own. Those files compile into
 * the Linux and Android builds as well, through host/shim/, so the record is
 * the same on every platform without an interface: there is no difference to
 * put behind one. */

namespace {
constexpr const char* TRAFFIC_KEY = "traffic";

/* Counted on lwIP's task, read on the loop's. Nothing else crosses. */
std::atomic<uint8_t> sntpAnswers{0};

void onSntpAnswer(struct timeval* tv) {
    (void)tv;
    uint8_t n = sntpAnswers.load();
    while (n < 255 && !sntpAnswers.compare_exchange_weak(n, static_cast<uint8_t>(n + 1))) {
    }
}

uint32_t clockNow() {
    const time_t now = time(nullptr);
    return now > 0 ? static_cast<uint32_t>(now) : 0;
}

uint32_t uptimeSeconds() { return millis() / 1000UL; }
}

void Board::loadTraffic() {
    if (trafficLoaded_) return;
    trafficLoaded_ = true;
    /* Read straight into the log: no second 2 KB copy, on the stack or off
     * it. adopt() refuses anything not of this shape and starts empty. */
    const size_t len = prefs_.getBytesLength(TRAFFIC_KEY);
    size_t got = 0;
    if (len == sizeof(Traffic::Log::Stored)) {
        got = prefs_.getBytes(TRAFFIC_KEY, &trafficLog_.storage(), len);
    }
    trafficLog_.adopt(got, clockNow());
}

void Board::saveTraffic() {
    prefs_.putBytes(TRAFFIC_KEY, &trafficLog_.stored(), sizeof(Traffic::Log::Stored));
}

void Board::recordTraffic(const Traffic::Entry& entry) {
    loadTraffic();
    trafficLog_.record(entry, clockNow(), uptimeSeconds());
    saveTraffic();
}

const Traffic::Log& Board::trafficLog() {
    loadTraffic();
    /* Expired on read in RAM only; the next record writes it back. */
    trafficLog_.expire(clockNow());
    return trafficLog_;
}

/* lwIP keeps the callback, so this only has to be said once; saying it again
 * on every configuration is harmless and keeps the call beside configTzTime().
 * The client reports the answers it gets and nothing else: a poll no server
 * answered is invisible to the firmware, so it cannot be listed. Nor does it
 * say which of its three servers answered -- it asks the set one first and
 * falls back -- so its rows name it, the client, rather than guessing. */
void Board::watchSntp() {
    sntp_set_time_sync_notification_cb(onSntpAnswer);
}

void Board::trafficClockSet() {
    loadTraffic();
    if (trafficLog_.dateUndated(clockNow(), uptimeSeconds())) saveTraffic();
}

void Board::drainSntpAnswers() {
    uint8_t n = sntpAnswers.exchange(0);
    if (n > 0) noteTimeSyncSuccess();
    while (n-- > 0) {
        recordTraffic(Traffic::make(Traffic::Flow::Ntp, Traffic::Host::NtpDaemon,
                                    Traffic::Result::Ok, 0, 48));
    }
}

Traffic::Host Board::ntpHostFor(const char* host, const char* setServer) {
    if (setServer != nullptr && strcmp(host, setServer) == 0) return Traffic::Host::NtpSet;
    if (strcmp(host, "time.google.com") == 0) return Traffic::Host::NtpGoogle;
    if (strcmp(host, "time.cloudflare.com") == 0) return Traffic::Host::NtpCloudflare;
    return Traffic::Host::NtpSet;
}
