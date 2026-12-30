// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a phone types, answers and touches reaches the screen whole, whatever a
 * frame costs: the real HostPhonesType.cpp, HostPhonesPress.cpp and
 * HostPhonesGuard.cpp under a stand-in for the firmware that has a keyboard, a
 * PIN pad and a quiz on its screen and reads the touch once a frame.
 *
 * A frame is as HostMain.cpp runs one: service(), where a phone's messages
 * arrive, then frameBegins(), then the firmware's loop, which reads the touch
 * at its top, draws, works for the frame's length and services again inside
 * its delay(). Frames of 5 ms, 20 ms and 400 ms, and one service a wait or
 * three. A press held 150 ms by the clock was missed by the last of those, or
 * joined to the one before it: a PIN and a name came out short.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Wno-overloaded-virtual -I src -I include -I host -I host/src -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/phone_press_test.cpp src/catalog/GameListings.cpp host/src/HostPhonesType.cpp host/src/HostPhonesPress.cpp host/src/HostPhonesGuard.cpp -o phone_press_test && ./phone_press_test
 */

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "HostParty.h"
#include "HostPhonesState.h"
#include "HostRuntime.h"
#include "engine/PinTries.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"
#include "ui/Ui.h"

#include <Arduino.h>
#include <TFT_eSPI.h>

namespace {

uint32_t frameLength = 0;
int servicesAWait = 1;
const char* running = "";
const char* openGame = "Test";   // the screen that is up, by its title

#define CHECK(cond)                                                                                   \
    do {                                                                                              \
        if (!(cond)) {                                                                                \
            std::printf("FAILED line %d (%s, frames of %u ms, %d services): %s\n", __LINE__, running, \
                        static_cast<unsigned>(frameLength), servicesAWait, #cond);                    \
            std::exit(1);                                                                             \
        }                                                                                             \
    } while (0)

/* The clock runs on from one case to the next, as the files' own state does. */
uint32_t now = 1000;

/* ---- The firmware: one screen, drawn afresh in every loop. ---- */

enum class Up { Canvas, Name, Pin, Quiz };
Up up = Up::Canvas;
bool capitals = true;      // the keyboard's page: a name starts with a capital
std::string entry;         // what has been put in on it
std::string accepted;      // what it was when OK was pressed
int judged = 0;            // PINs the pad has judged
int openerOpens = 0;       // presses of the canvas's one button, which opens the PIN pad
bool stageUp = false;      // a group game is over the screen
int cardTook = 0;          // presses the join card had, which is over the screen while it is up

struct Control {
    int16_t x0, y0, x1, y1;
    std::string label;
};
std::vector<Control> shown;
constexpr int W = 320, H = 240;

void put(int x, int y, int w, int h, const std::string& label) {
    shown.push_back(Control{static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(x + w - 1),
                            static_cast<int16_t>(y + h - 1), label});
}

void draw() {
    shown.clear();
    switch (up) {
        case Up::Canvas:
            put(10, 10, 60, 24, "Open");
            put(200, 10, 44, 24, "7");
            break;
        case Up::Name:
            for (int i = 0; i < 26; ++i) {
                put(4 + (i % 9) * 34, 60 + (i / 9) * 30, 32, 28, std::string(1, static_cast<char>((capitals ? 'A' : 'a') + i)));
            }
            put(4, 160, 60, 28, capitals ? "abc" : "ABC");
            put(70, 160, 60, 28, "SPACE");
            put(140, 160, 60, 28, "DEL");
            put(210, 160, 60, 28, "OK");
            break;
        case Up::Pin:
            for (int i = 0; i < 10; ++i) put(60 + (i % 3) * 50, 40 + (i / 3) * 40, 44, 34, std::string(1, static_cast<char>('0' + i)));
            put(110, 160, 44, 34, "DEL");
            put(160, 160, 44, 34, "OK");
            put(4, 200, 60, 28, "Back");
            break;
        case Up::Quiz:
            for (int i = 0; i < 4; ++i) put(10 + (i % 2) * 155, 120 + (i / 2) * 50, 145, 40, std::string("option ") + static_cast<char>('1' + i));
            break;
    }
}

const Control& control(const std::string& label) {
    for (const Control& c : shown) {
        if (c.label == label) return c;
    }
    std::printf("nothing on the screen is called %s (line %d, %s)\n", label.c_str(), __LINE__, running);
    std::exit(1);
}

struct Point {
    int x, y;
    bool in(const Control& c) const { return x >= c.x0 && x <= c.x1 && y >= c.y0 && y <= c.y1; }
};
Point middle(const std::string& label) {
    const Control& c = control(label);
    return Point{(c.x0 + c.x1) / 2, (c.y0 + c.y1) / 2};
}

void show(Up screen) {
    up = screen;
    capitals = true;
    entry.clear();
    accepted.clear();
    draw();
}

/* A press the firmware took, on the screen as it was drawn last. */
std::vector<std::string> pressed;
void press(const Point& p) {
    std::string label;
    for (const Control& c : shown) {
        if (p.in(c)) label = c.label;
    }
    pressed.push_back(label);
    if (label.empty()) return;
    if (label == "Open") {
        ++openerOpens;
        show(Up::Pin);
    } else if (label == "Back") {
        show(Up::Canvas);
    } else if (label == "abc" || label == "ABC") {
        capitals = !capitals;
    } else if (label == "DEL") {
        if (!entry.empty()) entry.pop_back();
    } else if (label == "OK") {
        accepted = entry;
        if (up == Up::Pin && entry.size() == 4) {
            ++judged;
            const bool right = entry == "0000";
            entry.clear();
            HostPhones::pinJudged(right);
        }
    } else if (up == Up::Name) {
        entry += label == "SPACE" ? " " : label;
        capitals = false;   // as Profiles' keyboard does after a letter
    } else if (up == Up::Pin) {
        if (entry.size() < 4) entry += label;
    }
}

/* ---- The host's loop. ---- */

struct Event {
    uint32_t at;
    std::function<void()> act;
};
std::vector<Event> events;
size_t nextEvent = 0;
bool consoleBusy = false;   // a key of the console's own is pressed, or waiting to be
bool phonesPress = false;   // what frameBegins() last answered
bool touchWas = false;
std::vector<Point> path;    // where the finger or key was in each frame it was down

void service() {
    HostPhones::detail::watchScreen(HostPhones::detail::screen);
    while (nextEvent < events.size() && events[nextEvent].at <= now) events[nextEvent++].act();
    HostPhones::detail::lastNow = now;
    if (!stageUp) HostPhones::detail::tickTyping(now);
}

void frame() {
    service();
    phonesPress = HostPhones::frameBegins(now, consoleBusy);
    int16_t x = 0, y = 0;
    const bool down = HostPhones::tap(now, x, y);
    int16_t x2 = 0, y2 = 0;
    CHECK(HostPhones::tap(now, x2, y2) == down);   // asked twice in a frame, it is the same press
    CHECK(!down || (x == x2 && y == y2));
    CHECK(!down || phonesPress);
    if (down) {
        const Point p{x, y};
        const bool carded = HostPhones::detail::joinCard.drawn(now);
        if (!touchWas && carded) {   // as HostPhones::claims() has it
            HostPhones::detail::joinCard.hide();
            ++cardTook;
        } else if (!touchWas) {
            press(p);
        }
        path.push_back(p);
    }
    touchWas = down;
    draw();
    now += frameLength;
    for (int i = 0; i < servicesAWait; ++i) service();
}

/* Play `e`, whose times are from the start of a frame, and `more` ms after
 * the last of them, or enough for everything asked for to be over. */
void play(std::vector<Event> e, uint32_t more = 0) {
    pressed.clear();
    path.clear();
    for (Event& one : e) one.at += now;
    events = std::move(e);
    nextEvent = 0;
    const uint32_t last = events.empty() ? now : events.back().at;
    while (now <= last) frame();
    if (more == 0) more = 12000 + 60 * frameLength;
    const uint32_t until = now + more;
    while (now < until) frame();
    CHECK(nextEvent == events.size());
}
/* Long enough for a PIN and its OK, and no longer: a wait is 30 seconds. */
uint32_t aPinsTime() { return 2500 + 14 * frameLength; }

/* ---- What a phone sends. ---- */

Event types(uint32_t at, const std::string& text) {
    return Event{at, [text] { HostPhones::detail::typeText(text); }};
}
/* 0 to 1000 across and down, as the page sends it. The pixel comes back to
 * within one of where it was meant. */
Event finger(uint32_t at, const Point& p) {
    return Event{at, [p] { HostPhones::detail::touch(true, (p.x * 1000 + (W - 1) / 2) / (W - 1), (p.y * 1000 + (H - 1) / 2) / (H - 1)); }};
}
Event lifts(uint32_t at) {
    return Event{at, [] { HostPhones::detail::touch(false, 0, 0); }};
}
/* The quiz's answer from the phone whose turn it was, and its round over. */
Event answers(uint32_t at, int which) {
    return Event{at, [which] {
                     HostPhones::detail::pressAnswer(which);
                     HostPhones::detail::phase = HostPhones::detail::Phase::Answered;
                 }};
}
Event nextRound(uint32_t at) {
    return Event{at, [] { HostPhones::detail::phase = HostPhones::detail::Phase::Wait; }};
}

/* A quick tap, as the page sends one: it lands, it is where it landed, and it
 * lifts. */
void quickTap(std::vector<Event>& e, uint32_t at, const Point& p) {
    e.push_back(finger(at, p));
    e.push_back(finger(at, p));
    e.push_back(lifts(at));
}

bool near(const Point& a, const Point& b) { return std::abs(a.x - b.x) <= 1 && std::abs(a.y - b.y) <= 1; }

}   // namespace

/* ---- What the three files ask of the rest of the host. ---- */

int TFT_eSPI::focusTargets(FocusBox* out, int max) const {
    int n = 0;
    for (const Control& c : shown) {
        if (n == max) break;
        FocusBox b{};
        b.x0 = c.x0;
        b.y0 = c.y0;
        b.x1 = c.x1;
        b.y1 = c.y1;
        b.label = c.label.c_str();
        out[n++] = b;
    }
    return n;
}
int16_t TFT_eSPI::width() const { return W; }
int16_t TFT_eSPI::height() const { return H; }
bool TFT_eSPI::backTarget(int16_t& fx, int16_t& fy) const {
    if (up != Up::Pin) return false;
    const Point p = middle("Back");
    fx = static_cast<int16_t>(p.x);
    fy = static_cast<int16_t>(p.y);
    return true;
}

uint32_t millis() { return now; }

namespace HostRuntime {
bool gameUp() { return up == Up::Quiz; }
bool pinPadUp() { return up == Up::Pin; }
}   // namespace HostRuntime

namespace HostParty {
bool up() { return stageUp; }
}   // namespace HostParty

namespace HostPhones {
namespace detail {
bool on = true;
std::vector<Phone> phones;
Phase phase = Phase::Wait;
uint32_t lastNow = 0;
Box grid[4];
PhoneLink::Use used;
PhoneJoinCard::Card joinCard;
void sendState() {}
void changed() {}
void releaseKeys(Phone&) {}
bool coveredAt(uint32_t at) { return stageUp || joinCard.drawn(at); }
bool readGrid(TFT_eSPI*, Box out[4]) {
    if (::up != Up::Quiz) return false;
    for (int i = 0; i < 4; ++i) out[i] = Box{shown[i].x0, shown[i].y0, shown[i].x1, shown[i].y1};
    return true;
}
}   // namespace detail
}   // namespace HostPhones

namespace Watchdog {
const char* context() { return openGame; }
}
namespace Lang {
const char* tr(const char* english) { return english; }
Id current() { return Id::English; }
}   // namespace Lang
namespace Ui {
Theme currentTheme() { return Theme{}; }
uint8_t cornerRadius() { return 4; }
uint16_t bg() { return 0; }
uint16_t surface() { return 0; }
uint16_t panel() { return 0; }
uint16_t bar() { return 0; }
uint16_t barText() { return 0; }
uint16_t text() { return 0; }
uint16_t muted() { return 0; }
uint16_t outline() { return 0; }
uint16_t accent() { return 0; }
uint16_t success() { return 0; }
uint16_t error() { return 0; }
uint16_t warning() { return 0; }
uint16_t onFill(uint16_t) { return 0; }
}   // namespace Ui

namespace {

/* A name in one message: every letter once, and the page key where a letter is
 * on the other page. */
void aNameArrivesWhole() {
    running = "a name";
    show(Up::Name);
    play({types(1, "Balloon\n")});
    CHECK(accepted == "Balloon");
    CHECK(pressed.size() == 8);

    running = "a name with the page to turn";
    show(Up::Name);
    play({types(1, "aB cc\n")});
    CHECK(accepted == "aB cc");
    CHECK(pressed.size() == 8);   // the page key before the a and before the B

    running = "a letter at a time";
    show(Up::Name);
    play({types(1, "M"), types(2, "o"), types(3, "o"), types(30, "o"), types(31, "\b"), types(32, "n"), types(33, "\n")});
    CHECK(accepted == "Moon");

    running = "a character the keyboard does not have";
    show(Up::Name);
    play({types(1, "Z~~oo\n")});
    CHECK(accepted == "Zoo");

    /* Somebody asks for the join card as a name is typed: the card goes, and
     * no letter is pressed on it. */
    running = "a name under the join card";
    const auto card = [] { HostPhones::detail::joinCard.ask(now, true); };
    show(Up::Name);
    cardTook = 0;
    play({Event{1, card}, types(1, "Ball"), Event{3000, card}, types(3000, "oon\n")});
    CHECK(accepted == "Balloon" && cardTook == 0);
    CHECK(!HostPhones::detail::joinCard.wanted());

    running = "a letter where there is no keyboard, under the join card";
    show(Up::Canvas);
    play({}, 400 + 2 * frameLength);
    play({Event{1, card}, types(1, "x")}, 3000);
    CHECK(pressed.empty());
    CHECK(HostPhones::detail::joinCard.drawn(now));   // nothing was typed, so nothing puts it away
    HostPhones::detail::joinCard.hide();

    running = "a digit on a screen that is no keyboard";   // Microku's, the phone's keys chosen by hand
    show(Up::Canvas);
    play({}, 400 + 2 * frameLength);   // the screen has been read: what is typed is for this one
    play({types(1, "77")});
    CHECK(pressed.size() == 2 && pressed[0] == "7" && pressed[1] == "7");
}

/* A game that is traced is drawn with a finger on the phone too, by itself. */
void aTracingGameIsDrawnWithAFinger() {
    running = "what the phone offers";
    show(Up::Canvas);
    for (const char* game : {"Trace", "Math", "Cursive", "Chess", "Likho", "Test"}) {
        openGame = game;
        play({}, 400 + 2 * frameLength);
        const std::string title = game;
        const bool traced = title == "Trace" || title == "Cursive" || title == "Likho";
        CHECK(std::strcmp(HostPhones::detail::remoteMode(), traced ? "touch" : "pad") == 0);
    }
}

/* A PIN and its OK in one message, and the ways one is not taken. */
void aPinArrivesWhole() {
    PinTries::shared().right();
    running = "a PIN";
    show(Up::Pin);
    judged = 0;
    play({types(1, "0000\n")});
    CHECK(accepted == "0000");
    CHECK(judged == 1 && pressed.size() == 5);

    running = "two PINs in one message";
    show(Up::Pin);
    judged = 0;
    play({types(1, "1111\n0000\n")});
    CHECK(judged == 1);   // what was sent before a PIN is judged goes with it
    CHECK(accepted == "1111" && entry.empty());

    running = "typed in the wait";
    PinTries::shared().right();
    for (int i = 0; i < 3; ++i) play({types(1, "1111\n")}, aPinsTime());
    CHECK(PinTries::shared().waiting(now));
    judged = 0;
    play({types(1, "0000\n")}, 3000);
    CHECK(pressed.empty());
    CHECK(PinTries::shared().waiting(now));
    play({}, PinTries::WAIT_MS + frameLength);
    CHECK(!PinTries::shared().waiting(now));
    CHECK(pressed.empty() && judged == 0);   // nor is it kept for when the wait is over
    PinTries::shared().right();
}

/* Taps on the pad that land and lift between two frames, many at once. */
void quickTapsArriveOnce() {
    running = "a PIN in quick taps";
    PinTries::shared().right();
    show(Up::Pin);
    judged = 0;
    std::vector<Event> e;
    for (const char* label : {"0", "0", "0", "0", "OK"}) quickTap(e, 1, middle(label));
    play(e);
    CHECK(accepted == "0000" && judged == 1);
    CHECK(pressed.size() == 5);

    running = "eight taps over a second";
    show(Up::Name);
    e.clear();
    const char* const LETTERS[] = {"A", "A", "B", "Z", "Z", "Z", "C", "C"};
    for (int i = 0; i < 8; ++i) quickTap(e, 1 + i * 120, middle(LETTERS[i]));
    play(e);
    CHECK(pressed.size() == 8);
    for (int i = 0; i < 8; ++i) CHECK(pressed[i].size() == 1 && (pressed[i][0] | 32) == (LETTERS[i][0] | 32));
}

/* A stroke: seen where it landed, because a tracing game starts there, and
 * where it was lifted, in one press however long it was. */
void aStrokeIsSeenFromEndToEnd() {
    for (const uint32_t step : {0u, 7u, 90u}) {
        running = step == 0 ? "a stroke in one breath" : "a stroke";
        show(Up::Canvas);
        std::vector<Event> e;
        const Point from{100, 100}, to{220, 180};
        uint32_t at = 1;
        for (int i = 0; i <= 12; ++i, at += step) {
            e.push_back(finger(at, Point{from.x + (to.x - from.x) * i / 12, from.y + (to.y - from.y) * i / 12}));
        }
        e.push_back(finger(at, to));
        e.push_back(lifts(at));
        play(e);
        CHECK(pressed.size() == 1);
        CHECK(near(path.front(), from));
        CHECK(near(path.back(), to));
        for (size_t i = 1; i < path.size(); ++i) CHECK(path[i].x >= path[i - 1].x);
    }

    running = "a finger that rests";
    show(Up::Canvas);
    play({finger(1, Point{150, 150}), finger(5000, Point{150, 150}), lifts(5000)});
    CHECK(pressed.size() == 1);
    CHECK(path.size() * frameLength >= 4900 - 2 * frameLength);
}

/* A finger that opened the PIN pad is still down as it comes up, and moving.
 * It presses nothing there until it has been lifted. */
void aFingerDoesNotCarryOnToAPinPad() {
    running = "a finger on the button that opens the PIN pad";
    PinTries::shared().right();
    show(Up::Canvas);
    openerOpens = 0;
    const Point open = middle("Open");
    show(Up::Pin);
    const Point one = middle("1"), two = middle("2");
    show(Up::Canvas);
    play({finger(1, open), finger(2000, one), finger(2030, two), lifts(2900), finger(3500, two), lifts(3900)});
    CHECK(openerOpens == 1);
    CHECK(pressed.size() == 2);
    CHECK(pressed[1] == "2" && entry == "2");
}

/* In the wait a finger presses nothing on the pad but its way out, and one
 * that was refused does not press what it slides on to. */
void theWaitStopsAFinger() {
    running = "a finger on the pad in the wait";
    PinTries::shared().right();
    show(Up::Pin);
    for (int i = 0; i < 3; ++i) play({types(1, "1111\n")}, aPinsTime());
    CHECK(PinTries::shared().waiting(now));
    const Point digit = middle("0"), back = middle("Back");
    play({finger(1, digit), finger(900, digit), finger(930, back), lifts(1900)}, 2000);
    CHECK(pressed.empty() && up == Up::Pin);
    play({finger(1, back), lifts(2)}, 2000);
    CHECK(pressed.size() == 1 && up == Up::Canvas);
    play({}, PinTries::WAIT_MS + frameLength);
    CHECK(!PinTries::shared().waiting(now));
    PinTries::shared().right();
}

/* A group's answer is a press where that answer is drawn as it lands. */
void anAnswerArrivesOnce() {
    using HostPhones::detail::used;
    const uint32_t later = 3 * frameLength;   // in another frame, however long one is
    running = "an answer";
    for (int which = 0; which < 4; ++which) {
        show(Up::Quiz);
        used = {};
        play({answers(1, which), nextRound(2001)}, 3000);
        CHECK(pressed.size() == 1);
        CHECK(pressed[0] == std::string("option ") + static_cast<char>('1' + which));
        CHECK(used.answer);
    }

    running = "an answer to a question that has gone";
    show(Up::Quiz);
    used = {};
    play({Event{1, [] { show(Up::Canvas); }}, answers(1, 0), Event{100 + later, [] { show(Up::Quiz); }},
          nextRound(2000 + later)}, 3000);
    CHECK(pressed.empty());      // it was refused as it landed, and does not land again
    CHECK(!used.answer);

    running = "an answer under a group game";
    show(Up::Quiz);
    play({answers(1, 0), Event{1, [] { stageUp = true; }}, Event{100 + later, [] { stageUp = false; }},
          nextRound(2000 + later)}, 3000);
    CHECK(pressed.empty());

    running = "an answer behind a finger that stays down";
    show(Up::Quiz);
    play({finger(1, Point{300, 20}), answers(500 + later, 3), nextRound(2500 + later), lifts(4000 + later)});
    CHECK(pressed.size() == 1 && pressed[0].empty());   // the finger, and never the answer to the last question
}

/* All of them in one breath are presses one after another. */
void onePressAtATime() {
    running = "a letter and a tap at once";
    show(Up::Name);
    std::vector<Event> e;
    e.push_back(types(1, "Ab"));
    quickTap(e, 1, middle("DEL"));
    quickTap(e, 1, middle("OK"));
    play(e);
    CHECK(pressed.size() == 4);

    running = "typing while a finger rests on the pad";
    show(Up::Name);
    play({finger(1, Point{300, 20}), types(800, "Ann\n"), lifts(3000)});
    CHECK(accepted == "Ann");
    CHECK(pressed.size() == 5);
}

/* The console's own keys come first: a finger on the pad is let go for them,
 * nothing new goes down, and what was typed waits. */
void theConsoleIsNotHeldUp() {
    running = "a finger resting, and a key of the console's";
    show(Up::Canvas);
    play({finger(1, Point{150, 150}), finger(3000, Point{150, 150}), finger(3030, Point{180, 150})}, 1);
    CHECK(touchWas);
    consoleBusy = true;
    frame();
    CHECK(!touchWas && phonesPress);   // up for this frame, so the console's is a press of its own
    frame();
    CHECK(!touchWas && !phonesPress);
    pressed.clear();
    play({finger(1, Point{200, 150}), types(2, "A")}, 3000);
    CHECK(pressed.empty() && !phonesPress);
    consoleBusy = false;
    play({finger(1, Point{210, 150}), lifts(500)}, 2000);
    CHECK(pressed.empty());            // still the stroke that was called off
    play({finger(1, Point{210, 150}), lifts(500)}, 2000);
    CHECK(pressed.size() == 1);

    running = "a quick tap while a key of the console's is down";
    show(Up::Name);
    consoleBusy = true;
    std::vector<Event> e;
    quickTap(e, 1, middle("A"));
    play(e, 2000);
    CHECK(pressed.empty());
    consoleBusy = false;
    play({}, 2000);
    CHECK(pressed.size() == 1 && pressed[0] == "A");

    running = "typing, and a key of the console's in the middle of it";
    show(Up::Name);
    play({types(1, "Balloon\n"), Event{700, [] { consoleBusy = true; }}, Event{2500, [] { consoleBusy = false; }}});
    CHECK(accepted == "Balloon");
    CHECK(pressed.size() == 8);

    /* A press that is down when the key comes finishes, in no more than its
     * own time: the console waits for one, never for a queue. */
    running = "a key of the console's while one is down";
    show(Up::Name);
    play({types(1, "Balloon")}, 1);
    while (!touchWas) frame();
    consoleBusy = true;
    const uint32_t asked = now;
    pressed.clear();
    while (phonesPress) frame();
    CHECK(now - asked <= 270 + 3 * frameLength);
    CHECK(pressed.empty());
    consoleBusy = false;
    play({});
    CHECK(entry == "Balloon");
}

/* What has been sent and not pressed goes with the screen it was for. */
void whatIsLeftIsDropped() {
    running = "digits typed before a PIN pad opens";
    PinTries::shared().right();
    show(Up::Name);
    play({types(1, "1234"), Event{1, [] { show(Up::Pin); }}});
    CHECK(pressed.empty() && entry.empty());

    running = "typed as the keyboard goes";
    show(Up::Name);
    play({}, 400 + 2 * frameLength);
    play({types(1, "77"), Event{1, [] { show(Up::Canvas); }}});
    CHECK(pressed.empty());

    running = "typed as a group game comes up";
    show(Up::Name);
    play({types(1, "Ann"), Event{1, [] { stageUp = true; }}, Event{900 + 2 * frameLength, [] { stageUp = false; }}});
    CHECK(pressed.empty() && entry.empty());

    running = "every phone to type the code again";
    show(Up::Canvas);
    play({finger(1, Point{150, 150}), Event{1500, [] {
              HostPhones::detail::endPresses();
              HostPhones::detail::touch(false, 0, 0);
          }},
          finger(3000, Point{200, 150}), lifts(3400)});
    CHECK(pressed.size() == 2);
}

}   // namespace

int main() {
    HostPhones::detail::Phone phone;
    phone.paired = true;
    HostPhones::detail::phones.push_back(phone);
    static TFT_eSPI glass;
    draw();
    HostPhones::detail::watchScreen(&glass);
    for (const uint32_t ms : {5u, 20u, 400u}) {
        for (const int services : {1, 3}) {
            frameLength = ms;
            servicesAWait = services;
            aNameArrivesWhole();
            aTracingGameIsDrawnWithAFinger();
            aPinArrivesWhole();
            quickTapsArriveOnce();
            aStrokeIsSeenFromEndToEnd();
            aFingerDoesNotCarryOnToAPinPad();
            theWaitStopsAFinger();
            anAnswerArrivesOnce();
            onePressAtATime();
            theConsoleIsNotHeldUp();
            whatIsLeftIsDropped();
        }
    }
    std::printf("phone_press_test: all passed\n");
    return 0;
}
