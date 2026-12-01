// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Where everything on the Circuits screen is, once, for the flow and the
 * drawing alike: a hit test and the picture it tests against read the same
 * rectangle. Every clear rectangle is derived from these. */

#include "CircuitSim.h"
#include "engine/Game.h"
#include "ui/Ui.h"

namespace CircuitsLayout {

/* Top to bottom: the header line, the goal line, then the board with the
 * tray of parts beside it. */
constexpr int16_t HEADER_Y = 33;
constexpr int16_t HEADER_H = 17;
constexpr Rect LINE_RECT = {6, 52, 308, 18};

constexpr int16_t NODE_X0 = 24;
constexpr int16_t NODE_DX = 64;
constexpr int16_t NODE_Y0 = 96;
constexpr int16_t NODE_DY = 52;
/* A part's box on its edge: half its length along the edge, half across. */
constexpr int16_t HALF_ALONG = 15;
constexpr int16_t HALF_ACROSS = 13;
/* A battery's voltage is written this far off its edge, in font 1. */
constexpr int16_t VOLTS_OFF = 20;
constexpr int16_t FONT1_H = 8;

constexpr int16_t TRAY_X = 244;
constexpr int16_t TRAY_W = 72;
constexpr int16_t TRAY_Y = 76;
constexpr int16_t TRAY_STEP = 33;
constexpr int16_t TRAY_H = 29;
constexpr Rect POWER_RECT = {TRAY_X, 208, TRAY_W, 28};

/* A card of a lesson has the screen below the header to itself: the part on
 * a length of wire, its name, two lines about it, and the way on. */
constexpr Rect CARD_PART_RECT = {100, 78, 120, 46};
constexpr int16_t CARD_NAME_Y = 144;
constexpr int16_t CARD_TEXT_Y = 170;
constexpr int16_t CARD_TEXT_STEP = 18;
constexpr Rect CARD_NEXT_RECT = {110, 208, 100, 28};

constexpr int16_t BOARD_TOP = LINE_RECT.y + LINE_RECT.h;
/* Everything a puzzle draws, and so everything a new one clears. */
constexpr Rect BOARD_RECT = {0, BOARD_TOP, TRAY_X - 2, GAME_CANVAS_HEIGHT - BOARD_TOP};

constexpr int16_t nodeX(uint8_t col) { return static_cast<int16_t>(NODE_X0 + col * NODE_DX); }
constexpr int16_t nodeY(uint8_t row) { return static_cast<int16_t>(NODE_Y0 + row * NODE_DY); }

static_assert(HEADER_Y + HEADER_H <= LINE_RECT.y, "header and goal line overlap");
static_assert(LINE_RECT.y + LINE_RECT.h <= CARD_PART_RECT.y, "the part on a card reaches the line above it");
static_assert(CARD_TEXT_Y + CARD_TEXT_STEP + 8 <= CARD_NEXT_RECT.y, "the text on a card reaches its button");
static_assert(CARD_NEXT_RECT.y + CARD_NEXT_RECT.h <= GAME_CANVAS_HEIGHT, "the button on a card runs off the canvas");
static_assert(NODE_Y0 - VOLTS_OFF - FONT1_H / 2 >= BOARD_TOP, "a voltage label reaches the goal line");
static_assert(nodeY(Circuit::ROWS - 1) + HALF_ALONG <= GAME_CANVAS_HEIGHT, "the board runs off the canvas");
static_assert(nodeX(Circuit::COLS - 1) + HALF_ALONG <= BOARD_RECT.x + BOARD_RECT.w, "the board reaches the tray");
static_assert(TRAY_Y + 3 * TRAY_STEP + TRAY_H <= POWER_RECT.y, "the tray reaches the power button");
static_assert(POWER_RECT.y + POWER_RECT.h <= GAME_CANVAS_HEIGHT, "the power button runs off the canvas");
static_assert(TRAY_X + TRAY_W <= GAME_CANVAS_WIDTH, "the tray runs off the canvas");
static_assert(2 * HALF_ALONG < NODE_DY && 2 * HALF_ALONG < NODE_DX, "a part is longer than its edge");

struct EdgeBox {
    bool across;        // the edge runs left to right
    int16_t cx;
    int16_t cy;
    int16_t half;       // from the middle to either junction
};

constexpr EdgeBox edgeBox(uint8_t edge) {
    return Circuit::isHorizontal(edge)
        ? EdgeBox{true,
                  static_cast<int16_t>(nodeX(edge % (Circuit::COLS - 1)) + NODE_DX / 2),
                  nodeY(edge / (Circuit::COLS - 1)), NODE_DX / 2}
        : EdgeBox{false,
                  nodeX((edge - Circuit::H_EDGES) % Circuit::COLS),
                  static_cast<int16_t>(nodeY((edge - Circuit::H_EDGES) / Circuit::COLS) + NODE_DY / 2),
                  NODE_DY / 2};
}

/* The box a part is drawn in, which for a socket is also what is pressed. */
constexpr Rect partRect(uint8_t edge) {
    return Circuit::isHorizontal(edge)
        ? Rect{static_cast<int16_t>(edgeBox(edge).cx - HALF_ALONG),
               static_cast<int16_t>(edgeBox(edge).cy - HALF_ACROSS),
               2 * HALF_ALONG, 2 * HALF_ACROSS}
        : Rect{static_cast<int16_t>(edgeBox(edge).cx - HALF_ACROSS),
               static_cast<int16_t>(edgeBox(edge).cy - HALF_ALONG),
               2 * HALF_ACROSS, 2 * HALF_ALONG};
}

constexpr Rect trayRect(uint8_t index) {
    return Rect{TRAY_X, static_cast<int16_t>(TRAY_Y + index * TRAY_STEP), TRAY_W, TRAY_H};
}

}  // namespace CircuitsLayout
