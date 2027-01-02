// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The WebAssembly apps as launcher tiles -- SPIKE.
 *
 * Every app discovery found (WasmFiles::found(): the card's, then the ones
 * sent into flash) becomes a game like any other in the launcher's A to Z
 * list, with its own tile, its own letter on the rail and its own splash,
 * and the card's carry the card mark. The entries are made here, in RAM, in
 * the shape the firmware's own games are described in (AppMetadata and
 * AppDefinition), so the launcher, the rail and the splash need to know
 * nothing new; appVisibleAt() merges them in by title.
 *
 * An app carries no title or icon of its own yet: the title is its file
 * name tidied ("number_bugs" -> "Number bugs") and every app wears the dice.
 * A product would read both, with what the app needs of the console, from
 * the app itself -- docs/WASM_SPIKE.md, "Towards a framework".
 *
 * Compiled only into an image built with GUME_CARD_GAMES. */

#if GUME_CARD_GAMES

#include <stdint.h>

#include "engine/AppRegistry.h"
#include "wasm/CardSign.h"
#include "wasm/WasmFiles.h"

namespace WasmShelf {

constexpr uint8_t MAX = WasmFiles::MAX_FOUND;

/* Takes what discovery has found if it changed since the last call; true
 * when the shelf did. The entries are rewritten in place, so the runtime
 * calls it only while the launcher is the screen that is up, or Expansions,
 * which looks every place up afresh, or the setup's steps that give games
 * (tickWasmShelf() says when): search, a player's games list, Scores and a
 * splash hold places here from one frame to the next. */
bool sync();
/* Moves on each time the shelf changes, so an order built over it knows to
 * build again. */
uint32_t generation();

uint8_t count();
const AppDefinition& at(uint8_t i);
/* How many of the apps are on the card. */
uint8_t onCardCount();

/* Whether this entry is one of the shelf's. */
bool holds(const AppDefinition& app);
/* The file an entry of the shelf's runs: <name>.wasm. */
const char* fileOf(const AppDefinition& app);
bool onCard(const AppDefinition& app);
/* What its listing says it cannot be played without (PlayAbilities' bits). */
uint8_t needsOf(const AppDefinition& app);
/* Why it is not to be run at all, in English, or nullptr: its listing was
 * refused (CardGame::why()), or its name is a game's already here -- the
 * console's own, or another from a card. */
const char* refusalOf(const AppDefinition& app, bool administrator = true);
/* Whether its place in a player's list is another game's: it has the name of
 * one, or shares the 14 bits of it that a list keeps. Ticking it, or
 * unticking it, would do so for the other game. */
bool nameTaken(const AppDefinition& app);
/* KB of memory its listing asks for. */
uint16_t memoryKbOf(const AppDefinition& app);
/* Whether it is a folder with a listing, which keeps its own saves. */
bool inFolder(const AppDefinition& app);

/* Room for the launcher's merged order (AppRegistry.cpp): `cap` entries,
 * on the heap with the shelf, since static RAM has none to spare. Null if
 * the shelf could not be made. */
const AppDefinition** orderBuffer(uint8_t cap);

/* Whether opening this app runs a .wasm: an entry of the shelf's, one it no
 * longer holds included, or the console's own "wasm" entry the serial
 * console launches. */
bool runsWasm(const AppDefinition& app);

/* The shelf's entry for <name>.wasm, or nullptr if the shelf has none. */
const AppDefinition* forFile(const char* name);

/* WHO MAY OPEN ONE, asked two ways, and both of them CardGrant::mayPlay().
 *
 * mayRun(): whether the active player may open this app -- true for anything
 * that runs no .wasm, and for one that does, by the game it would run: a
 * shelf entry's own, or for the console's "wasm" entry the file `chosen`
 * (WasmApp::chosen()). For an entry in hand, now: BrainoApp::launch() and
 * openApp().
 *
 * mayRunFile(): the same by the game's file. It is what is asked about a game
 * that is already open, and by the serial console before anything is changed:
 * sync() rewrites the shelf in place, so an entry kept from before may be
 * another game's by now, or nobody's, and a name is not. A game the shelf
 * does not hold is nobody's but the administrator's. */
bool mayRun(Board& board, const AppDefinition& app, const char* chosen);
bool mayRunFile(Board& board, const char* name);
/* The same rule for a shelf entry's tile (AppDefinition::visible()). */
bool givenTo(Board& board, const AppDefinition& entry);

/* THE FILE AN APPROVAL COVERS (CardGrant::Approvals). The approvals are
 * one console blob, read only when something they depend on moves --
 * never per frame -- and each game on the shelf keeps the answer for its
 * file here: whether a player given it may have it. */
constexpr const char* APPROVALS_KEY = "cardok";
void loadApprovals(Board& board, CardGrant::Approvals& out);
/* Whether the storage took them; if not, it still holds the ones before. */
bool storeApprovals(Board& board, const CardGrant::Approvals& approvals);
/* The shelf as CardGrant::settleShelf() takes it, `cards` having room for
 * MAX; how many there are. And its answers, kept with each game. sync()
 * keeps them for a game whose file is the same as before; a new game, or a
 * changed file, holds nothing until the runtime has settled it, which it
 * does in the frame that synced (AppRuntimeWasm.cpp). */
uint8_t toSettle(CardGrant::Card* cards);
/* What that changed on a screen that is up: which games wait for the
 * administrator (Expansions says so), or what a row of a list stands for. */
enum class Changed : uint8_t { Nothing, Waiting, Rows };
Changed settled(const CardGrant::Card* cards, uint8_t n, const CardGrant::Settled& done);
/* Whether the administrator may give it: its listing was taken, its file
 * hashed and its name its own. A game that only needs what this console
 * lacks may be given. A player's games list offers no other. */
bool givable(const AppDefinition& app);
uint8_t givableCount();
const AppDefinition& givableAt(uint8_t i);
/* Whether there is room to give it, as the shelf was last settled
 * (CardGrant::roomFor()): Yes for anything that is no game from a card. Asked
 * before a tick is made: by a screen through GameHost::mayGive(), and by the
 * console's `game`. And why not, in English, for the log and that console. */
CardGrant::Room roomFor(const AppDefinition& app);
const char* whyNoRoom(CardGrant::Room room);
/* Who signed it (CardSign.h), and so whether a tick gives it now or the
 * administrator is asked first: CardGrant::giving(), Yes for anything that is
 * no game from a card. askAbout() notes the game and its file as the one being
 * asked about; stillAbout() is whether the file here is still that one. */
CardSign::Mark markOf(const AppDefinition& app);
Giving giving(const AppDefinition& app, const CardGrant::Told& told);
void askAbout(const AppDefinition& app, CardGrant::Told& told);
bool stillAbout(const AppDefinition& app, const CardGrant::Told& told);
/* For the administrator's Expansions: a game with no approval that holds
 * -- one nobody was given, or whose file changed since -- waits for the
 * administrator. */
bool waiting(const AppDefinition& app);
/* The file just read for <name> (WasmApp::load()), against the approval:
 * true for the administrator, who may play anything; for anybody else only
 * if it is the file the shelf holds, given to them and approved. */
bool fileGiven(Board& board, const char* name, const uint8_t* hash);

}  // namespace WasmShelf

#endif  // GUME_CARD_GAMES
