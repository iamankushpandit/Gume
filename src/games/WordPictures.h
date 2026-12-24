// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: the picture a found word is scratched free to show -- the
 * thing the word names, once in each of the word's boxes, 18 pixels across on
 * the smallest grid.
 *
 * A picture is a short list of bytes: shapes in a 100 x 100 box, y down, in
 * the order they are painted. Every shape gets the ink drawn round it unless
 * N says not, and M draws its mirror image across the middle as well, so a
 * pair of claws is one shape. What follows MORE is left out of a small box:
 * the sparkle over the gold, the snow round the snowman, what there is room
 * for on a television and only crowds the thing itself at 18 pixels.
 *
 * This file is the format and how a picture is worked out, a pixel at a time
 * and pure, so a host test and a picture sheet use the very code the game
 * does; the drawings are in WordPictureTable.h. */

#include <math.h>
#include <stdint.h>

namespace WordPictures {

/* INK is the theme's text colour and GROUND its surface, handed to placeIn();
 * the rest are the thing's own colours in every theme, as the launcher
 * icons' are. The ink round every shape is what lets a white cow stand on a
 * white theme and a black bat on a black one. */
enum Colour : uint8_t {
    INK, GROUND, WHITE, BLACK, GREY, DGREY, RED, DRED, PINK, ORANGE, YELLOW, GOLD,
    GREEN, DGREEN, LIME, BLUE, SKY, NAVY, PURPLE, BROWN, DBROWN, TAN, CREAM, SKIN, DSKIN,
    COLOUR_COUNT
};
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
/* `part` of the way from one to the other: 0 or less is none, 1 or more all. */
inline uint16_t mix(uint16_t a, uint16_t b, float part) {
    if (part <= 0) return a;
    if (part >= 1) return b;
    const int k = static_cast<int>(part * 32);
    const uint32_t x = (a | static_cast<uint32_t>(a) << 16) & 0x07E0F81F;
    const uint32_t y = (b | static_cast<uint32_t>(b) << 16) & 0x07E0F81F;
    const uint32_t z = (x + (((y - x) * k) >> 5)) & 0x07E0F81F;
    return static_cast<uint16_t>(z | z >> 16);
}
constexpr uint16_t COLOURS[COLOUR_COUNT] = {
    0, 0, rgb(250, 250, 250), rgb(24, 24, 28), rgb(160, 166, 176), rgb(96, 102, 114),
    rgb(226, 60, 54), rgb(160, 32, 36), rgb(248, 160, 176), rgb(244, 142, 44), rgb(252, 214, 60),
    rgb(222, 164, 40), rgb(76, 176, 80), rgb(36, 116, 58), rgb(164, 212, 72), rgb(52, 120, 216),
    rgb(140, 200, 244), rgb(34, 58, 122), rgb(146, 84, 186), rgb(150, 94, 52), rgb(98, 58, 32),
    rgb(214, 172, 116), rgb(250, 232, 196), rgb(240, 186, 150), rgb(196, 124, 96),
};

/* Flags on a shape's colour. */
constexpr uint8_t N = 0x40;     // no ink round it
constexpr uint8_t M = 0x80;     // and its mirror image, about x = 50

/* What each is followed by, after its colour:
 *   ELL  cx cy rx ry turn       an ellipse; the turn in 2-degree steps, clockwise
 *   CAP  x1 y1 x2 y2 r          a round-ended stroke
 *   TRI  three points           QUAD  four, in order round it
 *   BOX  x y w h corner
 *   ARC  cx cy r from to w      a round-ended stroke along a circle, from one
 *                               angle on clockwise to the other, 2-degree
 *                               steps from three o'clock
 * MORE: what is after it is for a box of BIG pixels or more. */
enum Op : uint8_t { END, MORE, ELL, CAP, TRI, QUAD, BOX, ARC };
constexpr uint8_t OPERANDS[] = {0, 0, 5, 5, 6, 8, 5, 6};
constexpr int16_t BIG = 40;

/* How wide the ink is, in the picture's hundredths, and the least it comes
 * to in a box's own pixels: on an 18-pixel box a hundredth is a fifth of
 * one. */
constexpr float INK_W = 1.8f;
constexpr float INK_LEAST = 0.55f;

struct Extent {
    float l, t, r, b;
};
inline float least(float a, float b) { return a < b ? a : b; }
inline float most(float a, float b) { return a > b ? a : b; }

/* One shape of a picture, read from its bytes: how far a point is from its
 * edge, in the picture's hundredths, less than nothing inside it. */
class Shape {
public:
    explicit Shape(const uint8_t* p) : op_(p[0]), a_(p + 2), flags_(p[1]) {
        if (op_ == ELL || op_ == ARC) {
            const uint8_t turn = a_[op_ == ELL ? 4 : 3];
            if (turn != 0) {
                c_ = cosf(turn * 0.0349066f);
                s_ = sinf(turn * 0.0349066f);
            }
        }
        if (op_ == ARC) {
            const float end = a_[4] * 0.0349066f;
            ce_ = cosf(end);
            se_ = sinf(end);
            sweep_ = static_cast<uint8_t>((a_[4] + 180 - a_[3]) % 180);
        }
    }

    /* The box it lies in, its mirror image not counted. */
    Extent box() const {
        const float x = a_[0], y = a_[1];
        switch (op_) {
        case ELL: {
            const float w = sqrtf(squared(a_[2] * c_) + squared(a_[3] * s_)), h = sqrtf(squared(a_[2] * s_) + squared(a_[3] * c_));
            return {x - w, y - h, x + w, y + h};
        }
        case ARC: {
            const float r = a_[2], w = a_[5];
            Extent e = {least(c_, ce_), least(s_, se_), most(c_, ce_), most(s_, se_)};
            for (uint8_t q = 0; q < 4; ++q) {         // where the circle is furthest out
                if ((q * 45 + 180 - a_[3]) % 180 > sweep_) continue;
                if (q == 0) e.r = 1;
                if (q == 1) e.b = 1;
                if (q == 2) e.l = -1;
                if (q == 3) e.t = -1;
            }
            return {x + e.l * r - w, y + e.t * r - w, x + e.r * r + w, y + e.b * r + w};
        }
        case BOX: return {x, y, x + a_[2], y + a_[3]};
        default: {
            const uint8_t n = corners();
            const float w = op_ == CAP ? a_[4] : 0;
            Extent e = {x, y, x, y};
            for (uint8_t i = 1; i < n; ++i) {
                e.l = least(e.l, a_[2 * i]);
                e.t = least(e.t, a_[2 * i + 1]);
                e.r = most(e.r, a_[2 * i]);
                e.b = most(e.b, a_[2 * i + 1]);
            }
            return {e.l - w, e.t - w, e.r + w, e.b + w};
        }
        }
    }

    float from(float x, float y) const {
        const float dx = x - a_[0], dy = y - a_[1];
        switch (op_) {
        case ELL: {
            if (a_[2] == a_[3]) return sqrtf(dx * dx + dy * dy) - a_[2];
            const float u = (dx * c_ + dy * s_) / a_[2], v = (dy * c_ - dx * s_) / a_[3];
            const float k = sqrtf(u * u + v * v), g = sqrtf(squared(u / a_[2]) + squared(v / a_[3]));
            return g < 0.0001f ? -least(a_[2], a_[3]) : k * (k - 1) / g;
        }
        case ARC: {
            /* Between its two ends going clockwise, the circle; else an end. */
            const bool past = dy * c_ - dx * s_ >= 0, before = dy * ce_ - dx * se_ <= 0;
            const float r = a_[2];
            if (sweep_ > 90 ? past || before : past && before) return fabsf(sqrtf(dx * dx + dy * dy) - r) - a_[5];
            return sqrtf(least(squared(dx - c_ * r) + squared(dy - s_ * r), squared(dx - ce_ * r) + squared(dy - se_ * r))) - a_[5];
        }
        case BOX: {
            const float r = a_[4], hw = a_[2] * 0.5f, hh = a_[3] * 0.5f;
            const float qx = fabsf(dx - hw) - hw + r, qy = fabsf(dy - hh) - hh + r;
            return sqrtf(squared(most(qx, 0)) + squared(most(qy, 0))) + least(most(qx, qy), 0) - r;
        }
        default: {
            /* A stroke, or a convex shape with its corners in order. */
            const uint8_t n = corners();
            float d = 1e9f;
            bool left = true, right = true;
            for (uint8_t i = 0; i < n; ++i) {
                const uint8_t* p = a_ + 2 * i;
                const uint8_t* q = a_ + 2 * ((i + 1) % n);
                const float ex = q[0] - p[0], ey = q[1] - p[1], px = x - p[0], py = y - p[1];
                const float len = ex * ex + ey * ey;
                const float t = len > 0 ? least(most((px * ex + py * ey) / len, 0), 1) : 0;
                d = least(d, squared(px - t * ex) + squared(py - t * ey));
                const float side = ex * py - ey * px;
                if (side < 0) right = false;
                if (side > 0) left = false;
            }
            d = sqrtf(d);
            if (op_ == CAP) return d - a_[4];
            return left || right ? -d : d;
        }
        }
    }

    bool mirrored() const { return (flags_ & M) != 0; }
    bool inked() const { return (flags_ & N) == 0; }
    uint8_t colour() const { return flags_ & 0x3F; }

private:
    static float squared(float v) { return v * v; }
    uint8_t corners() const { return op_ == CAP ? 2 : op_ == TRI ? 3 : 4; }

    uint8_t op_;
    const uint8_t* a_;
    uint8_t flags_;
    uint8_t sweep_ = 0;
    float c_ = 1, s_ = 0, ce_ = 1, se_ = 0;
};

/* The first of a picture's shapes from `p` on, or nullptr after the last. */
inline const uint8_t* shapeAt(const uint8_t* p, bool big) {
    if (*p == MORE && big) ++p;
    return *p == END || *p == MORE ? nullptr : p;
}
inline const uint8_t* nextShape(const uint8_t* p, bool big) { return shapeAt(p + 2 + OPERANDS[*p], big); }

/* What a picture really fills of its 100 x 100, so that it can be drawn as
 * big as its place lets it be. */
inline Extent extentOf(const uint8_t* p, bool big) {
    Extent all = {100, 100, 0, 0};
    for (p = shapeAt(p, big); p != nullptr; p = nextShape(p, big)) {
        const Shape shape(p);
        const Extent e = shape.box();
        const float w = shape.inked() ? INK_W : 0;
        const float l = shape.mirrored() ? least(e.l, 100 - e.r) : e.l;
        const float r = shape.mirrored() ? most(e.r, 100 - e.l) : e.r;
        all = {least(all.l, l - w), least(all.t, e.t - w), most(all.r, r + w), most(all.b, e.b + w)};
    }
    return all;
}

/* A picture in a box of pixels `w` by `h`, as big as it goes and in the
 * middle; ink and ground are the theme's text and surface. */
struct Place {
    float x, y;       // the picture's hundredths at the middle of the box's first pixel
    float step;       // and from one pixel to the next
    uint16_t ink, ground;
    bool big;
};
inline Place placeIn(const uint8_t* picture, int16_t w, int16_t h, uint16_t ink, uint16_t ground) {
    const bool big = w >= BIG && h >= BIG;
    const Extent e = extentOf(picture, big);
    const float step = most((e.r - e.l) / w, (e.b - e.t) / h);
    return {(e.l + e.r) / 2 - (w - 1) * step / 2, (e.t + e.b) / 2 - (h - 1) * step / 2, step,
            ink, ground, big};
}

/* The pixels from `from` to `to` of one row of the box, worked out and not
 * looked up: each takes as much of every shape's colour as the shape covers
 * of it, which is what lets a robin be told on 18 pixels. Nothing is kept
 * between rows, so a box can be uncovered a piece at a time. */
constexpr int16_t ROW_MAX = 64;
inline void row(const uint8_t* p, const Place& at, int16_t y, int16_t from, int16_t to, uint16_t* out) {
    const float ink = most(INK_W, INK_LEAST * at.step), py = at.y + y * at.step;
    for (int16_t i = from; i < to; ++i) out[i - from] = at.ground;
    for (p = shapeAt(p, at.big); p != nullptr; p = nextShape(p, at.big)) {
        const Shape shape(p);
        const float edge = (shape.inked() ? ink : 0) + at.step;
        const Extent e = shape.box();
        if (py < e.t - edge || py > e.b + edge) continue;
        const uint8_t c = shape.colour();
        const uint16_t colour = c == INK ? at.ink : c == GROUND ? at.ground : COLOURS[c];
        for (uint8_t side = 0; side < (shape.mirrored() ? 2 : 1); ++side) {
            for (int16_t i = from; i < to; ++i) {
                const float x = at.x + i * at.step, px = side == 0 ? x : 100 - x;
                if (px < e.l - edge || px > e.r + edge) continue;
                const float d = shape.from(px, py) / at.step;
                uint16_t& dot = out[i - from];
                if (shape.inked()) dot = mix(dot, at.ink, 0.5f + ink / at.step - d);
                dot = mix(dot, colour, 0.5f - d);
            }
        }
    }
}

}  // namespace WordPictures
