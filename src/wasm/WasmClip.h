// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <math.h>
#include <stdint.h>

/* What a card game may ask a drawing call to do, bounded by the game's area.
 * Pure and header-only, so test/host/wasm_guard_test.cpp and
 * wasm_sandbox_test.cpp compile it as it is; WasmDraw.cpp draws with it.
 *
 * A host function is the one part of a call into a game that the limit on a
 * call cannot interrupt (WasmGuard.h): it is asked before the function runs,
 * not during it. So no host function may take long however large the numbers
 * a game passes. The panel driver's line walks every pixel from one end to
 * the other and its filled circle every row of its radius, clipped or not, so
 * braino_line(0, 0, 2147483647, 0, c) held a board until its watchdog
 * restarted it. Here a line is cut to the area before it is drawn and a
 * circle too big to walk is filled row by row over the area alone, so each
 * costs at most the area's own size; and a batch of rectangles, each of which
 * may cover the area, paints a few areas' worth and no more (Batch). A rectangle's edges are worked out in 64
 * bits, so a width near 2^31 cannot wrap past the clip.
 *
 * And before any of that, every number a drawing call is given -- a
 * position, a width, a radius -- must fit in 16 bits (sane()), or the call
 * draws nothing. The game's area is a few hundred pixels to a side on every
 * console, so nothing it can see is lost; what the rule buys is that no sum
 * anywhere downstream -- x + w here, the area's origin plus x in WasmDraw.cpp,
 * the driver's own arithmetic -- can wrap. A button once tested
 * `x + w <= area` in 32 bits, which a width near 2^31 passed, and handed the
 * driver a rectangle that started inside the area and ran over the top bar;
 * a blit and a sprite go through a raw address window that no viewport
 * clips (Ui::TftRenderer::pushPixels()), so for them the arithmetic here is
 * the only clip there is. */
namespace WasmClip {

/* The range every coordinate and size a game passes must be in. */
constexpr int32_t COORD_MIN = -32768;
constexpr int32_t COORD_MAX = 32767;

inline bool sane(int32_t v) { return v >= COORD_MIN && v <= COORD_MAX; }
inline bool sane(int32_t a, int32_t b) { return sane(a) && sane(b); }
inline bool sane(int32_t a, int32_t b, int32_t c) { return sane(a, b) && sane(c); }
inline bool sane(int32_t a, int32_t b, int32_t c, int32_t d) { return sane(a, b) && sane(c, d); }

/* A rectangle cut to [0, w) x [0, h). False if nothing of it is left. */
inline bool rect(int32_t& x, int32_t& y, int32_t& rw, int32_t& rh, int32_t w, int32_t h) {
    int64_t x0 = x, y0 = y, x1 = static_cast<int64_t>(x) + rw, y1 = static_cast<int64_t>(y) + rh;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > w) x1 = w;
    if (y1 > h) y1 = h;
    if (x1 <= x0 || y1 <= y0) return false;
    x = static_cast<int32_t>(x0);
    y = static_cast<int32_t>(y0);
    rw = static_cast<int32_t>(x1 - x0);
    rh = static_cast<int32_t>(y1 - y0);
    return true;
}

/* How much one call to braino_fill_rects() may paint. Each rectangle is cut
 * to the area, but a call takes up to 4096 of them, and 450 the size of the
 * area are twelve seconds of a 2.8-inch board's SPI bus: its watchdog. So a
 * call paints at most BATCH_AREAS times the area, about a tenth of a second
 * there, and the first rectangle that would pass that ends it. A picture
 * covers the area once; four layers of it in one call is more than any game
 * needs. */
constexpr int32_t BATCH_AREAS = 4;

class Batch {
public:
    Batch(int32_t w, int32_t h) : left_(static_cast<int64_t>(w) * h * BATCH_AREAS) {}
    /* Whether a rectangle of rw x rh, already cut to the area, may be
     * painted. Once it says no, the call is over. */
    bool take(int32_t rw, int32_t rh) {
        left_ -= static_cast<int64_t>(rw) * rh;
        return left_ >= 0;
    }

private:
    int64_t left_;
};

/* How braino_button() is drawn: framed when it lies wholly inside the area
 * (a fill and an outline, which the d-pad's selector takes for a stop),
 * otherwise as much of its fill as is inside, cut by rect(). */
enum class Button : uint8_t { Nothing, Framed, Clipped };

inline Button button(int32_t& x, int32_t& y, int32_t& bw, int32_t& bh, int32_t w, int32_t h) {
    if (!sane(x, y, bw, bh)) return Button::Nothing;
    if (x >= 0 && y >= 0 && bw > 2 && bh > 2 && x + bw <= w && y + bh <= h) return Button::Framed;
    return rect(x, y, bw, bh, w, h) ? Button::Clipped : Button::Nothing;
}

/* Where an image of w x h pixels drawn at (x, y) lands in an area aw x ah:
 * the part inside, and how far into the image's own pixels that part starts.
 * Every pixel pushed is then one of the image's, and every place it goes is
 * inside the area. */
struct Window {
    int32_t x, y, w, h;   // in the area
    uint32_t skip;        // pixels of the image before the window's first
};

/* The largest image side a game may pass. */
constexpr int32_t IMAGE_SIDE_MAX = 1024;

inline bool image(int32_t x, int32_t y, int32_t w, int32_t h, int32_t aw, int32_t ah, Window& out) {
    if (!sane(x, y) || w <= 0 || h <= 0 || w > IMAGE_SIDE_MAX || h > IMAGE_SIDE_MAX) return false;
    int32_t cx = x, cy = y, cw = w, ch = h;
    if (!rect(cx, cy, cw, ch, aw, ah)) return false;
    out = Window{cx, cy, cw, ch,
                 static_cast<uint32_t>(cy - y) * static_cast<uint32_t>(w) + static_cast<uint32_t>(cx - x)};
    return true;
}

/* A line from (x0, y0) to (x1, y1), made short enough to draw in an area w x
 * h. A line whose ends are both within one area's size of the area is left
 * exactly as it is -- the viewport cuts it, and it looks as it always has; a
 * longer one is cut to the area itself (Liang-Barsky). False if none of it
 * crosses the area. */
inline bool line(int32_t& x0, int32_t& y0, int32_t& x1, int32_t& y1, int32_t w, int32_t h) {
    auto near = [](int32_t v, int32_t size) { return v >= -size && v <= 2 * size; };
    if (near(x0, w) && near(x1, w) && near(y0, h) && near(y1, h)) return true;
    const double dx = static_cast<double>(x1) - x0, dy = static_cast<double>(y1) - y0;
    double t0 = 0.0, t1 = 1.0;
    const double p[4] = {-dx, dx, -dy, dy};
    const double q[4] = {static_cast<double>(x0), (w - 1.0) - x0, static_cast<double>(y0), (h - 1.0) - y0};
    for (int i = 0; i < 4; ++i) {
        if (p[i] == 0.0) {
            if (q[i] < 0.0) return false;   // parallel to this edge and outside it
            continue;
        }
        const double t = q[i] / p[i];
        if (p[i] < 0.0) {
            if (t > t1) return false;
            if (t > t0) t0 = t;
        } else {
            if (t < t0) return false;
            if (t < t1) t1 = t;
        }
    }
    const double ax = x0 + t0 * dx, ay = y0 + t0 * dy, bx = x0 + t1 * dx, by = y0 + t1 * dy;
    x0 = static_cast<int32_t>(lround(ax));
    y0 = static_cast<int32_t>(lround(ay));
    x1 = static_cast<int32_t>(lround(bx));
    y1 = static_cast<int32_t>(lround(by));
    return true;
}

/* How to draw a filled circle in an area w x h. */
enum class Disc : uint8_t {
    Nothing,   // none of it is in the area, or the radius is below zero
    Driver,    // small enough for the driver's own fillCircle()
    Rows,      // too big to walk: fill row() for each row of the area
};

/* The largest radius the driver is given: a circle this big already covers
 * any area its middle can reach. */
inline int64_t driverMaxRadius(int32_t w, int32_t h) { return 2 * (static_cast<int64_t>(w) + h); }

inline Disc disc(int32_t cx, int32_t cy, int32_t r, int32_t w, int32_t h) {
    if (r < 0) return Disc::Nothing;
    const int64_t x = cx, y = cy, rr = r;
    if (x + rr < 0 || x - rr >= w || y + rr < 0 || y - rr >= h) return Disc::Nothing;
    return rr <= driverMaxRadius(w, h) ? Disc::Driver : Disc::Rows;
}

/* Row `y` of the circle, cut to [0, w): the first and last column filled.
 * False if the row has none of it. */
inline bool row(int32_t cx, int32_t cy, int32_t r, int32_t y, int32_t w, int32_t& from, int32_t& to) {
    const double dy = static_cast<double>(y) - cy;
    const double rr = static_cast<double>(r);
    if (dy < -rr || dy > rr) return false;
    const double half = floor(sqrt((rr - dy) * (rr + dy)));   // r^2 - dy^2, without cancelling
    const double a = cx - half, b = cx + half;
    if (b < 0.0 || a > w - 1.0) return false;
    from = a < 0.0 ? 0 : static_cast<int32_t>(a);
    to = b > w - 1.0 ? w - 1 : static_cast<int32_t>(b);
    return from <= to;
}

}  // namespace WasmClip
