// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ClockArt.h"

#include <math.h>

namespace ClockArt {
namespace {

bool meets(const Rect& a, const Rect& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

/* A point `len` from (cx, cy) at `deg10` tenths of a degree clockwise from
 * twelve o'clock. */
void polar(int16_t cx, int16_t cy, int16_t deg10, float len, int16_t& x, int16_t& y) {
    const float a = static_cast<float>(deg10) * 3.14159265f / 1800.0f;
    x = static_cast<int16_t>(lroundf(cx + sinf(a) * len));
    y = static_cast<int16_t>(lroundf(cy - cosf(a) * len));
}

void hourParts(uint8_t hour24, uint8_t& hour12, bool& pm) {
    pm = hour24 >= 12;
    hour12 = static_cast<uint8_t>(hour24 % 12);
    if (hour12 == 0) hour12 = 12;
}

}   // namespace

/* ---- the figures ------------------------------------------------------
 *
 * A GEOMETRIC FACE, WRITTEN WITH A BROAD NIB.
 *
 * Each figure is a centre line -- straight strokes and elliptical arcs on a
 * 60 x 100 grid, the proportions of a lining figure in a geometric sans --
 * and the line is drawn by stamping round dots along it, so every terminal is
 * round and every joint is clean at any size. What makes it read as
 * lettering rather than as a plotter is the stroke's contrast: the dot's
 * width follows the direction of travel, as a broad nib's does, so the
 * uprights are full weight and the horizontals about two thirds of it. The
 * 0 is an ellipse that is fat at its sides and fine at top and bottom, the 2
 * swells round its shoulder and thins along its base. Computerish in its
 * geometry, calligraphic in its weight.
 *
 * Commands: 'M' move to (a, b); 'L' line to (a, b); 'A' arc of the ellipse
 * centred (a, b) with radii (c, d), from e to f degrees (0 is three o'clock,
 * 90 is six, so y runs down as it does on the panel). */
struct Stroke {
    char op;
    int16_t a, b, c, d, e, f;
};

constexpr Stroke FIG_0[] = {{'A', 30, 50, 30, 50, 0, 360}};
constexpr Stroke FIG_1[] = {{'M', 14, 22, 0, 0, 0, 0}, {'L', 36, 0, 0, 0, 0, 0},
                            {'L', 36, 100, 0, 0, 0, 0}};
constexpr Stroke FIG_2[] = {{'A', 30, 29, 29, 29, 185, 400},
                            {'L', 0, 100, 0, 0, 0, 0}, {'L', 60, 100, 0, 0, 0, 0}};
constexpr Stroke FIG_3[] = {{'A', 30, 25, 27, 25, 205, 450}, {'A', 30, 75, 30, 25, 270, 515}};
constexpr Stroke FIG_4[] = {{'M', 46, 100, 0, 0, 0, 0}, {'L', 46, 0, 0, 0, 0, 0},
                            {'L', 0, 70, 0, 0, 0, 0}, {'L', 60, 70, 0, 0, 0, 0}};
constexpr Stroke FIG_5[] = {{'M', 56, 0, 0, 0, 0, 0}, {'L', 9, 0, 0, 0, 0, 0},
                            {'L', 4, 45, 0, 0, 0, 0}, {'A', 30, 69, 30, 31, 222, 500}};
constexpr Stroke FIG_6[] = {{'A', 30, 70, 30, 30, 0, 360}, {'A', 62, 70, 62, 70, 180, 253}};
constexpr Stroke FIG_7[] = {{'M', 0, 0, 0, 0, 0, 0}, {'L', 60, 0, 0, 0, 0, 0},
                            {'L', 20, 100, 0, 0, 0, 0}};
constexpr Stroke FIG_8[] = {{'A', 30, 24, 25, 24, 0, 360}, {'A', 30, 74, 30, 26, 0, 360}};

struct Figure {
    const Stroke* strokes;
    uint8_t count;
    bool turned;   // drawn as another figure turned half round: 9 is 6
};
constexpr Figure FIGURES[10] = {
    {FIG_0, 1, false}, {FIG_1, 3, false}, {FIG_2, 3, false}, {FIG_3, 2, false},
    {FIG_4, 4, false}, {FIG_5, 4, false}, {FIG_6, 2, false}, {FIG_7, 3, false},
    {FIG_8, 2, false}, {FIG_6, 2, true},
};

/* Lays the pen down along a figure's centre line. */
class Pen {
public:
    Pen(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, bool turned, uint16_t ink)
        : tft_(tft), ink_(ink), turned_(turned) {
        weight_ = max<float>(2.0f, min<float>(w * 0.24f, h * 0.13f));
        x0_ = x + weight_ / 2.0f;
        y0_ = y + weight_ / 2.0f;
        sx_ = (w - weight_) / 60.0f;
        sy_ = (h - weight_) / 100.0f;
        step_ = max<float>(1.5f, weight_ * 0.6f);
    }

    void moveTo(float gx, float gy) { place(gx, gy, px_, py_); }

    void lineTo(float gx, float gy) {
        float nx, ny;
        place(gx, gy, nx, ny);
        segment(px_, py_, nx, ny);
        px_ = nx;
        py_ = ny;
    }

    void arc(float cx, float cy, float rx, float ry, float from, float to) {
        const float span = to - from;
        const float reach = max<float>(rx * sx_, ry * sy_);
        const int n = max<int>(10, static_cast<int>(fabsf(span) / 360.0f * 6.2832f * reach / step_));
        for (int i = 0; i <= n; ++i) {
            const float t = (from + span * i / n) * 3.14159265f / 180.0f;
            const float gx = cx + rx * cosf(t);
            const float gy = cy + ry * sinf(t);
            if (i == 0) moveTo(gx, gy); else lineTo(gx, gy);
        }
    }

private:
    void place(float gx, float gy, float& ox, float& oy) const {
        if (turned_) {
            gx = 60.0f - gx;
            gy = 100.0f - gy;
        }
        ox = x0_ + gx * sx_;
        oy = y0_ + gy * sy_;
    }

    /* The nib: full weight travelling up or down, about two thirds of it
     * travelling across. Each step of the line is a solid quadrilateral --
     * two triangles -- with a round joint at its end, so the edge is one
     * clean line rather than the scalloped rim a row of dots leaves. */
    void segment(float ax, float ay, float bx, float by) {
        const float dx = bx - ax, dy = by - ay;
        const float len = sqrtf(dx * dx + dy * dy);
        const float upright = len > 0.0f ? fabsf(dy) / len : 1.0f;
        const float r = weight_ * (0.66f + 0.34f * upright) / 2.0f;
        if (len > 0.0f) {
            const float nx = -dy / len * r, ny = dx / len * r;
            const int16_t x1 = static_cast<int16_t>(lroundf(ax + nx)), y1 = static_cast<int16_t>(lroundf(ay + ny));
            const int16_t x2 = static_cast<int16_t>(lroundf(ax - nx)), y2 = static_cast<int16_t>(lroundf(ay - ny));
            const int16_t x3 = static_cast<int16_t>(lroundf(bx + nx)), y3 = static_cast<int16_t>(lroundf(by + ny));
            const int16_t x4 = static_cast<int16_t>(lroundf(bx - nx)), y4 = static_cast<int16_t>(lroundf(by - ny));
            tft_.fillTriangle(x1, y1, x2, y2, x3, y3, ink_);
            tft_.fillTriangle(x2, y2, x4, y4, x3, y3, ink_);
        }
        tft_.fillCircle(static_cast<int16_t>(lroundf(bx)), static_cast<int16_t>(lroundf(by)),
                        static_cast<int16_t>(max<float>(1.0f, r - 0.2f)), ink_);
    }

    Ui::Renderer& tft_;
    uint16_t ink_;
    bool turned_;
    float weight_, x0_, y0_, sx_, sy_, step_;
    float px_ = 0.0f, py_ = 0.0f;
};

void drawDigit(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, int8_t digit,
               uint16_t ink) {
    if (digit < 0 || digit > 9 || w < 4 || h < 7) return;
    const Figure& f = FIGURES[digit];
    Pen pen(tft, x, y, w, h, f.turned, ink);
    for (uint8_t i = 0; i < f.count; ++i) {
        const Stroke& st = f.strokes[i];
        switch (st.op) {
            case 'M': pen.moveTo(st.a, st.b); break;
            case 'L': pen.lineTo(st.a, st.b); break;
            default: pen.arc(st.a, st.b, st.c, st.d, st.e, st.f); break;
        }
        if (st.op == 'M') pen.lineTo(st.a, st.b);   // a dot where a stroke begins
    }
}

/* ---- the flip clock --------------------------------------------------- */

/* THE PROPORTIONS OF A FLIP CLOCK, from the card's height:
 *
 *   a figure is 0.60 of the card tall and 0.58 of its own height wide;
 *   the card is 1.12 times as wide as it is tall, which seats two figures
 *   with a little more air either side than between them;
 *   the colon between cards is 0.22 of the card's height.
 *
 * The cards are centred on `cx`; AM or PM, small, hangs off the right of the
 * seconds card, outside the centring, so the three cards sit square. */
void FlipClock::layout(int16_t cx, int16_t y, int16_t width, int16_t maxH) {
    const float perH = 3.0f * 1.12f + 2.0f * 0.22f;
    const int16_t suffix = 16;   // room for "PM" at font 1
    int16_t cardH = static_cast<int16_t>((width - suffix) / perH);
    if (cardH > maxH) cardH = maxH;
    const int16_t cardW = static_cast<int16_t>(cardH * 112 / 100);
    const int16_t colonW = max<int16_t>(6, static_cast<int16_t>(cardH * 22 / 100));
    const int16_t total = static_cast<int16_t>(3 * cardW + 2 * colonW);
    const int16_t x0 = static_cast<int16_t>(cx - total / 2);
    for (uint8_t i = 0; i < 3; ++i) {
        cards_[i] = Rect{static_cast<int16_t>(x0 + i * (cardW + colonW)), y, cardW, cardH};
    }
    bounds_ = Rect{x0, y, static_cast<int16_t>(total + suffix), cardH};
    invalidate();
}

void FlipClock::invalidate() {
    for (uint8_t i = 0; i < 3; ++i) {
        shown_[i] = -1;
        target_[i] = -1;
        settleAt_[i] = 0;
    }
    colonsDrawn_ = false;
}

void FlipClock::repairUnder(const Rect& r) {
    for (uint8_t i = 0; i < 3; ++i) {
        if (meets(cards_[i], r)) {
            shown_[i] = -1;
            target_[i] = -1;
            settleAt_[i] = 0;
        }
    }
    if (meets(bounds_, r)) colonsDrawn_ = false;
}

void FlipClock::paintCard(Ui::Renderer& tft, uint8_t card, int16_t value, bool topOnly,
                          const Colours& c) {
    const Rect& r = cards_[card];
    const int16_t hinge = static_cast<int16_t>(r.y + r.h / 2);
    if (topOnly) tft.setViewport(r.x, r.y, r.w, static_cast<int16_t>(hinge - r.y), false);
    const int16_t radius = max<int16_t>(2, static_cast<int16_t>(r.h / 8));
    /* Two leaves: the upper lit from above, the lower a step darker, and a
     * hairline of light along the top edge. */
    tft.fillRoundRect(r.x, r.y, r.w, r.h, radius, c.card);
    const uint16_t lower = Ui::shade(c.card, 84);
    tft.fillRoundRect(r.x, hinge, r.w, static_cast<int16_t>(r.y + r.h - hinge), radius, lower);
    tft.fillRect(r.x, hinge, r.w, radius, lower);
    if (r.w > 2 * radius) {
        tft.drawFastHLine(static_cast<int16_t>(r.x + radius), static_cast<int16_t>(r.y + 1),
                          static_cast<int16_t>(r.w - 2 * radius), Ui::shade(c.card, 135));
    }

    const uint8_t digits = static_cast<uint8_t>(value % 100);
    const int8_t tens = static_cast<int8_t>(digits / 10);
    const int8_t ones = static_cast<int8_t>(digits % 10);
    const int16_t dh = static_cast<int16_t>(r.h * 60 / 100);
    const int16_t dw = static_cast<int16_t>(dh * 58 / 100);
    const int16_t space = max<int16_t>(2, static_cast<int16_t>(dh * 14 / 100));
    const int16_t top = static_cast<int16_t>(r.y + (r.h - dh) / 2);
    if (card == 0 && tens == 0) {
        /* One figure, centred: "9", not " 9" hanging to the right. */
        drawDigit(tft, static_cast<int16_t>(r.x + (r.w - dw) / 2), top, dw, dh, ones, c.ink);
    } else {
        const int16_t left = static_cast<int16_t>(r.x + (r.w - 2 * dw - space) / 2);
        drawDigit(tft, left, top, dw, dh, tens, c.ink);
        drawDigit(tft, static_cast<int16_t>(left + dw + space), top, dw, dh, ones, c.ink);
    }

    /* The hinge: the ground showing through between the leaves, and a bite
     * out of each side where the pivot is. */
    tft.drawFastHLine(r.x, hinge, r.w, c.ground);
    const int16_t notch = max<int16_t>(1, static_cast<int16_t>(r.h / 20));
    tft.fillCircle(r.x, hinge, notch, c.ground);
    tft.fillCircle(static_cast<int16_t>(r.x + r.w - 1), hinge, notch, c.ground);
    if (topOnly) tft.resetViewport();

    if (card == 2 && !topOnly) {
        /* AM or PM beside the seconds, from the hour card's value. */
        const int16_t lx = static_cast<int16_t>(r.x + r.w + 4);
        tft.fillRect(lx, r.y, 14, 9, c.ground);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(c.dim);
        tft.drawString(target_[0] >= 100 ? "PM" : "AM", lx, static_cast<int16_t>(r.y + 1), 1);
    }
}

void FlipClock::paintColons(Ui::Renderer& tft, const Colours& c) {
    for (uint8_t i = 0; i < 2; ++i) {
        const Rect& a = cards_[i];
        const int16_t gapX = static_cast<int16_t>(a.x + a.w);
        const int16_t gapW = static_cast<int16_t>(cards_[i + 1].x - gapX);
        const int16_t dot = max<int16_t>(2, static_cast<int16_t>(a.h * 9 / 100));
        const int16_t dx = static_cast<int16_t>(gapX + (gapW - dot) / 2);
        tft.fillRect(gapX, a.y, gapW, a.h, c.ground);
        tft.fillRoundRect(dx, static_cast<int16_t>(a.y + a.h / 3 - dot / 2), dot, dot,
                          static_cast<int16_t>(dot / 2), c.dim);
        tft.fillRoundRect(dx, static_cast<int16_t>(a.y + a.h * 2 / 3 - dot / 2), dot, dot,
                          static_cast<int16_t>(dot / 2), c.dim);
    }
}

void FlipClock::tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
                     uint32_t nowMs, const Colours& c) {
    if (bounds_.w <= 0) return;
    uint8_t hour12 = 12;
    bool pm = false;
    hourParts(hour24, hour12, pm);
    const int16_t values[3] = {static_cast<int16_t>(hour12 + (pm ? 100 : 0)), minute, second};
    if (!colonsDrawn_) {
        paintColons(tft, c);
        colonsDrawn_ = true;
    }
    for (uint8_t i = 0; i < 3; ++i) {
        if (values[i] != target_[i]) {
            target_[i] = values[i];
            if (shown_[i] < 0) {
                paintCard(tft, i, values[i], false, c);
                shown_[i] = values[i];
                settleAt_[i] = 0;
            } else {
                paintCard(tft, i, values[i], true, c);   // the upper leaf turns first
                settleAt_[i] = nowMs + FLIP_MS;
                if (settleAt_[i] == 0) settleAt_[i] = 1;
            }
        }
        if (settleAt_[i] != 0 && static_cast<int32_t>(nowMs - settleAt_[i]) >= 0) {
            paintCard(tft, i, target_[i], false, c);
            shown_[i] = target_[i];
            settleAt_[i] = 0;
        }
    }
}

/* ---- the face with hands ----------------------------------------------- */

void AnalogClock::layout(int16_t cx, int16_t cy, int16_t radius) {
    cx_ = cx;
    cy_ = cy;
    r_ = radius;
    faceDrawn_ = false;
}

Rect AnalogClock::bounds() const {
    return Rect{static_cast<int16_t>(cx_ - r_), static_cast<int16_t>(cy_ - r_),
                static_cast<int16_t>(2 * r_ + 1), static_cast<int16_t>(2 * r_ + 1)};
}

void AnalogClock::hands(Ui::Renderer& tft, int16_t hourDeg10, int16_t minuteDeg10,
                        int16_t secondDeg10, uint16_t hourInk, uint16_t minuteInk,
                        uint16_t secondInk, uint16_t hub) {
    /* Short of the marks, which start at 0.84 of the radius: taking a hand
     * off never takes a mark with it. */
    const float hourLen = r_ * 0.48f;
    const float minuteLen = r_ * 0.72f;
    const float secondLen = r_ * 0.78f;
    auto blade = [&](int16_t deg10, float len, float halfW, uint16_t ink) {
        int16_t tx, ty, ax, ay, bx, by, tailX, tailY;
        polar(cx_, cy_, deg10, len, tx, ty);
        polar(cx_, cy_, static_cast<int16_t>(deg10 + 900), halfW, ax, ay);
        polar(cx_, cy_, static_cast<int16_t>(deg10 - 900), halfW, bx, by);
        polar(cx_, cy_, static_cast<int16_t>(deg10 + 1800), halfW * 2.0f, tailX, tailY);
        tft.fillTriangle(tx, ty, ax, ay, bx, by, ink);
        tft.fillTriangle(tailX, tailY, ax, ay, bx, by, ink);
    };
    blade(hourDeg10, hourLen, max<float>(2.0f, r_ / 16.0f), hourInk);
    blade(minuteDeg10, minuteLen, max<float>(1.5f, r_ / 24.0f), minuteInk);
    int16_t sx, sy, tx, ty;
    polar(cx_, cy_, secondDeg10, secondLen, sx, sy);
    polar(cx_, cy_, static_cast<int16_t>(secondDeg10 + 1800), r_ * 0.16f, tx, ty);
    tft.drawLine(tx, ty, sx, sy, secondInk);
    tft.fillCircle(cx_, cy_, max<int16_t>(3, static_cast<int16_t>(r_ / 14)), hub);
}

void AnalogClock::tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
                       const Colours& c) {
    if (r_ <= 8) return;
    const int16_t angles[3] = {
        static_cast<int16_t>((hour24 % 12) * 300 + minute * 5 + second / 12),
        static_cast<int16_t>(minute * 60 + second),
        static_cast<int16_t>(second * 60),
    };
    if (!faceDrawn_) {
        tft.fillCircle(cx_, cy_, r_, c.card);
        tft.drawCircle(cx_, cy_, r_, c.dim);
        for (uint8_t i = 0; i < 60; ++i) {
            const bool hourMark = i % 5 == 0;
            if (!hourMark && r_ < 50) continue;
            int16_t x0, y0, x1, y1;
            polar(cx_, cy_, static_cast<int16_t>(i * 60), r_ * (hourMark ? 0.84f : 0.92f), x0, y0);
            polar(cx_, cy_, static_cast<int16_t>(i * 60), r_ * 0.96f, x1, y1);
            tft.drawLine(x0, y0, x1, y1, hourMark ? c.ink : c.dim);
            if (hourMark && i % 15 == 0) {
                // The quarters, twice as heavy.
                tft.drawLine(static_cast<int16_t>(x0 + 1), y0, static_cast<int16_t>(x1 + 1), y1, c.ink);
                tft.drawLine(x0, static_cast<int16_t>(y0 + 1), x1, static_cast<int16_t>(y1 + 1), c.ink);
            }
        }
        faceDrawn_ = true;
        drawnSecond_ = -1;
    } else if (drawnSecond_ == second) {
        return;
    } else {
        hands(tft, drawnAngles_[0], drawnAngles_[1], drawnAngles_[2], c.card, c.card, c.card,
              c.card);
    }
    hands(tft, angles[0], angles[1], angles[2], c.ink, c.ink, c.dim, c.ink);
    for (uint8_t i = 0; i < 3; ++i) drawnAngles_[i] = angles[i];
    drawnSecond_ = second;
}

/* ---- the digital clock ------------------------------------------------- */

void DigitalClock::layout(int16_t cx, int16_t cy, int16_t width) {
    /* In units of a big figure's width: four figures, a colon of 0.4, a
     * half-size pair of seconds and eight gaps of 0.18 -- 6.84 in all. */
    const int16_t dw = static_cast<int16_t>(width * 100 / 684);
    const int16_t dh = static_cast<int16_t>(dw * 17 / 10);
    const int16_t sp = max<int16_t>(2, static_cast<int16_t>(dw * 18 / 100));
    const int16_t cw = max<int16_t>(4, static_cast<int16_t>(dw * 4 / 10));
    const int16_t sw = static_cast<int16_t>(dw / 2);
    const int16_t sh = static_cast<int16_t>(dh / 2);
    const int16_t total = static_cast<int16_t>(4 * dw + 2 * sw + cw + 8 * sp);
    int16_t x = static_cast<int16_t>(cx - total / 2);
    const int16_t top = static_cast<int16_t>(cy - dh / 2);
    for (uint8_t i = 0; i < 4; ++i) {
        boxes_[i] = Rect{x, top, dw, dh};
        x = static_cast<int16_t>(x + dw + sp);
        if (i == 1) {
            colon_ = Rect{x, top, cw, dh};
            x = static_cast<int16_t>(x + cw + sp);
        }
    }
    x = static_cast<int16_t>(x + sp);
    for (uint8_t i = 4; i < 6; ++i) {
        boxes_[i] = Rect{x, static_cast<int16_t>(top + dh - sh), sw, sh};
        x = static_cast<int16_t>(x + sw + sp);   // a figure's stroke reaches past its box
    }
    bounds_ = Rect{static_cast<int16_t>(cx - total / 2), top, total, dh};
    invalidate();
}

void DigitalClock::invalidate() {
    for (int8_t& d : shown_) d = -2;
    colonDrawn_ = false;
    pmDrawn_ = false;
}

void DigitalClock::tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
                        const Colours& c) {
    if (bounds_.w <= 0) return;
    uint8_t hour12 = 12;
    bool pm = false;
    hourParts(hour24, hour12, pm);
    const int8_t want[6] = {
        static_cast<int8_t>(hour12 >= 10 ? 1 : -1), static_cast<int8_t>(hour12 % 10),
        static_cast<int8_t>(minute / 10),           static_cast<int8_t>(minute % 10),
        static_cast<int8_t>(second / 10),           static_cast<int8_t>(second % 10),
    };
    for (uint8_t i = 0; i < 6; ++i) {
        if (want[i] == shown_[i]) continue;
        const Rect& b = boxes_[i];
        /* A stroke's round end reaches a little past its box: clear that too,
         * within the gap to the next figure. */
        const int16_t m = 3;
        tft.fillRect(static_cast<int16_t>(b.x - m), static_cast<int16_t>(b.y - m),
                     static_cast<int16_t>(b.w + 2 * m), static_cast<int16_t>(b.h + 2 * m), c.ground);
        drawDigit(tft, b.x, b.y, b.w, b.h, want[i], i < 4 ? c.ink : c.dim);
        shown_[i] = want[i];
    }
    if (!colonDrawn_) {
        const int16_t dot = max<int16_t>(3, static_cast<int16_t>(colon_.w * 6 / 10));
        const int16_t dx = static_cast<int16_t>(colon_.x + (colon_.w - dot) / 2);
        tft.fillRoundRect(dx, static_cast<int16_t>(colon_.y + colon_.h * 3 / 10 - dot / 2), dot, dot,
                          static_cast<int16_t>(dot / 2), c.ink);
        tft.fillRoundRect(dx, static_cast<int16_t>(colon_.y + colon_.h * 7 / 10 - dot / 2), dot, dot,
                          static_cast<int16_t>(dot / 2), c.ink);
        colonDrawn_ = true;
    }
    if (!pmDrawn_ || pm != pmShown_) {
        const Rect& s = boxes_[4];
        /* Over the seconds, in the half of their column the big digits
         * leave empty: font 2 where it fits, font 1 where it does not. */
        const uint8_t font = s.h >= 24 ? 2 : 1;
        const int16_t labelH = font == 2 ? 16 : 8;
        const int16_t labelY = static_cast<int16_t>(bounds_.y + 2);
        tft.fillRect(s.x, labelY, static_cast<int16_t>(boxes_[5].x + boxes_[5].w - s.x), labelH,
                     c.ground);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(c.dim);
        tft.drawString(pm ? "PM" : "AM", s.x, labelY, font);
        pmShown_ = pm;
        pmDrawn_ = true;
    }
}

}   // namespace ClockArt
