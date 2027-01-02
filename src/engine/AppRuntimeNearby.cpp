// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "engine/NearbyPlay.h"

/* ---------------------------------------------------- nearby two-player
 *
 * Forwarding only. NearbyPlay decides what is allowed and what a sighting
 * means; this just narrows it to the shape an app is given. */
uint8_t BrainoApp::nearbySeatCount() {
    return NearbyPlay::seatCount();
}

bool BrainoApp::nearbySeatAt(uint8_t index, NearbySeat& out) {
    return NearbyPlay::seatAt(board_, index, out);
}

bool BrainoApp::nearbyInvite(const char* deviceId, uint8_t session,
                             bool& weMoveFirst) {
    return NearbyPlay::invite(deviceId, session, weMoveFirst);
}

bool BrainoApp::nearbyTakeJoin(NearbySeat& out) {
    if (joinFrom_[0] == '\0' || joinApp_ == nullptr || activeApp_ != joinApp_) return false;
    char from[5];
    snprintf(from, sizeof(from), "%s", joinFrom_);
    joinFrom_[0] = '\0';
    joinApp_ = nullptr;
    NearbySeat seat;
    if (!nearbyInviteForUs(seat) || !seat.forThisGame || strncmp(seat.deviceId, from, 4) != 0) {
        Serial.printf("[nearby] join %s: the invitation has gone\n", from);
        return false;
    }
    out = seat;
    return true;
}

bool BrainoApp::nearbyInviteForUs(NearbySeat& out) {
    return NearbyPlay::inviteForUs(board_, out);
}

bool BrainoApp::nearbyPublish(uint8_t session, uint8_t ply, uint8_t from,
                              uint8_t to, uint8_t ack) {
    return NearbyPlay::publishTurn(session, ply, from, to, ack);
}

bool BrainoApp::nearbyEnd(uint8_t session, uint8_t ply, uint8_t ack) {
    return NearbyPlay::publishEnd(session, ply, ack);
}

void BrainoApp::nearbyStop() {
    NearbyPlay::stopTurns();
}

void BrainoApp::nearbyStopLater() {
    NearbyPlay::stopTurnsLater();
}

void BrainoApp::loadConsoleBlob(const char* key, void* dst, size_t len) {
    board_.loadConsoleBlob(key, dst, len);
}

void BrainoApp::saveConsoleBlob(const char* key, const void* src, size_t len) {
    board_.saveConsoleBlob(key, src, len);
}

void BrainoApp::clearConsoleBlob(const char* key) {
    board_.clearConsoleBlob(key);
}

bool BrainoApp::nearbyTurnFrom(const char* deviceId, uint8_t session,
                               NearbyTurn& out) {
    return NearbyPlay::turnFrom(deviceId, session, out);
}

uint32_t BrainoApp::nearbyPeerAwayMs(const char* deviceId) {
    return NearbyPlay::peerAwayMs(deviceId);
}

uint8_t BrainoApp::nearbyFreshSession(uint8_t lowBits, uint8_t lowBitCount) {
    return NearbyPlay::freshSession(lowBits, lowBitCount);
}

const char* BrainoApp::nearbySelfId() {
    return NearbyPlay::selfId();
}

uint32_t BrainoApp::nearbyPeerSilentMs(const char* deviceId) {
    return NearbyPlay::peerSilentMs(deviceId);
}