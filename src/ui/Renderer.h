// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>

#ifndef TFT_BLACK
#define TFT_BLACK 0x0000
#endif
#ifndef TFT_WHITE
#define TFT_WHITE 0xFFFF
#endif
#ifndef TFT_DARKGREY
#define TFT_DARKGREY 0x7BEF
#endif

#ifndef TL_DATUM
#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define MC_DATUM 4
#define MR_DATUM 5
#define BL_DATUM 6
#define BC_DATUM 7
#define BR_DATUM 8
#endif

namespace Ui {

/* App-facing drawing surface. It is deliberately the same small set of RGB565
 * primitives the firmware already used, just without exposing the concrete
 * panel driver to games or system apps. */
class Renderer {
public:
    virtual ~Renderer() = default;

    virtual int16_t width() = 0;
    virtual int16_t height() = 0;

    virtual void fillScreen(uint16_t color) = 0;
    virtual void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) = 0;
    virtual void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) = 0;
    virtual void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h,
                               int32_t radius, uint16_t color) = 0;
    virtual void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h,
                               int32_t radius, uint16_t color) = 0;
    virtual void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t color) = 0;
    virtual void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t color) = 0;
    virtual void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                          uint16_t color) = 0;
    virtual void drawPixel(int32_t x, int32_t y, uint16_t color) = 0;
    virtual void drawCircle(int32_t x, int32_t y, int32_t radius, uint16_t color) = 0;
    virtual void fillCircle(int32_t x, int32_t y, int32_t radius, uint16_t color) = 0;
    virtual void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                              int32_t x2, int32_t y2, uint16_t color) = 0;
    virtual void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                              int32_t x2, int32_t y2, uint16_t color) = 0;

    virtual void setTextDatum(uint8_t datum) = 0;
    virtual void setTextColor(uint16_t fg) = 0;
    virtual void setTextColor(uint16_t fg, uint16_t bg, bool bgFill = false) = 0;
    /* Whole-number glyph scale for subsequent drawString()/textWidth() calls.
     * Implementations must apply this before every text op rather than
     * relying on it staying set, since the same driver instance is shared
     * across screens that want different scales. */
    virtual void setTextSize(uint8_t size) = 0;
    /* Text drawn larger than its whole size, in thousandths: 1500 is half as
     * big again. A bitmap font cannot be drawn at a fraction of a size, so
     * only a platform that draws its letters from a typeface does this, and
     * zoomsText() says whether this one does; everywhere else the call is
     * ignored and text stays at its whole size. ScaledRenderer is the one
     * caller: a game canvas stretched by a fraction gets its text stretched
     * by the same, rather than left at 1x in a bigger picture. */
    virtual bool zoomsText() { return false; }
    virtual void setTextZoom(uint16_t permille) { (void)permille; }
    /* How much of that zoom text of one type role takes, in thousandths: the
     * platform's answer, ui/TypeZoom.h. ScaledRenderer asks it per role. */
    virtual uint16_t typeZoom(uint8_t role) { (void)role; return 1000; }
    /* Where a rect drawn here lands on the panel: itself, but on a game's
     * stretched canvas (ScaledRenderer), for Ui::setNextStop(). */
    virtual void toPanel(int16_t& x, int16_t& y, int16_t& w, int16_t& h) {
        (void)x; (void)y; (void)w; (void)h;
    }
    virtual int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font = 2) = 0;
    template <typename Text>
    auto drawString(const Text& text, int32_t x, int32_t y, uint8_t font = 2)
        -> decltype(text.c_str(), int16_t()) {
        return drawString(text.c_str(), x, y, font);
    }
    virtual int16_t textWidth(const char* text, uint8_t font = 2) = 0;
    template <typename Text>
    auto textWidth(const Text& text, uint8_t font = 2)
        -> decltype(text.c_str(), int16_t()) {
        return textWidth(text.c_str(), font);
    }

    virtual void setViewport(int32_t x, int32_t y, int32_t w, int32_t h,
                             bool vpDatum = true) = 0;
    virtual void resetViewport() = 0;

    virtual void startWrite() = 0;
    virtual void endWrite() = 0;
    virtual void setAddrWindow(int32_t x, int32_t y, int32_t w, int32_t h) = 0;
    virtual bool getSwapBytes() = 0;
    virtual void setSwapBytes(bool swap) = 0;
    virtual void pushPixels(uint16_t* data, uint32_t len) = 0;

    /* What a radius is scaled by, relative to the fixed game canvas: 1.0
     * when the panel is exactly the canvas size, and the smaller of the two
     * axes' scales on a stretched one (ScaledRenderer::sr()). */
    virtual float imageScale() const { return 1.0f; }

    /* Per-axis scale factors. */
    virtual float imageScaleX() const { return 1.0f; }
    virtual float imageScaleY() const { return 1.0f; }

    /* How far across, and down, a point worked out with cos and sin has to be
     * to land on the circle fillCircle() draws with this radius. Points are
     * scaled by each axis and a radius by one number, so at 480x320 a pie's
     * wedges and spokes worked out with the radius itself ended past the rim
     * at the sides. On a canvas-sized panel both are the radius. */
    float rimX(float radius) const { return radius * imageScale() / imageScaleX(); }
    float rimY(float radius) const { return radius * imageScale() / imageScaleY(); }

    /* Draw the product mark itself, if this renderer's platform can do better
     * than the one-bit mask Ui::drawLogo() would paint (ui/PanelArt.h). False
     * means "paint the mask": every renderer but the panel's own says so. */
    /* Draw an arc itself, if this renderer's platform can do better than the
     * pixels its caller plots (ui/PanelArt.h). False means "plot them". */
    /* Round-ended strokes drawn finer than a logical pixel where the
     * platform can (PanelArt::drawCapsules); false to have the caller fill
     * them itself. Five floats a piece: two ends and a radius. */
    virtual bool drawCapsulesArt(const float* pieces, uint16_t count, uint16_t colour) {
        (void)pieces;
        (void)count;
        (void)colour;
        return false;
    }
    /* A generated picture from its outline (PanelArt::drawPicture), in the
     * box its mask fills; false to have the caller draw the mask. */
    virtual bool drawPictureArt(uint8_t picture, float x, float y, float w, float h, float grow,
                                uint16_t colour) {
        (void)picture; (void)x; (void)y; (void)w; (void)h; (void)grow; (void)colour;
        return false;
    }
    virtual bool drawArcArt(int16_t cx, int16_t cy, int16_t radius, int16_t fromDeg,
                            int16_t toDeg, uint16_t colour) {
        (void)cx; (void)cy; (void)radius; (void)fromDeg; (void)toDeg; (void)colour;
        return false;
    }

    /* `zoom` is how many of this renderer's pixels one mask pixel covers;
     * x0 and y0 may be fractional once a scaled canvas has moved them. */
    virtual bool drawLogoArt(uint8_t which, float x0, float y0, float zoom, const uint8_t* bits,
                             int16_t width, int16_t height, int16_t stride, uint16_t colour) {
        (void)which; (void)x0; (void)y0; (void)zoom; (void)bits; (void)width; (void)height;
        (void)stride; (void)colour;
        return false;
    }
    /* Letters in the platform's own typeface (PanelArt::drawLetters): the
     * trade mark and copyright signs a screen otherwise draws as masks.
     * `asText` sizes them as a scaled canvas sizes its text rather than its
     * shapes, for a sign that sits in a line of text. False means "draw the
     * mask". */
    virtual bool drawLettersArt(const char* utf8, float x, float capTop, float capH,
                                uint16_t colour, bool asText = false) {
        (void)utf8; (void)x; (void)capTop; (void)capH; (void)colour; (void)asText;
        return false;
    }

    /* Part of a FILLED picture: a run of its rows or columns, `w` by `h` of
     * this renderer's pixels. ScaledRenderer covers from edge to edge, so runs
     * that touch here touch on the panel; a picture filled with one-pixel
     * drawFastHLine()s has gaps at a fractional scale, and Human Body's
     * figure was striped on the 4-inch board. A line that is meant to be a
     * line stays drawFastHLine() or drawFastVLine(). Drawn as lines, never
     * as a fill, so the d-pad's selector does not take it for a control. */
    virtual void fillCells(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
        if (w <= 0 || h <= 0) return;
        if (h <= w) {
            for (int32_t i = 0; i < h; ++i) drawFastHLine(x, y + i, w, color);
        } else {
            for (int32_t i = 0; i < w; ++i) drawFastVLine(x + i, y, h, color);
        }
    }

    /* A line two pixels wide: the line from (x0, y0) to (x1, y1), the same
     * line a pixel to the right, and with `down` the same line a pixel below
     * as well -- Trace's and Cursive's traced stroke and their arrows' shafts.
     * At 1:1 that is what is drawn. On a canvas stretched by a fraction a
     * line stays one panel pixel thick while the pixel between the two
     * grows, so they came apart with a gap down the middle; ScaledRenderer
     * fills the band they lie in instead. */
    virtual void drawWideLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, bool down,
                              uint16_t color) {
        drawLine(x0, y0, x1, y1, color);
        drawLine(x0 + 1, y0, x1 + 1, y1, color);
        if (down) drawLine(x0, y0 + 1, x1, y1 + 1, color);
    }

    /* A one-bit picture (bit 7 of each byte leftmost) in `colour`, as its
     * runs. */
    virtual void drawMask(int16_t x0, int16_t y0, const uint8_t* bits, int16_t width,
                          int16_t height, int16_t stride, uint16_t colour) {
        for (int16_t y = 0; y < height; ++y) {
            const uint8_t* row = bits + y * stride;
            int16_t start = -1;
            for (int16_t x = 0; x <= width; ++x) {
                const bool on = x < width && ((row[x >> 3] >> (7 - (x & 7))) & 1u) != 0;
                if (on && start < 0) {
                    start = x;
                } else if (!on && start >= 0) {
                    fillCells(x0 + start, y0 + y, x - start, 1, colour);
                    start = -1;
                }
            }
        }
    }

    /* Rows of a picture that is worked out pixel by pixel (Word Search's), on
     * the PHYSICAL renderer and in the finest pixels its panel has:
     * finePixels() of them to one of its own each way, and x and y counted in
     * them. One to one on a board. The colours may be changed on the way. */
    virtual int16_t finePixels() { return 1; }
    virtual void drawFineRow(int32_t x, int32_t y, uint16_t* colours, uint16_t count) {
        const bool swap = getSwapBytes();
        setSwapBytes(true);
        startWrite();
        setAddrWindow(x, y, count, 1);
        pushPixels(colours, count);
        endWrite();
        setSwapBytes(swap);
    }

    /* Where the canvas's origin sits on the physical panel: non-zero only
     * when ScaledRenderer has centred the canvas on a panel bigger than a
     * whole multiple of it. Image helpers add it to the origin they compute. */
    virtual float imageOriginX() const { return 0.0f; }
    virtual float imageOriginY() const { return 0.0f; }

    /* The underlying physical renderer, bypassing any coordinate transform.
     * Image-blitting code that computes its own scaled origin and pushes raw
     * pixel data needs this -- ScaledRenderer's setAddrWindow would otherwise
     * scale coordinates that have already been scaled. Defaults to `this`. */
    virtual Renderer* physicalRenderer() { return this; }
};

}  // namespace Ui
