// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The limit on one call into a game from a card, as arithmetic: when to read
 * the clock, and when the call has had its time. Pure and header-only, with
 * the time handed in, so test/host/wasm_guard_test.cpp compiles it as it is.
 * WasmApp.cpp holds one and answers wasm3 with it.
 *
 * A call is anything that runs the game's own code: its init() or one
 * frame(), and while loading, its init expressions and its start function.
 * wasm3 asks yield() before every call the game makes, at every branch back
 * to the top of a loop, and at every memory.copy and memory.fill, once more
 * for each kilobyte moved (tools/wasm3_patch.py); every host function asks
 * hostCall(). Once a call has run past LIMIT_MS both answer "stop" and keep
 * answering it until the next begin(), so the trap that unwinds the
 * interpreter cannot be undone by a later question. */
namespace WasmGuard {

/* One call into a game may take this long, and no longer (the owner's
 * rule: the console must survive any card game). */
constexpr uint32_t LIMIT_MS = 3000;

/* yield() reads the clock once in this many questions: it is asked at every
 * loop's back edge, the game's hottest path. A power of two.
 *
 * That is only safe while little can happen between two questions, which is
 * why a big copy asks many: 256 questions are at most 256 KB moved, and the
 * steps of 256 turns of a loop's body otherwise. A new way for one step of a
 * game to take long needs questions of its own. */
constexpr uint16_t YIELDS_PER_LOOK = 256;

class Guard {
public:
    /* A call begins at `nowMs`. */
    void begin(uint32_t nowMs) {
        startedMs_ = nowMs;
        stopped_ = false;
        asked_ = 0;
        inCall_ = true;
    }
    /* The call has returned, or been unwound. */
    void end() { inCall_ = false; }

    /* wasm3's question at a call, a loop's back edge or a copy. `clock` is read only
     * when it is time to look, so the common answer costs a counter. */
    template <typename Clock>
    bool yield(Clock clock) {
        if (!inCall_) return false;
        if (stopped_) return true;
        if ((++asked_ & (YIELDS_PER_LOOK - 1)) != 0) return false;
        return overAt(clock());
    }

    /* A host function's question, before it does anything: the clock is
     * read every time, since a host call is rare beside a loop's turn. */
    bool hostCall(uint32_t nowMs) {
        if (!inCall_) return false;
        if (stopped_) return true;
        return overAt(nowMs);
    }

    /* The call was stopped for taking too long. Still true after end(),
     * until the next begin(). */
    bool stopped() const { return stopped_; }
    bool inCall() const { return inCall_; }

private:
    bool overAt(uint32_t nowMs) {
        if (nowMs - startedMs_ <= LIMIT_MS) return false;   // wraps safely
        stopped_ = true;
        return true;
    }

    uint32_t startedMs_ = 0;
    uint16_t asked_ = 0;
    bool stopped_ = false;
    bool inCall_ = false;
};

}  // namespace WasmGuard
