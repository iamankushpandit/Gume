// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The d-pad selector's ring as rectangles of real pixels: a rounded outline
 * of a given thickness, cut into the spans a renderer fills. Pure arithmetic,
 * so test/host/ring_spans_test.cpp compiles it as it is.
 *
 * The ring is drawn over the panel's frame rather than into it (HostInput,
 * HostPlatform), so it can follow a control's corners at the real resolution
 * instead of in blocks of the UI scale: a square theme gets a square ring, a
 * rounded one a ring with the control's own corners. Straight edges come out
 * as one rectangle each; only the rows a corner bends are cut row by row. */

#include <math.h>
#include <stdint.h>

namespace HostRing {

struct Span {
    int x = 0, y = 0, w = 0, h = 0;
    uint16_t colour = 0;   // RGB565
};

/* How far in from the side the outline of a rounded rectangle starts on row
 * `y` of `h`, for corner radius `r`: 0 away from the corners. */
inline int cornerInset(int y, int h, int r) {
    if (r <= 0) return 0;
    int fromEdge = -1;
    if (y < r) fromEdge = y;
    else if (y >= h - r) fromEdge = h - 1 - y;
    if (fromEdge < 0) return 0;
    const float dy = static_cast<float>(r) - (static_cast<float>(fromEdge) + 0.5f);
    const float dx = sqrtf(static_cast<float>(r) * r - dy * dy);
    return static_cast<int>(static_cast<float>(r) - dx + 0.5f);
}

/* Appends the spans of an outline `t` thick round (x, y, w, h), corner radius
 * `r`, to out[n..max), cut to the clip (cx0..cx1, cy0..cy1 inclusive). The
 * inner edge has radius r - t, so the band keeps its thickness round a
 * corner. Returns the new count; spans that do not fit are dropped. */
inline int outline(int x, int y, int w, int h, int r, int t, uint16_t colour, int cx0, int cy0,
                   int cx1, int cy1, Span* out, int n, int max) {
    if (w <= 0 || h <= 0 || t <= 0) return n;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    if (r < 0) r = 0;
    const int shorter = w < h ? w : h;
    if (t * 2 > shorter) t = shorter / 2 > 0 ? shorter / 2 : 1;
    const int ri = r - t > 0 ? r - t : 0;
    const int wi = w - 2 * t, hi = h - 2 * t;
    auto add = [&](int sx, int sy, int sw, int sh) {
        int x0 = sx, y0 = sy, x1 = sx + sw - 1, y1 = sy + sh - 1;
        if (x0 < cx0) x0 = cx0;
        if (y0 < cy0) y0 = cy0;
        if (x1 > cx1) x1 = cx1;
        if (y1 > cy1) y1 = cy1;
        if (x1 < x0 || y1 < y0 || n >= max) return;
        out[n].x = x0;
        out[n].y = y0;
        out[n].w = x1 - x0 + 1;
        out[n].h = y1 - y0 + 1;
        out[n].colour = colour;
        ++n;
    };
    /* The middle rows, where both edges are straight: two tall rectangles. */
    const int m = r > t ? r : t;
    if (h - 2 * m > 0) {
        add(x, y + m, t, h - 2 * m);
        add(x + w - t, y + m, t, h - 2 * m);
    }
    /* The rows a corner bends, and the top and bottom bands. */
    for (int row = 0; row < h; ++row) {
        if (row >= m && row < h - m) continue;
        const int o = cornerInset(row, h, r);
        if (row < t || row >= h - t || wi <= 0 || hi <= 0) {
            add(x + o, y + row, w - 2 * o, 1);
            continue;
        }
        const int in = t + cornerInset(row - t, hi, ri);
        add(x + o, y + row, in - o, 1);
        add(x + w - in, y + row, in - o, 1);
    }
    return n;
}

}   // namespace HostRing
