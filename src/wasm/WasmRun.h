// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the WebAssembly spike's screen and its host functions share: the one
 * run in progress, its measurements and its log. Internal to src/wasm/ --
 * WasmApp.cpp loads and runs an app, WasmDraw.cpp is the drawing, input and
 * log half of the host API. SPIKE (GUME_CARD_GAMES only). */

#pragma once

#if GUME_CARD_GAMES

#include <stddef.h>
#include <stdint.h>

#include "hal/TouchTypes.h"
#include "wasm/CardBudget.h"
#include "wasm/CardSaves.h"
#include "wasm/CardSeats.h"
#include "wasm/WasmNotes.h"
#include "wasm/WasmPicture.h"

namespace Ui {
class Renderer;
}

namespace Vm {
struct Album;
}

namespace WasmRun {

/* Why the console ended a game that had not finished a call: it took longer
 * than one call may (WasmGuard.h), or went deeper than its stack
 * (WasmDepth.h). Or never began one: there is not the memory for it
 * (WasmBudget.h). */
enum class Ended : uint8_t { No, TooLong, TooDeep, TooBig };

/* What a game has on the air, which goes when it does. Nothing also after
 * near_stop_later(): the nearby service takes that one down itself. */
enum class Air : uint8_t { Nothing, Invitation, Move, Ending };

/* THE ROOM: everything the console holds for the card game that is open. It
 * is made new, whole, by WasmApp::close(), the one way any run ends, so what
 * is added here cannot be forgotten there. What a game leaves outside it goes
 * in the same step: its memory and the interpreter (WasmApp.cpp), the
 * folder (WasmFiles::opening()), the station (WifiAway.h), what it had on the
 * air and the calls' own working place (closeCalls()).
 *
 * WHAT THE CONSOLE ITSELF MAY KEEP OF A CARD GAME, in its own storage, and
 * all of it is written by the runtime and never while a call is made:
 *   - the administrator's approvals: a game's id and its file's hash, 32 at
 *     the most (CardGrant.h);
 *   - the tick in a player's games list;
 *   - the number drawn for a player that names their save files
 *     (Board::playerCardId()).
 * Nothing else. test/host/card_room_test.cpp and wasm/sandbox/room.py hold it. */
struct Container {
    bool opened = false;      // from load() to close(), whether it started or not
    bool ok = false;
    char error[96] = "";
    /* Said in place of `error` to a player, where the reason is the
     * administrator's alone (CardSign.h); nullptr as a rule. */
    const char* plainly = nullptr;
    CardSaves::Slots slots;   // what could not be read, and so is not written
    CardSaves::Best best;     // the player's, held until it is on the card
    bool homePending = false;   // go_home(), done between frames
    bool leaving = false;       // in its leave(): it draws nothing any more
    bool cardGone = false;      // its card was taken out: there is no goodbye
    Ended ended = Ended::No;    // stopped where it stood: the game is over
    /* A game in a folder keeps what it stores in that folder's saves/, not
     * on the console: it comes with its data and leaves with it. These say
     * whose files they are (CardGame::saveName()). A game that is not in a
     * folder -- a bare file, on a bench -- keeps nothing at all: no card
     * game ever writes to the console's own storage. */
    bool cardKept = false;
    bool guest = false;
    Vm::Album* album = nullptr;   // its pictures; null for a wasm game, which has none
    uint8_t files = 0;     // its data files, each checked as it opened (CardFiles.h)
    bool saidNoFiles = false;   // asked for one with none named: said once in the log
    uint16_t player = 0;   // Board::playerCardId(); 0 for Guest
    char device[20] = "";

    /* An app draws on the PANEL, at its own pixels, not on the games' scaled
     * 320x240 canvas: a fill through the canvas is scaled and a blit is not,
     * so on the 4-inch board the two would disagree about every size. */
    Ui::Renderer* gfx = nullptr;               // the physical renderer
    int16_t ox = 0, oy = 0, aw = 0, ah = 0;   // the app's area, in panel pixels
    float sx = 1, sy = 1, cx0 = 0, cy0 = 0;   // canvas -> panel, for the touch
    WasmPicture::Watch picture;   // is it all there after a wake?
    TouchPoint touch;
    uint16_t keys = 0;

    uint32_t totalFrames = 0;
    uint32_t startedMs = 0;   // 0 until it has: for the console
    uint32_t openedMs = 0;    // what the game's own time is counted from
    uint32_t heapAfterLoad = 0;
    uint32_t nativeStack = 0;   // what WasmStack::reserve() took

    bool nearby = false;      // its listing says it plays with consoles nearby
    CardSeats::Table seats;   // who they are, which the game is not told
    CardBudget::Used used;
    uint32_t said = 0;        // the move on the air, if it is one
    Air air = Air::Nothing;

    Notes notes;   // nothing at all but on a bench
};

extern Container run;
extern const char* appName;

/* A line for the serial port and, on a bench, the app's log file, stamped
 * with millis(). */
void logLine(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
/* The run's last line, which may use the room kept back for it. */
void lastLine(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

/* Work on the card for a host function: on the console's stack, and not
 * charged to the game's three seconds (WasmGuard.h, CARD_WAIT_MS). */
void cardWork(void (*fn)());

/* The player's best score at this game (CardSaves.h): read before the game
 * takes its memory, and written, if it is not on the card yet, once the game
 * has given it back. */
void readBest();
/* And which console its saved game is with (CardSeats.h). */
void readTable();
/* Words in the game's area, in font 1 or 2; on nothing with `bg` below 0. */
void write(const char* words, int32_t x, int32_t y, int32_t font, int32_t fg, int32_t bg);
/* A game's run is over: what it put on the air comes down. */
void closeCalls();
void writeBest();

/* FNV-1a of an app's file name, folded to 16 bits. */
uint16_t appKeyOf(const char* name);
/* The game byte it is known by on the air: 0xC0..0xFE. */
uint8_t gameIndexOf(const char* name);

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
