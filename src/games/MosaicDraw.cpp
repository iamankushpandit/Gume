// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MosaicGame.h"

#include <stdio.h>

#include "games/MosaicArt.h"
#include "ui/Lang.h"

using Lang::tr;

using namespace MosaicArt;

// ======================================================================
// Tiles
// ======================================================================

namespace MosaicArt {

namespace {
struct Hue {
    uint8_t r, g, b;
};
/* Five hues chosen to stay apart on every panel: a cobalt, a sun yellow, a
 * coral red, a jade green and a violet. Fixed -- see MosaicArt.h. */
constexpr Hue HUES[Mo::COLOURS] = {
    {38, 118, 236}, {255, 196, 32}, {236, 66, 82}, {22, 182, 122}, {152, 86, 226},
};
/* A colour as a tile is called in a sentence, lower case: "3 blue: tap a row". */
constexpr const char* NAMES[Mo::COLOURS] = {Lang::key("blue"), Lang::key("yellow"), Lang::key("red"),
                                            Lang::key("green"), Lang::key("purple")};
}   // namespace

uint16_t mix(uint16_t a, uint16_t b, uint8_t pct) {
    const int32_t ar = (a >> 11) & 0x1F, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
    const int32_t br = (b >> 11) & 0x1F, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
    const int32_t r = ar + (br - ar) * pct / 100;
    const int32_t g = ag + (bg - ag) * pct / 100;
    const int32_t bl = ab + (bb - ab) * pct / 100;
    return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

uint16_t tileColour(uint8_t c) {
    const Hue& h = HUES[c % Mo::COLOURS];
    return Ui::rgb(h.r, h.g, h.b);
}

uint16_t tileLight(uint8_t c) {
    return mix(tileColour(c), TFT_WHITE, 48);
}

uint16_t tileDark(uint8_t c) {
    return mix(tileColour(c), TFT_BLACK, 42);
}

uint16_t motifColour(uint8_t c) {
    /* Yellow is the one hue a light motif disappears on, so its sun is a
     * deep orange instead. */
    if (c == 1) return Ui::rgb(214, 104, 0);
    return mix(tileColour(c), TFT_WHITE, 62);
}

const char* colourName(uint8_t c) {
    return c < Mo::COLOURS ? tr(NAMES[c]) : "";
}

namespace {

void drawMotif(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t s, uint8_t c, uint16_t ink) {
    const int16_t u = static_cast<int16_t>(s / 5);
    switch (c) {
        case 0:   // a diamond
            tft.fillTriangle(cx - u - 1, cy, cx + u + 1, cy, cx, cy - u - 1, ink);
            tft.fillTriangle(cx - u - 1, cy, cx + u + 1, cy, cx, cy + u + 1, ink);
            break;
        case 1:   // a sun
            tft.fillCircle(cx, cy, u, ink);
            tft.drawPixel(cx, cy - u - 2, ink);
            tft.drawPixel(cx, cy + u + 2, ink);
            tft.drawPixel(cx - u - 2, cy, ink);
            tft.drawPixel(cx + u + 2, cy, ink);
            break;
        case 2:   // a cross
            tft.fillRect(cx - u - 1, cy - 1, 2 * u + 3, 3, ink);
            tft.fillRect(cx - 1, cy - u - 1, 3, 2 * u + 3, ink);
            break;
        case 3:   // a ring
            tft.drawCircle(cx, cy, u + 1, ink);
            tft.drawCircle(cx, cy, u, ink);
            break;
        default:  // four dots
            tft.fillRect(cx - u - 1, cy - u - 1, 2, 2, ink);
            tft.fillRect(cx + u, cy - u - 1, 2, 2, ink);
            tft.fillRect(cx - u - 1, cy + u, 2, 2, ink);
            tft.fillRect(cx + u, cy + u, 2, 2, ink);
            break;
    }
}

}   // namespace

void drawTile(Ui::Renderer& tft, int16_t x, int16_t y, int16_t s, uint8_t colour, bool stop) {
    const uint16_t base = tileColour(colour);
    const uint16_t dark = tileDark(colour);
    if (s < 12) {
        /* The small board: a flat square with a lit top edge. */
        tft.fillRect(x, y, s, s, base);
        tft.drawFastHLine(x, y, s, tileLight(colour));
        tft.drawFastHLine(x, y + s - 1, s, dark);
        return;
    }
    tft.fillRoundRect(x, y, s, s, 3, base);
    if (stop) {
        tft.drawRoundRect(x, y, s, s, 3, dark);
    } else {
        tft.drawFastHLine(x + 2, y + s - 1, s - 4, dark);
        tft.drawFastVLine(x + s - 1, y + 2, s - 4, dark);
    }
    /* Glaze: a lit top and left, a soft shade along the bottom. */
    const uint16_t light = tileLight(colour);
    tft.drawFastHLine(x + 3, y + 1, s - 6, light);
    tft.drawFastVLine(x + 1, y + 3, s - 7, light);
    tft.drawFastHLine(x + 3, y + s - 2, s - 6, mix(base, TFT_BLACK, 18));
    drawMotif(tft, static_cast<int16_t>(x + s / 2), static_cast<int16_t>(y + s / 2), s, colour,
              motifColour(colour));
}

void drawToken(Ui::Renderer& tft, int16_t x, int16_t y, int16_t s) {
    const uint16_t ivory = Ui::rgb(250, 242, 222);
    if (s < 12) {
        tft.fillRect(x, y, s, s, ivory);
        tft.fillRect(x + s / 2 - 1, y + s / 2 - 1, 2, 2, Ui::rgb(232, 150, 0));
        return;
    }
    tft.fillRoundRect(x, y, s, s, 3, ivory);
    tft.drawFastHLine(x + 2, y + s - 1, s - 4, Ui::rgb(190, 176, 150));
    tft.drawFastVLine(x + s - 1, y + 2, s - 4, Ui::rgb(190, 176, 150));
    Ui::drawStarShape(tft, static_cast<int16_t>(x + s / 2), static_cast<int16_t>(y + s / 2 + 1),
                      static_cast<int16_t>(s / 2 - 2), Ui::rgb(240, 160, 0), true);
}

void drawWallGhost(Ui::Renderer& tft, int16_t x, int16_t y, int16_t s, uint8_t colour,
                   uint16_t ground) {
    const uint16_t base = tileColour(colour);
    if (s < 12) {
        tft.fillRect(x, y, s, s, mix(base, ground, 70));
        return;
    }
    tft.fillRoundRect(x, y, s, s, 3, mix(base, ground, 74));
    drawMotif(tft, static_cast<int16_t>(x + s / 2), static_cast<int16_t>(y + s / 2), s, colour,
              mix(base, ground, 48));
}

void drawButton(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t face, uint8_t font) {
    const uint8_t rad = Ui::cornerRadius();
    tft.fillRoundRect(r.x + 2, r.y + 3, r.w, r.h, rad, mix(Ui::bg(), TFT_BLACK, 40));
    tft.fillRoundRect(r.x, r.y, r.w, r.h, rad, face);
    /* A coloured face takes a darker edge of itself; a neutral one takes the
     * theme's outline, or on High Contrast it would have no edge at all. */
    const bool neutral = face == Ui::surface() || face == Ui::panel() || face == Ui::bg();
    tft.drawRoundRect(r.x, r.y, r.w, r.h, rad, neutral ? Ui::outline() : mix(face, TFT_BLACK, 35));
    tft.drawFastHLine(r.x + rad, r.y + 2, r.w - 2 * rad, mix(face, TFT_WHITE, 40));
    tft.setTextColor(Ui::onFill(face));
    tft.setTextDatum(MC_DATUM);
    tft.drawString(label, r.x + r.w / 2, r.y + r.h / 2 + 1, font);
    tft.setTextDatum(TL_DATUM);
}

}   // namespace MosaicArt

// ======================================================================
// The table
// ======================================================================

namespace {

bool playing(MosaicGame::Phase p) {
    return p == MosaicGame::Phase::Play || p == MosaicGame::Phase::CpuThink ||
           p == MosaicGame::Phase::CpuShow;
}

uint16_t slotGround() {
    return mix(Ui::panel(), Ui::text(), 10);
}

void emptySlot(Ui::Renderer& tft, const Rect& r, uint16_t ground) {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 3, ground);
    tft.drawFastHLine(r.x + 3, r.y, r.w - 6, mix(ground, TFT_BLACK, 30));
}

/* A header strip across the top of a board: rounded on top, square below. */
void headStrip(Ui::Renderer& tft, const Rect& r, uint16_t fill) {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
    tft.fillRect(r.x, r.y + r.h / 2, r.w, r.h - r.h / 2, fill);
}

}   // namespace

void MosaicGame::drawTableFrame(Ui::Renderer& tft) {
    tft.fillRoundRect(BIG.x, BIG.y, BIG.w, BIG.h, 6, Ui::panel());
    tft.fillRoundRect(SMALL.x, SMALL.y, SMALL.w, SMALL.h, 6, Ui::panel());
}

void MosaicGame::drawRegions(Ui::Renderer& tft, uint16_t regions) {
    for (uint8_t i = 0; i < Mo::PLATES; ++i) {
        if (regions & (R_PLATE0 << i)) drawPlate(tft, i);
    }
    if (regions & R_MIDDLE) drawMiddle(tft);
    if (regions & R_HEAD) drawHead(tft);
    if (regions & R_ROWS) drawRows(tft);
    if (regions & R_WALL) drawWall(tft);
    if (regions & R_FLOOR) drawFloor(tft);
    if (regions & R_SMALL) drawSmall(tft);
    if (regions & R_STATUS) drawStatus(tft);
}

void MosaicGame::drawPlate(Ui::Renderer& tft, uint8_t i) {
    const Rect b = plateBox(i);
    tft.fillRect(b.x, b.y, b.w, b.h, Ui::bg());
    const int16_t cx = plateCx(i);
    const int16_t cy = PLATE_CY;
    const uint16_t face = Ui::surface();
    const uint16_t rim = Ui::outline();
    tft.fillCircle(cx + 1, cy + 1, PLATE_R, mix(Ui::bg(), TFT_BLACK, 35));
    tft.fillCircle(cx, cy, PLATE_R, rim);
    tft.fillCircle(cx, cy, PLATE_R - 2, face);
    tft.drawCircle(cx, cy, PLATE_R - 4, mix(face, rim, 30));
    bool any = false;
    for (uint8_t k = 0; k < Mo::PER_PLATE; ++k) {
        const uint8_t t = state_.plate[i][k];
        if (t == Mo::NONE) continue;
        any = true;
        const Rect r = plateTile(i, k);
        drawTile(tft, r.x, r.y, r.w, t, true);
        if (selSource_ == i && t == selColour_) {
            tft.drawRoundRect(r.x - 2, r.y - 2, r.w + 4, r.h + 4, 4, Ui::text());
            tft.drawRoundRect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, 4, Ui::bg());
        }
    }
    if (!any) {
        /* An empty plate: a small rosette so it reads as cleared, not broken. */
        for (uint8_t c = 0; c < Mo::COLOURS; ++c) {
            static constexpr int8_t DX[5] = {0, 6, 4, -4, -6};
            static constexpr int8_t DY[5] = {-6, -2, 5, 5, -2};
            tft.fillCircle(cx + DX[c], cy + DY[c], 2, mix(tileColour(c), face, 55));
        }
    }
}

void MosaicGame::drawMiddle(Ui::Renderer& tft) {
    const Rect& b = MIDDLE_BOX;
    tft.fillRect(b.x, b.y, b.w, b.h, Ui::bg());
    tft.fillRoundRect(b.x, b.y, b.w, b.h, 5, Ui::surface());
    /* Inset by one, so the table is not itself a stop: only its chips are. */
    tft.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 5, Ui::outline());
    const uint16_t dot = mix(Ui::surface(), Ui::outline(), 60);
    for (uint8_t c = 0; c < Mo::COLOURS; ++c) {
        const Rect r = middleChip(c);
        const uint8_t n = state_.middle[c];
        if (n == 0) {
            tft.fillCircle(r.x + r.w / 2, r.y + r.h / 2, 2, dot);
            continue;
        }
        drawTile(tft, r.x, r.y, r.w, c, true);
        /* The count replaces the motif's middle: a ring of glaze would fight
         * the digit, so the number sits on a little disc of the tile's dark. */
        tft.fillCircle(r.x + r.w / 2, r.y + r.h / 2, 6, tileDark(c));
        char buf[4];
        snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(n));
        tft.setTextColor(TFT_WHITE);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(buf, r.x + r.w / 2, r.y + r.h / 2 + 1, 2);
        tft.setTextDatum(TL_DATUM);
        if (selSource_ == Mo::MIDDLE && selColour_ == c) {
            tft.drawRoundRect(r.x - 2, r.y - 2, r.w + 4, r.h + 4, 4, Ui::text());
        }
    }
    const Rect t = middleChip(5);
    if (state_.tokenInMiddle) {
        drawToken(tft, t.x, t.y, t.w);
    } else {
        tft.fillCircle(t.x + t.w / 2, t.y + t.h / 2, 2, dot);
    }
}

void MosaicGame::drawHead(Ui::Renderer& tft) {
    const bool live = playing(phase_) && state_.turn == view_;
    const uint16_t fill = live ? Ui::accent() : Ui::surface();
    tft.fillRect(BIG_HEAD.x, BIG_HEAD.y, BIG_HEAD.w, BIG_HEAD.h, Ui::bg());
    headStrip(tft, BIG_HEAD, fill);
    const uint16_t ink = Ui::onFill(fill);
    tft.setTextColor(ink);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(seatName(view_), BIG_HEAD.x + 8, BIG_HEAD.y + BIG_HEAD.h / 2 + 1, 2);
    char buf[48];
    snprintf(buf, sizeof(buf), tr("%d pts"), static_cast<int>(state_.p[view_].score));
    tft.setTextDatum(MR_DATUM);
    tft.drawString(buf, BIG_HEAD.x + BIG_HEAD.w - 8, BIG_HEAD.y + BIG_HEAD.h / 2 + 1, 2);
    tft.setTextDatum(TL_DATUM);
    /* The bottom of the strip back to the panel, square, under the header. */
    tft.fillRect(BIG_HEAD.x, BIG_HEAD.y + BIG_HEAD.h, BIG_HEAD.w, 2, Ui::panel());
}

void MosaicGame::drawRows(Ui::Renderer& tft) {
    tft.fillRect(ROWS_BOX.x, ROWS_BOX.y, ROWS_BOX.w, ROWS_BOX.h, Ui::panel());
    const Mo::Player& pl = state_.p[view_];
    const bool picking = phase_ == Phase::Play && selColour_ != Mo::NONE;
    const uint8_t take = picking ? Mo::available(state_, selSource_, selColour_) : 0;
    const uint16_t ground = slotGround();
    for (uint8_t r = 0; r < Mo::ROWS; ++r) {
        const Rect R = rowRect(r);
        const bool ok = picking && Mo::refusal(pl, selColour_, r) == Mo::Refusal::None;
        tft.fillRect(R.x, R.y, R.w, R.h, Ui::panel());
        tft.drawRect(R.x, R.y, R.w, R.h, ok ? Ui::text() : Ui::panel());
        const uint8_t cap = static_cast<uint8_t>(r + 1);
        const uint8_t n = pl.rowCount[r];
        /* How many of the take would land here, shown as faded tiles in the
         * slots they would fill: the answer to "what happens if I tap this". */
        const uint8_t space = static_cast<uint8_t>(cap - n);
        const uint8_t preview = ok ? (take < space ? take : space) : 0;
        for (uint8_t i = 0; i < cap; ++i) {
            const Rect s = rowSlot(r, i);
            const uint8_t fromRight = static_cast<uint8_t>(cap - 1 - i);
            if (fromRight < n) {
                drawTile(tft, s.x, s.y, s.w, pl.rowColour[r], false);
            } else if (fromRight < n + preview) {
                tft.fillRoundRect(s.x, s.y, s.w, s.h, 3, mix(tileColour(selColour_), Ui::panel(), 45));
                /* Inset, so the slot is not a fill and an outline of one
                 * rectangle: only the row is a stop. */
                tft.drawRoundRect(s.x + 1, s.y + 1, s.w - 2, s.h - 2, 3, tileColour(selColour_));
            } else {
                emptySlot(tft, s, ground);
            }
        }
        /* The arrow to the wall: green when the row is full and will move. */
        const int16_t ay = static_cast<int16_t>(rowY(r) + CELL / 2);
        const int16_t ax = static_cast<int16_t>(LINE_RIGHT + 2);
        const uint16_t arrow = n == cap ? Ui::success() : mix(Ui::panel(), Ui::muted(), 60);
        tft.fillTriangle(ax, ay - 4, ax, ay + 4, ax + 4, ay, arrow);
    }
}

void MosaicGame::drawWall(Ui::Renderer& tft) {
    const Rect& b = WALL_BOX;
    tft.fillRect(b.x, b.y, b.w, b.h, Ui::panel());
    const uint16_t ground = mix(Ui::panel(), Ui::bg(), 55);
    tft.fillRoundRect(b.x, b.y, b.w, b.h, 4, ground);
    const Mo::Player& pl = state_.p[view_];
    for (uint8_t r = 0; r < Mo::ROWS; ++r) {
        for (uint8_t col = 0; col < Mo::COLOURS; ++col) {
            const Rect c = wallCell(r, col);
            const uint8_t colour = Mo::wallColour(r, col);
            if (pl.wall[r] & (1U << col)) {
                drawTile(tft, c.x, c.y, c.w, colour, false);
            } else {
                drawWallGhost(tft, c.x, c.y, c.w, colour, ground);
            }
        }
    }
    const uint8_t g = glow_[view_];
    if (g != Mo::NONE) {
        const Rect c = wallCell(static_cast<uint8_t>(g / 5), static_cast<uint8_t>(g % 5));
        tft.drawRoundRect(c.x - 2, c.y - 2, c.w + 4, c.h + 4, 4, Ui::warning());
        tft.drawRoundRect(c.x - 1, c.y - 1, c.w + 2, c.h + 2, 4, TFT_WHITE);
    }
}

void MosaicGame::drawFloor(Ui::Renderer& tft) {
    tft.fillRect(FLOOR_BOX.x, FLOOR_BOX.y, FLOOR_BOX.w, FLOOR_BOX.h, Ui::panel());
    const Mo::Player& pl = state_.p[view_];
    const bool picking = phase_ == Phase::Play && selColour_ != Mo::NONE;
    tft.fillRect(FLOOR_HIT.x, FLOOR_HIT.y, FLOOR_HIT.w, FLOOR_HIT.h, Ui::panel());
    tft.drawRect(FLOOR_HIT.x, FLOOR_HIT.y, FLOOR_HIT.w, FLOOR_HIT.h, picking ? Ui::text() : Ui::panel());
    const uint16_t ground = mix(slotGround(), Ui::error(), 18);
    tft.setTextDatum(MC_DATUM);
    for (uint8_t k = 0; k < Mo::FLOOR_SLOTS; ++k) {
        const Rect s = floorSlot(k);
        const uint8_t t = k < pl.floorCount ? pl.floor[k] : Mo::NONE;
        if (t == Mo::TOKEN) {
            drawToken(tft, s.x, s.y, s.w);
        } else if (t < Mo::COLOURS) {
            drawTile(tft, s.x, s.y, s.w, t, false);
        } else {
            emptySlot(tft, s, ground);
        }
        char buf[8];
        snprintf(buf, sizeof(buf), "-%d", static_cast<int>(Mo::floorCost(k)));
        tft.setTextColor(k < pl.floorCount ? Ui::readOn(Ui::error(), Ui::panel()) : Ui::muted());
        tft.drawString(buf, s.x + s.w / 2, FLOOR_Y + CELL + 6, 1);
    }
    /* Beside it: what the floor costs so far. */
    const int16_t cx = static_cast<int16_t>((FLOOR_HIT.x + FLOOR_HIT.w + BIG.x + BIG.w) / 2);
    tft.setTextColor(Ui::muted());
    tft.drawString(tr("Floor"), cx, FLOOR_Y + 3, Ui::Type::Caption);
    const int16_t cost = Mo::floorPenalty(pl.floorCount);
    char buf[8];
    if (cost) {
        snprintf(buf, sizeof(buf), "-%d", static_cast<int>(cost));
    } else {
        snprintf(buf, sizeof(buf), "0");
    }
    tft.setTextColor(cost ? Ui::readOn(Ui::error(), Ui::panel()) : Ui::muted());
    tft.drawString(buf, cx, FLOOR_Y + 19, 4);
    tft.setTextDatum(TL_DATUM);
}

void MosaicGame::drawSmall(Ui::Renderer& tft) {
    const uint8_t o = static_cast<uint8_t>(1 - view_);
    const Mo::Player& pl = state_.p[o];
    tft.fillRect(SMALL.x, SMALL.y, SMALL.w, SMALL.h, Ui::bg());
    tft.fillRoundRect(SMALL.x, SMALL.y, SMALL.w, SMALL.h, 6, Ui::panel());
    const bool live = playing(phase_) && state_.turn == o;
    const uint16_t fill = live ? Ui::accent() : Ui::surface();
    headStrip(tft, Rect{SMALL.x, SMALL.y, SMALL.w, 16}, fill);
    tft.setTextColor(Ui::onFill(fill));
    tft.setTextDatum(ML_DATUM);
    tft.drawString(seatName(o), SMALL.x + 6, SMALL.y + 9, 1);
    char buf[12];
    snprintf(buf, sizeof(buf), "%d", static_cast<int>(pl.score));
    tft.setTextDatum(MR_DATUM);
    tft.drawString(buf, SMALL.x + SMALL.w - 6, SMALL.y + 9, 2);
    tft.setTextDatum(TL_DATUM);

    const uint16_t ground = slotGround();
    const uint16_t wallGround = mix(Ui::panel(), Ui::bg(), 55);
    tft.fillRect(S_WALL_X - 1, S_ROW_Y0 - 1, 5 * S_PITCH + 1, 5 * S_PITCH + 1, wallGround);
    for (uint8_t r = 0; r < Mo::ROWS; ++r) {
        const int16_t y = static_cast<int16_t>(S_ROW_Y0 + r * S_PITCH);
        const uint8_t cap = static_cast<uint8_t>(r + 1);
        for (uint8_t i = 0; i < cap; ++i) {
            const int16_t x = static_cast<int16_t>(S_LINE_RIGHT - cap * S_PITCH + i * S_PITCH);
            if (cap - 1 - i < pl.rowCount[r]) {
                drawTile(tft, x, y, S_CELL, pl.rowColour[r], false);
            } else {
                tft.fillRect(x, y, S_CELL, S_CELL, ground);
            }
        }
        for (uint8_t col = 0; col < Mo::COLOURS; ++col) {
            const int16_t x = static_cast<int16_t>(S_WALL_X + col * S_PITCH);
            const uint8_t colour = Mo::wallColour(r, col);
            if (pl.wall[r] & (1U << col)) {
                drawTile(tft, x, y, S_CELL, colour, false);
            } else {
                drawWallGhost(tft, x, y, S_CELL, colour, wallGround);
            }
        }
    }
    if (glow_[o] != Mo::NONE) {
        const int16_t x = static_cast<int16_t>(S_WALL_X + (glow_[o] % 5) * S_PITCH);
        const int16_t y = static_cast<int16_t>(S_ROW_Y0 + (glow_[o] / 5) * S_PITCH);
        tft.drawRect(x - 1, y - 1, S_CELL + 2, S_CELL + 2, TFT_WHITE);
    }
    const uint16_t floorGround = mix(ground, Ui::error(), 18);
    for (uint8_t k = 0; k < Mo::FLOOR_SLOTS; ++k) {
        const int16_t x = static_cast<int16_t>(SMALL.x + 6 + k * S_PITCH);
        const uint8_t t = k < pl.floorCount ? pl.floor[k] : Mo::NONE;
        if (t == Mo::TOKEN) {
            drawToken(tft, x, S_FLOOR_Y, S_CELL);
        } else if (t < Mo::COLOURS) {
            drawTile(tft, x, S_FLOOR_Y, S_CELL, t, false);
        } else {
            tft.fillRect(x, S_FLOOR_Y, S_CELL, S_CELL, floorGround);
        }
    }
    const int16_t cost = Mo::floorPenalty(pl.floorCount);
    if (cost) {
        snprintf(buf, sizeof(buf), "-%d", static_cast<int>(cost));
        tft.setTextColor(Ui::readOn(Ui::error(), Ui::panel()));
        tft.setTextDatum(MR_DATUM);
        tft.drawString(buf, SMALL.x + SMALL.w - 6, S_FLOOR_Y + S_CELL / 2 + 1, 1);
        tft.setTextDatum(TL_DATUM);
    }
}

void MosaicGame::drawStatus(Ui::Renderer& tft) {
    const Rect& b = STATUS_BOX;
    tft.fillRect(b.x, b.y, b.w, b.h, Ui::bg());
    tft.fillRoundRect(b.x, b.y, b.w, b.h, 6, Ui::surface());
    /* A strip of the five hues along the top, the table's one ornament. */
    const int16_t seg = static_cast<int16_t>((b.w - 12) / Mo::COLOURS);
    for (uint8_t c = 0; c < Mo::COLOURS; ++c) {
        tft.fillRect(b.x + 6 + c * seg, b.y + 4, seg - 1, 3, tileColour(c));
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted());
    /* An English literal is translated here; a composed line already is. */
    const char* status1 = tr(status1_);
    const char* status2 = tr(status2_);
    tft.drawString(status1, b.x + b.w / 2, b.y + 15, Ui::Type::Caption);
    char lines[3][Ui::WRAP_LINE_MAX];
    if (mode_ == Mode::Remote) {
        /* A nearby game keeps End game along the foot of the box, so the
         * message gets one line at font 2, or two at font 1. */
        const int16_t w = static_cast<int16_t>(b.w - 8);
        uint8_t n = Ui::wrapLines(tft, status2, w, Ui::Type::Text, lines, 1);
        tft.setTextColor(Ui::text());
        /* Above End game there is room for two lines of Latin letters and
         * one of Hindi's, which carry marks above and below (issue 175). */
        const uint8_t most = Lang::above(Ui::Type::Caption) + Lang::below(Ui::Type::Caption) > 0 ? 1 : 2;
        if (n <= 1) {
            tft.drawString(lines[0], b.x + b.w / 2, b.y + 29, 2);
        } else {
            n = Ui::wrapLines(tft, status2, w, Ui::Type::Caption, lines, most);
            const int16_t step = max<int16_t>(9, Lang::lineHeight(Ui::Type::Caption));
            for (uint8_t i = 0; i < n && i < most; ++i) {
                tft.drawString(lines[i], b.x + b.w / 2, b.y + 23 + i * step, Ui::Type::Caption);
            }
        }
        tft.setTextDatum(TL_DATUM);
        drawEndButton(tft);
        return;
    }
    /* As many lines as their pitch fits under the first line: two of Text
     * and three of Caption for Latin letters, as the box always held, and
     * one and two for Hindi's, whose second line of Text sat on the box's
     * foot (issue 175). A message longer than that many lines of Text is
     * set in Caption, as a long one always was. */
    const int16_t room = static_cast<int16_t>(b.y + b.h - (b.y + 24));
    int16_t pitch = max<int16_t>(15, Lang::lineHeight(Ui::Type::Text));
    const uint8_t textLines = static_cast<uint8_t>(max<int16_t>(1, room / pitch));
    uint8_t n = Ui::wrapLines(tft, status2, static_cast<int16_t>(b.w - 10), Ui::Type::Text, lines, textLines);
    uint8_t font = 2;
    if (n > textLines) {
        font = 1;
        pitch = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
        const uint8_t most = static_cast<uint8_t>(min<int16_t>(3, max<int16_t>(1, room / pitch)));
        n = Ui::wrapLines(tft, status2, static_cast<int16_t>(b.w - 10), Ui::Type::Caption, lines, most);
        if (n > most) n = most;
    }
    tft.setTextColor(Ui::text());
    const int16_t top = static_cast<int16_t>(b.y + 24 + (font == 2 && n == 1 ? 8 : 0));
    for (uint8_t i = 0; i < n && i < 3; ++i) {
        tft.drawString(lines[i], b.x + b.w / 2, top + i * pitch + pitch / 2, font);
    }
    tft.setTextDatum(TL_DATUM);
}

void MosaicGame::drawEndButton(Ui::Renderer& tft) {
    const bool asking = confirmUntilMs_ != 0;
    drawButton(tft, END_BUTTON, asking ? tr("Tap again to end") : tr("End game"),
               asking ? Ui::error() : Ui::panel(), 1);
}

uint16_t MosaicGame::regionsAt(const Rect& box) const {
    auto overlaps = [&](const Rect& r) {
        return box.x < r.x + r.w && r.x < box.x + box.w && box.y < r.y + r.h && r.y < box.y + box.h;
    };
    uint16_t out = 0;
    for (uint8_t i = 0; i < Mo::PLATES; ++i) {
        if (overlaps(plateBox(i))) out = static_cast<uint16_t>(out | (R_PLATE0 << i));
    }
    if (overlaps(MIDDLE_BOX)) out |= R_MIDDLE;
    if (overlaps(BIG_HEAD)) out |= R_HEAD;
    if (overlaps(ROWS_BOX)) out |= R_ROWS;
    if (overlaps(WALL_BOX)) out |= R_WALL;
    if (overlaps(FLOOR_BOX)) out |= R_FLOOR;
    if (overlaps(SMALL)) out |= R_SMALL;
    if (overlaps(STATUS_BOX)) out |= R_STATUS;
    return out;
}

#if GUME_HAS_NAV_KEYS
bool MosaicGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (phase_ == Phase::Lobby || phase_ == Phase::Help || phase_ == Phase::Result) return false;
    const uint16_t regions = regionsAt(box);
    if (!regions) return false;
    drawRegions(host.display(), regions);
    return true;
}
#endif
