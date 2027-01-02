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

/* How much a card game may ask for, beside what each thing is.
 *
 * What is counted is here, and a request over its budget does nothing and
 * the game goes on: it is never ended for one. What is not counted is held
 * where it is done, and docs/CARD-GAME-CALLS.md has both in one table:
 *
 *   a call into the game     three seconds, or it is ended  (WasmGuard.h)
 *   waiting for the card     five seconds of a call, then its own three
 *   one call that paints     about four times its area      (WasmClip.h)
 *   a slot it keeps          512 bytes, five of them        (WasmPlay.cpp)
 *   a line for a bench's log four a second                  (WasmLog.h)
 *
 * Pure C++, no Arduino: tested by test/host/card_seats_test.cpp. */
namespace CardBudget {

enum What : uint8_t {
    Cue,     // sounds: as many as an ear tells apart
    Light,   // the light: never a strobe
    Move,    // what it puts on the air: an invitation, a move, an ending
    WHATS
};

struct Row {
    uint16_t window;   // the window in ms / 16
    uint8_t most;
};
constexpr Row ROWS[WHATS] = {
    {1000 / 16, 16},
    {352 / 16, 1},      // three a second is what is safe to flash at: one in 334 ms, counted in 16s
    {60000 / 16, 120},
};

class Used {
public:
    /* Whether one more may be had now; it is counted if so. */
    bool take(What what, uint32_t nowMs) {
        One& u = one_[what];
        const uint16_t now = static_cast<uint16_t>(nowMs / 16);
        if (u.used == 0 || static_cast<uint16_t>(now - u.since) >= ROWS[what].window) {
            u.since = now;
            u.used = 0;
        }
        if (u.used >= ROWS[what].most) return false;
        ++u.used;
        return true;
    }

private:
    struct One {
        uint16_t since = 0;
        uint8_t used = 0;
    };
    One one_[WHATS];
};
static_assert(sizeof(Used) <= 16, "a few counters");

}  // namespace CardBudget
