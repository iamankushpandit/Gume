// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.


/* The brightness and the volume, set by a minus and a plus (issue 185): a
 * press is one step on the tens, ending exactly at the lowest and highest
 * level; a button held down steps again at a calm pace; every step is
 * applied at once and the level is stored once -- when the presses have
 * stopped for LevelSlide::STILL_MS, when the finger lifts after holding, and
 * on every way out.
 *
 * Built against src/hal/LevelSlide.h, which is pure:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -I src test/host/level_slide_test.cpp -o level_slide_test && ./level_slide_test
 *
 * The console below does with a Level and a Repeat exactly what Board and
 * the two screens do (BoardPower.cpp: stepBrightness(), setBrightness(),
 * tickLevels(), settleLevels(); factoryReset() in BoardStorage.cpp; the
 * held button in SettingsApp.cpp and SetupSteps.cpp), and counts what
 * reaches storage and what reaches the lamp. That the runtime calls
 * tickLevels() every frame and settleLevels() as a screen is left, as the
 * saver, sleep or the lock come, and as the program ends, is read in
 * AppRuntime.cpp, AppRuntimeScreenSaver.cpp, AppRuntimeLock.cpp and
 * host/src/HostMain.cpp. */

#include "hal/LevelSlide.h"

#include <cstdio>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what);
    }
}

constexpr uint8_t LO = 25;     // the brightness's floor
constexpr uint8_t HI = 100;

struct Console {
    LevelSlide::Level level;
    LevelSlide::Repeat repeat;
    uint8_t stored = 60;            // what storage holds
    bool hasStored = true;
    bool fingerDown = false;
    bool heldUp = false;
    std::vector<uint8_t> stores;    // every store, in order
    std::vector<uint8_t> applied;   // every level the lamp was given
    int notes = 0;                  // every note a volume step would play

    uint8_t read() {
        if (!level.known()) level.know(hasStored ? stored : 100);
        return level.value();
    }
    void store(uint8_t v) {
        stored = v;
        hasStored = true;
        stores.push_back(v);
    }
    /* As both screens step the volume: the step, then the note if
     * LevelSlide::heard() says so -- whatever the step answered. */
    bool step(bool up, uint32_t now, bool held) {
        const uint8_t next = LevelSlide::stepped(read(), up, LO, HI);
        const bool moved = level.slide(next, now, held);
        if (LevelSlide::heard(moved, held)) ++notes;
        if (!moved) return false;
        applied.push_back(next);
        return true;
    }
    /* A finger down on the minus or the plus: one step, and the button held. */
    void press(bool up, uint32_t now) {
        fingerDown = true;
        heldUp = up;
        repeat.press(now);
        step(up, now, false);
    }
    void lift() {
        fingerDown = false;
        repeat.release();
    }
    /* A key holding the minus or the plus for the selector: the button
     * is held, and no finger is on the glass. */
    bool keyHolding = false;
    bool keyAsked = true;           // false: the loop as it was, asked the finger only
    void pressKey(bool up, uint32_t now) {
        keyHolding = true;
        heldUp = up;
        repeat.press(now);
        step(up, now, false);
    }
    void liftKey() {
        keyHolding = false;
        repeat.release();
    }
    /* One frame: the held button's repeat, then the loop's tickLevels(). */
    void frame(uint32_t now) {
        if ((fingerDown || keyHolding) && repeat.due(now)) step(heldUp, now, true);
        const bool down = keyAsked ? LevelSlide::pressing(fingerDown, keyHolding) : fingerDown;
        if (level.due(now, down)) store(level.take());
    }
    void set(uint8_t v) {
        level.set(v);
        store(v);
        applied.push_back(v);
    }
    void settle() {
        if (level.owed()) store(level.take());
    }
    void erase() {
        level.forget();
        hasStored = false;
    }
};

/* One step on the tens, ending exactly at each end, and the whole travel
 * walked both ways. */
void stepsOnTheTens() {
    using LevelSlide::stepped;
    check(stepped(25, true, 25, 100) == 30, "from the floor up is 30");
    check(stepped(30, false, 25, 100) == 25, "the last step down is the floor");
    check(stepped(62, false, 25, 100) == 60, "62 down is 60");
    check(stepped(62, true, 25, 100) == 70, "62 up is 70");
    check(stepped(100, true, 25, 100) == 100, "the top up stays the top");
    check(stepped(0, false, 0, 85) == 0, "nothing down stays nothing");
    check(stepped(80, true, 0, 85) == 85, "the last step up is the ceiling");
    check(stepped(85, false, 0, 85) == 80, "down from the ceiling is on the tens");
    for (const uint8_t hi : {uint8_t(75), uint8_t(85), uint8_t(100), uint8_t(50)}) {
        for (const uint8_t lo : {uint8_t(0), uint8_t(25)}) {
            uint8_t v = lo;
            int presses = 0;
            while (v != hi && presses < 20) {
                const uint8_t next = stepped(v, true, lo, hi);
                check(next > v && next - v <= LevelSlide::STEP, "up is at most one step");
                check(next == hi || next % LevelSlide::STEP == 0, "up lands on the tens or the top");
                v = next;
                ++presses;
            }
            check(v == hi, "the plus reaches the top exactly");
            while (v != lo && presses < 40) {
                const uint8_t next = stepped(v, false, lo, hi);
                check(next < v && v - next <= LevelSlide::STEP, "down is at most one step");
                check(next == lo || next % LevelSlide::STEP == 0, "down lands on the tens or the floor");
                v = next;
                ++presses;
            }
            check(v == lo, "the minus reaches the floor exactly");
        }
    }
}

/* Quick presses: each applied at once, none waits for storage, and the
 * level is stored once, a second after the last. */
void quickPresses() {
    Console c;
    uint32_t now = 0;
    for (int p = 0; p < 3; ++p) {
        c.press(true, now);
        c.frame(now);
        now += 60;
        c.lift();
        for (int f = 0; f < 7; ++f) c.frame(now += 20);
    }
    check(c.applied.size() == 3 && c.applied.back() == 90, "three presses, three steps, applied at once");
    check(c.stores.empty(), "nothing is stored between quick presses");
    const uint32_t last = now;
    while (now < last + LevelSlide::STILL_MS + 100) c.frame(now += 20);
    check(c.stores.size() == 1 && c.stores[0] == 90, "one store, a second after the last press");
}

/* A button held down: a step at once, the next after REPEAT_FIRST_MS and
 * then every REPEAT_EVERY_MS, nothing stored while it moves, one store as
 * the finger lifts. */
void holdThenLift() {
    Console c;
    c.stored = 30;
    uint32_t now = 0;
    c.press(true, now);
    c.frame(now);
    check(c.applied.size() == 1, "the press is a step");
    while (now < LevelSlide::REPEAT_FIRST_MS - 20) c.frame(now += 20);
    check(c.applied.size() == 1, "no repeat before the first wait");
    c.frame(now += 20);
    check(c.applied.size() == 2, "the first repeat after it");
    const uint32_t from = now;
    while (now < from + 3 * LevelSlide::REPEAT_EVERY_MS) c.frame(now += 20);
    check(c.applied.size() == 5, "then one every REPEAT_EVERY_MS");
    check(c.stores.empty(), "nothing is stored while held and moving");
    c.lift();
    c.frame(now += 20);
    check(c.stores.size() == 1 && c.stores[0] == c.applied.back(), "one store as the finger lifts");
    for (int f = 0; f < 100; ++f) c.frame(now += 20);
    check(c.stores.size() == 1, "and none after");
}

/* A key held on the plus, as on the Attaky Core: one store when it is let
 * go, as for a finger. Asked about the finger alone, the loop stored every
 * step the hold made. */
void keyHeldThenLet() {
    for (int asked = 0; asked < 2; ++asked) {
        Console c;
        c.stored = 30;
        c.keyAsked = asked == 1;
        uint32_t now = 0;
        c.pressKey(true, now);
        c.frame(now);
        while (now < LevelSlide::REPEAT_FIRST_MS + 3 * LevelSlide::REPEAT_EVERY_MS) c.frame(now += 20);
        const size_t steps = c.applied.size();
        const size_t whileHeld = c.stores.size();
        c.liftKey();
        c.frame(now += 20);
        if (c.keyAsked) {
            check(steps == 5, "a held key steps like a held finger");
            check(whileHeld == 0, "nothing is stored while a key holds the plus");
            check(c.stores.size() == 1 && c.stores[0] == c.applied.back(),
                  "one store as the key is let go");
        } else {
            check(whileHeld >= steps - 1, "asked about the finger alone, every held step was a store");
        }
    }
}

/* Held to the top and kept there: stored a second after it stopped moving,
 * and the lift owes nothing more. */
void holdToTheEnd() {
    Console c;
    uint32_t now = 0;
    c.press(true, now);
    for (int f = 0; f < 200; ++f) c.frame(now += 20);
    check(c.read() == HI, "held, the plus goes to the top and stops there");
    check(c.stores.size() == 1 && c.stores[0] == HI, "stored once, still held at the top");
    c.lift();
    c.frame(now += 20);
    check(c.stores.size() == 1, "the lift stores nothing more");
}

/* A press at an end changes nothing and owes nothing. */
void anEndOwesNothing() {
    Console c;
    c.stored = HI;
    c.press(true, 0);
    c.lift();
    for (uint32_t now = 20; now < 2000; now += 20) c.frame(now);
    check(c.applied.empty(), "the top is not applied again");
    check(c.stores.empty(), "nor stored");
}

/* Every way out stores what the presses still owe, and only once. */
void waysOut() {
    const char* ways[] = {"the screen left", "the saver", "sleep", "the lock", "the program ending"};
    for (const char* way : ways) {
        Console c;
        c.press(false, 0);
        c.lift();
        c.press(false, 40);
        c.settle();   // what each of those calls first
        char what[96];
        std::snprintf(what, sizeof what, "%s stores the level once", way);
        check(c.stores.size() == 1 && c.stores[0] == 40, what);
        c.lift();
        c.settle();
        c.frame(60);
        c.frame(3000);
        std::snprintf(what, sizeof what, "%s: nothing is stored twice", way);
        check(c.stores.size() == 1, what);
    }
    Console idle;
    idle.settle();
    check(idle.stores.empty(), "a way out with no press stores nothing");
}

/* A key of the device's own and the serial console store at once, and
 * leave nothing owed -- even between presses. */
void setStoresAtOnce() {
    Console c;
    c.set(80);
    check(c.stores.size() == 1 && c.stores[0] == 80, "a set level is stored at once");
    check(!c.level.owed(), "and owes nothing");
    c.press(false, 0);
    c.set(90);
    c.lift();
    for (uint32_t now = 20; now < 2000; now += 20) c.frame(now);
    check(c.stores.size() == 2 && c.stores[1] == 90, "a set level between presses is the one kept");
}

/* Reset device: a level that was owed is not written into the erased
 * console, and the next read is storage's. */
void eraseForgets() {
    Console c;
    c.press(false, 0);
    c.erase();
    c.settle();
    c.lift();
    c.frame(3000);
    check(c.stores.empty(), "nothing owed is stored after an erase");
    check(c.read() == 100, "the next read is the erased console's");
}

/* The clock going round is no reason to store early or never, nor to
 * repeat early. */
void clockWraps() {
    Console c;
    const uint32_t nearEnd = 0xFFFFFFFFu - 300;
    c.press(true, nearEnd);
    c.lift();
    c.frame(nearEnd + 200);
    check(c.stores.empty(), "a wrapping clock: not early");
    c.frame(nearEnd + LevelSlide::STILL_MS);
    check(c.stores.size() == 1, "a wrapping clock: on time");
    LevelSlide::Repeat r;
    r.press(nearEnd);
    check(!r.due(nearEnd + 100), "a wrapping clock: no early repeat");
    check(r.due(nearEnd + LevelSlide::REPEAT_FIRST_MS), "a wrapping clock: the repeat on time");
}

}   // namespace

/* Every press is heard: in the middle, where the level moves, and at an end,
 * where it does not -- that is how a volume is set by ear. A held button is
 * heard at each step it makes and falls quiet against an end. Settings once
 * played the note only when a press moved nothing, so an ordinary press was
 * silent (issue 185). */
void everyPressIsHeard() {
    check(LevelSlide::heard(true, false), "a press that moves the level is heard");
    check(LevelSlide::heard(false, false), "a press at an end is heard");
    check(LevelSlide::heard(true, true), "a held step that moves the level is heard");
    check(!LevelSlide::heard(false, true), "a held button against an end is quiet");

    Console c;
    uint32_t now = 0;
    for (int i = 0; i < 3; ++i) {
        c.press(true, now);
        c.lift();
        c.frame(now += 200);
    }
    check(c.notes == 3, "three quick presses, three notes");

    Console top;
    top.stored = HI;
    now = 0;
    top.press(true, now);
    top.lift();
    check(top.notes == 1, "a press of the plus at the top is still heard");

    Console held;
    now = 0;
    held.press(true, now);                       // 60 -> 70, heard
    for (int f = 0; f < 200; ++f) held.frame(now += 20);
    check(held.read() == HI, "held to the top");
    check(held.notes == 4, "the press and each held step to the top, and no more");
}

int main() {
    everyPressIsHeard();
    stepsOnTheTens();
    quickPresses();
    holdThenLift();
    keyHeldThenLet();
    holdToTheEnd();
    anEndOwesNothing();
    waysOut();
    setStoresAtOnce();
    eraseForgets();
    clockWraps();
    if (failures) {
        std::printf("level_slide_test: %d failed\n", failures);
        return 1;
    }
    std::printf("level_slide_test: all passed\n");
    return 0;
}
