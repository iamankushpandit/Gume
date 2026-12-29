// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Which phone messages are somebody using the console, and whether they are
 * the room playing or a hand on its controls (host/src/PhoneActivity.h).
 * Pure, so it is built as it is:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc -Ihost/src test/host/phone_activity_test.cpp -o phone_activity_test && ./phone_activity_test
 */

#include "PhoneActivity.h"

#include <cstdio>

static int failures = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                \
        }                                                              \
    } while (0)

using PhoneActivity::Kind;
using PhoneActivity::kindOf;
using PhoneActivity::State;

/* The room is playing, and nobody is at the controls. */
static bool roomOnly(const char* m, const State& s) {
    const PhoneLink::Use u = PhoneActivity::useOf(m, s);
    return u.room && !u.controls && !u.answer;
}

/* A hand on the console's controls, and no move in a game. */
static bool controlsOnly(const char* m, const State& s) {
    const PhoneLink::Use u = PhoneActivity::useOf(m, s);
    return u.controls && !u.room && !u.answer;
}

static bool nothing(const char* m, const State& s) {
    const PhoneLink::Use u = PhoneActivity::useOf(m, s);
    return !u.controls && !u.room && !u.answer;
}

static State stranger() { return State{}; }

static State seatedInGame() {
    State s;
    s.seated = true;
    s.gameUp = true;
    return s;
}

static State seatedInQuiz() {
    State s;
    s.seated = true;
    s.quizAsking = true;
    return s;
}

static State paired() {
    State s;
    s.paired = true;
    return s;
}

/* Every message the page sends is sorted, and nothing it sends is
 * mistaken for a move. */
static void kinds() {
    CHECK(kindOf("hello 0 0") == Kind::Page);
    CHECK(kindOf("hello 12345 00ff00ff00ff00ff") == Kind::Page);
    CHECK(kindOf("show") == Kind::Page);
    CHECK(kindOf("party 1") == Kind::Page);
    CHECK(kindOf("party 0") == Kind::Page);
    CHECK(kindOf("pair 1234") == Kind::Pair);
    CHECK(kindOf("name Ann") == Kind::Join);
    CHECK(kindOf("key up 1") == Kind::Remote);
    CHECK(kindOf("key ok 0") == Kind::Remote);
    CHECK(kindOf("text abc") == Kind::Remote);
    CHECK(kindOf("del") == Kind::Remote);
    CHECK(kindOf("enter") == Kind::Remote);
    CHECK(kindOf("say yes") == Kind::Remote);
    CHECK(kindOf("t d 500 500") == Kind::Remote);
    CHECK(kindOf("t u") == Kind::Remote);
    CHECK(kindOf("g answer 3") == Kind::Move);
    CHECK(kindOf("g pin 120 80") == Kind::Move);
    CHECK(kindOf("pick map") == Kind::Move);
    CHECK(kindOf("choose 2") == Kind::Move);
    CHECK(kindOf("start") == Kind::Move);
    CHECK(kindOf("next") == Kind::Move);
    CHECK(kindOf("end") == Kind::Move);
    CHECK(kindOf("buzz") == Kind::Buzz);
    CHECK(kindOf("answer 2") == Kind::Buzz);
    /* Near misses are nothing. */
    CHECK(kindOf("") == Kind::Other);
    CHECK(kindOf(nullptr) == Kind::Other);
    CHECK(kindOf("starts") == Kind::Other);
    CHECK(kindOf("buzzer") == Kind::Other);
    CHECK(kindOf("g") == Kind::Other);
    CHECK(kindOf("keyboard") == Kind::Other);
    CHECK(kindOf("party 2") == Kind::Other);
}

/* Every answer in a group game is the room's, from any seated phone, and
 * never the administrator's: a seat needs no code, so counted as a hand on
 * the controls it held an administrator's session open (issue 83). */
static void answersAreTheRooms() {
    static const char* const moves[] = {"g answer 3", "g guess cat", "pick race", "choose 1", "start", "next", "end"};
    for (const char* m : moves) CHECK(roomOnly(m, seatedInGame()));
    CHECK(roomOnly("buzz", seatedInQuiz()));
    CHECK(roomOnly("answer 1", seatedInQuiz()));
    /* A phone that typed the code plays as everybody does. */
    State pairedPlayer = seatedInGame();
    pairedPlayer.paired = true;
    for (const char* m : moves) CHECK(roomOnly(m, pairedPlayer));
    State pairedInQuiz = seatedInQuiz();
    pairedInQuiz.paired = true;
    CHECK(roomOnly("answer 1", pairedInQuiz));
}

/* ...but only in a game that is up, and only from a phone in it. */
static void answersNeedAGame() {
    State noGame;
    noGame.seated = true;
    CHECK(nothing("g answer 3", noGame));
    CHECK(nothing("buzz", noGame));
    State unseated;
    unseated.gameUp = true;
    unseated.quizAsking = true;
    CHECK(nothing("g answer 3", unseated));
    CHECK(nothing("buzz", unseated));
    CHECK(nothing("start", unseated));
    /* A buzz is the quiz's, a move the group games'. */
    CHECK(nothing("buzz", seatedInGame()));
    CHECK(nothing("g answer 3", seatedInQuiz()));
}

/* A paired phone's remote is a hand on the controls, an unpaired one's is
 * nothing. */
static void remoteNeedsTheCode() {
    static const char* const keys[] = {"key down 1", "key ok 0", "text hi", "del", "enter", "t d 10 10"};
    for (const char* m : keys) {
        CHECK(controlsOnly(m, paired()));
        CHECK(nothing(m, stranger()));
        /* Being in a game does not make an unpaired remote count. */
        CHECK(nothing(m, seatedInGame()));
        CHECK(nothing(m, seatedInQuiz()));
        /* Over a group game it works the game: the room's use as well. */
        State overGame = paired();
        overGame.gameUp = true;
        const PhoneLink::Use u = PhoneActivity::useOf(m, overGame);
        CHECK(u.controls && u.room && !u.answer);
    }
}

/* Opening the page, joining and typing a code never count, whoever sends
 * them and whatever is on the screen: a phone left on the page must not
 * keep a console awake. */
static void pageAndJoinNeverCount() {
    State all;
    all.paired = true;
    all.seated = true;
    all.gameUp = true;
    all.quizAsking = true;
    static const char* const never[] = {"hello 0 0", "hello 7 1234", "show",     "party 1", "party 0",
                                        "pair 1234", "pair 0000",    "name Ann", "",        "nonsense"};
    for (const char* m : never) {
        CHECK(nothing(m, all));
        CHECK(nothing(m, stranger()));
    }
}

int main() {
    kinds();
    answersAreTheRooms();
    answersNeedAGame();
    remoteNeedsTheCode();
    pageAndJoinNeverCount();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("phone_activity_test: all passed\n");
    return 0;
}
