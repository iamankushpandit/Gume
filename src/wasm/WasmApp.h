// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* A WebAssembly app as a Braino screen -- SPIKE.
 *
 * One screen runs whichever .wasm the console was asked for (`wasm <name>`
 * on the serial console; see AppRuntimeWasm.cpp), through wasm3, against
 * the host API in wasm/braino.h. It is an ordinary AppGame: the top bar,
 * Home, the lock and the frame pacing are the runtime's as on every other
 * screen, and the app draws below the bar.
 *
 * While it runs it measures itself and writes what it found to the serial
 * log and, on a bench image only (CardBench.h), to <name>.log beside the app
 * (WasmFiles.h, held to WasmLog.h's limits): the load broken into
 * its steps, what the runtime cost in heap, the linear memory, and per
 * workload the app marks, frames per second (average and minimum), frame
 * time, the share of it spent in native drawing, and the heap.
 *
 * Compiled only into an image built with GUME_CARD_GAMES (env:wasmspike,
 * or the host's -DBRAINO_CARD_GAMES=ON). */

#if GUME_CARD_GAMES

#include <stdint.h>

#include "engine/Game.h"
#include "wasm/WifiRest.h"

class WasmApp : public AppGame {
public:
    /* Which app every begin() loads: <name>.wasm in the apps folder, and
     * the most native stack to offer it (0: chosen from the free heap).
     * There is no list of apps to pick from on this screen: a game from a
     * card is opened from its own tile, and only for a player it was given
     * to (WasmShelf::mayRun(), asked by the runtime before begin()).
     *
     * This names the next game, and changes nothing about one that is open:
     * that one has its own copy of its name from begin() on. Even so it is
     * asked whether the next may be opened before it is chosen, since a game
     * waiting behind its splash is not open yet. */
    void choose(const char* name, uint32_t nativeStack = 0);
    const char* chosen() const { return name_; }
    /** The app begin() loaded: whose files it keeps, whose card is asked
     * about, and whom the runtime asks about while this screen is up. */
    const char* openName() const { return open_; }
    /** An app is loaded and being run, not an error. */
    bool running() const;
    /** Why it is not, in English; empty while it is. */
    const char* error() const;
    /** The app was stopped where it stood, at load or at play: for taking
     * longer than one call may (WasmGuard.h, LIMIT_MS), or for going deeper
     * than its stack (WasmDepth.h); or was not started, for needing more
     * memory than is free (WasmBudget.h); or asked for a piece of itself with
     * its card taken out. Answers once, then No until the
     * next time. The runtime then goes home and says why. */
    enum class Stopped : uint8_t { No, TooLong, TooDeep, TooBig, CardGone };
    Stopped takeStopped();

    const char* title() const override { return title_; }
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    void end(AppContext& host) override;
    void resume(AppContext& host, uint32_t awayMs) override;
    Keep keepsGame() const override { return Keep::No; }

private:
    void load(AppContext& host);
    void start(AppContext& host);
    void startInPieces(AppContext& host, const char* wantHash);
    void restWifi(AppContext& host);
    void wakeWifi(AppContext& host);

    char name_[32] = "";   // nothing chosen: begin() finds no file and says so
    char open_[32] = "";   // the one begin() took: name_ may move on under it
    uint32_t nativeStack_ = 0;
    char title_[40] = "Wasm";
    bool shownError_ = false;
    bool cleared_ = false;      // its area was cleared while it was being played
    bool startOver_ = false;    // it did not draw its picture again: load it afresh
    WifiRest wifi_;             // whether this screen stopped the Wi-Fi station
};

WasmApp& wasmApp();

#endif  // GUME_CARD_GAMES
