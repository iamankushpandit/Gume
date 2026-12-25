// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "ui/Renderer.h"
#include "ui/RingColour.h"

/* What a control that is off looks like: black, white and grey, nothing else.
 *
 * A game this console does not play keeps its tile, dimmed, and in colour it
 * still felt like one to press (the owner, 2026-12-24). So the tile is drawn
 * through GreyRenderer, which turns every colour into its grey on the way to
 * the panel. It is one place: an icon drawn tomorrow, the card's mark, a
 * picture a platform draws its own way -- none of them knows about it, and
 * none can leave a colour behind. test/host/grey_tile_test.cpp draws every
 * icon through it in every theme.
 *
 * Colour alone would not say it in Classic or High Contrast, whose live tiles
 * are grey or nearly: there it is the faintness. The words take the faintest
 * grey that can still be read, and the icon stands closer to its ground than
 * a live one does. */
namespace Grey {

/** One of the panel's 32 greys, 0 black to 31 white. RGB565 gives green a bit
 *  more than red and blue, so a grey is the green that matches them. */
constexpr uint16_t at(int level) {
    return static_cast<uint16_t>((level << 11) | ((level * 2 + (level >> 4)) << 5) | level);
}

constexpr bool isGrey(uint16_t c) { return c == at(c & 0x1F); }

/** How bright a colour looks, as one of those levels. */
constexpr int level(uint16_t c) {
    if (isGrey(c)) return c & 0x1F;
    const int r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
    return (r * 2 * 77 + g * 150 + b * 2 * 29 + 256) / 512;     // Rec. 601's weights
}

constexpr uint16_t of(uint16_t c) { return at(level(c)); }

/** How much of an icon's contrast with its ground is kept, in hundredths. */
constexpr int KEEP = 65;
/** WCAG's floor for words. */
constexpr float READ = 4.5f;

inline bool isLight(uint16_t ground) {
    return RingColour::contrast(0x0000, ground) > RingColour::contrast(0xFFFF, ground);
}

/** The faintest grey that can be read on `ground`, which is a grey. */
inline uint16_t inkOn(uint16_t ground) {
    int no = level(ground), yes = isLight(ground) ? 0 : 31;
    while (yes - no > 1 || no - yes > 1) {
        const int mid = (yes + no) / 2;
        (RingColour::contrast(at(mid), ground) >= READ ? yes : no) = mid;
    }
    return at(yes);
}

/** `colour` as art on `ground`: its grey, brought towards the ground. The
 *  icons are light shapes with dark detail, made for the tiles' strong
 *  colours; on a light ground the shape was 1.3:1 and could not be seen, so
 *  there the greys are turned over and it is a dark shape with light detail. */
inline uint16_t artOn(uint16_t colour, uint16_t ground, bool light) {
    if (colour == ground) return ground;        // a hole cut in the art
    const int under = level(ground);
    const int own = light ? 31 - level(colour) : level(colour);
    return at(under + (own - under) * KEEP / 100);
}

}   // namespace Grey

namespace Ui {

/* Another renderer, in greys. With a ground, what is drawn is what stands on
 * that ground, faint: a dimmed tile's icon and words. Without one, each colour
 * becomes its own grey: the tile's frame and its shadow. */
class GreyRenderer final : public Renderer {
public:
    using Renderer::drawString;
    using Renderer::textWidth;

    explicit GreyRenderer(Renderer& inner) : inner_(inner) {}
    /** `ground` is a grey: Grey::of() some fill. */
    GreyRenderer(Renderer& inner, uint16_t ground)
        : inner_(inner), onGround_(true), light_(Grey::isLight(ground)), ground_(ground),
          ink_(Grey::inkOn(ground)) {}

    int16_t width() override { return inner_.width(); }
    int16_t height() override { return inner_.height(); }

    void fillScreen(uint16_t c) override { inner_.fillScreen(grey(c)); }
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override {
        inner_.fillRect(x, y, w, h, grey(c));
    }
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override {
        inner_.drawRect(x, y, w, h, grey(c));
    }
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c) override {
        inner_.fillRoundRect(x, y, w, h, r, grey(c));
    }
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c) override {
        inner_.drawRoundRect(x, y, w, h, r, grey(c));
    }
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t c) override {
        inner_.drawFastHLine(x, y, w, grey(c));
    }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c) override {
        inner_.drawFastVLine(x, y, h, grey(c));
    }
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) override {
        inner_.drawLine(x0, y0, x1, y1, grey(c));
    }
    void drawPixel(int32_t x, int32_t y, uint16_t c) override { inner_.drawPixel(x, y, grey(c)); }
    void drawCircle(int32_t x, int32_t y, int32_t r, uint16_t c) override {
        inner_.drawCircle(x, y, r, grey(c));
    }
    void fillCircle(int32_t x, int32_t y, int32_t r, uint16_t c) override {
        inner_.fillCircle(x, y, r, grey(c));
    }
    void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                      uint16_t c) override {
        inner_.drawTriangle(x0, y0, x1, y1, x2, y2, grey(c));
    }
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                      uint16_t c) override {
        inner_.fillTriangle(x0, y0, x1, y1, x2, y2, grey(c));
    }

    void setTextDatum(uint8_t datum) override { inner_.setTextDatum(datum); }
    void setTextColor(uint16_t fg) override { inner_.setTextColor(grey(fg)); }
    /* Words on the tile itself have to be read whatever ink they came in;
     * a letter that is part of an icon keeps its place in the picture. */
    void setTextColor(uint16_t fg, uint16_t bg, bool bgFill = false) override {
        inner_.setTextColor(onGround_ && bg == ground_ ? ink_ : grey(fg), grey(bg), bgFill);
    }
    void setTextSize(uint8_t size) override { inner_.setTextSize(size); }
    bool zoomsText() override { return inner_.zoomsText(); }
    void setTextZoom(uint16_t permille) override { inner_.setTextZoom(permille); }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font = 2) override {
        return inner_.drawString(text, x, y, font);
    }
    int16_t textWidth(const char* text, uint8_t font = 2) override {
        return inner_.textWidth(text, font);
    }

    void setViewport(int32_t x, int32_t y, int32_t w, int32_t h, bool vpDatum = true) override {
        inner_.setViewport(x, y, w, h, vpDatum);
    }
    void resetViewport() override { inner_.resetViewport(); }

    void startWrite() override { inner_.startWrite(); }
    void endWrite() override { inner_.endWrite(); }
    void setAddrWindow(int32_t x, int32_t y, int32_t w, int32_t h) override {
        inner_.setAddrWindow(x, y, w, h);
    }
    bool getSwapBytes() override { return inner_.getSwapBytes(); }
    void setSwapBytes(bool swap) override { inner_.setSwapBytes(swap); }
    /* A picture's pixels, a row at a time as every blit sends them. The
     * caller's are left as they were: they may be its artwork. */
    void pushPixels(uint16_t* data, uint32_t len) override {
        static uint16_t row[MAX_ROW];
        const bool native = inner_.getSwapBytes();      // else already in the panel's order
        if (len > MAX_ROW) return;      // dropped rather than drawn in colour
        for (uint32_t i = 0; i < len; ++i) {
            row[i] = native ? grey(data[i]) : swapped(grey(swapped(data[i])));
        }
        inner_.pushPixels(row, len);
    }

    float imageScale() const override { return inner_.imageScale(); }
    float imageScaleX() const override { return inner_.imageScaleX(); }
    float imageScaleY() const override { return inner_.imageScaleY(); }
    float imageOriginX() const override { return inner_.imageOriginX(); }
    float imageOriginY() const override { return inner_.imageOriginY(); }

    bool drawCapsulesArt(const float* pieces, uint16_t count, uint16_t c) override {
        return inner_.drawCapsulesArt(pieces, count, grey(c));
    }
    int16_t finePixels() override { return inner_.finePixels(); }
    void drawFineRow(int32_t x, int32_t y, uint16_t* colours, uint16_t count) override {
        for (uint16_t i = 0; i < count; ++i) colours[i] = grey(colours[i]);
        inner_.drawFineRow(x, y, colours, count);
    }
    bool drawPictureArt(uint8_t picture, float x, float y, float w, float h, float grow,
                        uint16_t c) override {
        return inner_.drawPictureArt(picture, x, y, w, h, grow, grey(c));
    }
    bool drawArcArt(int16_t cx, int16_t cy, int16_t radius, int16_t fromDeg, int16_t toDeg,
                    uint16_t c) override {
        return inner_.drawArcArt(cx, cy, radius, fromDeg, toDeg, grey(c));
    }
    bool drawLogoArt(uint8_t which, float x0, float y0, float zoom, const uint8_t* bits,
                     int16_t width, int16_t height, int16_t stride, uint16_t c) override {
        return inner_.drawLogoArt(which, x0, y0, zoom, bits, width, height, stride, grey(c));
    }
    bool drawLettersArt(const char* utf8, float x, float capTop, float capH, uint16_t c,
                        bool asText = false) override {
        return inner_.drawLettersArt(utf8, x, capTop, capH, grey(c), asText);
    }
    void fillCells(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override {
        inner_.fillCells(x, y, w, h, grey(c));
    }
    void drawWideLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, bool down,
                      uint16_t c) override {
        inner_.drawWideLine(x0, y0, x1, y1, down, grey(c));
    }
    void drawMask(int16_t x0, int16_t y0, const uint8_t* bits, int16_t width, int16_t height,
                  int16_t stride, uint16_t c) override {
        inner_.drawMask(x0, y0, bits, width, height, stride, grey(c));
    }

private:
    static constexpr uint32_t MAX_ROW = 64;     // an icon's row, doubled, and room

    static uint16_t swapped(uint16_t c) { return static_cast<uint16_t>((c << 8) | (c >> 8)); }
    uint16_t grey(uint16_t c) const {
        return onGround_ ? Grey::artOn(c, ground_, light_) : Grey::of(c);
    }

    Renderer& inner_;
    const bool onGround_ = false;
    const bool light_ = false;
    const uint16_t ground_ = 0;
    const uint16_t ink_ = 0;
};

}   // namespace Ui
