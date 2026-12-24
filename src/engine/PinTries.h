// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * Three wrong in a row, then a wait: the one limit on guessing a secret
 * from somewhere other than the console's own glass.
 *
 * The serial console's `unlock` has held the administrator's PIN to it since
 * the console was written (AppRuntimeConsole.cpp). Phones on the console's
 * network are held to the same rule (the owner's decision, 2026-12-22): a
 * phone that can press the PIN pad's keys could otherwise try all ten
 * thousand PINs in an evening, and the default PIN is 0000. So both routes
 * count against ONE counter, shared(): three wrong from phones keeps the
 * cable waiting too, and the other way round, and a guesser gains nothing
 * by switching between them. The pad on the glass is not counted -- whoever
 * is holding the console is not the one this guards against, and a young
 * player mistyping must not lock the administrator out.
 *
 * The phones' pairing code (host/src/PhonePairing.h) is guarded by another
 * instance of the same rule.
 *
 * Pure, and every time is passed in: millis() on the device and the host
 * alike, which starts again from nothing every 49 days.
 * test/host/phone_pairing_test.cpp.
 */

#include <stdint.h>

class PinTries {
public:
    static constexpr uint8_t TRIES = 3;
    static constexpr uint32_t WAIT_MS = 30000;

    /* Whether a try must wait just now. A wait that is over is let go the
     * first time anybody asks after it: kept as a time to compare with, it
     * came back 25 days later, when the clock had gone half way round. The
     * runtime asks once a loop (BrainoApp::tickSerialQuery()), so somebody
     * always has. */
    bool waiting(uint32_t now) const {
        if (waiting_ && !within(now)) waiting_ = false;
        return waiting_;
    }

    /* Whole seconds of the wait left, rounded up; 0 when there is none. */
    uint32_t secondsLeft(uint32_t now) const {
        if (!waiting(now)) return 0;
        const uint32_t gone = now - began_;
        return ((gone < WAIT_MS ? WAIT_MS - gone : WAIT_MS) + 999u) / 1000u;
    }

    /* A wrong try. True when it began the wait. A try made while waiting
     * is not judged at all, so it is never counted here. */
    bool wrong(uint32_t now) {
        if (++wrong_ < TRIES) return false;
        wrong_ = 0;
        waiting_ = true;
        began_ = now;
        return true;
    }

    /* A right try: the count starts again. */
    void right() { wrong_ = 0; }

    uint8_t wrongSoFar() const { return wrong_; }

    /* The administrator's PIN from anywhere but the glass: the serial
     * console and phones. One instance for the whole program. */
    static PinTries& shared() {
        static PinTries tries;
        return tries;
    }

private:
    /* In the wait, or a moment before it began: a caller may have read the
     * clock before the third try was judged, and must not end the wait. */
    bool within(uint32_t now) const { return now - began_ < WAIT_MS || began_ - now < WAIT_MS; }

    uint8_t wrong_ = 0;
    mutable bool waiting_ = false;
    uint32_t began_ = 0;
};
