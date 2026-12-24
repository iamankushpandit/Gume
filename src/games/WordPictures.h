// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: the picture a found word ends on -- the thing the word names,
 * built in front of the player part by part. A crab's body, then its legs,
 * its claws, its eyes; and at the end, where it is cheap, a blink.
 *
 * A picture is a short list of bytes: shapes in a 100 x 100 box, y down, in
 * the order they are painted, with NEXT between the parts. Every shape gets
 * the ink drawn round it unless N says not, and M draws its mirror image
 * across the middle as well, so a pair of claws is one shape. Nothing is ever
 * erased: a part is painted over what is there. This file is the format and
 * how it is drawn, pure and templated on the canvas so a host test and the
 * picture sheet use the very code the game does; the drawings are in
 * WordPictureTable.h. */

#include <math.h>
#include <stdint.h>

namespace WordPictures {

/* INK is the theme's text colour and GROUND its surface, handed to draw();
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
 * NEXT ends a part. BLINK starts what is shown over the finished picture for
 * a moment, and taken off by painting the last part again -- so it has to lie
 * inside what the last part covers. */
enum Op : uint8_t { END, NEXT, BLINK, ELL, CAP, TRI, QUAD, BOX, ARC };
constexpr uint8_t OPERANDS[] = {0, 0, 0, 5, 5, 6, 8, 5, 6};

/* How wide the ink is, in the picture's hundredths. */
constexpr float INK_W = 1.8f;

inline uint8_t partsIn(const uint8_t* p) {
    uint8_t parts = 1;
    for (; *p != END && *p != BLINK; p += *p == NEXT ? 1 : 2 + OPERANDS[*p]) {
        if (*p == NEXT) ++parts;
    }
    return parts;
}
inline bool blinks(const uint8_t* p) {
    while (*p != END && *p != BLINK) p += *p == NEXT ? 1 : 2 + OPERANDS[*p];
    return *p == BLINK;
}

/* Where on the canvas the picture goes, and the theme's two colours. */
struct Place {
    float x, y, size;
    uint16_t ink, ground;
};

template <class Canvas>
class Painter {
public:
    Painter(Canvas& tft, const Place& at) : tft_(tft), at_(at), k_(at.size / 100.0f) {}

    /* One part, from 0; partsIn() is the blink. */
    void part(const uint8_t* p, uint8_t which) {
        const uint8_t parts = partsIn(p);
        uint8_t now = 0;
        while (*p != END) {
            if (*p == NEXT) { ++now; ++p; continue; }
            if (*p == BLINK) { now = parts; ++p; continue; }
            if (now == which) shape(p);
            p += 2 + OPERANDS[*p];
        }
    }

private:
    void shape(const uint8_t* p) {
        const uint8_t flags = p[1];
        const uint16_t colour = pick(flags & 0x3F);
        for (uint8_t side = 0; side < ((flags & M) != 0 ? 2 : 1); ++side) {
            flip_ = side == 1;
            if ((flags & N) == 0) fill(p[0], p + 2, INK_W * k_, at_.ink);
            fill(p[0], p + 2, 0, colour);
        }
    }
    uint16_t pick(uint8_t c) const { return c == INK ? at_.ink : c == GROUND ? at_.ground : COLOURS[c]; }
    float px(float x) const { return at_.x + (flip_ ? 100 - x : x) * k_; }
    float py(float y) const { return at_.y + y * k_; }
    static int32_t round(float v) { return static_cast<int32_t>(lroundf(v)); }

    void fill(uint8_t op, const uint8_t* a, float grow, uint16_t colour) {
        switch (op) {
        case ELL: ellipse(a, grow, colour); break;
        case CAP: stroke(px(a[0]), py(a[1]), px(a[2]), py(a[3]), a[4] * k_ + grow, colour); break;
        case TRI: polygon(a, 3, grow, colour); break;
        case QUAD: polygon(a, 4, grow, colour); break;
        case BOX: {
            const float x0 = flip_ ? px(a[0] + a[2]) : px(a[0]);
            const int32_t l = round(x0 - grow), t = round(py(a[1]) - grow);
            const int32_t r = round(x0 + a[2] * k_ + grow), b = round(py(a[1] + a[3]) + grow);
            tft_.fillRoundRect(l, t, r - l, b - t, round(a[4] * k_ + (a[4] ? grow : 0)), colour);
            break;
        }
        case ARC: arc(a, grow, colour); break;
        default: break;
        }
    }

    void ellipse(const uint8_t* a, float grow, uint16_t colour) {
        const float cx = px(a[0]), cy = py(a[1]), rx = a[2] * k_ + grow, ry = a[3] * k_ + grow;
        if (a[2] == a[3]) {
            tft_.fillCircle(round(cx), round(cy), round(rx), colour);
            return;
        }
        const float turn = a[4] * (flip_ ? -0.0349066f : 0.0349066f);
        const float ct = cosf(turn), st = sinf(turn);
        /* On a panel finer than the canvas the edge is a stroke along the
         * oval, just inside it, over a fan that stops at its middle: whole
         * canvas pixels alone made flat sides three panel pixels deep on a
         * television. A board declines the stroke and has the fan. */
        const float least = rx < ry ? rx : ry;
        const float w = least < 4 ? least / 2 : 2;
        const float probe[5] = {cx, cy, cx, cy, w};
        const bool fine = tft_.drawCapsulesArt(probe, 1, colour);
        const float ex = fine ? rx - w : rx, ey = fine ? ry - w : ry;
        constexpr int SIDES = 32;
        float lx = 0, ly = 0;
        for (int i = 0; i <= SIDES; ++i) {
            const float t = i * 6.2831853f / SIDES, u = cosf(t) * ex, v = sinf(t) * ey;
            const float x = cx + u * ct - v * st, y = cy + u * st + v * ct;
            if (i > 0) {
                tft_.fillTriangle(round(cx), round(cy), round(lx), round(ly), round(x), round(y), colour);
                if (fine) stroke(lx, ly, x, y, w, colour);
            }
            lx = x;
            ly = y;
        }
    }

    /* Convex, its corners in order round it. The ink is a stroke along every
     * edge, which rounds the corners as the rest of the ink is round. */
    void polygon(const uint8_t* a, uint8_t n, float grow, uint16_t colour) {
        if (grow > 0) {
            for (uint8_t i = 0; i < n; ++i) {
                const uint8_t* b = a + 2 * ((i + 1) % n);
                stroke(px(a[2 * i]), py(a[2 * i + 1]), px(b[0]), py(b[1]), grow, colour);
            }
            return;
        }
        for (uint8_t i = 1; i + 1 < n; ++i) {
            tft_.fillTriangle(round(px(a[0])), round(py(a[1])), round(px(a[2 * i])), round(py(a[2 * i + 1])),
                              round(px(a[2 * i + 2])), round(py(a[2 * i + 3])), colour);
        }
    }

    void arc(const uint8_t* a, float grow, uint16_t colour) {
        const float cx = px(a[0]), cy = py(a[1]), r = a[2] * k_;
        float from = a[3] * 0.0349066f, to = a[4] * 0.0349066f;
        if (to < from) to += 6.2831853f;
        const int steps = 1 + static_cast<int>((to - from) / 0.3f);
        float lx = 0, ly = 0;
        for (int i = 0; i <= steps; ++i) {
            const float t = from + (to - from) * i / steps;
            const float x = cx + cosf(t) * (flip_ ? -r : r), y = cy + sinf(t) * r;
            if (i > 0) stroke(lx, ly, x, y, a[5] * k_ + grow, colour);
            lx = x;
            ly = y;
        }
    }

    /* The platform's own round-ended stroke where it draws a finer one than
     * the canvas's pixels; two circles and the box between them otherwise. */
    void stroke(float x1, float y1, float x2, float y2, float r, uint16_t colour) {
        const float piece[5] = {x1, y1, x2, y2, r};
        if (tft_.drawCapsulesArt(piece, 1, colour)) return;
        const int32_t rr = round(r);
        tft_.fillCircle(round(x1), round(y1), rr, colour);
        tft_.fillCircle(round(x2), round(y2), rr, colour);
        const float dx = x2 - x1, dy = y2 - y1, len = sqrtf(dx * dx + dy * dy);
        if (len < 0.5f) return;
        const float nx = -dy / len * r, ny = dx / len * r;
        tft_.fillTriangle(round(x1 + nx), round(y1 + ny), round(x1 - nx), round(y1 - ny),
                          round(x2 + nx), round(y2 + ny), colour);
        tft_.fillTriangle(round(x2 + nx), round(y2 + ny), round(x2 - nx), round(y2 - ny),
                          round(x1 - nx), round(y1 - ny), colour);
    }

    Canvas& tft_;
    Place at_;
    float k_;
    bool flip_ = false;
};

}  // namespace WordPictures
