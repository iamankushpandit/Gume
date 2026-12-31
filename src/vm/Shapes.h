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

/* Lines, discs, rings and triangles as runs, cut to a box: what the console
 * fills for a game that hands it a list of shapes (braino_fill_shapes()).
 * Pure; the numbers are a game's, each in 16 bits, so every sum here fits.
 *
 * A LIST COMES TO AN END. A run costs its pixels and RUN_COSTS more, for the
 * panel is told where each one goes; a row or a step of a line that comes to
 * nothing costs a STEP. A list may spend four times the game's area, as one of
 * fill_rects() may: the shape that would pass that, and all after it, are not
 * drawn. */

namespace Vm {

/* An entry, as wasm/braino.h has it. */
struct Shape {
    int16_t x, y, w, h;
    uint16_t colour, kind;
};
static_assert(sizeof(Shape) == 12, "braino_shape is 12 bytes in wasm/braino.h");

enum ShapeKind : uint16_t {
    SHAPE_RECT, SHAPE_CLIP, SHAPE_LINE, SHAPE_WIDE, SHAPE_WIDE_DOWN, SHAPE_DISC, SHAPE_RING, SHAPE_FRAME,
    SHAPE_TRIANGLE,   // two corners; the third is the first of the entry after it
    SHAPE_KINDS
};

/* Runs go to out.run(x, y, w, h, colour), never empty and never outside. */
template <class Out>
struct Pen {
    Out& out;
    int left, top, right, bottom;
    int64_t left_ = 0;     // to be spent
    static constexpr int RUN_COSTS = 16;

    bool over() const { return left_ < 0; }
    void rect(int x, int y, int w, int h, uint16_t k) {
        int r = x + w, b = y + h;
        if (r > right) r = right;
        if (b > bottom) b = bottom;
        if (x < left) x = left;
        if (y < top) y = top;
        --left_;
        if (x >= r || y >= b) return;
        left_ -= static_cast<int64_t>(r - x) * (b - y) + RUN_COSTS;
        if (left_ >= 0) out.run(x, y, r - x, b - y, k);
    }
    void edge(int x, int y, int w, int h, uint16_t k) {
        rect(x, y, w, 1, k);
        rect(x, y + h - 1, w, 1, k);
        rect(x, y + 1, 1, h - 2, k);
        rect(x + w - 1, y + 1, 1, h - 2, k);
    }
    /* A run at a time along the longer way, `wide` by `high` thick. */
    void stroke(int a, int b, int c, int d, int wide, int high, uint16_t k) {
        const int dx = c < a ? a - c : c - a, dy = d < b ? b - d : d - b;
        const bool flat = dx >= dy;
        if (flat ? c < a : d < b) { int t = a; a = c; c = t; t = b; b = d; d = t; }
        const int most = flat ? dx : dy, least = flat ? dy : dx, step = (flat ? d < b : c < a) ? -1 : 1;
        int over = most / 2, from = 0;
        for (int i = 0; i <= most && left_ >= 0; ++i) {
            --left_;
            over -= least;
            if (over >= 0 && i < most) continue;
            if (flat) { rect(a + from, b, i - from + wide, high, k); if (over < 0) b += step; }
            else { rect(a, b + from, wide, i - from + high, k); if (over < 0) a += step; }
            from = i + 1;
            over += most;
        }
    }
    /* hole < 0: filled. */
    void disc(int x, int y, int r, int hole, uint16_t k) {
        int half = r, in = hole;
        for (int row = 0; row <= r && left_ >= 0; ++row) {
            --left_;
            while (half * half + row * row > r * r + r) --half;
            while (in >= 0 && in * in + row * row > hole * hole + hole) --in;
            for (int side = row ? 2 : 1; side--;) {
                const int at = side ? y - row : y + row;
                if (at < top || at >= bottom) continue;
                if (in < 0) { rect(x - half, at, 2 * half + 1, 1, k); continue; }
                const int thick = half > in ? half - in : 1;
                rect(x - half, at, thick, 1, k);
                rect(x + half - thick + 1, at, thick, 1, k);
            }
        }
    }
    static int at(int from, int to, int part, int all) { return from + static_cast<int>(static_cast<int64_t>(to - from) * part / all); }
    void triangle(int a, int b, int c, int d, int e, int f, uint16_t k) {
        if (d < b) { int t = a; a = c; c = t; t = b; b = d; d = t; }
        if (f < b) { int t = a; a = e; e = t; t = b; b = f; f = t; }
        if (f < d) { int t = c; c = e; e = t; t = d; d = f; f = t; }
        for (int y = b < top ? top : b; y <= f && y < bottom && left_ >= 0; ++y) {
            int l = f == b ? a : at(a, e, y - b, f - b);
            int r = y < d ? at(a, c, y - b, d - b) : f == d ? c : at(c, e, y - d, f - d);
            if (l > r) { const int t = l; l = r; r = t; }
            rect(l, y, r - l + 1, 1, k);
        }
    }
};

/* Draws a list: next(shape) gives them one after another, false at the end.
 * `areaW` by `areaH` is the game's area, which nothing leaves. seen(shape,
 * third) is told of each that was drawn; third is null but for a triangle. */
template <class Out, class Next, class Seen>
void drawShapes(int areaW, int areaH, Out& out, Next next, Seen seen) {
    Pen<Out> pen{out, 0, 0, areaW, areaH, static_cast<int64_t>(areaW) * areaH * 4};
    Shape s;
    while (!pen.over() && next(s)) {
        const Shape* third = nullptr;
        Shape t;
        switch (s.kind) {
            case SHAPE_RECT: pen.rect(s.x, s.y, s.w, s.h, s.colour); break;
            case SHAPE_CLIP:
                pen.left = s.x < 0 ? 0 : s.x;
                pen.top = s.y < 0 ? 0 : s.y;
                pen.right = s.x + s.w > areaW ? areaW : s.x + s.w;
                pen.bottom = s.y + s.h > areaH ? areaH : s.y + s.h;
                continue;
            case SHAPE_LINE: pen.stroke(s.x, s.y, s.w, s.h, 1, 1, s.colour); break;
            case SHAPE_WIDE: pen.stroke(s.x, s.y, s.w, s.h, 2, 1, s.colour); break;
            case SHAPE_WIDE_DOWN: pen.stroke(s.x, s.y, s.w, s.h, 2, 2, s.colour); break;
            case SHAPE_DISC: pen.disc(s.x, s.y, s.w, -1, s.colour); break;
            case SHAPE_RING: pen.disc(s.x, s.y, s.w, s.h, s.colour); break;
            case SHAPE_FRAME: if (s.w > 0 && s.h > 0) pen.edge(s.x, s.y, s.w, s.h, s.colour); break;
            case SHAPE_TRIANGLE:
                if (!next(t)) return;
                pen.triangle(s.x, s.y, s.w, s.h, t.x, t.y, s.colour);
                third = &t;
                break;
            default: continue;
        }
        seen(s, third);
    }
}

}  // namespace Vm
