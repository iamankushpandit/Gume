// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* A finger swiped left or right across a screen with pages turns the page,
 * through the screen's own Prev and Next buttons, as L1 and R1 do.
 *
 * Every screen takes one touch point, and the pager screens act on the press
 * itself: a launcher tile opens its game the moment it is touched. So on a
 * screen that has both a Prev and a Next, the finger is not handed to the
 * firmware the moment it lands. It is held back until it says what it is:
 *
 *   - lifted where it landed: a tap, given to the firmware where it landed;
 *   - moved sideways far enough, quickly enough: a swipe. The firmware is
 *     never told the finger was down; it sees a press of Prev or Next;
 *   - held still, moved up or down, or moved sideways slowly: a press, or a
 *     drag -- the rail's scrub, a list's scroll bar. The firmware is given
 *     the press where the finger landed and then the finger as it moves.
 *
 * On a screen without a pager nothing is held back, so a slider, a tracing
 * game and the Draw-and-guess canvas see the finger exactly as before. The
 * pager is read when the finger lands, from the labels the panel shim saw
 * drawn (TFT_eSPI::pagerTarget()); a screen that changes under a finger
 * already down does not change what that finger is.
 *
 * Pure, header-only and with no clock of its own: every time is the caller's
 * milliseconds, every position the firmware's frame pixels. Shared by the
 * SDL host (HostInput.cpp) and Android (HostPlatformAndroid.cpp); tested by
 * test/host/host_swipe_test.cpp. update() may be called any number of times
 * with the same time and finger -- the panel is polled more than once a
 * frame -- and answers the same. */

#include <cmath>
#include <cstdint>

namespace HostSwipe {

/* A finger: whether it is down, and where. */
struct Point {
    bool down = false;
    int16_t x = 0;
    int16_t y = 0;
};

/* Where the screen's own Prev and Next are, if it has both. */
struct Pager {
    bool shown = false;
    int16_t prevX = 0, prevY = 0;
    int16_t nextX = 0, nextY = 0;
};

/* Still for this long: a press, not the start of a swipe. */
constexpr uint32_t HOLD_MS = 200;
/* A swipe crosses its distance within this; slower is a drag. */
constexpr uint32_t SWIPE_MAX_MS = 500;
/* How long a tap or a Prev/Next press is held for the firmware: several
 * frames, so a frame sees it down and a later one sees it lift. */
constexpr uint32_t TAP_MS = 100;
/* After a press held back, the point where the finger landed is given for
 * this long before the finger's own position, so the frame that sees the
 * press sees it where it began (two 20 ms frames). */
constexpr uint32_t LANDING_MS = 40;

/* Distances, as fractions of the frame's short side, so a swipe is the same
 * gesture at every UI scale and either way up: a sixth of it to turn the
 * page, and a twenty-fourth of it still counts as a finger that has not
 * moved -- 40 and 10 pixels on 320x240. */
inline int swipeDistance(int shortSide) { return shortSide / 6 > 12 ? shortSide / 6 : 12; }
inline int tapSlop(int shortSide) { return shortSide / 24 > 4 ? shortSide / 24 : 4; }

/* A movement, measured along the line from Prev to Next and across it.
 * "Across the page" is that line, not the frame's x: a screen laid out in
 * portrait is drawn turned on the frame, and its Prev and Next are where the
 * player's left and right are. With no line (the two at one point) it is the
 * frame's x. */
struct Motion {
    float along = 0.0f;    // towards Next is positive
    float across = 0.0f;   // always positive
};
inline Motion measure(int dx, int dy, int axisX, int axisY) {
    float ax = static_cast<float>(axisX), ay = static_cast<float>(axisY);
    float len2 = ax * ax + ay * ay;
    if (len2 < 1.0f) {
        ax = 1.0f;
        ay = 0.0f;
        len2 = 1.0f;
    }
    const float dot = dx * ax + dy * ay;
    const float cross = dx * ay - dy * ax;
    const float len = std::sqrt(len2);
    Motion m;
    m.along = dot / len;
    m.across = (cross < 0 ? -cross : cross) / len;
    return m;
}

/* Which way a movement turns the page: +1 the next page (the finger moved
 * away from Next, towards Prev: right to left, as a page of a book is
 * turned), -1 the one before, 0 not a swipe -- too short, or more up and
 * down than across. `axisX`, `axisY` run from Prev to Next. */
inline int turnFor(int dx, int dy, int shortSide, int axisX = 1, int axisY = 0) {
    const Motion m = measure(dx, dy, axisX, axisY);
    const float along = m.along < 0 ? -m.along : m.along;
    if (along < static_cast<float>(swipeDistance(shortSide))) return 0;
    if (along * 2.0f < m.across * 3.0f) return 0;   // across half as much again as up and down
    return m.along < 0 ? 1 : -1;
}

/* A game's Prev and Next are its own buttons, not pages of a screen: in Trace
 * they are the letter before and after, and the bar of an A, drawn quickly,
 * was a swipe that opened the Z (issue 398). So a game has no pager, and its
 * finger is never held back either. Every caller asks through this. */
inline Pager outsideGames(bool gameUp, Pager p) {
    if (gameUp) p.shown = false;
    return p;
}

class Recogniser {
public:
    void setFrame(int frameW, int frameH) {
        const int shortSide = frameW < frameH ? frameW : frameH;
        size_ = shortSide > 0 ? shortSide : 240;
    }

    /* The touch point to give the firmware now. */
    Point update(uint32_t now, const Point& finger, const Pager& pager) {
        switch (state_) {
            case State::Idle:
                if (finger.down) {
                    start_ = last_ = finger;
                    startMs_ = now;
                    pager_ = pager;
                    state_ = pager.shown ? State::Pending : State::Pass;
                    landingUntilMs_ = now;   // nothing held back: no landing to replay
                }
                break;
            case State::Pending: {
                /* A lifted finger has no position of its own: judge it
                 * where it was last seen. */
                if (finger.down) last_ = finger;
                const int dx = last_.x - start_.x;
                const int dy = last_.y - start_.y;
                const int slop = tapSlop(size_);
                const bool moved = (dx < 0 ? -dx : dx) > slop || (dy < 0 ? -dy : dy) > slop;
                const int axisX = pager_.nextX - pager_.prevX;
                const int axisY = pager_.nextY - pager_.prevY;
                if (!finger.down) {
                    /* Lifted without being anything else: a tap where it
                     * landed. Moved, and still not a swipe: nothing. */
                    if (!moved) give(start_.x, start_.y, now);
                    state_ = State::Idle;
                    break;
                }
                const int turn = turnFor(dx, dy, size_, axisX, axisY);
                if (turn != 0 && now - startMs_ <= SWIPE_MAX_MS) {
                    lastTurn_ = turn;
                    ++turns_;
                    if (turn > 0) give(pager_.nextX, pager_.nextY, now);
                    else give(pager_.prevX, pager_.prevY, now);
                    state_ = State::Swallow;
                    break;
                }
                /* Up and down the page -- a scroll bar, the letter rail -- is
                 * a drag from the moment it is plainly that. */
                const Motion m = measure(dx, dy, axisX, axisY);
                const float along = m.along < 0 ? -m.along : m.along;
                const bool upDown = m.across > static_cast<float>(slop) && m.across >= along;
                const bool still = !moved && now - startMs_ >= HOLD_MS;
                const bool slow = now - startMs_ > SWIPE_MAX_MS;
                if (upDown || still || slow) {
                    state_ = State::Pass;
                    landingUntilMs_ = now + LANDING_MS;
                }
                break;
            }
            case State::Pass:
            case State::Swallow:
                if (!finger.down) state_ = State::Idle;
                break;
        }

        Point out;
        if (now >= tapFromMs_ && now < tapFromMs_ + TAP_MS) {
            out.down = true;
            out.x = tapX_;
            out.y = tapY_;
        } else if (state_ == State::Pass && finger.down) {
            out = now < landingUntilMs_ ? start_ : finger;
            out.down = true;
        }
        return out;
    }

    /* Swipes recognised so far, and which way the last went (+1 next, -1
     * prev): for the log and the tests. */
    int turns() const { return turns_; }
    int lastTurn() const { return lastTurn_; }
    /* True while a finger is down and not yet known to be a tap, a drag or a
     * swipe. */
    bool pending() const { return state_ == State::Pending; }

private:
    enum class State : uint8_t { Idle, Pending, Pass, Swallow };

    void give(int16_t x, int16_t y, uint32_t now) {
        tapX_ = x;
        tapY_ = y;
        tapFromMs_ = now;
    }

    State state_ = State::Idle;
    int size_ = 240;   // the frame's short side
    Point start_;
    Point last_;
    uint32_t startMs_ = 0;
    uint32_t landingUntilMs_ = 0;
    Pager pager_;
    /* A press given for the finger: a tap held back, or Prev or Next. */
    uint32_t tapFromMs_ = 0xFFFFFFFFu - TAP_MS;
    int16_t tapX_ = 0, tapY_ = 0;
    int turns_ = 0;
    int lastTurn_ = 0;
};

}   // namespace HostSwipe
