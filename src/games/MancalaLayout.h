// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Every rectangle and colour on the Mancala screen, written once and shared
 * by MancalaGame.cpp (input), MancalaDraw.cpp and MancalaNet.cpp. For those
 * three files and nobody else. */

#include "games/MancalaRules.h"
#include "ui/Ui.h"

namespace MancalaArt {

/* The strip above the tray. */
inline constexpr Rect NEW_RECT{6, 34, 52, 26};
inline constexpr Rect MODE_RECT{62, 34, 84, 26};
inline constexpr Rect LEVEL_RECT{150, 34, 56, 26};
inline constexpr int16_t TALLY_RIGHT = 314;
inline constexpr int16_t TALLY_LEFT = LEVEL_RECT.x + LEVEL_RECT.w + 4;
/* Everything the buttons repaint over, shadows included. */
inline constexpr Rect BUTTON_STRIP{0, 32, TALLY_LEFT, 31};

/* The board. Slot 0..5 is the bottom row left to right and slot 7..12 the
 * top row right to left, so a pit and the one opposite it share a column
 * (MancalaRules.h draws the numbering). */
inline constexpr Rect BOARD_RECT{4, 63, 312, 175};
inline constexpr int16_t FRAME = 2;   // the tray's darker edge
inline constexpr Rect TRAY_RECT{BOARD_RECT.x + FRAME, BOARD_RECT.y + FRAME,
                                BOARD_RECT.w - 2 * FRAME, BOARD_RECT.h - 2 * FRAME};
inline constexpr int16_t PIT_W = 34;
inline constexpr int16_t PIT_H = 50;
inline constexpr int16_t PIT_GAP = 2;
inline constexpr int16_t PIT_X0 = 53;
inline constexpr int16_t TOP_Y = 80;
inline constexpr int16_t BOTTOM_Y = 172;
inline constexpr int16_t PIT_R = 10;
inline constexpr int16_t LABEL_H = 11;
inline constexpr int16_t RING = 2;          // a ring sits this far outside a pit or store
inline constexpr int16_t HALO = RING + 1;   // the plain ground a pit's paint starts with

inline constexpr int16_t STORE_W = 36;
inline constexpr Rect LEFT_STORE{10, TOP_Y, STORE_W, BOTTOM_Y + PIT_H - TOP_Y};
inline constexpr Rect RIGHT_STORE{274, TOP_Y, STORE_W, BOTTOM_Y + PIT_H - TOP_Y};

/* The two message lines, in the gap between the rows. Derived from the rows
 * so that clearing it can never take a pit's halo with it. */
inline constexpr Rect MESSAGE_RECT{PIT_X0, TOP_Y + PIT_H + HALO, 6 * PIT_W + 5 * PIT_GAP,
                                   BOTTOM_Y - HALO - (TOP_Y + PIT_H + HALO)};

static_assert(PIT_X0 - HALO > LEFT_STORE.x + LEFT_STORE.w + HALO,
              "pits overlap the left store");
static_assert(PIT_X0 + 6 * PIT_W + 5 * PIT_GAP + HALO < RIGHT_STORE.x - HALO,
              "pits overlap the right store");
static_assert(LEFT_STORE.x - HALO >= TRAY_RECT.x, "the left store's halo leaves the tray");
static_assert(RIGHT_STORE.x + STORE_W + HALO <= TRAY_RECT.x + TRAY_RECT.w,
              "the right store's halo leaves the tray");
static_assert(BOTTOM_Y + PIT_H + HALO + LABEL_H <= TRAY_RECT.y + TRAY_RECT.h,
              "the bottom labels run off the tray");
static_assert(TOP_Y - HALO - LABEL_H >= TRAY_RECT.y, "the top labels run off the tray");
static_assert(BOARD_RECT.y + BOARD_RECT.h <= GAME_CANVAS_HEIGHT, "the tray runs off the canvas");
static_assert(MESSAGE_RECT.h >= 30, "no room for two message lines");
static_assert(BUTTON_STRIP.y + BUTTON_STRIP.h <= BOARD_RECT.y, "the buttons' strip reaches the tray");

/* The lobby: one row a console, under the buttons, above the footnote. */
inline constexpr int16_t LOBBY_Y = 70;
inline constexpr int16_t LOBBY_ROW_H = 30;
inline constexpr int16_t LOBBY_PITCH = 36;
inline constexpr uint8_t LOBBY_ROWS = 4;
static_assert(LOBBY_Y + (LOBBY_ROWS - 1) * LOBBY_PITCH + LOBBY_ROW_H + Ui::BUTTON_SHADOW_DY <=
                  GAME_CANVAS_HEIGHT - 14,
              "the last lobby row runs into the footnote");

inline constexpr Rect lobbyRowRect(uint8_t row) {
    return Rect{6, static_cast<int16_t>(LOBBY_Y + row * LOBBY_PITCH), 308, LOBBY_ROW_H};
}

inline Rect pitRect(uint8_t slot) {
    const bool bottom = slot < Mancala::STORE0;
    const uint8_t col = bottom ? slot : static_cast<uint8_t>(2 * Mancala::PITS - slot);
    return Rect{static_cast<int16_t>(PIT_X0 + col * (PIT_W + PIT_GAP)),
                bottom ? BOTTOM_Y : TOP_Y, PIT_W, PIT_H};
}

inline Rect labelRect(uint8_t slot) {
    const Rect p = pitRect(slot);
    const int16_t y = slot < Mancala::STORE0 ? static_cast<int16_t>(p.y + p.h + HALO)
                                             : static_cast<int16_t>(p.y - HALO - LABEL_H);
    return Rect{p.x, y, p.w, LABEL_H};
}

inline Rect storeRect(uint8_t player) {
    return player == 0 ? RIGHT_STORE : LEFT_STORE;
}

/* The board is art, fixed in every theme like Go's wood and Chess's squares:
 * a walnut tray, darker hollows with a lighter rim, and glass beads. The ink
 * on the wood is cream and gold, chosen against the wood rather than taken
 * from the palette, for the same reason. */
inline uint16_t woodFrame() { return Ui::rgb(84, 50, 24); }
inline uint16_t wood() { return Ui::rgb(140, 88, 46); }
inline uint16_t woodSheen() { return Ui::rgb(176, 120, 70); }
inline uint16_t hollow() { return Ui::rgb(74, 42, 20); }
inline uint16_t hollowShade() { return Ui::rgb(52, 29, 12); }
inline uint16_t rim() { return Ui::rgb(196, 140, 84); }
inline uint16_t cream() { return Ui::rgb(252, 240, 216); }
inline uint16_t gold() { return Ui::rgb(255, 206, 96); }
inline uint16_t glow() { return Ui::rgb(120, 230, 255); }

/* What sets a slot's look apart from its seeds. */
enum Look : uint8_t {
    LOOK_PLAIN = 0,
    LOOK_FROM = 1,    // the pit the last move was sown from: a gold ring
    LOOK_LANDED = 2,  // the slot the latest seed fell into: a cyan ring
    LOOK_TURN = 4,    // a store whose owner is to move, or who won: its name in gold
};

}  // namespace MancalaArt
