// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Every key press reaches the screen exactly once, whatever a frame costs.
 * Built against host/src/HostFrameTaps.h (pure, header-only), driven the way
 * HostInput.cpp and HostMain.cpp drive it: frameBegins() before each of the
 * firmware's loops, which reads the touch once at its top, and the host's
 * service() -- where keys are read and the selector steps -- at the end of
 * each frame and, in a frame that waits, inside its delay(). Frames of 5 ms,
 * 20 ms (the budget) and 400 ms (a full repaint on a slow Pi, or any frame
 * under the sanitizers). HostInput.cpp's own use of it is
 * host_input_keys_test.cpp's, and what phones type, answer and touch is
 * phone_press_test.cpp's.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/host_frame_taps_test.cpp -o frame_taps_test && ./frame_taps_test
 */

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "HostFrameTaps.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

using namespace HostFrameTaps;

namespace {

constexpr uint32_t FIRST_REPEAT_MS = 350;   // HostInput's FOCUS_REPEAT_AFTER_MS
constexpr uint32_t REPEAT_MS = 130;         // and FOCUS_REPEAT_MS

/* A key on the remote: which, when it goes down and when it comes up. */
enum class Kind { Tap, Arrow, Home, A, Wake };
struct KeyEvent {
    uint32_t at;
    Kind kind;
    bool down;
};

/* The host and the firmware, as HostMain.cpp runs them. */
struct Console {
    uint32_t frameMs;
    int servicesPerWait;   // services in one millisecond at the end of a frame
    uint32_t now = 1000;
    uint32_t frame = 0;

    Taps taps;
    Taps home{200, 0};   // HostInput's homeTaps: WAKE_PULSE_MS down
    Taps a{0, 0};        // HostInput's aPresses
    Pulse wake;
    Arrows arrows;
    bool arrowHeld = false, aHeld = false;
    uint32_t lastStep = 0;

    std::vector<KeyEvent> events;
    size_t nextEvent = 0;

    /* What the firmware saw. */
    bool touchWas = false, homeWas = false;
    int touchPresses = 0, homePresses = 0;
    int framesDown = 0;
    /* What the selector did, and in which frame. */
    int steps = 0, repeats = 0;
    std::vector<uint32_t> stepFrames;

    Console(uint32_t ms, int services) : frameMs(ms), servicesPerWait(services) {}

    /* HostPlatform::service(): read what has arrived, then HostInput::step(). */
    void service() {
        while (nextEvent < events.size() && events[nextEvent].at <= now) {
            const KeyEvent& e = events[nextEvent++];
            switch (e.kind) {
                case Kind::Tap:   // Back, Tab, a page key: a tap as it goes down
                    if (e.down) CHECK(taps.push(160, 200));
                    break;
                case Kind::Arrow:
                    if (e.down && !arrowHeld) arrows.pressed(1, 0);
                    arrowHeld = e.down;
                    break;
                case Kind::Home:   // Back on a screen with no Back: a BOOT press
                    if (e.down) CHECK(home.push());
                    break;
                case Kind::A:   // HostInput's aChanged()
                    if (e.down && !aHeld) CHECK(a.push());
                    a.hold(e.down);
                    aHeld = e.down;
                    break;
                case Kind::Wake:   // a button in the dark
                    if (e.down) wake.start(now, frame, 200);
                    break;
            }
        }
        CHECK(stepSeconds(now, lastStep) <= LONGEST_STEP_MS / 1000.0f);
        lastStep = now;
        const ArrowStep s = arrows.step(arrowHeld ? 1 : 0, 0, now, frame, FIRST_REPEAT_MS, REPEAT_MS);
        if (s.any()) {
            ++steps;
            if (s.repeat) ++repeats;
            stepFrames.push_back(frame);
        }
    }

    /* One loop of the firmware's: frameBegins(), the touch and BOOT read at
     * its top, the work, then the services of its wait. */
    void runFrame() {
        ++frame;
        taps.frameBegins(now);
        home.frameBegins(now);
        a.frameBegins(now);
        int16_t x = 0, y = 0;
        const bool touch = taps.down(x, y) || a.down();
        if (touch && !touchWas) ++touchPresses;
        if (touch) ++framesDown;
        touchWas = touch;
        const bool boot = home.down() || wake.on(now, frame);
        if (boot && !homeWas) ++homePresses;
        homeWas = boot;
        now += frameMs;
        for (int i = 0; i < servicesPerWait; ++i) service();   // same millisecond: 0 ms apart
    }

    void runUntil(uint32_t t) {
        while (now < t) runFrame();
    }
};

/* Presses of `kind`, each held `holdMs`, `everyMs` apart, from t = 1100. */
std::vector<KeyEvent> presses(Kind kind, int count, uint32_t holdMs, uint32_t everyMs) {
    std::vector<KeyEvent> out;
    for (int i = 0; i < count; ++i) {
        const uint32_t at = 1100 + static_cast<uint32_t>(i) * everyMs;
        out.push_back({at, kind, true});
        out.push_back({at + holdMs, kind, false});
    }
    return out;
}

const uint32_t FRAMES[] = {5, 20, 400};
const int SERVICES[] = {1, 3};   // one service a wait, or three in one millisecond

void tapsArriveOnce() {
    for (uint32_t ms : FRAMES) {
        for (int sv : SERVICES) {
            /* Ten presses of Back, each let go after 30 ms. */
            Console c(ms, sv);
            c.events = presses(Kind::Tap, 10, 30, 250);
            c.runUntil(1100 + 10 * 250 + 20 * ms + 2000);
            CHECK(c.touchPresses == 10);
            CHECK(c.taps.idle());
            /* Each was down for at least one whole frame. */
            CHECK(c.framesDown >= 10);

            /* Three pressed inside 40 ms: the second must not cut the first short. */
            Console q(ms, sv);
            q.events = presses(Kind::Tap, 3, 10, 15);
            q.runUntil(1100 + 20 * ms + 2000);
            CHECK(q.touchPresses == 3);
            CHECK(q.taps.idle());
        }
    }
}

void tapTiming() {
    /* On a fast machine a tap still lasts 100 ms down and 60 up, as before. */
    Taps t;
    CHECK(t.push(1, 2));
    uint32_t now = 0;
    int16_t x = 0, y = 0;
    t.frameBegins(now);
    CHECK(t.down(x, y) && x == 1 && y == 2);
    for (now = 5; now < TAP_DOWN_MS; now += 5) {
        t.frameBegins(now);
        CHECK(t.down(x, y));
    }
    t.frameBegins(now);   // 100 ms: up
    CHECK(!t.down(x, y));
    /* On a slow one, a frame down and a frame up, whatever the clock says. */
    Taps s;
    CHECK(s.push(3, 4));
    CHECK(s.push(5, 6));
    s.frameBegins(0);
    CHECK(s.down(x, y) && x == 3);
    s.frameBegins(400);
    CHECK(!s.down(x, y));   // one whole frame down
    s.frameBegins(800);
    CHECK(s.down(x, y) && x == 5);   // one whole frame up, then the next
    s.frameBegins(1200);
    CHECK(!s.down(x, y));
    s.frameBegins(1600);
    CHECK(s.idle());
    /* A full queue refuses rather than overwrites. */
    Taps f;
    for (int i = 0; i < Taps::QUEUE; ++i) CHECK(f.push(0, 0));
    CHECK(!f.push(0, 0));
}

void arrowsStepOnce() {
    for (uint32_t ms : FRAMES) {
        for (int sv : SERVICES) {
            /* Ten short presses: ten steps, no repeat, even when a press and
             * its release are both read in one service after a 400 ms frame. */
            Console c(ms, sv);
            c.events = presses(Kind::Arrow, 10, 30, 300);
            c.runUntil(1100 + 10 * 300 + 3 * ms + 1000);
            CHECK(c.steps == 10);
            CHECK(c.repeats == 0);
        }
    }
}

void heldArrowRepeats() {
    for (uint32_t ms : FRAMES) {
        for (int sv : SERVICES) {
            /* Held for two seconds: repeats, but never two steps in a frame,
             * and never a repeat before two frames have begun since the last. */
            Console c(ms, sv);
            c.events = presses(Kind::Arrow, 1, 2000, 0);
            c.runUntil(1100 + 2000 + 3 * ms);
            CHECK(c.steps >= 2);
            for (size_t i = 1; i < c.stepFrames.size(); ++i) {
                CHECK(c.stepFrames[i] - c.stepFrames[i - 1] >= REPEAT_FRAMES);
            }
            /* At most one step per FIRST_REPEAT_MS then REPEAT_MS. */
            CHECK(c.steps <= 1 + 1 + static_cast<int>((2000 - FIRST_REPEAT_MS) / REPEAT_MS) + 1);
            if (ms == 20) CHECK(c.steps >= 10);   // the budget's own frames repeat as before
        }
    }
    /* A 400 ms hold is not a repeat on a console whose frames are 400 ms. */
    Console slow(400, 1);
    slow.events = presses(Kind::Arrow, 1, 380, 0);
    slow.runUntil(4000);
    CHECK(slow.steps == 1);
}

void pulsesOnce() {
    for (uint32_t ms : FRAMES) {
        for (int sv : SERVICES) {
            Console h(ms, sv);
            h.events = presses(Kind::Home, 6, 10, 700);
            h.runUntil(1100 + 6 * 700 + 4 * ms + 1000);
            CHECK(h.homePresses == 6);

            /* Six quick presses of A, and six inside 60 ms: six presses each. */
            Console a(ms, sv);
            a.events = presses(Kind::A, 6, 5, 500);
            a.runUntil(1100 + 6 * 500 + 4 * ms + 1000);
            CHECK(a.touchPresses == 6);
            Console burst(ms, sv);
            burst.events = presses(Kind::Home, 6, 3, 10);
            burst.runUntil(1100 + 20 * ms + 3000);
            CHECK(burst.homePresses == 6);
            Console abursts(ms, sv);
            abursts.events = presses(Kind::A, 6, 3, 10);
            abursts.runUntil(1100 + 20 * ms + 3000);
            CHECK(abursts.touchPresses == 6);

            /* A held is one press, down for as long as it is held. */
            Console held(ms, sv);
            held.events = presses(Kind::A, 1, 1500, 0);
            held.runUntil(1100 + 1500 + 4 * ms + 500);
            CHECK(held.touchPresses == 1);
            CHECK(held.framesDown * static_cast<int>(ms) >= 1500 - 2 * static_cast<int>(ms));

            /* The press that wakes the panel lasts a whole frame. */
            Console w(ms, sv);
            w.events = presses(Kind::Wake, 1, 1, 0);
            w.runUntil(1100 + 4 * ms + 500);
            CHECK(w.homePresses == 1);
        }
    }
}

/* Two arrows held together, in the pairs HostInput reads: up and down hide
 * left and right. One service a frame. */
struct HeldArrows {
    Arrows arrows;
    uint32_t now = 1000, frame = 0;
    bool up = false, right = false;
    std::vector<ArrowStep> steps;
    void run(uint32_t forMs, uint32_t frameMs) {
        for (const uint32_t until = now + forMs; now < until; now += frameMs) {
            ++frame;
            const ArrowStep s = arrows.step(up ? 0 : right ? 1 : 0, up ? -1 : 0, now, frame, FIRST_REPEAT_MS, REPEAT_MS);
            if (s.any()) steps.push_back(s);
        }
    }
};

void rolledArrowIsOneStep() {
    for (uint32_t ms : FRAMES) {
        /* Up, Right over it, Up let go, Right let go: up once, right once. */
        HeldArrows h;
        h.up = true;
        h.arrows.pressed(0, -1);
        h.run(50, ms);
        h.right = true;
        h.arrows.pressed(1, 0);
        h.run(50, ms);
        h.up = false;
        h.run(200, ms);
        h.right = false;
        h.run(1000, ms);
        CHECK(h.steps.size() == 2);
        CHECK(h.steps[0].dy == -1 && h.steps[1].dx == 1);

        /* Right, Up over it, Up let go: Right is not pressed again, and
         * repeats only FIRST_REPEAT_MS after it is the one held. */
        HeldArrows b;
        b.right = true;
        b.arrows.pressed(1, 0);
        b.run(50, ms);
        b.up = true;
        b.arrows.pressed(0, -1);
        b.run(50, ms);
        b.up = false;
        b.run(300, ms);
        CHECK(b.steps.size() == 2);
        b.run(1000, ms);
        CHECK(b.steps.size() > 2 && b.steps[2].repeat && b.steps[2].dx == 1);
    }
}

void arrowsAndAKeepTheirOrder() {
    /* A, then an arrow: the arrow waits for a whole frame to have seen A. */
    Taps a{0, 0};
    Arrows arrows;
    CHECK(a.push(0, 0, arrows.pushed()));
    arrows.pressed(1, 0, a.pushed());
    ArrowStep s = arrows.step(0, 0, 1000, 1, FIRST_REPEAT_MS, REPEAT_MS, a.seen());
    CHECK(!s.any() && s.waiting);
    a.frameBegins(1000, arrows.taken());
    CHECK(a.down());
    CHECK(!arrows.step(0, 0, 1001, 1, FIRST_REPEAT_MS, REPEAT_MS, a.seen()).any());
    a.frameBegins(1400, arrows.taken());
    CHECK(arrows.step(0, 0, 1401, 2, FIRST_REPEAT_MS, REPEAT_MS, a.seen()).fresh);
    /* Two arrows, then A: A waits for both. */
    arrows.pressed(1, 0, a.pushed());
    arrows.pressed(1, 0, a.pushed());
    CHECK(a.push(0, 0, arrows.pushed()));
    CHECK(arrows.step(0, 0, 1402, 2, FIRST_REPEAT_MS, REPEAT_MS, a.seen()).fresh);
    a.frameBegins(1800, arrows.taken());
    a.frameBegins(2200, arrows.taken());
    CHECK(!a.down());
    CHECK(arrows.step(0, 0, 2201, 4, FIRST_REPEAT_MS, REPEAT_MS, a.seen()).fresh);
    a.frameBegins(2600, arrows.taken());
    CHECK(a.down());
    /* Arrows forgotten in the dark hold no A back. */
    a.frameBegins(3000, arrows.taken());
    a.frameBegins(3400, arrows.taken());
    arrows.pressed(1, 0, a.pushed());
    CHECK(a.push(0, 0, arrows.pushed()));
    arrows.clear();
    a.frameBegins(3800, arrows.taken());
    CHECK(a.down());
}

void stepTime() {
    CHECK(stepSeconds(1000, 0) == 0.0f);      // the first step
    CHECK(stepSeconds(1000, 1000) == 0.0f);   // the same millisecond
    CHECK(stepSeconds(1020, 1000) == 0.02f);
    CHECK(stepSeconds(1400, 1000) == LONGEST_STEP_MS / 1000.0f);   // a long frame: cut, not skipped
}

}   // namespace

/* A tap remembers whose key asked for it, each its own, and for as long as it
 * is down and no longer: a phone's is judged as it lands. */
static void aPhonesTapIsKnown() {
    Taps t(0, 0);
    CHECK(!t.fromPhone());
    CHECK(t.push(1, 1));
    CHECK(t.push(2, 2, 0, 0, true));
    CHECK(t.push(3, 3));
    uint32_t now = 1000;
    int seen = 0;
    for (int frame = 0; frame < 12; ++frame, now += 20) {
        t.frameBegins(now);
        int16_t x = 0, y = 0;
        if (!t.down(x, y)) {
            CHECK(!t.fromPhone());
            continue;
        }
        ++seen;
        CHECK(t.fromPhone() == (x == 2));
    }
    CHECK(seen == 3);
}

/* A button pressed and let go between two frames is one frame down; held, it
 * stays down; and one held elsewhere is another button's business. */
static void aButtonIsHeld() {
    Button own, phone;
    own.hold(true);
    own.hold(true);   // told again while held: still one press
    own.hold(false);
    own.frameBegins(20);
    CHECK(own.down());
    CHECK(!phone.down());
    own.frameBegins(40);
    CHECK(!own.down());
    phone.hold(true);
    for (uint32_t now = 60; now < 200; now += 20) {
        own.frameBegins(now);
        phone.frameBegins(now);
        CHECK(phone.down());
        CHECK(!own.down());
    }
    own.hold(true);   // while the phone's is still down
    own.frameBegins(200);
    CHECK(own.down());
    phone.hold(false);
    phone.frameBegins(200);
    CHECK(!phone.down());
}

/* The console's A and a phone's OK keep one order with the arrows and with
 * each other, and a phone holding OK holds nobody up: held and seen, it is
 * finished. That is the whole of the console's side while the wait after
 * three wrong PINs refuses the phone's. */
static void twoButtonsKeepOneOrder() {
    Button own, phone;
    Arrows arrows;
    const auto pushed = [&] { return own.pushed() + phone.pushed(); };
    const auto seen = [&] { return own.seen() + phone.seen(); };
    uint32_t order = 0, now = 1000;
    const auto frame = [&] {
        now += 20;
        const bool ownTurn = own.waiting() == 0 || !phone.unfinishedBefore(own.nextOrder());
        own.frameBegins(now, arrows.taken(), ownTurn);
        const bool phoneTurn = phone.waiting() == 0 || !own.unfinishedBefore(phone.nextOrder());
        phone.frameBegins(now, arrows.taken(), phoneTurn);
        CHECK(!(own.down() && phone.down()));
    };
    const auto arrowSteps = [&] {
        return arrows.step(0, 0, now, now / 20, FIRST_REPEAT_MS, REPEAT_MS, seen(), pushed()).fresh;
    };
    /* A phone's OK, an arrow, the console's A: that order, one at a time. */
    CHECK(phone.hold(true, arrows.pushed(), ++order));
    CHECK(!phone.hold(true, arrows.pushed(), order + 1));   // told again: no new press
    phone.hold(false);
    arrows.pressed(1, 0, pushed());
    CHECK(own.hold(true, arrows.pushed(), ++order));
    own.hold(false);
    CHECK(!arrowSteps());
    frame();
    CHECK(phone.down() && !own.down());
    CHECK(!arrowSteps());
    frame();
    CHECK(!own.down());          // the arrow before it has not stepped
    CHECK(arrowSteps());
    frame();
    CHECK(!own.down());          // nor has a whole frame seen the phone's let go
    frame();
    CHECK(own.down() && !phone.down());
    frame();
    frame();
    /* A phone keeps OK down; the console's A still gets its frame. */
    CHECK(phone.hold(true, arrows.pushed(), ++order));
    frame();
    CHECK(phone.down());
    CHECK(own.hold(true, arrows.pushed(), ++order));
    now += 20;
    phone.frameBegins(now, arrows.taken(), true);
    CHECK(phone.down());
    CHECK(!phone.unfinishedBefore(own.nextOrder()));
    own.frameBegins(now, arrows.taken(), !phone.unfinishedBefore(own.nextOrder()));
    CHECK(own.down());
}

/* drop(): what is waiting is forgotten, and the one that is down is up at
 * once -- for a whole frame, so the next is a press of its own. */
static void droppedPressIsOver() {
    Taps t;
    int16_t x = 0, y = 0;
    for (int i = 0; i < 3; ++i) CHECK(t.push(10, 20));
    t.hold(true);
    t.frameBegins(1000);
    CHECK(t.down(x, y) && t.running());
    t.drop();                              // part way through the frame that has seen it
    CHECK(!t.down() && t.running() && t.waiting() == 0);
    CHECK(t.seen() == t.pushed());         // nothing is left waiting for one that never comes
    CHECK(t.push(30, 40));
    t.frameBegins(1400);
    CHECK(!t.down() && t.running());       // up for this one
    t.frameBegins(1400 + TAP_UP_MS - 1);
    CHECK(!t.down());                      // and for its time
    t.frameBegins(1400 + TAP_UP_MS);
    CHECK(t.down(x, y) && x == 30 && y == 40);
    t.frameBegins(1400 + TAP_UP_MS + TAP_DOWN_MS);
    CHECK(!t.down());                      // the hold went with what was dropped
    t.frameBegins(3000);
    CHECK(t.idle() && !t.running());
    t.drop();                              // with nothing down there is nothing to come up
    CHECK(t.idle());
    CHECK(t.push(1, 1));
    t.frameBegins(3001);
    CHECK(t.down());
}

/* A finger on a phone's touch pad: where it landed, where it went, and up
 * once the last of it has been seen. */
static void fingerIsSeenWhole() {
    Finger f;
    int16_t x = 0, y = 0;
    f.frameBegins();
    CHECK(!f.down(x, y) && !f.running());
    /* A tap and a stroke, both over before anybody looked. */
    f.at(10, 10);
    f.at(10, 10);
    f.lift();
    f.at(20, 20);
    f.at(25, 20);
    f.at(30, 20);
    f.lift();
    CHECK(!f.down(x, y));                  // a frame begins it
    f.frameBegins();
    CHECK(f.down(x, y) && x == 10 && y == 10 && !f.held());
    f.frameBegins();
    CHECK(!f.down(x, y) && f.running());
    f.frameBegins();
    CHECK(f.down(x, y) && x == 20);
    f.frameBegins();
    CHECK(f.down(x, y) && x == 30);
    f.frameBegins();
    CHECK(!f.down(x, y) && f.running());
    f.frameBegins();
    CHECK(!f.down(x, y) && !f.running());
    /* One that stays down stays down, and follows. */
    f.at(50, 50);
    for (int i = 0; i < 40; ++i) {
        f.frameBegins();
        CHECK(f.down(x, y) && f.held() && x == 50 + (i > 0 ? i - 1 : 0));
        f.at(static_cast<int16_t>(50 + i), 50);
    }
    /* Called off: up at once and for a whole frame, and the rest of that
     * stroke is nothing. The next is a press again. */
    f.drop();
    CHECK(!f.down(x, y) && f.running());
    f.at(90, 90);
    f.frameBegins();
    CHECK(!f.down(x, y) && f.running());
    f.frameBegins();
    CHECK(!f.down(x, y) && !f.running());
    f.at(95, 95);
    f.lift();
    f.frameBegins();
    CHECK(!f.running());
    f.at(60, 60);
    f.lift();
    f.frameBegins(false);                  // somebody else's press is down
    CHECK(!f.running());
    f.frameBegins();
    CHECK(f.down(x, y) && x == 60);
    f.frameBegins();
    f.frameBegins();
    CHECK(!f.running());
    /* Called off with nobody on the pad, the next landing counts. */
    f.drop();
    f.at(70, 70);
    f.frameBegins();
    CHECK(f.down(x, y) && x == 70);
    f.lift();
    f.frameBegins();
    f.frameBegins();
    /* No more than STROKES wait, and one past them is no part of the last. */
    for (int i = 0; i < Finger::STROKES + 2; ++i) {
        f.at(static_cast<int16_t>(100 + i), 0);
        f.lift();
    }
    int seen = 0;
    for (int i = 0; i < 100; ++i) {
        f.frameBegins();
        if (f.down(x, y)) CHECK(x == 100 + seen++);
    }
    CHECK(seen == Finger::STROKES && !f.running());
}

int main() {
    tapTiming();
    tapsArriveOnce();
    arrowsStepOnce();
    heldArrowRepeats();
    pulsesOnce();
    rolledArrowIsOneStep();
    arrowsAndAKeepTheirOrder();
    stepTime();
    aPhonesTapIsKnown();
    aButtonIsHeld();
    twoButtonsKeepOneOrder();
    droppedPressIsOver();
    fingerIsSeenWhole();
    std::printf("host_frame_taps_test: all passed\n");
    return 0;
}
