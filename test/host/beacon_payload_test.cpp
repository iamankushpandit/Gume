// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* THE BEACON'S BYTES: WHAT IS ON THE AIR, AND THAT THE SCREEN SHOWS THE SAME.
 *
 * README and PRIVACY.md: with Nearby off the game and the score are absent
 * from what is broadcast, not sent as zero; and System Info shows the bytes
 * that are sent, because there is one description of them.
 *
 * The firmware's own BleBeacon.cpp and BleBeaconPayload.cpp, over a radio
 * that only keeps what it is handed. The identity bytes are made up here.
 *
 * And the radio put away: off the air at once, Bluetooth given back after a
 * rest whatever Wi-Fi is doing, and no start within a rest of that.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -I host/shim -I src test/host/beacon_payload_test.cpp src/hal/BleBeacon.cpp src/hal/BleBeaconPayload.cpp -o beacon_payload_test && ./beacon_payload_test
 */

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <esp_mac.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "hal/BleBeacon.h"
#include "hal/BleScanner.h"
#include "hal/RadioRest.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"

namespace {

std::string onAir;      // what the controller was last given and is sending
bool stackUp = false;
bool listening = false;   // Nearby is still listening
uint32_t nowMs = 1000;
NimBLEAdvertising radio;
int failures = 0;
int checks = 0;

void check(bool ok, const char* what) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAIL %s; on the air:", what);
    for (const char c : onAir) std::printf(" %02X", static_cast<uint8_t>(c));
    std::printf("\n");
}

/* The manufacturer block, found by walking the packet as a phone would,
 * never through the firmware's own reader. Empty when there is none, or when
 * the lengths do not add up to the packet. */
std::string manufacturer(const std::string& packet) {
    std::string found;
    size_t at = 0;
    while (at < packet.size()) {
        const size_t len = static_cast<uint8_t>(packet[at]);
        if (len == 0 || at + 1 + len > packet.size()) return "";
        if (static_cast<uint8_t>(packet[at + 1]) == 0xFF) found = packet.substr(at + 2, len - 1);
        at += 1 + len;
    }
    return found;
}

/* What System Info draws while the beacon is on (SystemInfoApp::buildBleRows):
 * broadcasting()'s payload, and its manufacturer block. */
void shownIsSent(const char* what) {
    const BleBeacon::Advertisement* live = BleBeacon::broadcasting();
    check(live != nullptr, what);
    if (!live) return;
    check(std::string(reinterpret_cast<const char*>(live->payload), live->payloadLen) == onAir, what);
    check(std::string(reinterpret_cast<const char*>(live->manufacturerData), live->manufacturerLen) ==
              manufacturer(onAir), what);
    check(onAir.size() <= 31, "the packet fits");
}

}  // namespace

WiFiClass WiFi;
HardwareSerial Serial;

uint32_t millis() { return nowMs; }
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

esp_err_t esp_read_mac(uint8_t* mac, esp_mac_type_t) {
    for (uint8_t i = 0; i < 6; ++i) mac[i] = static_cast<uint8_t>(0xA0 + i);
    return 0;
}

bool BleScan::scanning() { return listening; }
void Watchdog::pause() {}
void Watchdog::resume() {}

bool NimBLEAdvertising::start() {
    onAir = payload_;
    return true;
}
bool NimBLEAdvertising::stop() {
    onAir.clear();
    return true;
}
void NimBLEDevice::init(const std::string&) { stackUp = true; }
bool NimBLEDevice::getInitialized() { return stackUp; }
void NimBLEDevice::deinit(bool) { stackUp = false; }
NimBLEAdvertising* NimBLEDevice::getAdvertising() { return &radio; }
NimBLEAddress NimBLEDevice::getAddress() { return NimBLEAddress(); }
std::string NimBLEAddress::toString() const { return ""; }

int main() {
    /* The switch off: built, so System Info can describe it, and not sent. */
    BleBeacon::begin(false);
    check(onAir.empty() && BleBeacon::broadcasting() == nullptr, "off: nothing on the air");

    /* The beacon on and Nearby off. */
    BleBeacon::setEnabled(true);
    shownIsSent("Nearby off: shown is sent");
    const std::string quiet = onAir;
    check(manufacturer(quiet).size() == BleBeacon::MFG_LEN_BASE, "Nearby off: the block ends at its flags");
    check(manufacturer(quiet).size() == 8 && manufacturer(quiet)[7] == 0, "Nearby off: no flag is set");

    /* Nearby on, with a game and a score whose bytes can be looked for. */
    BleBeacon::setActivity(true, 0x2A, 0x11223344);
    shownIsSent("Nearby on: shown is sent");
    const std::string sharing = manufacturer(onAir);
    check(sharing.size() == BleBeacon::MFG_LEN_ACTIVITY, "Nearby on: the game and the score are there");
    check(sharing.substr(8) == std::string("\x2A\x44\x33\x22\x11", 5), "Nearby on: they are these");
    BleBeacon::Observation peer;
    check(BleBeacon::decode(reinterpret_cast<const uint8_t*>(sharing.data()),
                            static_cast<uint8_t>(sharing.size()), peer) &&
              peer.haveScore && peer.gameIndex == 0x2A && peer.bestScore == 0x11223344,
          "Nearby on: another console reads them");

    /* A score of nought is sent as nought: absent and zero are different. */
    BleBeacon::setActivity(true, 0, 0);
    shownIsSent("a score of nought: shown is sent");
    check(manufacturer(onAir).size() == BleBeacon::MFG_LEN_ACTIVITY, "a score of nought is still a field");

    /* Off again, even when told a game and a score: gone, to the byte. */
    BleBeacon::setActivity(false, 0x2A, 0x11223344);
    shownIsSent("Nearby off again: shown is sent");
    check(onAir == quiet, "Nearby off again: the packet is what it was before it was ever on");
    check(BleBeacon::decode(reinterpret_cast<const uint8_t*>(manufacturer(onAir).data()), 8, peer) &&
              !peer.sharesActivity && !peer.haveScore && peer.gameIndex == BleBeacon::GAME_NONE,
          "Nearby off again: another console reads neither");

    /* Everything else that changes the packet. */
    BleBeacon::setActivity(true, 7, 99);
    check(BleBeacon::poke("0BE1"), "a poke goes out");
    shownIsSent("a poke: shown is sent");
    nowMs += BleBeacon::POKE_ADVERTISE_MS + 1;
    BleBeacon::clearExpiredPoke();
    shownIsSent("a poke over: shown is sent");
    check(BleBeacon::invitePeer("0BE1", 5, 7), "an invitation goes out");
    shownIsSent("an invitation: shown is sent");
    BleBeacon::setTurn(5, 1, 12, 28, 0);
    shownIsSent("a move: shown is sent");
    BleBeacon::clearTurn();
    shownIsSent("a move taken down: shown is sent");

    BleBeacon::setEnabled(false);
    check(onAir.empty() && BleBeacon::broadcasting() == nullptr, "off again: nothing on the air");

    /* Given back a rest later and not before, and not while Nearby listens. */
    BleBeacon::tickRadio();
    nowMs += RadioRest::REST_MS - 1;
    BleBeacon::tickRadio();
    check(stackUp, "off: Bluetooth is still there within the rest");
    ++nowMs;
    listening = true;
    BleBeacon::tickRadio();
    check(stackUp, "off: a scan still running is waited for");
    listening = false;
    BleBeacon::tickRadio();
    check(!stackUp, "off: Bluetooth given back after the rest");

    /* On again at once: nothing is started within the rest. */
    BleBeacon::setEnabled(true);
    BleBeacon::tickRadio();
    check(!stackUp && onAir.empty(), "on within the rest: waits");
    nowMs += RadioRest::REST_MS;
    BleBeacon::tickRadio();
    shownIsSent("on within the rest: on the air after it");

    /* Off and on before it was given back: it never goes away. */
    BleBeacon::setEnabled(false);
    BleBeacon::setEnabled(true);
    shownIsSent("off and on: on the air at once");
    nowMs += 10 * RadioRest::REST_MS;
    BleBeacon::tickRadio();
    shownIsSent("off and on: and stays there");

    /* On and off within the rest: the start that waited is forgotten. */
    BleBeacon::setEnabled(false);
    nowMs += RadioRest::REST_MS;
    BleBeacon::tickRadio();
    BleBeacon::setEnabled(true);
    BleBeacon::setEnabled(false);
    nowMs += 10 * RadioRest::REST_MS;
    BleBeacon::tickRadio();
    check(!stackUp && onAir.empty(), "on and off within the rest: stays away");

    std::printf("beacon_payload_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
