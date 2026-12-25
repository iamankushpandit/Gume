// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The brightness and the volume, stepped by a minus and a plus (issue 185).
 *
 * The level is set by a minus at the bar's left end and a plus at its right
 * end; the bar between shows it and takes no touch (the owner's decision of
 * 24 December 2026). A press is one step of STEP, on the tens, ending
 * exactly at the lowest and the highest level (stepped()); held down, the
 * button steps again after REPEAT_FIRST_MS and every REPEAT_EVERY_MS after
 * that (Repeat).
 *
 * Every step is applied at once and stored once. A store on Linux and
 * Android rewrites the whole settings file with its syncs on the loop's
 * thread -- on the Galaxy Tab A the lamp followed a finger in steps of half
 * a second to almost two -- and on a board it is a flash write. So a level
 * is stored when the presses have stopped for STILL_MS, when the finger
 * lifts after holding a button down, and on every way out: the screen left,
 * the saver, sleep, the lock, the program ending (Board::settleLevels()).
 * Quick presses never wait for storage. A level set any other way -- a key
 * of the device's own, the serial console -- is stored at once, as it
 * always was.
 *
 * Pure: Board holds one Level for each and does the storing and the
 * applying (BoardPower.cpp); each screen holds a Repeat for the button held
 * down. test/host/level_slide_test.cpp counts the stores. value() is the
 * level as applied, so it is also the RAM mirror the responsiveness rule
 * asks for. */
namespace LevelSlide {

/* One press of the minus or the plus. */
constexpr uint8_t STEP = 10;
/* How long the presses must have stopped before the level is stored. */
constexpr uint32_t STILL_MS = 1000;
/* A button held down steps again after this, and then every REPEAT_EVERY_MS:
 * calm enough to stop where wanted, the whole travel in about three
 * seconds. */
constexpr uint32_t REPEAT_FIRST_MS = 500;
constexpr uint32_t REPEAT_EVERY_MS = 300;

/* The level one step up or down from v, on the tens and kept to lo..hi: from
 * 25 up is 30, from 62 down is 60, and the last step down from 30 is 25. */
inline uint8_t stepped(uint8_t v, bool up, uint8_t lo, uint8_t hi) {
    int16_t next = up ? static_cast<int16_t>((v / STEP + 1) * STEP)
                      : static_cast<int16_t>(((v + STEP - 1) / STEP - 1) * STEP);
    if (next < lo) next = lo;
    if (next > hi) next = hi;
    return static_cast<uint8_t>(next);
}

class Level {
public:
    bool known() const { return known_; }
    /* What storage holds, read once. */
    void know(uint8_t stored) {
        value_ = stored;
        known_ = true;
    }
    uint8_t value() const { return value_; }

    /* A press, or a button held down, moved it: the caller applies it now
     * and stores nothing yet. `held` is a step a held button made. False
     * when it did not change, so the caller applies nothing. */
    bool slide(uint8_t v, uint32_t nowMs, bool held = false) {
        const bool changed = !known_ || v != value_;
        value_ = v;
        known_ = true;
        if (changed) {
            owed_ = true;
            held_ = held_ || held;
            movedMs_ = nowMs;
        }
        return changed;
    }

    /* Set and stored at once by the caller: nothing is owed after it. */
    void set(uint8_t v) {
        value_ = v;
        known_ = true;
        owed_ = false;
        held_ = false;
    }

    /* Whether the caller stores it now: the presses have stopped for
     * STILL_MS, or the finger is up after holding a button down. */
    bool due(uint32_t nowMs, bool fingerDown) const {
        return owed_ && ((!fingerDown && held_) ||
                         static_cast<uint32_t>(nowMs - movedMs_) >= STILL_MS);
    }
    bool owed() const { return owed_; }
    /* The value to store; nothing is owed after it. */
    uint8_t take() {
        owed_ = false;
        held_ = false;
        return value_;
    }

    /* Storage was erased: nothing is owed, and the next read is storage's. */
    void forget() {
        known_ = false;
        owed_ = false;
        held_ = false;
    }

private:
    uint8_t value_ = 0;
    bool known_ = false;
    bool owed_ = false;
    bool held_ = false;
    uint32_t movedMs_ = 0;
};

/* Whether a step of the volume plays its note: always for a press, at an
 * end too, because that is how a volume is set by ear rather than by number;
 * for a step a held button made, only when the level moved, so holding a
 * button against an end does not repeat the note. `moved` is what
 * Board::stepVolume() answered. Both screens ask this and nothing else. */
constexpr bool heard(bool moved, bool held) { return moved || !held; }

/* What Level::due() is told is down: a finger on the glass, or a key
 * holding a control down for the d-pad's selector. A key is no finger on
 * the panel -- on the Attaky Core the selector makes its press after the
 * loop has asked -- and told as up it made every step of a held A a store
 * of its own, about eight flash writes for one hold. The loop asks this. */
constexpr bool pressing(bool finger, bool keyHolding) { return finger || keyHolding; }

/* A button held down: when it steps again. press() as it goes down (the
 * press itself is the first step, made by the caller), due() every frame
 * while it stays down, release() when it lifts or leaves the button. */
class Repeat {
public:
    void press(uint32_t nowMs) {
        down_ = true;
        nextMs_ = nowMs + REPEAT_FIRST_MS;
    }
    bool due(uint32_t nowMs) {
        if (!down_ || static_cast<int32_t>(nowMs - nextMs_) < 0) return false;
        nextMs_ = nowMs + REPEAT_EVERY_MS;
        return true;
    }
    void release() { down_ = false; }
    bool holding() const { return down_; }

private:
    bool down_ = false;
    uint32_t nextMs_ = 0;
};

}   // namespace LevelSlide
