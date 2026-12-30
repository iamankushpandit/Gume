// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>
#include <cstdlib>

/* Where the d-pad's selector goes next: pure arithmetic on boxes, no device.
 * The boxes are the controls on the screen in the frame the d-pad is turned
 * into, so up on the d-pad is up as the screen is seen in every rotation.
 *
 * Shared by both selectors: the Linux host's, which finds the boxes in its
 * panel shim (host/src/HostTftFocus.cpp), and the firmware's on a board with
 * keys (engine/AppRuntimeSelector.cpp, ui/FocusRecorder.cpp). One copy, so
 * the two consoles cannot come to disagree about where right goes. */
namespace FocusMath {

struct Box {
    int16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // inclusive
    bool header = false;                      // a header icon rather than part of the screen
    bool tab = false;                         // one of a tab strip
    bool pager = false;                       // the Prev or Next of a screen in pages
    int cx() const { return (x0 + x1) / 2; }
    int cy() const { return (y0 + y1) / 2; }
    bool same(const Box& o) const { return x0 == o.x0 && y0 == o.y0 && x1 == o.x1 && y1 == o.y1; }
};

/* The box nearest to the point that is the screen's own, not the header's, or
 * -1 when there are none. */
inline int nearestOwn(const Box* boxes, int count, int x, int y) {
    int best = -1;
    int64_t bestScore = 0;
    for (int i = 0; i < count; ++i) {
        if (boxes[i].header) continue;
        const int64_t dx = boxes[i].cx() - x;
        const int64_t dy = boxes[i].cy() - y;
        const int64_t score = dx * dx + dy * dy;
        if (best < 0 || score < bestScore) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

/* The first of the screen's own controls, reading as a page is read: the
 * topmost row, then its leftmost. The tabs only when `tabs`. -1 for none. */
inline int firstOwn(const Box* boxes, int count, bool tabs = true) {
    int best = -1;
    for (int i = 0; i < count; ++i) {
        if (boxes[i].header || (boxes[i].tab && !tabs)) continue;
        if (best < 0) {
            best = i;
            continue;
        }
        const Box& a = boxes[i];
        const Box& b = boxes[best];
        const bool sameRow = a.y0 < b.y1 && b.y0 < a.y1;
        if (sameRow ? a.x0 < b.x0 : a.y0 < b.y0) best = i;
    }
    return best;
}

/* Where a screen that names nothing to go on with is started: its first
 * control under the tabs, since a tab strip is what a person is already on,
 * and the tabs where there is nothing else. */
inline int firstToGoOn(const Box* boxes, int count) {
    const int at = firstOwn(boxes, count, false);
    return at >= 0 ? at : firstOwn(boxes, count);
}

/* The box nearest to the point, or -1 when there are none. */
inline int nearest(const Box* boxes, int count, int x, int y) {
    int best = -1;
    int32_t bestScore = 0;
    for (int i = 0; i < count; ++i) {
        const int32_t dx = boxes[i].cx() - x;
        const int32_t dy = boxes[i].cy() - y;
        const int32_t score = dx * dx + dy * dy;
        if (best < 0 || score < bestScore) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

/* Where the selector goes when the control `gone` it was on is no longer
 * there: from the screen's own control to the nearest of the screen's own,
 * and to the header only when the screen has none. The nearest of any kind
 * put it on a header icon when a card covered the top of a board, and the OK
 * meant for the card pressed the icon. */
inline int follow(const Box* boxes, int count, const Box& gone) {
    const int own = gone.header ? -1 : nearestOwn(boxes, count, gone.cx(), gone.cy());
    return own >= 0 ? own : nearest(boxes, count, gone.cx(), gone.cy());
}

/* The box the selector moves to from `from`, for one of (dx, dy) being +1 or
 * -1, or -1 when nothing lies that way.
 *
 * A box must be further along the direction, and either share the row or
 * column with `from` or sit within a cone about it: without the cone, right
 * from the last tile on a page lands on a Next button far below it, where the
 * player meant to turn the page. Anything on the line beats anything off it,
 * whatever the distance, so right from a wide space bar is the key beside it
 * and not a nearer one on the row above. Sideways distance counts double, so a
 * staggered keyboard row still goes to the key most nearly underneath. */
constexpr int32_t OFF_THE_LINE = 100000;

inline int step(const Box* boxes, int count, const Box& from, int dx, int dy) {
    int best = -1;
    int32_t bestScore = 0;
    for (int i = 0; i < count; ++i) {
        const Box& b = boxes[i];
        if (b.same(from)) continue;
        const int32_t along = (b.cx() - from.cx()) * dx + (b.cy() - from.cy()) * dy;
        if (along <= 0) continue;
        /* A box lying across the line straight ahead is not off to a side,
         * however far away its middle is: a wide button under two narrow ones
         * was stepped over for the narrow one below it. */
        const bool ahead = dx != 0 ? (b.y0 <= from.cy() && b.y1 >= from.cy())
                                   : (b.x0 <= from.cx() && b.x1 >= from.cx());
        const int32_t across = ahead ? 0
                               : dx != 0 ? std::abs(b.cy() - from.cy()) : std::abs(b.cx() - from.cx());
        const bool shared = dx != 0 ? (b.y0 <= from.y1 && b.y1 >= from.y0)
                                    : (b.x0 <= from.x1 && b.x1 >= from.x0);
        if (!shared && across > along) continue;
        /* Going up, the header comes after everything on the screen: a small
         * button under it was passed over for the gear, which is a step along
         * the header from anywhere in it. */
        const bool leaving = dy != 0 && b.header && !from.header;
        /* And going across, Prev and Next come after the page they turn. A
         * page with one game on it has nothing level with the letters at the
         * foot of the launcher's rail: left from W went to Next, which is
         * near, and never to the game, which is what the page is for. */
        const bool turning = dx != 0 && b.pager && !from.pager && !shared;
        const int32_t score = along + 2 * across + (shared ? 0 : OFF_THE_LINE) +
                              (leaving || turning ? 2 * OFF_THE_LINE : 0);
        if (best < 0 || score < bestScore) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

/* Past the edge of a screen that goes round (Ui::setWrapStops()): the other
 * end of the row, or the key most nearly in line in the row at the other side.
 * -1 where there is nowhere else. The header is no part of it. */
inline int wrapRound(const Box* boxes, int count, const Box& from, int dx, int dy) {
    if (from.header) return -1;
    int best = -1;
    for (int i = 0; i < count; ++i) {
        const Box& b = boxes[i];
        if (b.header || b.same(from)) continue;
        if (dx != 0) {
            if (b.y0 > from.y1 || b.y1 < from.y0) continue;
            if (best < 0 || (b.cx() - boxes[best].cx()) * dx < 0) best = i;
        } else if (best < 0 || (b.cy() - boxes[best].cy()) * dy < 0) {
            best = i;
        }
    }
    if (best < 0 || dx != 0) return best;
    const Box row = boxes[best];
    if (row.y0 <= from.y1 && row.y1 >= from.y0) return -1;   // the only row
    int32_t least = -1;
    for (int i = 0; i < count; ++i) {
        const Box& b = boxes[i];
        if (b.header || b.y0 > row.y1 || b.y1 < row.y0) continue;
        const int32_t off = b.x0 <= from.cx() && b.x1 >= from.cx() ? 0 : std::abs(b.cx() - from.cx());
        if (least < 0 || off < least) {
            least = off;
            best = i;
        }
    }
    return best;
}

/* step(), and round the edge where the screen goes round. */
inline int stepOrRound(const Box* boxes, int count, const Box& from, int dx, int dy, bool round) {
    const int next = step(boxes, count, from, dx, dy);
    return next >= 0 || !round ? next : wrapRound(boxes, count, from, dx, dy);
}

/* Up or down when step() found nothing: the nearest box lying wholly above
 * or below `from`, however far to the side, or -1 when there is none. Never
 * for left and right, where nothing in the cone means the next page.
 *
 * The cone keeps a press from sliding sideways, but a lone control set off to
 * one side of a wide row -- the Wi-Fi password's Show checkbox, at the right
 * end of the field above a keyboard -- is then reachable only from the two or
 * three keys under it, and up from any other key does nothing at all. That
 * was a control with no way in from most of the screen. Callers try this
 * only once a list that scrolls that way has had its turn, so the rest of a
 * list still comes before a control beyond it. Sideways distance counts
 * double, as in step(). */
inline int stepBeyond(const Box* boxes, int count, const Box& from, int dy) {
    if (dy == 0) return -1;
    int best = -1;
    int32_t bestScore = 0;
    for (int i = 0; i < count; ++i) {
        const Box& b = boxes[i];
        const bool beyond = dy < 0 ? b.y1 < from.y0 : b.y0 > from.y1;
        if (!beyond) continue;
        const int32_t along = (b.cy() - from.cy()) * dy;
        const int32_t across = std::abs(b.cx() - from.cx());
        const int32_t score = along + 2 * across;
        if (best < 0 || score < bestScore) {
            best = i;
            bestScore = score;
        }
    }
    return best;
}

/* After a page turn: the box at the far end of `from`'s row, where the eye
 * expects to arrive, or -1 when nothing else shares the row. */
inline int rowEnd(const Box* boxes, int count, const Box& from, bool leftmost) {
    int best = -1;
    for (int i = 0; i < count; ++i) {
        const Box& b = boxes[i];
        if (b.y0 > from.y1 || b.y1 < from.y0) continue;
        if (best < 0 || (leftmost ? b.cx() < boxes[best].cx() : b.cx() > boxes[best].cx())) best = i;
    }
    return best;
}

}   // namespace FocusMath
