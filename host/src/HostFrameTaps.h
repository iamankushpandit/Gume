// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* How long a press the host makes up lasts, counted in the firmware's frames
 * as well as the clock. Pure, header-only, tested by
 * test/host/host_frame_taps_test.cpp. HostInput.cpp holds the console's keys
 * with it, and HostPhonesPress.cpp what phones type, answer and touch.
 *
 * The firmware reads the touch once a frame, at the top of BrainoApp::loop(),
 * and the host reads its keys in HostPlatform::service(), which also runs
 * inside the firmware's delay(). Back, Tab, Prev, Next and an arrow on a
 * slider become a tap on the screen's own control, and that tap used to last
 * 100 ms by the clock: a frame longer than that -- a full repaint on a slow
 * Pi, or any frame under the sanitizers -- went past it whole, and the screen
 * never saw the key. An arrow was read off what was held at each service, so
 * a key pressed and let go inside one slow frame was never held when the
 * host looked, and a step that came at 0 ms or more than 250 ms after the
 * last one was skipped altogether.
 *
 * So the frame is the unit:
 *  - A frame is one call of frameBegins(), made just before each loop().
 *  - A tap goes down as a frame begins, so that whole frame sees it; it goes
 *    up only once a frame has ended with it down AND TAP_DOWN_MS have passed,
 *    and the next tap waits for a whole frame up AND TAP_UP_MS. On a fast
 *    machine that is the old 100 ms and 60 ms; on a slow one, one frame each.
 *    Taps queue, so a second key pressed while the first is running is
 *    delivered after it instead of cutting it short.
 *  - An arrow is remembered as it goes down (Arrows::pressed()), so the next
 *    step takes it even if it was let go before anybody looked, and each
 *    press is one step however many steps come in one millisecond. A held
 *    arrow repeats only once its time has come AND two frames have begun
 *    since the last step, so a slow frame cannot make one press into two.
 *    Only a press is a step: letting go of one of two arrows held together
 *    leaves the other held, and that one waits to repeat.
 *  - The BOOT press Home becomes, or a remote's Back on a screen with none,
 *    and A, go through the same queue as the taps, so two inside one frame
 *    are two presses; Home and A stay down while they are held. Only the
 *    press that wakes a sleeping panel is a Pulse, which lasts its time and
 *    the whole frame after.
 *  - Arrows and A keep the order they were pressed in. A lands on what the
 *    selector is on, so an arrow pressed after A waits until a whole frame
 *    has seen that press, and A pressed after arrows waits until each has
 *    stepped. Each remembers how many of the other came before it. A held
 *    arrow does not repeat either while an A waits to be seen.
 *  - Taps, Home and A keep their order among themselves too: each press has a
 *    number, and none goes down while an earlier one in another queue is
 *    unfinished (Taps::unfinishedBefore()). Two down at once are one touch to
 *    the firmware, and the second was lost.
 *  - A press lands frames after its key, on whatever screen is up by then,
 *    so a tap remembers that a phone asked for it: what a phone may press is
 *    judged as it lands (PhoneGuard.h).
 *  - A finger on a phone's touch pad is messages too, and a quick tap's all
 *    arrive between two frames. Each time it lands is a stroke (Finger): seen
 *    where it landed, then where it went, and up once a frame has seen the
 *    last place it was. It needs no time of its own.
 *  - A press that is called off (drop()) comes up at once, and is up for a
 *    whole frame like any other, so the next is not joined to it. */

#include <cstdint>

namespace HostFrameTaps {

constexpr uint32_t TAP_DOWN_MS = 100;
constexpr uint32_t TAP_UP_MS = 60;   // lifted between taps, or the second is not a press
/* Frames that must begin between one step of a held arrow and the next. */
constexpr uint32_t REPEAT_FRAMES = 2;
/* A step's time for moving the crosshair is cut to this: after a long frame
 * the stick should not throw the cursor across the screen. */
constexpr uint32_t LONGEST_STEP_MS = 250;

/* The time a step of the crosshair covers, in seconds: none for the first
 * step or one in the same millisecond as the last, never more than
 * LONGEST_STEP_MS. The step itself is never skipped for it. */
inline float stepSeconds(uint32_t now, uint32_t lastMs) {
    if (lastMs == 0 || now <= lastMs) return 0.0f;
    const uint32_t ms = now - lastMs;
    return (ms > LONGEST_STEP_MS ? LONGEST_STEP_MS : ms) / 1000.0f;
}

/* Presses one after another: taps on the screen's own controls, the BOOT
 * presses Back and Home become, and A. Each is down for a whole frame and
 * downMs, then up for a whole frame and upMs, before the next goes down. */
class Taps {
public:
    static constexpr int QUEUE = 8;

    explicit Taps(uint32_t downMs = TAP_DOWN_MS, uint32_t upMs = TAP_UP_MS) : downMs_(downMs), upMs_(upMs) {}

    /* A tap at (x, y) after every tap still waiting or running. False, and
     * nothing queued, when QUEUE are already waiting. `after` is how many
     * arrows were pressed before it (Arrows::pushed()): it does not go down
     * until frameBegins() is told that many have been taken. `order` is its
     * number among the presses of every queue, for unfinishedBefore().
     * `phone` when a phone's key asked for it and not the console's own. */
    bool push(int16_t x = 0, int16_t y = 0, uint32_t after = 0, uint32_t order = 0, bool phone = false) {
        if (count_ == QUEUE) return false;
        queue_[(head_ + count_) % QUEUE] = Point{x, y, after, order, phone};
        ++count_;
        ++pushed_;
        return true;
    }

    /* The key behind the last press pushed is still held: that press stays
     * down until it is let go (A, held, is a finger held on the glass). */
    void hold(bool held) { held_ = held; }

    /* Every press waiting is forgotten, and one that is down comes up now,
     * part way through the frame that has seen it. */
    void drop() {
        head_ = count_ = 0;
        held_ = false;
        seen_ = pushed_;   // what waits for them (`after`) would wait for ever
        if (phase_ == Phase::Down) phase_ = Phase::Dropped;
    }

    /* A frame of the firmware's is about to begin. `arrowsTaken` is
     * Arrows::taken(), for presses pushed with an `after`; `myTurn` is false
     * while an earlier press in another queue is unfinished. */
    void frameBegins(uint32_t now, uint32_t arrowsTaken = 0, bool myTurn = true) {
        if (phase_ == Phase::Dropped) {   // this frame is the first whole one it is up in
            phase_ = Phase::Up;
            since_ = now;
            frames_ = 0;
            return;
        }
        if (phase_ == Phase::Down) {
            if (++frames_ == 1) ++seen_;
            if (count_ == 0 && held_) return;
            if (frames_ >= 1 && now - since_ >= downMs_) {
                phase_ = Phase::Up;
                since_ = now;
                frames_ = 0;
            }
            return;
        }
        if (phase_ == Phase::Up) {
            if (++frames_ < 1 || now - since_ < upMs_) return;
            phase_ = Phase::None;
        }
        if (count_ == 0 || !myTurn) return;
        if (static_cast<int32_t>(queue_[head_].after - arrowsTaken) > 0) return;
        current_ = queue_[head_];
        head_ = (head_ + 1) % QUEUE;
        --count_;
        phase_ = Phase::Down;
        since_ = now;
        frames_ = 0;
    }

    /* Whether a tap is down now, and where. */
    bool down(int16_t& x, int16_t& y) const {
        if (phase_ != Phase::Down) return false;
        x = current_.x;
        y = current_.y;
        return true;
    }
    bool down() const { return phase_ == Phase::Down; }
    /* The tap that is down was a phone's key. */
    bool fromPhone() const { return phase_ == Phase::Down && current_.phone; }

    /* A press is down, or is not yet up again for its frame and its time. */
    bool running() const { return phase_ != Phase::None; }
    /* Nothing running and nothing waiting. */
    bool idle() const { return !running() && count_ == 0; }
    int waiting() const { return count_; }
    /* The number of the next press to go down; only while waiting(). */
    uint32_t nextOrder() const { return queue_[head_].order; }
    /* Whether a press numbered before `order` is still to go down, or is not
     * yet up again for a whole frame. One a key still holds down is finished
     * once a frame has seen it: a held A does not hold up a page key. */
    bool unfinishedBefore(uint32_t order) const {
        if (phase_ != Phase::None && static_cast<int32_t>(current_.order - order) < 0) {
            const bool heldAndSeen = phase_ == Phase::Down && held_ && count_ == 0 && frames_ >= 1;
            if (!heldAndSeen) return true;
        }
        return count_ > 0 && static_cast<int32_t>(queue_[head_].order - order) < 0;
    }
    /* Presses pushed so far, and how many of them a whole frame has seen. */
    uint32_t pushed() const { return pushed_; }
    uint32_t seen() const { return seen_; }

private:
    struct Point {
        int16_t x = 0, y = 0;
        uint32_t after = 0;
        uint32_t order = 0;
        bool phone = false;
    };
    enum class Phase : uint8_t { None, Down, Dropped, Up };
    uint32_t downMs_, upMs_;
    bool held_ = false;
    Point queue_[QUEUE];
    int head_ = 0, count_ = 0;
    Point current_;
    Phase phase_ = Phase::None;
    uint32_t since_ = 0;
    uint32_t frames_ = 0;
    uint32_t pushed_ = 0, seen_ = 0;
};

/* A button that is a finger on the glass: down for as long as it is held,
 * and for at least the whole frame after it went down, so a press and its
 * release read in one service still reach the screen. */
class Button : public Taps {
public:
    Button() : Taps(0, 0) {}
    /* Whether it is held now. True when that is a press just made, which is
     * queued as push() queues one: after those arrows, by that number. */
    bool hold(bool held, uint32_t after = 0, uint32_t order = 0) {
        const bool made = held && !was_ && push(0, 0, after, order);
        Taps::hold(held);
        was_ = held;
        return made;
    }

private:
    bool was_ = false;
};

/* A finger on a phone's touch pad. The phone says it landed at a place, then
 * where it has got to, then that it lifted, and any number of those can come
 * between two frames. A stroke is one landing to its lift, and the firmware
 * sees each: down for a whole frame where it landed, because a tracing game
 * begins there, then wherever the finger is by the next frame, and up once a
 * frame has seen the last place it was. */
class Finger {
public:
    static constexpr int STROKES = 8;

    /* The finger is at (x, y). It landed there, or it was on the pad already
     * and has moved. One whose stroke was called off, or that found STROKES
     * waiting, does nothing until it has been lifted. */
    void at(int16_t x, int16_t y) {
        if (ignored_) return;
        if (touching_) {
            Stroke& s = strokes_[(head_ + count_ - 1) % STROKES];
            s.x = x;
            s.y = y;
        } else if (count_ == STROKES) {
            ignored_ = true;
        } else {
            strokes_[(head_ + count_) % STROKES] = Stroke{x, y, x, y};
            ++count_;
            touching_ = true;
        }
    }
    void lift() { ignored_ = touching_ = false; }

    /* Every stroke is forgotten, and one that is down comes up now. */
    void drop() {
        ignored_ = ignored_ || touching_;
        touching_ = false;
        head_ = count_ = 0;
        if (phase_ == Phase::Down) phase_ = Phase::Dropped;
    }

    /* A frame of the firmware's is about to begin. `mayLand` is false while
     * another press is down or only just up. */
    void frameBegins(bool mayLand = true) {
        if (phase_ == Phase::Dropped) {   // this frame is the whole one it is up in
            phase_ = Phase::Up;
            return;
        }
        if (phase_ == Phase::Down) {
            const Stroke& s = strokes_[head_];
            if (!held() && x_ == s.x && y_ == s.y) {
                head_ = (head_ + 1) % STROKES;
                --count_;
                phase_ = Phase::Up;
                return;
            }
            x_ = s.x;
            y_ = s.y;
            return;
        }
        phase_ = Phase::None;   // up for a whole frame, if it was up at all
        if (count_ == 0 || !mayLand) return;
        x_ = strokes_[head_].landX;
        y_ = strokes_[head_].landY;
        phase_ = Phase::Down;
    }

    /* Whether it is down for the firmware now, and where. */
    bool down(int16_t& x, int16_t& y) const {
        if (phase_ != Phase::Down) return false;
        x = x_;
        y = y_;
        return true;
    }
    /* Down, and still on the pad: it stays down for as long as it likes. */
    bool held() const { return phase_ == Phase::Down && touching_ && count_ == 1; }
    /* Down, or not yet up again for a whole frame. */
    bool running() const { return phase_ != Phase::None; }

private:
    struct Stroke {
        int16_t landX = 0, landY = 0;
        int16_t x = 0, y = 0;   // the last place it was
    };
    enum class Phase : uint8_t { None, Down, Dropped, Up };
    Stroke strokes_[STROKES];   // the one that is down is the first
    int head_ = 0, count_ = 0;
    bool touching_ = false;     // the last of them has not lifted
    bool ignored_ = false;
    Phase phase_ = Phase::None;
    int16_t x_ = 0, y_ = 0;     // where this frame sees it
};

/* A press held for at least `ms` and for the whole frame after it began; one
 * started while it is on makes it longer rather than a second press. That is
 * the wake-up press: a button pressed in the dark wakes the panel, and three
 * pressed at once must not wake it and then go Home. */
class Pulse {
public:
    void start(uint32_t now, uint32_t frame, uint32_t ms) {
        started_ = true;
        untilMs_ = now + ms;
        untilFrame_ = frame + 2;   // the next frame begins, and ends
    }
    bool on(uint32_t now, uint32_t frame) const {
        return started_ && (static_cast<int32_t>(untilMs_ - now) > 0 ||
                            static_cast<int32_t>(untilFrame_ - frame) > 0);
    }

private:
    bool started_ = false;
    uint32_t untilMs_ = 0;
    uint32_t untilFrame_ = 0;
};

/* What a step of the selector should do: nothing, a fresh press, or a repeat
 * of the one held, and which way. `waiting` when there is a press to take but
 * the A before it has not been seen yet, or a repeat is due and an A has not:
 * until then no arrow does anything. */
struct ArrowStep {
    int dx = 0, dy = 0;
    bool fresh = false;
    bool repeat = false;
    bool waiting = false;
    bool any() const { return fresh || repeat; }
};

/* The d-pad's presses and repeats. */
class Arrows {
public:
    static constexpr int QUEUE = 8;

    /* A direction went down -- the pad, the keyboard, a phone, a script.
     * `after` is how many presses of A came before it (Taps::pushed()): it is
     * not taken until step() is told a frame has seen that many. */
    void pressed(int dx, int dy, uint32_t after = 0) {
        if (count_ == QUEUE) return;
        queue_[(head_ + count_) % QUEUE] = Dir{static_cast<int8_t>(dx), static_cast<int8_t>(dy), after};
        ++count_;
        ++pushed_;
    }
    /* Forget the presses waiting: they only woke a sleeping panel. */
    void clear() { head_ = count_ = 0; }

    /* Presses remembered so far, and how many of them have been stepped (or
     * forgotten): an A pressed after an arrow waits for it. */
    uint32_t pushed() const { return pushed_; }
    uint32_t taken() const { return pushed_ - static_cast<uint32_t>(count_); }

    /* One step: what is held now, the time and the frame. At most one move:
     * a press waiting, else a repeat once its time and its frames have come.
     * Every key that goes down is told to pressed(), so a held direction that
     * changes with no press waiting changed because another key was let go
     * (Up held, Right pressed, Up let go). Its own press has been stepped
     * already: its repeat starts from here, and it does not step again.
     * `pressesSeen` and `pressesPushed` are A's (Taps): a repeat that comes
     * due while one is unseen waits, or that A would land next door. */
    ArrowStep step(int heldDx, int heldDy, uint32_t now, uint32_t frame, uint32_t firstRepeatMs,
                   uint32_t repeatMs, uint32_t pressesSeen = 0, uint32_t pressesPushed = 0) {
        ArrowStep s;
        const bool held = heldDx != 0 || heldDy != 0;
        if (count_ > 0) {
            if (static_cast<int32_t>(queue_[head_].after - pressesSeen) > 0) {
                s.waiting = true;
            } else {
                s.dx = queue_[head_].dx;
                s.dy = queue_[head_].dy;
                s.fresh = true;
                head_ = (head_ + 1) % QUEUE;
                --count_;
            }
        } else if (held && (heldDx != lastDx_ || heldDy != lastDy_)) {
            repeatAtMs_ = now + firstRepeatMs;
            stepFrame_ = frame;
        } else if (held && static_cast<int32_t>(now - repeatAtMs_) >= 0 &&
                   frame - stepFrame_ >= REPEAT_FRAMES) {
            if (static_cast<int32_t>(pressesPushed - pressesSeen) > 0) {
                s.waiting = true;
            } else {
                s.dx = heldDx;
                s.dy = heldDy;
                s.repeat = true;
            }
        }
        lastDx_ = heldDx;
        lastDy_ = heldDy;
        if (s.any()) {
            repeatAtMs_ = now + (s.fresh ? firstRepeatMs : repeatMs);
            stepFrame_ = frame;
        }
        return s;
    }

private:
    struct Dir {
        int8_t dx = 0, dy = 0;
        uint32_t after = 0;
    };
    Dir queue_[QUEUE];
    int head_ = 0, count_ = 0;
    int lastDx_ = 0, lastDy_ = 0;
    uint32_t repeatAtMs_ = 0;
    uint32_t stepFrame_ = 0;
    uint32_t pushed_ = 0;
};

}   // namespace HostFrameTaps
