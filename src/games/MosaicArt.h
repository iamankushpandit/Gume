// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "games/MosaicRules.h"
#include "ui/Ui.h"

/* Mosaic's geometry and colours, written once. Every rectangle a region is
 * cleared with, drawn in or hit-tested against comes from here, so the clear
 * box and the drawing cannot drift apart (the root CLAUDE.md's TimeGame
 * story). A fixed 320x240 landscape canvas, like every playable game.
 *
 *   y 30..82    five plates, and the middle on the right
 *   y 84..238   the large board (left) and the small board + status (right)
 *
 * The five tile hues are fixed, not themed: they are the game, the way
 * Cinnamon's pads are. Each also carries its own small motif -- a diamond, a
 * sun, a cross, a ring, four dots -- so a player who cannot tell two hues
 * apart can still tell the tiles apart. Everything else on the table is drawn
 * in the theme's own roles. */
namespace MosaicArt {

// ---- tiles ----
uint16_t tileColour(uint8_t c);
uint16_t tileLight(uint8_t c);
uint16_t tileDark(uint8_t c);
uint16_t motifColour(uint8_t c);
const char* colourName(uint8_t c);
/** `a` moved `pct` percent of the way towards `b`, per channel in 565. */
uint16_t mix(uint16_t a, uint16_t b, uint8_t pct);

/** A tile with its bevel and motif. `stop` makes it a fill and an outline of
 *  one rectangle, which is what the d-pad's selector stops on; a tile that is
 *  only looked at (a wall, the small board) must not be one. */
void drawTile(Ui::Renderer& tft, int16_t x, int16_t y, int16_t s, uint8_t colour, bool stop);
/** The start token: an ivory tile with a gold star. Never a stop -- it is
 *  taken with the middle's tiles, never on its own. */
void drawToken(Ui::Renderer& tft, int16_t x, int16_t y, int16_t s);
/** An empty wall place: the colour that belongs there, faded into `ground`. */
void drawWallGhost(Ui::Renderer& tft, int16_t x, int16_t y, int16_t s, uint8_t colour,
                   uint16_t ground);

// ---- the plates ----
constexpr int16_t PLATE_TOP = 33;
constexpr int16_t PLATE_BOX = 48;
constexpr int16_t PLATE_CY = PLATE_TOP + PLATE_BOX / 2;      // 57
constexpr int16_t PLATE_R = 23;
constexpr int16_t PLATE_X0 = 27;
constexpr int16_t PLATE_PITCH = 48;
constexpr int16_t PLATE_TILE = 14;
constexpr int16_t PLATE_TILE_PITCH = 16;
constexpr int16_t plateCx(uint8_t i) { return static_cast<int16_t>(PLATE_X0 + i * PLATE_PITCH); }
constexpr Rect plateBox(uint8_t i) {
    return Rect{static_cast<int16_t>(plateCx(i) - PLATE_BOX / 2), PLATE_TOP, PLATE_BOX, PLATE_BOX};
}
constexpr Rect plateTile(uint8_t i, uint8_t k) {
    return Rect{static_cast<int16_t>(plateCx(i) - 15 + (k % 2) * PLATE_TILE_PITCH),
                static_cast<int16_t>(PLATE_CY - 15 + (k / 2) * PLATE_TILE_PITCH), PLATE_TILE,
                PLATE_TILE};
}
/* The tile block's corner must sit inside the plate's face (radius
 * PLATE_R - 2). Tiles are rounded by 3px, which brings the corner in by
 * about one pixel on the diagonal. */
static_assert(14 * 14 * 2 < (PLATE_R - 2) * (PLATE_R - 2), "plate tiles poke out of the plate");

// ---- the middle ----
constexpr Rect MIDDLE_BOX{plateBox(Mo::PLATES - 1).x + PLATE_BOX + 4, PLATE_TOP, 72, PLATE_BOX};
constexpr int16_t CHIP = 20;
constexpr int16_t CHIP_PITCH = 23;
/** Slots 0..4 hold the colours, slot 5 the start token. */
constexpr Rect middleChip(uint8_t slot) {
    return Rect{static_cast<int16_t>(MIDDLE_BOX.x + 3 + (slot % 3) * CHIP_PITCH),
                static_cast<int16_t>(MIDDLE_BOX.y + 3 + (slot / 3) * CHIP_PITCH), CHIP, CHIP};
}
static_assert(MIDDLE_BOX.x + MIDDLE_BOX.w <= 320, "the middle runs off the canvas");
static_assert(3 + 2 * CHIP_PITCH + CHIP <= MIDDLE_BOX.w, "middle chips overrun their box");

// ---- the large board ----
constexpr Rect BIG{2, 84, 198, 154};
constexpr Rect BIG_HEAD{BIG.x, BIG.y, BIG.w, 18};
constexpr int16_t CELL = 16;
constexpr int16_t PITCH = 18;
constexpr int16_t ROW_Y0 = BIG_HEAD.y + BIG_HEAD.h + 4;          // 106
constexpr int16_t LINE_RIGHT = 98;                                // pattern rows end here
constexpr int16_t WALL_X = 106;
constexpr int16_t rowY(uint8_t r) { return static_cast<int16_t>(ROW_Y0 + r * PITCH); }
/** The row as one stop: what is pressed to put tiles there. */
constexpr Rect rowRect(uint8_t r) {
    return Rect{static_cast<int16_t>(LINE_RIGHT - (r + 1) * PITCH), static_cast<int16_t>(rowY(r) - 1),
                static_cast<int16_t>((r + 1) * PITCH + 2), PITCH};
}
/** Slot `i` of row `r`, counted from the left. Tiles fill from the right. */
constexpr Rect rowSlot(uint8_t r, uint8_t i) {
    return Rect{static_cast<int16_t>(rowRect(r).x + 2 + i * PITCH), rowY(r), CELL, CELL};
}
constexpr Rect wallCell(uint8_t r, uint8_t col) {
    return Rect{static_cast<int16_t>(WALL_X + col * PITCH), rowY(r), CELL, CELL};
}
/** A press on a wall row means that row, too: young players aim at the wall. */
constexpr Rect wallRowHit(uint8_t r) {
    return Rect{WALL_X - 2, static_cast<int16_t>(rowY(r) - 1), 5 * PITCH + 2, PITCH};
}
constexpr Rect ROWS_BOX{BIG.x + 4, static_cast<int16_t>(ROW_Y0 - 2), WALL_X - 2 - (BIG.x + 4),
                        5 * PITCH + 2};
constexpr Rect WALL_BOX{WALL_X - 2, static_cast<int16_t>(ROW_Y0 - 2), 5 * PITCH + 2, 5 * PITCH + 2};
constexpr int16_t FLOOR_Y = static_cast<int16_t>(ROW_Y0 + 5 * PITCH + 4);   // 200
constexpr Rect floorSlot(uint8_t k) {
    return Rect{static_cast<int16_t>(BIG.x + 6 + k * PITCH), FLOOR_Y, CELL, CELL};
}
/** The floor as one stop, its cost labels included. */
constexpr Rect FLOOR_HIT{BIG.x + 4, static_cast<int16_t>(FLOOR_Y - 2), Mo::FLOOR_SLOTS * PITCH + 2, 30};
constexpr Rect FLOOR_BOX{BIG.x + 4, static_cast<int16_t>(FLOOR_Y - 2), BIG.w - 8, 32};
static_assert(rowRect(Mo::ROWS - 1).x >= ROWS_BOX.x, "row 5 starts left of its box");
static_assert(rowRect(0).x + rowRect(0).w <= WALL_BOX.x, "rows run into the wall");
static_assert(WALL_BOX.x + WALL_BOX.w <= BIG.x + BIG.w, "the wall runs off its board");
static_assert(ROWS_BOX.y >= BIG_HEAD.y + BIG_HEAD.h, "rows climb into the header");
static_assert(FLOOR_BOX.y >= ROWS_BOX.y + ROWS_BOX.h, "the floor overlaps the rows");
static_assert(FLOOR_BOX.y + FLOOR_BOX.h <= BIG.y + BIG.h, "the floor runs off its board");

// ---- the small board ----
constexpr Rect SMALL{BIG.x + BIG.w + 4, BIG.y, 320 - 2 - (BIG.x + BIG.w + 4), 92};
constexpr int16_t S_CELL = 8;
constexpr int16_t S_PITCH = 10;
constexpr int16_t S_ROW_Y0 = SMALL.y + 20;
constexpr int16_t S_LINE_RIGHT = SMALL.x + 55;
constexpr int16_t S_WALL_X = S_LINE_RIGHT + 4;
constexpr int16_t S_FLOOR_Y = static_cast<int16_t>(S_ROW_Y0 + 5 * S_PITCH + 4);
static_assert(S_WALL_X + 5 * S_PITCH <= SMALL.x + SMALL.w, "small wall runs off its board");
static_assert(S_FLOOR_Y + S_CELL <= SMALL.y + SMALL.h - 2, "small floor runs off its board");

// ---- the status box ----
constexpr Rect STATUS_BOX{SMALL.x, static_cast<int16_t>(SMALL.y + SMALL.h + 4), SMALL.w,
                      static_cast<int16_t>(BIG.y + BIG.h - (SMALL.y + SMALL.h + 4))};

/** End game, in a nearby game: along the foot of the status box, which then
 *  keeps two short lines above it. */
constexpr Rect END_BUTTON{static_cast<int16_t>(STATUS_BOX.x + 8), static_cast<int16_t>(STATUS_BOX.y + STATUS_BOX.h - 23),
                          static_cast<int16_t>(STATUS_BOX.w - 16), 19};

// ---- the lobby, How to play and the result card ----
constexpr Rect LOBBY_CPU{168, 36, 140, 30};
constexpr Rect LOBBY_TWO{168, 70, 140, 30};
constexpr Rect LOBBY_HELP{168, 104, 140, 26};
/** The consoles in the room, one row each, under the three ways to play. */
constexpr Rect lobbyRow(uint8_t i) {
    return Rect{168, static_cast<int16_t>(138 + i * 32), 140, 28};
}
/** What Nearby is doing, or what the last nearby game ended with. */
constexpr Rect LOBBY_NOTE{164, 202, 152, 20};
static_assert(LOBBY_HELP.y + LOBBY_HELP.h + 4 <= lobbyRow(0).y, "the rows climb into How to play");
static_assert(lobbyRow(1).y + lobbyRow(1).h + 4 <= LOBBY_NOTE.y, "the rows run into the note");
constexpr Rect HELP_BACK{120, 206, 80, 28};
constexpr Rect RESULT_CARD{24, 40, 272, 194};
constexpr Rect RESULT_AGAIN{RESULT_CARD.x + 16, RESULT_CARD.y + RESULT_CARD.h - 40, 116, 30};
constexpr Rect RESULT_MENU{RESULT_CARD.x + RESULT_CARD.w - 16 - 116, RESULT_CARD.y + RESULT_CARD.h - 40,
                           116, 30};

/** A rounded button: shadow, face, a top highlight, and the label centred.
 *  The face is a fill and an outline of one rectangle. */
void drawButton(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t face, uint8_t font = 2);

}   // namespace MosaicArt
