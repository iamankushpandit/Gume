// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <math.h>

#include "BoardConfig.h"
#include "ui/Renderer.h"
#include "ui/Type.h"

namespace Ui {

/* Wraps another Renderer and stretches shape/layout coordinates from the fixed
 * game canvas (GAME_CANVAS_WIDTH x GAME_CANVAS_HEIGHT) onto a physically
 * bigger panel. It is computed from the panel's actual size rather than from
 * any one board, so a future board with yet another resolution gets the same
 * treatment without touching this file.
 *
 * This exists because the playable games are authored against a fixed canvas
 * and position everything by arithmetic on it -- see BoardConfig.h, where that
 * canvas is stated rather than derived. Scaling here is what lets a bigger
 * panel fill its screen without every game learning a second layout.
 *
 * Two things deliberately do NOT scale:
 *
 * - Images (setAddrWindow's w/h, pushPixels' pixel data) stay native size.
 *   Only the address window's origin moves, so a flag keeps its real pixel
 *   dimensions but lands in the same relative spot on the bigger screen.
 * - Text renders at a whole-number size (TFT_eSPI's font renderer has no
 *   arbitrary-scale option); only its position moves with everything else.
 *   Where the platform draws its letters from a typeface (zoomsText()), a
 *   fractional fill grows the text by the smaller of the two scales, which
 *   fits wherever 1x fitted, since every box grew by at least that much --
 *   or by the share of it the platform gives that type role (typeZoom(),
 *   ui/TypeZoom.h): less for the larger sizes on an Android tablet, so a
 *   quiz's sizes stay one family. Never below the whole size.
 *
 * On a panel that is exactly the canvas size, scaleX_ and scaleY_ are both 1.0
 * and textScale_ is 1, so every method here is a value-preserving passthrough
 * and this class changes nothing.
 *
 * On a panel at least twice the canvas both ways, configure() picks a whole
 * scale instead, centres the canvas, and draws text at that whole size too --
 * see configure(). */
class ScaledRenderer final : public Renderer {
public:
    using Renderer::drawString;
    using Renderer::textWidth;

    /* Constructed at scale 1.0 -- a no-op -- so it is safe to build before
     * Board::begin() has run; call configure() once the panel size is known. */
    explicit ScaledRenderer(Renderer& inner, uint8_t textScale = 1)
        : inner_(inner), textScale_(textScale) {}

    /* Fit the canvas to a panel of this size.
     *
     * A panel at least twice the canvas both ways gets the largest WHOLE
     * scale that fits, the same on both axes, centred, with text drawn at
     * that same whole size: the 320x240 picture exactly, every pixel made a
     * square block. That is the PC build's and the Linux handhelds' case --
     * 640x480 is 2x with nothing left over, 1280x720 is 3x with a border --
     * and a whole scale is what keeps 1px lines and the 5x7 font crisp.
     *
     * Under twice the canvas a whole scale would be 1x and leave a third of
     * the panel empty, so such a panel keeps the fractional fill the 4-inch
     * board (480x320) has always had: each axis stretched to the edge, text
     * at 1x. A canvas-sized panel is scale 1 and a passthrough either way. */
    /* The canvas is the landscape one unless a portrait game asks for its
     * turned twin (GAME_CANVAS_HEIGHT x GAME_CANVAS_WIDTH): a game that plays
     * in portrait is authored against exactly two shapes, and this fits
     * whichever is up to the panel as it is turned now. */
    void configure(int16_t physicalWidth, int16_t physicalHeight,
                   int16_t canvasWidth = GAME_CANVAS_WIDTH,
                   int16_t canvasHeight = GAME_CANVAS_HEIGHT) {
        canvasW_ = canvasWidth;
        canvasH_ = canvasHeight;
        const int whole = physicalWidth / canvasW_ < physicalHeight / canvasH_
                              ? physicalWidth / canvasW_
                              : physicalHeight / canvasH_;
        if (whole >= 2) {
            scaleX_ = scaleY_ = static_cast<float>(whole);
            offsetX_ = (physicalWidth - canvasW_ * whole) / 2;
            offsetY_ = (physicalHeight - canvasH_ * whole) / 2;
            textScale_ = static_cast<uint8_t>(whole);
            textZoom_ = 1000;
            spanX_ = canvasW_ * whole;
            spanY_ = canvasH_ * whole;
            return;
        }
        scaleX_ = static_cast<float>(physicalWidth) / canvasW_;
        scaleY_ = static_cast<float>(physicalHeight) / canvasH_;
        textScale_ = 1;
        const float least = scaleX_ < scaleY_ ? scaleX_ : scaleY_;
        textZoom_ = inner_.zoomsText() && least > 1.0f ? static_cast<uint16_t>(1000.0f * least)
                                                       : 1000;
        offsetX_ = 0;
        offsetY_ = 0;
        spanX_ = physicalWidth;
        spanY_ = physicalHeight;
    }

    /* A press on the panel, in canvas coordinates: the inverse of sx()/sy(),
     * clamped to the canvas so a press on the border around a centred canvas
     * lands on its edge rather than at a coordinate no game expects.
     *
     * Multiplied by canvas over span rather than divided by the scale: that
     * is the arithmetic the runtime always used, and a float scale such as
     * 4/3 rounds a press on a .5 boundary the other way. */
    int16_t toCanvasX(int16_t physicalX) const {
        return toCanvas(physicalX - offsetX_, canvasW_, spanX_);
    }
    int16_t toCanvasY(int16_t physicalY) const {
        return toCanvas(physicalY - offsetY_, canvasH_, spanY_);
    }

    /* Scale directly, for callers that are not stretching the game canvas.
     *
     * The launcher icons use this. They are vector art with their geometry
     * written inline across thirty-odd cases, so there is no size argument to
     * pass and adding one would mean editing every icon. Drawing them through
     * a renderer scaled by s, with the centre point divided by s, scales the
     * art about that centre and leaves the icon code untouched. */
    void setScale(float x, float y) {
        scaleX_ = x;
        scaleY_ = y;
    }

    // Games only ever know about the fixed logical canvas.
    int16_t width() override { return canvasW_; }
    int16_t height() override { return canvasH_; }

    void fillScreen(uint16_t color) override { inner_.fillScreen(color); }
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) override {
        inner_.fillRect(sx(x), sy(y), sw(w), sh(h), color);
    }
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) override {
        inner_.drawRect(sx(x), sy(y), sw(w), sh(h), color);
    }
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h,
                       int32_t radius, uint16_t color) override {
        inner_.fillRoundRect(sx(x), sy(y), sw(w), sh(h), sr(radius), color);
    }
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h,
                       int32_t radius, uint16_t color) override {
        inner_.drawRoundRect(sx(x), sy(y), sw(w), sh(h), sr(radius), color);
    }
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t color) override {
        inner_.drawFastHLine(sx(x), sy(y), sw(w), color);
    }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t color) override {
        inner_.drawFastVLine(sx(x), sy(y), sh(h), color);
    }
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                  uint16_t color) override {
        inner_.drawLine(sx(x0), sy(y0), sx(x1), sy(y1), color);
    }
    /* A logical pixel is the block from its own edge to the next one's, so
     * neighbouring pixels meet with no gap at any scale. It was one physical
     * pixel at the scaled position: on a 3x tablet a digit drawn a pixel at
     * a time came out as a sprinkle of specks (Mirabble's tile values). */
    void drawPixel(int32_t x, int32_t y, uint16_t color) override {
        const int32_t x0 = sx(x);
        const int32_t y0 = sy(y);
        const int32_t w = sx(x + 1) - x0;
        const int32_t h = sy(y + 1) - y0;
        if (w <= 1 && h <= 1) {
            inner_.drawPixel(x0, y0, color);
        } else {
            inner_.fillRect(x0, y0, w > 0 ? w : 1, h > 0 ? h : 1, color);
        }
    }
    void drawCircle(int32_t x, int32_t y, int32_t radius, uint16_t color) override {
        inner_.drawCircle(sx(x), sy(y), sr(radius), color);
    }
    /* Radii go through sr(), the averaged scale, so a circle stays a circle
     * rather than becoming an ellipse. fillTriangle scales x and y
     * independently, so the games' pie-slice fills -- which pass the same
     * logical radius to both -- only line up with their enclosing circle
     * because this uses sr() too. Changing one without the other detaches
     * every wedge from its circle. */
    void fillCircle(int32_t x, int32_t y, int32_t radius, uint16_t color) override {
        inner_.fillCircle(sx(x), sy(y), sr(radius), color);
    }
    void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                      int32_t x2, int32_t y2, uint16_t color) override {
        inner_.drawTriangle(sx(x0), sy(y0), sx(x1), sy(y1), sx(x2), sy(y2), color);
    }
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                      int32_t x2, int32_t y2, uint16_t color) override {
        inner_.fillTriangle(sx(x0), sy(y0), sx(x1), sy(y1), sx(x2), sy(y2), color);
    }

    /* Round-ended strokes (ClockArt's figures -- Money's currency signs) on a
     * scaled canvas: handed to the panel in ITS coordinates, so a platform
     * that draws finer than a pixel (PanelArt::drawCapsules) draws them at
     * the panel's own resolution. Where it declines -- a board -- they are
     * filled here in panel pixels. Left to ClockArt, the shape was filled a
     * canvas pixel at a time, and at a fractional scale those are one-pixel
     * lines and dots with gaps between: the signs came out as speckle. */
    bool drawCapsulesArt(const float* p, uint16_t count, uint16_t colour) override {
        /* At 1:1 the canvas pixel is the panel's: ClockArt's own fill, which
         * blends the edges into what is behind them, is the better one. */
        if (scaleX_ == 1.0f && scaleY_ == 1.0f && offsetX_ == 0 && offsetY_ == 0) {
            return inner_.drawCapsulesArt(p, count, colour);
        }
        static float scaled[CAPSULE_CHUNK * 5];   // static, not stack: 2 KB
        const float rs = scaleX_ < scaleY_ ? scaleX_ : scaleY_;
        for (uint16_t start = 0; start < count; start = static_cast<uint16_t>(start + CAPSULE_CHUNK)) {
            const uint16_t n = static_cast<uint16_t>(count - start < CAPSULE_CHUNK ? count - start : CAPSULE_CHUNK);
            for (uint16_t i = 0; i < n; ++i) {
                const float* q = p + (start + i) * 5;
                float* o = scaled + i * 5;
                o[0] = offsetX_ + q[0] * scaleX_;
                o[1] = offsetY_ + q[1] * scaleY_;
                o[2] = offsetX_ + q[2] * scaleX_;
                o[3] = offsetY_ + q[3] * scaleY_;
                o[4] = q[4] * rs;
            }
            if (!inner_.drawCapsulesArt(scaled, n, colour)) {
                fillCapsules(scaled, n, colour);
            }
        }
        return true;
    }

    /* A generated picture (a chess piece, Human Body's figure), moved and
     * sized into the panel's pixels like the mark. Where the panel declines
     * -- a board -- the caller draws its mask through this canvas as before. */
    bool drawPictureArt(uint8_t picture, float x, float y, float w, float h, float grow,
                        uint16_t colour) override {
        const float rs = scaleX_ < scaleY_ ? scaleX_ : scaleY_;
        return inner_.drawPictureArt(picture, offsetX_ + x * scaleX_, offsetY_ + y * scaleY_,
                                     w * scaleX_, h * scaleY_, grow * rs, colour);
    }

    /* The product mark on a scaled canvas (a game's splash). Offered to the
     * panel first, moved and sized into ITS pixels, so a platform that draws
     * the mark from its artwork (PanelArt::drawLogo) draws it at the size it
     * appears: left to the mask, the footer's wordmark was blocks 1.6 or 3.2
     * panel pixels square on a tablet, the coarsest thing on the screen.
     * Where the panel declines -- a board -- it is drawn as its mask's runs,
     * each covering from where its edge lands to where the next one does: as
     * one-pixel drawFastHLine()s, Ui::drawLogo()'s own fallback, a scale of
     * 1.5 left every third row of the panel blank and the mark came out
     * striped. Edges rather than sizes, so neighbouring runs meet exactly. */
    bool drawLogoArt(uint8_t which, float x0, float y0, float zoom, const uint8_t* bits,
                     int16_t width, int16_t height, int16_t stride, uint16_t colour) override {
        if (bits == nullptr) {
            return false;
        }
        const float rs = scaleX_ < scaleY_ ? scaleX_ : scaleY_;
        /* A canvas filled wider than it is tall leaves the artwork narrower
         * than its box. It sits at the box's right, against the trade mark
         * sign that follows it: at the left the sign floated a letter away. */
        const float left = offsetX_ + x0 * scaleX_ + width * zoom * (scaleX_ - rs);
        if (inner_.drawLogoArt(which, left, offsetY_ + y0 * scaleY_, zoom * rs,
                               bits, width, height, stride, colour)) {
            return true;
        }
        /* A zoomed mark is the outer canvas's to draw, through this one. */
        if (zoom != 1.0f) {
            return false;
        }
        drawMask(static_cast<int16_t>(x0), static_cast<int16_t>(y0), bits, width, height, stride,
                 colour);
        return true;
    }
    /* Placed like everything else here; sized like the mark, or -- for a
     * sign in a line of text -- like that text, at the whole textScale_. */
    bool drawLettersArt(const char* utf8, float x, float capTop, float capH, uint16_t colour,
                        bool asText = false) override {
        const float rs = asText ? textScale_ * (zoomFor(Ui::Type::Caption) / 1000.0f)
                                : (scaleX_ < scaleY_ ? scaleX_ : scaleY_);
        return inner_.drawLettersArt(utf8, offsetX_ + x * scaleX_, offsetY_ + capTop * scaleY_,
                                     capH * rs, colour, asText);
    }
    void drawMask(int16_t x0, int16_t y0, const uint8_t* bits, int16_t width, int16_t height,
                  int16_t stride, uint16_t colour) override {
        for (int16_t y = 0; y < height; ++y) {
            const uint8_t* row = bits + y * stride;
            const int32_t top = sy(y0 + y);
            const int32_t rows = sy(y0 + y + 1) - top;
            if (rows <= 0) {
                continue;
            }
            int16_t start = -1;
            for (int16_t x = 0; x <= width; ++x) {
                const bool on = x < width && ((row[x >> 3] >> (7 - (x & 7))) & 1u) != 0;
                if (on && start < 0) {
                    start = x;
                } else if (!on && start >= 0) {
                    const int32_t left = sx(x0 + start);
                    inner_.fillRect(left, top, sx(x0 + x) - left, rows, colour);
                    start = -1;
                }
            }
        }
    }

    void setTextDatum(uint8_t datum) override { inner_.setTextDatum(datum); }
    void setTextColor(uint16_t fg) override { inner_.setTextColor(fg); }
    void setTextColor(uint16_t fg, uint16_t bg, bool bgFill = false) override {
        inner_.setTextColor(fg, bg, bgFill);
    }
    void setTextSize(uint8_t size) override { inner_.setTextSize(size); }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font = 2) override {
        inner_.setTextSize(textScale_);
        const uint16_t zoom = zoomFor(font);
        if (zoom == 1000) return inner_.drawString(text, sx(x), sy(y), font);
        inner_.setTextZoom(zoom);
        const int16_t right = inner_.drawString(text, sx(x), sy(y), font);
        inner_.setTextZoom(1000);
        return right;
    }
    /* In canvas units: drawn at a whole scale, or zoomed, text is that many
     * times wider on the panel than the game measures it. Both are 1 on a
     * canvas-sized panel, so this divides by nothing there. */
    int16_t textWidth(const char* text, uint8_t font = 2) override {
        inner_.setTextSize(textScale_);
        const uint16_t zoom = zoomFor(font);
        if (zoom == 1000) return static_cast<int16_t>(inner_.textWidth(text, font) / textScale_);
        inner_.setTextZoom(zoom);
        const int32_t w = inner_.textWidth(text, font);
        inner_.setTextZoom(1000);
        return static_cast<int16_t>(w * 1000 / zoom / textScale_);
    }

    void setViewport(int32_t x, int32_t y, int32_t w, int32_t h,
                     bool vpDatum = true) override {
        inner_.setViewport(sx(x), sy(y), sw(w), sh(h), vpDatum);
    }
    void resetViewport() override { inner_.resetViewport(); }

    void startWrite() override { inner_.startWrite(); }
    void endWrite() override { inner_.endWrite(); }
    /* Only the origin moves; w/h stay native pixel dimensions.
     *
     * Nothing in the firmware should reach this while scaling is active, and
     * that is deliberate. A blit is one scanline per call, so a fractional row
     * pitch makes consecutive rows overlap and gap and the image tears into
     * bands. Ui.cpp's image helpers therefore compute a physical destination
     * once and write through physicalRenderer(), which keeps rows 1:1 and
     * centres the artwork properly -- see physicalImageOrigin() there. This
     * override remains only so the interface is honoured. */
    void setAddrWindow(int32_t x, int32_t y, int32_t w, int32_t h) override {
        inner_.setAddrWindow(sx(x), sy(y), w, h);
    }
    bool getSwapBytes() override { return inner_.getSwapBytes(); }
    void setSwapBytes(bool swap) override { inner_.setSwapBytes(swap); }
    void pushPixels(uint16_t* data, uint32_t len) override { inner_.pushPixels(data, len); }

    float imageScale() const override { return (scaleX_ + scaleY_) * 0.5f; }
    float imageScaleX() const override { return scaleX_; }
    float imageScaleY() const override { return scaleY_; }
    float imageOriginX() const override { return static_cast<float>(offsetX_); }
    float imageOriginY() const override { return static_cast<float>(offsetY_); }
    Renderer* physicalRenderer() override { return &inner_; }

private:
    static constexpr uint16_t CAPSULE_CHUNK = 96;

    /* Every panel pixel in the strokes' box that lies inside one of them, as
     * runs. Pieces are in panel coordinates: two ends and a radius. */
    void fillCapsules(const float* q, uint16_t n, uint16_t colour) {
        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
        for (uint16_t i = 0; i < n; ++i) {
            const float* s = q + i * 5;
            minX = fminf(minX, fminf(s[0], s[2]) - s[4]);
            maxX = fmaxf(maxX, fmaxf(s[0], s[2]) + s[4]);
            minY = fminf(minY, fminf(s[1], s[3]) - s[4]);
            maxY = fmaxf(maxY, fmaxf(s[1], s[3]) + s[4]);
        }
        const int32_t x0 = static_cast<int32_t>(floorf(minX)), x1 = static_cast<int32_t>(ceilf(maxX));
        const int32_t y0 = static_cast<int32_t>(floorf(minY)), y1 = static_cast<int32_t>(ceilf(maxY));
        for (int32_t y = y0; y <= y1; ++y) {
            const float cy = y + 0.5f;
            int32_t run = -1;
            for (int32_t x = x0; x <= x1 + 1; ++x) {
                bool in = false;
                if (x <= x1) {
                    const float cx = x + 0.5f;
                    for (uint16_t i = 0; i < n && !in; ++i) {
                        const float* s = q + i * 5;
                        const float dx = s[2] - s[0], dy = s[3] - s[1];
                        const float len2 = dx * dx + dy * dy;
                        float t = len2 > 0.0f ? ((cx - s[0]) * dx + (cy - s[1]) * dy) / len2 : 0.0f;
                        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
                        const float ex = s[0] + dx * t - cx, ey = s[1] + dy * t - cy;
                        in = ex * ex + ey * ey <= s[4] * s[4];
                    }
                }
                if (in && run < 0) {
                    run = x;
                } else if (!in && run >= 0) {
                    inner_.drawFastHLine(run, y, x - run, colour);
                    run = -1;
                }
            }
        }
    }

    static int32_t roundf32(float v) { return static_cast<int32_t>(lroundf(v)); }
    static int16_t toCanvas(int32_t v, int16_t extent, int32_t span) {
        const int32_t c = roundf32(v * static_cast<float>(extent) / span);
        return static_cast<int16_t>(c < 0 ? 0 : (c > extent - 1 ? extent - 1 : c));
    }
    int32_t sx(int32_t v) const { return offsetX_ + roundf32(v * scaleX_); }
    int32_t sy(int32_t v) const { return offsetY_ + roundf32(v * scaleY_); }
    int32_t sw(int32_t v) const { return roundf32(v * scaleX_); }
    int32_t sh(int32_t v) const { return roundf32(v * scaleY_); }
    /* Radii have one dimension to scale two axes into. Take the SMALLER scale,
     * not the average.
     *
     * Averaging looks fairer and is wrong, because a circle is laid out inside
     * space the game reserved for it in canvas coordinates, and that space
     * scales by scaleX_ horizontally and scaleY_ vertically. A radius scaled by
     * the mean exceeds the smaller of the two, so the circle grows past its own
     * layout box on that axis -- silently, and only on panels where the two
     * scales differ.
     *
     * The 4-inch board is 480x320: scaleX_ 1.5, scaleY_ 1.333, mean 1.417. That
     * is 6.25% of overhang on the vertical, which is what pushed the clock in
     * the Time game over the question printed beneath it -- a 7px overlap at
     * 1:1 became 19px there, and the sentence was unreadable.
     *
     * The cost of min() is a circle slightly narrower than the horizontal space
     * available. That is invisible. An overlap is not. */
    int32_t sr(int32_t v) const {
        const float s = scaleX_ < scaleY_ ? scaleX_ : scaleY_;
        return roundf32(v * s);
    }

    Renderer& inner_;
    float scaleX_ = 1.0f;
    float scaleY_ = 1.0f;
    int32_t offsetX_ = 0;   // where the canvas starts on a panel it is centred on
    int32_t offsetY_ = 0;
    int16_t canvasW_ = GAME_CANVAS_WIDTH;  // the canvas up now: landscape, or its twin
    int16_t canvasH_ = GAME_CANVAS_HEIGHT;
    int32_t spanX_ = GAME_CANVAS_WIDTH;    // the canvas's extent on the panel
    int32_t spanY_ = GAME_CANVAS_HEIGHT;
    uint8_t textScale_;
    uint16_t textZoom_ = 1000;   // thousandths: text grown with a fractional fill

    /* The zoom text of this role is drawn at: the fill's, times the share the
     * platform gives the role, and never under the whole size. At a whole
     * scale, or where the text is not zoomed, 1000 and no question asked. */
    uint16_t zoomFor(uint8_t font) {
        if (textZoom_ == 1000) return 1000;
        const uint32_t z = static_cast<uint32_t>(textZoom_) * inner_.typeZoom(font) / 1000;
        return z < 1000 ? 1000 : z > 60000 ? 60000 : static_cast<uint16_t>(z);
    }
};

}  // namespace Ui
