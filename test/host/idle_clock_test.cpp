// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* When the console goes idle, and when an administrator's session ends
 * (src/engine/IdleClock.h). The runtime asks it once a loop, so each case is
 * a console run a loop at a time, with somebody using it in one way or
 * another:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc test/host/idle_clock_test.cpp -o idle_clock_test && ./idle_clock_test
 */

#include "engine/IdleClock.h"

#include <cstdio>
#include <initializer_list>

static int failures = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                \
        }                                                              \
    } while (0)

namespace {

constexpr uint32_t LOOP_MS = 20;
constexpr uint32_t IDLE_MS = 30000;    // the shortest "Idle after" Settings offers
constexpr uint32_t SLEEP_MS = 15000;   // the shortest "Sleep after"
constexpr uint32_t LOCK_MS = 12000;    // how long the lock screen stays lit by itself

const PhoneLink::Use NOBODY{};

PhoneLink::Use room() {
    PhoneLink::Use u;
    u.room = true;
    return u;
}

PhoneLink::Use controls() {
    PhoneLink::Use u;
    u.controls = true;
    return u;
}

/* `ms` of loops with nobody touching the console, and the phones doing
 * `phones` every `every` ms. */
void run(IdleClock& c, uint32_t& now, uint32_t ms, const PhoneLink::Use& phones, uint32_t every) {
    const uint32_t from = now;
    uint32_t next = from + every;
    while (now - from < ms) {
        now += LOOP_MS;
        const bool due = now - from >= next - from;
        c.note(false, due ? phones : NOBODY, now);
        if (due) next += every;
    }
}

/* Nobody at all: idle on time, not before, and never where it is never. */
void goesIdleOnTime() {
    IdleClock c;
    c.start(1000);
    CHECK(!c.idle(1000 + IDLE_MS, IDLE_MS));
    CHECK(c.idle(1001 + IDLE_MS, IDLE_MS));
    CHECK(!c.sessionOver(1000 + IDLE_MS, IDLE_MS));
    CHECK(c.sessionOver(1001 + IDLE_MS, IDLE_MS));
    CHECK(!c.idle(1000 + 100 * IDLE_MS, 0));
    CHECK(!c.sessionOver(1000 + 100 * IDLE_MS, 0));
}

/* A touch or a key, and a paired phone's remote, are somebody at the console:
 * they hold off both. */
void controlsHoldBoth() {
    for (const bool paired : {false, true}) {
        IdleClock c;
        uint32_t now = 5000;
        c.start(now);
        for (int i = 0; i < 10; ++i) {
            now += IDLE_MS - 1000;
            CHECK(!c.idle(now, IDLE_MS));
            CHECK(!c.sessionOver(now, IDLE_MS));
            c.note(!paired, paired ? controls() : NOBODY, now);
        }
        CHECK(!c.playing(now, IDLE_MS));   // and neither is the room playing
    }
}

/* The room plays for ten minutes on phones nobody typed a code on: no saver
 * comes, and the administrator's session ends when it would have with nobody
 * there at all. */
void roomDoesNotHoldTheSession() {
    IdleClock c;
    uint32_t now = 0;
    c.start(now);
    uint32_t endedAt = 0;
    for (int i = 0; i < 300; ++i) {
        run(c, now, 2000, room(), 2000);
        CHECK(!c.idle(now, IDLE_MS));
        CHECK(c.playing(now, IDLE_MS));
        if (c.sessionOver(now, IDLE_MS)) {
            if (endedAt == 0) endedAt = now;
            c.sessionEnded(now);
        }
    }
    CHECK(endedAt > IDLE_MS && endedAt <= IDLE_MS + 2000);
}

/* Ended once, it is not ended again on the next loop, only an idle time
 * later: a first run of the setup goes on as the administrator's. */
void sessionEndsOnce() {
    IdleClock c;
    c.start(0);
    CHECK(c.sessionOver(IDLE_MS + 1, IDLE_MS));
    c.sessionEnded(IDLE_MS + 1);
    CHECK(!c.sessionOver(IDLE_MS + 21, IDLE_MS));
    CHECK(!c.sessionOver(2 * IDLE_MS + 1, IDLE_MS));
    CHECK(c.sessionOver(2 * IDLE_MS + 2, IDLE_MS));
}

/* The room stops: idle an idle time after its last move, not after the last
 * press on the console. */
void idleAfterTheRoom() {
    IdleClock c;
    uint32_t now = 0;
    c.start(now);
    run(c, now, 4 * IDLE_MS, room(), 5000);
    const uint32_t stopped = now;
    run(c, now, IDLE_MS, NOBODY, 1000);
    CHECK(!c.idle(now, IDLE_MS));
    run(c, now, 1000, NOBODY, 1000);
    CHECK(now - stopped > IDLE_MS);
    CHECK(c.idle(now, IDLE_MS));
    CHECK(!c.playing(now, IDLE_MS));
}

/* A console that went idle first, at the shortest times Settings offers. The
 * saver starts under a lobby; the room plays on, and it does not go to sleep
 * until it has been quiet for as long as a lit console would have been. */
void playOverTheSaver() {
    IdleClock c;
    uint32_t now = 0;
    c.start(now);
    run(c, now, IDLE_MS + 40, NOBODY, 1000);
    CHECK(c.idle(now, IDLE_MS));                       // the saver starts here
    CHECK(!c.playing(now, IDLE_MS + SLEEP_MS));        // and with nobody playing, sleep comes on time
    run(c, now, 3 * SLEEP_MS, room(), 4000);
    CHECK(c.playing(now, IDLE_MS + SLEEP_MS));         // no sleep over the room
    const uint32_t stopped = now;
    run(c, now, IDLE_MS + SLEEP_MS - 5000, NOBODY, 1000);
    CHECK(c.playing(now, IDLE_MS + SLEEP_MS));
    run(c, now, 6000, NOBODY, 1000);
    CHECK(now - stopped > IDLE_MS + SLEEP_MS);
    CHECK(!c.playing(now, IDLE_MS + SLEEP_MS));
}

/* The lock screen goes dark by itself after twelve seconds. A room playing
 * over it holds that off. A key pressed there does not, whoever pressed it:
 * the key has its own twelve seconds. */
void onlyPlayHoldsTheLockScreen() {
    IdleClock c;
    uint32_t now = 0;
    c.start(now);
    c.note(true, NOBODY, now);
    CHECK(!c.playing(now, IDLE_MS));
    c.note(false, controls(), now);
    CHECK(!c.playing(now, IDLE_MS));
    run(c, now, 2 * LOCK_MS, room(), 3000);
    CHECK(c.playing(now, IDLE_MS));
    /* A move and a key in one loop are both. */
    PhoneLink::Use both;
    both.room = both.controls = true;
    now += 5 * IDLE_MS;
    c.note(false, both, now);
    CHECK(c.playing(now, IDLE_MS));
    CHECK(!c.sessionOver(now, IDLE_MS));
}

/* A group's answer to a quiz is pressed as a touch. The runtime passes it as
 * no control of the console's, and the mark on it moves nothing by itself:
 * the message that asked for it has already said the room is playing. */
void anAnswerIsNotTheAdministrator() {
    IdleClock c;
    c.start(0);
    PhoneLink::Use answer;
    answer.answer = true;
    c.note(false, answer, IDLE_MS);
    CHECK(c.sessionOver(IDLE_MS + 1, IDLE_MS));
    CHECK(c.idle(IDLE_MS + 1, IDLE_MS));
}

/* Coming back to the console starts both again and forgets no play. */
void startAgain() {
    IdleClock c;
    c.start(0);
    c.note(false, room(), 1000);
    c.start(IDLE_MS);
    CHECK(!c.idle(2 * IDLE_MS, IDLE_MS));
    CHECK(!c.sessionOver(2 * IDLE_MS, IDLE_MS));
    CHECK(c.playing(1000 + IDLE_MS, IDLE_MS));
}

/* millis() starts again from nothing every 49 days: across that moment
 * nothing goes idle early, and play from before it is not play from today. */
void acrossTheWrap() {
    IdleClock c;
    uint32_t now = 0xFFFFFFFFu - 10000;
    c.start(now);
    run(c, now, 20000, room(), 1000);
    CHECK(now < 20000);   // it has wrapped
    CHECK(!c.idle(now, IDLE_MS));
    CHECK(c.playing(now, IDLE_MS));
    CHECK(!c.sessionOver(now, IDLE_MS));
    run(c, now, IDLE_MS - 20000 + 40, NOBODY, 1000);
    CHECK(c.sessionOver(now, IDLE_MS));
    CHECK(!c.idle(now, IDLE_MS));

    /* Quiet for an hour, and then a clock that has come all the way round to
     * the moment of the last move. */
    IdleClock old;
    old.start(0);
    old.note(false, room(), 500);
    old.note(false, NOBODY, 500 + 60u * 60u * 1000u);
    CHECK(old.playing(500 + 60u * 60u * 1000u, 60u * 60u * 1000u));
    old.note(false, NOBODY, 501 + 60u * 60u * 1000u);
    CHECK(!old.playing(501, IDLE_MS));
}

}   // namespace

int main() {
    goesIdleOnTime();
    controlsHoldBoth();
    roomDoesNotHoldTheSession();
    sessionEndsOnce();
    idleAfterTheRoom();
    playOverTheSaver();
    onlyPlayHoldsTheLockScreen();
    anAnswerIsNotTheAdministrator();
    startAgain();
    acrossTheWrap();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("idle_clock_test: all passed\n");
    return 0;
}
