// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Which phone messages count as somebody using the console
 * (host/src/PhoneActivity.h). Pure, so it is built as it is:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/phone_activity_test.cpp -o phone_activity_test && ./phone_activity_test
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

using PhoneActivity::counts;
using PhoneActivity::Kind;
using PhoneActivity::kindOf;
using PhoneActivity::State;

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

/* Every answer in a group game counts, from any seated phone, paired or not. */
static void answersCount() {
    CHECK(counts("g answer 3", seatedInGame()));
    CHECK(counts("g guess cat", seatedInGame()));
    CHECK(counts("pick race", seatedInGame()));
    CHECK(counts("next", seatedInGame()));
    CHECK(counts("buzz", seatedInQuiz()));
    CHECK(counts("answer 1", seatedInQuiz()));
}

/* ...but only in a game that is up, and only from a phone in it. */
static void answersNeedAGame() {
    State noGame;
    noGame.seated = true;
    CHECK(!counts("g answer 3", noGame));
    CHECK(!counts("buzz", noGame));
    State unseated;
    unseated.gameUp = true;
    unseated.quizAsking = true;
    CHECK(!counts("g answer 3", unseated));
    CHECK(!counts("buzz", unseated));
    CHECK(!counts("start", unseated));
    /* A buzz is the quiz's, a move the group games'. */
    CHECK(!counts("buzz", seatedInGame()));
    CHECK(!counts("g answer 3", seatedInQuiz()));
}

/* A paired phone's remote counts, an unpaired one's does not. */
static void remoteNeedsTheCode() {
    CHECK(counts("key down 1", paired()));
    CHECK(counts("key ok 0", paired()));
    CHECK(counts("text hi", paired()));
    CHECK(counts("t d 10 10", paired()));
    CHECK(!counts("key down 1", stranger()));
    CHECK(!counts("text hi", stranger()));
    CHECK(!counts("t d 10 10", stranger()));
    /* Being in a game does not make an unpaired remote count. */
    CHECK(!counts("key down 1", seatedInGame()));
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
        CHECK(!counts(m, all));
        CHECK(!counts(m, stranger()));
    }
}

int main() {
    kinds();
    answersCount();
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
