// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/CardDoor.h"

#include <string.h>

#include "engine/Game.h"
#include "engine/PeerNames.h"
#include "hal/Board.h"
#include "hal/Sound.h"

namespace CardDoor {

namespace {

AppContext* console_ = nullptr;

void tell(const NearbySeat& s, Seat& out) {
    memcpy(out.id, s.deviceId, sizeof(out.id));
    out.silentMs = s.silentMs;
    out.session = s.session;
    out.flags = static_cast<uint8_t>((s.inviting ? 1 : 0) | (s.forThisGame ? 2 : 0) | (s.weMoveFirst ? 4 : 0) |
                                     (s.inGame ? 8 : 0) | (s.withUs ? 16 : 0) | (s.asking ? 32 : 0) |
                                     (s.sameApp ? 64 : 0));
}

}  // namespace

void open(AppContext* console) { console_ = console; }

void sound(uint8_t cue) {
    if (console_) console_->playSound(static_cast<Sound>(cue));
}
void light(uint8_t r, uint8_t g, uint8_t b, uint16_t ms) {
    if (console_) console_->pulseRgb(r, g, b, ms);
}

uint8_t seatCount() { return console_ ? console_->nearbySeatCount() : 0; }
bool seatAt(uint8_t index, Seat& out) {
    NearbySeat s;
    if (!console_ || !console_->nearbySeatAt(index, s)) return false;
    tell(s, out);
    return true;
}
bool invite(const char* id, uint8_t session, bool& weMoveFirst) {
    return console_ && console_->nearbyInvite(id, session, weMoveFirst);
}
bool inviteForUs(Seat& out) {
    NearbySeat s;
    if (!console_ || !console_->nearbyInviteForUs(s)) return false;
    tell(s, out);
    return true;
}
bool takeJoin(Seat& out) {
    NearbySeat s;
    if (!console_ || !console_->nearbyTakeJoin(s)) return false;
    tell(s, out);
    return true;
}
bool publish(const Turn& t) {
    return console_ && console_->nearbyPublish(t.session, t.ply, t.from, t.to, t.ack);
}
bool endTurn(uint8_t session, uint8_t ply, uint8_t ack) {
    return console_ && console_->nearbyEnd(session, ply, ack);
}
void stop() {
    if (console_) console_->nearbyStop();
}
void stopLater() {
    if (console_) console_->nearbyStopLater();
}
bool turnFrom(const char* id, uint8_t session, Turn& out) {
    NearbyTurn t;
    if (!console_ || !console_->nearbyTurnFrom(id, session, t)) return false;
    out = {t.session, t.ply, t.from, t.to, t.ack, t.ended};
    return true;
}
uint32_t silentMs(const char* id) { return console_ ? console_->nearbyPeerSilentMs(id) : UINT32_MAX; }
uint32_t awayMs(const char* id) { return console_ ? console_->nearbyPeerAwayMs(id) : UINT32_MAX; }
uint8_t freshSession(uint8_t lowBits, uint8_t lowBitCount) {
    return console_ ? console_->nearbyFreshSession(lowBits, lowBitCount) : 0;
}
const char* selfId() {
    const char* id = console_ ? console_->nearbySelfId() : nullptr;
    return id ? id : "";
}

const char* nameOf(const char* id) {
    return console_ ? PeerNames::of(static_cast<GameHost*>(console_)->board().peerName(id), id) : id;
}

}  // namespace CardDoor

#endif  // GUME_CARD_GAMES
