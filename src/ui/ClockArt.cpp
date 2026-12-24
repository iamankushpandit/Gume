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
// The three letters a clock needs, on the same grid and with the same pen.
constexpr Stroke FIG_A[] = {{'M', 0, 100, 0, 0, 0, 0}, {'L', 30, 0, 0, 0, 0, 0},
                            {'L', 60, 100, 0, 0, 0, 0}, {'M', 12, 64, 0, 0, 0, 0},
                            {'L', 48, 64, 0, 0, 0, 0}};
constexpr Stroke FIG_P[] = {{'M', 4, 100, 0, 0, 0, 0}, {'L', 4, 0, 0, 0, 0, 0},
                            {'L', 32, 0, 0, 0, 0, 0}, {'A', 32, 27, 27, 27, 270, 450},
                            {'L', 4, 54, 0, 0, 0, 0}};
constexpr Stroke FIG_M[] = {{'M', 0, 100, 0, 0, 0, 0}, {'L', 4, 0, 0, 0, 0, 0},
                            {'L', 30, 64, 0, 0, 0, 0}, {'L', 56, 0, 0, 0, 0, 0},
                            {'L', 60, 100, 0, 0, 0, 0}};

/* The currency signs Money writes amounts with, on the same grid and with
 * the same pen. Each is the sign's ordinary shape, drawn in lines: the
 * dollar an S with a stroke through it, the euro a C with two bars, the yen
 * a Y with two, the pound a hooked L with a bar, the rupee two bars over a
 * bowl that leaves on a diagonal. */
constexpr Stroke FIG_DOLLAR[] = {{'A', 30, 30, 24, 20, 330, 90}, {'A', 30, 70, 24, 20, 270, 510},
                                 {'M', 30, 0, 0, 0, 0, 0}, {'L', 30, 100, 0, 0, 0, 0}};
constexpr Stroke FIG_EURO[] = {{'A', 38, 50, 26, 48, 40, 320}, {'M', 0, 40, 0, 0, 0, 0},
                               {'L', 42, 40, 0, 0, 0, 0}, {'M', 0, 60, 0, 0, 0, 0},
                               {'L', 38, 60, 0, 0, 0, 0}};
constexpr Stroke FIG_YEN[] = {{'M', 0, 0, 0, 0, 0, 0}, {'L', 30, 50, 0, 0, 0, 0},
                              {'L', 60, 0, 0, 0, 0, 0}, {'M', 30, 50, 0, 0, 0, 0},
                              {'L', 30, 100, 0, 0, 0, 0}, {'M', 8, 58, 0, 0, 0, 0},
                              {'L', 52, 58, 0, 0, 0, 0}, {'M', 8, 78, 0, 0, 0, 0},
                              {'L', 52, 78, 0, 0, 0, 0}};
constexpr Stroke FIG_POUND[] = {{'A', 38, 26, 20, 24, 180, 385}, {'M', 18, 26, 0, 0, 0, 0},
                                {'L', 18, 74, 0, 0, 0, 0}, {'L', 4, 100, 0, 0, 0, 0},
                                {'L', 60, 100, 0, 0, 0, 0}, {'M', 2, 58, 0, 0, 0, 0},
                                {'L', 42, 58, 0, 0, 0, 0}};
constexpr Stroke FIG_RUPEE[] = {{'M', 0, 0, 0, 0, 0, 0}, {'L', 60, 0, 0, 0, 0, 0},
                                {'M', 0, 26, 0, 0, 0, 0}, {'L', 60, 26, 0, 0, 0, 0},
                                {'A', 8, 26, 30, 26, 270, 450}, {'L', 48, 100, 0, 0, 0, 0}};

struct Figure {
    const Stroke* strokes;
    uint8_t count;
    bool turned;   // drawn as another figure turned half round: 9 is 6
};
constexpr Figure FIGURES[18] = {
    {FIG_0, 1, false}, {FIG_1, 3, false}, {FIG_2, 3, false}, {FIG_3, 2, false},
    {FIG_4, 4, false}, {FIG_5, 4, false}, {FIG_6, 2, false}, {FIG_7, 3, false},
    {FIG_8, 2, false}, {FIG_6, 2, true},  {FIG_A, 5, false}, {FIG_P, 5, false},
    {FIG_M, 5, false}, {FIG_DOLLAR, 4, false}, {FIG_EURO, 5, false}, {FIG_YEN, 9, false},
    {FIG_POUND, 7, false}, {FIG_RUPEE, 6, false},
};

/* THE OUTLINE OF ONE FIGURE: its centre line as straight pieces, each with the
 * half-width the nib gives it -- full upright, two thirds across.
 *
 * It used to be drawn by stamping a hundred small filled shapes along the
 * line. Where a platform smooths shapes each of those was blended on its own
 * and the blends stacked, which left specks of half-tone all along the edges;
 * where it does not, every stamp's own staircase showed. Now the figure is
 * one shape: every pixel in its box asks how far it lies from the nearest
 * piece of the line, is lit where that is inside the stroke, and on the edge
 * takes a blend of the ink and whatever is behind it, once. Static storage,
 * not stack: a figure is up to MAX pieces of five floats. */
class Outline {
public:
    static constexpr uint16_t MAX = 180;

    void begin(int16_t x, int16_t y, int16_t w, int16_t h, bool turned, float lineWeight = 0.0f) {
        n_ = 0;
        turned_ = turned;
        even_ = lineWeight > 0.0f;
        weight_ = even_ ? lineWeight : max<float>(2.0f, min<float>(w * 0.24f, h * 0.13f));
        x0_ = x + weight_ / 2.0f;
        y0_ = y + weight_ / 2.0f;
        sx_ = (w - weight_) / 60.0f;
        sy_ = (h - weight_) / 100.0f;
        step_ = max<float>(1.5f, weight_ * 0.6f);
    }

    void moveTo(float gx, float gy) {
        place(gx, gy, px_, py_);
        add(px_, py_, px_, py_);   // a dot where a stroke begins
    }

    void lineTo(float gx, float gy) {
        float nx, ny;
        place(gx, gy, nx, ny);
        add(px_, py_, nx, ny);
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
            if (i == 0) {
                place(gx, gy, px_, py_);
            } else {
                lineTo(gx, gy);
            }
        }
    }

    /* One straight piece in panel coordinates, of radius `r`: for strokes
     * that are not figures, such as a clock's hands. */
    void beginRaw() { n_ = 0; }
    void segment(float ax, float ay, float bx, float by, float r) {
        if (n_ < MAX) pieces_[n_++] = Piece{ax, ay, bx, by, r};
    }

    void fill(Ui::Renderer& tft, uint16_t ink, uint16_t bgTop, uint16_t bgBottom,
              int16_t splitY) const {
        if (n_ == 0) return;
        /* Finer than a logical pixel where the platform can: on a panel
         * drawn at twice the layout or more, this shape filled a logical
         * pixel at a time is a staircase of 2x2 blocks. */
        static_assert(sizeof(Piece) == 5 * sizeof(float), "pieces are handed over as floats");
        if (tft.drawCapsulesArt(reinterpret_cast<const float*>(pieces_), n_, ink)) return;
        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
        for (uint16_t i = 0; i < n_; ++i) {
            const Piece& p = pieces_[i];
            minX = min<float>(minX, min<float>(p.ax, p.bx) - p.r);
            maxX = max<float>(maxX, max<float>(p.ax, p.bx) + p.r);
            minY = min<float>(minY, min<float>(p.ay, p.by) - p.r);
            maxY = max<float>(maxY, max<float>(p.ay, p.by) + p.r);
        }
        const int16_t x0 = static_cast<int16_t>(floorf(minX)), x1 = static_cast<int16_t>(ceilf(maxX));
        const int16_t y0 = static_cast<int16_t>(floorf(minY)), y1 = static_cast<int16_t>(ceilf(maxY));
        for (int16_t y = y0; y <= y1; ++y) {
            const float cy = y + 0.5f;
            const uint16_t bg = y < splitY ? bgTop : bgBottom;
            int16_t runStart = -1;
            for (int16_t x = x0; x <= x1 + 1; ++x) {
                float cover = 0.0f;
                if (x <= x1) {
                    const float cx = x + 0.5f;
                    float best = 1e9f;
                    for (uint16_t i = 0; i < n_; ++i) {
                        const Piece& p = pieces_[i];
                        if (cy < min<float>(p.ay, p.by) - p.r - 1.0f ||
                            cy > max<float>(p.ay, p.by) + p.r + 1.0f) continue;
                        const float d = distance(p, cx, cy) - p.r;
                        if (d < best) best = d;
                    }
                    cover = 0.5f - best;
                    if (cover < 0.0f) cover = 0.0f;
                    if (cover > 1.0f) cover = 1.0f;
                }
                if (cover >= 0.97f) {
                    if (runStart < 0) runStart = x;
                    continue;
                }
                if (runStart >= 0) {
                    tft.drawFastHLine(runStart, y, static_cast<int16_t>(x - runStart), ink);
                    runStart = -1;
                }
                if (cover > 0.06f) {
                    tft.drawPixel(x, y, Ui::mix(bg, ink, static_cast<uint8_t>(cover * 100.0f)));
                }
            }
        }
    }

private:
    struct Piece {
        float ax, ay, bx, by, r;
    };

    static float distance(const Piece& p, float x, float y) {
        const float dx = p.bx - p.ax, dy = p.by - p.ay;
        const float len2 = dx * dx + dy * dy;
        float t = len2 > 0.0f ? ((x - p.ax) * dx + (y - p.ay) * dy) / len2 : 0.0f;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        const float ex = p.ax + dx * t - x, ey = p.ay + dy * t - y;
        return sqrtf(ex * ex + ey * ey);
    }

    void place(float gx, float gy, float& ox, float& oy) const {
        if (turned_) {
            gx = 60.0f - gx;
            gy = 100.0f - gy;
        }
        ox = x0_ + gx * sx_;
        oy = y0_ + gy * sy_;
    }

    void add(float ax, float ay, float bx, float by) {
        if (n_ >= MAX) return;
        const float dx = bx - ax, dy = by - ay;
        const float len = sqrtf(dx * dx + dy * dy);
        const float upright = len > 0.0f ? fabsf(dy) / len : 1.0f;
        pieces_[n_++] = Piece{ax, ay, bx, by,
                              even_ ? weight_ / 2.0f : weight_ * (0.66f + 0.34f * upright) / 2.0f};
    }

    Piece pieces_[MAX];
    uint16_t n_ = 0;
    bool turned_ = false;
    bool even_ = false;
    float weight_ = 2.0f, x0_ = 0.0f, y0_ = 0.0f, sx_ = 1.0f, sy_ = 1.0f, step_ = 1.5f;
    float px_ = 0.0f, py_ = 0.0f;
};

Outline s_outline;

int8_t glyphIndex(int8_t glyph) {
    if (glyph >= 0 && glyph <= 9) return glyph;
    if (glyph == 'A') return 10;
    if (glyph == 'P') return 11;
    if (glyph == 'M') return 12;
    if (glyph == 'D') return 13;
    if (glyph == 'E') return 14;
    if (glyph == 'Y') return 15;
    if (glyph == 'L') return 16;
    if (glyph == 'R') return 17;
    return -1;
}

void drawGlyph(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, int8_t glyph,
               uint16_t ink, uint16_t bgTop, uint16_t bgBottom, int16_t splitY, float lineWeight) {
    const int8_t index = glyphIndex(glyph);
    if (index < 0 || w < 4 || h < 7) return;
    const Figure& f = FIGURES[index];
    s_outline.begin(x, y, w, h, f.turned, lineWeight);
    for (uint8_t i = 0; i < f.count; ++i) {
        const Stroke& st = f.strokes[i];
        switch (st.op) {
            case 'M': s_outline.moveTo(st.a, st.b); break;
            case 'L': s_outline.lineTo(st.a, st.b); break;
            default: s_outline.arc(st.a, st.b, st.c, st.d, st.e, st.f); break;
        }
    }
    s_outline.fill(tft, ink, bgTop, bgBottom, splitY);
}

void strokeLine(Ui::Renderer& tft, float x0, float y0, float x1, float y1, float width,
                uint16_t ink, uint16_t bg) {
    s_outline.beginRaw();
    s_outline.segment(x0, y0, x1, y1, width / 2.0f);
    s_outline.fill(tft, ink, bg, bg, 32767);
}

/* ---- the flip clock --------------------------------------------------- */

/* THE PROPORTIONS OF A FLIP CLOCK, from a card's height:
 *
 *   ONE CARD PER DIGIT, as on a real flip clock: HH:MM:SS is six cards, the
 *   hours with a leading zero (08, not 8), so only a digit that changes
 *   turns -- the tens of the seconds stay put while the units flip;
 *   a figure is 0.60 of the card tall and 0.58 of its own height wide, and
 *   the card is 0.68 of its height wide, which leaves it air either side;
 *   the two cards of a pair stand 0.05 apart, and a colon between pairs is
 *   0.22 of the height.
 *
 * The whole group -- six cards, two colons and the small AM/PM card -- is
 * centred on `cx`, so it sits square under whatever is centred beneath it. */
void FlipClock::layout(int16_t cx, int16_t y, int16_t width, int16_t maxH) {
    /* The AM/PM card is 0.42 of a card tall and 0.70 of one tall wide,
     * top-aligned beside the seconds a third of a colon away. */
    const float perH = 6.0f * 0.68f + 3.0f * 0.05f + 2.0f * 0.22f + 0.08f + 0.70f;
    int16_t cardH = static_cast<int16_t>(width / perH);
    if (cardH > maxH) cardH = maxH;
    const int16_t cardW = static_cast<int16_t>(cardH * 68 / 100);
    const int16_t pairGap = max<int16_t>(1, static_cast<int16_t>(cardH * 5 / 100));
    const int16_t colonW = max<int16_t>(6, static_cast<int16_t>(cardH * 22 / 100));
    const int16_t pairW = static_cast<int16_t>(2 * cardW + pairGap);
    const int16_t total = static_cast<int16_t>(3 * pairW + 2 * colonW);
    const int16_t smallH = max<int16_t>(12, static_cast<int16_t>(cardH * 42 / 100));
    const int16_t smallW = static_cast<int16_t>(cardH * 70 / 100);
    const int16_t smallGap = max<int16_t>(3, static_cast<int16_t>(cardH * 8 / 100));
    const int16_t x0 = static_cast<int16_t>(cx - (total + smallGap + smallW) / 2);
    for (uint8_t pair = 0; pair < 3; ++pair) {
        const int16_t px = static_cast<int16_t>(x0 + pair * (pairW + colonW));
        cards_[pair * 2] = Rect{px, y, cardW, cardH};
        cards_[pair * 2 + 1] = Rect{static_cast<int16_t>(px + cardW + pairGap), y, cardW, cardH};
    }
    const int16_t smallX = static_cast<int16_t>(x0 + total + smallGap);
    cards_[AMPM] = Rect{smallX, y, smallW, smallH};
    bounds_ = Rect{x0, y, static_cast<int16_t>(smallX + smallW - x0), cardH};
    invalidate();
}

void FlipClock::invalidate() {
    for (uint8_t i = 0; i < CARDS; ++i) {
        shown_[i] = -1;
        target_[i] = -1;
        flipStart_[i] = 0;
    }
    colonsDrawn_ = false;
}

void FlipClock::repairUnder(const Rect& r) {
    for (uint8_t i = 0; i < CARDS; ++i) {
        if (meets(cards_[i], r)) {
            shown_[i] = -1;
            target_[i] = -1;
            flipStart_[i] = 0;
        }
    }
    if (meets(bounds_, r)) colonsDrawn_ = false;
}

namespace {

/* The figure on a card -- one digit, or AM/PM -- in a box `dh` tall whose
 * top is `top`. A leaf part-way through its turn passes a shorter box,
 * squashed towards the hinge; the width never changes, which is what a leaf
 * seen edge-on looks like. */
int16_t figureH(const Rect& r, uint8_t card) {
    return static_cast<int16_t>(r.h * (card == FlipClock::AMPM ? 50 : 54) / 100);
}

/* The weight of every line on a card: its outline, its notches and its
 * figure, about the weight of the product mark's own lines beside it. */
float lineOf(const Rect& r) { return max<float>(1.4f, r.h * 0.065f); }
int16_t outlineOf(const Rect& r) { return max<int16_t>(1, static_cast<int16_t>(r.h * 0.045f + 0.5f)); }

void drawFigures(Ui::Renderer& tft, const Rect& r, uint8_t card, int16_t value, int16_t top,
                 int16_t dh, uint16_t ink, uint16_t bgTop, uint16_t bgBottom, int16_t splitY) {
    const bool ampm = card == FlipClock::AMPM;
    const int16_t fullH = figureH(r, card);
    const int16_t dw = static_cast<int16_t>(fullH * (ampm ? 66 : 58) / 100);
    if (dh < 2) return;
    if (ampm && fullH < 10) {
        /* Too small for drawn letters, which come out as two bars below
         * about ten pixels: the UI font's AM/PM, and only once the leaf
         * lies flat (a squashed word is not worth drawing). */
        if (dh < fullH) return;
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(ink, bgTop);
        tft.drawString(value ? "PM" : "AM", static_cast<int16_t>(r.x + r.w / 2),
                       static_cast<int16_t>(r.y + r.h / 2), Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    if (ampm) {
        /* "AM" or "PM" in the clock's own letters. */
        const int16_t space = max<int16_t>(1, static_cast<int16_t>(fullH * 14 / 100));
        const int16_t left = static_cast<int16_t>(r.x + (r.w - 2 * dw - space) / 2);
        const float lw = max<float>(1.2f, fullH * 0.11f);
        drawGlyph(tft, left, top, dw, dh, value ? 'P' : 'A', ink, bgTop, bgBottom, splitY, lw);
        drawGlyph(tft, static_cast<int16_t>(left + dw + space), top, dw, dh, 'M', ink, bgTop,
                  bgBottom, splitY, lw);
        return;
    }
    drawGlyph(tft, static_cast<int16_t>(r.x + (r.w - dw) / 2), top, dw, dh,
              static_cast<int8_t>(value % 10), ink, bgTop, bgBottom, splitY, lineOf(r));
}

}   // namespace

/* Both faces of a card at rest, drawn only inside rows clipY..clipY+clipH:
 * the ground inside, the outline, a notch in from each side at the hinge, and
 * the figure. The two fills are kept for the call's shape and are both the
 * ground now -- a line card has no leaves to tell apart by shade. */
void FlipClock::paintFaces(Ui::Renderer& tft, uint8_t card, int16_t value, int16_t clipY,
                           int16_t clipH, uint16_t upperFill, uint16_t lowerFill, const Colours& c) {
    (void)upperFill;
    (void)lowerFill;
    const Rect& r = cards_[card];
    if (clipH <= 0) return;
    const int16_t hinge = static_cast<int16_t>(r.y + r.h / 2);
    tft.setViewport(r.x, clipY, r.w, clipH, false);
    tft.fillRect(r.x, r.y, r.w, r.h, c.ground);
    const int16_t radius = max<int16_t>(2, static_cast<int16_t>(r.h * 16 / 100));
    const int16_t t = outlineOf(r);
    for (int16_t i = 0; i < t; ++i) {
        tft.drawRoundRect(static_cast<int16_t>(r.x + i), static_cast<int16_t>(r.y + i),
                          static_cast<int16_t>(r.w - 2 * i), static_cast<int16_t>(r.h - 2 * i),
                          max<int16_t>(1, static_cast<int16_t>(radius - i)), c.ink);
    }
    const int16_t dh = figureH(r, card);
    drawFigures(tft, r, card, value, static_cast<int16_t>(r.y + (r.h - dh) / 2), dh, c.ink,
                c.ground, c.ground, hinge);
    /* The hinge: a short notch in from each side -- never a line across the
     * figure, which read as the figure crossed out. Not on the AM/PM card,
     * whose letters fill it from side to side. */
    if (card != AMPM) {
        const int16_t notch = max<int16_t>(2, static_cast<int16_t>(r.w * 9 / 100));
        const int16_t ny = static_cast<int16_t>(hinge - t / 2);
        tft.fillRect(static_cast<int16_t>(r.x + t), ny, notch, t, c.ink);
        tft.fillRect(static_cast<int16_t>(r.x + r.w - t - notch), ny, notch, t, c.ink);
    }
    tft.resetViewport();
}

void FlipClock::paintCard(Ui::Renderer& tft, uint8_t card, int16_t value, bool topOnly,
                          const Colours& c) {
    const Rect& r = cards_[card];
    const int16_t hinge = static_cast<int16_t>(r.y + r.h / 2);
    paintFaces(tft, card, value, r.y, topOnly ? static_cast<int16_t>(hinge - r.y) : r.h, c.ground,
               c.ground, c);
}

/* A leaf mid-turn, in lines. The upper leaf folds DOWN from the top of the
 * card onto the hinge, so at k% it is an outlined panel covering the k% of
 * the upper half nearest the hinge, its figure squashed towards the hinge by
 * the same amount; the lower leaf falls the other way. Its lines dim as it
 * turns edge-on, which is what makes the eye read a fold rather than a
 * shrink. */
void FlipClock::paintLeaf(Ui::Renderer& tft, uint8_t card, int16_t value, bool upper, uint8_t k,
                          const Colours& c) {
    const Rect& r = cards_[card];
    const int16_t hinge = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t half = upper ? static_cast<int16_t>(hinge - r.y)
                               : static_cast<int16_t>(r.y + r.h - hinge);
    const int16_t lh = static_cast<int16_t>(half * k / 100);
    if (lh <= 0) return;
    const int16_t y0 = upper ? static_cast<int16_t>(hinge - lh) : hinge;
    const uint16_t ink = Ui::mix(c.ground, c.ink, static_cast<uint8_t>(55 + 45 * k / 100));
    const int16_t radius = max<int16_t>(2, static_cast<int16_t>(r.h * 16 / 100));
    const int16_t rr = max<int16_t>(1, static_cast<int16_t>(radius * k / 100));
    const int16_t t = outlineOf(r);

    tft.setViewport(r.x, y0, r.w, static_cast<int16_t>(lh + 1), false);
    tft.fillRect(r.x, y0, r.w, static_cast<int16_t>(lh + 1), c.ground);
    /* The leaf's outline: rounded at its free edge, square on the hinge. */
    const int16_t boxY = upper ? y0 : static_cast<int16_t>(hinge - rr);
    const int16_t boxH = static_cast<int16_t>(lh + rr + 1);
    for (int16_t i = 0; i < t; ++i) {
        tft.drawRoundRect(static_cast<int16_t>(r.x + i), upper ? static_cast<int16_t>(boxY + i) : boxY,
                          static_cast<int16_t>(r.w - 2 * i), static_cast<int16_t>(boxH - i),
                          max<int16_t>(1, static_cast<int16_t>(rr - i)), ink);
    }
    tft.fillRect(r.x, static_cast<int16_t>(hinge - t / 2), r.w, t, ink);   // the fold
    /* The figure, squashed about the hinge by the leaf's own k. */
    const int16_t dh = figureH(r, card);
    const int16_t top = static_cast<int16_t>(r.y + (r.h - dh) / 2);
    const int16_t sTop = static_cast<int16_t>(hinge - static_cast<int32_t>(hinge - top) * k / 100);
    const int16_t sH = static_cast<int16_t>(static_cast<int32_t>(dh) * k / 100);
    drawFigures(tft, r, card, value, sTop, sH, ink, c.ground, c.ground, static_cast<int16_t>(y0 + lh));
    tft.resetViewport();
}

void FlipClock::paintColons(Ui::Renderer& tft, const Colours& c) {
    for (uint8_t i = 0; i < 2; ++i) {
        /* Between the pairs: after the units of the hours, and of the minutes. */
        const Rect& a = cards_[i * 2 + 1];
        const int16_t gapX = static_cast<int16_t>(a.x + a.w);
        const int16_t gapW = static_cast<int16_t>(cards_[i * 2 + 2].x - gapX);
        const int16_t dot = max<int16_t>(2, static_cast<int16_t>(a.h * 9 / 100));
        const int16_t dx = static_cast<int16_t>(gapX + (gapW - dot) / 2);
        tft.fillRect(gapX, a.y, gapW, a.h, c.ground);
        tft.fillRoundRect(dx, static_cast<int16_t>(a.y + a.h / 3 - dot / 2), dot, dot,
                          static_cast<int16_t>(dot / 2), c.ink);
        tft.fillRoundRect(dx, static_cast<int16_t>(a.y + a.h * 2 / 3 - dot / 2), dot, dot,
                          static_cast<int16_t>(dot / 2), c.ink);
    }
}

void FlipClock::tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
                     uint32_t nowMs, const Colours& c) {
    if (bounds_.w <= 0) return;
    uint8_t hour12 = 12;
    bool pm = false;
    hourParts(hour24, hour12, pm);
    const int16_t values[CARDS] = {
        static_cast<int16_t>(hour12 / 10), static_cast<int16_t>(hour12 % 10),
        static_cast<int16_t>(minute / 10), static_cast<int16_t>(minute % 10),
        static_cast<int16_t>(second / 10), static_cast<int16_t>(second % 10),
        static_cast<int16_t>(pm ? 1 : 0)};
    if (!colonsDrawn_) {
        paintColons(tft, c);
        colonsDrawn_ = true;
    }
    for (uint8_t i = 0; i < CARDS; ++i) {
        if (values[i] != target_[i]) {
            if (shown_[i] < 0 || target_[i] < 0) {
                /* Nothing on the panel to turn from: just show it. */
                target_[i] = shown_[i] = values[i];
                paintCard(tft, i, values[i], false, c);
                flipStart_[i] = 0;
                continue;
            }
            if (flipStart_[i] != 0) {
                /* A new value while still turning: finish that one at once. */
                paintCard(tft, i, target_[i], false, c);
            }
            shown_[i] = target_[i];
            target_[i] = values[i];
            flipStart_[i] = nowMs == 0 ? 1 : nowMs;
            stepDrawn_[i] = 0;
        }
        if (flipStart_[i] == 0) continue;

        const uint32_t into = nowMs - flipStart_[i];
        const uint8_t half = FLIP_STEPS / 2;
        uint8_t step = static_cast<uint8_t>(into * FLIP_STEPS / FLIP_MS + 1);
        if (into >= FLIP_MS) step = static_cast<uint8_t>(FLIP_STEPS + 1);
        if (step == stepDrawn_[i]) continue;
        const Rect& r = cards_[i];
        const int16_t hinge = static_cast<int16_t>(r.y + r.h / 2);
        if (step > FLIP_STEPS) {
            /* Settled: the whole card, flat, at its new value. */
            paintCard(tft, i, target_[i], false, c);
            shown_[i] = target_[i];
            flipStart_[i] = 0;
        } else if (step <= half) {
            /* The old upper leaf folding down; the new value uncovered above it. */
            const uint8_t k = static_cast<uint8_t>(100 - 100 * step / (half + 1));
            const int16_t lh = static_cast<int16_t>((hinge - r.y) * k / 100);
            paintFaces(tft, i, target_[i], r.y, static_cast<int16_t>(hinge - r.y - lh), c.ground,
                       c.ground, c);
            paintLeaf(tft, i, shown_[i], true, k, c);
        } else {
            /* The new lower leaf falling over the old one. The upper half is
             * the new value, whole, from the first picture of this half on. */
            if (stepDrawn_[i] <= half) paintCard(tft, i, target_[i], true, c);
            const uint8_t k = static_cast<uint8_t>(100 * (step - half) / (half + 1));
            paintLeaf(tft, i, target_[i], false, k, c);
        }
        stepDrawn_[i] = step;
    }
}

/* ---- the numbered dial ------------------------------------------------- */

void AnalogClock::layout(int16_t cx, int16_t cy, int16_t radius) {
    cx_ = cx;
    cy_ = cy;
    r_ = radius;
    faceDrawn_ = false;
}

Rect AnalogClock::bounds() const {
    return Rect{static_cast<int16_t>(cx_ - r_ - 2), static_cast<int16_t>(cy_ - r_ - 2),
                static_cast<int16_t>(2 * r_ + 5), static_cast<int16_t>(2 * r_ + 5)};
}

namespace {
/* The dial's proportions, from its radius. The hands stop short of the
 * numerals (0.75), so the numerals are read whole whatever the time. */
constexpr float NUMERAL_AT = 0.75f;
constexpr float NUMERAL_H = 0.17f;
constexpr float DOTS_AT = 0.92f;
}   // namespace

AnalogClock::Hand AnalogClock::hourHand(int16_t deg10) const {
    int16_t ax, ay, bx, by;
    polar(cx_, cy_, static_cast<int16_t>(deg10 + 1800), r_ * 0.08f, ax, ay);
    polar(cx_, cy_, deg10, r_ * 0.40f, bx, by);
    return Hand{static_cast<float>(ax), static_cast<float>(ay), static_cast<float>(bx),
                static_cast<float>(by), max<float>(2.2f, r_ * 0.055f)};
}

AnalogClock::Hand AnalogClock::minuteHand(int16_t deg10) const {
    int16_t ax, ay, bx, by;
    polar(cx_, cy_, static_cast<int16_t>(deg10 + 1800), r_ * 0.08f, ax, ay);
    polar(cx_, cy_, deg10, r_ * 0.58f, bx, by);
    return Hand{static_cast<float>(ax), static_cast<float>(ay), static_cast<float>(bx),
                static_cast<float>(by), max<float>(1.8f, r_ * 0.038f)};
}

AnalogClock::Hand AnalogClock::secondHand(int16_t deg10) const {
    /* Not rounded through polar(): a sweep moves it a fraction of a pixel a
     * frame, and whole pixels made it creep in steps. */
    const float a = static_cast<float>(deg10) * 3.14159265f / 1800.0f;
    const float s = sinf(a), co = cosf(a);
    return Hand{cx_ - s * r_ * 0.18f, cy_ + co * r_ * 0.18f, cx_ + s * r_ * 0.80f,
                cy_ - co * r_ * 0.80f, max<float>(1.1f, r_ * 0.014f)};
}

Rect AnalogClock::numeralBox(uint8_t hour) const {
    const int16_t nh = max<int16_t>(7, static_cast<int16_t>(r_ * NUMERAL_H));
    const int16_t nw = static_cast<int16_t>(nh * 56 / 100);
    const int16_t sp = max<int16_t>(1, static_cast<int16_t>(nw * 18 / 100));
    const int16_t count = hour >= 10 ? 2 : 1;
    const int16_t total = static_cast<int16_t>(count * nw + (count - 1) * sp);
    int16_t px, py;
    polar(cx_, cy_, static_cast<int16_t>((hour % 12) * 300), r_ * NUMERAL_AT, px, py);
    return Rect{static_cast<int16_t>(px - total / 2), static_cast<int16_t>(py - nh / 2), total, nh};
}

void AnalogClock::paintFace(Ui::Renderer& tft, const Colours& c) {
    tft.fillCircle(cx_, cy_, static_cast<int16_t>(r_ + 2), c.ground);
    const int16_t t = max<int16_t>(1, static_cast<int16_t>(r_ * 0.022f + 0.5f));
    for (int16_t i = 0; i < t; ++i) tft.drawCircle(cx_, cy_, static_cast<int16_t>(r_ - i), c.dim);
    for (uint8_t i = 0; i < 60; ++i) {
        int16_t x, y;
        polar(cx_, cy_, static_cast<int16_t>(i * 60), r_ * DOTS_AT, x, y);
        if (i % 5 == 0) {
            tft.fillCircle(x, y, max<int16_t>(1, static_cast<int16_t>(r_ * 0.022f + 0.5f)), c.ink);
        } else if (r_ >= 70) {
            tft.fillCircle(x, y, 1, c.dim);
        } else {
            tft.drawPixel(x, y, c.dim);
        }
    }
    for (uint8_t hour = 1; hour <= 12; ++hour) {
        const Rect b = numeralBox(hour);
        const int16_t nw = static_cast<int16_t>(b.h * 56 / 100);
        const int16_t sp = max<int16_t>(1, static_cast<int16_t>(nw * 18 / 100));
        const float lw = max<float>(1.2f, b.h * 0.11f);
        if (hour >= 10) {
            drawGlyph(tft, b.x, b.y, nw, b.h, 1, c.ink, c.ground, c.ground, 32767, lw);
            drawGlyph(tft, static_cast<int16_t>(b.x + nw + sp), b.y, nw, b.h,
                      static_cast<int8_t>(hour % 10), c.ink, c.ground, c.ground, 32767, lw);
        } else {
            drawGlyph(tft, b.x, b.y, nw, b.h, static_cast<int8_t>(hour), c.ink, c.ground, c.ground,
                      32767, lw);
        }
    }
}

/* Put back whatever a hand that has just been taken off was lying over: the
 * numerals and the dots whose boxes its own box meets. The other hands are
 * drawn again by the caller in any case. */
void AnalogClock::repairUnder(Ui::Renderer& tft, const Hand& gone, const Colours& c) {
    const int16_t pad = static_cast<int16_t>(gone.w + 2);
    const Rect box{static_cast<int16_t>(min<float>(gone.x0, gone.x1) - pad),
                   static_cast<int16_t>(min<float>(gone.y0, gone.y1) - pad),
                   static_cast<int16_t>(fabsf(gone.x1 - gone.x0) + 2 * pad + 1),
                   static_cast<int16_t>(fabsf(gone.y1 - gone.y0) + 2 * pad + 1)};
    for (uint8_t hour = 1; hour <= 12; ++hour) {
        const Rect b = numeralBox(hour);
        if (!meets(b, box)) continue;
        const int16_t nw = static_cast<int16_t>(b.h * 56 / 100);
        const int16_t sp = max<int16_t>(1, static_cast<int16_t>(nw * 18 / 100));
        const float lw = max<float>(1.2f, b.h * 0.11f);
        if (hour >= 10) {
            drawGlyph(tft, b.x, b.y, nw, b.h, 1, c.ink, c.ground, c.ground, 32767, lw);
            drawGlyph(tft, static_cast<int16_t>(b.x + nw + sp), b.y, nw, b.h,
                      static_cast<int8_t>(hour % 10), c.ink, c.ground, c.ground, 32767, lw);
        } else {
            drawGlyph(tft, b.x, b.y, nw, b.h, static_cast<int8_t>(hour), c.ink, c.ground, c.ground,
                      32767, lw);
        }
    }
    for (uint8_t i = 0; i < 60; ++i) {
        int16_t x, y;
        polar(cx_, cy_, static_cast<int16_t>(i * 60), r_ * DOTS_AT, x, y);
        if (x < box.x || y < box.y || x >= box.x + box.w || y >= box.y + box.h) continue;
        if (i % 5 == 0) {
            tft.fillCircle(x, y, max<int16_t>(1, static_cast<int16_t>(r_ * 0.022f + 0.5f)), c.ink);
        } else if (r_ >= 70) {
            tft.fillCircle(x, y, 1, c.dim);
        } else {
            tft.drawPixel(x, y, c.dim);
        }
    }
}

void AnalogClock::tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
                       uint32_t nowMs, const Colours& c) {
    if (r_ <= 8) return;
    /* The sweep: where the seconds hand is between this second and the next,
     * from when this second began here. The first second after a layout
     * starts at its beginning. */
    if (second != lastSecond_) {
        lastSecond_ = second;
        secondStartMs_ = nowMs;
    }
    uint32_t into = nowMs - secondStartMs_;
    if (into > 999) into = 999;
    const int16_t want[3] = {
        static_cast<int16_t>((hour24 % 12) * 300 + minute * 5 + second / 12),
        static_cast<int16_t>(minute * 60 + second),
        static_cast<int16_t>(second * 60 + static_cast<int16_t>(into * 60 / 1000)),
    };
    if (!faceDrawn_) {
        paintFace(tft, c);
        faceDrawn_ = true;
        drawn_[0] = drawn_[1] = drawn_[2] = -1;
    } else if (want[0] == drawn_[0] && want[1] == drawn_[1] && want[2] == drawn_[2]) {
        return;
    }
    /* Off with whatever moved, a little wider than it was drawn so no edge
     * pixel stays, and back with what it lay over. */
    if (drawn_[2] >= 0 && drawn_[2] != want[2]) {
        Hand h = secondHand(drawn_[2]);
        strokeLine(tft, h.x0, h.y0, h.x1, h.y1, h.w + 1.2f, c.ground, c.ground);
        repairUnder(tft, h, c);
    }
    if (drawn_[1] >= 0 && drawn_[1] != want[1]) {
        Hand h = minuteHand(drawn_[1]);
        strokeLine(tft, h.x0, h.y0, h.x1, h.y1, h.w + 1.2f, c.ground, c.ground);
        repairUnder(tft, h, c);
    }
    if (drawn_[0] >= 0 && drawn_[0] != want[0]) {
        Hand h = hourHand(drawn_[0]);
        strokeLine(tft, h.x0, h.y0, h.x1, h.y1, h.w + 1.2f, c.ground, c.ground);
        repairUnder(tft, h, c);
    }
    const Hand hh = hourHand(want[0]);
    const Hand mh = minuteHand(want[1]);
    const Hand sh = secondHand(want[2]);
    strokeLine(tft, hh.x0, hh.y0, hh.x1, hh.y1, hh.w, c.ink, c.ground);
    strokeLine(tft, mh.x0, mh.y0, mh.x1, mh.y1, mh.w, c.ink, c.ground);
    strokeLine(tft, sh.x0, sh.y0, sh.x1, sh.y1, sh.w, c.accent, c.ground);
    /* The hub: an ink disc over the tails, where the hands cross -- each
     * hand's soft edge is blended with the ground, so where one lies over
     * another it leaves a dark seam -- and the accent's dot on it. */
    tft.fillCircle(cx_, cy_, max<int16_t>(3, static_cast<int16_t>(r_ * 0.11f)), c.ink);
    tft.fillCircle(cx_, cy_, max<int16_t>(2, static_cast<int16_t>(r_ * 0.045f)), c.accent);
    for (uint8_t i = 0; i < 3; ++i) drawn_[i] = want[i];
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
        drawDigit(tft, b.x, b.y, b.w, b.h, want[i], i < 4 ? c.ink : c.dim, c.ground);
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
        /* Over the seconds, in the half of their column the big figures
         * leave empty, in the clock's own letters. */
        const int16_t lh = static_cast<int16_t>(s.h * 55 / 100);
        const int16_t lw = static_cast<int16_t>(lh * 66 / 100);
        const int16_t labelY = static_cast<int16_t>(bounds_.y + 2);
        tft.fillRect(static_cast<int16_t>(s.x - 2), static_cast<int16_t>(labelY - 2),
                     static_cast<int16_t>(boxes_[5].x + boxes_[5].w - s.x + 4),
                     static_cast<int16_t>(lh + 4), c.ground);
        drawDigit(tft, s.x, labelY, lw, lh, pm ? 'P' : 'A', c.dim, c.ground);
        drawDigit(tft, static_cast<int16_t>(s.x + lw + 3), labelY, lw, lh, 'M', c.dim, c.ground);
        pmShown_ = pm;
        pmDrawn_ = true;
    }
}

}   // namespace ClockArt
