// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* WHAT THE CONSOLE ASKS THE INTERNET, WHAT STOPS IT ASKING, AND WHAT IS LEFT
 * OF A NETWORK IT HAS FORGOTTEN.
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
 * Forget and Reset device then take the console off its network, with every
 * copy of the name and the password -- an ESP32's Wi-Fi stack may have one of
 * its own, so hal/SecretStoreEsp32.cpp is here over a flash of names. And a
 * join the Wi-Fi screen was left in the middle of is seen through and saved,
 * or given up on: the radio holds it back, and each case says what becomes of
 * it.
 *
 * And each step in which Wi-Fi takes memory or gives it back is said to the
 * watchdog, which would name the screen that was up for it otherwise
 * (WifiHeld.h).
 *
 * And the check mark beside the clock: a console that has a time from before
 * it was started has no mark until a time server has answered (issue
 * 352).
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Wno-format-truncation -ffunction-sections -Wl,--gc-sections -I test/host/net -I host -I host/shim -I include -I src -I src/hal -DGUME_BOARD_HEADER='"boards/host.h"' -DBOARD_NAME='"host"' -DBRAINO_TEST_HEAP test/host/internet_requests_test.cpp src/hal/BoardNetwork.cpp src/hal/BoardUpdate.cpp src/hal/BoardTraffic.cpp src/hal/TrafficLog.cpp src/hal/Clock.cpp src/hal/BoardStorage.cpp src/hal/SecretStoreEsp32.cpp -o internet_requests_test && ./internet_requests_test
 */

#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Board.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_sntp.h>
#include <nvs.h>
#include <nvs_flash.h>

#include "Clock.h"
#include "DataFiles.h"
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

/* The network the console is on, "" for none. A join is made at once unless
 * it is held back. A computer's Wi-Fi is the system's: told to leave, it
 * stays. */
struct Radio {
    std::string on = "a";
    bool held = false;
    bool computer = false;
    wl_status_t without = WL_DISCONNECTED;   // what it says while on none
    std::string asked;                       // the network last asked for
    int joins = 0;
    int left = 0;    // told to leave for good
    int down = 0;    // the driver taken down with it
    int holds = 0;   // Board::holdWifi()
    bool board = false;      // an ESP32's: nobody but the firmware asks again
    int refuse = 0;          // so many joins to come are refused
    uint32_t refusals = 0;   // SleepPower::joinsRefused()
    int stops = 0;           // the station taken off the network
    bool stopFails = false;  // and the driver says no
    int gone = 0;            // and the driver given back
    bool driver = true;
    bool up = true;            // the interface, where an operating system has it
} radio;

/* An ESP32's memory, as Wi-Fi moves it: 16,000 bytes of the first start never
 * come back. And what the watchdog was told is held outside the screens. */
struct Heap {
    static constexpr uint32_t ALL = 150000;
    uint32_t free = ALL;
    int32_t told = 0;
    bool driver = false;
    bool started = false;      // once, ever
    bool onAir = false;
    bool stays = false;        // the driver will not go
    uint32_t screens() const { return free + told; }   // Watchdog::screenHeap()
} heap;

bool sntpRunning = false;
bool timeAnswers = false;                            // a time server is there to answer
uint32_t nowMs = 1000;
std::map<std::string, std::vector<uint8_t>> store;   // one console's settings
std::set<std::string> flash;                         // the namespaces of an ESP32's
std::string openedInFlash;
bool flashOpen = true;
bool files = false;                                  // practice records
struct Restarted {};
bool storeTakes = true;                              // or its storage takes no change

int failures = 0;

void check(bool ok, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s (zone %d, update %d, time %d, names %d, clients %d, other %d%s)\n", what,
                asked.zone, asked.update, asked.time, asked.names, asked.clients, asked.other,
                sntpRunning ? ", client running" : "");
}

size_t put(const char* key, const void* value, size_t len) {
    if (!storeTakes) return 0;
    const auto* at = static_cast<const uint8_t*>(value);
    store[key].assign(at, at + len);
    return len;
}

template <typename T>
size_t put(const char* key, T value) {
    return put(key, &value, sizeof(value));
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

sntp_sync_time_cb_t sntpAnswered = nullptr;

WiFiClass WiFi;
HardwareSerial Serial;
EspClass ESP;
SPIClass SPI;
SDFS SD;

uint32_t EspClass::getFreeHeap() { return heap.free; }
bool WiFiClass::mode(wifi_mode_t m) {
    mode_ = m;
    if (m == WIFI_OFF) {
        if (!heap.driver || heap.stays) return !heap.stays;
        heap.free += heap.onAir ? 35000 : 31000;
        heap.driver = heap.onAir = false;
    } else if (!heap.driver) {
        heap.free -= heap.started ? 35000 : 51000;
        heap.driver = heap.started = heap.onAir = true;
    }
    return true;
}

wl_status_t WiFiClass::begin(const char* ssid, const char*) {
    ++radio.joins;
    radio.asked = ssid;
    radio.driver = true;
    if (radio.refuse > 0) {
        --radio.refuse;
        ++radio.refusals;
        radio.without = WL_CONNECT_FAILED;   // and so it stays until it is joined
        return status();
    }
    if (!radio.held) radio.on = ssid;
    return status();
}
wl_status_t WiFiClass::status() { return radio.on.empty() ? radio.without : WL_CONNECTED; }
bool WiFiClass::disconnect(bool wifioff, bool eraseap) {
    if (wifioff) ++radio.down;
    if (eraseap) ++radio.left;
    if (!radio.computer) radio.on.clear();
    return true;
}
String WiFiClass::SSID() { return String(radio.on); }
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
int WiFiUDP::parsePacket() {
    remotePort_ = 123;
    return timeAnswers ? 48 : 0;
}
int WiFiUDP::read(uint8_t* out, size_t len) {
    if (!timeAnswers || len < 48) return 0;
    const uint32_t ntp = static_cast<uint32_t>(std::time(nullptr)) + 2208988800UL;
    std::memset(out, 0, len);
    out[0] = 0x24;   // a server's answer, version 4
    out[1] = 2;
    for (int i = 0; i < 4; ++i) out[40 + i] = static_cast<uint8_t>(ntp >> (24 - 8 * i));
    return 48;
}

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

bool Preferences::remove(const char* key) { return storeTakes && store.erase(key) > 0; }
bool Preferences::isKey(const char* key) { return store.count(key) > 0; }
size_t Preferences::putUChar(const char* key, uint8_t v) { return put(key, v); }
size_t Preferences::putShort(const char* key, int16_t v) { return put(key, v); }
size_t Preferences::putULong(const char* key, uint32_t v) { return put(key, v); }
size_t Preferences::putBool(const char* key, bool v) { return put(key, v); }
size_t Preferences::putString(const char* key, const char* v) { return put(key, v, std::strlen(v)); }
size_t Preferences::putBytes(const char* key, const void* v, size_t len) { return put(key, v, len); }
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

bool Preferences::clear() {
    store.clear();
    return true;
}
void Preferences::end() {}

esp_err_t nvs_open(const char* name, nvs_open_mode_t, nvs_handle_t* out) {
    openedInFlash = name;
    *out = 1;
    return ESP_OK;
}
esp_err_t nvs_erase_all(nvs_handle_t) {
    flash.erase(openedInFlash);
    return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
void nvs_close(nvs_handle_t) {}
esp_err_t nvs_flash_erase() {
    flash.clear();
    flashOpen = false;
    return ESP_OK;
}
esp_err_t nvs_flash_init() {
    flashOpen = true;
    return ESP_OK;
}
void DataFiles::removeAll() { files = false; }
void EspClass::restart() { throw Restarted(); }

void Board::holdWifi(bool on) { radio.holds += on ? 1 : -1; }

void Watchdog::pause() {}
void Watchdog::resume() {}
void Watchdog::keepRecordThrough(void (*erase)()) {
    const bool record = flash.count("cydwdt") > 0;
    erase();
    if (record && flashOpen) flash.insert("cydwdt");
}
void Watchdog::heldOutsideScreens(int32_t bytes) { heap.told += bytes; }
bool SleepPower::stopStation() {
    ++radio.stops;
    radio.up = false;
    if (radio.board) sntpRunning = false;
    if (radio.stopFails) return false;
    if (radio.board) radio.on.clear();
    if (heap.onAir) {
        heap.free += 4000;
        heap.onAir = false;
    }
    return true;
}
void SleepPower::giveBackStation() {
    ++radio.gone;
    radio.driver = false;
    WiFi.mode(WIFI_OFF);
}
bool SleepPower::stationDriverHeld() { return heap.driver; }
bool SleepPower::startStation() {
    radio.up = true;
    if (heap.driver && !heap.onAir) {
        heap.free -= 4000;
        heap.onAir = true;
    }
    return true;
}
void SleepPower::waitForRadio() { nowMs += 5; }
bool SleepPower::joinNeedsAskingAgain() { return radio.board; }
uint32_t SleepPower::joinsRefused() { return radio.refusals; }

/* ---- the test ------------------------------------------------------------ */

namespace {

enum Zone { Automatic, Picked };

/* A console switched on with these settings, nothing asked yet. */
void console(bool network, bool timeOn, Zone zone) {
    store.clear();
    asked = Asked();
    radio = Radio();
    heap = Heap();
    flash = {"cydkids", "cydwdt", "nvs.net80211", "phy"};
    flashOpen = true;
    files = true;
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
    board.restWifi(WifiAway::Sleep);
    nowMs += 3600000;
    board.wakeWifi(WifiAway::Sleep);
    run(board);
}

/* And the zone changed, which only some of these consoles may have done. */
void changeZone(Board& board) {
    board.setTzZoneIndex(3);
    run(board);
    board.setTzAutomatic();
    pressEverything(board);
}

/* The Wi-Fi screen asks for a network and is left before it is joined, with
 * fifteen seconds of the join still to go. */
void leftJoining(Board& board, const char* name) {
    radio.held = true;
    radio.on.clear();
    WiFi.begin(name, "its password");
    board.finishJoin(name, "its password", nowMs + 15000);
}

/* So many seconds of the main loop's. */
void wait(Board& board, int seconds) {
    for (int i = 0; i < seconds * 10; ++i) {
        nowMs += 100;
        board.tickTimeSync();
    }
}

bool saved(const char* ssid, const char* password) {
    const auto text = [](const char* key) {
        const auto found = store.find(key);
        return found == store.end() ? std::string() : std::string(found->second.begin(), found->second.end());
    };
    return text("wifiSsid") == ssid && text("wifiPass") == password;
}

void forgetAndReset() {
    /* Off it, with the driver left up, and nothing that is pressed or that
     * falls due takes the console back there. */
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        board.clearWifiCredentials();
        check(radio.left > 0 && radio.on.empty(), "Forget: the console leaves the network");
        check(radio.down == 0, "Forget: the Wi-Fi driver stays up");
        check(flash == std::set<std::string>({"cydkids", "cydwdt", "phy"}), "Forget: the chip's own copy goes, and only that");
        asked = Asked();
        radio.joins = 0;
        run(board);
        pressEverything(board);
        check(radio.joins == 0 && asked.all() == 0, "Forget: and nothing takes it back");
    }
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        radio.on.clear();   // out of range, and being looked for
        radio.held = true;
        board.syncTimeNow();
        check(radio.asked == "a" && !board.timeSynced(), "the saved network is being joined");
        board.clearWifiCredentials();
        radio.held = false;
        radio.joins = 0;
        run(board);
        check(radio.left > 0 && radio.joins == 0, "Forget: a join under way is given up on");
        board.setWifiCredentials("c", "d");
        board.beginTimeSync();
        check(radio.on == "c", "Forget: and the next network is joined at once");
    }
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        bool restarted = false;
        try {
            board.factoryReset();
        } catch (const Restarted&) {
            restarted = true;
        }
        check(restarted && radio.left > 0 && radio.on.empty(), "Reset device: off the network before the restart");
        check(store.empty() && !files, "Reset device: no setting and no file is left");
        check(flash == std::set<std::string>({"cydwdt"}), "Reset device: the flash they were in is erased, but for the crash record");
    }
}

void joinLeftUnderWay() {
    /* A new console: it counts as set up from the moment the screen is left,
     * and is saved when the console is on it. */
    {
        console(false, true, Automatic);
        Board board;
        check(!board.wifiChosen(), "a new console has no network set up");
        leftJoining(board, "b");
        wait(board, 10);
        check(board.joiningWifi() && board.wifiChosen(), "a join under way: the network counts as set up");
        check(!board.hasWifiCredentials() && asked.all() == 0, "a join under way: nothing is saved or asked yet");
        check(radio.holds == 1, "a join under way: the station is kept up for it");
        radio.on = "b";
        wait(board, 1);
        check(saved("b", "its password"), "joined after the screen was left: the network is saved");
        check(!board.joiningWifi() && board.wifiChosen() && radio.holds == 0, "and the join is over");
        check(asked.time > 0, "and the time is asked");
    }
    {
        console(false, false, Automatic);
        Board board;
        leftJoining(board, "b");
        radio.on = "b";
        wait(board, 1);
        check(saved("b", "its password") && asked.all() == 0, "with the time off: the network is saved, and nothing is asked");
    }
    /* Not made, or refused: given up on for good, and what is saved stands. */
    {
        console(false, true, Automatic);
        Board board;
        leftJoining(board, "b");
        wait(board, 20);
        check(radio.left > 0 && !board.wifiChosen() && radio.holds == 0, "a join not made in time is given up on");
        check(store.count("wifiSsid") == 0 && asked.all() == 0, "and nothing is saved");
    }
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        leftJoining(board, "b");
        radio.held = false;
        radio.without = WL_CONNECT_FAILED;
        wait(board, 1);
        check(radio.on == "a" && saved("a", "b"), "a join refused: back on the network that is saved");
        check(!board.joiningWifi() && radio.holds == 0, "and the join is over");
    }
    /* Chosen while the console was still looking for the one it has saved:
     * that one is asked for again at once, not at the next try, minutes on. */
    {
        console(true, true, Automatic);
        Board board;
        radio.on.clear();
        radio.held = true;
        wait(board, 1);
        check(radio.asked == "a", "a console that starts looks for the saved network");
        leftJoining(board, "b");
        wait(board, 16);
        check(!board.joiningWifi() && radio.asked == "a", "a join not made: the saved network is looked for again at once");
    }
    /* A board says that it is on a network and not which. */
    {
        console(true, true, Automatic);
        Board board;
        leftJoining(board, "b");
        radio.on = "a";
        wait(board, 20);
        check(saved("a", "b"), "on another network than the one chosen: that one is not saved");
    }
    /* Locked, or asleep, for longer than the join was to take. */
    {
        console(false, true, Automatic);
        Board board;
        leftJoining(board, "b");
        radio.on = "b";
        nowMs += 3600000;
        wait(board, 1);
        check(saved("b", "its password"), "joined while nobody looked: the network is saved");
    }
    /* Nothing calls it off for the saved network. */
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        leftJoining(board, "b");
        board.syncTimeNow();
        board.beginTimeSync();
        wait(board, 5);
        check(radio.asked == "b" && board.joiningWifi(), "Sync does not call off a join under way");
    }
    /* The station stopped, a network set over the cable, Forget: each ends it. */
    {
        console(true, true, Automatic);
        Board board;
        run(board);
        leftJoining(board, "b");
        board.restWifi(WifiAway::Sleep);
        radio.held = false;
        board.wakeWifi(WifiAway::Sleep);
        wait(board, 1);
        check(radio.on == "a" && saved("a", "b") && radio.holds == 0, "the station stopped: the join ends with it");
    }
    {
        console(true, true, Automatic);
        Board board;
        leftJoining(board, "b");
        board.setWifiCredentials("c", "d");
        check(!board.joiningWifi() && saved("c", "d") && radio.holds == 0, "a network set meanwhile stands");
    }
    {
        console(true, true, Automatic);
        Board board;
        leftJoining(board, "b");
        board.clearWifiCredentials();
        radio.held = false;
        wait(board, 20);
        check(!board.wifiChosen() && radio.on.empty() && radio.holds == 0, "Forget: a join under way too");
    }
}

/* A board puts Wi-Fi away for a game from a card and for sleep, and the
 * router now and then refuses it on the way back (JoinAgain.h). Nothing asked
 * again, and the console was off the network until the next resync, six hours
 * later. */
void awayAndBack() {
    for (WifiAway::Why why : {WifiAway::CardGame, WifiAway::Sleep}) {
        for (int refused : {0, 1, 3}) {
            console(true, true, Picked);
            radio.board = true;
            timeAnswers = true;
            Board board;
            wait(board, 5);
            check(radio.on == "a" && board.timeSynced(), "a board, on its network");
            const Asked before = asked;

            board.restWifi(why);
            check(board.wifiResting() && radio.on.empty() && radio.gone == 0, "off the network; the driver is still there");
            if (why == WifiAway::CardGame) board.putWifiAwayNow();
            else wait(board, 1);
            check(radio.gone == 1 && !radio.driver, "and gone after the rest");
            wait(board, 3600);
            check(radio.on.empty() && !radio.driver && radio.gone == 1, "an hour: nothing brings it back");
            check(asked.all() == before.all() && !sntpRunning, "and nothing is asked meanwhile");

            radio.refuse = refused;
            const int joins = radio.joins;
            board.wakeWifi(why);
            wait(board, refused > 1 ? 10 : 3);
            check(radio.on == "a", refused ? "refused, and on the network all the same" : "back on the network");
            check(radio.joins == joins + 1 + refused, "asked once more for each refusal, and no more");
            check(asked.zone == before.zone && asked.update == before.update && asked.other == before.other,
                  "coming back asks the internet for nothing new");
            timeAnswers = false;
        }
    }
    /* A game open across a sleep keeps the memory: only its end brings Wi-Fi
     * back. And a wake within the rest never gives the driver back. */
    {
        console(true, true, Picked);
        radio.board = true;
        Board board;
        wait(board, 5);
        board.restWifi(WifiAway::CardGame);
        board.putWifiAwayNow();
        board.restWifi(WifiAway::Sleep);
        board.wakeWifi(WifiAway::Sleep);
        wait(board, 60);
        check(radio.on.empty() && !radio.driver && radio.stops == 1, "woken with a card game open: still away");
        board.wakeWifi(WifiAway::CardGame);
        wait(board, 3);
        check(radio.on == "a", "the game closed: back");

        const int gone = radio.gone;
        board.restWifi(WifiAway::Sleep);
        nowMs += 20;
        board.wakeWifi(WifiAway::Sleep);
        wait(board, 3);
        check(radio.on == "a" && radio.gone == gone, "woken within the rest: the driver never went");
    }
    /* Wanted again within the rest after it went: not started before it is over. */
    {
        console(true, true, Picked);
        radio.board = true;
        Board board;
        wait(board, 5);
        board.restWifi(WifiAway::CardGame);
        board.putWifiAwayNow();
        board.wakeWifi(WifiAway::CardGame);
        board.tickTimeSync();
        check(!radio.driver, "a start within the rest waits");
        wait(board, 2);
        check(radio.on == "a", "and comes after it");
    }
    /* Where an operating system has the driver (a Raspberry Pi), only
     * startStation() brings the interface up again, after either step. */
    for (bool late : {false, true}) {
        console(true, true, Picked);
        Board board;
        wait(board, 5);
        board.restWifi(WifiAway::Any);
        if (late) wait(board, 60);
        check(!radio.up, "the interface is down");
        board.wakeWifi(WifiAway::Any);
        check(radio.up, late ? "and up again a minute later" : "and up again at once");
    }
    /* The Wi-Fi screen looks for networks: the time client went with the
     * station, and is set up again on the next answer. */
    {
        console(true, true, Picked);
        radio.board = true;
        timeAnswers = true;
        Board board;
        wait(board, 5);
        check(sntpRunning && board.timeSynced(), "synced, and the time client runs");
        board.freshStation();
        check(!sntpRunning && radio.stops == 1, "a scan starts the station afresh");
        board.beginTimeSync();
        wait(board, 5);
        check(radio.on == "a" && sntpRunning, "the Wi-Fi screen left: the time client runs again");
        timeAnswers = false;
    }
    /* A driver that will not stop: Wi-Fi stays, and the time client, which
     * went first, is set up again at the next sync. */
    {
        console(true, true, Picked);
        radio.board = true;
        timeAnswers = true;
        Board board;
        wait(board, 5);
        radio.stopFails = true;
        board.restWifi(WifiAway::CardGame);
        check(!board.wifiResting() && !sntpRunning, "the station would not stop, and the time client has");
        wait(board, 2 * 24 * 60 * 60);
        check(sntpRunning, "it runs again within two days");
        timeAnswers = false;
    }
    /* Started and put away once as the console starts: nothing is joined or
     * asked by it, and the first join comes as if it had not been. */
    {
        console(true, true, Picked);
        radio.board = true;
        radio.on.clear();
        Board board;
        board.takeWifiRoomEarly();
        check(radio.stops == 1 && radio.gone == 1 && !radio.driver, "the driver is put away again");
        check(!board.wifiResting() && radio.on.empty(), "nothing is left waiting, and nothing was joined");
        board.beginTimeSync();
        wait(board, 5);
        check(radio.on == "a", "and the first join comes after it");
    }
    /* On a Raspberry Pi the same scan leaves the link as it is. */
    {
        console(true, true, Picked);
        Board board;
        wait(board, 5);
        board.freshStation();
        check(radio.stops == 0 && radio.on == "a", "an operating system's station is not stopped for a scan");
    }
    /* No network saved: nothing is started that was not there. */
    {
        console(false, true, Picked);
        radio.board = true;
        radio.on.clear();
        Board board;
        board.restWifi(WifiAway::CardGame);
        board.putWifiAwayNow();
        board.wakeWifi(WifiAway::CardGame);
        wait(board, 60);
        check(radio.joins == 0 && radio.on.empty(), "no network saved: none is asked for");
    }
}

}  // namespace

/* What Wi-Fi takes and gives back is nobody's who has a screen up. Free memory
 * and what the watchdog was told come to the same after every step. */
void nobodyIsBlamedForWifi() {
    auto even = [](const char* what) {
        if (heap.screens() != Heap::ALL) std::printf("  free %u, told %d\n", static_cast<unsigned>(heap.free), static_cast<int>(heap.told));
        check(heap.screens() == Heap::ALL, what);
    };
    for (bool early : {true, false}) {
        console(true, true, Picked);
        radio.board = true;
        radio.on.clear();
        Board board;
        if (early) board.takeWifiRoomEarly();
        even("the start of the console");
        board.beginTimeSync();
        wait(board, 5);
        check(radio.on == "a" && heap.driver, "on its network");
        even("the first join");
        for (int round = 0; round < 5; ++round) {
            board.restWifi(WifiAway::CardGame);
            even("the station stopped for a card game");
            board.putWifiAwayNow();
            check(!heap.driver, "the driver has gone");
            even("and given back");
            board.restWifi(WifiAway::Sleep);
            board.wakeWifi(WifiAway::Sleep);
            board.wakeWifi(WifiAway::CardGame);
            wait(board, 3);
            check(heap.onAir, "back after the game");
            even("back after the game, nobody is short");
            board.restWifi(WifiAway::Sleep);
            nowMs += 20;
            board.wakeWifi(WifiAway::Sleep);
            check(heap.onAir, "woken before the driver went");
            even("woken before the driver went, nobody is short");
            wait(board, 3);
            board.restWifi(WifiAway::Sleep);
            wait(board, 3);
            check(!heap.driver && heap.told == 16000, "asleep: what stays for good, and no more");
            even("asleep");
            board.wakeWifi(WifiAway::Sleep);
            wait(board, 3);
        }
    }
    /* The time is off, so Wi-Fi is not started: asleep twice with no driver,
     * and only then is the time switched on. */
    {
        console(true, false, Picked);
        radio.board = true;
        radio.on.clear();
        Board board;
        board.takeWifiRoomEarly();
        for (int i = 0; i < 2; ++i) {
            board.restWifi(WifiAway::Sleep);
            wait(board, 3);
            board.wakeWifi(WifiAway::Sleep);
            wait(board, 3);
        }
        check(!heap.started && heap.told == 0, "the time off: no driver, and nothing said");
        board.setNtpEnabled(true);
        board.beginTimeSync();
        wait(board, 5);
        check(heap.onAir, "the time switched on: joined");
        for (int round = 0; round < 3; ++round) {
            board.restWifi(WifiAway::Sleep);
            wait(board, 3);
            check(!heap.driver, "asleep again");
            even("Wi-Fi came after a sleep without it, and nobody is short");
            board.wakeWifi(WifiAway::Sleep);
            wait(board, 3);
            even("and back");
        }
    }
    /* A driver that will not go, and goes the next time. */
    {
        console(true, true, Picked);
        radio.board = true;
        radio.on.clear();
        Board board;
        board.takeWifiRoomEarly();
        board.beginTimeSync();
        wait(board, 5);
        heap.stays = true;
        board.restWifi(WifiAway::CardGame);
        board.putWifiAwayNow();
        check(heap.driver, "the driver would not go");
        even("nobody is blamed for it");
        heap.stays = false;
        board.wakeWifi(WifiAway::CardGame);
        wait(board, 3);
        board.restWifi(WifiAway::CardGame);
        board.putWifiAwayNow();
        check(!heap.driver, "it went the next time");
        even("and nobody is short");
    }
}

/* Before anything else: the mark is this start's, and a test is one start. */
void markWaitsForAnAnswer() {
    console(true, true, Picked);
    Board board;
    check(Clock::synced() && !Clock::checked(), "started with the time it had: a date, and no check mark");
    run(board);
    pressEverything(board);
    check(asked.time > 0 && asked.clients > 0, "the time is asked, and nobody answers");
    check(!Clock::checked(), "no answer: no check mark");
    check(board.lastTimeSyncEpoch() == 0, "no answer: and System Info says never");
    timeAnswers = true;
    run(board);
    check(Clock::checked() && board.lastTimeSyncEpoch() != 0, "asked again later and answered: the check mark");
    timeAnswers = false;

    /* An answer to lwIP's own client counts too, on the next start's board. */
    console(true, true, Picked);
    Board next;
    run(next);
    check(next.lastTimeSyncEpoch() == 0 && sntpAnswered != nullptr, "the next one: asked, and not answered");
    sntpAnswered(nullptr);
    next.tickTimeSync();
    check(next.lastTimeSyncEpoch() != 0, "lwIP's client was answered: the time was checked");
}

int main() {
    markWaitsForAnAnswer();
    nobodyIsBlamedForWifi();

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

    /* The network forgotten while running, on a computer: the link stays up. */
    {
        console(true, true, Automatic);
        radio.computer = true;
        Board board;
        run(board);
        board.clearWifiCredentials();
        check(!sntpRunning && !radio.on.empty(), "the network forgotten: the time client is stopped");
        asked = Asked();
        run(board);
        pressEverything(board);
        changeZone(board);
        check(asked.all() == 0 && !sntpRunning, "the network forgotten: no request");
    }

    forgetAndReset();
    joinLeftUnderWay();
    awayAndBack();
    /* What an update check found is told once a day, and not again as soon as
     * the notice has gone -- on a storage that takes no change either, which
     * cannot keep that it was told. */
    for (const bool takes : {true, false}) {
        console(true, true, Automatic);
        store["updLatest"] = {'9', '9', '.', '0', '.', '0'};
        storeTakes = takes;
        Board board;
        check(board.updateNoticeDue(), "a newer release is known: the notice is due");
        board.markUpdateNoticeShown();
        check(!board.updateNoticeDue(), "it was shown: not due again, kept or not");
        Board next;
        check(next.updateNoticeDue() == !takes, "started again: only a storage that took it knows");
        storeTakes = true;
        put<uint32_t>("updNotAt", static_cast<uint32_t>(std::time(nullptr) - 25 * 3600));
        Board later;
        check(later.updateNoticeDue(), "a day later: due again");
    }

    std::printf("internet_requests_test: %d failures\n", failures);
    return failures ? 1 : 0;
}
