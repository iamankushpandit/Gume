// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#if GUME_CARD_GAMES

#include <stdint.h>

/* All of the console that a card game's calls can reach, besides the panel
 * and the game's own folder. WasmPlay.cpp and WasmDraw.cpp include this and
 * not the console's game surface (engine/Game.h), which also carries a
 * player's scores, levels and saved games: what is not named here, no call
 * can touch. Plain functions, because there is one console.
 *
 * test/host/card_room_test.cpp builds the calls against stand-ins for these
 * alone, so a call that needs more does not build there. */
class AppContext;

namespace CardDoor {

/* Who stands behind it while a game is open; nullptr shuts it, and every
 * question below is then answered as by an empty room. */
void open(AppContext* console);

void sound(uint8_t cue);
void light(uint8_t r, uint8_t g, uint8_t b, uint16_t ms);

/* A console nearby. Its characters go no further than CardSeats.h. */
struct Seat {
    char id[5];
    uint32_t silentMs;
    uint8_t session;
    uint8_t flags;      // wasm/braino.h's BRAINO_SEAT_*, but for GIVE_WAY
};
struct Turn {
    uint8_t session, ply, from, to, ack;
    bool ended;
};

uint8_t seatCount();
bool seatAt(uint8_t index, Seat& out);
bool invite(const char* id, uint8_t session, bool& weMoveFirst);
bool inviteForUs(Seat& out);
bool takeJoin(Seat& out);
bool publish(const Turn& turn);      // false: Nearby or the beacon is off
bool endTurn(uint8_t session, uint8_t ply, uint8_t ack);
void stop();
void stopLater();
bool turnFrom(const char* id, uint8_t session, Turn& out);
uint32_t silentMs(const char* id);
uint32_t awayMs(const char* id);
uint8_t freshSession(uint8_t lowBits, uint8_t lowBitCount);
const char* selfId();

/* What a console is called on this one: the administrator's name for it, or
 * its characters. To be drawn, never given to a game. */
const char* nameOf(const char* id);

}  // namespace CardDoor

#endif  // GUME_CARD_GAMES
