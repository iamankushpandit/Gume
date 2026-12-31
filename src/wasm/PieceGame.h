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

#include "wasm/CardGrant.h"

namespace Vm {
struct Album;
}

/* A game.rv being played: the file on the card (vm/GameFile.h), the window
 * its program comes through, its memory, and the machine that runs it
 * (vm/Rv32.h), put together for WasmApp, which decides whether it may be
 * played at all and draws the screen round it. One at a time. */
namespace PieceGame {

#if !GUME_GAME_PIECES
/* AN IMAGE WITHOUT THE RUNNER: every ESP32 board's, as long as WebAssembly
 * takes the room for it (host/cmake/BrainoSources.cmake has it built in for
 * Linux and Android). Nothing of a game in pieces is linked, and none is
 * ever open. */
constexpr bool BUILT = false;
constexpr const char* NO_ROOM = "no runner: room";
constexpr const char* TOO_LONG = "no runner: time";
constexpr const char* NOT_THERE = "no runner: card";
inline const char* open(const char*, uint8_t (&)[CardGrant::HASH_BYTES]) { return NOT_THERE; }
inline const char* start() { return NOT_THERE; }
inline const char* init() { return NOT_THERE; }
inline const char* frame(int32_t) { return NOT_THERE; }
inline const char* redraw() { return NOT_THERE; }
inline bool hasRedraw() { return false; }
inline bool isOpen() { return false; }
inline void close() {}
inline Vm::Album* album() { return nullptr; }
inline void waited(uint32_t) {}
#else
constexpr bool BUILT = true;

/* Each answers null, or in English why not. */

/* Reads the whole file once: the SHA-256 is of exactly the bytes that will
 * run, because every piece is held to a sum taken in this same pass. */
const char* open(const char* name, uint8_t (&hash)[CardGrant::HASH_BYTES]);
/* Its memory and its window, by what is free now. NO_ROOM when there is not
 * enough. */
const char* start();

const char* init();
const char* frame(int32_t now);
const char* redraw();
bool hasRedraw();

/* What is wrong when it is one of these two, the same pointer: the console
 * then goes home and says so in its own words. */
extern const char* const NO_ROOM;
extern const char* const TOO_LONG;
extern const char* const NOT_THERE;   // a piece could not be read: is the card still in?

bool isOpen();
void close();
Vm::Album* album();      // its pictures

/* The console waited for the card in a call of the game's, to save: that is
 * not the game's time, up to WasmGuard::CARD_WAIT_MS of it. In microseconds. */
void waited(uint32_t us);
#endif

}  // namespace PieceGame

#endif  // GUME_CARD_GAMES
