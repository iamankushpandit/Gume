// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A swipe across a screen with pages: what is a tap, what is a swipe and
 * which way it turns, what stays a drag, and what a screen with no pager is
 * given. Built against host/src/HostSwipe.h (pure, header-only):
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/host_swipe_test.cpp -o swipe_test && ./swipe_test
 */

#include <cstdio>
#include <cstdlib>

#include "HostSwipe.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

using namespace HostSwipe;

namespace {

constexpr int W = 320;
constexpr int H = 240;

Pager pager() {
    Pager p;
    p.shown = true;
    p.prevX = 40;
    p.prevY = 220;
    p.nextX = 280;
    p.nextY = 220;
    return p;
}

Point at(int x, int y) {
    Point p;
    p.down = true;
    p.x = static_cast<int16_t>(x);
    p.y = static_cast<int16_t>(y);
    return p;
}

const Point UP{};

/* A finger moved in a straight line from (x0, y0) to (x1, y1) over `ms`,
 * sampled every 10 ms from `t0`, then lifted. Answers what the firmware saw
 * and when, through the out-parameters. */
struct Seen {
    bool anyDown = false;
    bool sawAt = false;   // down at (wantX, wantY)
    bool sawElsewhere = false;
    int firstX = -1, firstY = -1;
};

Seen run(Recogniser& r, uint32_t t0, int x0, int y0, int x1, int y1, uint32_t ms,
         const Pager& pg, int wantX, int wantY) {
    Seen s;
    auto note = [&](const Point& p) {
        if (!p.down) return;
        if (!s.anyDown) {
            s.firstX = p.x;
            s.firstY = p.y;
        }
        s.anyDown = true;
        if (p.x == wantX && p.y == wantY) s.sawAt = true;
        else s.sawElsewhere = true;
    };
    for (uint32_t t = 0; t <= ms; t += 10) {
        const int x = x0 + static_cast<int>((x1 - x0) * static_cast<long>(t) / (ms ? ms : 1));
        const int y = y0 + static_cast<int>((y1 - y0) * static_cast<long>(t) / (ms ? ms : 1));
        note(r.update(t0 + t, at(x, y), pg));
        note(r.update(t0 + t, at(x, y), pg));   // polled twice a frame: same answer
    }
    for (uint32_t t = ms + 10; t <= ms + 400; t += 10) note(r.update(t0 + t, UP, pg));
    return s;
}

}   // namespace

int main() {
    /* The arithmetic. */
    CHECK(swipeDistance(240) == 40);
    CHECK(swipeDistance(480) == 80);
    CHECK(tapSlop(240) == 10);
    CHECK(turnFor(-40, 0, H) == 1);      // left: the next page
    CHECK(turnFor(40, 0, H) == -1);      // right: the page before
    CHECK(turnFor(-39, 0, H) == 0);      // not far enough
    CHECK(turnFor(-60, 40, H) == 1);     // a little slanted is still across
    CHECK(turnFor(-60, 41, H) == 0);     // too slanted
    CHECK(turnFor(0, -80, H) == 0);      // up and down is never a page
    /* A screen laid out in portrait, drawn turned on the frame: its Prev is
     * at one end of the frame's y and its Next at the other, so the
     * player's right-to-left swipe runs along the frame's y... */
    CHECK(turnFor(0, 50, H, 0, -200) == 1);    // away from Next, towards Prev
    CHECK(turnFor(0, -50, H, 0, -200) == -1);
    CHECK(turnFor(-50, 0, H, 0, -200) == 0);   // ...and the frame's x is up and down
    /* Turned over by half: Prev on the right, Next on the left. */
    CHECK(turnFor(50, 0, H, -240, 0) == 1);
    /* Prev and Next at one point: the frame's x. */
    CHECK(turnFor(-50, 0, H, 0, 0) == 1);

    /* A quick swipe left: Next is pressed, and nothing where the finger was. */
    {
        Recogniser r;
        r.setFrame(W, H);
        const Seen s = run(r, 1000, 200, 120, 100, 125, 120, pager(), 280, 220);
        CHECK(s.sawAt);
        CHECK(!s.sawElsewhere);
        CHECK(r.turns() == 1 && r.lastTurn() == 1);
    }
    /* A quick swipe right: Prev. */
    {
        Recogniser r;
        r.setFrame(W, H);
        const Seen s = run(r, 1000, 100, 120, 200, 118, 150, pager(), 40, 220);
        CHECK(s.sawAt);
        CHECK(!s.sawElsewhere);
        CHECK(r.turns() == 1 && r.lastTurn() == -1);
    }
    /* A tap: given where it landed, once lifted, and never a page. */
    {
        Recogniser r;
        r.setFrame(W, H);
        const Seen s = run(r, 1000, 150, 100, 153, 102, 80, pager(), 150, 100);
        CHECK(s.sawAt);
        CHECK(!s.sawElsewhere);
        CHECK(r.turns() == 0);
    }
    /* Held still: a press, given at once after HOLD_MS, and kept down. */
    {
        Recogniser r;
        r.setFrame(W, H);
        CHECK(!r.update(0, at(150, 100), pager()).down);
        CHECK(r.pending());
        CHECK(!r.update(HOLD_MS - 10, at(151, 100), pager()).down);
        const Point p = r.update(HOLD_MS, at(151, 100), pager());
        CHECK(p.down && p.x == 150 && p.y == 100);
        CHECK(r.update(HOLD_MS + 500, at(151, 100), pager()).down);
        CHECK(!r.update(HOLD_MS + 510, UP, pager()).down);
    }
    /* Up and down -- the rail's scrub, a list's scroll bar: a drag, which
     * lands where the finger landed and then follows it. */
    {
        Recogniser r;
        r.setFrame(W, H);
        CHECK(!r.update(0, at(300, 60), pager()).down);
        const Point p = r.update(20, at(301, 75), pager());
        CHECK(p.down && p.x == 300 && p.y == 60);
        const Point q = r.update(20 + LANDING_MS, at(301, 90), pager());
        CHECK(q.down && q.x == 301 && q.y == 90);
        CHECK(r.turns() == 0);
    }
    /* Across, but slowly: a drag, never a page. */
    {
        Recogniser r;
        r.setFrame(W, H);
        const Seen s = run(r, 0, 200, 100, 100, 100, 3000, pager(), 200, 100);
        CHECK(s.firstX == 200 && s.firstY == 100);   // pressed where it landed
        CHECK(s.sawElsewhere);                         // then followed
        CHECK(r.turns() == 0);
    }
    /* No pager: nothing held back, nothing turned. */
    {
        Recogniser r;
        r.setFrame(W, H);
        const Pager none;
        const Point p = r.update(0, at(200, 100), none);
        CHECK(p.down && p.x == 200 && p.y == 100);
        const Seen s = run(r, 1000, 200, 100, 100, 100, 100, none, 200, 100);
        CHECK(s.firstX == 200);
        CHECK(s.sawElsewhere);
        CHECK(r.turns() == 0);
    }
    /* Two swipes in a row turn two pages, and the firmware sees each press
     * lift before the next. */
    {
        Recogniser r;
        r.setFrame(W, H);
        run(r, 1000, 200, 120, 100, 120, 100, pager(), 280, 220);
        bool lifted = false;
        for (uint32_t t = 1600; t < 1650; t += 10) lifted |= !r.update(t, UP, pager()).down;
        CHECK(lifted);
        run(r, 1700, 200, 120, 100, 120, 100, pager(), 280, 220);
        CHECK(r.turns() == 2);
    }
    /* Scaled up: the same gesture at twice the frame. */
    {
        Recogniser r;
        r.setFrame(640, 480);
        run(r, 0, 400, 200, 330, 200, 100, pager(), 280, 220);
        CHECK(r.turns() == 0);   // 70 px is under a sixth of 480
        run(r, 1000, 400, 200, 300, 200, 100, pager(), 280, 220);
        CHECK(r.turns() == 1);
    }
    /* In portrait: a swipe down the frame along the pager's line turns it,
     * and one across the frame's x is a drag. */
    {
        Recogniser r;
        r.setFrame(W, H);
        Pager turned = pager();
        turned.prevX = turned.nextX = 300;
        turned.prevY = 220;
        turned.nextY = 20;
        run(r, 0, 150, 60, 150, 160, 100, turned, 300, 20);
        CHECK(r.turns() == 1 && r.lastTurn() == 1);
        const Seen s = run(r, 1000, 250, 120, 100, 120, 100, turned, 250, 120);
        CHECK(r.turns() == 1);
        CHECK(s.firstX == 250);
    }
    /* In a game there are no pages, whatever its buttons are called: the bar
     * of an A in Trace is drawn from the finger's landing on, with nothing
     * held back, and opens no other letter. */
    {
        Recogniser r;
        r.setFrame(W, H);
        const Pager game = outsideGames(true, pager());
        CHECK(!game.shown);
        const Point first = r.update(0, at(110, 150), game);
        CHECK(first.down && first.x == 110 && first.y == 150);
        const Seen s = run(r, 100, 110, 150, 210, 150, 150, game, 110, 150);
        CHECK(r.turns() == 0);
        CHECK(s.firstX == 110);
        CHECK(outsideGames(false, pager()).shown);
        run(r, 1000, 110, 150, 210, 150, 150, outsideGames(false, pager()), 40, 220);
        CHECK(r.turns() == 1 && r.lastTurn() == -1);
    }
    std::printf("host swipe: ok\n");
    return 0;
}
