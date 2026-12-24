// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of engine/TouchSwallow.h: which touches belong to the screen
// that is up. The press that brought a screen up never reaches it; a press
// made after that, while the screen was still drawing, does (issue 109).
//
// It is run by CI (tools/run_host_tests.py), not by pio test (the folder name
// does not start with test_). Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/touch_swallow_test.cpp -o touch_swallow_test && ./touch_swallow_test
//
// Each case is what the panel's reads find, a frame at a time, with the
// change of screen and its long first paint between two of them.
#include "engine/TouchSwallow.h"

#include <cstdint>
#include <cstdio>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                  \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);              \
            std::printf(__VA_ARGS__);                                     \
            std::printf("\n");                                            \
        }                                                                 \
    } while (0)

namespace {

constexpr uint32_t FRAME = 20;
constexpr uint32_t PAINT = 2000;      // a first paint in the emulator
constexpr uint32_t DROPOUT = 60;      // a resistive board's

struct Panel {
    explicit Panel(uint32_t dropoutMs) : rule(dropoutMs) {}
    TouchSwallow rule;
    uint32_t now = 1000;
    /* Whether the screen sees a finger down this frame. */
    bool sees(bool down, uint32_t frame = FRAME) {
        now += frame;
        return !rule.read(down, now) && down;
    }
    void idle(int frames = 10) {
        while (frames-- > 0) sees(false);
    }
};

void both(void (*test)(uint32_t)) {
    test(0);
    test(DROPOUT);
}

/* The fault itself: nobody touching at the change, a press during the paint. */
void pressedDuringPaint(uint32_t d) {
    Panel p(d);
    p.idle();
    p.rule.change();
    CHECK(p.sees(true, PAINT), "%u: a press made during the paint is lost", (unsigned)d);
    CHECK(p.sees(true), "%u: and it goes on being seen while held", (unsigned)d);
    CHECK(!p.rule.read(false, p.now += FRAME), "%u: its release is the screen's too", (unsigned)d);
}

/* The tile's own press, held on through the paint and long after it. */
void heldFromLastScreen(uint32_t d) {
    Panel p(d);
    p.idle();
    CHECK(p.sees(true), "%u: the press that opens a tile", (unsigned)d);
    p.rule.change();
    CHECK(!p.sees(true, PAINT), "%u: that press reached the new screen", (unsigned)d);
    for (int i = 0; i < 100; ++i) CHECK(!p.sees(true), "%u: held on, it reached it", (unsigned)d);
    CHECK(p.rule.read(false, p.now += FRAME), "%u: its release is not the screen's", (unsigned)d);
    p.idle(5);
    CHECK(p.sees(true), "%u: a second press of its own is", (unsigned)d);
}

/* Lifted and put back inside one paint: the reads are the same as held. */
void pressedAgainDuringPaint(uint32_t d) {
    Panel p(d);
    p.idle();
    p.sees(true);
    p.rule.change();
    CHECK(!p.sees(true, PAINT), "%u: cannot be told from held, so it is not taken", (unsigned)d);
    p.idle(5);
    CHECK(p.sees(true), "%u: the next press is seen", (unsigned)d);
}

/* Lifted before the paint ended, then pressed: one read of no finger between. */
void quickTapThenPress(uint32_t d) {
    Panel p(d);
    p.idle();
    p.sees(true);
    p.rule.change();
    p.sees(false, PAINT);
    p.sees(false, 100);
    CHECK(p.sees(true, 100), "%u: a press after a tap shorter than the paint", (unsigned)d);
}

/* A tap that begins and ends inside the paint is never read: it presses
 * nothing, and takes nothing from the press after it. */
void tapInsidePaint(uint32_t d) {
    Panel p(d);
    p.idle();
    p.rule.change();
    CHECK(!p.sees(false, PAINT), "%u: nothing is down", (unsigned)d);
    CHECK(p.sees(true), "%u: the next press is seen", (unsigned)d);
}

/* Two changes in a row -- a splash that goes on into its game. */
void changedTwice(uint32_t d) {
    Panel p(d);
    p.idle();
    p.sees(true);
    p.rule.change();
    p.sees(true, PAINT);
    p.rule.change();
    CHECK(!p.sees(true, PAINT), "%u: the first press reached the second screen", (unsigned)d);
    p.idle(5);
    p.rule.change();
    CHECK(p.sees(true, PAINT), "%u: and a new one during a third paint is seen", (unsigned)d);
}

/* Nothing changed: every press is the screen's, dropouts and all. */
void noChange(uint32_t d) {
    Panel p(d);
    p.idle();
    CHECK(p.sees(true), "%u: a press", (unsigned)d);
    p.sees(false);
    CHECK(p.sees(true), "%u: and one straight after it", (unsigned)d);
}

/* The panel read ten times a second, asleep: the press on Lock does not wake
 * it, and the next one does. */
void asleep(uint32_t d) {
    Panel p(d);
    p.idle();
    p.sees(true);
    p.rule.change();
    CHECK(!p.sees(true, 100), "%u: the press on Lock woke it", (unsigned)d);
    p.sees(false, 100);
    CHECK(p.sees(true, 100), "%u: the next press does not wake it", (unsigned)d);
}

}  // namespace

int main() {
    both(pressedDuringPaint);
    both(heldFromLastScreen);
    both(pressedAgainDuringPaint);
    both(quickTapThenPress);
    both(tapInsidePaint);
    both(changedTwice);
    both(noChange);
    both(asleep);

    /* A resistive panel loses a held press for a read or two. */
    {
        Panel p(DROPOUT);
        p.idle();
        p.sees(true);
        p.rule.change();
        p.sees(true, PAINT);
        for (int gap = 1; gap <= 2; ++gap) {
            for (int i = 0; i < gap; ++i) p.sees(false);
            CHECK(!p.sees(true), "a dropout of %d reads let the held press through", gap);
        }
        p.idle(4);
        CHECK(p.sees(true), "a finger off for longer has gone");
    }
    /* The dropout falls on the very read before the change, or after it. */
    {
        Panel p(DROPOUT);
        p.idle();
        p.sees(true);
        p.sees(false);
        p.rule.change();
        CHECK(!p.sees(true, PAINT), "a dropout before the change let the held press through");
        CHECK(!p.sees(true), "and it is still held");
    }
    /* The clock's wrap at 49 days. */
    {
        Panel p(DROPOUT);
        p.now = 0xFFFFFFF0u;
        p.sees(true);
        p.rule.change();
        p.idle(5);
        CHECK(p.sees(true), "a press after the clock wrapped");
    }

    std::printf("touch_swallow_test: %d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
