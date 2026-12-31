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
 * interpreter cannot be undone by a later question.
 *
 * Waiting for the card is not the game's time. A save returns when it is out
 * on the card, and a worn card can take seconds over one, so the time
 * between waitBegins() and waitEnds() is given back to the call -- up to
 * CARD_WAIT_MS of it in one call. Past that the waiting counts, so a game
 * that does nothing but save is stopped as well. */
namespace WasmGuard {

/* One call into a game may take this long, and no longer (the owner's
 * rule: the console must survive any card game). */
constexpr uint32_t LIMIT_MS = 3000;

/* The most waiting for the card that one call is not charged for. With
 * LIMIT_MS it bounds a call at eight seconds and the save it is in. */
constexpr uint32_t CARD_WAIT_MS = 5000;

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
        waitedMs_ = 0;
        inCall_ = true;
    }
    /* The call has returned, or been unwound. */
    void end() { inCall_ = false; }

    /* A host function starts, and ends, a piece of work on the card. */
    void waitBegins(uint32_t nowMs) { waitSinceMs_ = nowMs; }
    void waitEnds(uint32_t nowMs) {
        uint32_t waited = nowMs - waitSinceMs_;
        const uint32_t left = CARD_WAIT_MS - waitedMs_;
        if (waited > left) waited = left;
        waitedMs_ += waited;
        startedMs_ += waited;
    }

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
    uint32_t waitSinceMs_ = 0;
    uint32_t waitedMs_ = 0;   // given back to this call so far
    uint16_t asked_ = 0;
    bool stopped_ = false;
    bool inCall_ = false;
};

/* The clock of a game in pieces (vm/Rv32.h holds the limit itself): the
 * console's, with the waiting for the card taken out as Guard takes it out.
 * In microseconds, and only ever as much as was handed in: a wait counted in
 * whole milliseconds can be longer than the time that has gone by, and then
 * the clock has run backwards and the call seems to have taken an hour. */
class WaitedClock {
public:
    void begin() { waitedUs_ = 0; }
    void waited(uint32_t us) {
        const uint32_t left = CARD_WAIT_MS * 1000u - waitedUs_;
        waitedUs_ += us < left ? us : left;
    }
    uint32_t at(uint32_t nowUs) const { return nowUs - waitedUs_; }

private:
    uint32_t waitedUs_ = 0;
};

}  // namespace WasmGuard
