// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* WHAT THE CONSOLE ASKS THE INTERNET, AND WHAT STOPS IT ASKING.
 *
 * PRIVACY.md: with no Wi-Fi set up Braino makes no internet request; picking
 * a time zone, or turning the time off, stops the time-zone lookup; turning
 * the time off stops the time and the update check too.
 *
 * This is the firmware's own code -- BoardNetwork.cpp, BoardUpdate.cpp and
 * BoardTraffic.cpp, the only files that make a request -- over a network
 * that is always up and answers everything, with every request counted where
 * it would leave: the HTTP client, the UDP socket, a name looked up, and
 * lwIP's own time client. So a refusal seen here is the firmware's and never
 * a missing network's. The first console, with everything on, proves the
 * counters count.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -I test/host/net -I host -I host/shim -I include -I src -I src/hal -DGUME_BOARD_HEADER='"boards/host.h"' -DBOARD_NAME='"host"' test/host/internet_requests_test.cpp src/hal/BoardNetwork.cpp src/hal/BoardUpdate.cpp src/hal/BoardTraffic.cpp src/hal/TrafficLog.cpp -o internet_requests_test && ./internet_requests_test
 */

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#include "Board.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_sntp.h>

#include "SleepPower.h"
#include "Watchdog.h"
#include "ui/Lang.h"

/* ---- the network, always up, and what was asked of it ------------------ */

namespace {

struct Asked {
    int zone = 0;       // ip-api.com
    int update = 0;     // the manifest
    int time = 0;       // an NTP query on a socket of the firmware's
    int names = 0;      // a server's name looked up
    int clients = 0;    // lwIP's time client started
    int other = 0;      // anything else at all
    int all() const { return zone + update + time + names + clients + other; }
} asked;

bool sntpRunning = false;
uint32_t nowMs = 1000;
std::map<std::string, std::vector<uint8_t>> store;   // one console's settings

int failures = 0;

void check(bool ok, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s (zone %d, update %d, time %d, names %d, clients %d, other %d%s)\n", what,
                asked.zone, asked.update, asked.time, asked.names, asked.clients, asked.other,
                sntpRunning ? ", client running" : "");
}

template <typename T>
size_t put(const char* key, T value) {
    const auto* at = reinterpret_cast<const uint8_t*>(&value);
    store[key].assign(at, at + sizeof(value));
    return sizeof(value);
}

template <typename T>
T get(const char* key, T fallback) {
    const auto found = store.find(key);
    if (found == store.end() || found->second.size() != sizeof(T)) return fallback;
    T value;
    std::memcpy(&value, found->second.data(), sizeof(T));
    return value;
}

}  // namespace

WiFiClass WiFi;
HardwareSerial Serial;
EspClass ESP;
SPIClass SPI;
SDFS SD;

wl_status_t WiFiClass::begin(const char*, const char*) { return WL_CONNECTED; }
wl_status_t WiFiClass::status() { return WL_CONNECTED; }
int32_t WiFiClass::RSSI() { return -40; }
IPAddress WiFiClass::localIP() { return IPAddress(); }
int WiFiClass::hostByName(const char*, IPAddress&) {
    ++asked.names;
    return 1;
}

bool HTTPClient::begin(const char* url) {
    url_ = url;
    return true;
}
bool HTTPClient::begin(WiFiClient& client, const char* url) {
    client_ = &client;
    return begin(url);
}
void HTTPClient::end() {}
int HTTPClient::GET() {
    if (url_.find("ip-api.com") != std::string::npos) {
        ++asked.zone;
        body_ = "-18000\n";
        getStreamPtr()->hostLoad(body_);
        return 200;
    }
    ++(url_.find("latest.txt") != std::string::npos ? asked.update : asked.other);
    return 404;   // no answer, so the firmware asks again half an hour later
}

uint8_t WiFiUDP::begin(uint16_t) { return 1; }
void WiFiUDP::stop() {}
int WiFiUDP::beginPacket(IPAddress, uint16_t port) {
    destPort_ = port;
    return 1;
}
size_t WiFiUDP::write(const uint8_t*, size_t len) { return len; }
int WiFiUDP::endPacket() {
    ++(destPort_ == 123 ? asked.time : asked.other);
    return 1;
}
int WiFiUDP::parsePacket() { return 0; }
int WiFiUDP::read(uint8_t*, size_t) { return 0; }

void configTzTime(const char*, const char*, const char*, const char*) {
    ++asked.clients;
    sntpRunning = true;
}
void sntp_stop() { sntpRunning = false; }
bool sntp_enabled() { return sntpRunning; }

/* ---- the rest of the board, as little of it as links -------------------- */

Board::Board() {}

uint32_t millis() { return ++nowMs; }
void delay(uint32_t ms) { nowMs += ms; }
bool getLocalTime(struct tm* info, uint32_t) {
    const time_t now = std::time(nullptr);
    *info = *std::localtime(&now);
    return true;
}

size_t Print::write(const uint8_t*, size_t len) { return len; }
size_t Print::print(const char*) { return 0; }
size_t Print::println() { return 0; }
size_t Print::printf(const char*, ...) { return 0; }
size_t HardwareSerial::write(uint8_t) { return 1; }
size_t HardwareSerial::write(const uint8_t*, size_t len) { return len; }
void HardwareSerial::flush() {}
int HardwareSerial::available() { return 0; }
int HardwareSerial::read() { return -1; }
int HardwareSerial::peek() { return -1; }

bool Preferences::remove(const char* key) { return store.erase(key) > 0; }
bool Preferences::isKey(const char* key) { return store.count(key) > 0; }
size_t Preferences::putUChar(const char* key, uint8_t v) { return put(key, v); }
size_t Preferences::putShort(const char* key, int16_t v) { return put(key, v); }
size_t Preferences::putULong(const char* key, uint32_t v) { return put(key, v); }
size_t Preferences::putBool(const char* key, bool v) { return put(key, v); }
size_t Preferences::putString(const char* key, const char* v) {
    store[key].assign(v, v + std::strlen(v));
    return std::strlen(v);
}
size_t Preferences::putBytes(const char* key, const void* v, size_t len) {
    const auto* at = static_cast<const uint8_t*>(v);
    store[key].assign(at, at + len);
    return len;
}
uint8_t Preferences::getUChar(const char* key, uint8_t f) { return get(key, f); }
int16_t Preferences::getShort(const char* key, int16_t f) { return get(key, f); }
uint32_t Preferences::getULong(const char* key, uint32_t f) { return get(key, f); }
bool Preferences::getBool(const char* key, bool f) { return get(key, f); }
String Preferences::getString(const char* key, const String& f) {
    const auto found = store.find(key);
    if (found == store.end()) return f;
    return String(std::string(found->second.begin(), found->second.end()));
}
size_t Preferences::getString(const char* key, char* out, size_t max) {
    const String text = getString(key);
    std::snprintf(out, max, "%s", text.c_str());
    return text.length();
}
size_t Preferences::getBytesLength(const char* key) {
    const auto found = store.find(key);
    return found == store.end() ? 0 : found->second.size();
}
size_t Preferences::getBytes(const char* key, void* out, size_t max) {
    const size_t len = std::min(getBytesLength(key), max);
    if (len) std::memcpy(out, store[key].data(), len);
    return len;
}

void Watchdog::pause() {}
void Watchdog::resume() {}
bool SleepPower::stopStation() { return true; }
bool SleepPower::startStation() { return true; }

/* ---- the test ------------------------------------------------------------ */

namespace {

enum Zone { Automatic, Picked };

/* A console switched on with these settings, nothing asked yet. */
void console(bool network, bool timeOn, Zone zone) {
    store.clear();
    asked = Asked();
    sntpRunning = false;
    if (network) {
        store["wifiSsid"] = {'a'};
        store["wifiPass"] = {'b'};
    }
    put<bool>("ntpOn", timeOn);
    if (zone == Picked) put<uint8_t>("tzZone", 1);
}

/* Two days of the main loop's calls, a minute a turn. */
void run(Board& board) {
    for (int minute = 0; minute < 2 * 24 * 60; ++minute) {
        nowMs += 60000;
        board.tickTimeSync();
        board.tickUpdateCheck(false, false);
    }
}

/* Everything a person can press or a cable can say that might make the
 * console ask, with the panel put to sleep and woken as well. */
void pressEverything(Board& board) {
    board.syncTimeNow();
    run(board);
    board.beginTimeSync();
    board.detectTimezone();
    board.lookUpTimezoneOnce();
    board.setTzOffsetMinutes(60);
    board.restWifiForSleep();
    nowMs += 3600000;
    board.wakeWifiFromSleep();
    run(board);
}

/* And the zone changed, which only some of these consoles may have done. */
void changeZone(Board& board) {
    board.setTzZoneIndex(3);
    run(board);
    board.setTzAutomatic();
    pressEverything(board);
}

}  // namespace

int main() {
    /* Everything on: each kind of request is made, so each counter works,
     * and the zone is asked once however long the console runs. */
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        check(asked.zone == 1, "everything on: the zone is asked once a start");
        check(asked.update > 0, "everything on: the update check is made");
        check(asked.clients > 0 && sntpRunning, "everything on: the time client runs");
        board.syncTimeNow();
        check(asked.zone == 2, "everything on: Sync asks the zone again");
        check(asked.time > 0 && asked.names > 0, "everything on: Sync asks the time");
        check(asked.other == 0, "nothing but the four known requests");
        check(board.trafficLog().count() > 0, "everything on: the Traffic record has them");
    }

    /* No Wi-Fi set up: nothing at all, whatever is pressed. */
    {
        console(false, true, Automatic);
        Board board;
        run(board);
        pressEverything(board);
        changeZone(board);
        check(asked.all() == 0 && !sntpRunning, "no Wi-Fi set up: no request at all");
        check(board.trafficLog().count() == 0, "no Wi-Fi set up: the Traffic record is empty");
    }

    /* A zone picked by hand: the lookup is never made; the time still is. */
    {
        console(true, true, Picked);
        Board board;
        run(board);
        pressEverything(board);
        check(asked.zone == 0, "a zone picked: no time-zone lookup");
        check(asked.clients > 0 && asked.time > 0, "a zone picked: the time is still asked");
    }
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        board.setTzZoneIndex(3);
        const int before = asked.zone;
        pressEverything(board);
        check(asked.zone == before, "a zone picked while running: the lookup stops");
        board.setTzAutomatic();
        check(asked.zone == before + 1, "automatic again: the zone is asked again");
    }

    /* The time off from the start, and turned off while running. */
    {
        console(true, false, Automatic);
        Board board;
        run(board);
        pressEverything(board);
        changeZone(board);
        check(asked.all() == 0 && !sntpRunning, "the time off: no request at all");
    }
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        check(sntpRunning && board.timeSynced(), "running, and synced");
        board.setNtpEnabled(false);
        check(!sntpRunning, "the time turned off: the time client is stopped");
        asked = Asked();
        run(board);
        pressEverything(board);
        changeZone(board);
        check(asked.all() == 0 && !sntpRunning, "the time turned off while running: no request");
        board.setNtpEnabled(true);
        run(board);
        check(asked.clients > 0 && asked.update > 0, "the time on again: asked again");
    }

    /* The network forgotten while running: the link may stay up. */
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        board.clearWifiCredentials();
        check(!sntpRunning, "the network forgotten: the time client is stopped");
        asked = Asked();
        run(board);
        pressEverything(board);
        changeZone(board);
        check(asked.all() == 0 && !sntpRunning, "the network forgotten: no request");
    }

    std::printf("internet_requests_test: %d failures\n", failures);
    return failures ? 1 : 0;
}
