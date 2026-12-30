// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The keys of a remote, a pad and a script, through the host's own input code
 * and with slow frames: the real host/src/HostInput.cpp over a panel that is a
 * grid of controls. host_frame_taps_test.cpp tests the arithmetic against a
 * model of HostInput; this one fails if HostInput stops using it.
 *
 * A frame is as HostMain.cpp runs one: service() -- the keys that have
 * arrived, then HostInput::step() -- then frameBegins(), then the firmware's
 * loop, which reads the touch and BOOT once at its top, works for the frame's
 * length and services again inside its delay(). Frames of 5 ms, 20 ms and
 * 400 ms, and one service a wait or three.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I include -I host -I host/src -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/host_input_keys_test.cpp host/src/HostInput.cpp -o host_input_keys_test && ./host_input_keys_test
 */

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "HostConsole.h"
#include "HostInput.h"
#include "HostLed.h"
#include "HostPhones.h"
#include "HostRuntime.h"
#include "PhoneJoinCard.h"
#include "hal/Watchdog.h"
#include "ui/Ui.h"

namespace {

uint32_t frameLength = 0;
int servicesAWait = 1;
const char* running = "";

#define CHECK(cond)                                                                                   \
    do {                                                                                              \
        if (!(cond)) {                                                                                \
            std::printf("FAILED line %d (%s, frames of %u ms, %d services): %s\n", __LINE__, running, \
                        static_cast<unsigned>(frameLength), servicesAWait, #cond);                    \
            std::exit(1);                                                                             \
        }                                                                                             \
    } while (0)

/* The screen: five columns and three rows of controls, 40 px square and 60
 * apart; a Next at 300,230 and a padlock at 200,5, which are not stops. */
constexpr int COLS = 5, ROWS = 3;
int cellX(int c) { return 10 + c * 60; }
int cellY(int r) { return 40 + r * 60; }
constexpr int NEXT_X = 300, NEXT_Y = 230, LOCK_X = 200, LOCK_Y = 5;
constexpr int PREV_X = 20, PREV_Y = 230;

/* Whether the screen has a Prev as well, which makes it one with pages; and
 * whether it is a game, whose Prev and Next are not pages. */
bool prevShown = false;
bool aGame = false;

TFT_eSPI glass;

/* What HostPhones says to a press a phone made, asked as it lands: yes or
 * no, or yes until one press has reached the firmware, which is a wrong PIN
 * starting the wait. */
bool phoneMay = true;
bool noMoreAfterOne = false;

/* The phones' join card, which hears of every press on the console first: the
 * real one's rules, with its buttons left out. */
PhoneJoinCard::Card card;
uint32_t cardNow = 0;

/* A press a phone typed is down, or was a moment ago; how many frames one is
 * said to last; and what HostInput said, a frame at a time, about whether the
 * console has a press of its own (HostPhonesPress.cpp is phone_press_test's). */
int phonesFramesLeft = 0;
const char* keyWords = nullptr;   // a letter for each cell, once a case has set it
bool phonesWant = false;        // one is waiting to go down
constexpr int PHONES_FRAMES = 3;
std::vector<bool> consoleBusy;

}   // namespace

/* ---- What HostInput asks of the rest of the host. ---- */

int TFT_eSPI::focusTargets(FocusBox* out, int max) const {
    int n = 0;
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS && n < max; ++c) {
            FocusBox b{};
            b.x0 = static_cast<int16_t>(cellX(c));
            b.y0 = static_cast<int16_t>(cellY(r));
            b.x1 = static_cast<int16_t>(cellX(c) + 39);
            b.y1 = static_cast<int16_t>(cellY(r) + 39);
            b.outline = 0xFFFF;   // drawn as a button: the ring reads no frame, which is empty here
            b.drawn = true;
            static char label[ROWS * COLS][2];
            label[n][0] = keyWords != nullptr ? keyWords[n] : '\0';
            b.label = label[n];
            out[n++] = b;
        }
    }
    return n;
}
bool TFT_eSPI::pagerTarget(bool next, int16_t& fx, int16_t& fy) const {
    fx = next ? NEXT_X : PREV_X;
    fy = next ? NEXT_Y : PREV_Y;
    return next || prevShown;   // a Next with no Prev: a page key works, a row's end turns nothing
}
bool TFT_eSPI::iconTarget(Icon icon, int16_t& fx, int16_t& fy) const {
    fx = LOCK_X;
    fy = LOCK_Y;
    return icon == Icon::Lock;
}
bool TFT_eSPI::backTarget(int16_t&, int16_t&) const { return false; }
bool TFT_eSPI::pageOnTarget(int16_t&, int16_t&) const { return false; }
/* The control the screen names as the one to go on with (issue 157): a cell,
 * or none, and how many times another has been named. */
namespace {
int namedC = -1, namedR = -1;
uint32_t namedEpoch = 0;
bool covered = false;   // the saver, sleep or the lock screen is over the screen
const char* screenUp = "Test";
}   // namespace
bool TFT_eSPI::nextStopTarget(int16_t& fx, int16_t& fy) const {
    if (namedC < 0) return false;
    fx = static_cast<int16_t>(cellX(namedC) + 20);
    fy = static_cast<int16_t>(cellY(namedR) + 20);
    return true;
}
bool TFT_eSPI::nextTabTarget(int16_t&, int16_t&) const { return false; }
bool TFT_eSPI::scrollArea(ScrollArea&) const { return false; }
bool TFT_eSPI::paintClipFrame(int16_t&, int16_t&, int16_t&, int16_t&) const { return false; }

namespace HostPhones {
int stops(int16_t*, int16_t*, int16_t*, int16_t*, int) { return 0; }
bool covers() { return false; }
bool back() { return false; }
bool frameBegins(uint32_t, bool busy) {
    consoleBusy.push_back(busy);
    if (phonesFramesLeft > 0) --phonesFramesLeft;
    if (phonesFramesLeft == 0 && phonesWant && !busy) {
        phonesWant = false;
        phonesFramesLeft = PHONES_FRAMES;
    }
    return phonesFramesLeft > 0;
}
bool tap(uint32_t, int16_t&, int16_t&) { return false; }
bool padFinger(int16_t&, int16_t&) { return false; }
bool claims(uint32_t, bool, int16_t, int16_t) { return false; }
bool mayPress(uint32_t, int16_t, int16_t) { return phoneMay; }
int stickUses = 0;   // pushes of a stick told on as use of the console
void noteLocalUse() { ++stickUses; }
bool noteLocalInput(bool worksCard) { return card.pressed(cardNow, worksCard); }
}   // namespace HostPhones
namespace HostRuntime {
bool gameUp() { return aGame; }
}   // namespace HostRuntime
namespace HostLed {
void showBattery() {}
}
namespace HostConsole {
const Profile& detect() {
    static Profile p;
    return p;
}
Source source() { return Source::Computer; }
}   // namespace HostConsole
namespace Watchdog {
const char* context() { return screenUp; }
}
namespace Ui {
uint32_t nextStopEpoch() { return namedEpoch; }
bool screenAway() { return covered; }
bool wrapStops() { return false; }
// The runtime counts its changes of screen; here a screen changes with its name.
uint32_t screenEpoch() {
    static const char* seen = screenUp;
    static uint32_t changes = 0;
    if (!covered && screenUp != seen) {
        seen = screenUp;
        ++changes;
    }
    return changes;
}
Theme currentTheme() { return Theme{}; }
uint8_t cornerRadius() { return 4; }
uint16_t bg() { return 0x0000; }
uint16_t surface() { return 0x1082; }
uint16_t text() { return 0xFFFF; }
uint16_t barText() { return 0xFFFF; }
uint16_t accent() { return 0x07FF; }
uint16_t warning() { return 0xFD20; }
uint16_t success() { return 0x07E0; }
uint16_t error() { return 0xF800; }
}   // namespace Ui

namespace {

using HostInput::Dir;
using HostFocus::Box;

/* ---- The host's loop. The clock runs on from one case to the next, as
 * HostInput's own state does. ---- */
uint32_t now = 1000;

struct Event {
    uint32_t at;
    std::function<void()> act;
};
std::vector<Event> events;
size_t nextEvent = 0;

struct Press {
    int x, y;
};
std::vector<Press> touches;   // each press edge the firmware saw, and where
int homes = 0;                // BOOT's press edges
int homeFrames = 0;           // frames it was down in
int moves = 0;                // times the selector changed control
bool touchWas = false, homeWas = false;
Box ring;
int frames = 0;               // since the start, and the ones the last edges came in
int touchFrame = 0, homeFrame = 0, firstHomeFrame = 0;

void service() {
    cardNow = now;
    while (nextEvent < events.size() && events[nextEvent].at <= now) events[nextEvent++].act();
    HostInput::step(now);
    const HostInput::Overlay o = HostInput::overlay(now);
    if (o.selector && !o.box.same(ring)) {
        ring = o.box;
        ++moves;
    }
}

void frame() {
    service();
    ++frames;
    HostInput::frameBegins(now);
    const HostPlatform::Contact c = HostInput::contact(now);
    if (c.down && !touchWas) {
        touches.push_back(Press{c.x, c.y});
        touchFrame = frames;
        if (noMoreAfterOne) phoneMay = false;
    }
    touchWas = c.down;
    const bool home = HostInput::homeHeld(now);
    if (home && !homeWas) {
        if (++homes == 1) firstHomeFrame = frames;
        homeFrame = frames;
    }
    if (home) ++homeFrames;
    homeWas = home;
    now += frameLength;
    for (int i = 0; i < servicesAWait; ++i) service();
}

/* Play `e`, whose times are from the start of a frame, then let everything
 * settle: every queued press down and up. */
void play(std::vector<Event> e) {
    touches.clear();
    homes = homeFrames = moves = 0;
    for (Event& one : e) one.at += now;
    events = std::move(e);
    nextEvent = 0;
    const uint32_t last = events.empty() ? now : events.back().at;
    while (now <= last) frame();
    const uint32_t until = now + 2000 + 24 * frameLength;
    while (now < until) frame();
    CHECK(nextEvent == events.size());
    CHECK(!touchWas && !homeWas);
}

Event key(uint32_t at, Dir d, bool down) {
    return Event{at, [d, down] { HostInput::key(d, down); }};
}
Event pad(uint32_t at, Dir d, bool down) {
    return Event{at, [d, down] { HostInput::dpad(d, down, now); }};
}
Event ok(uint32_t at, bool down) {
    return Event{at, [down] { HostInput::keyTouch(down); }};
}
Event home(uint32_t at, bool down) {
    return Event{at, [down] { HostInput::keyHome(down); }};
}
Event padHome(uint32_t at, bool down) {
    return Event{at, [down] { HostInput::control(HostControls::B, down, now); }};
}
Event script(uint32_t at, const char* name, uint32_t hold) {
    return Event{at, [name, hold] { CHECK(HostInput::scriptKey(name, hold, now)); }};
}

/* Whether the selector is on column `c`, row `r`. */
bool on(int c, int r) { return ring.x0 == cellX(c) && ring.y0 == cellY(r); }
bool pressedCell(const Press& p, int c, int r) {
    return p.x >= cellX(c) && p.x < cellX(c) + 40 && p.y >= cellY(r) && p.y < cellY(r) + 40;
}

/* The selector to the middle of the grid, one short press at a time. */
void toMiddle() {
    running = "to the middle";
    play({key(1, Dir::Up, true), key(2, Dir::Up, false)});   // brings it up, if it was away
    for (int i = 0; i < 8 && !on(2, 1); ++i) {
        Dir d = Dir::Up;
        if (ring.y0 < cellY(1)) d = Dir::Down;
        else if (ring.y0 == cellY(1)) d = ring.x0 < cellX(2) ? Dir::Right : Dir::Left;
        play({key(1, d, true), key(2, d, false)});
        CHECK(moves == 1);
    }
    CHECK(on(2, 1));
}

/* Two arrows overlapping: each is one step, whichever is let go first. */
void rolledArrows() {
    struct Roll {
        Dir first, second;
        int c, r;   // where one step of each ends, from 2,1
    };
    const Roll ROLLS[] = {{Dir::Up, Dir::Right, 3, 0},  {Dir::Down, Dir::Right, 3, 2}, {Dir::Left, Dir::Down, 1, 2},
                          {Dir::Right, Dir::Down, 3, 2}, {Dir::Up, Dir::Left, 1, 0},    {Dir::Right, Dir::Up, 3, 0}};
    for (auto press : {key, pad}) {
        for (const Roll& roll : ROLLS) {
            toMiddle();
            running = "rolled: the first let go first";
            play({press(1, roll.first, true), press(60, roll.second, true), press(110, roll.first, false),
                  press(170, roll.second, false)});
            CHECK(moves == 2);
            CHECK(on(roll.c, roll.r));
            toMiddle();
            running = "rolled: the second let go first";
            play({press(1, roll.first, true), press(60, roll.second, true), press(110, roll.second, false),
                  press(170, roll.first, false)});
            CHECK(moves == 2);
            CHECK(on(roll.c, roll.r));
        }
    }
    /* Left held and Right pressed over it: there and back, not back twice. */
    toMiddle();
    running = "left, and right over it";
    play({key(1, Dir::Left, true), key(60, Dir::Right, true), key(110, Dir::Right, false),
          key(170, Dir::Left, false)});
    CHECK(moves == 2);
    CHECK(on(2, 1));
    /* The one still held does repeat, once its time has come. */
    toMiddle();
    running = "rolled, then held";
    play({key(1, Dir::Up, true), key(60, Dir::Right, true), key(110, Dir::Up, false),
          key(3000, Dir::Right, false)});
    CHECK(on(4, 0));
}

/* Home from a remote or the pad, let go at once: always one press. */
void shortHome() {
    for (auto press : {home, padHome}) {
        running = "a short Home";
        play({press(1, true), press(3, false)});
        CHECK(homes == 1);
        CHECK(homeFrames >= 1);
        running = "two Homes inside one slow frame";
        play({press(1, true), press(3, false), press(5, true), press(7, false)});
        CHECK(homes == 2);
        running = "Home held";
        play({press(1, true), press(1500, false)});
        CHECK(homes == 1);
        CHECK(homeFrames * static_cast<int>(frameLength) >= 1500 - 2 * static_cast<int>(frameLength));
    }
    CHECK(touches.empty());
}

/* OK and arrows are taken in the order they were pressed. */
void okInOrder() {
    toMiddle();
    running = "OK, then Right";
    play({ok(1, true), ok(2, false), key(3, Dir::Right, true), key(4, Dir::Right, false)});
    CHECK(touches.size() == 1 && pressedCell(touches[0], 2, 1));
    CHECK(on(3, 1) && moves == 1);
    toMiddle();
    running = "Right twice, then OK";
    play({key(1, Dir::Right, true), key(2, Dir::Right, false), key(3, Dir::Right, true),
          key(4, Dir::Right, false), ok(5, true), ok(6, false)});
    CHECK(touches.size() == 1 && pressedCell(touches[0], 4, 1));
    CHECK(on(4, 1) && moves == 2);
    toMiddle();
    running = "OK, Left, OK, Up";
    play({ok(1, true), ok(2, false), key(3, Dir::Left, true), key(4, Dir::Left, false), ok(5, true),
          ok(6, false), key(7, Dir::Up, true), key(8, Dir::Up, false)});
    CHECK(touches.size() == 2 && pressedCell(touches[0], 2, 1) && pressedCell(touches[1], 1, 1));
    CHECK(on(1, 0) && moves == 2);
    toMiddle();
    running = "a script's Right, then A";
    play({script(1, "right", 5), script(2, "a", 5)});
    CHECK(touches.size() == 1 && pressedCell(touches[0], 3, 1));
    /* A held, and an arrow while it is: the finger is down, then moves. */
    toMiddle();
    running = "OK held, then Right";
    play({ok(1, true), key(2, Dir::Right, true), key(3, Dir::Right, false), ok(1500, false)});
    CHECK(touches.size() == 1 && pressedCell(touches[0], 2, 1));
    CHECK(on(3, 1));
    /* An arrow held, and OK as its repeat comes due: OK lands on what the
     * selector was on when it was pressed, whatever the moment. */
    for (uint32_t at = 5; at < 1600; at += 45) {
        toMiddle();
        running = "Right held, then OK";
        Box before;
        play({key(1, Dir::Right, true), Event{at, [&before] { before = ring; HostInput::keyTouch(true); }},
              ok(at + 1, false), key(5000, Dir::Right, false)});
        CHECK(touches.size() == 1);
        /* The press itself may not have stepped yet: OK waits for it. */
        if (at > frameLength + 1) CHECK(touches[0].x >= before.x0 && touches[0].x <= before.x1);
        CHECK(on(4, 1));
    }
}

/* A tap on a control, Home and OK made in one frame: each its own press, in
 * the order the keys went down. */
void pressesInOrder() {
    const auto next = [](uint32_t at) { return Event{at, [] { HostInput::pressPager(true, now); }}; };
    toMiddle();
    running = "OK, then Next";
    play({ok(1, true), ok(2, false), next(3)});
    CHECK(touches.size() == 2 && pressedCell(touches[0], 2, 1) && touches[1].x == NEXT_X);
    running = "Next, then OK";
    play({next(1), ok(2, true), ok(3, false)});
    CHECK(touches.size() == 2 && touches[0].x == NEXT_X && pressedCell(touches[1], 2, 1));
    running = "OK, then Home";
    play({ok(1, true), ok(2, false), home(3, true), home(4, false)});
    CHECK(touches.size() == 1 && homes == 1 && touchFrame < homeFrame);
    running = "Home, then OK";
    play({home(1, true), home(2, false), ok(3, true), ok(4, false)});
    CHECK(touches.size() == 1 && homes == 1 && homeFrame < touchFrame);
    running = "Home twice, then OK";
    play({home(1, true), home(2, false), home(3, true), home(4, false), ok(5, true), ok(6, false)});
    CHECK(touches.size() == 1 && homes == 2 && homeFrame < touchFrame);
    CHECK(touchFrame - firstHomeFrame <= 5);   // frames, not 200 ms each
    running = "Home while OK is held";
    play({ok(1, true), home(900, true), home(901, false), ok(4000, false)});
    CHECK(homes == 1 && homeFrame - touchFrame <= 900 / static_cast<int>(frameLength) + 3);
}

/* The keys that press a control of the screen's own. */
void controlKeys() {
    running = "Next twice";
    play({Event{1, [] { HostInput::pressPager(true, now); }}, Event{2, [] { HostInput::pressPager(true, now); }}});
    CHECK(touches.size() == 2 && touches[0].x == NEXT_X && touches[1].y == NEXT_Y);
    running = "R1 and R2 on the pad";
    play({Event{1, [] { HostInput::control(HostControls::R1, true, now); }},
          Event{2, [] { HostInput::control(HostControls::R1, false, now); }},
          Event{3, [] { HostInput::trigger(false, 32000, now); }}, Event{4, [] { HostInput::trigger(false, 0, now); }}});
    CHECK(touches.size() == 2 && touches[0].x == NEXT_X && touches[1].x == LOCK_X);
    running = "Back where the screen has none";
    play({Event{1, [] { HostInput::pressBack(now); }}});
    CHECK(homes == 1 && touches.empty());
}

/* A phone's keys, in the same order as the console's own, and refused one by
 * one as they land without taking the console's with them. */
void phoneKeys() {
    const auto phone = [](Event e) {
        const std::function<void()> act = e.act;
        e.act = [act] {
            HostInput::fromPhone(true);
            act();
            HostInput::fromPhone(false);
        };
        return e;
    };
    const auto next = [](uint32_t at) { return Event{at, [] { HostInput::pressPager(true, now); }}; };
    toMiddle();
    running = "a phone's OK, Right, then the console's OK";
    play({phone(ok(1, true)), phone(ok(2, false)), key(3, Dir::Right, true), key(4, Dir::Right, false),
          ok(5, true), ok(6, false)});
    CHECK(touches.size() == 2 && pressedCell(touches[0], 2, 1) && pressedCell(touches[1], 3, 1));
    toMiddle();
    running = "a phone's OK and Next refused, then the console's";
    phoneMay = false;
    play({phone(ok(1, true)), phone(ok(2, false)), phone(next(3)), ok(4, true), ok(5, false), next(6)});
    CHECK(touches.size() == 2 && pressedCell(touches[0], 2, 1) && touches[1].x == NEXT_X);
    running = "the console's OK held, a phone's refused meanwhile";
    play({ok(1, true), phone(ok(900, true)), phone(ok(901, false)), ok(3000, false)});
    CHECK(touches.size() == 1);
    running = "a phone's OK held and refused, the console's meanwhile";
    play({phone(ok(1, true)), ok(900, true), ok(901, false), phone(ok(3000, false))});
    CHECK(touches.size() == 1);
    /* Five sent at once, and the first is the one that starts the wait. */
    running = "a phone's OKs still queued when it may press no more";
    phoneMay = noMoreAfterOne = true;
    std::vector<Event> five;
    for (uint32_t i = 0; i < 5; ++i) {
        five.push_back(phone(ok(1 + 2 * i, true)));
        five.push_back(phone(ok(2 + 2 * i, false)));
    }
    play(five);
    CHECK(touches.size() == 1);
    phoneMay = true;
    noMoreAfterOne = false;
}

/* A press a phone typed is down when the console's own key is pressed: the
 * console's waits for that one to be over, and for no more of them. Each is a
 * press of its own, where two at once would be one touch to the firmware. */
void aTypedPressIsWaitedFor() {
    const auto next = [](uint32_t at) { return Event{at, [] { HostInput::pressPager(true, now); }}; };
    const auto typed = [](uint32_t at) { return Event{at, [] { phonesWant = true; }}; };
    struct One {
        const char* what;
        std::vector<Event> press;
    };
    const One ONES[] = {{"OK while a typed key is down", {ok(1, true), ok(2, false)}},
                        {"Next while a typed key is down", {next(1)}},
                        {"Home while a typed key is down", {home(1, true), home(2, false)}}};
    for (const One& one : ONES) {
        toMiddle();
        running = one.what;
        phonesWant = true;
        frame();                                // the typed key goes down
        CHECK(phonesFramesLeft == PHONES_FRAMES);
        consoleBusy.clear();
        const int before = frames;
        std::vector<Event> press = one.press;
        press.push_back(typed(3));              // and another is asked for after the console's
        play(press);
        CHECK(static_cast<int>(touches.size()) + homes == 1);
        const int came = (homes ? firstHomeFrame : touchFrame) - before;
        CHECK(came == PHONES_FRAMES);           // the frame the typed one is over in
        /* The console's is said to be there from the frame after it was made
         * until it is over, so the second typed key goes down after it. */
        CHECK(consoleBusy[came - 1]);
        CHECK(!phonesWant && phonesFramesLeft == 0);
        CHECK(!consoleBusy.back());
    }
    running = "OK held, and a key typed meanwhile";
    toMiddle();
    consoleBusy.clear();
    phonesWant = false;
    std::vector<Event> held = {ok(1, true), typed(300 + frameLength), ok(2000 + 2 * frameLength, false)};
    held.push_back(Event{1900 + 2 * frameLength, [] { CHECK(phonesWant); }});   // still waiting
    std::sort(held.begin(), held.end(), [](const Event& a, const Event& b) { return a.at < b.at; });
    play(held);
    CHECK(touches.size() == 1 && !phonesWant);
    /* An arrow is no press, and nothing waits for one. */
    running = "an arrow while a typed key is down";
    toMiddle();
    consoleBusy.clear();
    phonesWant = true;
    play({key(1, Dir::Right, true), key(2, Dir::Right, false)});
    CHECK(on(3, 1) && moves == 1 && !phonesWant);
    for (const bool busy : consoleBusy) CHECK(!busy);
}

/* The phones' join card is up. A press on the console puts away one the
 * console raised, and does nothing else: what is under it cannot be seen. One
 * somebody asked for is worked with the arrows and OK, and goes for any other
 * control. */
void joinCard() {
    const auto trigger = [](uint32_t at, int16_t value) {
        return Event{at, [value] { HostInput::trigger(false, value, now); }};
    };
    const auto padA = [](uint32_t at, bool down) {
        return Event{at, [down] { HostInput::control(HostControls::A, down, now); }};
    };
    const std::vector<std::vector<Event>> presses = {
        {padA(1, true), padA(900, false)},
        {pad(1, Dir::Right, true), pad(3000, Dir::Right, false)},   // held: no repeat either
        {padHome(1, true), padHome(2, false)},
        {trigger(1, 32000), trigger(2, 0)},                         // R2, an axis
        {script(1, "right", 3000)},
        {script(1, "a", 900)},
        {script(1, "home", 5)},
    };
    for (const std::vector<Event>& press : presses) {
        toMiddle();
        running = "a press while the console's own card is up";
        card.raise(true);
        card.drawable(now, true);
        play(press);
        CHECK(!card.wanted());
        CHECK(touches.empty() && homes == 0 && moves == 0);
        CHECK(on(2, 1));
        running = "the same press again, with the card gone";
        play(press);
        CHECK(touches.size() + static_cast<size_t>(homes) + static_cast<size_t>(moves) >= 1);
    }
    /* Asked for: an arrow and OK are its own. (Where OK lands is then for
     * HostPhones::claims(), which this panel has no card to answer with.) */
    const auto ask = [] { card.ask(now, true); };
    toMiddle();
    running = "an arrow, then OK, with a card somebody asked for";
    ask();
    play({pad(1, Dir::Right, true), pad(2, Dir::Right, false), padA(3, true), padA(4, false)});
    CHECK(moves == 1 && touches.size() == 1 && pressedCell(touches[0], 3, 1));
    CHECK(card.wanted());
    card.hide();
    for (const std::vector<Event>& press :
         {std::vector<Event>{padHome(1, true), padHome(2, false)},
          std::vector<Event>{trigger(1, 32000), trigger(2, 0)}, std::vector<Event>{script(1, "next", 5)}}) {
        running = "any other control, with a card somebody asked for";
        ask();
        play(press);
        CHECK(!card.wanted());
        CHECK(touches.empty() && homes == 0);
    }
}

/* Issue 157: after keys, the selector is on the control a screen names as
 * soon as it names it, without a press; a held OK does not carry over to it;
 * a new screen naming nothing gets its first control; and after a finger no
 * ring comes up by itself. */
void namedControl() {
    const auto name = [](int c, int r) {
        return Event{1, [c, r] {
                         namedC = c;
                         namedR = r;
                         ++namedEpoch;
                     }};
    };
    toMiddle();
    running = "a control named, after keys";
    play({name(4, 2)});
    CHECK(on(4, 2));
    CHECK(touches.empty() && homes == 0);

    running = "a control named while OK is held";
    std::vector<Event> held{ok(1, true), name(0, 0), ok(900, false)};
    held[1].at = 300;
    play(held);
    CHECK(touches.size() == 1);
    CHECK(pressedCell(touches[0], 4, 2));   // OK was on the control it was pressed on
    CHECK(on(0, 0));                        // and the selector went on once it was let go

    /* Issue 368: the launcher named the game just left, and the arrow pressed
     * in that moment was taken back. Named and drawn, then named and not
     * drawn yet, which is waited for. */
    for (int row : {2, ROWS + 1}) {
        toMiddle();
        running = "an arrow as a control is named";
        play({name(4, row), key(1, Dir::Right, true), key(2, Dir::Right, false)});
        CHECK(on(3, 1));
        CHECK(touches.empty() && homes == 0);
    }

    running = "a new screen that names nothing";
    toMiddle();
    namedC = namedR = -1;
    play({Event{1, [] { screenUp = "Another"; }}});
    CHECK(on(0, 0));
    CHECK(touches.empty());

    /* Issue 302: the lock screen is not another screen, so the selector is
     * where it was once it has gone, whatever the screen named before it. */
    running = "after the lock screen it is where it was";
    toMiddle();
    const Box before = ring;
    CHECK(!on(0, 0));
    play({name(4, 2)});
    toMiddle();
    play({Event{1, [] { covered = true; screenUp = "Locked"; }}});
    play({Event{1, [] { covered = false; screenUp = "Another"; }}});
    CHECK(ring.same(before));
    CHECK(HostInput::overlay(now).selector);
    CHECK(touches.empty());
    namedC = namedR = -1;

    running = "after a finger, nothing comes up by itself";
    toMiddle();
    play({Event{1, [] { HostInput::mouseButton(true, 50, 50); }},
          Event{40, [] { HostInput::mouseButton(false, 50, 50); }}});
    moves = 0;
    const Box was = ring;
    play({name(3, 0), Event{2, [] { screenUp = "Test"; }}});
    CHECK(moves == 0);
    CHECK(!HostInput::overlay(now).selector);
    CHECK(ring.same(was));

    running = "the first key after a finger goes to the named control";
    play({key(1, Dir::Down, true), key(60, Dir::Down, false)});
    CHECK(on(3, 0));
    CHECK(touches.empty());
    touches.clear();
    namedC = namedR = -1;
}

/* Issue 398: a finger drawn quickly to the side, an arrow past the end of a
 * row and a stick held against the side turn the page of a screen that has
 * pages, and never press a game's own Prev or Next: the bar of an A opened
 * the Z. L1 and R1 are keys for it and work in a game too. */
void pagesOutsideGames() {
    const auto atNext = [](const Press& p) { return p.x == NEXT_X && p.y == NEXT_Y; };
    prevShown = true;
    for (bool game : {false, true}) {
        aGame = game;
        toMiddle();
        running = game ? "an arrow past the end of a row, in a game" : "an arrow past the end of a row";
        for (int i = 0; i < 2; ++i) play({key(1, Dir::Right, true), key(2, Dir::Right, false)});
        CHECK(on(4, 1));
        play({key(1, Dir::Right, true), key(2, Dir::Right, false)});
        if (game) {
            CHECK(touches.empty() && on(4, 1));
        } else {
            CHECK(touches.size() == 1 && atNext(touches[0]) && on(0, 1));
        }
        running = game ? "the page key, in a game" : "the page key";
        play({script(1, "next", 5)});
        CHECK(touches.size() == 1 && atNext(touches[0]));

        // In 400 ms frames the whole stroke falls between two looks at it.
        if (frameLength > 20) continue;
        running = game ? "a quick stroke to the side, in a game" : "a quick stroke to the side";
        std::vector<Event> stroke{{1, [] { HostInput::mouseButton(true, 150, 120); }}};
        for (int i = 1; i <= 5; ++i) {
            stroke.push_back({static_cast<uint32_t>(1 + 25 * i), [i] { HostInput::mouseMove(150 - 20 * i, 120); }});
        }
        stroke.push_back({160, [] { HostInput::mouseButton(false, 50, 120); }});
        play(stroke);
        CHECK(touches.size() == 1);
        CHECK(game ? pressedCell(touches[0], 2, 1) : atNext(touches[0]));
    }
    prevShown = aGame = false;
}

/* The same for a stick held over to the right for two seconds. */
void stickAtTheSide() {
    prevShown = true;
    for (bool game : {false, true}) {
        aGame = game;
        running = game ? "a stick held against the side, in a game" : "a stick held against the side";
        play({Event{1, [] { HostInput::stickAxis(0, 32767, now); }},
              Event{4000, [] { HostInput::stickAxis(0, 0, now); }}});
        CHECK(game ? touches.empty() : !touches.empty());
        for (const Press& p : touches) CHECK(p.x == NEXT_X && p.y == NEXT_Y);
    }
    prevShown = aGame = false;
}

/* Every word on the panel turning into another is a new question, which puts
 * the selector away -- but on the keyboard a console nearby is named on it is
 * the first letter typed, and the next arrow goes on from that key. */
void capitalsTurnSmall() {
    running = "a letter typed in a name leaves the selector on its key";
    for (const char* screen : {"Test", "Nearby"}) {
        keyWords = "QWERTYUIOPASDFG";
        screenUp = screen;
        toMiddle();
        play({Event{100, [] {}}, key(1, Dir::Right, true), key(60, Dir::Right, false), Event{2000, [] {}}});
        const Box at = ring;
        CHECK(HostInput::overlay(now).selector);
        play({Event{1, [] { keyWords = "qwertyuiopasdfg"; }}, Event{200, [] {}}});
        CHECK(HostInput::overlay(now).selector == (std::string(screen) == "Nearby"));
        CHECK(ring.same(at));
    }
    keyWords = nullptr;
    screenUp = "Test";
    toMiddle();
    touches.clear();
}

/* The firmware never hears of a stick, so a push of one is told on as use of
 * the console: once however far it goes and however long it is held, and never
 * for one that only drifts, or a console in a bag would stay awake. */
void aStickIsUse() {
    using HostInput::stickAxis;
    using HostPhones::stickUses;
    for (uint8_t axis : {0, 1, 2, 3}) {   // a gamepad with everything has two
        for (int way : {1, -1}) {
            const auto to = [&](int value) { stickAxis(axis, static_cast<int16_t>(way * value), now); };
            running = "a stick that drifts";
            stickUses = 0;
            for (int value : {900, 7900, 9000, 15900, 3000, 15999, 0}) to(value);
            CHECK(stickUses == 0);
            running = "a stick pushed over, held and let go";
            for (int value : {9000, 17000, 32000, 20000, 9000, 32767, 8100, 30000}) to(value);
            CHECK(stickUses == 1);
            to(0);
            CHECK(stickUses == 1);
            running = "and pushed again";
            to(32767);
            to(0);
            CHECK(stickUses == 2);
        }
    }
    running = "a stick this console does not have";
    stickUses = 0;
    HostInput::useControls(HostControls::ALL & ~(HostControls::maskOf(HostControls::LStick) |
                                                 HostControls::maskOf(HostControls::RStick)));
    for (uint8_t axis : {0, 1, 2, 3}) {
        stickAxis(axis, 32767, now);
        stickAxis(axis, 0, now);
    }
    CHECK(stickUses == 0);
    HostInput::useControls(HostControls::ALL);
}

}   // namespace

int main() {
    HostInput::setFrame(320, 240, 1);
    HostInput::attachPanel(&glass);
    for (uint32_t ms : {5u, 20u, 400u}) {
        for (int services : {1, 3}) {
            frameLength = ms;
            servicesAWait = services;
            rolledArrows();
            shortHome();
            okInOrder();
            pressesInOrder();
            controlKeys();
            phoneKeys();
            aTypedPressIsWaitedFor();
            joinCard();
            namedControl();
            pagesOutsideGames();
            capitalsTurnSmall();
        }
    }
    frameLength = 20;
    stickAtTheSide();
    aStickIsUse();
    std::printf("host_input_keys_test: all passed\n");
    return 0;
}
