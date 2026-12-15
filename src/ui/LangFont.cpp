// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/LangFont.h"

#include <TFT_eSPI.h>

#include "ui/LangTable.h"
#include "ui/LangText.h"

namespace LangFont {
namespace {

int8_t sizeIndex(uint8_t font) { return font == 1 ? 0 : (font == 2 ? 1 : (font == 4 ? 2 : -1)); }
int16_t cellHeight(uint8_t font) { return font == 1 ? 8 : (font == 2 ? 16 : 26); }

/* Null for a character nobody drew: it takes no room and leaves no mark,
 * which is what the driver does with one. */
const LangGlyph* glyphOf(uint8_t font, uint16_t code) {
    const int8_t at = sizeIndex(font);
    if (at < 0) return nullptr;
    if (code >= LangText::PRIVATE) {
        const uint16_t i = static_cast<uint16_t>(code - LangText::PRIVATE);
        return i < LANG_PRIVATE_COUNT ? &LANG_GLYPHS[at][LANG_CODE_COUNT + i] : nullptr;
    }
    uint16_t lo = 0, hi = LANG_CODE_COUNT;
    while (lo < hi) {
        const uint16_t mid = static_cast<uint16_t>((lo + hi) / 2);
        if (LANG_CODES[mid] < code) lo = static_cast<uint16_t>(mid + 1);
        else hi = mid;
    }
    return lo < LANG_CODE_COUNT && LANG_CODES[lo] == code ? &LANG_GLYPHS[at][lo] : nullptr;
}

int16_t asciiWidth(TFT_eSPI& tft, char c, uint8_t font) {
    const char one[2] = {c, '\0'};
    return static_cast<int16_t>(tft.textWidth(one, font));
}

void drawInk(TFT_eSPI& tft, const LangGlyph& g, int32_t x, int32_t y, uint8_t size, uint16_t fg) {
    const uint8_t* bits = LANG_GLYPH_BITS + g.bits;
    uint16_t at = 0;
    for (uint8_t row = 0; row < g.h; ++row) {
        int16_t run = -1;
        for (uint8_t col = 0; col <= g.w; ++col) {
            const bool ink = col < g.w && (bits[at >> 3] & (0x80 >> (at & 7))) != 0;
            if (col < g.w) ++at;
            if (ink && run < 0) {
                run = col;
            } else if (!ink && run >= 0) {
                const int32_t ix = x + run * size;
                const int32_t iy = y + row * size;
                if (size == 1) tft.drawFastHLine(ix, iy, col - run, fg);
                else tft.fillRect(ix, iy, (col - run) * size, size, fg);
                run = -1;
            }
        }
    }
}

}  // namespace

int16_t width(TFT_eSPI& tft, const char* text, uint8_t font, uint8_t size) {
#ifdef TFT_ESPI_NOTES_TEXT
    tft.noteTextMeasured(text);
#endif
    tft.setTextSize(size);
    int32_t w = 0;
    while (*text != '\0') {
        const uint16_t code = LangText::next(text);
        if (code == 0) continue;
        if (code < 0x80) {
            w += asciiWidth(tft, static_cast<char>(code), font);
        } else if (const LangGlyph* g = glyphOf(font, code)) {
            w += g->alias != 0 ? asciiWidth(tft, g->alias, font) : g->advance * size;
        }
    }
    return static_cast<int16_t>(w);
}

int16_t draw(TFT_eSPI& tft, const char* text, int32_t x, int32_t y, uint8_t font,
             uint8_t size, uint8_t datum, uint16_t fg, uint16_t bg) {
    const int16_t w = width(tft, text, font, size);
    const int32_t h = cellHeight(font) * size;
    const uint8_t across = datum % 3;   // TL, TC, TR, ML, ... in threes
    if (datum <= BR_DATUM) {
        if (across == 1) x -= w / 2;
        else if (across == 2) x -= w;
        if (datum >= BL_DATUM) y -= h;
        else if (datum >= ML_DATUM) y -= h / 2;
    }

#ifdef TFT_ESPI_NOTES_TEXT
    tft.noteTextDrawn(text, font, x, y, w, h, fg != bg);
#endif

    /* The background is one fill under the whole line, as tall as its ink:
     * a capital's accent and a Hindi vowel sign stand outside the cell, and
     * left unfilled they would still be there when the text over them
     * changed. The characters are then drawn with no ground of their own. */
    if (fg != bg) {
        int16_t above = 0;
        int16_t below = static_cast<int16_t>(cellHeight(font));
        for (const char* p = text; *p != '\0';) {
            const LangGlyph* g = glyphOf(font, LangText::next(p));
            if (g == nullptr || g->h == 0) continue;
            if (g->top < above) above = g->top;
            if (g->top + g->h > below) below = static_cast<int16_t>(g->top + g->h);
        }
        tft.fillRect(x, y + above * size, w, (below - above) * size, bg);
    }
    tft.setTextColor(fg);

    int32_t pen = x;
    while (*text != '\0') {
        const uint16_t code = LangText::next(text);
        if (code == 0) continue;
        if (code < 0x80) {
            tft.drawChar(code, pen, y, font);
            pen += asciiWidth(tft, static_cast<char>(code), font);
        } else if (const LangGlyph* g = glyphOf(font, code)) {
            if (g->alias != 0) {
                tft.drawChar(static_cast<uint16_t>(g->alias), pen, y, font);
                pen += asciiWidth(tft, g->alias, font);
            } else {
                drawInk(tft, *g, pen + g->x * size, y + g->top * size, size, fg);
                pen += g->advance * size;
            }
        }
    }
    tft.setTextColor(fg, bg);
    return w;
}

}  // namespace LangFont
