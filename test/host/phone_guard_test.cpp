// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a phone may make the console do (host/src/PhoneGuard.h), and what kind
 * of screen takes it (src/engine/ScreenKind.h). Both are pure, so they are
 * built as they are:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc -Ihost/src test/host/phone_guard_test.cpp -o phone_guard_test && ./phone_guard_test
 *
 * The same rules on the whole program, from phones that have and have not
 * typed the code: tools/phone_guard_test.py.
 */

#include "PhoneGuard.h"
#include "engine/PinTries.h"
#include "engine/ScreenKind.h"

#include <cstdint>
#include <cstdio>
#include <string>

static int failures = 0;

#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                \
        }                                                              \
    } while (0)

using PhoneGuard::Kind;
using PhoneGuard::Press;
using PhoneGuard::read;

/* Every message of the remote the page sends, as it sends it. */
static void whatThePageSendsIsRead() {
    for (int i = 0; i < PhoneGuard::KEY_COUNT; ++i) {
        for (int down = 0; down < 2; ++down) {
            const PhoneGuard::Message m = read(std::string("key ") + PhoneGuard::KEY_NAMES[i] + (down ? " 1" : " 0"));
            CHECK(m.kind == Kind::Key);
            CHECK(m.key == i);
            CHECK(m.down == (down == 1));
            CHECK(m.remote());
        }
    }
    CHECK(read("text 0").kind == Kind::Text && read("text 0").text == "0");
    CHECK(read("text 0000\n").text == "0000\n");
    CHECK(read("text  two words ").text == " two words ");
    CHECK(read("del").kind == Kind::Delete);
    CHECK(read("enter").kind == Kind::Enter);
    CHECK(read("say yes").kind == Kind::Say && read("say yes").down);
    CHECK(read("say no").kind == Kind::Say && !read("say no").down);
    CHECK(read("say yes").remote());   // only from a phone that typed the code
    for (const char* bad : {"say", "say ", "say YES", "say yes ", "say yes no", "say 1"}) CHECK(read(bad).kind == Kind::Bad);
    CHECK(read("t u").kind == Kind::TouchUp);
    const PhoneGuard::Message finger = read("t d 0 1000");
    CHECK(finger.kind == Kind::TouchDown && finger.x == 0 && finger.y == 1000);
    CHECK(read("t d 507 42").x == 507 && read("t d 507 42").y == 42);
}

/* The remote's by its first word, and anything but what the page sends: read
 * as nothing at all, and still as the remote's, so an unpaired phone cannot
 * send one either. `key ok 1x` was the way round the wait: no press where
 * that was checked, a press where the key was held. */
static void anythingElseIsRefused() {
    const std::string bad[] = {
        "key ok 1x", "key ok 1 ", "key ok 10", "key ok 1\n", "key ok  1", "key ok 01", "key ok +1", "key ok 2",
        "key ok", "key ok ", "key", "key ", "key  ok 1", "key OK 1", "key okay 1", "key o 1", "key enter 1",
        "key a 1", "key -1 1", "key up 1 key ok 1", std::string("key ok 1\0", 9), std::string("key ok\0 1", 9),
        "text", "text ", "text\nab", "text1234", "del ", "del 1", "enter ", "enter\n", std::string("enter\0", 6),
        "t", "t ", "t d", "t d ", "t d 5", "t d 5 ", "t d 5 5 ", "t d 5 5 5", "t d 5x 5", "t d 5 5x", "t d -1 5",
        "t d 5 -1", "t d 1001 5", "t d 5 1001", "t d 99999999999 5", "t d 00005 5", "t d  5 5", "t d a b", "t d5 5",
        "t u ", "t up", "t x", "t D 5 5",
    };
    for (const std::string& t : bad) {
        const PhoneGuard::Message m = read(t);
        if (m.kind != Kind::Bad) std::printf("  read as something: '%s'\n", t.c_str());
        CHECK(m.kind == Kind::Bad);
        CHECK(m.remote());
        CHECK(!m.down);
    }
}

/* Everything else is not the remote's, and needs no code. */
static void theRestIsNotTheRemote() {
    const char* others[] = {"",         "hello 0 0", "pair 1234", "name Ann", "pick map", "choose 2", "start",
                            "next",     "end",       "g answer 3", "party 1", "party 0",  "show",     "buzz",
                            "answer 2", "keys",      "keyok 1",   "KEY ok 1", "texts",    "delete",   "entered",
                            "td 5 5",   " key ok 1", "tap 5 5"};
    for (const char* t : others) {
        CHECK(read(t).kind == Kind::Other);
        CHECK(!read(t).remote());
    }
}

static void answersAreFour() {
    for (int i = 0; i < 4; ++i) {
        int which = -1;
        CHECK(PhoneGuard::readAnswer("answer " + std::to_string(i), which));
        CHECK(which == i);
    }
    for (const char* t : {"answer 4", "answer -1", "answer 1x", "answer 01", "answer 1 ", "answer ", "answer", "answer  1",
                          "answers 1", "buzz", ""}) {
        int which = -1;
        CHECK(!PhoneGuard::readAnswer(t, which));
        CHECK(which == -1);
    }
}

/* A press as it lands: on a pad that asks for the PIN it is counted, or
 * refused while the wait runs; its Back types nothing, and every other
 * screen has nothing to guess. */
static void aPressAsItLands() {
    struct Row { bool pinPad, waiting, wayOut; Press press; };
    const Row rows[] = {
        {false, false, false, Press::Take},   {false, true, false, Press::Take},
        {false, false, true, Press::Take},    {false, true, true, Press::Take},
        {true, false, false, Press::TakeAsTyped}, {true, true, false, Press::Refuse},
        {true, false, true, Press::Take},     {true, true, true, Press::Take},
    };
    for (const Row& r : rows) CHECK(PhoneGuard::judge(r.pinPad, r.waiting, r.wayOut) == r.press);
}

/* Which screens a buzzer round may open over and an answer may press, and
 * which count a phone's PINs. Four equal buttons are on a good many of the
 * screens that are not a game. */
static void whichScreensTakeWhat() {
    using ScreenKind::Facts;
    struct Row { const char* screen; Facts f; bool quiz, pinPad; };
    /* shown, playable, cardGame, asksPin */
    const Row rows[] = {
        {"a game of the catalogue", {true, true, false, false}, true, false},
        {"a game from a card, running", {true, false, true, false}, true, false},
        {"a game from a card that did not load", {true, false, false, false}, false, false},
        {"the launcher", {true, false, false, false}, false, false},
        {"Settings, or any system app", {true, false, false, false}, false, false},
        {"a player's menu in Profiles", {true, false, false, false}, false, false},
        {"a step of the first-time setup", {true, false, false, false}, false, false},
        {"Carry on?, before the game it is about", {true, false, false, false}, false, false},
        {"Profiles, asking for the PIN", {true, false, false, true}, false, true},
        {"the setup, asking for the PIN", {true, false, false, true}, false, true},
        {"the screen saver over a game", {false, true, false, false}, false, false},
        {"the lock screen over a game from a card", {false, false, true, false}, false, false},
        {"a panel asleep over the PIN pad", {false, false, false, true}, false, false},
        {"nothing yet", {}, false, false},
    };
    for (const Row& r : rows) {
        const bool quiz = PhoneGuard::quizUp(ScreenKind::game(r.f), true);
        if (quiz != r.quiz || ScreenKind::pinPad(r.f) != r.pinPad) std::printf("  on %s:\n", r.screen);
        CHECK(quiz == r.quiz);
        CHECK(ScreenKind::pinPad(r.f) == r.pinPad);
        CHECK(!PhoneGuard::quizUp(ScreenKind::game(r.f), false));   // no four answers, no round
        CHECK(PhoneGuard::answerLands(quiz, false) == r.quiz);
        CHECK(!PhoneGuard::answerLands(quiz, true));   // the join card or a group game is over it
    }
}

/* PINs sent all at once, as a phone's page would never send them: each press
 * is judged as it lands, so three are judged, the third starts the wait, and
 * nothing after it is pressed however long ago it was sent. */
static void theFourthPinIsNeverTyped() {
    PinTries tries;
    int judgedPins = 0, pressed = 0;
    uint32_t now = 1000;
    for (int i = 0; i < 20; ++i) {        // twenty PINs
        for (int k = 0; k < 5; ++k) {     // four digits and OK
            now += 160;
            const Press p = PhoneGuard::judge(true, tries.waiting(now), false);
            if (p == Press::Refuse) continue;
            CHECK(p == Press::TakeAsTyped);
            ++pressed;
            if (k == 4) {
                ++judgedPins;
                tries.wrong(now);
            }
        }
    }
    CHECK(judgedPins == 3);
    CHECK(pressed == 15);
    CHECK(tries.waiting(now));
}

int main() {
    whatThePageSendsIsRead();
    anythingElseIsRefused();
    theRestIsNotTheRemote();
    answersAreFour();
    aPressAsItLands();
    whichScreensTakeWhat();
    theFourthPinIsNeverTyped();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("phone_guard_test: all passed\n");
    return 0;
}
