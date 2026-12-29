// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * Party mode's own games: the television as the board, phones as the
 * controllers. Pin drop, draw and guess, the bluff quiz, the team spelling
 * bee, the number race, Which is more? and Name one (HostPartyMap.cpp,
 * HostPartyDraw.cpp, HostPartyBluff.cpp, HostPartySpell.cpp,
 * HostPartyRace.cpp, HostPartyMore.cpp, HostPartyNames.cpp), each a
 * HostParty::Game (HostPartyGame.h).
 *
 * This is the part they share. The first player seated who is still
 * connected leads: their phone picks a game and starts it, moves a round on
 * and ends it, and so do the buttons on the television, which are selector
 * stops like any other, so a remote or a pad can drive it too. While a game
 * is up it owns the whole screen, drawn over the firmware's frame at the
 * television's own resolution, with the join code in its corner so a late
 * player can scan in at any time.
 *
 * The phone link (HostPhones.cpp) feeds it messages and draws what it
 * paints; nothing here touches a socket.
 */

#include "HostPartyJoin.h"
#include "HostPhones.h"
#include "HostQr.h"
#include "engine/PartyRoom.h"

#include <cstdint>
#include <string>

namespace HostParty {

using SendFn = void (*)(int seat, const std::string& json);

void attach(Party::Room* room, SendFn sendTo);

/* Before each question, sum, word or drawing the television says which it
 * is, for this long, with the clock full; what phones send meanwhile is
 * nothing. */
constexpr uint32_t READY_MS = 1800;

/* A game owns the screen. */
bool up();
/* The leader's seat, or -1. */
int leader();

/* Somebody new has sat down there: with no points of whoever had the seat. */
void newPlayer(int seat);

/* A party message from a seated phone ("pick map", "start", "next", "end",
 * "g <verb> <arg>"). False when it is not one of these. */
bool message(int seat, const std::string& text, uint32_t now);
/* Put the game picker up: the Party games button on the join card. */
void open();
/* The tile on the launcher: the games where somebody has joined, and else how
 * to join, which goes on to the games JOINED_MS after the first has. */
constexpr uint32_t JOINED_MS = 3000;
void invite();
/* How to join is up, and wants to be told of the way in. */
bool inviting();
void door(const Door& d);
/* Whether a game's title answers these letters, as the search asks it. */
bool called(const char* query);
/* End whatever is up. */
void close();
/* One step back: a game to the list of games, the list to the console. */
void back();
void tick(uint32_t now);
/* The phones' view changed since the last call. */
bool takeTell();

/* The "stage" object for this seat's phone. */
std::string phoneJson(int seat);

/* The whole screen while a game is up. `url` and `qr` are the join code. */
bool overlay(HostPhones::Overlay& out, int physW, int physH, int unit, const std::string& url,
             const HostQr::Code& qr);

/* The television's buttons, in logical pixels, for the selector. */
int stops(int16_t* x0, int16_t* y0, int16_t* x1, int16_t* y1, int max);
/* A press at (x, y), logical. */
void press(int16_t x, int16_t y, uint32_t now);

}   // namespace HostParty
