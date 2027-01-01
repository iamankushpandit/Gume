// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Board.h"
#include "Clock.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_sntp.h>
#include <stdarg.h>
#include <sys/time.h>
#include <time.h>
#include "SecretStore.h"
#include "SleepPower.h"
#include "Watchdog.h"
#include "RadioDuty.h"
#include "ui/Lang.h"

namespace {
constexpr const char* DEFAULT_NTP_SERVER = "pool.ntp.org";
constexpr uint32_t TIME_CONNECT_TIMEOUT_MS = 20000;
constexpr uint32_t TIME_SYNC_TIMEOUT_MS = 45000;
constexpr uint32_t TIME_RETRY_MS = 5UL * 60UL * 1000UL;
constexpr const char* NTP_ENABLED_KEY = "ntpOn";
constexpr const char* NTP_RESYNC_HOURS_KEY = "ntpSyncHrs";

bool clockLooksValid() {
    struct tm t;
    return getLocalTime(&t, 0) && t.tm_year > (2020 - 1900);
}

struct TzZone { const char* name; const char* posix; };
const TzZone TZ_ZONES[] = {
    {"UTC", "UTC0"},
    {Lang::key("US Eastern"), "EST5EDT,M3.2.0,M11.1.0"},
    {Lang::key("US Central"), "CST6CDT,M3.2.0,M11.1.0"},
    {Lang::key("US Mountain"), "MST7MDT,M3.2.0,M11.1.0"},
    {Lang::key("US Arizona"), "MST7"},
    {Lang::key("US Pacific"), "PST8PDT,M3.2.0,M11.1.0"},
    {Lang::key("US Alaska"), "AKST9AKDT,M3.2.0,M11.1.0"},
    {Lang::key("Hawaii"), "HST10"},
    {Lang::key("Brazil (Sao Paulo)"), "<-03>3"},
    {Lang::key("UK / Ireland"), "GMT0BST,M3.5.0/1,M10.5.0"},
    {Lang::key("Central Europe"), "CET-1CEST,M3.5.0,M10.5.0/3"},
    {Lang::key("East Europe"), "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {Lang::key("India"), "IST-5:30"},
    {Lang::key("China"), "CST-8"},
    {Lang::key("Japan / Korea"), "JST-9"},
    {Lang::key("Sydney"), "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {Lang::key("New Zealand"), "NZST-12NZDT,M9.5.0,M4.1.0/3"},
};
constexpr uint8_t TZ_ZONE_COUNT = sizeof(TZ_ZONES) / sizeof(TZ_ZONES[0]);
}

void Board::logNetworkActivity(const char* fmt, ...) {
    NetworkActivity& entry = networkActivity_[networkActivityNext_];
    entry.atMs = millis();
    va_list args;
    va_start(args, fmt);
    vsnprintf(entry.detail, sizeof(entry.detail), fmt, args);
    va_end(args);

    networkActivityNext_ = static_cast<uint8_t>((networkActivityNext_ + 1) % NETWORK_ACTIVITY_CAP);
    if (networkActivityUsed_ < NETWORK_ACTIVITY_CAP) {
        networkActivityUsed_++;
    }
}

uint8_t Board::networkActivityCount() const {
    return networkActivityUsed_;
}

Board::NetworkActivity Board::networkActivity(uint8_t newestFirstIndex) const {
    NetworkActivity empty;
    if (newestFirstIndex >= networkActivityUsed_) {
        return empty;
    }

    int16_t index = static_cast<int16_t>(networkActivityNext_) - 1 - newestFirstIndex;
    while (index < 0) {
        index += NETWORK_ACTIVITY_CAP;
    }
    return networkActivity_[index];
}

void Board::noteTimeSyncSuccess() {
    lastTimeSyncMs_ = millis();
    lastTimeSyncEpoch_ = time(nullptr);
    Clock::noteChecked();
    trafficClockSet();
}

uint32_t Board::lastTimeSyncMs() const {
    return lastTimeSyncMs_;
}

time_t Board::lastTimeSyncEpoch() const {
    return lastTimeSyncEpoch_;
}

void Board::loadWifiCache() {
    if (wifiCacheLoaded_) return;
    wifiSsidCache_ = prefs_.isKey("wifiSsid") ? prefs_.getString("wifiSsid", "") : String();
    wifiPassCache_ = prefs_.isKey("wifiPass") ? prefs_.getString("wifiPass", "") : String();
    wifiCacheLoaded_ = true;
}

String Board::wifiSsid() {
    loadWifiCache();
    return wifiSsidCache_;
}

String Board::wifiPassword() {
    loadWifiCache();
    return wifiPassCache_;
}

void Board::setWifiCredentials(const char* ssid, const char* password) {
    const size_t nS = prefs_.putString("wifiSsid", ssid);
    const size_t nP = prefs_.putString("wifiPass", password);
    wifiSsidCache_ = ssid;
    wifiPassCache_ = password;
    wifiCacheLoaded_ = true;
    /* Byte counts, not the name -- see the note in BrainoApp::begin(). The
     * counts are what this line was ever for: a zero means the NVS write
     * failed, which is the failure that used to be silent. */
    Serial.printf("[wifi] saved -> ssid %u bytes, pass %u bytes\n",
                  (unsigned)nS, (unsigned)nP);
    dropPendingJoin();   // last: these may be its own name and password
}

void Board::clearWifiCredentials() {
    prefs_.remove("wifiSsid");
    prefs_.remove("wifiPass");
    wifiSsidCache_ = String();
    wifiPassCache_ = String();
    wifiCacheLoaded_ = true;
    stopTimeSync();
    leaveWifi();
    SecretStore::forgetWifi();
}

/* FORGOTTEN MEANS OFF IT.
 *
 * Forget and Reset device cleared the name and the password and left the link
 * up, so the console stayed on the network until it was switched off -- on
 * Linux through the restart as well, because the program that holds the
 * network outlives this one -- and the setup that came next said "No network
 * yet" of a console that was connected.
 *
 * The station stays up: disconnect(true, ...) takes the driver down with no
 * rest after the stop (RadioRest.h). The second argument has the driver drop the
 * name and the password it holds. On a computer, whose Wi-Fi is the system's,
 * HostWifiOs gives up a join of ours and leaves the link alone. */
void Board::leaveWifi() {
    dropPendingJoin();
    WiFi.disconnect(false, true);
    joinAgain_.stop();
    lastWifiBeginMs_ = 0;   // no WiFi.begin() of ours is left to wait for
    if (timeSyncState_ == TimeSyncState::Connecting) timeSyncState_ = TimeSyncState::Idle;
}

/* THE WI-FI SCREEN CAN BE LEFT IN THE MIDDLE OF A JOIN, AND THE JOIN GOES ON.
 *
 * Only that screen saved a network, and only while it was up. So Home pressed
 * at "Connecting to" put the console on a network it had no record of: the
 * setup said "No network yet" of a console that was connected, and the next
 * start knew nothing of it. */
void Board::finishJoin(const char* ssid, const char* password, uint32_t untilMs) {
    dropPendingJoin();
    snprintf(pendingSsid_, sizeof(pendingSsid_), "%s", ssid);
    snprintf(pendingPass_, sizeof(pendingPass_), "%s", password);
    pendingUntilMs_ = untilMs;
    joinAgain_.stop();   // the network just chosen, not the saved one
    if (joiningWifi()) holdWifi(true);   // RadioDuty: not stopped in the middle of it
}

void Board::dropPendingJoin() {
    if (!joiningWifi()) return;
    memset(pendingSsid_, 0, sizeof(pendingSsid_));
    memset(pendingPass_, 0, sizeof(pendingPass_));
    holdWifi(false);
}

/* Whether the console is on it is asked before whether the time is up: the
 * panel may have slept, or been locked, since it was. And on that network, by
 * its name -- a board says no more than that it is on one. */
void Board::tickPendingJoin(uint32_t now) {
    const wl_status_t status = WiFi.status();
    if (status == WL_CONNECTED && WiFi.SSID() == pendingSsid_) {
        setWifiCredentials(pendingSsid_, pendingPass_);
        beginTimeSync();
        return;
    }
    if (status != WL_CONNECT_FAILED && status != WL_NO_SSID_AVAIL &&
        static_cast<int32_t>(now - pendingUntilMs_) < 0) {
        return;
    }
    Serial.println("[wifi] the join left under way was not made");
    leaveWifi();
    beginTimeSync();
}

bool Board::hasWifiCredentials() {
    loadWifiCache();
    return wifiSsidCache_.length() > 0;
}

void Board::loadNtpEnabled() {
    cachedNtpEnabled_ = prefs_.getBool(NTP_ENABLED_KEY, true);
    ntpEnabledCached_ = true;
}

bool Board::ntpEnabled() {
    if (!ntpEnabledCached_) {
        loadNtpEnabled();
    }
    return cachedNtpEnabled_;
}

void Board::setNtpEnabled(bool enabled) {
    prefs_.putBool(NTP_ENABLED_KEY, enabled);
    cachedNtpEnabled_ = enabled;
    ntpEnabledCached_ = true;
    if (!enabled) stopTimeSync();
}

/* THE ONE GATE IN FRONT OF THE INTERNET: a network saved, and the time on.
 *
 * PRIVACY.md promises that a console with no Wi-Fi set up asks nobody
 * anything, and that turning the time off stops the time, the time-zone
 * lookup and the update check alike. Each request used to be guarded by
 * whichever caller remembered to, and four did not: Sync with the time off
 * asked for the time and the zone, picking a zone started lwIP's client,
 * that client went on polling after the switch, and the update check went on
 * until a restart because the clock still counted as synced. So the calls
 * that make a request ask this themselves -- detectTimezone(),
 * ntpUdpProbe(), applyTimeConfig() and tickUpdateCheck() -- and no caller
 * has to. test/host/internet_requests_test.cpp runs them all against a
 * network that is always up and counts what leaves. */
bool Board::mayAskInternet() {
    return ntpEnabled() && hasWifiCredentials();
}

/* Nothing more is to be asked: lwIP's client is stopped, since it polls on
 * its own, and the state machine starts over if the time is ever put back. */
void Board::stopTimeSync() {
    if (sntp_enabled()) sntp_stop();
    sntpConfigured_ = false;
    joinAgain_.stop();   // only the time wanted the network
    timeSyncState_ = TimeSyncState::Idle;
    lastSyncAttemptMs_ = 0;
}

uint8_t Board::clampNtpResyncHours(uint8_t hours) {
    if (hours < NTP_RESYNC_MIN_HOURS) return NTP_RESYNC_MIN_HOURS;
    if (hours > NTP_RESYNC_MAX_HOURS) return NTP_RESYNC_MAX_HOURS;
    return hours;
}

void Board::loadNtpResyncHours() {
    const uint8_t stored = prefs_.getUChar(NTP_RESYNC_HOURS_KEY, NTP_RESYNC_DEFAULT_HOURS);
    cachedNtpResyncHours_ = clampNtpResyncHours(stored);
    ntpResyncCached_ = true;
}

uint8_t Board::ntpResyncHours() {
    if (!ntpResyncCached_) {
        loadNtpResyncHours();
    }
    return cachedNtpResyncHours_;
}

void Board::setNtpResyncHours(uint8_t hours) {
    const uint8_t clamped = clampNtpResyncHours(hours);
    prefs_.putUChar(NTP_RESYNC_HOURS_KEY, clamped);
    cachedNtpResyncHours_ = clamped;
    ntpResyncCached_ = true;
}

uint32_t Board::ntpResyncIntervalMs() const {
    return static_cast<uint32_t>(cachedNtpResyncHours_) * 60UL * 60UL * 1000UL;
}

String Board::ntpServer() {
    String server = prefs_.getString("ntpServer", DEFAULT_NTP_SERVER);
    if (server.length() == 0) {
        server = DEFAULT_NTP_SERVER;
    }
    return server;
}

void Board::setNtpServer(const String& server) {
    prefs_.putString("ntpServer", server.length() > 0 ? server.c_str() : DEFAULT_NTP_SERVER);
}

bool Board::isWifiConnected() {
    return WiFi.status() == WL_CONNECTED;
}

/* THE ROUTER IS TOLD "braino", NOT HALF OF THIS BOARD'S MAC.
 *
 * Until this existed nothing in the firmware named the station, and the
 * Arduino core does not leave it unnamed: WiFiGeneric.cpp builds a default of
 * "esp32-" (or "esp32s3-") plus the low three bytes of the Wi-Fi MAC in hex,
 * and lwIP sends it to the router as DHCP option 12. So every console
 * volunteered the half of its MAC that identifies it, in a name the router
 * records in its client list and System Info draws on a screen that gets
 * photographed for bug reports -- which is the reason the boot banner prints
 * `device=` and never the MAC.
 *
 * The MAC itself is in every frame the radio sends and no name can change
 * that. This is about not ALSO writing it into a field whose only job is to
 * be read by people.
 *
 * ORDER MATTERS, and it was read out of the core rather than assumed.
 * WiFi.setHostname() does not touch the interface; it copies the string into
 * a static buffer. The interface is given that buffer's contents inside
 * WiFiGenericClass::mode(), on a transition into a mode that includes the
 * station, before esp_wifi_start() -- and mode() returns early, applying
 * nothing, when the mode is already the one asked for. So a name set after
 * the station is up is not sent until the station is next restarted.
 *
 * That is why this is called twice over: once from Board::begin(), before
 * any radio code has run, which alone is enough -- the buffer then never
 * holds the MAC form at all -- and again immediately before each call that
 * can start the station, so the guarantee is readable at the place it
 * matters and survives somebody moving the boot call. It is a short string
 * copy; calling it again costs nothing. */
void Board::applyWifiHostname() {
    WiFi.setHostname(WIFI_HOSTNAME);
}

uint8_t Board::tzZoneCount() { return TZ_ZONE_COUNT; }

const char* Board::tzZonePosix(uint8_t index) {
    if (index >= TZ_ZONE_COUNT) return "UTC0";
    return TZ_ZONES[index].posix;
}

const char* Board::tzZoneName(uint8_t index) {
    if (index >= TZ_ZONE_COUNT) return "?";
    return TZ_ZONES[index].name;
}

bool Board::tzZoneChosen() {
    return prefs_.getUChar("tzZone", 0xFF) != 0xFF;
}

uint8_t Board::tzZoneIndex() {
    const uint8_t i = prefs_.getUChar("tzZone", 0);
    return i < TZ_ZONE_COUNT ? i : 0;
}

void Board::setTzZoneIndex(uint8_t index) {
    if (index >= TZ_ZONE_COUNT) index = 0;
    prefs_.putUChar("tzZone", index);
    tzAutoDetected_ = false;
    if (WiFi.status() == WL_CONNECTED) {
        applyTimeConfig();
        lastResyncMs_ = millis();
    } else {
        setenv("TZ", TZ_ZONES[index].posix, 1);
        tzset();
    }
}

void Board::setTzAutomatic() {
    if (!tzZoneChosen()) return;    // it is already, and has asked or will
    prefs_.putUChar("tzZone", 0xFF);
    tzAutoDetected_ = false;
    /* Now if it can be, and otherwise on the next connection, as on a console
     * that never picked one. With the time switched off there is no lookup at
     * all, which is what PRIVACY.md says that switch does. */
    lookUpTimezoneOnce();
}

int16_t Board::tzOffsetMinutes() {
    return static_cast<int16_t>(prefs_.getShort("tzOffMin", 0));
}

void Board::setTzOffsetMinutes(int16_t minutes) {
    if (minutes < -12 * 60) minutes = -12 * 60;
    if (minutes > 14 * 60) minutes = 14 * 60;
    prefs_.putShort("tzOffMin", minutes);
    if (WiFi.status() == WL_CONNECTED) {
        applyTimeConfig();
        lastResyncMs_ = millis();
    }
}

bool Board::detectTimezone() {
    if (!mayAskInternet() || tzZoneChosen()) return false;
    if (WiFi.status() != WL_CONNECTED) return false;
    const Watchdog::Pause wdtPause;
    /* What came back, for the Traffic tab: the offset, never the body. */
    const auto note = [this](Traffic::Result result, int code, size_t bytes) {
        recordTraffic(Traffic::make(Traffic::Flow::TimeZone, Traffic::Host::IpApi, result,
                                    static_cast<int16_t>(code),
                                    static_cast<uint16_t>(bytes > 0xFFFF ? 0xFFFF : bytes)));
    };

    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin("http://ip-api.com/line/?fields=offset")) {
        Serial.println("[time] tz lookup: http.begin failed");
        logNetworkActivity("HTTP ip-api.com begin fail");
        note(Traffic::Result::NotSent, 0, 0);
        return false;
    }
    Serial.println("[time] tz lookup: querying ip-api.com");
    logNetworkActivity("HTTP ip-api.com GET");

    const int code = http.GET();
    if (code != 200) {
        Serial.printf("[time] tz lookup failed, http %d\n", code);
        logNetworkActivity("HTTP ip-api.com %d", code);
        note(Traffic::Result::HttpStatus, code, 0);
        http.end();
        return false;
    }

    /* The reply is one short line, a signed count of seconds: "-18000\n".
     * It arrives over plain HTTP, so anybody on the network a console has
     * joined can write it. A reply that does not say how long it is, or says
     * it is longer than a number can be, is not read at all; the rest goes
     * into a fixed buffer under one deadline (readHttpBody(), below). This
     * used to be http.getString(), which grows a heap String for as long as
     * the far end keeps sending. */
    constexpr size_t TZ_REPLY_CAP = 15;
    const int declared = http.getSize();
    if (declared <= 0 || static_cast<size_t>(declared) > TZ_REPLY_CAP) {
        Serial.printf("[time] tz lookup: a reply of %d bytes is not an offset\n", declared);
        logNetworkActivity("HTTP ip-api.com bad length");
        note(Traffic::Result::BadReply, code, declared > 0 ? static_cast<size_t>(declared) : 0);
        http.end();
        return false;
    }
    char body[TZ_REPLY_CAP + 1];
    const size_t used = readHttpBody(http.getStreamPtr(), body,
                                     static_cast<size_t>(declared), 4000);
    body[used] = '\0';
    http.end();
    if (used != static_cast<size_t>(declared)) {   // cut short: half a number
        note(Traffic::Result::BadReply, code, used);
        return false;
    }

    /* The whole line has to be the number. toInt() took whatever digits a
     * reply happened to start with. */
    char* end = nullptr;
    const long seconds = strtol(body, &end, 10);
    bool isOffset = end != body;
    while (isOffset && (*end == '\r' || *end == '\n' || *end == ' ')) ++end;
    isOffset = isOffset && *end == '\0' && seconds >= -12 * 3600L && seconds <= 14 * 3600L;
    if (!isOffset) {
        note(Traffic::Result::BadReply, code, used);
        return false;
    }

    const int16_t minutes = static_cast<int16_t>(seconds / 60);
    recordTraffic(Traffic::withOffset(
        Traffic::make(Traffic::Flow::TimeZone, Traffic::Host::IpApi, Traffic::Result::Ok,
                      static_cast<int16_t>(code), static_cast<uint16_t>(used)),
        minutes));
    Serial.printf("[time] detected UTC%+d:%02d from public IP\n",
                  minutes / 60, abs(minutes % 60));
    logNetworkActivity("HTTP ip-api.com ok tz=%+d", minutes / 60);
    prefs_.putShort("tzOffMin", minutes);
    tzAutoDetected_ = true;
    applyTimeConfig();
    return true;
}

/* THE BODY OF A REPLY: A FEW BYTES, AND NOT FOR EVER.
 *
 * Both HTTP requests this firmware makes are answered with a few short lines,
 * and neither answer can be trusted: the timezone lookup is plain HTTP and
 * the update manifest's certificate is deliberately not checked
 * (include/UpdateChannel.h), so whoever runs the network a console has joined
 * can answer in the server's place. What such an answer may SAY is bounded
 * where each one is parsed. This bounds what it may COST:
 *
 *   - It lands in the caller's fixed buffer, never in a String.
 *   - It has one deadline for the whole body. Stream::readBytes() waits up
 *     to a second for EACH byte, so a reply dripped out a byte at a time held
 *     the loop task for as many seconds as the buffer has bytes -- and it is
 *     read inside a Watchdog::Pause, so nothing would have rebooted it.
 *
 * No delay() in the wait, for the reason tools/check_frame_rules.py refuses
 * one: read() answers at once when nothing has arrived, which is the loop
 * Stream::readBytes() runs too. A connection closed with nothing left to
 * read ends it early.
 *
 * NOT covered, because it is inside the HTTP library: the status line and the
 * headers, read before this is reached, have a timeout between bytes and none
 * overall. Bounding those means moving the request off the loop task. */
size_t Board::readHttpBody(WiFiClient* stream, char* out, size_t want, uint32_t withinMs) {
    if (stream == nullptr || out == nullptr) return 0;
    size_t used = 0;
    const uint32_t startedMs = millis();
    while (used < want && millis() - startedMs < withinMs) {
        const int c = stream->read();
        if (c >= 0) {
            out[used++] = static_cast<char>(c);
            continue;
        }
        if (stream->available() <= 0 && !stream->connected()) break;
    }
    return used;
}

bool Board::timeSynced() const {
    return timeSyncState_ == TimeSyncState::Synced;
}

void Board::beginTimeSync() {
    /* A stopped station cannot join, and asking it to would only log a
     * failure; waking brings it back and resets the state machine. And a
     * network just chosen is not to be called off for the saved one. */
    if (wifiResting() || joiningWifi()) return;
    if (!ntpEnabled() || !hasWifiCredentials()) return;
    if (timeSyncState_ == TimeSyncState::Connecting ||
        timeSyncState_ == TimeSyncState::Syncing) return;

    lastSyncAttemptMs_ = millis();

    if (WiFi.status() == WL_CONNECTED) {
        /* Already on the network: a join just made in the Wi-Fi screen.
         * This path used to skip the timezone, so a console joining for the
         * first time synced in UTC and stayed hours out until somebody
         * pressed Sync or restarted it. */
        lookUpTimezoneOnce();
        applyTimeConfig();
        if (!ntpUdpProbe(ntpServer().c_str())) ntpUdpProbe("time.google.com");
        timeSyncStartedMs_ = millis();
        timeSyncState_ = TimeSyncState::Syncing;
        if (SleepPower::joinNeedsAskingAgain()) joinAgain_.asked(timeSyncStartedMs_, SleepPower::joinsRefused());
        Serial.println("[time] already connected -> syncing");
        return;
    }

    const uint32_t now = millis();
    if (lastWifiBeginMs_ != 0 && now - lastWifiBeginMs_ < 30000UL) {
        timeSyncState_ = TimeSyncState::Connecting;
        timeSyncStartedMs_ = now;
        return;
    }

    /* ONE COPY OF THE PASSWORD, NOT TWO.
     *
     * esp_wifi keeps its own copy of whatever WiFi.begin() is handed, in its
     * own NVS namespace, in plain text -- so by default the network password
     * is written to flash twice, and the second copy is one this firmware
     * did not write. A board updated from a release that let it still has
     * one; Forget and Reset device take that away too (SecretStore.h).
     *
     * Nothing here needs it: the firmware always connects by reading the
     * credentials out of its own storage, never by asking the stack what it
     * remembers. So persistence is off, and there is exactly one copy of the
     * password on the device -- the one this code owns, clears and can
     * account for. It is still plain text; see Board::setWifiCredentials(). */
    joinSavedNetwork(now);
    timeSyncStartedMs_ = now;
    timeSyncState_ = TimeSyncState::Connecting;
}

namespace {
void waitOutRest() {
    const uint32_t from = millis();
    while (millis() - from < RadioRest::REST_MS) SleepPower::waitForRadio();
}
}  // namespace

/* THE WI-FI SCREEN'S SCAN STARTS FROM A STATION JUST STARTED. Stopped, a rest,
 * the driver down, a rest, and up again (RadioRest.h). Stopping it stops the
 * time client too, so it counts as not set up: left as it was, a console that
 * had looked for networks once never asked for the time again. Where an
 * operating system has the radio its own scan sees to it, and a station
 * stopped here would only be a link lost. */
void Board::freshStation() {
    WiFi.persistent(false);
    if (SleepPower::joinNeedsAskingAgain()) {
        joinAgain_.stop();
        sntpConfigured_ = false;
        if (SleepPower::stopStation()) waitOutRest();
    }
    WiFi.mode(WIFI_OFF);
    waitOutRest();
    /* The station restarts here, and a restart is where the core hands the
     * interface its name. */
    applyWifiHostname();
    WiFi.mode(WIFI_STA);
}

void Board::joinChosenNetwork() {
    timeSyncState_ = TimeSyncState::Idle;
    lastSyncAttemptMs_ = 0;
    if (wifiResting()) {
        if (!RadioDuty::stationOnDemand()) return;
        startStationAgain(WifiAway::Any);
    }
    const uint32_t now = millis();
    radioUpSinceMs_ = now;
    joinSavedNetwork(now);
    if (!ntpEnabled()) return;   // the time is off: joined, and nothing asked of it
    lastSyncAttemptMs_ = now;
    timeSyncStartedMs_ = now;
    timeSyncState_ = TimeSyncState::Connecting;
}

/* WHAT WI-FI TAKES AND NEVER GIVES BACK GOES FIRST IN MEMORY. Put away, the
 * driver returns about 34 KB, but some 16 KB of what it and the network code
 * set up once stay for good. Taken when the console is already running, those
 * pieces lie in the middle of the memory a game from a card gets and cut it in
 * two; so Wi-Fi is started and put away once, before Bluetooth and the sound
 * take theirs, and what stays lies at the edge. A quarter of a second of the
 * start, and nothing is joined or sent. */
void Board::takeWifiRoomEarly() {
    if (!SleepPower::joinNeedsAskingAgain() || !ntpEnabled() || !hasWifiCredentials()) return;
    WiFi.persistent(false);
    applyWifiHostname();
    const uint32_t before = ESP.getFreeHeap();
    WiFi.mode(WIFI_STA);
    Watchdog::heldOutsideScreens(wifiHeld_.started(before, ESP.getFreeHeap()));
    restWifi(WifiAway::Any);
    putWifiAwayNow();
    wifiAway_.over(WifiAway::Any);
}

void Board::joinSavedNetwork(uint32_t now) {
    WiFi.persistent(false);
    applyWifiHostname();
    /* What the driver takes here it gives back when it is put away; neither
     * is a screen's doing (Watchdog::noteScreenLeft()). */
    const uint32_t before = ESP.getFreeHeap();
    {
        /* A gap kept open below the driver while it takes its place. What the
         * join and all that follows leave behind for good is small, and a
         * small piece goes into the smallest gap that holds it: this one,
         * not the free memory above the driver, where a few hundred bytes
         * would keep the two halves apart once the driver has gone. */
        String gap;
        if (WiFi.getMode() == WIFI_OFF) gap.reserve(6 * 1024);
        WiFi.mode(WIFI_STA);
    }
    Watchdog::heldOutsideScreens(wifiHeld_.started(before, ESP.getFreeHeap()));
    wifiRest_.started();
    const String ssid = wifiSsid();
    const String pass = wifiPassword();
    Serial.println("[time] connecting to the saved network");
    /* The activity list keeps the name: it is drawn on the panel for whoever
     * is holding the device, and is never transmitted or written to serial. */
    logNetworkActivity("WiFi begin %s", ssid.c_str());
    applyWifiHostname();
    /* Counted from before the asking: a refusal may be there already. */
    if (SleepPower::joinNeedsAskingAgain()) joinAgain_.asked(now, SleepPower::joinsRefused());
    WiFi.begin(ssid.c_str(), pass.c_str());
    lastWifiBeginMs_ = now;
}

/* Program lwIP's SNTP client, at most once per real configuration change.
 *
 * Two things here are load-bearing, and getting either wrong is invisible for
 * hours and then fatal.
 *
 * First, the server name must outlive this call. lwIP's sntp_setservername()
 * keeps the pointer rather than copying the string, and the daemon re-reads it
 * every time it resolves the host -- on its own poll cadence, long after we
 * have returned. It used to be handed ntpServer().c_str(), the buffer of a
 * String temporary destroyed at the end of that same statement, so the daemon
 * was left pointing into freed heap. That survives for as long as the block
 * happens to go untouched, which is exactly why the device ran fine for
 * minutes and died after hours, once Wi-Fi buffers had reused the memory. The
 * name now lives in ntpServerName_, a member of the singleton board.
 *
 * Second, this is idempotent. It used to be re-issued on every automatic
 * resync, and each call stops and restarts the daemon. That is not what keeps
 * the clock honest -- once started, SNTP re-polls by itself -- it was pure
 * churn whenever the device stayed idle. */
void Board::applyTimeConfig() {
    /* Copied straight out of the temporary rather than held in a named local:
     * the point of this whole function is that nothing lwIP keeps may live in
     * a String. */
    char wanted[NTP_NAME_CAP];
    snprintf(wanted, sizeof(wanted), "%s", ntpServer().c_str());

    const uint8_t z = prefs_.getUChar("tzZone", 0xFF);

    char tzSpec[TZ_SPEC_CAP];
    if (z != 0xFF && z < tzZoneCount()) {
        snprintf(tzSpec, sizeof(tzSpec), "%s", tzZonePosix(z));
    } else {
        /* The fixed-offset case, written as a POSIX zone so that one code path
         * programs the daemon and one comparison decides whether it changed.
         * POSIX TZ counts hours *west* of Greenwich, the opposite sign to the
         * offset we store. */
        const long west = -(static_cast<long>(tzOffsetMinutes()) * 60L);
        const long absMin = (west < 0 ? -west : west) / 60L;
        snprintf(tzSpec, sizeof(tzSpec), "GMT%c%ld:%02ld",
                 west < 0 ? '-' : '+', absMin / 60L, absMin % 60L);
    }

    /* With the time off, or no network set up, the zone still applies to the
     * clock the console has, and lwIP's client is not started for it. */
    if (!mayAskInternet()) {
        setenv("TZ", tzSpec, 1);
        tzset();
        return;
    }

    if (sntpConfigured_ && strcmp(tzSpec, appliedTz_) == 0 &&
        strcmp(wanted, ntpServerName_) == 0) {
        return;
    }

    snprintf(ntpServerName_, sizeof(ntpServerName_), "%s", wanted);
    snprintf(appliedTz_, sizeof(appliedTz_), "%s", tzSpec);
    sntpConfigured_ = true;

    /* ntpServerName_ and appliedTz_ are board members and the two fallbacks
     * are string literals, so every pointer handed over here outlives the
     * daemon that keeps it. Do not inline a String temporary back in. */
    watchSntp();
    configTzTime(appliedTz_, ntpServerName_, "time.google.com", "time.cloudflare.com");
    Serial.printf("[time] configTzTime %s server=%s\n", appliedTz_, ntpServerName_);
    logNetworkActivity("SNTP cfg %s + fallbacks", ntpServerName_);
}

bool Board::ntpUdpProbe(const char* host) {
    if (!mayAskInternet()) return false;
    if (WiFi.status() != WL_CONNECTED) return false;
    const Watchdog::Pause wdtPause;
    /* For the Traffic tab: which compiled-in server, and how it went. */
    const Traffic::Host server = ntpHostFor(host, ntpServerName_[0] ? ntpServerName_ : nullptr);
    const auto note = [this, server](Traffic::Result result, uint16_t bytes) {
        recordTraffic(Traffic::make(Traffic::Flow::Ntp, server, result, 0, bytes));
    };

    IPAddress ip;
    if (!WiFi.hostByName(host, ip)) {
        Serial.printf("[time] DNS FAILED for %s\n", host);
        logNetworkActivity("DNS fail %s", host);
        note(Traffic::Result::NoName, 0);
        return false;
    }
    Serial.printf("[time] %s -> %s\n", host, ip.toString().c_str());
    logNetworkActivity("DNS %s -> %s", host, ip.toString().c_str());

    WiFiUDP udp;
    if (!udp.begin(2390)) {
        Serial.println("[time] udp begin failed");
        logNetworkActivity("NTP UDP open fail");
        note(Traffic::Result::NotSent, 0);
        return false;
    }

    uint8_t pkt[48] = {0};
    pkt[0] = 0b11100011;
    udp.beginPacket(ip, 123);
    udp.write(pkt, 48);
    udp.endPacket();

    const uint32_t t0 = millis();
    while (millis() - t0 < 4000) {
        const int got = udp.parsePacket();
        if (got > 0) {
            /* ONLY THE SERVER THAT WAS ASKED MAY SET THE CLOCK.
             *
             * The socket is open on a fixed port for four seconds, and this
             * used to take the first 48 bytes anybody sent it as the time.
             * A datagram from any other address or port, or too short to be
             * a reply, is not the answer. It is thrown away -- parsePacket()
             * takes nothing new while the last one sits unread, so one stray
             * datagram left there used to cost the whole wait -- and the
             * wait goes on for the one that is. */
            if (got < 48 || !(udp.remoteIP() == ip) || udp.remotePort() != 123) {
                udp.flush();
                continue;
            }
            udp.read(pkt, 48);
            udp.stop();
            /* And it has to be a server's answer carrying a time. Mode 4 is
             * a server replying to a client; stratum 0 is a refusal (a
             * "kiss of death"), and 16 and up a server with no time of its
             * own. Either used to set the clock like any other reply. */
            const uint8_t mode = pkt[0] & 0x07;
            const uint8_t stratum = pkt[1];
            if (mode != 4 || stratum == 0 || stratum > 15) {
                Serial.printf("[time] UDP reply from %s is not a time (mode %u, stratum %u)\n",
                              host, (unsigned)mode, (unsigned)stratum);
                logNetworkActivity("NTP UDP refused %s", host);
                note(Traffic::Result::BadReply, 48);
                return false;
            }
            const uint32_t ntpSecs = (static_cast<uint32_t>(pkt[40]) << 24) |
                                     (static_cast<uint32_t>(pkt[41]) << 16) |
                                     (static_cast<uint32_t>(pkt[42]) << 8) |
                                      static_cast<uint32_t>(pkt[43]);
            if (ntpSecs == 0) {
                Serial.println("[time] UDP reply had a zero timestamp");
                note(Traffic::Result::BadReply, 48);
                return false;
            }
            const uint32_t unixSecs = ntpSecs - 2208988800UL;
            struct timeval tv;
            tv.tv_sec = static_cast<time_t>(unixSecs);
            tv.tv_usec = 0;
            settimeofday(&tv, nullptr);
            Serial.printf("[time] UDP NTP OK, clock set from %s (unix %u)\n",
                          host, (unsigned)unixSecs);
            noteTimeSyncSuccess();
            logNetworkActivity("NTP UDP ok %s", host);
            note(Traffic::Result::Ok, 48);
            return true;
        }
        delay(20);
    }
    udp.stop();
    Serial.printf("[time] no UDP reply from %s - port 123 blocked?\n", host);
    logNetworkActivity("NTP UDP no reply %s", host);
    note(Traffic::Result::NoReply, 0);
    return false;
}

void Board::syncTimeNow() {
    timeSyncState_ = TimeSyncState::Idle;
    lastSyncAttemptMs_ = 0;
    lastResyncMs_ = 0;
    Serial.println("[time] manual sync requested");

    if (!hasWifiCredentials()) {
        Serial.println("[time] manual sync: no saved network");
        return;
    }
    if (!ntpEnabled()) {
        Serial.println("[time] manual sync: the time is turned off");
        return;
    }
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[time] manual sync: not connected, associating");
        beginTimeSync();
        return;
    }

    detectTimezone();   // not once one has been picked
    applyTimeConfig();
    if (!ntpUdpProbe(ntpServer().c_str())) {
        ntpUdpProbe("time.google.com");
    }
    timeSyncStartedMs_ = millis();
    timeSyncState_ = TimeSyncState::Syncing;
}

void Board::tickTimeSync() {
    /* What lwIP's SNTP client heard since the last frame, before anything
     * below can return: it answers while the station rests too. */
    drainSntpAnswers();
    /* Asleep with the station stopped: nothing here may start it again. The
     * Synced branch in particular would see the link gone at its next resync
     * and go back to Idle, and Idle joins -- the radio would be back on
     * within the hour, all night. */
    const uint32_t now = millis();
    tickWifiAway(now);
    if (wifiResting()) return;
    if (joiningWifi()) {
        tickPendingJoin(now);
        return;
    }
    /* Put away a moment ago and wanted again: a rest first (RadioRest.h). */
    if (!wifiRest_.mayStart(now)) return;
    tickJoinAgain(now);

    switch (timeSyncState_) {
        case TimeSyncState::Idle:
            if (ntpEnabled() && hasWifiCredentials() &&
                (lastSyncAttemptMs_ == 0 || now - lastSyncAttemptMs_ >= TIME_RETRY_MS)) {
                beginTimeSync();
            }
            break;

        case TimeSyncState::Connecting:
            if (WiFi.status() == WL_CONNECTED) {
                Serial.printf("[time] wifi up, ip=%s rssi=%d\n",
                              WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
                lookUpTimezoneOnce();
                applyTimeConfig();
                if (!ntpUdpProbe(ntpServer().c_str())) {
                    ntpUdpProbe("time.google.com");
                }
                timeSyncStartedMs_ = now;
                timeSyncState_ = TimeSyncState::Syncing;
            } else if (now - timeSyncStartedMs_ > TIME_CONNECT_TIMEOUT_MS) {
                Serial.printf("[time] connect timeout, status=%d\n", (int)WiFi.status());
                timeSyncState_ = TimeSyncState::Idle;
            }
            break;

        case TimeSyncState::Syncing:
            if (clockLooksValid() && !Clock::checked()) {
                /* A date kept through the restart, and no server has answered
                 * this start: nothing was synced, so nothing says it was. The
                 * clock is good enough to go on with, and asking again every
                 * few minutes would hold the loop each time on a network
                 * that lets no time through; the next resync asks. */
                Serial.println("[time] no answer; going on with the time kept from before");
                logNetworkActivity("NTP no answer, kept time");
                trafficClockSet();
                timeSyncState_ = TimeSyncState::Synced;
                lastResyncMs_ = now;
            } else if (clockLooksValid()) {
                struct tm t;
                getLocalTime(&t, 0);
                Serial.printf("[time] SYNCED %04d-%02d-%02d %02d:%02d:%02d (%s)\n",
                              t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                              t.tm_hour, t.tm_min, t.tm_sec,
                              tzZoneChosen() ? tzZoneName(tzZoneIndex()) : "auto");
                logNetworkActivity("SNTP sync ok");
                timeSyncState_ = TimeSyncState::Synced;
                lastResyncMs_ = now;
            } else if (now - timeSyncStartedMs_ > TIME_SYNC_TIMEOUT_MS) {
                Serial.println("[time] sntp timeout, trying direct UDP");
                if (ntpUdpProbe("time.google.com") || ntpUdpProbe("time.cloudflare.com")) {
                    timeSyncState_ = TimeSyncState::Synced;
                    lastResyncMs_ = now;
                } else {
                    timeSyncState_ = TimeSyncState::Idle;
                }
            }
            break;

        case TimeSyncState::Synced:
            if (!ntpEnabled() || !hasWifiCredentials()) {
                break;
            }
            if (now - lastResyncMs_ >= ntpResyncIntervalMs()) {
                lastResyncMs_ = now;
                if (WiFi.status() == WL_CONNECTED && Clock::checked()) {
                    applyTimeConfig();
                } else {
                    timeSyncState_ = TimeSyncState::Idle;
                    lastSyncAttemptMs_ = 0;
                }
            }
            break;
    }
}

/* WI-FI PUT AWAY, AND BACK.
 *
 * The panel has been asleep for a while, a game from a card is opening, or the
 * station is on demand and its work is done. Away means the driver and its
 * memory too, about 34 KB on a board; stopping alone gave back 3. It was
 * stopping alone for a long time, because the driver taken down beside a live
 * Bluetooth controller had panicked the console. That was the missing rest
 * between the two steps and not Bluetooth (RadioRest.h): with it, 200 of 200
 * rounds beside the beacon and Nearby.
 *
 * lwIP's time client is stopped with it, since it asks on a schedule of its
 * own, and is started again with the next sync.
 *
 * On the way back a clock that is Synced stays so: the station joins and
 * nothing is asked of the internet for it. Anything else goes back to Idle
 * with no attempt on record, so it joins at once. */
void Board::restWifi(WifiAway::Why why) {
    if (wifiAway_.away()) {
        wifiAway_.want(why);
        return;
    }
    {
        const Watchdog::Pause wdtPause;
        const uint32_t before = ESP.getFreeHeap();
        const bool stopped = SleepPower::stopStation();
        Watchdog::heldOutsideScreens(wifiHeld_.stopped(before, ESP.getFreeHeap()));
        /* Whether the station stopped or not: the time client did, first. */
        sntpConfigured_ = sntpConfigured_ && sntp_enabled();
        if (!stopped) return;
    }
    rejoinDue_ = false;
    wifiAway_.want(why);
    wifiRest_.quiet(millis());
    joinAgain_.stop();
    dropPendingJoin();   // it ended with the station
    Serial.println("[wifi] station stopped");
    logNetworkActivity("WiFi stopped");
}

/* The second step. Woken before it came, there is nothing to put away. */
void Board::tickWifiAway(uint32_t now) {
    if (!wifiAway_.away() || !wifiRest_.mayGiveBack(now)) return;
    const Watchdog::Pause wdtPause;
    const bool was = SleepPower::stationDriverHeld();
    const uint32_t before = ESP.getFreeHeap();
    SleepPower::giveBackStation();
    const uint32_t after = ESP.getFreeHeap();
    Watchdog::heldOutsideScreens(wifiHeld_.gone(before, after, was, SleepPower::stationDriverHeld()));
    wifiRest_.givenBack(millis());
    Serial.printf("[wifi] put away, heap %lu -> %lu\n", static_cast<unsigned long>(before),
                  static_cast<unsigned long>(after));
}

void Board::putWifiAwayNow() {
    const Watchdog::Pause wdtPause;
    while (wifiAway_.away() && wifiRest_.stage() == RadioRest::Stage::Quiet) {
        SleepPower::waitForRadio();
        tickWifiAway(millis());
    }
}

bool Board::startStationAgain(WifiAway::Why why) {
    if (!wifiAway_.over(why)) return false;
    lastWifiBeginMs_ = 0;
    {
        /* A station that was stopped goes back on the air, whichever step it
         * had got to: an operating system keeps its driver after both. Where
         * the driver is gone this does nothing, and the join starts it. */
        const Watchdog::Pause wdtPause;
        applyWifiHostname();
        const uint32_t before = ESP.getFreeHeap();
        const bool started = SleepPower::startStation();
        Watchdog::heldOutsideScreens(wifiHeld_.started(before, ESP.getFreeHeap()));
        if (wifiRest_.stage() == RadioRest::Stage::Quiet) wifiRest_.started();
        if (!started) Serial.println("[wifi] station did not start");
    }
    logNetworkActivity("WiFi started");
    return true;
}

void Board::wakeWifi(WifiAway::Why why) {
    if (!startStationAgain(why)) return;
    if (timeSyncState_ != TimeSyncState::Synced) {
        timeSyncState_ = TimeSyncState::Idle;
        lastSyncAttemptMs_ = 0;
    }
    if (!hasWifiCredentials() || !wifiRest_.mayStart(millis())) {
        rejoinDue_ = hasWifiCredentials();
        return;
    }
    const Watchdog::Pause wdtPause;
    if (timeSyncState_ == TimeSyncState::Synced) {
        joinSavedNetwork(millis());
    } else {
        beginTimeSync();
    }
}

/* A join the router refused is asked for again (JoinAgain.h). While a screen
 * holds the station for its own scan or join, that screen is asking. */
void Board::tickJoinAgain(uint32_t now) {
    if (rejoinDue_) {
        rejoinDue_ = false;
        if (timeSyncState_ == TimeSyncState::Synced) joinSavedNetwork(now);
        return;
    }
    if (wifiHolds_ > 0 || !joinAgain_.watching()) return;
    if (!hasWifiCredentials()) {
        joinAgain_.stop();
        return;
    }
    switch (joinAgain_.tick(now, WiFi.status() == WL_CONNECTED, SleepPower::joinsRefused())) {
        case JoinAgain::Do::Ask:
            Serial.printf("[wifi] not joined (status %d): asking again\n", static_cast<int>(WiFi.status()));
            WiFi.disconnect();
            joinSavedNetwork(now);
            break;
        case JoinAgain::Do::Joined:
            /* Later than the time sync waited for it: it need not wait out
             * the rest of its five minutes. */
            Serial.println("[wifi] joined");
            if (timeSyncState_ == TimeSyncState::Idle) lastSyncAttemptMs_ = 0;
            break;
        case JoinAgain::Do::Nothing:
            break;
    }
}
