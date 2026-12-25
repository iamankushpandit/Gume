// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A line two pixels wide is one solid band on every panel (card 178).
 *
 * Trace's and Cursive's traced stroke and their arrows' shafts were two or
 * three lines a pixel apart. On a canvas stretched by a fraction a line stays
 * one panel pixel thick while the pixel between grows, so they came apart
 * with a gap down the middle. Renderer::drawWideLine() draws them now, and
 * this holds, for pieces of every length and direction, with and without the
 * line below:
 *
 *   - on a canvas-sized panel it is the lines it replaced, pixel for pixel;
 *   - on a stretched one it is solid: one run in every row and every column,
 *     lit all along its middle, and within a pixel of every pixel the
 *     old lines lit (they went from rounded ends, so they wander half a
 *     pixel either way of where the band is);
 *   - a stroke of several pieces meets itself at every joint;
 *   - it stays inside the box the tracer erases an arrow by
 *     (LetterTracer::arrowBox(), its ends and four pixels and two);
 *   - it takes no more of the panel's runs than the lines did, counted the
 *     way TFT_eSPI draws a line: one run per step across.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/wide_line_test.cpp -o /tmp/wide_line_test && /tmp/wide_line_test
 */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "ui/ScaledRenderer.h"

namespace {

int checks = 0, failures = 0;

void check(bool ok, int w, int h, const char* what, int x0, int y0, int x1, int y1, bool down) {
    ++checks;
    if (ok) return;
    ++failures;
    if (failures < 30) {
        std::printf("FAIL %dx%d: %s (%d,%d)-(%d,%d)%s\n", w, h, what, x0, y0, x1, y1,
                    down ? " down" : "");
    }
}

constexpr uint16_t INK = 0xFFFF;

/* A panel that keeps its pixels and counts its runs: a fast line is one, a
 * line is one per step across its long way, as TFT_eSPI draws it. */
class Panel final : public Ui::Renderer {
public:
    Panel(int w, int h) : w_(w), h_(h), px(static_cast<size_t>(w) * h, 0) {}
    int w_, h_;
    std::vector<uint16_t> px;
    long runs = 0;
    int outside = 0;

    void clear() { std::fill(px.begin(), px.end(), 0); runs = 0; }
    bool lit(int x, int y) const {
        return x >= 0 && y >= 0 && x < w_ && y < h_ && px[static_cast<size_t>(y) * w_ + x] != 0;
    }
    int16_t width() override { return static_cast<int16_t>(w_); }
    int16_t height() override { return static_cast<int16_t>(h_); }
    void fillScreen(uint16_t) override {}
    void fillRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t c) override {
        ++runs;
        for (int32_t i = 0; i < w; ++i) put(x + i, y, c);
    }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c) override {
        ++runs;
        for (int32_t i = 0; i < h; ++i) put(x, y + i, c);
    }
    void drawPixel(int32_t x, int32_t y, uint16_t c) override { ++runs; put(x, y, c); }
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) override {
        const bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
        if (steep) { std::swap(x0, y0); std::swap(x1, y1); }
        if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); }
        const int32_t dx = x1 - x0, dy = std::abs(y1 - y0), step = y0 < y1 ? 1 : -1;
        runs += dy + 1;
        int32_t err = dx >> 1;
        for (; x0 <= x1; ++x0) {
            if (steep) put(y0, x0, c); else put(x0, y0, c);
            err -= dy;
            if (err < 0) { y0 += step; err += dx; }
        }
    }
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void fillCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void setTextDatum(uint8_t) override {}
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    int16_t drawString(const char*, int32_t, int32_t, uint8_t) override { return 0; }
    int16_t textWidth(const char*, uint8_t) override { return 0; }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}

private:
    void put(int32_t x, int32_t y, uint16_t c) {
        if (x < 0 || y < 0 || x >= w_ || y >= h_) { ++outside; return; }
        px[static_cast<size_t>(y) * w_ + x] = c;
    }
};

/* Every row and every column of what is lit is one run. */
bool solid(const Panel& p) {
    for (int y = 0; y < p.h_; ++y) {
        int changes = 0;
        bool was = false;
        for (int x = 0; x <= p.w_; ++x) {
            const bool on = x < p.w_ && p.lit(x, y);
            if (on != was) ++changes;
            was = on;
        }
        if (changes > 2) return false;
    }
    for (int x = 0; x < p.w_; ++x) {
        int changes = 0;
        bool was = false;
        for (int y = 0; y <= p.h_; ++y) {
            const bool on = y < p.h_ && p.lit(x, y);
            if (on != was) ++changes;
            was = on;
        }
        if (changes > 2) return false;
    }
    return true;
}

struct Fit { float sx, sy, ox, oy; };

void onPanel(int w, int h, int& worstExtra, long& oldRuns, long& newRuns) {
    const int cw = GAME_CANVAS_WIDTH, ch = GAME_CANVAS_HEIGHT;
    Panel band(w, h), lines(w, h);
    Ui::ScaledRenderer b(band), l(lines);
    b.configure(static_cast<int16_t>(w), static_cast<int16_t>(h), static_cast<int16_t>(cw),
                static_cast<int16_t>(ch));
    l.configure(static_cast<int16_t>(w), static_cast<int16_t>(h), static_cast<int16_t>(cw),
                static_cast<int16_t>(ch));
    const bool whole = w == cw && h == ch;

    /* Where a canvas point lands on the panel: read off the renderer. */
    const float sx = b.imageScaleX(), sy = b.imageScaleY();
    const float ox = b.imageOriginX(), oy = b.imageOriginY();
    const float rs = std::min(sx, sy);

    for (int x0 : {60, 61}) for (int y0 : {80, 81})
    for (int ddx = -24; ddx <= 24; ddx += (std::abs(ddx) < 4 ? 1 : 5))
    for (int ddy = -24; ddy <= 24; ddy += (std::abs(ddy) < 4 ? 1 : 5))
    for (bool down : {false, true}) {
        const int x1 = x0 + ddx, y1 = y0 + ddy;
        band.clear();
        lines.clear();
        b.drawWideLine(x0, y0, x1, y1, down, INK);
        l.drawLine(x0, y0, x1, y1, INK);
        l.drawLine(x0 + 1, y0, x1 + 1, y1, INK);
        if (down) l.drawLine(x0, y0 + 1, x1, y1 + 1, INK);
        if (whole) {
            check(band.px == lines.px, w, h, "at 1:1 not the lines themselves", x0, y0, x1, y1, down);
            continue;
        }
        check(solid(band), w, h, "a row or a column of the band has a gap", x0, y0, x1, y1, down);
        bool covers = true, inBox = true, middle = true;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (lines.lit(x, y) && !band.lit(x, y) && !band.lit(x, y - 1) &&
                    !band.lit(x, y + 1) && !band.lit(x - 1, y) && !band.lit(x + 1, y)) {
                    covers = false;
                }
                if (!band.lit(x, y)) continue;
                /* LetterTracer::arrowBox(): the ends, and ARROW_HALF + 2. */
                const float cx = (x + 0.5f - ox) / sx, cy = (y + 0.5f - oy) / sy;
                if (cx < std::min(x0, x1) - 6 || cx > std::max(x0, x1) + 6 ||
                    cy < std::min(y0, y1) - 6 || cy > std::max(y0, y1) + 6) {
                    inBox = false;
                }
            }
        }
        /* The middle of the band, from the middle of one end's cells to the
         * other's: every panel pixel within most of a canvas pixel of it is
         * lit. */
        const float mx0 = ox + (x0 + 1.0f) * sx, my0 = oy + (y0 + (down ? 1.0f : 0.5f)) * sy;
        const float mx1 = ox + (x1 + 1.0f) * sx, my1 = oy + (y1 + (down ? 1.0f : 0.5f)) * sy;
        const float reach = 0.45f * rs;
        for (int y = static_cast<int>(std::min(my0, my1) - 3); y <= std::max(my0, my1) + 3; ++y) {
            for (int x = static_cast<int>(std::min(mx0, mx1) - 3); x <= std::max(mx0, mx1) + 3; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                const float dx = mx1 - mx0, dy = my1 - my0, len2 = dx * dx + dy * dy;
                float t = len2 > 0 ? ((px - mx0) * dx + (py - my0) * dy) / len2 : 0;
                t = std::max(0.0f, std::min(1.0f, t));
                const float ex = mx0 + dx * t - px, ey = my0 + dy * t - py;
                if (ex * ex + ey * ey <= reach * reach && !band.lit(x, y)) middle = false;
            }
        }
        check(covers, w, h, "a pixel the lines lit is not beside the band", x0, y0, x1, y1, down);
        check(middle, w, h, "the middle of the band is not all lit", x0, y0, x1, y1, down);
        check(inBox, w, h, "outside the arrow's box", x0, y0, x1, y1, down);
        check(band.outside == 0, w, h, "off the panel", x0, y0, x1, y1, down);
        oldRuns += lines.runs;
        newRuns += band.runs;
        worstExtra = std::max(worstExtra, static_cast<int>(band.runs - lines.runs));
        check(band.runs <= lines.runs, w, h, "more runs than the lines", x0, y0, x1, y1, down);
    }

    /* A traced stroke: pieces from dot to dot, as drawAllDots() draws them.
     * Joined, it is one band with no notch at any joint. */
    if (!whole) {
        const int dots[][2] = {{40, 120}, {52, 104}, {70, 96}, {88, 100}, {100, 116},
                               {104, 136}, {98, 154}, {84, 166}, {66, 168}, {60, 160}};
        band.clear();
        for (size_t i = 0; i + 1 < sizeof(dots) / sizeof(dots[0]); ++i) {
            b.drawWideLine(dots[i][0], dots[i][1], dots[i + 1][0], dots[i + 1][1], false, INK);
        }
        for (size_t i = 1; i + 1 < sizeof(dots) / sizeof(dots[0]); ++i) {
            /* The joint's own cells, the dot and the one beside it. */
            bool met = true;
            for (int cx = dots[i][0]; cx <= dots[i][0] + 1; ++cx) {
                const int x = static_cast<int>(std::floor(ox + (cx + 0.5f) * sx));
                const int y = static_cast<int>(std::floor(oy + (dots[i][1] + 0.5f) * sy));
                if (!band.lit(x, y)) met = false;
            }
            check(met, w, h, "a joint is not covered", dots[i][0], dots[i][1], dots[i][0], dots[i][1],
                  false);
        }
    }
}

}  // namespace

int main() {
    long oldRuns = 0, newRuns = 0;
    int worst = -1000;
    const int panels[][2] = {{320, 240}, {480, 320}, {512, 384}, {640, 360}, {640, 480},
                             {800, 480}, {1024, 600}, {400, 300}};
    for (const auto& p : panels) onPanel(p[0], p[1], worst, oldRuns, newRuns);
    std::printf("wide_line: runs on stretched panels %ld as lines, %ld as bands; worst piece %+d\n",
                oldRuns, newRuns, worst);
    std::printf("wide_line: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
