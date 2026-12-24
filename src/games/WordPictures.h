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
inline float squared(float v) { return v * v; }

/* What a picture costs to draw, for the host test that holds a frame to a
 * limit; nothing at all in the firmware. */
#ifdef WORD_PICTURES_COUNT
struct Work {
    uint32_t shapes = 0, dots = 0, roots = 0;
};
inline Work work;
#define WORD_PICTURES_NOTE(what) (++WordPictures::work.what)
#else
#define WORD_PICTURES_NOTE(what) ((void)0)
#endif
inline float root(float v) {
    WORD_PICTURES_NOTE(roots);
    return sqrtf(v);
}

/* One shape of a picture, read from its bytes: how far a point is from its
 * edge, in the picture's hundredths, less than nothing inside it. All that
 * is the same for every pixel is worked out once, by read() and reach(), so
 * a pixel costs a few products, and a root only beside the edge. */
class Shape {
public:
    static constexpr float FAR = 1000;

    /* From its bytes; `box` is where it lies, its mirror image not counted. */
    void read(const uint8_t* p) {
        WORD_PICTURES_NOTE(shapes);
        op_ = p[0];
        flags_ = p[1];
        a_ = p + 2;
        const float x = a_[0], y = a_[1];
        switch (op_) {
        case ELL: {
            turned(a_[4], k_[0], k_[1]);
            k_[2] = 1.0f / a_[2];
            k_[3] = 1.0f / a_[3];
            const float w = root(squared(a_[2] * k_[0]) + squared(a_[3] * k_[1]));
            const float h = root(squared(a_[2] * k_[1]) + squared(a_[3] * k_[0]));
            box = {x - w, y - h, x + w, y + h};
            break;
        }
        case ARC: {
            turned(a_[3], k_[0], k_[1]);
            turned(a_[4], k_[2], k_[3]);
            sweep_ = static_cast<uint8_t>((a_[4] + 180 - a_[3]) % 180);
            const float r = a_[2], w = a_[5];
            Extent e = {least(k_[0], k_[2]), least(k_[1], k_[3]), most(k_[0], k_[2]), most(k_[1], k_[3])};
            for (uint8_t q = 0; q < 4; ++q) {         // where the circle is furthest out
                if ((q * 45 + 180 - a_[3]) % 180 > sweep_) continue;
                if (q == 0) e.r = 1;
                if (q == 1) e.b = 1;
                if (q == 2) e.l = -1;
                if (q == 3) e.t = -1;
            }
            box = {x + e.l * r - w, y + e.t * r - w, x + e.r * r + w, y + e.b * r + w};
            break;
        }
        case BOX: box = {x, y, x + a_[2], y + a_[3]}; break;
        default: {
            const uint8_t n = corners();
            const float w = op_ == CAP ? a_[4] : 0;
            box = {x, y, x, y};
            for (uint8_t i = 0; i < n; ++i) {
                const uint8_t* p1 = a_ + 2 * i;
                const uint8_t* p2 = a_ + 2 * ((i + 1) % n);
                box.l = least(box.l, p1[0]);
                box.t = least(box.t, p1[1]);
                box.r = most(box.r, p1[0]);
                box.b = most(box.b, p1[1]);
                const float len = squared(static_cast<float>(p2[0] - p1[0])) + squared(static_cast<float>(p2[1] - p1[1]));
                k_[i] = len > 0 ? 1.0f / len : 0;
            }
            box = {box.l - w, box.t - w, box.r + w, box.b + w};
        }
        }
    }

    /* How far from its edge a pixel still takes some of its colour. Beyond
     * that from() says FAR, or -FAR inside, without a root. */
    void reach(float far) {
        box = {box.l - far, box.t - far, box.r + far, box.b + far};
        float at = 0;                         // the edge, from where from() measures
        if (op_ == ELL) {
            if (a_[2] != a_[3]) far *= most(k_[2], k_[3]);
            at = a_[2] == a_[3] ? a_[2] : 1;
        } else if (op_ == CAP) {
            at = a_[4];
        } else if (op_ == ARC) {
            far += a_[5];
            at = a_[2];
        }
        out_ = squared(at + far);
        in_ = at > far ? squared(at - far) : -1;
        end_ = squared(far);
    }

    float from(float x, float y) const {
        WORD_PICTURES_NOTE(dots);
        const float dx = x - a_[0], dy = y - a_[1];
        switch (op_) {
        case ELL: {
            if (a_[2] == a_[3]) {
                const float d = dx * dx + dy * dy;
                return d > out_ ? FAR : d < in_ ? -FAR : root(d) - a_[2];
            }
            const float u = (dx * k_[0] + dy * k_[1]) * k_[2], v = (dy * k_[0] - dx * k_[1]) * k_[3];
            const float d = u * u + v * v;
            if (d > out_) return FAR;
            if (d < in_) return -FAR;
            const float g = root(squared(u * k_[2]) + squared(v * k_[3]));
            return g < 0.0001f ? -least(a_[2], a_[3]) : (d - root(d)) / g;
        }
        case ARC: {
            /* Between its two ends going clockwise, the circle; else an end. */
            const bool past = dy * k_[0] - dx * k_[1] >= 0, before = dy * k_[2] - dx * k_[3] <= 0;
            const float r = a_[2];
            if (sweep_ > 90 ? past || before : past && before) {
                const float d = dx * dx + dy * dy;
                return d > out_ || d < in_ ? FAR : fabsf(root(d) - r) - a_[5];
            }
            const float d = least(squared(dx - k_[0] * r) + squared(dy - k_[1] * r),
                                  squared(dx - k_[2] * r) + squared(dy - k_[3] * r));
            return d > end_ ? FAR : root(d) - a_[5];
        }
        case BOX: {
            const float r = a_[4], hw = a_[2] * 0.5f, hh = a_[3] * 0.5f;
            const float qx = fabsf(dx - hw) - hw + r, qy = fabsf(dy - hh) - hh + r;
            return (qx > 0 && qy > 0 ? root(qx * qx + qy * qy) : most(qx, qy)) - r;
        }
        default: {
            /* A stroke, or a convex shape with its corners in order. */
            const uint8_t n = corners();
            float d = 1e9f;
            bool left = true, right = true;
            for (uint8_t i = 0; i < (op_ == CAP ? 1 : n); ++i) {
                const uint8_t* p = a_ + 2 * i;
                const uint8_t* q = a_ + 2 * ((i + 1) % n);
                const float ex = static_cast<float>(q[0] - p[0]), ey = static_cast<float>(q[1] - p[1]);
                const float px = x - p[0], py = y - p[1];
                const float t = least(most((px * ex + py * ey) * k_[i], 0), 1);
                d = least(d, squared(px - t * ex) + squared(py - t * ey));
                const float side = ex * py - ey * px;
                if (side < 0) right = false;
                if (side > 0) left = false;
            }
            if (op_ == CAP) return d > out_ ? FAR : d < in_ ? -FAR : root(d) - a_[4];
            const float off = d > out_ ? FAR : root(d);
            return left || right ? -off : off;
        }
        }
    }

    bool mirrored() const { return (flags_ & M) != 0; }
    bool inked() const { return (flags_ & N) == 0; }
    uint8_t colour() const { return flags_ & 0x3F; }

    Extent box;

private:
    static void turned(uint8_t turn, float& c, float& s) {
        c = turn == 0 ? 1 : cosf(turn * 0.0349066f);
        s = turn == 0 ? 0 : sinf(turn * 0.0349066f);
    }
    uint8_t corners() const { return op_ == CAP ? 2 : op_ == TRI ? 3 : 4; }

    const uint8_t* a_;
    float k_[4];                  // a turn's cosine and sine and one over each radius; both
                                  // ends' of an arc; one over each side squared
    float in_, out_, end_;        // squared: where from() needs no root
    uint8_t op_, flags_, sweep_;
};

/* The first of a picture's shapes from `p` on, or nullptr after the last. */
inline const uint8_t* shapeAt(const uint8_t* p, bool big) {
    if (*p == MORE && big) ++p;
    return *p == END || *p == MORE ? nullptr : p;
}
inline const uint8_t* nextShape(const uint8_t* p, bool big) { return shapeAt(p + 2 + OPERANDS[*p], big); }

/* A picture ready to be drawn in a box of pixels `w` by `h`, as big as it goes
 * and in the middle; ink and ground are the theme's text and surface. Made
 * once for a word and kept by the game while its boxes are scratched, so a
 * stroke reads no shape again. */
constexpr uint8_t MAX_SHAPES = 36;            // the host test holds every picture to it
constexpr int16_t ROW_MAX = 64;
class Drawing {
public:
    /* True, and nothing done, when it is that already. */
    bool is(const uint8_t* picture, int16_t w, int16_t h, uint16_t ink, uint16_t ground) const {
        return of_ == picture && w_ == w && h_ == h && ink_ == ink && ground_ == ground;
    }

    void make(const uint8_t* picture, int16_t w, int16_t h, uint16_t ink, uint16_t ground) {
        of_ = picture;
        w_ = w;
        h_ = h;
        ink_ = ink;
        ground_ = ground;
        count_ = 0;
        const bool big = w >= BIG && h >= BIG;
        extent = {100, 100, 0, 0};
        for (const uint8_t* p = shapeAt(picture, big); p != nullptr && count_ < MAX_SHAPES; p = nextShape(p, big)) {
            Shape& shape = shapes_[count_++];
            shape.read(p);
            const Extent& e = shape.box;
            const float wide = shape.inked() ? INK_W : 0;
            const float l = shape.mirrored() ? least(e.l, 100 - e.r) : e.l;
            const float r = shape.mirrored() ? most(e.r, 100 - e.l) : e.r;
            extent = {least(extent.l, l - wide), least(extent.t, e.t - wide), most(extent.r, r + wide),
                      most(extent.b, e.b + wide)};
        }
        step_ = most((extent.r - extent.l) / w, (extent.b - extent.t) / h);
        per_ = 1.0f / step_;
        x_ = (extent.l + extent.r) / 2 - (w - 1) * step_ / 2;
        y_ = (extent.t + extent.b) / 2 - (h - 1) * step_ / 2;
        line_ = most(INK_W, INK_LEAST * step_);
        for (uint8_t i = 0; i < count_; ++i) shapes_[i].reach((shapes_[i].inked() ? line_ : 0) + step_);
    }

    /* The pixels from `from` to `to` of one row of the box, worked out and not
     * looked up: each takes as much of every shape's colour as the shape
     * covers of it, which is what lets a robin be told on 18 pixels. A shape
     * is asked only about the pixels its box reaches. */
    void row(int16_t y, int16_t from, int16_t to, uint16_t* out) const {
        const float py = y_ + y * step_;
        for (int16_t i = from; i < to; ++i) out[i - from] = ground_;
        for (uint8_t n = 0; n < count_; ++n) {
            const Shape& shape = shapes_[n];
            const Extent& e = shape.box;
            if (py < e.t || py > e.b) continue;
            const uint8_t c = shape.colour();
            const uint16_t colour = c == INK ? ink_ : c == GROUND ? ground_ : COLOURS[c];
            for (uint8_t side = 0; side < (shape.mirrored() ? 2 : 1); ++side) {
                const float l = ((side == 0 ? e.l : 100 - e.r) - x_) * per_;
                const float r = ((side == 0 ? e.r : 100 - e.l) - x_) * per_;
                int16_t first = l > from ? static_cast<int16_t>(l) : from;
                if (first < l) ++first;
                const int16_t last = r < to - 1 ? static_cast<int16_t>(r < 0 ? -1 : r) : static_cast<int16_t>(to - 1);
                for (int16_t i = first; i <= last; ++i) {
                    const float x = x_ + i * step_;
                    const float d = shape.from(side == 0 ? x : 100 - x, py) * per_;
                    uint16_t& dot = out[i - from];
                    if (shape.inked()) dot = mix(dot, ink_, 0.5f + line_ * per_ - d);
                    dot = mix(dot, colour, 0.5f - d);
                }
            }
        }
    }

    uint8_t count() const { return count_; }
    Extent extent;                // what the picture really fills of its 100 x 100

private:
    const uint8_t* of_ = nullptr;
    float x_, y_;                 // the picture's hundredths at the middle of the first pixel
    float step_, per_;            // from one pixel to the next, and one over it
    float line_;                  // the ink
    int16_t w_ = 0, h_ = 0;
    uint16_t ink_ = 0, ground_ = 0;
    uint8_t count_ = 0;
    Shape shapes_[MAX_SHAPES];
};

}  // namespace WordPictures
