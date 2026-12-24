// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ElementsGame.h"
#include "ElementData.h"
#include "ui/Lang.h"

#include <cmath>
#include <cstdio>

using Lang::tr;

/*
 * The groups, and a square's writing.
 *
 * A seven-year-old given the chart did not know what the colours were. So
 * the chart's empty corner -- above the transition metals, where every wall
 * chart has a gap -- is a panel that says: the family of the square picked,
 * with a sentence about it, or what the colours are when nothing is. Tapped,
 * it opens the groups as big buttons in their own colours, the three states
 * first ("which ones are gases?"); picking one dims every square outside it.
 *
 * And on a panel with the pixels, a square says more than its symbol.
 */

namespace {

/* FreeSans, which the PC and Linux consoles set fine letters in: a
 * capital's height in ems, and each character's advance, roughly. Used only
 * to centre a symbol and to size a name to its square -- an estimate on the
 * wide side, so a name comes out a little small rather than over the
 * gutter. */
constexpr float CAP_EM = 0.729f;
float advanceEm(char c) {
    if (c == 'i' || c == 'j' || c == 'l' || c == 'I') return 0.25f;
    if (c == 'f' || c == 't' || c == 'r') return 0.36f;
    if (c == 'm' || c == 'w' || c == 'M' || c == 'W') return 0.88f;
    if (c >= 'A' && c <= 'Z') return 0.72f;
    if (c >= '0' && c <= '9') return 0.56f;
    return 0.56f;
}
float widthEm(const char* s) {
    float w = 0.0f;
    for (; *s; ++s) w += advanceEm(*s);
    return w;
}

/* Letters set finer than the canvas, in canvas pixels of capital height.
 * NAME_MIN_CAP is the smallest a name is set at: where the platform cannot
 * set letters that small (a UI scale of 2, a board) the square goes without
 * its name rather than carry one nobody can read. */
constexpr float NUM_CAP = 2.4f;
constexpr float NAME_MIN_CAP = 1.3f;
constexpr float NAME_CAP = 2.0f;

}  // namespace

// ---- geometry --------------------------------------------------------------

/* The chart's gap: columns 3 to 12 of rows 1 to 3, two pixels in from the
 * squares round it so the ring a picked neighbour draws in its gutter never
 * lands on the panel. Derived from cellRect(), so it moves with the chart. */
Rect ElementsGame::gapRect(int16_t w, int16_t h) {
    const Rect a = cellRect(w, h, 3, 1);
    const Rect b = cellRect(w, h, 12, 3);
    return Rect{static_cast<int16_t>(a.x + 2), a.y,
                static_cast<int16_t>(b.x + b.w - a.x - 4),
                static_cast<int16_t>(b.y + b.h - a.y - 2)};
}

/* Three columns in landscape, two in portrait, filling the canvas under the
 * top bar; at least 30px tall either way (5 rows of 40, 8 of 35). */
Rect ElementsGame::pickRect(int16_t w, int16_t h, uint8_t slot) {
    const uint8_t cols = h > w ? 2 : 3;
    const uint8_t rows = static_cast<uint8_t>((PICK_SLOTS + cols - 1) / cols);
    constexpr int16_t TOP = 36;
    constexpr int16_t GAP = 4;
    const int16_t pitch = static_cast<int16_t>((h - TOP - 2) / rows);
    const int16_t colW = static_cast<int16_t>((w - 12 - (cols - 1) * GAP) / cols);
    const uint8_t c = static_cast<uint8_t>(slot % cols);
    const uint8_t r = static_cast<uint8_t>(slot / cols);
    return Rect{static_cast<int16_t>(6 + c * (colW + GAP)),
                static_cast<int16_t>(TOP + r * pitch), colW,
                static_cast<int16_t>(pitch - GAP)};
}

bool ElementsGame::lit(uint8_t index) const {
    if (index >= ELEMENT_COUNT) return false;
    return ElementGroups::holds(group_, ELEMENTS[index].category, ELEMENTS[index].state);
}

// ---- the corner panel ------------------------------------------------------

void ElementsGame::drawGapPanel(Ui::Renderer& tft) {
    const Rect r = gapRect(tft.width(), tft.height());
    /* A fill and an outline of one box: the d-pad's selector stops on it. */
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());

    uint8_t g = group_;
    if (g == ElementGroups::NONE && selected_ < ELEMENT_COUNT) {
        g = ElementGroups::ofFamily(ELEMENTS[selected_].category);
    }
    const char* title = g == ElementGroups::NONE ? tr("Groups") : tr(ElementGroups::label(g));

    int16_t x = static_cast<int16_t>(r.x + 5);
    if (g != ElementGroups::NONE) {
        const uint16_t swatch = ElementGroups::isFamily(g)
            ? categoryColor(ElementGroups::familyOf(g)) : Ui::accent();
        tft.fillCircle(x + 4, r.y + 10, 4, swatch);
        x = static_cast<int16_t>(x + 12);
    }
    const int16_t titleW = static_cast<int16_t>(r.x + r.w - 4 - x);
    const uint8_t titleFont = tft.textWidth(title, 2) <= titleW ? 2 : 1;
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.drawString(title, x, titleFont == 2 ? r.y + 3 : r.y + 6, titleFont);

    char lines[3][Ui::WRAP_LINE_MAX];
    const int16_t step = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
    const uint8_t room = static_cast<uint8_t>((r.h - 22) / step);
    const uint8_t maxLines = room < 3 ? room : 3;
    const uint8_t needed = Ui::wrapLines(tft, tr(ElementGroups::describe(g)),
                                         static_cast<int16_t>(r.w - 10), Ui::Type::Caption, lines, maxLines);
    const uint8_t shown = needed < maxLines ? needed : maxLines;
    tft.setTextColor(Ui::muted(), Ui::surface());
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], r.x + 5, r.y + 22 + i * step, Ui::Type::Caption);
    }
}

// ---- the picker ------------------------------------------------------------

void ElementsGame::renderPicker(AppContext& host) {
    if (!needsFullRender()) return;   // nothing on it moves
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    host.drawTopBar(title());
    tft.fillRect(0, 30, w, static_cast<int16_t>(h - 30), Ui::bg());

    const uint8_t radius = Ui::cornerRadius();
    for (uint8_t slot = 0; slot < PICK_SLOTS; ++slot) {
        const Rect r = pickRect(w, h, slot);
        const bool back = slot >= ElementGroups::COUNT;
        const uint8_t g = back ? ElementGroups::NONE : ElementGroups::PICK_ORDER[slot];
        const char* label = back ? tr("Back") : tr(ElementGroups::label(g));
        const bool family = !back && ElementGroups::isFamily(g);
        const uint16_t fill = family ? categoryColor(ElementGroups::familyOf(g)) : Ui::panel();
        const uint16_t ink = family ? Ui::onFill(fill) : Ui::text();
        const bool current = !back && g == group_;

        tft.fillRoundRect(r.x, r.y, r.w, r.h, radius, fill);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, radius, current ? Ui::text() : Ui::outline());
        if (current) {
            tft.drawRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, radius, Ui::text());
            tft.drawRoundRect(r.x + 2, r.y + 2, r.w - 4, r.h - 4, radius, Ui::text());
        }

        tft.setTextColor(ink, fill);
        tft.setTextDatum(MC_DATUM);
        const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        if (tft.textWidth(label, 2) <= r.w - 10) {
            tft.drawString(label, cx, cy, 2);
        } else {
            /* "Radioactive metals" is 18 letters: two lines of font 1. */
            char lines[2][Ui::WRAP_LINE_MAX];
            const uint8_t n = Ui::wrapLines(tft, label, static_cast<int16_t>(r.w - 8), 1, lines, 2);
            const uint8_t shown = n < 2 ? n : 2;
            const int16_t step = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
            for (uint8_t i = 0; i < shown; ++i) {
                tft.drawString(lines[i], cx, cy - (shown - 1) * step / 2 + i * step, Ui::Type::Caption);
            }
        }
        tft.setTextDatum(TL_DATUM);
    }
}

void ElementsGame::updatePicker(AppContext& host, const TouchPoint& touch) {
    const int16_t w = host.display().width();
    const int16_t h = host.display().height();
    for (uint8_t slot = 0; slot < PICK_SLOTS; ++slot) {
        if (!pickRect(w, h, slot).contains(touch.x, touch.y, 1)) continue;
        if (slot < ElementGroups::COUNT) group_ = ElementGroups::PICK_ORDER[slot];
        pickerOpen_ = false;
        markFullDirty();
        return;
    }
}

// ---- a square's writing ----------------------------------------------------

void ElementsGame::drawCellText(Ui::Renderer& tft, const ElementFact& e, const Rect& r,
                                uint16_t ink, uint16_t fill, ElementOutline::Shape outline) {
    char num[4];
    snprintf(num, sizeof(num), "%u", static_cast<unsigned>(e.z));
    const bool framed = outline != ElementOutline::Shape::None;
    const uint16_t line = Ui::seenOn(ink, fill);   // a dimmed square's ink is muted

    /* The PC and the Linux consoles at a UI scale of 2 or more set letters
     * finer than the canvas (Renderer::drawLettersArt(); a board declines,
     * and nothing is drawn by an empty string either way). There a square
     * carries its atomic number, its symbol, and -- where letters can be set
     * small enough to fit it, which is a UI scale of 3 -- its name. Never on
     * the Quiz tab: "Find Calcium" with every name showing answers itself. */
    if (tft.drawLettersArt("", 0.0f, 0.0f, NUM_CAP, ink)) {
        const float sx = tft.imageScaleX();
        const float sy = tft.imageScaleY();
        const float rs = sx < sy ? sx : sy;
        float nameCap = 0.0f;
        if (tab_ == Tab::Explore && tft.drawLettersArt("", 0.0f, 0.0f, NAME_MIN_CAP, ink)) {
            /* widthEm() measures a byte at a time, so a translated name with
             * two-byte letters measures wide and is set smaller, never
             * larger than its square. */
            const float em = widthEm(tr(e.name)) * rs;
            const float fit = (r.w * sx - 1.0f) * CAP_EM / em;
            nameCap = fit < NAME_CAP ? fit : NAME_CAP;
            /* Inside the frame, where it can be read there. */
            if (framed && nameCap >= NAME_MIN_CAP) {
                const float in = (r.w - 3.0f) * sx * CAP_EM / em;
                nameCap = in >= nameCap ? nameCap : in > NAME_MIN_CAP ? in : NAME_MIN_CAP;
            }
            if (nameCap < NAME_MIN_CAP) nameCap = 0.0f;
        }
        const bool named = nameCap > 0.0f;
        const float numCap = named ? 2.1f : NUM_CAP;
        const float symCap = named ? 4.4f : 5.4f;
        const float symTop = r.y + (named ? 3.9f : 4.6f);
        if (framed) {
            const float fine = tft.physicalRenderer()->finePixels();
            const ElementOutline::Keep keep{
                static_cast<int16_t>((1.0f * sx + widthEm(num) * numCap * rs / CAP_EM + 0.8f * sx) * fine),
                static_cast<int16_t>((0.9f + numCap + 0.8f) * sy * fine), 0, 0};
            drawOutline(tft, r, outline, keep, line);
        }
        tft.drawLettersArt(num, r.x + 1.0f, r.y + 0.9f, numCap, ink);
        const float symW = widthEm(e.symbol) * symCap * rs / CAP_EM / sx;
        tft.drawLettersArt(e.symbol, r.x + (r.w - symW) * 0.5f, symTop, symCap, ink);
        if (named) {
            const float nameW = widthEm(tr(e.name)) * nameCap * rs / CAP_EM / sx;
            tft.drawLettersArt(tr(e.name), r.x + (r.w - nameW) * 0.5f,
                               r.y + r.h - (framed ? 1.7f : 1.0f) - nameCap * rs / sy, nameCap, ink);
        }
        return;
    }

    /* A panel bigger than the canvas but under twice it -- the 4-inch board's
     * 480x320 -- stretches a square to about 24x19 real pixels: room for
     * the number above the symbol in the panel's own font 1, measured on
     * the panel rather than assumed. */
    Ui::Renderer* phys = tft.physicalRenderer();
    if (phys != nullptr && phys != &tft) {
        const float sx = tft.imageScaleX();
        const float sy = tft.imageScaleY();
        const float ox = tft.imageOriginX();
        const float oy = tft.imageOriginY();
        const int32_t x0 = lroundf(ox + r.x * sx);
        const int32_t x1 = lroundf(ox + (r.x + r.w) * sx);
        const int32_t y0 = lroundf(oy + r.y * sy);
        const int32_t y1 = lroundf(oy + (r.y + r.h) * sy);
        phys->setTextSize(1);
        if (y1 - y0 >= 18 && x1 - x0 >= phys->textWidth(num, 1) + 2 &&
            x1 - x0 >= phys->textWidth(e.symbol, 1) + 2) {
            phys->setTextColor(ink, fill);
            phys->setTextDatum(TL_DATUM);
            phys->drawString(num, x0 + 1, y0 + 1, 1);
            phys->setTextDatum(BC_DATUM);
            phys->drawString(e.symbol, (x0 + x1) / 2, y1 - (framed ? 2 : 1), 1);
            drawOutline(tft, r, outline,
                        ElementOutline::Keep{static_cast<int16_t>(phys->textWidth(num, Ui::Type::Caption) + 2), 9, 0, 0}, line);
            phys->setTextDatum(TL_DATUM);
            return;
        }
    }

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink, fill);
    tft.drawString(e.symbol, r.x + r.w / 2, r.y + r.h / 2, 1);
    tft.setTextDatum(TL_DATUM);
    /* Two letters are 11 of a square's 16 pixels (12 upright), so a frame's
     * sides would touch them: on this panel they stop beside the symbol, on
     * every square alike. */
    const int16_t mid = static_cast<int16_t>(r.h / 2);
    drawOutline(tft, r, outline,
                ElementOutline::Keep{0, 0, static_cast<int16_t>(mid - 4), static_cast<int16_t>(mid + 3)}, line);
}

// ---- the frames of the gases and the liquids -------------------------------

ElementOutline::Shape ElementsGame::outlineOf(const ElementFact& e) const {
    if (tab_ != Tab::Explore) return ElementOutline::Shape::None;
    return e.state == ELEM_GAS ? ElementOutline::Shape::Gas
         : e.state == ELEM_LIQUID ? ElementOutline::Shape::Liquid
         : ElementOutline::Shape::None;
}

/* In the finest pixels the panel has, so the line stays a line on a
 * television and never thickens to a canvas pixel of it. */
void ElementsGame::drawOutline(Ui::Renderer& tft, const Rect& r, ElementOutline::Shape shape,
                               const ElementOutline::Keep& keep, uint16_t ink) {
    Ui::Renderer& out = *tft.physicalRenderer();
    const int16_t fine = out.finePixels();
    int16_t x = r.x, y = r.y, w = r.w, h = r.h;
    tft.toPanel(x, y, w, h);
    const float scale = tft.imageScale() * fine;
    ElementOutline::Stroke lines[ElementOutline::MAX_STROKES];
    const uint8_t n = ElementOutline::strokes(shape, static_cast<int16_t>(w * fine), static_cast<int16_t>(h * fine),
                                              ElementOutline::inset(scale), ElementOutline::thickness(scale),
                                              keep, lines);
    for (uint8_t i = 0; i < n; ++i) {
        const ElementOutline::Stroke& s = lines[i];
        if (fine == 1) {
            out.fillRect(x + s.x, y + s.y, s.w, s.h, ink);
            continue;
        }
        uint16_t run[32];
        for (int16_t row = 0; row < s.h; ++row) {
            for (int16_t at = 0; at < s.w; at = static_cast<int16_t>(at + 32)) {
                const uint16_t count = static_cast<uint16_t>(s.w - at < 32 ? s.w - at : 32);
                for (uint16_t k = 0; k < count; ++k) run[k] = ink;
                out.drawFineRow(x * fine + s.x + at, y * fine + s.y + row, run, count);
            }
        }
    }
}

void ElementsGame::drawOutlineKey(Ui::Renderer& tft) {
    const int16_t w = tft.width();
    const int16_t y = hintLineY(w, tft.height());
    const char* const words[2] = {tr(ElementGroups::label(ElementGroups::GAS)),
                                  tr(ElementGroups::label(ElementGroups::LIQUID))};
    constexpr int16_t BOX_W = 12, BOX_H = 10, NEAR = 4, APART = 18;
    const int16_t first = tft.textWidth(words[0], Ui::Type::Caption);
    const int16_t all = static_cast<int16_t>(2 * (BOX_W + NEAR) + APART + first +
                                             tft.textWidth(words[1], Ui::Type::Caption));
    int16_t x = static_cast<int16_t>((w - all) / 2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(Ui::readOn(Ui::muted(), Ui::bg()), Ui::bg());
    for (uint8_t i = 0; i < 2; ++i) {
        drawOutline(tft, Rect{x, y, BOX_W, BOX_H}, i == 0 ? ElementOutline::Shape::Gas : ElementOutline::Shape::Liquid,
                    ElementOutline::Keep{0, 0, 0, 0}, Ui::text());
        x = static_cast<int16_t>(x + BOX_W + NEAR);
        tft.drawString(words[i], x, y + BOX_H / 2, Ui::Type::Caption);
        x = static_cast<int16_t>(x + first + APART);
    }
    tft.setTextDatum(TL_DATUM);
}
