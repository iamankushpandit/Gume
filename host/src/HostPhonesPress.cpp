// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What phones type, answer and touch, as presses the firmware is sure to see;
 * see HostPhones.h.
 *
 * The firmware reads the touch once a frame. These presses used to be held by
 * the clock: a typed key for 150 ms with 120 ms up after it, an answer for
 * 150 ms, a finger on the touch pad for as long as the phone said it was
 * there. A console whose frames were longer saw two letters as one press, so
 * a name or a PIN came out short, and could miss an answer or a quick tap
 * altogether. So each goes down as a frame begins, and comes up only once
 * whole frames have seen it (HostFrameTaps.h).
 *
 * They take turns, because two presses at once are one touch to the firmware:
 * with each other, and with the console's keys (HostInput::frameBegins()). A
 * phone never holds those up for longer than the press it already has down. A
 * finger resting on the pad is let go for them.
 *
 * Whether a press may be made is asked as it lands (HostPhonesGuard.cpp), and
 * one that is refused is let go for good: taken up again a moment later, it
 * would be a second press, on whatever had come up by then. */
#include "HostPhonesState.h"

#include "HostFrameTaps.h"
#include "HostPhones.h"

namespace HostPhones {
namespace detail {

namespace {

/* A typed key's times. The gap is there for the screen to redraw: a page key
 * changes what every other key says, and the next is found by its words. */
constexpr uint32_t KEY_DOWN_MS = 150;
constexpr uint32_t KEY_UP_MS = 120;

/* Typed keys and answers, one after another. Only an answer ever waits here:
 * a key is looked for once nothing else is down (typeNext()). */
HostFrameTaps::Taps presses(KEY_DOWN_MS, KEY_UP_MS);
/* An answer has no place until it lands, when the four are read off the
 * screen. Until then it is x, 0 to 3, on this row. */
constexpr int16_t ANSWER_ROW = -1;

HostFrameTaps::Finger finger;   // on a phone's touch pad

int16_t middle(int16_t a, int16_t b) { return static_cast<int16_t>((a + b) / 2); }

/* Where a press that is down is, and whether it may be there. */
bool lands(uint32_t now, bool& answer, int16_t& x, int16_t& y) {
    answer = y == ANSWER_ROW;
    if (answer) {
        if (!answerMayLand(now)) return false;   // which reads the four
        const Box& b = grid[x];
        x = middle(b.x0, b.x1);
        y = middle(b.y0, b.y1);
    }
    return mayPress(now, x, y);
}

}   // namespace

void pressAt(int16_t x, int16_t y) { presses.push(x, y); }

void pressAnswer(int which) { presses.push(static_cast<int16_t>(which), ANSWER_ROW); }

/* 0 to 1000 (PhoneGuard::read()) is the whole of the screen. */
void touch(bool down, int x1000, int y1000) {
    if (!down) {
        finger.lift();
        return;
    }
    int w = 0, h = 0;
    panelSize(w, h);
    finger.at(static_cast<int16_t>(x1000 * (w - 1) / 1000), static_cast<int16_t>(y1000 * (h - 1) / 1000));
}

void dropPresses() {
    presses.drop();
    finger.drop();
}

}   // namespace detail

using namespace detail;

bool frameBegins(uint32_t now, bool consoleBusy) {
    if (!on) return false;
    if (consoleBusy && finger.held()) finger.drop();
    presses.frameBegins(now, 0, false);   // one that is down has had another frame
    finger.frameBegins(!consoleBusy && !presses.running());
    if (!consoleBusy && !presses.running() && !finger.running()) {
        /* An answer is to the question that was up: not once the rest after
         * its round is over, and another may be. */
        if (phase != Phase::Answered) presses.drop();
        if (presses.waiting() == 0) typeNext();
        presses.frameBegins(now);
    }
    return presses.running() || finger.running();
}

bool padFinger(int16_t& x, int16_t& y) { return finger.down(x, y); }

bool tap(uint32_t now, int16_t& x, int16_t& y) {
    if (!finger.down(x, y) && !presses.down(x, y)) return false;
    bool answer = false;
    if (!lands(now, answer, x, y)) {
        dropPresses();
        return false;
    }
    /* The firmware sees a touch like any other, and must not take a group's
     * answer, which needs no code, for the administrator's hand. */
    if (answer) used.answer = true;
    return true;
}

}   // namespace HostPhones
