// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BleScanner.h"
#include "HearNearby.h"
#include "Watchdog.h"

#include <NimBLEDevice.h>
#include <string.h>

namespace BleScan {
namespace {

/* Scan window/interval, in milliseconds: a third of the time listening,
 * because this shares an antenna with Wi-Fi.
 *
 * The interval is chosen against the beacon's, not on its own. A peer
 * advertises every BleBeacon::ADV_INTERVAL_MS (1000ms), so each advertisement
 * lands 1000 mod interval later in our cycle than the last. At 900ms that is
 * 100ms a time: three advertisements fall in the 300ms window, then six in a
 * row fall outside it, and a console sitting right beside us went unheard for
 * six seconds every nine -- exactly NearbyPlay::PEER_QUIET_MS, so a nearby
 * game kept pausing to wait for somebody who had never left. At 780ms the
 * step is 220ms and, simulated with the beacon's own 0-10ms jitter, nothing
 * is unheard for longer than four seconds with no packet lost. Intervals
 * that divide 1000ms nearly evenly (500, 990, 1020) are far worse -- a
 * beacon can stay out of the window for minutes -- so do not round this. */
constexpr uint16_t SCAN_INTERVAL_MS = 780;
constexpr uint16_t SCAN_WINDOW_MS = 260;

/* AD types we care about (Core Supplement, Part A). */
constexpr uint8_t AD_NAME_SHORT = 0x08;
constexpr uint8_t AD_NAME_COMPLETE = 0x09;
constexpr uint8_t AD_MANUFACTURER = 0xFF;

Sighting table_[MAX_SIGHTINGS];
uint8_t used_ = 0;
uint32_t generation_ = 0;
bool enabled_ = false;

/* The scan callback runs on the NimBLE host task, not the loop task, so every
 * touch of the table above is bracketed by this. The guarded regions are a
 * handful of field writes over at most eight entries -- short enough that a
 * spinlock is the right primitive and a mutex would be the wrong one. */
portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;

/** Case-sensitive prefix test over a non-terminated buffer. */
bool hasPrefix(const uint8_t* text, uint8_t len, const char* prefix) {
    const size_t n = strlen(prefix);
    if (len < n) {
        return false;
    }
    return memcmp(text, prefix, n) == 0;
}

/* Record one decoded peer. Called from the host task with the lock held by the
 * caller. Updating in place keeps a device that is merely reporting a new
 * score from looking like a new arrival. */
void record(const BleBeacon::Observation& obs, int8_t rssi, uint32_t nowMs) {
    for (uint8_t i = 0; i < used_; ++i) {
        if (strncmp(table_[i].deviceId, obs.deviceId, sizeof(table_[i].deviceId)) == 0) {
            table_[i].sharesActivity = obs.sharesActivity;
            /* A score belongs to the game it was heard with. A peer that
             * changes game while a move has its score's place on the air --
             * one left in the middle of a nearby game -- has sent no number
             * for the new game, and the old one must not be read as it. */
            if (!obs.haveScore && table_[i].gameIndex != obs.gameIndex) {
                table_[i].haveScore = false;
                table_[i].bestScore = 0;
            }
            table_[i].gameIndex = obs.gameIndex;
            /* A peer that is poking has displaced its score to make room, so
             * this advertisement carries no number. Keep the last one we heard
             * rather than showing the player a score of zero for six seconds
             * -- absent is not the same as nought. */
            if (obs.haveScore) {
                table_[i].bestScore = obs.bestScore;
                table_[i].haveScore = true;
            }
            table_[i].poking = obs.poking;
            table_[i].findMe = obs.findMe;
            if (obs.poking) {
                snprintf(table_[i].pokeTarget, sizeof(table_[i].pokeTarget), "%s",
                         obs.pokeTarget);
                table_[i].pokeNonce = obs.pokeNonce;
            }
            table_[i].inviting = obs.inviting;
            if (obs.inviting) {
                snprintf(table_[i].inviteTarget, sizeof(table_[i].inviteTarget),
                         "%s", obs.inviteTarget);
                table_[i].inviteSession = obs.inviteSession;
                /* A console that invites has no move on the air, so a move
                 * still remembered from it under the number it now offers is
                 * an old game's. Kept, it would be read as the first move of
                 * the new one by whoever accepts. */
                if (table_[i].hasTurn &&
                    table_[i].turnSession == (obs.inviteSession & 0x3F)) {
                    table_[i].hasTurn = false;
                }
            }
            /* A move is a state, so the last one heard is kept even once the
             * peer stops advertising it -- unlike a poke, which is an event
             * and is cleared with the flag. */
            if (obs.hasTurn) {
                table_[i].hasTurn = true;
                table_[i].turnSession = obs.turnSession;
                table_[i].turnPly = obs.turnPly;
                table_[i].turnFrom = obs.turnFrom;
                table_[i].turnTo = obs.turnTo;
                table_[i].turnAck = obs.turnAck;
                table_[i].lastTurnMs = nowMs;
            }
            table_[i].rssi = rssi;
            table_[i].lastSeenMs = nowMs;
            ++generation_;
            return;
        }
    }

    uint8_t slot = used_;
    if (used_ >= MAX_SIGHTINGS) {
        /* Full: give the place to the nearer device. A weak sighting is the
         * one most likely to be somebody walking past outside. */
        uint8_t weakest = 0;
        for (uint8_t i = 1; i < MAX_SIGHTINGS; ++i) {
            if (table_[i].rssi < table_[weakest].rssi) {
                weakest = i;
            }
        }
        if (table_[weakest].rssi >= rssi) {
            return;
        }
        slot = weakest;
    } else {
        ++used_;
    }

    Sighting& s = table_[slot];
    s = Sighting();
    snprintf(s.deviceId, sizeof(s.deviceId), "%s", obs.deviceId);
    s.sharesActivity = obs.sharesActivity;
    s.gameIndex = obs.gameIndex;
    s.bestScore = obs.bestScore;
    s.haveScore = obs.haveScore;
    s.poking = obs.poking;
    s.findMe = obs.findMe;
    snprintf(s.pokeTarget, sizeof(s.pokeTarget), "%s", obs.pokeTarget);
    s.pokeNonce = obs.pokeNonce;
    s.inviting = obs.inviting;
    snprintf(s.inviteTarget, sizeof(s.inviteTarget), "%s", obs.inviteTarget);
    s.inviteSession = obs.inviteSession;
    s.hasTurn = obs.hasTurn;
    s.turnSession = obs.turnSession;
    s.turnPly = obs.turnPly;
    s.turnFrom = obs.turnFrom;
    s.turnTo = obs.turnTo;
    s.turnAck = obs.turnAck;
    s.lastTurnMs = obs.hasTurn ? nowMs : 0;
    s.rssi = rssi;
    s.lastSeenMs = nowMs;
    ++generation_;
}

class ScanCallbacks : public NimBLEAdvertisedDeviceCallbacks {
public:
    void onResult(NimBLEAdvertisedDevice* device) override {
        if (device == nullptr) {
            return;
        }
        /* Walk the raw AD structures rather than the library's std::string
         * accessors: this runs at whatever rate the air is busy, and a pair of
         * heap allocations per advertisement is precisely the churn that
         * fragments this heap over an afternoon. */
        const uint8_t* payload = device->getPayload();
        const size_t total = device->getPayloadLength();
        if (payload == nullptr || total == 0) {
            return;
        }

        bool nameMatched = false;
        BleBeacon::Observation obs;
        bool decoded = false;

        size_t i = 0;
        while (i < total) {
            const uint8_t len = payload[i];
            if (len == 0 || i + 1 + len > total) {
                break;
            }
            const uint8_t type = payload[i + 1];
            const uint8_t* data = payload + i + 2;
            const uint8_t dataLen = static_cast<uint8_t>(len - 1);

            if (type == AD_NAME_COMPLETE || type == AD_NAME_SHORT) {
                nameMatched = hasPrefix(data, dataLen, BleBeacon::NAME_PREFIX);
            } else if (type == AD_MANUFACTURER) {
                decoded = BleBeacon::decode(data, dataLen, obs);
            }
            i += static_cast<size_t>(len) + 1;
        }

        /* Both tests, not either: the name is what a human recognises in a
         * scanner and the manufacturer block is what carries the fields, and
         * anything advertising one without the other is not a Braino. */
        if (!nameMatched || !decoded) {
            return;
        }

        const uint32_t now = millis();
        const int8_t rssi = static_cast<int8_t>(constrain(device->getRSSI(), -127, 20));
        portENTER_CRITICAL(&lock_);
        record(obs, rssi, now);
        portEXIT_CRITICAL(&lock_);
    }
};

ScanCallbacks callbacks_;

void startScan() {
    if (!NimBLEDevice::getInitialized()) {
        return;
    }
    NimBLEScan* scan = NimBLEDevice::getScan();
    if (scan->isScanning()) {
        return;
    }
    /* Bringing the scan up talks to the controller and blocks briefly, which
     * from the loop task looks exactly like a stall. */
    Watchdog::Pause guard;
    scan->setAdvertisedDeviceCallbacks(&callbacks_, /*wantDuplicates=*/true);
    /* Passive: never transmit a scan request. Listening must not change what
     * this device puts on air. */
    scan->setActiveScan(false);
    scan->setInterval(SCAN_INTERVAL_MS);
    scan->setWindow(SCAN_WINDOW_MS);
    scan->setDuplicateFilter(false);
    /* Zero results kept: the callback is the only consumer, and the library's
     * results vector would otherwise grow one heap-allocated device per peer
     * for nobody to read. */
    scan->setMaxResults(0);
    scan->start(0, nullptr, false);   // 0 == until stopped
}

void stopScan() {
    if (!NimBLEDevice::getInitialized()) {
        return;
    }
    Watchdog::Pause guard;
    NimBLEScan* scan = NimBLEDevice::getScan();
    scan->stop();
    if (!scan->isScanning()) {
        scan->setAdvertisedDeviceCallbacks(nullptr);
    }
}

/* A stop the platform did not take is asked for again this much later. */
constexpr uint32_t STOP_AGAIN_MS = 1000;
uint32_t stoppedMs_ = 0;

/* The scan as it should be now: running while it is wanted and the platform
 * lets this console hear, and stopped otherwise (HearNearby, issue 437). The
 * library restarts a duration-0 scan itself, but a host reset or a beacon
 * toggle can still leave it down, so a start is asked for whenever it is. */
void follow() {
    if (!NimBLEDevice::getInitialized()) {
        return;
    }
    const bool running = NimBLEDevice::getScan()->isScanning();
    switch (HearNearby::next(enabled_, HearNearby::mayListenNow(), running)) {
        case HearNearby::Step::Start:
            startScan();
            break;
        case HearNearby::Step::Stop: {
            const uint32_t now = millis();
            if (stoppedMs_ != 0 && now - stoppedMs_ < STOP_AGAIN_MS) {
                break;
            }
            stoppedMs_ = now == 0 ? 1 : now;
            stopScan();
            break;
        }
        case HearNearby::Step::Stay:
            stoppedMs_ = 0;
            break;
    }
}

}   // namespace

void setEnabled(bool on) {
    if (on == enabled_) {
        /* Still worth a start attempt: the caller may be re-enabling after the
         * controller came up underneath us. */
        follow();
        return;
    }
    enabled_ = on;
    follow();
    if (!on) {
        clear();
    }
    Serial.printf("[ble] nearby scan %s\n", !on ? "stopped" : scanning() ? "started" : "waiting");
}

bool enabled() { return enabled_; }

bool scanning() {
    return enabled_ && NimBLEDevice::getInitialized() && NimBLEDevice::getScan()->isScanning();
}

void tick() {
    follow();
    if (!enabled_) {
        return;
    }

    const uint32_t now = millis();
    portENTER_CRITICAL(&lock_);
    uint8_t out = 0;
    for (uint8_t i = 0; i < used_; ++i) {
        if (now - table_[i].lastSeenMs < SIGHTING_TTL_MS) {
            if (out != i) {
                table_[out] = table_[i];
            }
            ++out;
        }
    }
    if (out != used_) {
        used_ = out;
        ++generation_;
    }
    portEXIT_CRITICAL(&lock_);
}

void clear() {
    portENTER_CRITICAL(&lock_);
    used_ = 0;
    ++generation_;
    portEXIT_CRITICAL(&lock_);
}

uint8_t count() {
    portENTER_CRITICAL(&lock_);
    const uint8_t n = used_;
    portEXIT_CRITICAL(&lock_);
    return n;
}

/* Returned by value: the table is written from the host task, so handing out a
 * reference would let a caller read a row while it is being rewritten. */
Sighting at(uint8_t index) {
    Sighting copy;
    portENTER_CRITICAL(&lock_);
    if (index < used_) {
        /* Strongest first, resolved here rather than by keeping the table
         * sorted, so the host-task write path stays a straight field update. */
        uint8_t order[MAX_SIGHTINGS];
        for (uint8_t i = 0; i < used_; ++i) {
            order[i] = i;
        }
        for (uint8_t i = 1; i < used_; ++i) {
            const uint8_t key = order[i];
            int8_t j = static_cast<int8_t>(i - 1);
            while (j >= 0 && table_[order[j]].rssi < table_[key].rssi) {
                order[j + 1] = order[j];
                --j;
            }
            order[j + 1] = key;
        }
        copy = table_[order[index]];
    }
    portEXIT_CRITICAL(&lock_);
    return copy;
}

uint32_t generation() {
    portENTER_CRITICAL(&lock_);
    const uint32_t g = generation_;
    portEXIT_CRITICAL(&lock_);
    return g;
}

}   // namespace BleScan
