// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of src/engine/SetupFlow.h: the first-time setup's questions.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/setup_flow_test.cpp -o setup_flow_test && ./setup_flow_test
//
// Next and Back walk the same steps in opposite directions; a step that has
// nothing to ask on this console is never landed on; a power cut resumes at
// the step it happened on; a console that already had players is offered the
// tour and never asked; and the stored numbers do not move.

#include "engine/SetupFlow.h"

#include <cstdio>

using namespace SetupFlow;

static int failures = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            ++failures;                                          \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);     \
            std::printf(__VA_ARGS__);                            \
            std::printf("\n");                                   \
        }                                                        \
    } while (0)

static int num(Step s) { return static_cast<int>(s); }

static Facts factsFrom(int bits) {
    Facts f;
    f.languages = (bits & 1) != 0;
    f.network = (bits & 2) != 0;
    f.sound = (bits & 4) != 0;
    return f;
}

static void testWalk() {
    for (int bits = 0; bits < 8; ++bits) {
        const Facts f = factsFrom(bits);
        const uint8_t total = count(f);
        CHECK(total == STEP_COUNT - 3 + (f.languages ? 1 : 0) + (f.network ? 1 : 0) + (f.sound ? 1 : 0),
              "facts %d ask %u steps", bits, total);
        Step s = first(f);
        CHECK(s == (f.languages ? Step::Language : Step::Welcome), "facts %d begin at %d", bits, num(s));
        uint8_t walked = 1;
        while (s != Step::Finish && walked <= STEP_COUNT) {
            CHECK(asked(s, f), "facts %d landed on step %d, which is not asked", bits, num(s));
            CHECK(position(s, f) == walked, "facts %d: step %d is number %u, walked %u", bits, num(s),
                  position(s, f), walked);
            const Step after = next(s, f);
            CHECK(after != s, "facts %d: next stands still at %d", bits, num(s));
            CHECK(back(after, f) == s, "facts %d: back from %d is %d, not %d", bits, num(after),
                  num(back(after, f)), num(s));
            s = after;
            ++walked;
        }
        CHECK(s == Step::Finish, "facts %d never finish", bits);
        CHECK(walked == total, "facts %d: walked %u of %u", bits, walked, total);
        CHECK(next(Step::Finish, f) == Step::Finish, "there is something after Finish");
        CHECK(back(first(f), f) == first(f), "there is something before the first step");
    }
}

/* A network set up at the Wi-Fi step adds the time zone after it, and taking
 * one away does not leave anybody standing on a step that is gone. */
static void testNetworkArrives() {
    Facts f;
    CHECK(next(Step::Wifi, f) == Step::Look, "no network and no sound: after Wi-Fi comes the look");
    f.network = true;
    CHECK(next(Step::Wifi, f) == Step::TimeZone, "a network: after Wi-Fi comes the time zone");
    f.network = false;
    CHECK(back(Step::TimeZone, f) == Step::Wifi, "back from a zone no longer asked");
    CHECK(next(Step::TimeZone, f) == Step::Look, "on from a zone no longer asked");
}

static void testBoot() {
    CHECK(atBoot(STAGE_NONE, false) == AtBoot::Run, "a new console is set up");
    CHECK(atBoot(STAGE_NONE, true) == AtBoot::Offer, "a console with players is not asked");
    CHECK(atBoot(STAGE_OFFER, true) == AtBoot::Offer, "an offer not yet seen stands");
    CHECK(atBoot(STAGE_DONE, true) == AtBoot::Nothing, "done is done");
    CHECK(atBoot(STAGE_DONE, false) == AtBoot::Nothing, "done is done with no players too");
    for (int stage = 1; stage < STAGE_OFFER; ++stage) {
        CHECK(atBoot(static_cast<uint8_t>(stage), true) == AtBoot::Run, "stage %d was not finished", stage);
    }
}

static void testResume() {
    for (int bits = 0; bits < 8; ++bits) {
        const Facts f = factsFrom(bits);
        for (uint8_t i = 0; i < STEP_COUNT; ++i) {
            const Step at = resumeAt(static_cast<uint8_t>(ORDER[i]), f);
            CHECK(asked(at, f), "facts %d resume at %d, which is not asked", bits, num(at));
            if (asked(ORDER[i], f)) {
                CHECK(at == ORDER[i], "facts %d: cut at %d, resumed at %d", bits, num(ORDER[i]), num(at));
            } else {
                CHECK(position(at, f) >= position(ORDER[i], f), "resumed before the step it was at");
            }
        }
        CHECK(resumeAt(STAGE_NONE, f) == first(f), "nothing stored begins at the beginning");
        CHECK(resumeAt(200, f) == first(f), "a step this firmware does not know begins again");
    }
    CHECK(!asksPinToCarryOn(0), "0000 is nobody's choice yet");
    CHECK(asksPinToCarryOn(1), "0001 is a PIN");
    CHECK(asksPinToCarryOn(9999), "9999 is a PIN");
}

static void testRemove() {
    CHECK(mayRemovePlayer(Mode::First, false), "a player added by mistake can go");
    CHECK(!mayRemovePlayer(Mode::First, true), "never the administrator");
    CHECK(!mayRemovePlayer(Mode::Again, false), "setting up again removes nobody");
    CHECK(!mayRemovePlayer(Mode::Again, true), "never the administrator, again");
    CHECK(!mayRemovePlayer(Mode::Tour, false), "the tour changes nothing");
}

/* The numbers are in storage on consoles part way through. */
static_assert(static_cast<uint8_t>(Step::Language) == 1, "stored");
static_assert(static_cast<uint8_t>(Step::Welcome) == 2, "stored");
static_assert(static_cast<uint8_t>(Step::Orientation) == 3, "stored");
static_assert(static_cast<uint8_t>(Step::AdminName) == 4, "stored");
static_assert(static_cast<uint8_t>(Step::AdminPin) == 5, "stored");
static_assert(static_cast<uint8_t>(Step::Wifi) == 6, "stored");
static_assert(static_cast<uint8_t>(Step::TimeZone) == 7, "stored");
static_assert(static_cast<uint8_t>(Step::Sound) == 8, "stored");
static_assert(static_cast<uint8_t>(Step::Look) == 9, "stored");
static_assert(static_cast<uint8_t>(Step::Players) == 10, "stored");
static_assert(static_cast<uint8_t>(Step::Games) == 11, "stored");
static_assert(static_cast<uint8_t>(Step::Nearby) == 12, "stored");
static_assert(static_cast<uint8_t>(Step::Privacy) == 13, "stored");
static_assert(static_cast<uint8_t>(Step::Tour) == 14, "stored");
static_assert(static_cast<uint8_t>(Step::Finish) == 15, "stored");

int main() {
    testWalk();
    testNetworkArrives();
    testBoot();
    testResume();
    testRemove();
    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("setup flow: all passed\n");
    return 0;
}
