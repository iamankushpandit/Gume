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

/* WHICH HAND TRACES, AND WHEN THE BUTTONS SLEEP (issue 388).
 *
 * A finger on a small panel covers where to go next, and the hand behind it
 * covers its own side of the screen. So each player says once which hand they
 * use; LetterTracerLayout.h puts a small copy of the letter where that hand
 * is not and every button where it is, and a hand resting on those buttons
 * must not press one.
 *
 * Pure C++: test/host/tracing_hand_test.cpp compiles it. */
namespace TracingHand {

/* Both is for a player who changes hands and for two who share: a copy on
 * each side while somebody traces. The numbers are stored. */
enum class Hand : uint8_t { Ask = 0, Left = 1, Right = 2, Both = 3 };

/* One answer for Trace and Cursive: a player's key, never a game's own. */
constexpr char KEY[] = "trace_hand";

constexpr Hand fromStored(uint32_t kept) {
    return kept >= 1 && kept <= 3 ? static_cast<Hand>(kept) : Hand::Ask;
}

/* The question's cards, in the order they stand. */
constexpr Hand CARDS[3] = {Hand::Left, Hand::Right, Hand::Both};

/* A resistive panel loses the finger for a moment in the middle of a stroke:
 * the buttons answer again only when it has been gone this long. */
constexpr uint32_t LINGER_MS = 500;
/* Shorter than this is a tap, not a stroke -- the d-pad's OK is one -- and
 * puts nothing to sleep, unless it has reached the third dot: a tap on one
 * dot is near enough to the next to reach that one too. */
constexpr uint32_t TAP_MS = 150;
constexpr uint8_t STROKE_DOTS = 3;

/* Whether somebody is tracing: from a stroke that began on the letter, or
 * has reached its third dot, until LINGER_MS after the finger has gone,
 * wherever on the glass it went meanwhile. */
class Tracing {
public:
    void reset() { *this = Tracing(); }

    /* Once a frame: whether the glass is touched, and whether on the letter. */
    void touch(bool down, bool onLetter, uint32_t now) {
        if (!down) {
            held_ = false;
            return;
        }
        if (!held_) {
            if (!onLetter) return;
            held_ = true;
            from_ = now;
            dots_ = 0;
        }
        if (now - from_ >= TAP_MS || dots_ >= STROKE_DOTS || active(now)) mark(now);
    }
    /* A dot was reached by the finger that is down. */
    void claimed(uint32_t now) {
        if (dots_ < STROKE_DOTS) ++dots_;
        if (held_ && dots_ >= STROKE_DOTS) mark(now);
    }
    bool active(uint32_t now) const { return traced_ && now - last_ < LINGER_MS; }

private:
    void mark(uint32_t now) {
        traced_ = true;
        last_ = now;
    }
    bool held_ = false;
    bool traced_ = false;
    uint8_t dots_ = 0;
    uint32_t from_ = 0;
    uint32_t last_ = 0;
};

}   // namespace TracingHand
