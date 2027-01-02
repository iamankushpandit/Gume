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

#include "wasm3.h"

#include "hal/TouchTypes.h"
#include "wasm/CardBench.h"
#include "wasm/CardSaves.h"
#include "wasm/WasmLog.h"
#include "wasm/WasmPicture.h"

class AppContext;

namespace Ui {
class Renderer;
}

namespace WasmRun {

/* The log's buffer (WasmLog.h). A bench's: the DRAM segment had about
 * 1.5 KB to spare; the nearby calls took some, and the link failed by 80
 * bytes until this gave back 128; the Apps list then took 150 more, and this
 * gave back 256 again. A product keeps no log file, so it has one byte. */
constexpr size_t LOG_CAP = CardBench::keepsLog() ? 576 : 1;

struct Mark {
    char name[20];
    uint32_t startMs;
    uint32_t frames;
    uint64_t sumFrameUs;      // the frame() call: wasm and the drawing it asked for
    uint32_t maxFrameUs;
    uint64_t sumNativeUs;     // of which inside host drawing calls
    uint64_t sumIntervalUs;   // frame start to frame start: what the player sees
    uint32_t maxIntervalUs;
    uint32_t intervals;
    uint64_t calls;
};

/* Why the console ended a game that had not finished a call: it took longer
 * than one call may (WasmGuard.h), or went deeper than its stack
 * (WasmDepth.h). Or never began one: there is not the memory for it
 * (WasmBudget.h). */
enum class Ended : uint8_t { No, TooLong, TooDeep, TooBig };

struct Run {
    bool ok = false;
    char error[96] = "";
    /* Said in place of `error` to a player, where the reason is the
     * administrator's alone (CardSign.h); nullptr as a rule. */
    const char* plainly = nullptr;
    CardSaves::Slots slots;   // what could not be read, and so is not written
    CardSaves::Best best;     // the player's, held until it is on the card
    IM3Environment env = nullptr;
    IM3Runtime rt = nullptr;
    IM3Module mod = nullptr;
    IM3Function fnFrame = nullptr;
    IM3Function fnRedraw = nullptr;   // null when the game does not export it
    uint8_t* image = nullptr;
    /* The console, as any game is given it. */
    AppContext* host = nullptr;
    bool homePending = false;   // go_home(), done between frames
    Ended ended = Ended::No;    // stopped where it stood: the game is over
    /* A game in a folder keeps what it stores in that folder's saves/, not
     * on the console: it comes with its data and leaves with it. These say
     * whose files they are (CardGame::saveName()). A game that is not in a
     * folder -- a bare file, on a bench -- keeps nothing at all: no card
     * game ever writes to the console's own storage. */
    bool cardKept = false;
    bool guest = false;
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

    uint32_t nativeUs = 0;    // this frame's
    uint32_t calls = 0;
    uint32_t lastStartUs = 0;
    bool skipInterval = true;
    Mark mark{};
    bool haveMark = false;
    uint32_t totalFrames = 0;
    uint32_t startedMs = 0;
    uint32_t heapAfterLoad = 0;
    uint32_t nativeStack = 0;   // what WasmStack::reserve() took

    /* What the app asked to log or mark during a call, done once the call
     * has returned: formatting a line (floats in particular) takes KBs of
     * stack, and inside a call it lands on top of every interpreter frame.
     * Formatting a mark's line inside the first frame overflowed a 10 KB
     * native stack that init() had run on comfortably. */
    char appLog[64];
    int16_t appLogLen = -1;
    char nextMark[sizeof(Mark::name)];
    bool markPending = false;

    WasmLog::Book<LOG_CAP> log;
};

extern Run run;
extern const char* appName;

/* A line for the serial port and, on a bench, the app's log file, stamped
 * with millis(). */
void logLine(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
/* The current workload's figures, as one log line. */
void closeMark();
/* Carry out what the last call into the app asked for (see Run::appLog). */
void settleRequests();

/* Work on the card for a host function: on the console's stack, and not
 * charged to the game's three seconds (WasmGuard.h, CARD_WAIT_MS). */
void cardWork(void (*fn)());

/* The player's best score at this game (CardSaves.h): read before the game
 * takes its memory, and written, if it is not on the card yet, once the game
 * has given it back. */
void readBest();
void writeBest();

/* One host function, as m3_LinkRawFunction() takes it. */
struct Link {
    const char* name;
    const char* sig;
    M3RawCall fn;
};

/* The drawing, input, time and log functions (WasmDraw.cpp). */
extern const Link DRAW_LINKS[];
extern const size_t DRAW_LINK_COUNT;

/* Storage, sound, the light and nearby play (WasmPlay.cpp): what the
 * console's own games are given through AppContext, in the same shapes. */
extern const Link PLAY_LINKS[];
extern const size_t PLAY_LINK_COUNT;

/* FNV-1a of an app's file name, folded to 16 bits. */
uint16_t appKeyOf(const char* name);
/* The game byte it is known by on the air: 0xC0..0xFE. */
uint8_t gameIndexOf(const char* name);

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
