// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A filled picture has no gaps in it on any panel (issue 172).
 *
 * Human Body's figure, Coin Flip's coin, Mancala's hollows and Microku's box
 * lines are drawn a row or a column at a time with Renderer::fillCells(). Drawn
 * with drawFastHLine(), which is one panel pixel high at any scale, the
 * figure had a blank row every few on the 4-inch board. This draws a solid
 * block cell row by cell row, column by column and as a mask, through
 * ScaledRenderer on panels of several shapes, and holds every panel pixel:
 *
 *   - the block is solid, from its first edge to its last, and nothing is
 *     drawn outside it;
 *   - on a canvas-sized panel it is what drawFastHLine() draws, pixel for
 *     pixel, and it is never a fill, which the d-pad's selector would take
 *     for part of a control;
 *   - a pie's wedges and spokes (Percent, Fractions) end on its circle's rim
 *     (issue 173);
 *   - a shape Shape Arith takes away leaves nothing behind, wherever it stood
 *     (issue 436).
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/filled_picture_test.cpp -o /tmp/filled_picture_test && /tmp/filled_picture_test
 */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "games/ShapeArithQuiz.h"
#include "ui/ScaledRenderer.h"

namespace {

int checks = 0, failures = 0;

void check(bool ok, int w, int h, const char* what) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAIL %dx%d: %s\n", w, h, what);
}

/* A panel that keeps its pixels, and counts what came as a fill. */
class Panel final : public Ui::Renderer {
public:
    Panel(int w, int h) : w_(w), h_(h), px(static_cast<size_t>(w) * h, 0) {}
    int16_t width() override { return static_cast<int16_t>(w_); }
    int16_t height() override { return static_cast<int16_t>(h_); }
    void fillScreen(uint16_t) override {}
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override {
        ++fills;
        for (int32_t j = 0; j < h; ++j) drawFastHLine(x, y + j, w, c);
    }
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t c) override {
        for (int32_t i = 0; i < w; ++i) drawPixel(x + i, y, c);
    }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c) override {
        for (int32_t i = 0; i < h; ++i) drawPixel(x, y + i, c);
    }
    void drawPixel(int32_t x, int32_t y, uint16_t c) override {
        if (x < 0 || y < 0 || x >= w_ || y >= h_) { ++outside; return; }
        px[static_cast<size_t>(y) * w_ + x] = c;
    }
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void fillCircle(int32_t, int32_t, int32_t r, uint16_t) override { radius = r; }
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    /* The whole box of its corners, both ends in it: no triangle is more. */
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t c) override {
        const int32_t left = std::min({x0, x1, x2}), right = std::max({x0, x1, x2});
        for (int32_t y = std::min({y0, y1, y2}); y <= std::max({y0, y1, y2}); ++y) {
            drawFastHLine(left, y, right - left + 1, c);
        }
    }
    void setTextDatum(uint8_t) override {}
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    int16_t textWidth(const char*, uint8_t) override { return 0; }
    int16_t drawString(const char*, int32_t, int32_t, uint8_t) override { return 0; }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}

private:
    int w_, h_;

public:
    std::vector<uint16_t> px;
    int fills = 0, outside = 0, radius = 0;
};

constexpr int BX = 7, BY = 34, BW = 24, BH = 61;    // canvas cells
constexpr uint16_t INK = 0xFFFF;

/* The panel pixels the block covers: every edge lands where the canvas
 * rounds it to, and the middle of a whole-scale canvas is centred. */
std::vector<uint16_t> solid(int w, int h, int cw, int ch) {
    const int whole = std::min(w / cw, h / ch);
    const float sx = whole >= 2 ? whole : static_cast<float>(w) / cw;
    const float sy = whole >= 2 ? whole : static_cast<float>(h) / ch;
    const long ox = whole >= 2 ? (w - cw * whole) / 2 : 0, oy = whole >= 2 ? (h - ch * whole) / 2 : 0;
    std::vector<uint16_t> out(static_cast<size_t>(w) * h, 0);
    for (long y = oy + std::lround(BY * sy); y < oy + std::lround((BY + BH) * sy); ++y) {
        for (long x = ox + std::lround(BX * sx); x < ox + std::lround((BX + BW) * sx); ++x) {
            out[static_cast<size_t>(y) * w + x] = INK;
        }
    }
    return out;
}

void onPanel(int w, int h) {
    const int cw = h > w ? GAME_CANVAS_HEIGHT : GAME_CANVAS_WIDTH;
    const int ch = h > w ? GAME_CANVAS_WIDTH : GAME_CANVAS_HEIGHT;
    const std::vector<uint16_t> want = solid(w, h, cw, ch);

    Panel rows(w, h), columns(w, h), mask(w, h);
    Ui::ScaledRenderer r(rows), c(columns), m(mask);
    for (Ui::ScaledRenderer* s : {&r, &c, &m}) {
        s->configure(static_cast<int16_t>(w), static_cast<int16_t>(h), static_cast<int16_t>(cw),
                     static_cast<int16_t>(ch));
    }
    /* Each row in two runs, so the join down the middle is held as well. */
    for (int y = 0; y < BH; ++y) {
        r.fillCells(BX, BY + y, 11, 1, INK);
        r.fillCells(BX + 11, BY + y, BW - 11, 1, INK);
    }
    for (int x = 0; x < BW; ++x) c.fillCells(BX + x, BY, 1, BH, INK);
    const std::vector<uint8_t> bits(static_cast<size_t>(BW / 8) * BH, 0xFF);
    m.drawMask(BX, BY, bits.data(), BW, BH, BW / 8, INK);

    check(rows.px == want, w, h, "rows of cells are not one solid block");
    check(columns.px == want, w, h, "columns of cells are not one solid block");
    check(mask.px == want, w, h, "a mask is not one solid block");
    check(rows.fills + columns.fills + mask.fills == 0, w, h, "drawn as a fill");
    check(rows.outside + columns.outside + mask.outside == 0, w, h, "drawn off the panel");
    /* A pie's points, worked out in canvas units, land on the circle its
     * radius is drawn at: the same distance across and down on the panel. */
    constexpr int R = 62;
    const float across = r.rimX(R) * r.imageScaleX(), down = r.rimY(R) * r.imageScaleY();
    r.fillCircle(0, 0, R, INK);
    check(std::fabs(across - down) < 0.01f && std::fabs(across - rows.radius) <= 0.5f, w, h,
          "a pie's wedges and spokes miss the rim");
    /* Every place on the canvas, in both sizes of shape, drawn as
     * ShapeArithQuiz::drawShape() draws its triangle: a pixel larger. */
    Panel taken(w, h);
    Ui::ScaledRenderer t(taken);
    t.configure(static_cast<int16_t>(w), static_cast<int16_t>(h), static_cast<int16_t>(cw),
                static_cast<int16_t>(ch));
    int left = 0;
    for (int radius : {9, 10, 13}) {
        for (int at = radius + 2; at < 200; ++at) {
            const int far = radius + 1;
            t.fillTriangle(at, at - far, at - far, at + far, at + far, at + far, INK);
            ShapeArithQuiz::eraseShape(t, static_cast<int16_t>(at), static_cast<int16_t>(at),
                                       static_cast<int16_t>(radius), 0);
            for (uint16_t& p : taken.px) {
                if (p != 0) ++left;
                p = 0;
            }
        }
    }
    check(left == 0, w, h, "a shape taken away leaves part of itself");
    if (w == cw && h == ch) {
        Panel lines(w, h);
        for (int y = 0; y < BH; ++y) lines.drawFastHLine(BX, BY + y, BW, INK);
        check(rows.px == lines.px, w, h, "a canvas-sized panel changed");
    }
}

}   // namespace

int main() {
    const int panels[][2] = {{320, 240}, {480, 320}, {341, 256}, {426, 240}, {512, 384},
                             {640, 360}, {640, 480}, {1280, 720}};
    for (const auto& p : panels) {
        onPanel(p[0], p[1]);
        onPanel(p[1], p[0]);
    }
    std::printf("%s: %d checks, %d failed\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
