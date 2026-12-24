// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a phone's press may do, asked as it lands on the panel and not when
 * its message arrived: since then a PIN pad may have opened, or a third
 * wrong PIN started the wait. The rules, and why there are any, are
 * PhoneGuard.h's.
 *
 * Every press a phone makes asks here. Its touch pad, its typing and a
 * group's answer to a quiz come through HostPhones::tap()
 * (HostPhonesPress.cpp); its OK, Back, Tab, Prev and Next, and the page an
 * arrow turns, through HostPhones::mayPress(). Home is the console's own Home
 * and always goes. */
#include "HostPhonesState.h"
#include "HostRuntime.h"
#include "PhoneGuard.h"
#include "engine/PinTries.h"

#include <Arduino.h>

#include <TFT_eSPI.h>

#include <cstdio>
#include <cstdlib>

namespace HostPhones {
namespace detail {

TFT_eSPI* screen = nullptr;
bool buttonHeld = false;

namespace {

bool pinPadWasUp = false;
/* A phone has pressed on the PIN pad that is up, so what the pad judges next
 * is counted. */
bool phoneInPin = false;

/* The middle of the screen's own Back, where a key that presses it presses,
 * and the selector on it. A few pixels either way: the middle of the word is
 * not quite the middle of its button. */
constexpr int WAY_OUT_PX = 4;
bool onWayOut(int16_t x, int16_t y) {
    int16_t bx = 0, by = 0;
    return screen && screen->backTarget(bx, by) && std::abs(x - bx) <= WAY_OUT_PX && std::abs(y - by) <= WAY_OUT_PX;
}

PhoneGuard::Press judged(bool wayOut) { return PhoneGuard::judge(HostRuntime::pinPadUp(), pinWaiting(), wayOut); }

}   // namespace

/* Three wrong PINs, and the wait is running: on the firmware's clock, which
 * the serial console's unlock counts on too (engine/PinTries.h). */
bool pinWaiting() { return PinTries::shared().waiting(millis()); }

/* Everything phones have sent that has not been pressed yet is dropped, and
 * every key and finger they hold is let go. */
void endPresses() {
    clearTyping();
    dropPresses();
    for (Phone& p : phones) releaseKeys(p);
}

/* Before a frame's messages: what they may do depends on the screen up now.
 * A pad that asks for the PIN starts with nothing typed on it by a phone,
 * and with nothing a phone sent before it was there. */
void watchScreen(TFT_eSPI* panel) {
    screen = panel;
    const bool up = HostRuntime::pinPadUp();
    if (up == pinPadWasUp) return;
    pinPadWasUp = up;
    phoneInPin = false;
    if (up) endPresses();
}

bool panelDark() { return screen && screen->asleep(); }

bool mayType() { return judged(false) != PhoneGuard::Press::Refuse; }

/* The quiz a buzzer round is played over, read off the screen now. That it
 * is a quiz and not a menu is the runtime's word, not the picture's. */
bool quizNow() {
    const bool four = screen && readGrid(screen, grid);
    return PhoneGuard::quizUp(HostRuntime::gameUp(), four);
}

bool answerMayLand(uint32_t now) { return PhoneGuard::answerLands(quizNow(), coveredAt(now)); }

}   // namespace detail

using namespace detail;

bool mayPress(uint32_t now, int16_t x, int16_t y) {
    if (coveredAt(now) || buttonHeld) return true;   // not the screen's press: claims() takes it
    const PhoneGuard::Press press = judged(onWayOut(x, y));
    if (press == PhoneGuard::Press::TakeAsTyped) phoneInPin = true;
    return press != PhoneGuard::Press::Refuse;
}

void pinJudged(bool right) {
    if (!on) return;
    /* What is still on its way was sent before this was judged. */
    endPresses();
    if (!phoneInPin) return;   // the glass: whoever holds the console
    phoneInPin = false;
    PinTries& tries = PinTries::shared();
    if (right) {
        tries.right();
    } else if (tries.wrong(millis())) {
        std::printf("[phones] three wrong PINs from phones: no PIN is taken for 30 seconds\n");
        std::fflush(stdout);
    }
    sendState();
}

}   // namespace HostPhones
