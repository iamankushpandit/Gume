// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicroPolyGame.h"
#include "ui/Lang.h"
#include "ui/Stops.h"
#include "engine/PeerNames.h"

using Lang::tr;
using Lang::trc;

/* Board geometry and every pixel of MicroPoly.
 *
 * Nothing on the board repaints wholesale during play. Each of the 24 squares
 * is drawn by an idempotent function that paints its whole box -- paper,
 * colour band, houses, owner, tokens -- so a move repaints the squares it
 * touched and nothing else. The middle of the board is three parts (banner,
 * card, dice) and the panel four (players, news, buttons), each repainted
 * only when what it shows changed. A full repaint is for entering the screen
 * and starting a game.
 *
 * The board's colours are board art, fixed in every theme like Chess's
 * squares and Backgammon's felt: a property game's colour groups ARE the
 * game. The panel beside it follows the theme. */

namespace {

// ---- the board: every rectangle below is derived from these ----------------
constexpr int16_t CELL = 29;
constexpr int16_t BX = 4;
constexpr int16_t BY = 33;
constexpr int16_t BOARD_PX = 7 * CELL;
constexpr int16_t BAND = 7;          // a street's colour band
constexpr int16_t TOKEN_R = 4;

constexpr int16_t MID_X = BX + CELL;
constexpr int16_t MID_Y = BY + CELL;
constexpr int16_t MID_W = 5 * CELL;
constexpr Rect BANNER_RECT{MID_X + 4, MID_Y + 3, MID_W - 8, 25};
constexpr Rect CARD_RECT{MID_X + 4, MID_Y + 31, MID_W - 8, 79};
constexpr Rect DICE_RECT{MID_X + 4, MID_Y + 112, MID_W - 8, 31};
static_assert(BY + BOARD_PX <= GAME_CANVAS_HEIGHT, "the board falls off the canvas");
static_assert(DICE_RECT.y + DICE_RECT.h <= MID_Y + MID_W, "the dice spill onto the squares");
static_assert(CARD_RECT.y + CARD_RECT.h <= DICE_RECT.y, "the card runs into the dice");
/* At the end the dice are done with, and the standings take their place too. */
constexpr Rect STANDINGS_RECT{CARD_RECT.x, CARD_RECT.y, CARD_RECT.w,
                              static_cast<int16_t>(DICE_RECT.y + DICE_RECT.h - CARD_RECT.y)};
constexpr int16_t STANDING_H = 18;   // two lines of font 1 a player
static_assert(38 + 4 * STANDING_H <= STANDINGS_RECT.h, "four players' standings do not fit");

constexpr int16_t PANEL_X = BX + BOARD_PX + 5;
constexpr int16_t PANEL_W = GAME_CANVAS_WIDTH - PANEL_X - 4;
constexpr int16_t ROW_H = 21;
constexpr Rect NEWS_RECT{PANEL_X, 34 + 4 * ROW_H, PANEL_W, 34};
constexpr Rect PRIMARY_RECT{PANEL_X, 154, PANEL_W - Ui::BUTTON_SHADOW_DX, 24};
constexpr Rect SECONDARY_RECT{PANEL_X, 182, PANEL_W - Ui::BUTTON_SHADOW_DX, 22};
constexpr int16_t SPLIT_GAP = 4;
constexpr int16_t SPLIT_W = (SECONDARY_RECT.w - SPLIT_GAP) / 2;
constexpr Rect SECONDARY_LEFT{PANEL_X, 182, SPLIT_W, 22};
constexpr Rect BANK_RECT{static_cast<int16_t>(PANEL_X + SECONDARY_RECT.w - SPLIT_W), 182, SPLIT_W, 22};
constexpr Rect ACTION_RECT{PANEL_X, 208, PANEL_W - Ui::BUTTON_SHADOW_DX, 22};
static_assert(PANEL_W >= 100, "the panel cannot hold a name and its money");
static_assert(NEWS_RECT.y + NEWS_RECT.h <= PRIMARY_RECT.y, "the news runs into the buttons");
static_assert(ACTION_RECT.y + ACTION_RECT.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "End game's shadow falls off the canvas");

// ---- colours: board art ------------------------------------------------------
uint16_t paper()     { return Ui::rgb(250, 245, 228); }
uint16_t ink()       { return Ui::rgb(34, 40, 52); }
uint16_t felt()      { return Ui::rgb(196, 228, 200); }
uint16_t feltDark()  { return Ui::rgb(150, 196, 158); }
uint16_t banner()    { return Ui::rgb(206, 38, 48); }
uint16_t bannerLow() { return Ui::rgb(120, 20, 28); }
uint16_t gold()      { return Ui::rgb(246, 196, 40); }
uint16_t goldEdge()  { return Ui::rgb(170, 120, 20); }
uint16_t lucky()     { return Ui::rgb(124, 72, 196); }
uint16_t hilite()    { return Ui::rgb(0, 190, 255); }
uint16_t house()     { return Ui::rgb(40, 170, 80); }
uint16_t tower()     { return Ui::rgb(214, 40, 48); }

uint16_t mixColour(uint16_t a, uint16_t b) {
    /* Halfway between two 565 colours, for a soft tint behind a corner. */
    const uint16_t r = static_cast<uint16_t>((((a >> 11) & 0x1F) + ((b >> 11) & 0x1F)) / 2);
    const uint16_t g = static_cast<uint16_t>((((a >> 5) & 0x3F) + ((b >> 5) & 0x3F)) / 2);
    const uint16_t bl = static_cast<uint16_t>(((a & 0x1F) + (b & 0x1F)) / 2);
    return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

/* Which side of the ring a square is on: 0 bottom, 1 left, 2 top, 3 right,
 * 4 for a corner. The colour band faces the middle of the board. */
uint8_t sideOf(uint8_t q) {
    if (q % 6 == 0) return 4;
    return static_cast<uint8_t>(q / 6);
}

void drawCoin(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r) {
    tft.fillCircle(cx, cy, r, gold());
    tft.drawCircle(cx, cy, r, goldEdge());
    if (r >= 5) tft.drawCircle(cx, cy, r - 2, goldEdge());
}

/* ---- the board seen from above ------------------------------------------------
 * Everything on a square is drawn as if looked down on from a little in
 * front: a lit top, a darker face or rim towards the player, and a shadow
 * falling down and to the right. Shapes and three tones of one colour, no
 * images, so it costs a few hundred bytes of code and looks the same at any
 * scale. */
uint16_t darker(uint16_t c) { return mixColour(c, Ui::rgb(0, 0, 0)); }
uint16_t lighter(uint16_t c) { return mixColour(c, Ui::rgb(255, 255, 255)); }
/* A shadow on `ground`: a quarter of the way to dark. */
uint16_t shadowOn(uint16_t ground) { return mixColour(ground, darker(ground)); }

/* A coin lying flat: its shadow, its rim, its face, a glint. */
void drawThickCoin(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint16_t ground) {
    tft.fillCircle(cx + 2, cy + 3, r, shadowOn(ground));
    tft.fillCircle(cx, cy + 2, r, goldEdge());
    tft.fillCircle(cx, cy, r, gold());
    if (r >= 5) tft.drawCircle(cx, cy, r - 2, goldEdge());
    tft.fillCircle(static_cast<int16_t>(cx - r / 2), static_cast<int16_t>(cy - r / 2), 1, lighter(gold()));
}

/* Jail: a stone cell looked down into -- the tops of its walls, the dark
 * floor inside, round bars catching the light. */
void drawJailArt(Ui::Renderer& tft, int16_t ox, int16_t oy, uint16_t ground) {
    const uint16_t stone = Ui::rgb(176, 176, 188);
    const uint16_t face = Ui::rgb(112, 112, 126);
    tft.fillRect(ox + 8, oy + 6, 17, 15, shadowOn(ground));
    tft.fillRect(ox + 5, oy + 3, 17, 14, stone);
    tft.fillRect(ox + 5, oy + 17, 17, 3, face);
    tft.drawFastHLine(ox + 5, oy + 3, 17, lighter(stone));
    tft.fillRect(ox + 8, oy + 6, 11, 9, Ui::rgb(70, 58, 66));
    tft.fillRect(ox + 8, oy + 12, 11, 3, Ui::rgb(96, 82, 90));
    for (int16_t i = 0; i < 4; ++i) {
        const int16_t bx = static_cast<int16_t>(ox + 9 + i * 3);
        tft.drawFastVLine(bx, oy + 5, 11, Ui::rgb(232, 232, 240));
        tft.drawFastVLine(bx + 1, oy + 5, 11, Ui::rgb(90, 90, 104));
    }
    tft.drawFastHLine(ox + 8, oy + 6, 11, Ui::rgb(232, 232, 240));
}

/* Go to Jail: a police car from above, nose to the left -- windscreen and
 * rear window, white doors, a red and blue light bar on the roof. */
void drawPoliceCarArt(Ui::Renderer& tft, int16_t ox, int16_t oy, uint16_t ground) {
    const uint16_t body = Ui::rgb(40, 62, 150);
    const uint16_t glass = Ui::rgb(150, 200, 235);
    tft.fillRoundRect(ox + 5, oy + 10, 22, 13, 4, shadowOn(ground));
    for (int16_t wx : {6, 18}) {   // the wheels show under the body
        tft.fillRect(ox + wx, oy + 7, 4, 2, ink());
        tft.fillRect(ox + wx, oy + 20, 4, 2, ink());
    }
    tft.fillRoundRect(ox + 3, oy + 8, 22, 13, 4, body);
    tft.fillRect(ox + 10, oy + 8, 8, 13, Ui::rgb(250, 250, 250));
    tft.fillRect(ox + 6, oy + 10, 3, 9, glass);
    tft.fillRect(ox + 20, oy + 10, 2, 9, glass);
    tft.drawFastHLine(ox + 5, oy + 9, 18, lighter(body));
    tft.fillRect(ox + 12, oy + 10, 4, 4, Ui::rgb(226, 40, 40));
    tft.fillRect(ox + 12, oy + 15, 4, 4, Ui::rgb(40, 96, 236));
}

/* Start: an arrow painted thick on the ground, pointing the way tokens go. */
void drawStartArt(Ui::Renderer& tft, int16_t ox, int16_t ay, uint16_t ground) {
    const uint16_t top = Ui::rgb(30, 150, 70);
    const uint16_t side = Ui::rgb(16, 96, 44);
    const uint16_t lit = Ui::rgb(120, 210, 140);
    const int16_t dx[3] = {2, 1, 0};
    const int16_t dy[3] = {2, 1, 0};
    const uint16_t tone[3] = {shadowOn(ground), side, top};
    for (int i = 0; i < 3; ++i) {
        tft.fillTriangle(ox + 5 + dx[i], ay - 2 + dy[i], ox + 14 + dx[i], ay - 10 + dy[i], ox + 14 + dx[i],
                         ay + 6 + dy[i], tone[i]);
        tft.fillRect(ox + 14 + dx[i], ay - 5 + dy[i], 10, 7, tone[i]);
    }
    tft.drawLine(ox + 6, ay - 3, ox + 13, ay - 9, lit);
    tft.drawFastHLine(ox + 14, ay - 5, 10, lit);
}

/* Lucky: a card lifted off the board, its shadow under it. */
void drawLuckyArt(Ui::Renderer& tft, int16_t ox, int16_t oy, uint16_t ground) {
    tft.fillRoundRect(ox + 9, oy + 6, 15, 21, 3, shadowOn(ground));
    tft.fillRoundRect(ox + 7, oy + 4, 15, 21, 3, lucky());
    tft.drawFastHLine(ox + 9, oy + 5, 11, lighter(lucky()));
    tft.drawFastVLine(ox + 8, oy + 6, 17, lighter(lucky()));
}

/* A house from above: roof lit, its far side dark, a shadow beside it. */
void drawHouse3d(Ui::Renderer& tft, int16_t hx, int16_t hy, uint16_t band) {
    tft.fillRect(hx + 1, hy + 1, 5, 5, darker(band));
    tft.fillRect(hx, hy, 5, 5, house());
    tft.fillRect(hx, hy, 5, 2, lighter(house()));
    tft.drawFastVLine(hx + 4, hy + 2, 3, darker(house()));
}

/* A tower: a long block, lit along its top, with a row of windows. */
void drawTower3d(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t band) {
    tft.fillRect(x + 1, y + 1, w, h, darker(band));
    tft.fillRect(x, y, w, h, tower());
    if (w >= h) {
        tft.drawFastHLine(x, y, w, lighter(tower()));
        for (int16_t k = x + 2; k < x + w - 1; k += 3) tft.drawPixel(k, y + h / 2 + 1, gold());
    } else {
        tft.drawFastVLine(x, y, h, lighter(tower()));
        for (int16_t k = y + 2; k < y + h - 1; k += 3) tft.drawPixel(x + w / 2 + 1, k, gold());
    }
}

}   // namespace

// ---- geometry ------------------------------------------------------------------

Rect MicroPolyGame::squareRect(uint8_t q) {
    int16_t col, row;
    if (q <= 6) {
        col = static_cast<int16_t>(6 - q);
        row = 6;
    } else if (q <= 12) {
        col = 0;
        row = static_cast<int16_t>(12 - q);
    } else if (q <= 18) {
        col = static_cast<int16_t>(q - 12);
        row = 0;
    } else {
        col = 6;
        row = static_cast<int16_t>(q - 18);
    }
    return Rect{static_cast<int16_t>(BX + col * CELL), static_cast<int16_t>(BY + row * CELL), CELL, CELL};
}

uint8_t MicroPolyGame::squareAt(int16_t x, int16_t y) {
    if (x < BX || y < BY || x >= BX + BOARD_PX || y >= BY + BOARD_PX) return Mp::NO_SQUARE;
    const int16_t col = static_cast<int16_t>((x - BX) / CELL);
    const int16_t row = static_cast<int16_t>((y - BY) / CELL);
    if (row == 6) return static_cast<uint8_t>(6 - col);
    if (col == 0) return static_cast<uint8_t>(12 - row);
    if (row == 0) return static_cast<uint8_t>(12 + col);
    if (col == 6) return static_cast<uint8_t>(18 + row);
    return Mp::NO_SQUARE;   // the middle of the board
}

Rect MicroPolyGame::boardRect() { return Rect{BX, BY, BOARD_PX, BOARD_PX}; }
Rect MicroPolyGame::middleRect() { return Rect{MID_X, MID_Y, MID_W, MID_W}; }
Rect MicroPolyGame::cardRect() { return CARD_RECT; }
Rect MicroPolyGame::diceRect() { return DICE_RECT; }
Rect MicroPolyGame::playerRect(uint8_t seat) {
    return Rect{PANEL_X, static_cast<int16_t>(34 + seat * ROW_H), PANEL_W, ROW_H - 1};
}
Rect MicroPolyGame::newsRect() { return NEWS_RECT; }
Rect MicroPolyGame::primaryRect() { return PRIMARY_RECT; }
Rect MicroPolyGame::secondaryRect() { return SECONDARY_RECT; }
Rect MicroPolyGame::secondaryLeftRect() { return SECONDARY_LEFT; }
Rect MicroPolyGame::bankRect() { return BANK_RECT; }
Rect MicroPolyGame::actionRect() { return ACTION_RECT; }

Rect MicroPolyGame::seatChipRect(uint8_t seat) {
    return Rect{static_cast<int16_t>(10 + seat * 76), 38, 70, 48};
}
Rect MicroPolyGame::lengthRect(uint8_t which) {
    return Rect{static_cast<int16_t>(which == 0 ? 10 : 112), 94, 96, 26};
}
Rect MicroPolyGame::startRect() { return Rect{10, 128, 300, 30}; }
Rect MicroPolyGame::carryOnRect() { return Rect{10, 128, 147, 30}; }
Rect MicroPolyGame::lobbyRowRect(uint8_t row) {
    return Rect{10, static_cast<int16_t>(176 + row * 31), 300, 28};
}

// ---- colours -----------------------------------------------------------------------

uint16_t MicroPolyGame::seatColour(uint8_t colour) {
    switch (colour) {
        case 0: return Ui::rgb(228, 58, 58);
        case 1: return Ui::rgb(58, 118, 232);
        case 2: return Ui::rgb(36, 168, 80);
        default: return Ui::rgb(240, 190, 30);
    }
}

uint16_t MicroPolyGame::groupColour(uint8_t group) {
    switch (group) {
        case 0: return Ui::rgb(140, 86, 52);     // brown
        case 1: return Ui::rgb(120, 196, 240);   // sky
        case 2: return Ui::rgb(232, 96, 168);    // pink
        case 3: return Ui::rgb(246, 146, 40);    // orange
        case 4: return Ui::rgb(222, 52, 52);     // red
        case 5: return Ui::rgb(246, 212, 48);    // yellow
        case 6: return Ui::rgb(46, 166, 88);     // green
        default: return Ui::rgb(44, 72, 170);    // navy
    }
}

/* A token: each colour also has its own shape (circle, square, diamond,
 * triangle), so the game does not depend on telling red from green. */
void MicroPolyGame::drawToken(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint8_t colour) {
    const uint16_t fill = seatColour(colour);
    switch (colour) {
        case 0:
            tft.fillCircle(cx, cy, r, fill);
            tft.drawCircle(cx, cy, r, ink());
            break;
        case 1:
            tft.fillRect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, fill);
            tft.drawRect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, ink());
            break;
        case 2:
            tft.fillTriangle(cx - r - 1, cy, cx + r + 1, cy, cx, cy - r - 1, fill);
            tft.fillTriangle(cx - r - 1, cy, cx + r + 1, cy, cx, cy + r + 1, fill);
            tft.drawLine(cx - r - 1, cy, cx, cy - r - 1, ink());
            tft.drawLine(cx, cy - r - 1, cx + r + 1, cy, ink());
            tft.drawLine(cx + r + 1, cy, cx, cy + r + 1, ink());
            tft.drawLine(cx, cy + r + 1, cx - r - 1, cy, ink());
            break;
        default:
            tft.fillTriangle(cx - r - 1, cy + r, cx + r + 1, cy + r, cx, cy - r - 1, fill);
            tft.drawTriangle(cx - r - 1, cy + r, cx + r + 1, cy + r, cx, cy - r - 1, ink());
            break;
    }
}

void MicroPolyGame::drawDie(Ui::Renderer& tft, int16_t x, int16_t y, int16_t size, uint8_t face) {
    /* The edge is a fill under the face rather than an outline over it: a die
     * is never pressed, so it must not look like a stop to the d-pad. */
    tft.fillRoundRect(x, y, size, size, 5, ink());
    tft.fillRoundRect(x + 1, y + 1, size - 2, size - 2, 4, Ui::rgb(252, 252, 250));
    if (face == 0) return;
    const int16_t cx = static_cast<int16_t>(x + size / 2);
    const int16_t cy = static_cast<int16_t>(y + size / 2);
    const int16_t d = static_cast<int16_t>(size / 4);
    const int16_t pip = size >= 26 ? 3 : 2;
    const uint16_t c = face == 1 ? banner() : ink();
    if (face & 1) tft.fillCircle(cx, cy, pip, c);
    if (face >= 2) {
        tft.fillCircle(cx - d, cy - d, pip, c);
        tft.fillCircle(cx + d, cy + d, pip, c);
    }
    if (face >= 4) {
        tft.fillCircle(cx + d, cy - d, pip, c);
        tft.fillCircle(cx - d, cy + d, pip, c);
    }
    if (face == 6) {
        tft.fillCircle(cx - d, cy, pip, c);
        tft.fillCircle(cx + d, cy, pip, c);
    }
}

// ---- one square --------------------------------------------------------------------

void MicroPolyGame::drawSquare(Ui::Renderer& tft, uint8_t q) const {
    const Rect r = squareRect(q);
    const Mp::Square& sq = Mp::square(q);
    const uint8_t side = sideOf(q);
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);

    uint16_t ground = paper();
    switch (sq.kind) {
        case Mp::Kind::Start: ground = Ui::rgb(206, 240, 210); break;
        case Mp::Kind::Jail: ground = Ui::rgb(255, 222, 170); break;
        case Mp::Kind::Rest: ground = Ui::rgb(200, 232, 250); break;
        case Mp::Kind::GoToJail: ground = Ui::rgb(255, 206, 196); break;
        case Mp::Kind::Lucky: ground = mixColour(paper(), Ui::rgb(220, 200, 250)); break;
        default: break;
    }
    /* A fill and an outline of one rectangle: the d-pad's selector stops on
     * every square, and A shows its card. */
    tft.fillRect(r.x, r.y, r.w, r.h, ground);
    tft.drawRect(r.x, r.y, r.w, r.h, ink());

    /* The part of the square that is not the band, where tokens stand. */
    Rect room{static_cast<int16_t>(r.x + 1), static_cast<int16_t>(r.y + 1), static_cast<int16_t>(r.w - 2),
              static_cast<int16_t>(r.h - 2)};

    if (sq.kind == Mp::Kind::Street) {
        const uint16_t band = groupColour(sq.group);
        Rect b = room;
        switch (side) {
            case 0: b.h = BAND; room.y += BAND; room.h -= BAND; break;               // band on top
            case 1: b.x = r.x + r.w - 1 - BAND; b.w = BAND; room.w -= BAND; break;  // band right
            case 2: b.y = r.y + r.h - 1 - BAND; b.h = BAND; room.h -= BAND; break;  // band below
            default: b.w = BAND; room.x += BAND; room.w -= BAND; break;             // band left
        }
        tft.fillRect(b.x, b.y, b.w, b.h, band);
        /* Houses sit in the band, little green blocks; a tower is one red
         * bar. Along the band, whichever way it runs. */
        const uint8_t level = view_.level[q];
        const bool across = side == 0 || side == 2;
        if (level == Mp::MAX_LEVEL) {
            if (across) {
                drawTower3d(tft, b.x + 6, b.y + 1, b.w - 13, b.h - 3, band);
            } else {
                drawTower3d(tft, b.x + 1, b.y + 6, b.w - 3, b.h - 13, band);
            }
        } else {
            for (uint8_t h = 0; h < level; ++h) {
                const int16_t hx = across ? static_cast<int16_t>(b.x + 3 + h * 8) : static_cast<int16_t>(b.x + 1);
                const int16_t hy = across ? static_cast<int16_t>(b.y + 1) : static_cast<int16_t>(b.y + 3 + h * 8);
                drawHouse3d(tft, hx, hy, band);
            }
        }
        const uint8_t owner = view_.owner[q];
        if (owner != Mp::NOBODY) {
            /* Owned: a frame in the owner's colour round the open part. */
            const uint16_t oc = seatColour(colour_[owner]);
            tft.drawRect(room.x, room.y, room.w, room.h, oc);
            tft.drawRect(room.x + 1, room.y + 1, room.w - 2, room.h - 2, oc);
            if (Mp::isMortgaged(view_, q)) {
                /* The bank holds a loan on it: grey stripes inside the
                 * frame, under the tokens that stand there. */
                const int16_t x0 = static_cast<int16_t>(room.x + 2), y0 = static_cast<int16_t>(room.y + 2);
                const int16_t w = static_cast<int16_t>(room.w - 4), h = static_cast<int16_t>(room.h - 4);
                for (int16_t k = 0; k < w + h; k += 5) {
                    int16_t ax = static_cast<int16_t>(x0 + k), ay = y0;
                    if (ax > x0 + w - 1) {
                        ay = static_cast<int16_t>(y0 + (ax - (x0 + w - 1)));
                        ax = static_cast<int16_t>(x0 + w - 1);
                    }
                    int16_t bx = x0, by = static_cast<int16_t>(y0 + k);
                    if (by > y0 + h - 1) {
                        bx = static_cast<int16_t>(x0 + (by - (y0 + h - 1)));
                        by = static_cast<int16_t>(y0 + h - 1);
                    }
                    tft.drawLine(ax, ay, bx, by, Ui::rgb(160, 160, 160));
                }
            }
        } else {
            /* For sale: the price, small, on the outer edge. */
            char price[6];
            snprintf(price, sizeof(price), "%u", static_cast<unsigned>(sq.price));
            tft.setTextColor(Ui::rgb(110, 110, 110), ground);
            tft.setTextDatum(MC_DATUM);
            const int16_t py = side == 2 ? static_cast<int16_t>(room.y + 5)
                                         : static_cast<int16_t>(room.y + room.h - 5);
            tft.drawString(price, static_cast<int16_t>(room.x + room.w / 2), py, 1);
            tft.setTextDatum(TL_DATUM);
        }
    } else {
        switch (sq.kind) {
            case Mp::Kind::Start:
                /* A fat arrow pointing the way tokens travel: left along the
                 * bottom row. */
                drawStartArt(tft, r.x, static_cast<int16_t>(cy - 1), ground);
                tft.setTextColor(Ui::rgb(20, 100, 40), ground);
                tft.setTextDatum(MC_DATUM);
                tft.drawString("+100", cx, r.y + r.h - 6, 1);
                tft.setTextDatum(TL_DATUM);
                break;
            case Mp::Kind::Jail:
                drawJailArt(tft, r.x, r.y, ground);
                tft.setTextColor(ink(), ground);
                tft.setTextDatum(MC_DATUM);
                tft.drawString(tr("Jail"), cx, r.y + r.h - 5, Ui::Type::Caption);
                tft.setTextDatum(TL_DATUM);
                break;
            case Mp::Kind::Rest: {
                /* The pot: a pile of coins, the back one first. */
                drawThickCoin(tft, cx, cy - 5, 6, ground);
                drawThickCoin(tft, cx - 5, cy + 3, 6, ground);
                drawThickCoin(tft, cx + 5, cy + 3, 6, ground);
                break;
            }
            case Mp::Kind::GoToJail:
                drawPoliceCarArt(tft, r.x, r.y, ground);
                break;
            case Mp::Kind::Lucky:
                drawLuckyArt(tft, r.x, r.y, ground);
                tft.setTextColor(Ui::rgb(255, 255, 255), lucky());
                tft.setTextDatum(MC_DATUM);
                tft.drawString("?", cx, cy + 1, 2);
                tft.setTextDatum(TL_DATUM);
                break;
            case Mp::Kind::Toll:
                drawThickCoin(tft, cx, cy - 4, 8, ground);
                tft.setTextColor(goldEdge(), gold());
                tft.setTextDatum(MC_DATUM);
                tft.drawString("$", cx, cy - 3, 2);
                tft.setTextColor(ink(), ground);
                tft.drawString("75", cx, r.y + r.h - 5, 1);
                tft.setTextDatum(TL_DATUM);
                break;
            default: break;
        }
    }

    /* Tokens on this square, up to four, in the open part's quarters. A
     * player who is out keeps their token where it stopped, crossed out, so
     * the board still shows where the game ended for them. */
    uint8_t here = 0;
    for (uint8_t p = 0; p < view_.players; ++p) {
        if (view_.pos[p] != q) continue;
        const int16_t tx = static_cast<int16_t>(room.x + room.w / 2 + ((here & 1) ? 5 : -5));
        const int16_t ty = static_cast<int16_t>(room.y + room.h / 2 + ((here & 2) ? 5 : -5));
        tft.fillCircle(tx + 1, ty + 2, TOKEN_R, shadowOn(ground));   // a token stands up off the board
        drawToken(tft, tx, ty, TOKEN_R, colour_[p]);
        if (!Mp::isAlive(view_, p)) {
            tft.drawLine(tx - TOKEN_R - 1, ty - TOKEN_R - 1, tx + TOKEN_R + 1, ty + TOKEN_R + 1, ink());
            tft.drawLine(tx - TOKEN_R - 1, ty + TOKEN_R + 1, tx + TOKEN_R + 1, ty - TOKEN_R - 1, ink());
        }
        ++here;
    }
    if (focus_ == q) {
        tft.drawRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, hilite());
        tft.drawRect(r.x + 2, r.y + 2, r.w - 4, r.h - 4, hilite());
    }
}

// ---- the middle of the board ---------------------------------------------------------

void MicroPolyGame::drawBanner(Ui::Renderer& tft) const {
    const Rect& b = BANNER_RECT;
    tft.fillRoundRect(b.x + 2, b.y + 2, b.w, b.h, 6, feltDark());
    tft.fillRoundRect(b.x, b.y, b.w, b.h, 6, banner());
    tft.drawRoundRect(b.x, b.y, b.w, b.h, 6, bannerLow());
    tft.drawFastHLine(b.x + 6, b.y + 2, b.w - 12, Ui::rgb(240, 110, 110));
    tft.setTextDatum(MC_DATUM);
    /* The game's name, the same in every language, like the title. */
    static const char* const NAME = "Vepoly";
    const uint8_t font = tft.textWidth(NAME, Ui::Type::Display) <= b.w - 10 ? 4 : 2;
    /* A drop shadow under the name, then the name. */
    tft.setTextColor(bannerLow());
    tft.drawString(NAME, b.x + b.w / 2 + 1, b.y + b.h / 2 + 2, font);
    tft.setTextColor(Ui::rgb(255, 255, 255));
    tft.drawString(NAME, b.x + b.w / 2, b.y + b.h / 2 + 1, font);
    tft.setTextDatum(TL_DATUM);
}

void MicroPolyGame::drawStreetCard(Ui::Renderer& tft, const Rect& r, uint8_t q) const {
    const Mp::Square& sq = Mp::square(q);
    const uint16_t band = groupColour(sq.group);
    tft.fillRoundRect(r.x + 2, r.y + 2, r.w, r.h, 5, feltDark());
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, Ui::rgb(255, 255, 255));
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, ink());
    tft.fillRect(r.x + 3, r.y + 3, r.w - 6, 17, band);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::onFill(band), band);
    char fit[96];
    Ui::fitInto(tft, mpWord(sq.name), fit, sizeof(fit), static_cast<int16_t>(r.w - 8), Ui::Type::Text);
    tft.drawString(fit, r.x + r.w / 2, r.y + 12, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    const int16_t lineW = static_cast<int16_t>(r.w - 10);

    const int32_t base = sq.price / 10;
    const uint16_t hc = Mp::houseCost(sq.group);
    char line[120];
    const int16_t x = static_cast<int16_t>(r.x + 6);
    int16_t y = static_cast<int16_t>(r.y + 24);
    tft.setTextColor(ink(), Ui::rgb(255, 255, 255));
    snprintf(line, sizeof(line), tr("Price $%u   Rent $%ld"), static_cast<unsigned>(sq.price),
             static_cast<long>(base));
    Ui::fitInto(tft, line, fit, sizeof(fit), lineW, Ui::Type::Caption);
    tft.drawString(fit, x, y, Ui::Type::Caption);
    y += 10;
    snprintf(line, sizeof(line), tr("Both colours: rent $%ld"), static_cast<long>(base * 2));
    Ui::fitInto(tft, line, fit, sizeof(fit), lineW, Ui::Type::Caption);
    tft.drawString(fit, x, y, Ui::Type::Caption);
    y += 10;
    snprintf(line, sizeof(line), tr("Houses $%ld/%ld/%ld"), static_cast<long>(base * Mp::RENT_TIMES[1]),
             static_cast<long>(base * Mp::RENT_TIMES[2]), static_cast<long>(base * Mp::RENT_TIMES[3]));
    Ui::fitInto(tft, line, fit, sizeof(fit), lineW, Ui::Type::Caption);
    tft.drawString(fit, x, y, Ui::Type::Caption);
    y += 10;
    snprintf(line, sizeof(line), tr("Tower $%ld  Build $%u"), static_cast<long>(base * Mp::RENT_TIMES[4]),
             static_cast<unsigned>(hc));
    Ui::fitInto(tft, line, fit, sizeof(fit), lineW, Ui::Type::Caption);
    tft.drawString(fit, x, y, Ui::Type::Caption);
    y += 12;

    const uint8_t owner = view_.owner[q];
    if (owner == Mp::NOBODY) {
        tft.setTextColor(Ui::rgb(30, 140, 70), Ui::rgb(255, 255, 255));
        tft.drawString(tr("For sale"), x, y, Ui::Type::Caption);
    } else {
        drawToken(tft, static_cast<int16_t>(x + 4), static_cast<int16_t>(y + 3), 4, colour_[owner]);
        const uint8_t level = view_.level[q];
        if (Mp::isMortgaged(view_, q)) {
            snprintf(line, sizeof(line), tr("%s  Loan: no rent"), seatLabel(owner));
        } else if (level == Mp::MAX_LEVEL) {
            snprintf(line, sizeof(line), tr("%s  Tower  Rent $%ld"), seatLabel(owner),
                     static_cast<long>(Mp::rent(view_, q)));
        } else {
            snprintf(line, sizeof(line), tr("%s  %uh  Rent $%ld"), seatLabel(owner), static_cast<unsigned>(level),
                     static_cast<long>(Mp::rent(view_, q)));
        }
        tft.setTextColor(ink(), Ui::rgb(255, 255, 255));
        Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(lineW - 12), Ui::Type::Caption);
        tft.drawString(fit, static_cast<int16_t>(x + 12), y, Ui::Type::Caption);
    }
}

/* A card's words, wrapped and centred in `r` with the card's own colour
 * behind them. Ui::drawWrappedText() paints the theme's page colour behind
 * every line, which on a card is a box of the wrong colour round each one:
 * on the Lucky card's purple, a white box under white words on every light
 * theme. Font 2, or font 1 when it needs more lines than fit. */
static void drawCardWords(Ui::Renderer& tft, const char* text, const Rect& r, uint16_t ink,
                          uint16_t ground) {
    constexpr uint8_t MAX_LINES = 4;
    char lines[MAX_LINES][Ui::WRAP_LINE_MAX];
    uint8_t font = 2;
    int16_t lineH = max<int16_t>(18, Lang::lineHeight(Ui::Type::Text));
    uint8_t fit = static_cast<uint8_t>(r.h / lineH < MAX_LINES ? r.h / lineH : MAX_LINES);
    uint8_t n = Ui::wrapLines(tft, text, r.w, font, lines, fit);
    if (n > fit) {
        font = 1;
        lineH = max<int16_t>(11, Lang::lineHeight(Ui::Type::Caption));
        fit = static_cast<uint8_t>(r.h / lineH < MAX_LINES ? r.h / lineH : MAX_LINES);
        n = Ui::wrapLines(tft, text, r.w, font, lines, fit);
    }
    if (n > fit) n = fit;
    tft.setTextColor(ink, ground);
    tft.setTextDatum(TC_DATUM);
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + i * lineH),
                       font);
    }
    tft.setTextDatum(TL_DATUM);
}

void MicroPolyGame::drawCard(Ui::Renderer& tft) const {
    const Rect& r = CARD_RECT;
    tft.fillRect(r.x, r.y, r.w + 2, r.h + 2, felt());
    if (card_ >= OUT_CARD) {
        drawOutCard(tft, r, static_cast<uint8_t>(card_ - OUT_CARD));
        return;
    }
    if (card_ >= 0) {
        /* A Lucky card: purple, with a big question mark and its words. */
        tft.fillRoundRect(r.x + 2, r.y + 2, r.w, r.h, 6, feltDark());
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, lucky());
        tft.drawRoundRect(r.x + 3, r.y + 3, r.w - 6, r.h - 6, 4, Ui::rgb(255, 255, 255));
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(gold(), lucky());
        tft.drawString(tr("Lucky!"), r.x + r.w / 2, r.y + 14, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        drawCardWords(tft, Mp::luckyText(static_cast<uint8_t>(card_), Lang::tr),
                      Rect{static_cast<int16_t>(r.x + 8), static_cast<int16_t>(r.y + 26),
                           static_cast<int16_t>(r.w - 16), static_cast<int16_t>(r.h - 30)},
                      Ui::rgb(255, 255, 255), lucky());
        return;
    }
    if (focus_ != Mp::NO_SQUARE) {
        const Mp::Square& sq = Mp::square(focus_);
        if (sq.kind == Mp::Kind::Street) {
            drawStreetCard(tft, r, focus_);
            return;
        }
        /* Any other square: what it does. */
        const char* what = "";
        switch (sq.kind) {
            case Mp::Kind::Start: what = Lang::key("Collect $100 each time you pass."); break;
            case Mp::Kind::Lucky: what = Lang::key("Turn over a Lucky card."); break;
            case Mp::Kind::Toll: what = Lang::key("Pay $75 into the Rest Stop pot."); break;
            case Mp::Kind::Jail: what = Lang::key("Just visiting, unless you were sent."); break;
            case Mp::Kind::Rest: what = Lang::key("Land here to collect the pot!"); break;
            case Mp::Kind::GoToJail: what = Lang::key("Go straight to Jail."); break;
            default: break;
        }
        tft.fillRoundRect(r.x + 2, r.y + 2, r.w, r.h, 5, feltDark());
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, Ui::rgb(255, 255, 255));
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, ink());
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(ink(), Ui::rgb(255, 255, 255));
        char name[96];
        Ui::fitInto(tft, mpWord(sq.name), name, sizeof(name), static_cast<int16_t>(r.w - 8), Ui::Type::Text);
        tft.drawString(name, r.x + r.w / 2, r.y + 13, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        tft.drawFastHLine(r.x + 8, r.y + 24, r.w - 16, Ui::rgb(200, 200, 200));
        drawCardWords(tft, tr(what),
                      Rect{static_cast<int16_t>(r.x + 6), static_cast<int16_t>(r.y + 30),
                           static_cast<int16_t>(r.w - 12), static_cast<int16_t>(r.h - 34)},
                      ink(), Ui::rgb(255, 255, 255));
        return;
    }
    /* Nothing picked: whose turn it is, large, or who won. */
    const bool over = view_.phase == Mp::Phase::Over;
    const uint8_t who = over ? view_.winner : view_.turn;
    if (who == Mp::NOBODY) return;
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    if (over) {
        drawStandings(tft, STANDINGS_RECT);
        return;
    }
    drawToken(tft, cx, static_cast<int16_t>(r.y + 22), 11, colour_[who]);
    char line[96];
    if (isYou(who)) {
        snprintf(line, sizeof(line), "%s", tr("Your turn"));
    } else {
        snprintf(line, sizeof(line), tr("%s's turn"), seatLabel(who));
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink(), felt());
    {
        const uint8_t font = tft.textWidth(line, Ui::Type::Display) <= r.w - 4 ? 4 : 2;
        char fit[96];
        Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(r.w - 4), font);
        tft.drawString(fit, cx, r.y + 46, font);
    }
    if (view_.roundLimit != 0) {
        snprintf(line, sizeof(line), tr("Round %u of %u"), static_cast<unsigned>(view_.round > view_.roundLimit ? view_.roundLimit : view_.round),
                 static_cast<unsigned>(view_.roundLimit));
    } else {
        snprintf(line, sizeof(line), tr("Round %u"), static_cast<unsigned>(view_.round));
    }
    tft.setTextColor(Ui::rgb(60, 100, 70), felt());
    tft.drawString(line, cx, r.y + 68, 1);
    tft.setTextDatum(TL_DATUM);
}

/* A player has just gone out: what they had when the debt came -- their
 * cash and their streets and houses -- what they owed and to whom, and how
 * far short they still were after the bank had lent on everything. */
void MicroPolyGame::drawOutCard(Ui::Renderer& tft, const Rect& r, uint8_t p) const {
    const uint16_t paper = Ui::rgb(255, 255, 255);
    tft.fillRoundRect(r.x + 2, r.y + 2, r.w, r.h, 5, feltDark());
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, paper);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, ink());
    drawToken(tft, static_cast<int16_t>(r.x + 12), static_cast<int16_t>(r.y + 12), 6, colour_[p]);
    char line[240];
    if (isYou(p)) {
        snprintf(line, sizeof(line), "%s", tr("You are out"));
    } else {
        snprintf(line, sizeof(line), tr("%s is out"), seatLabel(p));
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::rgb(170, 30, 30), paper);
    {
        char fit[96];
        Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(r.w - 28), Ui::Type::Text);
        tft.drawString(fit, r.x + r.w / 2 + 6, r.y + 12, Ui::Type::Text);
    }
    tft.setTextDatum(TL_DATUM);
    tft.drawFastHLine(r.x + 8, r.y + 23, r.w - 16, Ui::rgb(200, 200, 200));
    /* Two whole sentences, owed to a player or to the bank. */
    if (outOwedTo_ != Mp::NOBODY) {
        snprintf(line, sizeof(line), tr("Had $%ld cash and $%ld in property. Owed %s $%ld: $%ld short."),
                 static_cast<long>(view_.outCash[p]), static_cast<long>(view_.outProperty[p]),
                 seatLabel(outOwedTo_), static_cast<long>(outOwed_), static_cast<long>(outShort_));
    } else {
        snprintf(line, sizeof(line), tr("Had $%ld cash and $%ld in property. Owed the bank $%ld: $%ld short."),
                 static_cast<long>(view_.outCash[p]), static_cast<long>(view_.outProperty[p]),
                 static_cast<long>(outOwed_), static_cast<long>(outShort_));
    }
    drawCardWords(tft, line,
                  Rect{static_cast<int16_t>(r.x + 6), static_cast<int16_t>(r.y + 28),
                       static_cast<int16_t>(r.w - 12), static_cast<int16_t>(r.h - 30)},
                  ink(), paper);
}

/* The game is over: who won and why -- the only one left, or the richest
 * when the rounds ran out -- then every player, best first, on two lines:
 * what they were worth or the round they went out in, and under it their
 * cash and their property (streets and houses at what they cost, less
 * loans). For a player who went out, what they had when the debt came.
 * Understanding why the game ended is the point of having played it. */
void MicroPolyGame::drawStandings(Ui::Renderer& tft, const Rect& r) const {
    tft.fillRect(r.x, r.y, r.w + 2, r.h + 2, felt());
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const uint8_t w = view_.winner;
    char line[96];
    char fit[96];
    if (isYou(w)) {
        snprintf(line, sizeof(line), "%s", tr("You won!"));
    } else {
        snprintf(line, sizeof(line), tr("%s won!"), seatLabel(w));
    }
    Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(r.w - 28), Ui::Type::Text);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(ink(), felt());
    drawToken(tft, static_cast<int16_t>(r.x + 12), static_cast<int16_t>(r.y + 8), 6, colour_[w]);
    tft.drawString(fit, cx, r.y, Ui::Type::Text);
    const bool lastLeft = Mp::aliveCount(view_) <= 1;
    if (lastLeft) {
        snprintf(line, sizeof(line), "%s", tr("The only player left"));
    } else {
        snprintf(line, sizeof(line), tr("Richest after %u rounds"), static_cast<unsigned>(view_.roundLimit));
    }
    const uint16_t soft = Ui::rgb(60, 100, 70);
    tft.setTextColor(soft, felt());
    Ui::fitInto(tft, line, fit, sizeof(fit), r.w, Ui::Type::Caption);
    tft.drawString(fit, cx, r.y + 17, Ui::Type::Caption);

    /* Best first: those still in by worth, then the rest by how late they
     * lasted. */
    uint8_t order[Mp::MAX_PLAYERS];
    uint8_t n = 0;
    for (uint8_t p = 0; p < view_.players; ++p) order[n++] = p;
    auto better = [&](uint8_t a, uint8_t b) {
        const bool ia = Mp::isAlive(view_, a), ib = Mp::isAlive(view_, b);
        if (ia != ib) return ia;
        if (ia) return Mp::worth(view_, a) > Mp::worth(view_, b);
        return view_.outRound[a] > view_.outRound[b];
    };
    for (uint8_t i = 1; i < n; ++i) {
        const uint8_t v = order[i];
        uint8_t j = i;
        while (j > 0 && better(v, order[j - 1])) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = v;
    }
    /* Two columns of money, labelled once. */
    const int16_t cashRight = static_cast<int16_t>(r.x + 75);
    const int16_t propRight = static_cast<int16_t>(r.x + r.w - 3);
    tft.setTextDatum(TR_DATUM);
    tft.drawString(tr("cash"), cashRight, r.y + 28, Ui::Type::Caption);
    tft.drawString(tr("property"), propRight, r.y + 28, Ui::Type::Caption);
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t p = order[i];
        const bool alive = Mp::isAlive(view_, p);
        const int16_t y = static_cast<int16_t>(r.y + 38 + i * STANDING_H);
        drawToken(tft, static_cast<int16_t>(r.x + 8), static_cast<int16_t>(y + 4), 3, colour_[p]);
        /* The name has the row to itself; the worth is on the same line at
         * the right, so the name stops short of it. */
        tft.setTextColor(alive ? ink() : soft, felt());
        tft.setTextDatum(TL_DATUM);
        if (alive) {
            snprintf(line, sizeof(line), tr("worth $%ld"), static_cast<long>(Mp::worth(view_, p)));
        } else {
            snprintf(line, sizeof(line), tr("out round %u"), static_cast<unsigned>(view_.outRound[p]));
        }
        const int16_t nameW = static_cast<int16_t>(propRight - (r.x + 15) - tft.textWidth(line, Ui::Type::Caption) - 4);
        Ui::fitInto(tft, seatLabel(p), fit, sizeof(fit), nameW, Ui::Type::Caption);
        tft.drawString(fit, r.x + 15, y, Ui::Type::Caption);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(line, propRight, y, 1);
        const long cash = alive ? view_.cash[p] : view_.outCash[p];
        const long prop = alive ? Mp::property(view_, p) : view_.outProperty[p];
        snprintf(line, sizeof(line), "$%ld", cash);
        tft.drawString(line, cashRight, y + 9, 1);
        snprintf(line, sizeof(line), "$%ld", prop);
        tft.drawString(line, propRight, y + 9, 1);
    }
    tft.setTextDatum(TL_DATUM);
}

void MicroPolyGame::drawDice(Ui::Renderer& tft) const {
    const Rect& r = DICE_RECT;
    if (view_.phase == Mp::Phase::Over) return;   // the standings are there
    tft.fillRect(r.x, r.y, r.w, r.h, felt());
    /* The pot waiting on Rest Stop, then the dice. */
    drawCoin(tft, static_cast<int16_t>(r.x + 9), static_cast<int16_t>(r.y + r.h / 2), 8);
    char pot[12];
    snprintf(pot, sizeof(pot), "$%ld", static_cast<long>(view_.pot));
    tft.setTextColor(ink(), felt());
    tft.setTextDatum(ML_DATUM);
    tft.drawString(pot, r.x + 21, r.y + r.h / 2, 2);
    tft.setTextDatum(TL_DATUM);
    constexpr int16_t DIE = 28;
    const int16_t dy = static_cast<int16_t>(r.y + (r.h - DIE) / 2);
    drawDie(tft, static_cast<int16_t>(r.x + r.w - 2 * DIE - 6), dy, DIE, view_.dice[0]);
    drawDie(tft, static_cast<int16_t>(r.x + r.w - DIE - 1), dy, DIE, view_.dice[1]);
}

// ---- the panel -------------------------------------------------------------------------

void MicroPolyGame::drawPlayers(Ui::Renderer& tft) const {
    tft.fillRect(PANEL_X, 34, PANEL_W, 4 * ROW_H, Ui::bg());
    for (uint8_t p = 0; p < view_.players; ++p) {
        const Rect r = playerRect(p);
        const bool alive = Mp::isAlive(view_, p);
        const bool turn = p == view_.turn && view_.phase != Mp::Phase::Over;
        /* Rows are not buttons: a flat fill and no outline, so the d-pad's
         * selector does not stop on them. */
        const uint16_t ground = turn ? Ui::surface() : Ui::bg();
        if (turn) {
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, ground);
            tft.fillRect(r.x, r.y + 3, 3, r.h - 6, seatColour(colour_[p]));
        }
        drawToken(tft, static_cast<int16_t>(r.x + 12), static_cast<int16_t>(r.y + r.h / 2), 5, colour_[p]);
        char full[72], name[72];
        if (mode_ == Mode::Local && isComputer(p)) {
            snprintf(full, sizeof(full), tr("%s CPU"), seatLabel(p));
        } else {
            snprintf(full, sizeof(full), "%s", seatLabel(p));
        }
        /* Up to the money on the right, whose widest is "$9,999". */
        const bool jailed = view_.jail[p] > 0 && alive;
        /* The name and "in Jail" are two lines of Caption in a row 20 tall.
         * Where the language's lines are taller than half of that (Hindi,
         * issue 175) the two ran into each other: there they share one
         * line, the name first and cut to leave room for the jail. */
        const bool oneLine = 2 * Lang::lineHeight(Ui::Type::Caption) > r.h;
        const char* jail = tr("in Jail");
        int16_t room = static_cast<int16_t>(r.w - 21 - 3 - tft.textWidth("$9999", Ui::Type::Text));
        if (oneLine && jailed) room = static_cast<int16_t>(room - tft.textWidth(jail, Ui::Type::Caption) - 4);
        Ui::fitInto(tft, full, name, sizeof(name), room, Ui::Type::Caption);
        tft.setTextColor(alive ? Ui::text() : Ui::muted(), ground);
        tft.setTextDatum(ML_DATUM);
        const int16_t nameY = static_cast<int16_t>(r.y + r.h / 2 - (oneLine ? 0 : 4));
        tft.drawString(name, r.x + 21, nameY, 1);
        if (jailed) {
            tft.setTextColor(Ui::readOn(Ui::warning(), ground), ground);
            if (oneLine) {
                tft.drawString(jail, static_cast<int16_t>(r.x + 21 + tft.textWidth(name, Ui::Type::Caption) + 4),
                               nameY, Ui::Type::Caption);
            } else {
                tft.drawString(jail, r.x + 21, r.y + r.h / 2 + 5, Ui::Type::Caption);
            }
        }
        char cash[36];
        if (alive) {
            snprintf(cash, sizeof(cash), "$%ld", static_cast<long>(view_.cash[p]));
        } else {
            snprintf(cash, sizeof(cash), "%s", tr("out"));
        }
        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(alive ? Ui::text() : Ui::muted(), ground);
        tft.drawString(cash, r.x + r.w - 3, r.y + r.h / 2 + 1, 2);
        tft.setTextDatum(TL_DATUM);
    }
}

/* The news: up to three lines of font 1. It was drawn with a line height
 * of 18 for a font 8 pixels tall, so the box held one line and anything
 * longer than the panel is wide lost its second half. */
void MicroPolyGame::drawNews(Ui::Renderer& tft) const {
    tft.fillRect(NEWS_RECT.x, NEWS_RECT.y, NEWS_RECT.w, NEWS_RECT.h, Ui::bg());
    tft.drawFastHLine(NEWS_RECT.x, NEWS_RECT.y, NEWS_RECT.w, Ui::outline());
    constexpr uint8_t LINES = 3;
    constexpr int16_t LINE_H = 10;
    static_assert(3 + LINES * LINE_H <= NEWS_RECT.h, "the news overflows its box");
    /* A script taller than font 1 gets fewer lines, never lines past the box. */
    const int16_t step = max<int16_t>(LINE_H, Lang::lineHeight(Ui::Type::Caption));
    const uint8_t room = static_cast<uint8_t>((NEWS_RECT.h - 3) / step < LINES ? (NEWS_RECT.h - 3) / step : LINES);
    char said[240];
    message_.compose(said, sizeof(said), mpWord);
    char lines[LINES][Ui::WRAP_LINE_MAX];
    uint8_t n = Ui::wrapLines(tft, said, NEWS_RECT.w, Ui::Type::Caption, lines, room);
    if (n > room) n = room;
    tft.setTextColor(Ui::text(), Ui::bg());
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], NEWS_RECT.x, static_cast<int16_t>(NEWS_RECT.y + 3 + i * step), Ui::Type::Caption);
    }
}

MicroPolyGame::Buttons MicroPolyGame::buttons() const {
    Buttons b{};
    snprintf(b.primary, sizeof(b.primary), "%s", tr("Roll"));
    snprintf(b.secondary, sizeof(b.secondary), "%s", trc("a house on a street", "Build"));
    if (state_.phase == Mp::Phase::Over) {
        snprintf(b.primary, sizeof(b.primary), "%s", tr("Game over"));
        return b;
    }
    if (mode_ == Mode::Remote && state_.turn != mySeat_) {
        snprintf(b.primary, sizeof(b.primary), "%s", tr("Their turn"));
        return b;
    }
    if (!ourMove()) return b;
    b.primaryOn = true;
    b.primaryGo = true;
    switch (state_.phase) {
        case Mp::Phase::Buy: {
            const uint16_t price = Mp::square(state_.pos[state_.turn]).price;
            snprintf(b.primary, sizeof(b.primary), tr("Buy $%u"), static_cast<unsigned>(price));
            /* Offered because the bank would lend enough: Buy waits until it
             * has, and a street of the player's own splits the row so the
             * loan is one press away. */
            b.primaryOn = state_.cash[state_.turn] >= price;
            b.primaryGo = b.primaryOn;
            snprintf(b.secondary, sizeof(b.secondary), "%s", tr("Pass"));
            b.secondaryOn = true;
            b.split = mode_ == Mode::Local && focus_ != Mp::NO_SQUARE &&
                      Mp::square(focus_).kind == Mp::Kind::Street && state_.owner[focus_] == state_.turn;
            if (b.split) {
                const bool loan = Mp::isMortgaged(state_, focus_);
                snprintf(b.bank, sizeof(b.bank), "%s", loan ? tr("Repay") : tr("Loan"));
                b.bankOn = !loan && Mp::canMortgage(state_, focus_);
            }
            return b;
        }
        case Mp::Phase::After:
            snprintf(b.primary, sizeof(b.primary), "%s", state_.again ? tr("Roll again") : tr("End turn"));
            break;
        default: break;
    }
    /* The player's own street, on this console: the row splits, and the
     * bank's button takes its right half. */
    b.split = mode_ == Mode::Local && focus_ != Mp::NO_SQUARE &&
              Mp::square(focus_).kind == Mp::Kind::Street && state_.owner[focus_] == state_.turn;
    if (b.split) {
        const bool loan = Mp::isMortgaged(state_, focus_);
        snprintf(b.bank, sizeof(b.bank), "%s", loan ? tr("Repay") : tr("Loan"));
        b.bankOn = loan ? Mp::canUnmortgage(state_, focus_) : Mp::canMortgage(state_, focus_);
    }
    if (focus_ != Mp::NO_SQUARE && Mp::canBuild(state_, focus_)) {
        if (b.split) {
            snprintf(b.secondary, sizeof(b.secondary), "%s", trc("a house on a street", "Build"));
        } else {
            snprintf(b.secondary, sizeof(b.secondary), tr("Build $%u"),
                     static_cast<unsigned>(Mp::houseCost(Mp::square(focus_).group)));
        }
        b.secondaryOn = true;
    } else if (canDeal(focus_)) {
        snprintf(b.secondary, sizeof(b.secondary), "%s", tr("Deal"));
        b.secondaryOn = true;
    } else if (state_.phase == Mp::Phase::Roll && Mp::legal(state_, Mp::Act::PayFine) && !b.split) {
        snprintf(b.secondary, sizeof(b.secondary), tr("Pay $%u"), static_cast<unsigned>(Mp::FINE));
        b.secondaryOn = true;
    }
    return b;
}

uint32_t MicroPolyGame::buttonsSignature(const Buttons& b, bool sure) const {
    uint32_t h = 2166136261U;
    for (const char* c = b.primary; *c != 0; ++c) h = (h ^ static_cast<uint8_t>(*c)) * 16777619U;
    for (const char* c = b.secondary; *c != 0; ++c) h = (h ^ static_cast<uint8_t>(*c)) * 16777619U;
    for (const char* c = b.bank; *c != 0; ++c) h = (h ^ static_cast<uint8_t>(*c)) * 16777619U;
    h = (h ^ (b.split ? 32U : 0U) ^ (b.bankOn ? 64U : 0U)) * 16777619U;
    h = (h ^ (b.primaryOn ? 1U : 0U) ^ (b.secondaryOn ? 2U : 0U) ^ (sure ? 4U : 0U) ^
         (state_.phase == Mp::Phase::Over ? 8U : 0U) ^ (mode_ == Mode::Waiting ? 16U : 0U)) *
        16777619U;
    return h;
}

void MicroPolyGame::drawButtons(Ui::Renderer& tft, bool sure) const {
    for (const Rect& r : {PRIMARY_RECT, SECONDARY_RECT, ACTION_RECT}) {
        tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    }
    const Buttons b = buttons();
    if (b.primaryOn && b.primaryGo) {
        Ui::drawButton(tft, PRIMARY_RECT, b.primary, Ui::success(), Ui::outline(), Ui::onFill(Ui::success()));
    } else {
        Ui::drawPagerButton(tft, PRIMARY_RECT, b.primary, b.primaryOn);
    }
    if (b.split) {
        Ui::drawPagerButton(tft, SECONDARY_LEFT, b.secondary, b.secondaryOn);
        Ui::drawPagerButton(tft, BANK_RECT, b.bank, b.bankOn);
    } else {
        Ui::drawPagerButton(tft, SECONDARY_RECT, b.secondary, b.secondaryOn);
    }
    if (mode_ == Mode::Waiting) {
        Ui::drawButton(tft, ACTION_RECT, tr("Cancel"), Ui::panel(), Ui::outline(), Ui::text());
    } else if (state_.phase == Mp::Phase::Over) {
        Ui::drawButton(tft, ACTION_RECT, tr("New game"), Ui::success(), Ui::outline(), Ui::onFill(Ui::success()));
    } else if (sure) {
        Ui::drawButton(tft, ACTION_RECT, tr("Sure?"), Ui::warning(), Ui::outline(), Ui::onFill(Ui::warning()));
    } else {
        Ui::drawButton(tft, ACTION_RECT, tr("End game"), Ui::panel(), Ui::outline(), Ui::text());
    }
    Ui::setNextStop(tft, state_.phase == Mp::Phase::Over ? ACTION_RECT : Rect{0, 0, 0, 0});   // never End game
}

// ---- the lobby -------------------------------------------------------------------------

void MicroPolyGame::drawSeatChip(Ui::Renderer& tft, uint8_t c) const {
    const Rect r = seatChipRect(c);
    tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    const SeatKind k = kind_[c];
    const uint16_t fill = k == SeatKind::Empty ? Ui::surface() : Ui::panel();
    Ui::drawButton(tft, r, "", fill, Ui::outline(), Ui::text());
    if (k == SeatKind::Empty) {
        tft.drawCircle(r.x + r.w / 2, r.y + 17, 10, Ui::muted());
    } else {
        drawToken(tft, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + 17), 10, c);
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(k == SeatKind::Empty ? Ui::muted() : Ui::text(), fill);
        {
        char kind[48];
        Ui::fitInto(tft, k == SeatKind::Player ? tr("Player") : k == SeatKind::Computer ? tr("Computer") : trc("a seat nobody plays", "Off"),
                    kind, sizeof(kind), static_cast<int16_t>(r.w - 4), Ui::Type::Caption);
        tft.drawString(kind, r.x + r.w / 2, r.y + 38, Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}

void MicroPolyGame::drawSeatRow(Ui::Renderer& tft, const Rect& r, const NearbySeat& seat) {
    const RowKind kind = rowKind(seat);
    char label[120] = {0};
    auto phrase = [&](const char* who, const char* partner) {
        switch (kind) {
            case RowKind::Invites: snprintf(label, sizeof(label), tr("%s invites you"), who); break;
            case RowKind::Asking: snprintf(label, sizeof(label), tr("%s is asking %s"), who, partner); break;
            case RowKind::Playing: snprintf(label, sizeof(label), tr("%s is playing %s"), who, partner); break;
            case RowKind::PlayBusy: snprintf(label, sizeof(label), tr("Play %s (in a game)"), who); break;
            case RowKind::Play: snprintf(label, sizeof(label), tr("Play %s nearby"), who); break;
        }
    };
    phrase(PeerNames::of(seat.name, seat.deviceId),
           PeerNames::of(seat.partnerName, seat.partner));
    if (tft.textWidth(label, 2) > r.w - 12) phrase(seat.deviceId, seat.partner);
    if (tft.textWidth(label, Ui::Type::Text) > r.w - 12) {
        char fit[120];
        Ui::fitInto(tft, label, fit, sizeof(fit), static_cast<int16_t>(r.w - 12), Ui::Type::Text);
        snprintf(label, sizeof(label), "%s", fit);
    }
    if (!rowPressable(kind)) {
        /* Busy with somebody else, and so not a button: a flat fill. */
        tft.fillRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::surface());
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::muted(), Ui::surface());
        tft.drawString(label, r.x + r.w / 2, r.y + r.h / 2, 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    const bool invites = kind == RowKind::Invites;
    Ui::drawButton(tft, r, label, invites ? Ui::success() : Ui::surface(), Ui::outline(),
                   invites ? Ui::onFill(Ui::success()) : Ui::text());
}

void MicroPolyGame::renderLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    tft.fillRect(0, TOP_BAR_HEIGHT, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT - TOP_BAR_HEIGHT, Ui::bg());
    /* The seat chips and the length chips are drawn by renderDynamic(), the
     * same code that repaints one of them alone. */
    if (savedBehind_) {
        Ui::drawButton(tft, carryOnRect(), tr("Carry on"), Ui::success(), Ui::outline(), Ui::onFill(Ui::success()));
        const Rect fresh{163, startRect().y, 147, startRect().h};
        Ui::drawButton(tft, fresh, tr("New game"), Ui::panel(), Ui::outline(), Ui::text());
    } else {
        Ui::drawButton(tft, startRect(), tr("Start Vepoly"), Ui::success(), Ui::outline(),
                       Ui::onFill(Ui::success()));
    }
    Ui::setNextStop(tft, savedBehind_ ? carryOnRect() : startRect());
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        drawSeatRow(tft, lobbyRowRect(i), seats_[i]);
    }
    const bool low = lobbyNote_ == nullptr && seatCount_ > 0 && host.batteryLow();
    char note[160];
    if (lobbyNote_ != nullptr) {
        snprintf(note, sizeof(note), tr(lobbyNote_), lobbyNoteWho_);
    } else {
        snprintf(note, sizeof(note), "%s",
                 low              ? tr("Battery low: a nearby game may not finish.")
                 : seatCount_ > 0 ? tr("Choices travel by Bluetooth. Anyone near hears them.")
                                  : tr("Tap a seat: Player, Computer or Off."));
    }
    char fit[160];
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::readOn(lobbyNote_ != nullptr || low ? Ui::warning() : Ui::muted(), Ui::bg()), Ui::bg());
    Ui::fitInto(tft, note, fit, sizeof(fit), GAME_CANVAS_WIDTH - 8, Ui::Type::Caption);
    tft.drawString(fit, GAME_CANVAS_WIDTH / 2, 164, Ui::Type::Caption);
    if (seatCount_ == 0) {
        /* Two lines, each a translation of its own: the words are split
         * where the English breaks, which a language may move. */
        const int16_t step = max<int16_t>(12, Lang::lineHeight(Ui::Type::Caption));
        Ui::fitInto(tft, tr("Two consoles can play: an administrator"), fit, sizeof(fit), GAME_CANVAS_WIDTH - 8, Ui::Type::Caption);
        tft.drawString(fit, GAME_CANVAS_WIDTH / 2, 184, Ui::Type::Caption);
        Ui::fitInto(tft, tr("switches Beacon and Nearby on."), fit, sizeof(fit), GAME_CANVAS_WIDTH - 8, Ui::Type::Caption);
        tft.drawString(fit, GAME_CANVAS_WIDTH / 2, static_cast<int16_t>(184 + step), Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}

// ---- the render passes ---------------------------------------------------------------------

void MicroPolyGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    if (mode_ == Mode::Lobby) {
        lobbyStale_ = true;
        return;
    }
    if (dealOpen_) {
        renderDeal(tft, 0x3F);
        dealParts_ = 0;
        return;
    }
    /* A heavy frame round the board, the felt in the middle, the banner. */
    tft.drawRect(BX - 1, BY - 1, BOARD_PX + 2, BOARD_PX + 2, ink());
    tft.fillRect(MID_X, MID_Y, MID_W, MID_W, felt());
    drawBanner(tft);
    for (uint8_t q = 0; q < Mp::SQUARES; ++q) drawSquare(tft, q);
    dirty_ = 0;
    playersStale_ = true;
    middleStale_ = true;
    diceStale_ = true;
    newsStale_ = true;
    drawnButtons_ = 0xFFFFFFFFU;
    pausePainted_ = false;
}

void MicroPolyGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (mode_ == Mode::Lobby) {
        if (lobbyStale_) {
            renderLobby(host);
            lobbyStale_ = false;
            lobbyParts_ = 0x1F;
        }
        for (uint8_t c = 0; c < Mp::MAX_PLAYERS; ++c) {
            if (lobbyParts_ & (1U << c)) drawSeatChip(tft, c);
        }
        if (lobbyParts_ & 0x10) {
            for (uint8_t w = 0; w < 2; ++w) {
                const bool on = (w == 0) == shortGame_;
                const Rect r = lengthRect(w);
                tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
                Ui::drawButton(tft, r, w == 0 ? tr("15 rounds") : tr("To the end"),
                               on ? Ui::accent() : Ui::panel(), Ui::outline(),
                               on ? Ui::onFill(Ui::accent()) : Ui::text());
            }
            /* How hard the computers bargain over a deal. */
            const Rect t = temperRect();
            tft.fillRect(t.x, t.y, t.w + Ui::BUTTON_SHADOW_DX, t.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
            char deals[60];
            snprintf(deals, sizeof(deals), tr("Deals: %s"), tr(Mp::Deal::profile(temper_).name));
            Ui::drawButton(tft, t, deals, Ui::panel(), Ui::outline(), Ui::text());
        }
        lobbyParts_ = 0;
        return;
    }
    if (dealOpen_) {
        if (dealParts_ != 0) renderDeal(tft, dealParts_);
        dealParts_ = 0;
        return;
    }
    if (dirty_ != 0) {
        pausePainted_ = false;
        for (uint8_t q = 0; q < Mp::SQUARES; ++q) {
            if (dirty_ & (1UL << q)) drawSquare(tft, q);
        }
        dirty_ = 0;
    }
    if (middleStale_) {
        pausePainted_ = false;
        drawCard(tft);
        middleStale_ = false;
    }
    if (diceStale_) {
        pausePainted_ = false;
        drawDice(tft);
        diceStale_ = false;
    }
    if (playersStale_) {
        drawPlayers(tft);
        playersStale_ = false;
    }
    if (newsStale_) {
        drawNews(tft);
        newsStale_ = false;
    }
    const bool sure = state_.phase != Mp::Phase::Over && millis() < confirmUntilMs_;
    const uint32_t sig = buttonsSignature(buttons(), sure);
    if (sig != drawnButtons_) {
        drawButtons(tft, sure);
        drawnButtons_ = sig;
        confirmShown_ = sure;
    }
    drawPause(tft);
}

#if GUME_HAS_NAV_KEYS
/* A square's stop is under its picture, so the square is drawn again whole. */
bool MicroPolyGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (mode_ == Mode::Lobby) return false;
    const uint8_t q = squareAt(static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2));
    if (q == Mp::NO_SQUARE) return false;
    drawSquare(host.display(), q);
    return true;
}
#endif
