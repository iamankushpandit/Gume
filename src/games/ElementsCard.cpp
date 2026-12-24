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
#include <cstring>

using Lang::tr;

/*
 * The element card, and its atom.
 *
 * Opening silver shows what silver is made of: a nucleus marked with its 47
 * protons and 61 neutrons, and 47 electrons going round it on five rings --
 * 2, 8, 18, 18, 1, the real shells, not the 2-8-8 a naive fill would draw.
 *
 * The electrons move, and moving them is a partial repaint every time
 * (stepAtom()): each one's own 7x7 box is cleared to the background, the
 * rings that cross that box are drawn again through a viewport the size of
 * the box, and the dot goes down in its new place. The card is painted once.
 * A frame moves whole shells in turn up to ATOM_MOVES_PER_FRAME electrons, so
 * Oganesson's 118 cost the same frame as Neon's ten. Nothing flashes: the
 * rings turn once in four to eleven seconds.
 */

namespace {

constexpr int16_t TILE_X = 8;
constexpr int16_t TILE_Y = 36;
constexpr int16_t TILE = 52;
constexpr int16_t TEXT_X = TILE_X + TILE + 6;   // name, family and state beside the tile
constexpr int16_t DOT_R = 2;                    // an electron
constexpr int16_t BOX = DOT_R + 1;              // half the box it is erased in
constexpr int16_t RING_REACH = BOX + 2;         // a ring this near a box crosses it

/* The card's two shapes. Landscape: the atom on the right, everything else in
 * a column on the left. Portrait: the atom under the name, the counts and the
 * fact under it. Every number here is checked below against what sits next to
 * it. */
constexpr ElementsGame::AtomGeom LAND_ATOM{252, 116, 15, 22, 62};
constexpr ElementsGame::AtomGeom PORT_ATOM{120, 158, 15, 22, 60};
constexpr int16_t LAND_COLUMN_R = LAND_ATOM.cx - LAND_ATOM.outer - DOT_R - 4;   // 184
constexpr int16_t LAND_COUNTS_Y = 96;
constexpr int16_t LAND_SHELLS_Y = 148;
constexpr int16_t LAND_FACT_Y = 160;
constexpr int16_t LAND_BUTTON_Y = 198;   // ElementsGame.cpp's LAND.cardButtonY
constexpr int16_t PORT_COUNTS_Y = PORT_ATOM.cy + PORT_ATOM.outer + DOT_R + 6;   // 226
constexpr int16_t PORT_FACT_Y = PORT_COUNTS_Y + 26;
constexpr int16_t PORT_BUTTON_Y = 276;   // ElementsGame.cpp's PORT.cardButtonY

static_assert(LAND_ATOM.cx + LAND_ATOM.outer + DOT_R + 1 < GAME_CANVAS_WIDTH &&
                  LAND_ATOM.cy - LAND_ATOM.outer - DOT_R - 1 > 30 + 16 &&
                  LAND_ATOM.cy + LAND_ATOM.outer + DOT_R + 1 < LAND_BUTTON_Y,
              "the landscape atom would leave its space");
static_assert(PORT_ATOM.cx + PORT_ATOM.outer + DOT_R + 1 < GAME_CANVAS_HEIGHT &&
                  PORT_ATOM.cy - PORT_ATOM.outer - DOT_R - 1 > TILE_Y + TILE + 2,
              "the portrait atom would leave its space");
static_assert(LAND_ATOM.inner - BOX > LAND_ATOM.nucleus && PORT_ATOM.inner - BOX > PORT_ATOM.nucleus,
              "an electron's box would bite the nucleus");
static_assert((LAND_ATOM.outer - LAND_ATOM.inner) / (ELEMENT_MAX_SHELLS - 1) > 2 * BOX - 1 &&
                  (PORT_ATOM.outer - PORT_ATOM.inner) / (ELEMENT_MAX_SHELLS - 1) > 2 * BOX - 1,
              "seven rings too close: one shell's boxes would reach the next shell's dots");
static_assert(LAND_FACT_Y + 2 * 17 < LAND_BUTTON_Y && PORT_FACT_Y + 2 * 11 < PORT_BUTTON_Y,
              "the fact would run into the buttons");

uint16_t ringColour() { return Ui::muted(); }
uint16_t electronColour() { return Ui::accent(); }
uint16_t nucleusColour() { return Ui::warning(); }

/* "2, 8, 18, 18, 1", or without the spaces where that does not fit. */
void shellList(uint8_t index, bool spaced, char* out, size_t len) {
    out[0] = '\0';
    size_t used = 0;
    const uint8_t n = ElementAtom::shellCount(index);
    for (uint8_t s = 0; s < n && used + 1 < len; ++s) {
        const int wrote = snprintf(out + used, len - used, s == 0 ? "%u" : (spaced ? ", %u" : ",%u"),
                                   static_cast<unsigned>(ElementAtom::electronsIn(index, s)));
        if (wrote < 0) break;
        used += static_cast<size_t>(wrote);
    }
}

/* A line of font 1 or 2 led by a dot in the colour of what it counts. */
void dotLine(Ui::Renderer& tft, int16_t x, int16_t y, uint8_t font, uint16_t dot, const char* text) {
    const int16_t mid = static_cast<int16_t>(y + (font == 2 ? 7 : 3));
    tft.fillCircle(x + 3, mid, 3, dot);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(text, x + 10, y, font);
}

}  // namespace

ElementsGame::AtomGeom ElementsGame::atomGeom(int16_t w, int16_t h) {
    return h > w ? PORT_ATOM : LAND_ATOM;
}

// ---- the card --------------------------------------------------------------

void ElementsGame::renderCard(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (selected_ >= ELEMENT_COUNT) return;
    if (!needsFullRender()) {
        stepAtom(tft);       // the electrons, and nothing else
        return;
    }
    const ElementFact& e = ELEMENTS[selected_];
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    const bool portrait = h > w;

    /* The top bar too: a card is not only ever opened over the chart, which
     * had painted it. Coming back to one -- from the launcher, the saver or
     * the lock screen -- finds something else in those 30 rows. */
    host.drawTopBar(title());
    // Covers the tab strip too: the card is a place, not an overlay panel.
    tft.fillRect(0, 30, w, static_cast<int16_t>(h - 30), Ui::bg());

    // The square, big: its colour, symbol and number, as on the chart.
    const uint16_t fill = categoryColor(e.category);
    const uint16_t ink = Ui::onFill(fill);
    tft.fillRoundRect(TILE_X, TILE_Y, TILE, TILE, 6, fill);
    tft.setTextColor(ink, fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(e.symbol, TILE_X + TILE / 2, TILE_Y + TILE / 2 + 4, 4);
    tft.setTextDatum(TL_DATUM);
    char buf[144];
    snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(e.z));
    tft.drawString(buf, TILE_X + 4, TILE_Y + 3, 1);

    // Name, family, state: beside the square, each measured to its room.
    const int16_t textW = static_cast<int16_t>((portrait ? w - 6 : LAND_COLUMN_R) - TEXT_X);
    tft.setTextColor(Ui::text(), Ui::bg());
    /* The name and the fact come from the generated table in English and are
     * translated as they are drawn; the symbol never is. */
    const char* name = tr(e.name);
    const bool big = tft.textWidth(name, Ui::Type::Display) <= textW;
    tft.drawString(name, TEXT_X, big ? TILE_Y + 2 : TILE_Y + 8, big ? 4 : 2);
    tft.setTextColor(Ui::muted(), Ui::bg());
    const char* family = tr(elementCategoryName(e.category));
    tft.drawString(family, TEXT_X, TILE_Y + 30, tft.textWidth(family, 2) <= textW ? 2 : 1);
    /* At room temperature, which is what the Gases, Liquids and Solids
     * groups mean too; the words are short so they fit beside the square. */
    snprintf(buf, sizeof(buf), "%s", e.state == ELEM_GAS ? tr("It is a gas.")
                                : e.state == ELEM_LIQUID ? tr("It is a liquid.") : tr("It is a solid."));
    tft.drawString(buf, TEXT_X, TILE_Y + 46, 1);

    // What the atom is made of, in words beside the picture of it.
    const unsigned p = e.z;
    const unsigned n = ElementAtom::neutrons(selected_);
    char shells[32];
    char line[144];
    const char* fact = tr(e.fact);
    char lines[3][Ui::WRAP_LINE_MAX];
    if (!portrait) {
        snprintf(line, sizeof(line), tr("%u protons"), p);
        dotLine(tft, TILE_X, LAND_COUNTS_Y, 2, nucleusColour(), line);
        snprintf(line, sizeof(line), tr("%u neutrons"), n);
        dotLine(tft, TILE_X, LAND_COUNTS_Y + 17, 2, nucleusColour(), line);
        snprintf(line, sizeof(line), tr("%u electrons"), p);
        dotLine(tft, TILE_X, LAND_COUNTS_Y + 34, 2, electronColour(), line);
        shellList(selected_, true, shells, sizeof(shells));
        snprintf(line, sizeof(line), tr("Shells: %s"), shells);
        if (tft.textWidth(line, 1) > LAND_COLUMN_R - TILE_X) {
            shellList(selected_, false, shells, sizeof(shells));
            snprintf(line, sizeof(line), tr("Shells: %s"), shells);
        }
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(line, TILE_X, LAND_SHELLS_Y, 1);

        const int16_t factW = static_cast<int16_t>(LAND_COLUMN_R - TILE_X);
        uint8_t font = 2;
        uint8_t needed = Ui::wrapLines(tft, fact, factW, font, lines, 2);
        if (needed > 2) {
            font = 1;
            needed = Ui::wrapLines(tft, fact, factW, font, lines, 2);
        }
        tft.setTextColor(Ui::text(), Ui::bg());
        for (uint8_t i = 0; i < needed && i < 2; ++i) {
            tft.drawString(lines[i], TILE_X,
                           LAND_FACT_Y + i * max<int16_t>(font == 2 ? 17 : 11, Lang::lineHeight(font)), font);
        }
    } else {
        // Two centred lines of font 1: the nucleus, then the electrons.
        const int16_t cx = static_cast<int16_t>(w / 2);
        snprintf(line, sizeof(line), tr("%u protons  %u neutrons"), p, n);
        int16_t lw = static_cast<int16_t>(tft.textWidth(line, 1) + 10);
        dotLine(tft, static_cast<int16_t>(cx - lw / 2), PORT_COUNTS_Y, 1, nucleusColour(), line);
        shellList(selected_, true, shells, sizeof(shells));
        snprintf(line, sizeof(line), tr("%u electrons: %s"), p, shells);
        if (tft.textWidth(line, 1) + 10 > w - 12) {
            shellList(selected_, false, shells, sizeof(shells));
            snprintf(line, sizeof(line), tr("%u electrons: %s"), p, shells);
        }
        lw = static_cast<int16_t>(tft.textWidth(line, 1) + 10);
        dotLine(tft, static_cast<int16_t>(cx - lw / 2), PORT_COUNTS_Y + 12, 1, electronColour(), line);

        const uint8_t needed = Ui::wrapLines(tft, fact, static_cast<int16_t>(w - 12), Ui::Type::Caption, lines, 2);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        for (uint8_t i = 0; i < needed && i < 2; ++i) {
            tft.drawString(lines[i], cx, PORT_FACT_Y + i * max<int16_t>(11, Lang::lineHeight(Ui::Type::Caption)), Ui::Type::Caption);
        }
        tft.setTextDatum(TL_DATUM);
    }

    drawAtom(tft);

    /* Drawn here rather than through Ui::drawButton, which takes a String and
     * would allocate a temporary on every repaint. */
    const Rect quiz = cardQuizRect(w, h);
    const uint16_t go = Ui::goFill();
    tft.fillRoundRect(quiz.x, quiz.y, quiz.w, quiz.h, 6, go);
    tft.drawRoundRect(quiz.x, quiz.y, quiz.w, quiz.h, 6, Ui::outline());
    tft.setTextColor(Ui::inkFor(go), go);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(tr("Quiz me"), quiz.x + quiz.w / 2, quiz.y + quiz.h / 2, Ui::Type::Text);

    const Rect back = cardBackRect(w, h);
    tft.fillRoundRect(back.x, back.y, back.w, back.h, 6, Ui::panel());
    tft.drawRoundRect(back.x, back.y, back.w, back.h, 6, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.drawString(tr("Back"), back.x + back.w / 2, back.y + back.h / 2, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

// ---- the atom --------------------------------------------------------------

namespace {

/* A ring's radius on the panel: the canvas radius at the smaller of the two
 * scales, as the scaled renderer draws a circle. */
int16_t panelRadius(const ElementsGame::AtomPanel& p, int16_t r) {
    return static_cast<int16_t>(lroundf(r * p.scale));
}

void electronAt(const ElementsGame::AtomPanel& p, const ElementsGame::AtomGeom& g, uint8_t shells,
                uint8_t shell, uint8_t k, uint8_t count, uint32_t ms, int16_t& x, int16_t& y) {
    const int16_t r = panelRadius(p, ElementAtom::ringRadius(shell, shells, g.inner, g.outer));
    const float a = ElementAtom::electronTurn(shell, k, count, ms) * (6.2831853f / 65536.0f);
    x = static_cast<int16_t>(lroundf(p.cx + r * cosf(a)));
    y = static_cast<int16_t>(lroundf(p.cy + r * sinf(a)));
}

}  // namespace

ElementsGame::AtomPanel ElementsGame::atomPanel(Ui::Renderer& tft, const AtomGeom& g) {
    AtomPanel p{};
    Ui::Renderer* phys = tft.physicalRenderer();
    const float sx = tft.imageScaleX();
    const float sy = tft.imageScaleY();
    p.out = phys != nullptr ? phys : &tft;
    if (p.out == &tft) {
        p.cx = g.cx;
        p.cy = g.cy;
        p.scale = 1.0f;
    } else {
        p.cx = tft.imageOriginX() + g.cx * sx;
        p.cy = tft.imageOriginY() + g.cy * sy;
        p.scale = sx < sy ? sx : sy;
    }
    p.dot = static_cast<int16_t>(lroundf(DOT_R * p.scale));
    if (p.dot < DOT_R) p.dot = DOT_R;
    p.box = static_cast<int16_t>(p.dot + 1);
    p.reach = static_cast<int16_t>(p.box + 2);
    return p;
}

void ElementsGame::drawAtom(Ui::Renderer& tft) {
    const AtomGeom g = atomGeom(tft.width(), tft.height());
    const AtomPanel p = atomPanel(tft, g);
    const uint8_t idx = selected_;
    const uint8_t shells = ElementAtom::shellCount(idx);
    const int16_t pcx = static_cast<int16_t>(lroundf(p.cx));
    const int16_t pcy = static_cast<int16_t>(lroundf(p.cy));

    for (uint8_t s = 0; s < shells; ++s) {
        p.out->drawCircle(pcx, pcy, panelRadius(p, ElementAtom::ringRadius(s, shells, g.inner, g.outer)),
                          ringColour());
    }

    // The nucleus, with what is in it: "47p" over "61n".
    const uint16_t core = nucleusColour();
    p.out->fillCircle(pcx, pcy, panelRadius(p, g.nucleus), core);
    char buf[8];
    tft.setTextColor(Ui::onFill(core), core);
    tft.setTextDatum(MC_DATUM);
    snprintf(buf, sizeof(buf), "%up", static_cast<unsigned>(ELEMENTS[idx].z));
    tft.drawString(buf, g.cx, g.cy - 5, 1);
    snprintf(buf, sizeof(buf), "%un", static_cast<unsigned>(ElementAtom::neutrons(idx)));
    tft.drawString(buf, g.cx, g.cy + 5, 1);
    tft.setTextDatum(TL_DATUM);

    const uint32_t now = millis();
    uint8_t e = 0;
    for (uint8_t s = 0; s < shells; ++s) {
        const uint8_t count = ElementAtom::electronsIn(idx, s);
        for (uint8_t k = 0; k < count && e < ELEMENT_ATOM_COUNT; ++k, ++e) {
            electronAt(p, g, shells, s, k, count, now, electronX_[e], electronY_[e]);
            p.out->fillCircle(electronX_[e], electronY_[e], p.dot, electronColour());
        }
    }
    atomShell_ = 0;
    atomFrameMs_ = now;
    atomDrawn_ = true;
}

/* An electron's box back to what is under it: the background, and any ring
 * that crosses the box, drawn again through a viewport the box's size so not
 * a pixel outside it is touched. */
void ElementsGame::eraseElectron(const AtomPanel& p, const AtomGeom& g, uint8_t shells,
                                 int16_t x, int16_t y) {
    Ui::Renderer& out = *p.out;
    const int16_t side = static_cast<int16_t>(2 * p.box + 1);
    out.fillRect(x - p.box, y - p.box, side, side, Ui::bg());
    const float dx = static_cast<float>(x) - p.cx;
    const float dy = static_cast<float>(y) - p.cy;
    const float d = sqrtf(dx * dx + dy * dy);
    bool clipped = false;
    for (uint8_t s = 0; s < shells; ++s) {
        const int16_t r = panelRadius(p, ElementAtom::ringRadius(s, shells, g.inner, g.outer));
        if (fabsf(d - r) > p.reach) continue;
        if (!clipped) {
            out.setViewport(x - p.box, y - p.box, side, side, false);
            clipped = true;
        }
        out.drawCircle(static_cast<int16_t>(lroundf(p.cx)), static_cast<int16_t>(lroundf(p.cy)), r,
                       ringColour());
    }
    if (clipped) out.resetViewport();
}

void ElementsGame::stepAtom(Ui::Renderer& tft) {
    if (!atomDrawn_ || selected_ >= ELEMENT_COUNT) return;
    const AtomGeom g = atomGeom(tft.width(), tft.height());
    const AtomPanel p = atomPanel(tft, g);
    const uint8_t idx = selected_;
    const uint8_t shells = ElementAtom::shellCount(idx);
    if (shells == 0) return;
    const uint32_t now = millis();
    atomFrameMs_ = now;

    uint8_t moved = 0;
    for (uint8_t tried = 0; tried < shells; ++tried) {
        const uint8_t s = static_cast<uint8_t>(atomShell_ % shells);
        const uint8_t count = ElementAtom::electronsIn(idx, s);
        if (moved > 0 && moved + count > ATOM_MOVES_PER_FRAME) break;
        uint8_t first = 0;
        for (uint8_t i = 0; i < s; ++i) first = static_cast<uint8_t>(first + ElementAtom::electronsIn(idx, i));

        /* Every dot of the shell off first, then every dot on: a dot put
         * down could otherwise be cleared by its neighbour's old box. */
        int16_t nx[32];
        int16_t ny[32];
        for (uint8_t k = 0; k < count && k < 32; ++k) {
            electronAt(p, g, shells, s, k, count, now, nx[k], ny[k]);
            const uint8_t e = static_cast<uint8_t>(first + k);
            if (nx[k] != electronX_[e] || ny[k] != electronY_[e]) {
                eraseElectron(p, g, shells, electronX_[e], electronY_[e]);
            }
        }
        for (uint8_t k = 0; k < count && k < 32; ++k) {
            const uint8_t e = static_cast<uint8_t>(first + k);
            if (nx[k] == electronX_[e] && ny[k] == electronY_[e]) continue;
            electronX_[e] = nx[k];
            electronY_[e] = ny[k];
            p.out->fillCircle(nx[k], ny[k], p.dot, electronColour());
        }
        moved = static_cast<uint8_t>(moved + count);
        atomShell_ = static_cast<uint8_t>((s + 1) % shells);
    }
}
