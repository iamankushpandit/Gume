// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* A small panel for a host test: every primitive of Ui::Renderer a header
 * sign is drawn with, putting down the pixels TFT_eSPI 2.5.43 puts down. The
 * loops are its own (drawCircle and the rounded corners included), because
 * what is measured is which pixels are lit, and a circle of another library
 * is another circle.
 *
 * `smooth` plays a platform that draws its own strokes (ui/PanelArt.h): it
 * takes drawCapsulesArt() and keeps the box each stroke fills, in fractions
 * of a pixel, instead of lighting anything. */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "ui/Renderer.h"

class PanelPixels final : public Ui::Renderer {
public:
    struct Stroke { float x0, y0, x1, y1; uint16_t colour; };

    PanelPixels(int16_t w, int16_t h, uint16_t ground) : w_(w), h_(h), px_(static_cast<size_t>(w) * h, ground) {}

    bool smooth = false;
    std::vector<Stroke> strokes;
    int outside = 0;   // pixels asked for off the panel

    uint16_t at(int x, int y) const { return px_[static_cast<size_t>(y) * w_ + x]; }

    int16_t width() override { return w_; }
    int16_t height() override { return h_; }
    void fillScreen(uint16_t c) override { std::fill(px_.begin(), px_.end(), c); }
    void drawPixel(int32_t x, int32_t y, uint16_t c) override {
        if (x < 0 || y < 0 || x >= w_ || y >= h_) { ++outside; return; }
        px_[static_cast<size_t>(y) * w_ + x] = c;
    }
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t c) override {
        for (int32_t i = 0; i < w; ++i) drawPixel(x + i, y, c);
    }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c) override {
        for (int32_t i = 0; i < h; ++i) drawPixel(x, y + i, c);
    }
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override {
        for (int32_t j = 0; j < h; ++j) drawFastHLine(x, y + j, w, c);
    }
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override {
        drawFastHLine(x, y, w, c);
        drawFastHLine(x, y + h - 1, w, c);
        drawFastVLine(x, y, h, c);
        drawFastVLine(x + w - 1, y, h, c);
    }
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c) override {
        fillRect(x, y + r, w, h - r - r, c);
        cornerFill(x + r, y + h - r - 1, r, true, w - r - r - 1, c);
        cornerFill(x + r, y + r, r, false, w - r - r - 1, c);
    }
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c) override {
        drawFastHLine(x + r, y, w - r - r, c);
        drawFastHLine(x + r, y + h - 1, w - r - r, c);
        drawFastVLine(x, y + r, h - r - r, c);
        drawFastVLine(x + w - 1, y + r, h - r - r, c);
        corners(x + r, y + r, x + w - r - 1, y + h - r - 1, r, c);
    }
    void drawCircle(int32_t x, int32_t y, int32_t r, uint16_t c) override {
        if (r > 0) corners(x, y, x, y, r, c);
    }
    void fillCircle(int32_t x0, int32_t y0, int32_t r, uint16_t c) override {
        int32_t x = 0, dx = 1, dy = r + r, p = -(r >> 1);
        drawFastHLine(x0 - r, y0, dy + 1, c);
        while (x < r) {
            if (p >= 0) {
                drawFastHLine(x0 - x, y0 + r, dx, c);
                drawFastHLine(x0 - x, y0 - r, dx, c);
                dy -= 2; p -= dy; r--;
            }
            dx += 2; p += dx; x++;
            drawFastHLine(x0 - r, y0 + x, dy + 1, c);
            drawFastHLine(x0 - r, y0 - x, dy + 1, c);
        }
    }
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) override {
        const bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
        if (steep) { std::swap(x0, y0); std::swap(x1, y1); }
        if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); }
        const int32_t dx = x1 - x0, dy = std::abs(y1 - y0), step = y0 < y1 ? 1 : -1;
        int32_t err = dx >> 1;
        for (; x0 <= x1; ++x0) {
            if (steep) drawPixel(y0, x0, c); else drawPixel(x0, y0, c);
            err -= dy;
            if (err < 0) { y0 += step; err += dx; }
        }
    }
    void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t c) override {
        drawLine(x0, y0, x1, y1, c);
        drawLine(x1, y1, x2, y2, c);
        drawLine(x2, y2, x0, y0, c);
    }
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t c) override {
        if (y0 > y1) { std::swap(y0, y1); std::swap(x0, x1); }
        if (y1 > y2) { std::swap(y2, y1); std::swap(x2, x1); }
        if (y0 > y1) { std::swap(y0, y1); std::swap(x0, x1); }
        auto row = [&](int32_t a, int32_t b, int32_t y) {
            if (a > b) std::swap(a, b);
            drawFastHLine(a, y, b - a + 1, c);
        };
        if (y0 == y2) { row(std::min({x0, x1, x2}), std::max({x0, x1, x2}), y0); return; }
        const int32_t dx01 = x1 - x0, dy01 = y1 - y0, dx02 = x2 - x0, dy02 = y2 - y0, dx12 = x2 - x1, dy12 = y2 - y1;
        int32_t sa = 0, sb = 0, y = y0;
        const int32_t last = y1 == y2 ? y1 : y1 - 1;
        for (; y <= last; ++y, sa += dx01, sb += dx02) row(x0 + sa / dy01, x0 + sb / dy02, y);
        sa = dx12 * (y - y1);
        sb = dx02 * (y - y0);
        for (; y <= y2; ++y, sa += dx12, sb += dx02) row(x1 + sa / dy12, x0 + sb / dy02, y);
    }
    bool drawCapsulesArt(const float* p, uint16_t count, uint16_t colour) override {
        if (!smooth) return false;
        for (uint16_t i = 0; i < count; ++i, p += 5) {
            strokes.push_back({std::min(p[0], p[2]) - p[4], std::min(p[1], p[3]) - p[4],
                               std::max(p[0], p[2]) + p[4], std::max(p[1], p[3]) + p[4], colour});
        }
        return true;
    }

    /* Text is the console's font 1, whose letters are 5 by 7 in a cell of 6
     * by 8: a box of that size stands for it. */
    void setTextDatum(uint8_t d) override { datum_ = d; }
    void setTextColor(uint16_t c) override { ink_ = c; }
    void setTextColor(uint16_t c, uint16_t, bool) override { ink_ = c; }
    void setTextSize(uint8_t) override {}
    int16_t textWidth(const char* text, uint8_t) override {
        int16_t n = 0;
        while (text[n]) ++n;
        return static_cast<int16_t>(n * 6);
    }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font) override {
        const int16_t w = textWidth(text, font);
        if (datum_ == ML_DATUM) y -= 4;
        if (datum_ == TC_DATUM) x -= w / 2;
        for (int16_t i = 0; i < w; i = static_cast<int16_t>(i + 6)) fillRect(x + i, y, 5, 7, ink_);
        return w;
    }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}

private:
    void cornerFill(int32_t x0, int32_t y0, int32_t r, bool below, int32_t delta, uint16_t c) {
        int32_t f = 1 - r, ddx = 1, ddy = -r - r, y = 0;
        const int32_t side = below ? 1 : -1;
        delta++;
        while (y < r) {
            if (f >= 0) {
                drawFastHLine(x0 - y, y0 + side * r, y + y + delta, c);
                r--; ddy += 2; f += ddy;
            }
            y++; ddx += 2; f += ddx;
            drawFastHLine(x0 - r, y0 + side * y, r + r + delta, c);
        }
    }
    /* The four quarters of a ring, each about its own centre. */
    void corners(int32_t lx, int32_t ty, int32_t rx, int32_t by, int32_t r, uint16_t c) {
        int32_t f = 1 - r, ddx = 1, ddy = -2 * r, x = 0;
        auto put = [&](int32_t a, int32_t b) {
            drawPixel(lx - a, ty - b, c); drawPixel(rx + a, ty - b, c);
            drawPixel(lx - a, by + b, c); drawPixel(rx + a, by + b, c);
        };
        put(0, r); put(r, 0);
        while (x < r) {
            if (f >= 0) { r--; ddy += 2; f += ddy; }
            x++; ddx += 2; f += ddx;
            if (x > r) break;
            put(x, r); put(r, x);
        }
    }

    int16_t w_, h_;
    std::vector<uint16_t> px_;
    uint8_t datum_ = TL_DATUM;
    uint16_t ink_ = 0xFFFF;
};
