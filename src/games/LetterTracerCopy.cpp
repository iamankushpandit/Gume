// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "LetterTracer.h"
#include "LetterTracerLayout.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

#include <math.h>

/* What the tracer shows so that a hand cannot hide it (issue 388): the
 * question which hand, the copy of the letter where that hand is not, and the
 * ball that runs the way before the finger comes. The letter itself is
 * LetterTracerDraw.cpp's. */

using namespace LetterTracerLayout;
using Lang::tr;

namespace {

/* The back of a hand, as somebody sees their own on the table: a right hand
 * has its thumb on the left. `s` is its size in tenths of 80px. */
void drawHand(Ui::Renderer& tft, int16_t cx, int16_t cy, bool right, int16_t s, uint16_t col) {
    const int16_t m = right ? 1 : -1;
    /* The palm and four fingers: how far from the middle each starts, its
     * top, its width and its height. */
    static const int8_t BARS[5][4] = {{-18, -4, 37, 36}, {-18, -34, 8, 42}, {-8, -40, 8, 48}, {2, -36, 8, 44}, {11, -26, 8, 34}};
    for (const auto& b : BARS) {
        const int16_t w = static_cast<int16_t>(b[2] * s / 10);
        const int16_t h = static_cast<int16_t>(b[3] * s / 10);
        tft.fillRoundRect(static_cast<int16_t>(cx + (right ? b[0] : -b[0] - b[2]) * s / 10),
                          static_cast<int16_t>(cy + b[1] * s / 10), w, h,
                          static_cast<int16_t>(max<int>(1, min(w, h) * 10 / 24)), col);
    }
    for (int16_t i = 0; i <= 8; ++i) {   // the thumb
        tft.fillCircle(static_cast<int16_t>(cx + m * (-14 - 2 * i) * s / 10),
                       static_cast<int16_t>(cy + (20 - 2 * i) * s / 10), static_cast<int16_t>(5 * s / 10), col);
    }
}

constexpr int16_t BALL_R = 6;
/* The copy: the letter keeps this far off its frame, whose three inner rows
 * are the d-pad ring's. */
constexpr int16_t COPY_PAD = 9;
constexpr int16_t COPY_INSET = 4;
/* No copy is drawn larger than this against the canvas, and no word smaller:
 * joined, a whole one would have letters 12px tall. So a word's copy shows
 * the part being written, and turns to the next as the finger gets there. */
constexpr float COPY_MOST = 0.8f;
constexpr float COPY_WORD = 0.7f;

}   // namespace

void LetterTracer::drawQuestion(Ui::Renderer& tft) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(tr("Which hand do you use?"), static_cast<int16_t>(canvasW_ / 2), upright() ? 49 : 53, Ui::Type::Text);
    static const char* const NAMES[] = {Lang::key("Left hand"), Lang::key("Right hand"), Lang::key("Both sides")};
    for (uint8_t i = 0; i < 3; ++i) {
        const Rect r = handCard(i, upright());
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, Ui::panel());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::outline());
        /* The hand over its name, or beside it on an upright card. */
        const int16_t s = upright() ? 8 : 10;
        const int16_t cx = static_cast<int16_t>(r.x + (upright() ? 58 : r.w / 2));
        const int16_t cy = static_cast<int16_t>(r.y + (upright() ? 40 : 62));
        if (i < 2) {
            drawHand(tft, static_cast<int16_t>(cx + (i == 0 ? -5 : 5)), cy, i == 1, s, Ui::warning());
        } else {
            drawHand(tft, static_cast<int16_t>(cx - 22), cy, false, 6, Ui::warning());
            drawHand(tft, static_cast<int16_t>(cx + 22), cy, true, 6, Ui::warning());
        }
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.drawString(tr(NAMES[i]), static_cast<int16_t>(upright() ? r.x + 162 : cx),
                       static_cast<int16_t>(upright() ? cy - 3 : r.y + r.h - 18), Ui::Type::Text);
    }
    tft.setTextDatum(TL_DATUM);
    Ui::setNextStop(tft, handCard(1, upright()));
}

/* Two hands, small: the button that asks again, and the corner of a copy. */
void LetterTracer::drawHands(Ui::Renderer& tft, int16_t x, int16_t cy, uint16_t col) const {
    if (hand_ != Hand::Right) drawHand(tft, x, cy, false, 2, col);
    if (hand_ != Hand::Left) drawHand(tft, static_cast<int16_t>(x + (hand_ == Hand::Both ? 16 : 0)), cy, true, 2, col);
}

/* The ball: where it was is painted out and the letter put back there, then
 * it is drawn where it is, so nothing else of the screen is touched.
 *
 * Over the d-pad's stop it is painted in pieces, the part on the stop by
 * itself: a fill that reaches past a control takes the control away, and a
 * selector standing on the first dot would lose it as the ball sets off. */
void LetterTracer::moveBall(Ui::Renderer& tft) {
    auto onStop = [this] {
        const Rect& s = stopDrawn_;
        return ballOnPanel_ && stopOnPanel_ && ball_.x < s.x + s.w && s.x < ball_.x + ball_.w &&
               ball_.y < s.y + s.h && s.y < ball_.y + ball_.h;
    };
    auto inPieces = [&](auto&& paint) {
        auto piece = [&](int x0, int y0, int x1, int y1) {
            if (x0 < x1 && y0 < y1) {
                paint(Rect{static_cast<int16_t>(x0), static_cast<int16_t>(y0), static_cast<int16_t>(x1 - x0), static_cast<int16_t>(y1 - y0)});
            }
        };
        const int x0 = ball_.x, y0 = ball_.y, x1 = x0 + ball_.w, y1 = y0 + ball_.h;
        if (!onStop()) {
            piece(x0, y0, x1, y1);
            return;
        }
        const Rect& s = stopDrawn_;
        const int sx0 = max<int>(x0, s.x), sy0 = max<int>(y0, s.y);
        const int sx1 = min<int>(x1, s.x + s.w), sy1 = min<int>(y1, s.y + s.h);
        piece(sx0, sy0, sx1, sy1);
        piece(x0, y0, x1, sy0);
        piece(x0, sy1, x1, y1);
        piece(x0, sy0, sx0, sy1);
        piece(sx1, sy0, x1, sy1);
    };
    const bool was = onStop();
    if (ballOnPanel_) {
        inPieces([&](const Rect& r) {
            tft.setViewport(r.x, r.y, r.w, r.h, false);
            tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
            tft.resetViewport();
            repaintCanvasIn(tft, r);
        });
        ballOnPanel_ = false;
    }
    int16_t x = 0, y = 0;
    if (showing_ && showAt(x, y)) {
        ball_ = within(Rect{static_cast<int16_t>(x - BALL_R - 1), static_cast<int16_t>(y - BALL_R - 1), 2 * BALL_R + 3, 2 * BALL_R + 3}, strip());
        ballOnPanel_ = true;
        inPieces([&](const Rect& r) {
            tft.setViewport(r.x, r.y, r.w, r.h, false);
            tft.fillCircle(x, y, BALL_R, Ui::warning());
            tft.fillCircle(x, y, BALL_R - 3, Ui::text());
            tft.resetViewport();
        });
    }
    /* Whole again, with what the ring puts on it. The old one is taken off
     * first: a press that ends the ball has often moved the dot as well, and
     * a stop only forgotten stayed where it was, answering nothing. */
    if (was && !onStop()) placeStop(tft, true);
}

/* From the last dot done to the third ahead -- the fourth in a word, whose
 * dots are closer -- inside the stroke being traced. A stage that takes the
 * arrows away shows only the dot to aim at, as the canvas does. */
bool LetterTracer::copyRun(uint8_t stroke, uint8_t point, uint8_t& a, uint8_t& z) const {
    if (stroke >= strokeCount_ || strokeLen_[stroke] == 0) return false;
    const uint8_t s = strokeStart_[stroke];
    const uint8_t last = static_cast<uint8_t>(s + strokeLen_[stroke] - 1);
    if (aids_ >= 1) {
        a = z = min<uint8_t>(last, static_cast<uint8_t>(s + point));
        return true;
    }
    a = static_cast<uint8_t>(s + (point > 0 ? point - 1 : 0));
    z = min<uint8_t>(last, static_cast<uint8_t>(a + (set().spacing != 0 ? 4 : 3)));
    return true;
}

void LetterTracer::drawCopies(Ui::Renderer& tft, bool whole) {
    if (!whole && copyStroke_ == activeStroke_ && copyPoint_ == nextPoint_) return;
    const Layout l = lay();
    if (!swapsColumns()) {
        drawCopy(tft, l.copy, whole);
    } else if (copiesUp_) {
        /* Both show the same part, so the second finds copyMid_ settled. */
        const int16_t had = copyMid_;
        drawCopy(tft, COPY_LEFT, whole);
        drawCopy(tft, COPY_RIGHT, whole || had != copyMid_);
    }
    copyStroke_ = activeStroke_;
    copyPoint_ = nextPoint_;
}

void LetterTracer::drawCopy(Ui::Renderer& tft, const Rect& box, bool whole) {
    if (dotCount() == 0) return;
    /* planArrows() measured every stroke's box. */
    int16_t x0 = INT16_MAX, x1 = INT16_MIN, y0 = INT16_MAX, y1 = INT16_MIN;
    for (uint8_t s = 0; s < strokeCount_; ++s) {
        x0 = min(x0, strokeBox_[s][0]);
        x1 = max(x1, strokeBox_[s][1]);
        y0 = min(y0, strokeBox_[s][2]);
        y1 = max(y1, strokeBox_[s][3]);
    }
    const Glyph* pale = paleGlyph();
    for (uint8_t st = 0; pale != nullptr && st < pale->strokeCount; ++st) {
        const int16_t* p = pale->strokes[st].pts;
        for (uint8_t i = 0; i < pale->strokes[st].count; ++i, p += 2) {
            x0 = min(x0, scaleX(p[0]));
            x1 = max(x1, scaleX(p[0]));
            y0 = min(y0, scaleY(p[1]));
            y1 = max(y1, scaleY(p[1]));
        }
    }
    const float high = min(COPY_MOST, static_cast<float>(box.h - 2 * COPY_PAD) / max<int16_t>(1, y1 - y0));
    const float wide = static_cast<float>(box.w - 2 * COPY_PAD) / max<int16_t>(1, x1 - x0);
    /* A finished word is shown whole. */
    const bool part = !complete_ && set().names != nullptr && !set().lettersOnly && wide < min(high, COPY_WORD);
    const float k = part ? min(high, COPY_WORD) : min(high, wide);

    uint8_t a = 0, z = 0;
    const bool aim = !complete_ && copyRun(activeStroke_, nextPoint_, a, z);
    int16_t mid = static_cast<int16_t>((x0 + x1) / 2);
    if (part) {
        const int16_t half = static_cast<int16_t>((box.w - 2 * COPY_PAD) / (2 * k));
        mid = copyMid_;
        if (mid == INT16_MIN) mid = static_cast<int16_t>(x0 + half);
        if (aim && (min(pts_[a].x, pts_[z].x) < mid - half || max(pts_[a].x, pts_[z].x) > mid + half)) {
            /* On to the next part: what is written is a third from the left. */
            mid = constrain(static_cast<int16_t>(pts_[a].x + half / 3), static_cast<int16_t>(x0 + half), static_cast<int16_t>(x1 - half));
        }
        if (mid != copyMid_) whole = true;
        copyMid_ = mid;
    }
    const float my = (y0 + y1) * 0.5f;
    auto cx = [&](int16_t x) { return static_cast<int16_t>(lroundf(box.x + box.w * 0.5f + (x - mid) * k)); };
    auto cy = [&](int16_t y) { return static_cast<int16_t>(lroundf(box.y + box.h * 0.5f + (y - my) * k)); };

    Rect dirty{static_cast<int16_t>(box.x + COPY_INSET), static_cast<int16_t>(box.y + COPY_INSET),
               static_cast<int16_t>(box.w - 2 * COPY_INSET), static_cast<int16_t>(box.h - 2 * COPY_INSET)};
    if (whole) {
        tft.fillRoundRect(box.x, box.y, box.w, box.h, 6, Ui::panel());
        tft.drawRoundRect(box.x, box.y, box.w, box.h, 6, Ui::outline());
    } else {
        /* The yellow part, from where it was to where it is, and what turned
         * green behind it. */
        int16_t l = INT16_MAX, t = INT16_MAX, r = INT16_MIN, b = INT16_MIN;
        auto grow = [&](uint8_t from, uint8_t to) {
            for (uint8_t i = from; i <= to; ++i) {
                l = min(l, cx(pts_[i].x));
                r = max(r, cx(pts_[i].x));
                t = min(t, cy(pts_[i].y));
                b = max(b, cy(pts_[i].y));
            }
        };
        uint8_t wasA = 0, wasZ = 0;
        if (copyRun(copyStroke_, copyPoint_, wasA, wasZ)) grow(wasA, wasZ);
        if (aim) grow(a, z);
        /* Every stroke since: one that is a single dot begins and ends
         * between two paints when a frame comes late. */
        for (uint8_t st = copyStroke_; st < strokeCount_ && st <= activeStroke_; ++st) {
            const uint8_t done = st < activeStroke_ ? strokeLen_[st] : nextPoint_;
            uint8_t from = 0, to = 0;
            if (newInk(st == copyStroke_ ? copyPoint_ : 0, done, from, to) || (done == 1 && strokeLen_[st] == 1)) {
                grow(static_cast<uint8_t>(strokeStart_[st] + from), static_cast<uint8_t>(strokeStart_[st] + to));
            }
        }
        if (l > r) return;
        constexpr int16_t REACH = 8;   // the arrow's head and the marker
        l = max<int16_t>(dirty.x, l - REACH);
        t = max<int16_t>(dirty.y, t - REACH);
        r = min<int16_t>(dirty.x + dirty.w, r + REACH);
        b = min<int16_t>(dirty.y + dirty.h, b + REACH);
        if (l >= r || t >= b) return;
        dirty = Rect{l, t, static_cast<int16_t>(r - l), static_cast<int16_t>(b - t)};
    }
    tft.setViewport(dirty.x, dirty.y, dirty.w, dirty.h, false);
    if (!whole) tft.fillRect(dirty.x, dirty.y, dirty.w, dirty.h, Ui::panel());
    /* The hand in the corner: a press on the copy asks again. */
    if (!swapsColumns()) {
        drawHands(tft, static_cast<int16_t>(box.x + 12), static_cast<int16_t>(box.y + box.h - 12), Ui::muted());
    }
    auto line = [&](int16_t ax, int16_t ay, int16_t bx, int16_t by, bool thick, uint16_t col) {
        ax = cx(ax), ay = cy(ay), bx = cx(bx), by = cy(by);
        tft.drawWideLine(ax, ay, bx, by, false, col);
        if (!thick) return;
        tft.drawWideLine(ax + 1, ay, bx + 1, by, false, col);
        tft.drawWideLine(ax, ay + 1, bx, by + 1, false, col);
    };
    auto dots = [&](uint8_t from, uint8_t to, uint16_t col) {
        for (uint8_t i = from; i < to; ++i) line(pts_[i].x, pts_[i].y, pts_[i + 1].x, pts_[i + 1].y, true, col);
    };
    auto shape = [&](const Glyph& g, uint16_t col) {
        for (uint8_t st = 0; st < g.strokeCount; ++st) {
            const int16_t* p = g.strokes[st].pts;
            if (g.strokes[st].count == 1) tft.fillCircle(cx(scaleX(p[0])), cy(scaleY(p[1])), 2, col);
            for (uint8_t i = 0; i + 1 < g.strokes[st].count; ++i, p += 2) {
                line(scaleX(p[0]), scaleY(p[1]), scaleX(p[2]), scaleY(p[3]), false, col);
            }
        }
    };
    if (pale != nullptr) shape(*pale, Ui::muted());
    /* From memory there is no letter to look at here either. Beside one that
     * stands there, what is to be written is in the text's own colour. */
    if (aids_ < 2) shape(glyph(), pale != nullptr ? Ui::text() : Ui::muted());
    for (uint8_t st = 0; st < strokeCount_; ++st) {
        const uint8_t inked = st < activeStroke_ ? strokeLen_[st] : (st == activeStroke_ ? nextPoint_ : 0);
        if (inked == 1 && strokeLen_[st] == 1) {   // a stroke that is a dot, as under a Hindi letter
            tft.fillCircle(cx(pts_[strokeStart_[st]].x), cy(pts_[strokeStart_[st]].y), 2, Ui::success());
        }
        if (inked > 1) dots(strokeStart_[st], static_cast<uint8_t>(strokeStart_[st] + inked - 1), Ui::success());
    }
    if (aim) {
        dots(a, z, Ui::warning());
        tft.fillCircle(cx(pts_[a].x), cy(pts_[a].y), 4, Ui::warning());
        const float ex = cx(pts_[z].x), ey = cy(pts_[z].y);
        float dx = z > a ? ex - cx(pts_[z - 1].x) : 0.0f;
        float dy = z > a ? ey - cy(pts_[z - 1].y) : 0.0f;
        const float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.5f) {
            dx /= len;
            dy /= len;
            auto at = [](float v) { return static_cast<int16_t>(lroundf(v)); };
            tft.fillTriangle(at(ex + dx * 6), at(ey + dy * 6), at(ex - dx * 2 - dy * 5), at(ey - dy * 2 + dx * 5),
                             at(ex - dx * 2 + dy * 5), at(ey - dy * 2 - dx * 5), Ui::warning());
        }
    }
    tft.resetViewport();
}

/* Small enough for a tab or a box. A dot is a dot at any size. */
void LetterTracer::drawSmall(Ui::Renderer& tft, const Glyph& g, float cx, float cy, float k,
                             float midX, float midY, float r, uint16_t ink) {
    for (uint8_t s = 0; s < g.strokeCount; ++s) {
        const int16_t* p = g.strokes[s].pts;
        const uint8_t n = g.strokes[s].count;
        for (uint8_t i = 0; i == 0 || i + 1 < n; ++i, p += 2) {
            const int16_t* q = n > 1 ? p + 2 : p;
            const float piece[5] = {cx + (p[0] - midX) * k, cy + (p[1] - midY) * k,
                                    cx + (q[0] - midX) * k, cy + (q[1] - midY) * k, n > 1 ? r : r * 1.6f};
            if (tft.drawCapsulesArt(piece, 1, ink)) continue;
            const int16_t x0 = lroundf(piece[0]), y0 = lroundf(piece[1]);
            if (n == 1) tft.fillCircle(x0, y0, 1, ink);
            else tft.drawLine(x0, y0, lroundf(piece[2]), lroundf(piece[3]), ink);
        }
    }
}

/* A run's bar: a part for each entry, green where it is written, the one that
 * is up in yellow. The fill lies inside the outline: a pair of one rectangle
 * is a stop for the d-pad, and there is nothing to press here. */
void LetterTracer::drawRunProgress(Ui::Renderer& tft) {
    const Layout l = lay();
    const uint8_t n = set().count;
    for (uint8_t i = 0; i < n; ++i) {
        const int16_t x = static_cast<int16_t>(l.drawX + l.drawW * i / n);
        const int16_t w = static_cast<int16_t>(l.drawX + l.drawW * (i + 1) / n - x - 2);
        const uint16_t fill = i == entry() ? Ui::warning() : (written_ >> i & 1) != 0 ? Ui::success() : Ui::panel();
        tft.fillRect(x + 1, l.barY + 1, w - 2, BAR_H - 2, fill);
        tft.drawRect(x, l.barY, w, BAR_H, Ui::outline());
    }
}
