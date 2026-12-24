// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The console's three tries at a PIN (src/engine/PinTries.h) and the code a
 * phone types before its remote is taken (host/src/PhonePairing.h). Both are
 * pure, so they are built as they are:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc -Ihost/src test/host/phone_pairing_test.cpp -o phone_pairing_test && ./phone_pairing_test
 */

#include "PhonePairing.h"
#include "engine/PinTries.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                \
        }                                                              \
    } while (0)

static void threeWrongThenWait() {
    PinTries t;
    const uint32_t now = 1000;
    CHECK(!t.waiting(now));
    CHECK(!t.wrong(now));
    CHECK(!t.wrong(now));
    CHECK(t.wrongSoFar() == 2);
    CHECK(t.wrong(now));   // the third starts the wait
    CHECK(t.waiting(now));
    CHECK(t.secondsLeft(now) == 30);
    CHECK(t.secondsLeft(now + 29001) == 1);
    CHECK(t.waiting(now + PinTries::WAIT_MS - 1));
    CHECK(!t.waiting(now + PinTries::WAIT_MS));
    CHECK(t.secondsLeft(now + PinTries::WAIT_MS) == 0);
    CHECK(t.wrongSoFar() == 0);   // a fresh three after the wait
}

static void rightClearsTheCount() {
    PinTries t;
    t.wrong(5);
    t.wrong(5);
    t.right();
    CHECK(t.wrongSoFar() == 0);
    CHECK(!t.wrong(6));
    CHECK(!t.wrong(6));
    CHECK(t.wrong(6));
}

static void waitAcrossTheClockWrapping() {
    PinTries t;
    const uint32_t now = 0xFFFFF000u;   // 4 seconds before millis() wraps
    t.wrong(now);
    t.wrong(now);
    t.wrong(now);
    CHECK(t.waiting(now + 10000u));     // wrapped past zero, still waiting
    CHECK(!t.waiting(now + PinTries::WAIT_MS));
}

/* It came back: 25 days after a wait was over, the clock had gone half way
 * round and the wait's end looked like a time still to come. */
static void aFinishedWaitStaysFinished() {
    const uint32_t day = 24u * 60u * 60u * 1000u;
    PinTries asked;   // as the console asks it: once a loop
    for (int i = 0; i < 3; ++i) asked.wrong(1000);
    CHECK(asked.waiting(1000 + PinTries::WAIT_MS - 1));
    CHECK(!asked.waiting(1000 + PinTries::WAIT_MS));
    PinTries left;   // and with nobody asking in between
    for (int i = 0; i < 3; ++i) left.wrong(1000);
    for (uint32_t d = 1; d < 100; ++d) {
        const uint32_t now = 1000 + d * day;   // round the clock twice
        CHECK(!asked.waiting(now));
        CHECK(asked.secondsLeft(now) == 0);
        PinTries fresh = left;
        CHECK(!fresh.waiting(now));
    }
    /* Three more wrong ones start another. */
    for (int i = 0; i < 3; ++i) asked.wrong(26 * day);
    CHECK(asked.waiting(26 * day));
    CHECK(!asked.waiting(26 * day + PinTries::WAIT_MS));
}

/* The phones' page is told the seconds left on a clock read at the frame
 * before the one that judged the third try. That must not end the wait. */
static void aClockReadAMomentBeforeDoesNotEndIt() {
    PinTries t;
    for (int i = 0; i < 3; ++i) t.wrong(5000);
    CHECK(t.waiting(4980));
    CHECK(t.secondsLeft(4980) == 30);
    CHECK(t.waiting(5000));
    CHECK(t.secondsLeft(5001) == 30);
    PinTries wrapped;
    for (int i = 0; i < 3; ++i) wrapped.wrong(7);
    CHECK(wrapped.waiting(0xFFFFFFF0u));
    CHECK(wrapped.waiting(8));
}

static void codeTextIsFourDigits() {
    PhonePairing p;
    char text[8];
    p.renew(42);
    p.codeText(text, sizeof text);
    CHECK(std::strcmp(text, "0042") == 0);
    p.renew(123456789u);   // only the last four digits
    p.codeText(text, sizeof text);
    CHECK(std::strcmp(text, "6789") == 0);
    char small[3] = "xx";
    p.codeText(small, sizeof small);
    CHECK(small[0] == '\0');
}

static void pairingAndKeys() {
    PhonePairing p;
    p.renew(4711);
    uint64_t key = 99;
    CHECK(p.tryCode("4711", 0, 0xABCDEFull, key) == PhonePairing::Result::Paired);
    CHECK(key == 0xABCDEFull);
    CHECK(p.knows(0xABCDEFull));
    CHECK(!p.knows(0xABCDEEull));
    CHECK(!p.knows(0));
    /* A key of 0 would never be known again. */
    CHECK(p.tryCode("4711", 0, 0, key) == PhonePairing::Result::Paired);
    CHECK(key != 0 && p.knows(key));
    /* A new code puts every phone out. */
    p.renew(1);
    CHECK(!p.knows(0xABCDEFull));
}

static void wrongCodesWaitForEveryPhone() {
    PhonePairing p;
    p.renew(1234);
    uint64_t key = 0;
    const uint32_t now = 50000;
    CHECK(p.tryCode("0000", now, 7, key) == PhonePairing::Result::Wrong);
    CHECK(p.tryCode("1111", now, 7, key) == PhonePairing::Result::Wrong);
    CHECK(!p.waiting(now));
    CHECK(p.tryCode("2222", now, 7, key) == PhonePairing::Result::Wrong);
    CHECK(p.waiting(now));
    /* Even the right code is not looked at while the wait runs. */
    CHECK(p.tryCode("1234", now + 1000, 7, key) == PhonePairing::Result::Waiting);
    CHECK(key == 0 && !p.knows(7));
    CHECK(p.secondsLeft(now + 1000) == 29);
    CHECK(p.tryCode("1234", now + PinTries::WAIT_MS, 7, key) == PhonePairing::Result::Paired);
    CHECK(p.knows(7));
}

static void malformedIsNotCounted() {
    PhonePairing p;
    p.renew(1234);
    uint64_t key = 0;
    for (int i = 0; i < 10; ++i) {
        CHECK(p.tryCode("123", 0, 7, key) == PhonePairing::Result::Malformed);
        CHECK(p.tryCode("12345", 0, 7, key) == PhonePairing::Result::Malformed);
        CHECK(p.tryCode("12a4", 0, 7, key) == PhonePairing::Result::Malformed);
        CHECK(p.tryCode(nullptr, 0, 7, key) == PhonePairing::Result::Malformed);
    }
    CHECK(!p.waiting(0));
    CHECK(p.tryCode("1234", 0, 7, key) == PhonePairing::Result::Paired);
}

static void theOldestKeyGoesFirst() {
    PhonePairing p;
    p.renew(5555);
    uint64_t key = 0;
    for (uint64_t k = 1; k <= PhonePairing::KEYS; ++k) p.tryCode("5555", 0, k, key);
    for (uint64_t k = 1; k <= PhonePairing::KEYS; ++k) CHECK(p.knows(k));
    p.tryCode("5555", 0, 1000, key);
    CHECK(!p.knows(1));
    CHECK(p.knows(2));
    CHECK(p.knows(1000));
}

int main() {
    threeWrongThenWait();
    aFinishedWaitStaysFinished();
    aClockReadAMomentBeforeDoesNotEndIt();
    rightClearsTheCount();
    waitAcrossTheClockWrapping();
    codeTextIsFourDigits();
    pairingAndKeys();
    wrongCodesWaitForEveryPhone();
    malformedIsNotCounted();
    theOldestKeyGoesFirst();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("phone_pairing_test: all passed\n");
    return 0;
}
