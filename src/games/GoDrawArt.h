// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "GoGame.h"

/* What Go's drawing files share: the constants every rectangle is derived
 * from, and the board's own colours. Internal to GoLayout.cpp, GoDraw.cpp and
 * GoPanel.cpp; nothing else includes it. */

namespace GoArt {

// ---- the board: every rectangle below is derived from these ----------------
inline constexpr int16_t BX = 5;
inline constexpr int16_t BY = 34;
inline constexpr int16_t STEP_SMALL = 23;    // 9x9: eight gaps
inline constexpr int16_t MARGIN_SMALL = 9;
inline constexpr int16_t STEP_BIG = 10;      // 19x19: eighteen gaps
inline constexpr int16_t MARGIN_BIG = 6;
inline constexpr int16_t PANEL_GAP = 4;
inline constexpr int16_t BOX_SMALL = 8 * STEP_SMALL + 2 * MARGIN_SMALL;
inline constexpr int16_t BOX_BIG = 18 * STEP_BIG + 2 * MARGIN_BIG;
static_assert(BY + BOX_SMALL <= GAME_CANVAS_HEIGHT, "the 9x9 board falls off the canvas");
static_assert(BY + BOX_BIG <= GAME_CANVAS_HEIGHT, "the 19x19 board falls off the canvas");
static_assert(GAME_CANVAS_WIDTH - (BX + BOX_SMALL + PANEL_GAP) - 4 >= 100,
              "the 9x9 panel is too narrow for Captured");
static_assert(GAME_CANVAS_WIDTH - (BX + BOX_BIG + PANEL_GAP) - 4 >= 100,
              "the 19x19 panel is too narrow for the magnifier");

/* The 9x9 panel, top to bottom. */
inline constexpr int16_t TURN_Y = 34, TURN_H = 22;
inline constexpr int16_t CAPT_Y = 60, CAPT_H = 32;
inline constexpr int16_t INFO_Y = 96, INFO_H = 34;
/* The info box's message: up to two lines of font 1 (8px tall), 12px apart,
 * inside the box's 1px border with daylight above and below. */
inline constexpr uint8_t INFO_LINES = 2;
inline constexpr int16_t INFO_FONT_H = 8, INFO_LINE_H = 12, INFO_PAD_X = 6;
static_assert((INFO_LINES - 1) * INFO_LINE_H + INFO_FONT_H <= INFO_H - 2 * 4,
              "the info box's two lines do not fit inside its border");
inline constexpr int16_t PASS_Y = 136, PASS_H = 26;
inline constexpr int16_t UNDO_Y = 166, UNDO_H = 24;
inline constexpr int16_t ACTION_Y = 194, ACTION_H = 26;
static_assert(ACTION_Y + ACTION_H + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "End's shadow falls off the canvas");

/* The 19x19 panel: the magnifier takes the captures' and the info box's
 * room, Place is a button of its own, Pass and Undo share a row. */
inline constexpr int16_t BTURN_Y = 34, BTURN_H = 18;
inline constexpr int16_t MAG_Y = 56, MAG_CELL = 18, MAG_CELLS = 5, MAG_H = MAG_CELL * MAG_CELLS;
inline constexpr int16_t PLACE_Y = 150, PLACE_H = 22;
inline constexpr int16_t BPASS_Y = 176, BPASS_H = 20;
inline constexpr int16_t BACTION_Y = 200, BACTION_H = 22;
static_assert(MAG_Y + MAG_H <= PLACE_Y, "the magnifier runs into Place");
static_assert(BACTION_Y + BACTION_H + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "End's shadow falls off the canvas on 19x19");

/* The lobby. */
/* A chip is Ui::CHIP_H tall: the least that holds its label and its value
 * clear of its own outline (Ui::drawChip). It was 26, and the value's cell
 * ran out of the bottom of the box. Two rows up from where it was, so the
 * rows below keep their place. */
inline constexpr int16_t CHIP_Y = 34, CHIP_H = Ui::CHIP_H;
inline constexpr int16_t ROW_Y = 70, ROW_H = 31, ROW_PITCH = 36;

/* The result card, over the board. */
inline constexpr Rect RESULT_RECT{30, 46, 260, 176};

// ---- portrait: the same pieces on the turned canvas, the board on top ------
//
// 9x9 takes a step a pixel smaller than landscape's, which is what leaves
// 87px under the board for the panel: the turn and the captures side by
// side, the info box across the width, and Pass, Undo and End in one row.
// 19x19 keeps its step -- it is already the smallest a finger can aim at --
// and puts the magnifier on the left under the board, with the turn, Place,
// Pass and Undo, and End stacked beside it.
inline constexpr int16_t P_W = GAME_CANVAS_HEIGHT, P_H = GAME_CANVAS_WIDTH;
inline constexpr int16_t P_STEP_SMALL = 22;
inline constexpr int16_t P_BOX_SMALL = 8 * P_STEP_SMALL + 2 * MARGIN_SMALL;
inline constexpr int16_t P_BY_SMALL = 33, P_BY_BIG = 32;
inline constexpr int16_t P_BX_SMALL = (P_W - P_BOX_SMALL) / 2;
inline constexpr int16_t P_BX_BIG = (P_W - BOX_BIG) / 2;
inline constexpr int16_t P_X = 8, P_PANEL_W = P_W - 2 * P_X;
/* 9x9 */
inline constexpr int16_t P_ROW1_Y = P_BY_SMALL + P_BOX_SMALL + 4, P_ROW1_H = 22;
inline constexpr int16_t P_HALF_W = (P_PANEL_W - 8) / 2;
inline constexpr int16_t P_INFO_Y = P_ROW1_Y + P_ROW1_H + 3;
inline constexpr int16_t P_BUTTON_Y = P_INFO_Y + INFO_H + 3, P_BUTTON_H = 24;
inline constexpr int16_t P_PASS_W = 64, P_GAP = 4;
inline constexpr int16_t P_END_W = P_PANEL_W - 2 * P_PASS_W - 2 * P_GAP;
static_assert(TOP_BAR_HEIGHT < P_BY_SMALL && TOP_BAR_HEIGHT < P_BY_BIG,
              "portrait's board runs into the top bar");
static_assert(P_BUTTON_Y + P_BUTTON_H + Ui::BUTTON_SHADOW_DY <= P_H,
              "portrait's 9x9 buttons fall off the canvas");
static_assert(P_HALF_W >= 100, "portrait's turn box is narrower than landscape's text needs");
static_assert(P_END_W - 12 >= 64, "End's row is too narrow for 'New game' at font 2");
/* 19x19 */
inline constexpr int16_t P_BIG_Y = P_BY_BIG + BOX_BIG + 4;
inline constexpr int16_t P_COL_X = P_X + MAG_H + 6, P_COL_W = P_X + P_PANEL_W - P_COL_X;
inline constexpr int16_t P_BTURN_Y = P_BIG_Y, P_PLACE_Y = P_BIG_Y + BTURN_H + 3;
inline constexpr int16_t P_BPASS_Y = P_PLACE_Y + PLACE_H + 3;
inline constexpr int16_t P_BACTION_Y = P_BPASS_Y + BPASS_H + 3, P_BACTION_H = 20;
static_assert(P_BIG_Y + MAG_H <= P_H, "portrait's magnifier falls off the canvas");
static_assert(P_BACTION_Y + P_BACTION_H + Ui::BUTTON_SHADOW_DY <= P_H,
              "portrait's 19x19 End falls off the canvas");
static_assert(P_COL_W >= GAME_CANVAS_WIDTH - (BX + BOX_BIG + PANEL_GAP) - 4,
              "portrait's 19x19 column is narrower than landscape's panel");
/* The lobby: taller rows, the same order. */
inline constexpr int16_t P_ROW_H = 36, P_ROW_PITCH = 42;
/* Where 19x19 is offered the Board chip takes a second row of chips. */
inline constexpr int16_t P_CHIP_GAP = 4;
inline constexpr int16_t P_ROW_Y_BIG = CHIP_Y + 2 * CHIP_H + P_CHIP_GAP + 8, P_ROW_PITCH_BIG = 40;
/* Two rows for playing here and three consoles, above the note's two lines. */
static_assert(ROW_Y + 4 * P_ROW_PITCH + P_ROW_H + Ui::BUTTON_SHADOW_DY <= P_H - 4 - 2 * 11 &&
                  P_ROW_Y_BIG + 4 * P_ROW_PITCH_BIG + P_ROW_H + Ui::BUTTON_SHADOW_DY <= P_H - 4 - 11,
              "portrait's lobby rows run into its note");
/* The result card: over the board, as wide as the canvas allows. */
inline constexpr Rect P_RESULT_RECT{10, 46, P_W - 20, 176};
static_assert(P_RESULT_RECT.y + P_RESULT_RECT.h + Ui::BUTTON_SHADOW_DY <= P_H &&
                  P_RESULT_RECT.x + P_RESULT_RECT.w + 2 <= P_W,
              "portrait's result card leaves the canvas");

// ---- colours: board art, fixed in every theme like Chess's squares ----------
inline uint16_t wood()      { return Ui::rgb(196, 152, 88); }
inline uint16_t grid()      { return Ui::rgb(92, 66, 34); }
inline uint16_t blackFill() { return Ui::rgb(38, 38, 48); }
inline uint16_t blackEdge() { return Ui::rgb(96, 96, 112); }
inline uint16_t whiteFill() { return Ui::rgb(244, 241, 232); }
inline uint16_t whiteEdge() { return Ui::rgb(150, 145, 132); }
inline uint16_t marker()    { return Ui::rgb(247, 61, 82); }
/* The ghost's ring: cyan, which is none of the board's own colours. */
inline uint16_t hilite()    { return Ui::rgb(120, 230, 255); }

inline uint16_t mix(uint16_t a, uint16_t b) {
    /* Halfway between two RGB565 colours, channel by channel. */
    const uint16_t r = static_cast<uint16_t>((((a >> 11) & 0x1F) + ((b >> 11) & 0x1F)) / 2);
    const uint16_t g = static_cast<uint16_t>((((a >> 5) & 0x3F) + ((b >> 5) & 0x3F)) / 2);
    const uint16_t bl = static_cast<uint16_t>(((a & 0x1F) + (b & 0x1F)) / 2);
    return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

inline constexpr char COLS[] = "ABCDEFGHJKLMNOPQRST";   // no I, as on a real board

}   // namespace GoArt
