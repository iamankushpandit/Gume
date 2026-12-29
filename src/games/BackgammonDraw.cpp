// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BackgammonGame.h"
#include "ui/Lang.h"
#include "ui/Stops.h"
#include "engine/PeerNames.h"

using Lang::tr;

/* Board geometry and every pixel of Backgammon.
 *
 * Nothing on the board repaints wholesale during play. Each point, the bar
 * and the tray is a place with a dirty bit, drawn by an idempotent function
 * that clears its own box and paints the triangle and the stack over it; a
 * move repaints the two or three places it touched. The panel is four parts,
 * each repainted only when what it shows changed. A full repaint happens on
 * entering the screen and starting a game. */

namespace {

// ---- the board: every rectangle below is derived from these ----------------
//
// Two layouts, one per canvas (Game::playsInPortrait()). A backgammon board is
// wider than it is tall, and so is portrait's canvas once the top bar is off
// it: the board goes across the top, a pixel a point narrower and its points
// a little shorter, and the panel goes under it -- the turn and the dice on
// the left, the pips and the news on the right, and Roll, Undo and End in a
// row along the bottom. Landscape is the layout this screen always had,
// number for number. Every function below asks geoFor() with the canvas it
// has now (tall_, read off the display at every entry point).
constexpr int16_t BAR_W = 14;
constexpr int16_t TRAY_W = 18;
constexpr int16_t R = 7;                 // checker radius
constexpr int16_t PITCH = 15;            // checker spacing in a stack
constexpr uint8_t STACK_SHOWN = 5;       // a taller stack shows its count
constexpr int16_t DIE = 28;

struct Geo {
    int16_t bx, by;          // the board's top left
    int16_t col;             // one point's width
    int16_t boardH;          // both rows of points and the gap between
    int16_t ptH, triH;       // a point's column, and its triangle
    int16_t halfW, barX, rightX, boardR, trayX;
    Rect turn;
    int16_t diceX, diceY;
    Rect dice, news, roll, undo, action;
};

constexpr Geo makeGeo(int16_t bx, int16_t by, int16_t col, int16_t boardH, int16_t ptH,
                      int16_t triH, Rect turn, int16_t diceX, int16_t diceY, Rect news, Rect roll,
                      Rect undo, Rect action) {
    return Geo{bx, by, col, boardH, ptH, triH,
               static_cast<int16_t>(6 * col),
               static_cast<int16_t>(bx + 6 * col),
               static_cast<int16_t>(bx + 6 * col + BAR_W),
               static_cast<int16_t>(bx + 12 * col + BAR_W),
               static_cast<int16_t>(bx + 12 * col + BAR_W + 2),
               turn, diceX, diceY, Rect{diceX, diceY, turn.w, DIE + 12}, news, roll, undo, action};
}

/* Landscape: the panel is the column right of the tray. */
constexpr int16_t L_PANEL_X = 4 + 12 * 17 + BAR_W + 2 + TRAY_W + 4;
constexpr int16_t L_PANEL_W = GAME_CANVAS_WIDTH - L_PANEL_X - 4;
constexpr Geo LAND = makeGeo(4, 34, 17, 202, 96, 88,
                             Rect{L_PANEL_X, 36, L_PANEL_W, 16}, L_PANEL_X, 56,
                             Rect{L_PANEL_X, 98, L_PANEL_W, 50}, Rect{L_PANEL_X, 150, L_PANEL_W, 26},
                             Rect{L_PANEL_X, 180, L_PANEL_W, 24}, Rect{L_PANEL_X, 207, L_PANEL_W, 26});
/* Portrait: the board centred across the top, the panel under it. */
constexpr int16_t P_W = GAME_CANVAS_HEIGHT, P_H = GAME_CANVAS_WIDTH;
constexpr int16_t P_COL = 16;
constexpr int16_t P_BX = (P_W - (12 * P_COL + BAR_W + 2 + TRAY_W) + 2) / 2;
constexpr int16_t P_BOARD_H = 190;
constexpr int16_t P_PANEL_Y = 33 + P_BOARD_H + 6;
constexpr int16_t P_LEFT_W = 100;
constexpr int16_t P_NEWS_X = P_BX - 2 + P_LEFT_W + 6;
constexpr int16_t P_BUTTON_Y = 290, P_BUTTON_H = 26, P_BUTTON_W = 72;
constexpr int16_t P_RIGHT = P_BX + 12 * P_COL + BAR_W + 2 + TRAY_W;
constexpr Geo PORT = makeGeo(P_BX, 33, P_COL, P_BOARD_H, 88, 80,
                             Rect{static_cast<int16_t>(P_BX - 2), P_PANEL_Y, P_LEFT_W, 16},
                             static_cast<int16_t>(P_BX - 2), P_PANEL_Y + 20,
                             Rect{P_NEWS_X, P_PANEL_Y, static_cast<int16_t>(P_RIGHT - P_NEWS_X), 50},
                             Rect{static_cast<int16_t>(P_BX - 2), P_BUTTON_Y, P_BUTTON_W, P_BUTTON_H},
                             Rect{static_cast<int16_t>(P_BX - 2 + P_BUTTON_W + 4), P_BUTTON_Y, P_BUTTON_W, P_BUTTON_H},
                             Rect{static_cast<int16_t>(P_BX - 2 + 2 * (P_BUTTON_W + 4)), P_BUTTON_Y,
                                  static_cast<int16_t>(P_RIGHT - (P_BX - 2 + 2 * (P_BUTTON_W + 4))), P_BUTTON_H});

constexpr const Geo& geoFor(bool tall) { return tall ? PORT : LAND; }

static_assert(2 * R + 1 <= LAND.col && 2 * R + 1 <= PORT.col, "a checker is wider than its point");
static_assert(STACK_SHOWN * PITCH <= LAND.ptH && STACK_SHOWN * PITCH <= PORT.ptH,
              "five checkers overflow a point");
static_assert(2 * LAND.ptH < LAND.boardH && 2 * PORT.ptH < PORT.boardH, "the two rows of points overlap");
static_assert(LAND.by + LAND.boardH <= GAME_CANVAS_HEIGHT, "the board falls off the canvas");
static_assert(LAND.trayX + TRAY_W + 4 == L_PANEL_X && LAND.boardR == 222,
              "landscape moved: it is the layout this screen always had");
static_assert(L_PANEL_W >= 66 && PORT.turn.w >= 66, "the panel cannot hold two dice");
static_assert(LAND.dice.y + LAND.dice.h <= LAND.news.y, "dice run into the pips");
static_assert(LAND.news.y + LAND.news.h <= LAND.roll.y, "the message runs into Roll");
static_assert(LAND.action.y + LAND.action.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "End's shadow falls off the canvas");
/* Portrait: the board under the top bar and inside the canvas, the panel
 * under the board, its two columns side by side, the buttons below both. */
static_assert(PORT.by - 2 >= TOP_BAR_HEIGHT && PORT.bx - 2 >= 4 && P_RIGHT <= P_W - 4,
              "portrait's board leaves the canvas or meets the top bar");
static_assert(PORT.by + PORT.boardH + 2 < P_PANEL_Y, "portrait's panel runs into the board");
static_assert(PORT.dice.y + DIE + 3 + 8 < P_BUTTON_Y && PORT.news.y + PORT.news.h < P_BUTTON_Y,
              "portrait's dice or news run into the buttons");
static_assert(PORT.turn.x + PORT.turn.w < PORT.news.x, "portrait's dice run into the news");
static_assert(PORT.news.w >= L_PANEL_W, "portrait's news is narrower than landscape's");
static_assert(P_BUTTON_Y + P_BUTTON_H + Ui::BUTTON_SHADOW_DY <= P_H &&
                  PORT.action.x + PORT.action.w + Ui::BUTTON_SHADOW_DX <= P_W,
              "portrait's buttons fall off the canvas");
static_assert(PORT.action.w - 12 >= 50, "End's button is too narrow for 'New game'");

// ---- colours: board art, fixed in every theme like Chess's squares ---------
uint16_t felt()      { return Ui::rgb(28, 96, 62); }
uint16_t wood()      { return Ui::rgb(96, 62, 38); }
uint16_t trayWood()  { return Ui::rgb(70, 45, 28); }
uint16_t triLight()  { return Ui::rgb(222, 190, 140); }
uint16_t triDark()   { return Ui::rgb(160, 70, 52); }
uint16_t whiteFill() { return Ui::rgb(246, 242, 232); }
uint16_t whiteEdge() { return Ui::rgb(120, 110, 95); }
uint16_t blackFill() { return Ui::rgb(44, 44, 54); }
uint16_t blackEdge() { return Ui::rgb(190, 190, 205); }
uint16_t dieFace()   { return Ui::rgb(252, 252, 250); }
uint16_t dieUsed()   { return Ui::rgb(150, 150, 150); }
uint16_t ink()       { return Ui::rgb(26, 34, 48); }
/* A source that is picked up, and where it can go: cyan, which is none of
 * the board's own colours. */
uint16_t hilite()    { return Ui::rgb(120, 230, 255); }

uint32_t fnv(uint32_t h, uint8_t b) { return (h ^ b) * 16777619U; }

}   // namespace

// ---- geometry ------------------------------------------------------------------

Rect BackgammonGame::pointRect(uint8_t i) const {
    const Geo& g = geoFor(tall_);
    /* White's 1-point is bottom right and the points run anticlockwise to the
     * 24 at top right, so White travels right-to-left along the top and
     * left-to-right along the bottom into its home, bottom right. */
    int16_t x;
    if (i < 6) {
        x = static_cast<int16_t>(g.rightX + (5 - i) * g.col);
    } else if (i < 12) {
        x = static_cast<int16_t>(g.bx + (11 - i) * g.col);
    } else if (i < 18) {
        x = static_cast<int16_t>(g.bx + (i - 12) * g.col);
    } else {
        x = static_cast<int16_t>(g.rightX + (i - 18) * g.col);
    }
    const int16_t y = i >= 12 ? g.by : static_cast<int16_t>(g.by + g.boardH - g.ptH);
    return Rect{x, y, g.col, g.ptH};
}

Rect BackgammonGame::barRect() const { const Geo& g = geoFor(tall_); return Rect{g.barX, g.by, BAR_W, g.boardH}; }
Rect BackgammonGame::trayRect() const { const Geo& g = geoFor(tall_); return Rect{g.trayX, g.by, TRAY_W, g.boardH}; }
Rect BackgammonGame::rollRect() const { const Geo& g = geoFor(tall_); return g.roll; }
Rect BackgammonGame::undoRect() const { const Geo& g = geoFor(tall_); return g.undo; }
Rect BackgammonGame::actionRect() const { const Geo& g = geoFor(tall_); return g.action; }

/* Landscape's rows as they always were; portrait's a little taller, across
 * its narrower canvas. */
Rect BackgammonGame::lobbyRowRect(uint8_t row) const {
    if (tall_) return Rect{10, static_cast<int16_t>(38 + row * 42), P_W - 20, 36};
    return Rect{10, static_cast<int16_t>(38 + row * 34), 300, 30};
}

uint8_t BackgammonGame::placeAt(int16_t x, int16_t y) const {
    const Geo& g = geoFor(tall_);
    if (y < g.by || y >= g.by + g.boardH) {
        return Bg::NO_POINT;
    }
    /* By column, not by Rect slop: at 17px the columns are narrower than the
     * slop, so "nearest column" is the only honest reading of a tap. */
    if (x >= g.trayX - 1 && x < g.trayX + TRAY_W + 3) return Bg::OFF;
    if (x >= g.barX && x < g.rightX) return Bg::BAR;
    const bool top = y < g.by + g.boardH / 2;
    int16_t k;
    bool left;
    if (x >= g.bx - 3 && x < g.barX) {
        k = static_cast<int16_t>((x - g.bx) / g.col);
        left = true;
    } else if (x >= g.rightX && x < g.boardR) {
        k = static_cast<int16_t>((x - g.rightX) / g.col);
        left = false;
    } else {
        return Bg::NO_POINT;
    }
    if (k < 0) k = 0;
    if (k > 5) k = 5;
    if (top) return static_cast<uint8_t>(left ? 12 + k : 18 + k);
    return static_cast<uint8_t>(left ? 11 - k : 5 - k);
}

void BackgammonGame::markPlace(uint8_t place) {
    if (place <= Bg::OFF) {
        dirtyPlaces_ |= (1UL << place);
    }
}

// ---- the board -------------------------------------------------------------------

void BackgammonGame::drawChecker(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t side) {
    const bool white = side == Bg::WHITE;
    tft.fillCircle(cx, cy, R, white ? whiteFill() : blackFill());
    tft.drawCircle(cx, cy, R, white ? whiteEdge() : blackEdge());
    tft.drawCircle(cx, cy, R - 3, white ? whiteEdge() : blackEdge());
}

void BackgammonGame::drawPoint(Ui::Renderer& tft, uint8_t i) const {
    const Geo& g = geoFor(tall_);
    const Rect r = pointRect(i);
    const bool top = i >= 12;
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    tft.fillRect(r.x, r.y, r.w, r.h, felt());
    /* An outline in the fill's own colour, before anything is drawn on it, so
     * nothing on the panel changes: a fill and an outline of one rectangle is
     * what the d-pad's selector stops at, and A presses this place. */
    tft.drawRect(r.x, r.y, r.w, r.h, felt());
    const uint16_t tri = (i & 1) ? triDark() : triLight();
    if (top) {
        tft.fillTriangle(r.x, r.y, r.x + r.w - 1, r.y, cx, r.y + g.triH, tri);
    } else {
        tft.fillTriangle(r.x, r.y + r.h - 1, r.x + r.w - 1, r.y + r.h - 1, cx,
                         r.y + r.h - 1 - g.triH, tri);
    }

    const int8_t v = pos_.pt[i];
    const uint8_t count = static_cast<uint8_t>(v < 0 ? -v : v);
    const uint8_t side = v > 0 ? Bg::WHITE : Bg::BLACK;
    const uint8_t shown = count < STACK_SHOWN ? count : STACK_SHOWN;
    auto slotY = [&](uint8_t s) {
        return top ? static_cast<int16_t>(r.y + R + 1 + s * PITCH)
                   : static_cast<int16_t>(r.y + r.h - 2 - R - s * PITCH);
    };
    for (uint8_t s = 0; s < shown; ++s) {
        drawChecker(tft, cx, slotY(s), side);
    }
    if (count > STACK_SHOWN) {
        char n[4];
        snprintf(n, sizeof(n), "%u", static_cast<unsigned>(count));
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(side == Bg::WHITE ? ink() : static_cast<uint16_t>(TFT_WHITE));
        tft.drawString(n, cx, slotY(STACK_SHOWN - 1) + 1, 1);
        tft.setTextDatum(TL_DATUM);
    }
    if (selected_ == i && shown > 0) {
        /* The checker that is picked up: a thick cyan ring, inside its own
         * circle, so putting it down needs nothing erased. */
        const int16_t cy = slotY(static_cast<uint8_t>(shown - 1));
        tft.drawCircle(cx, cy, R, hilite());
        tft.drawCircle(cx, cy, R - 1, hilite());
    }
    if (isTarget(i)) {
        /* Where it would land: a dot on the next slot -- over a blot, which a
         * landing would hit -- and the column outlined. */
        const uint8_t slot = (count == 1 && side == Bg::opponent(toMove_)) ? 0
                             : (shown < STACK_SHOWN ? shown : STACK_SHOWN - 1);
        tft.fillCircle(cx, slotY(slot), 4, hilite());
        tft.drawRect(r.x, r.y, r.w, r.h, hilite());
    }
}

void BackgammonGame::drawBar(Ui::Renderer& tft) const {
    const Geo& g = geoFor(tall_);
    tft.fillRect(g.barX, g.by, BAR_W, g.boardH, wood());
    tft.drawRect(g.barX, g.by, BAR_W, g.boardH, wood());   // a stop, as a point is
    const int16_t cx = static_cast<int16_t>(g.barX + BAR_W / 2);
    const int16_t mid = static_cast<int16_t>(g.by + g.boardH / 2);
    /* White waits above the middle, Black below: each nearer the side of the
     * board it re-enters on. */
    for (uint8_t side = 0; side < 2; ++side) {
        const uint8_t n = pos_.bar[side];
        const uint8_t shown = n < 4 ? n : 4;
        for (uint8_t s = 0; s < shown; ++s) {
            const int16_t cy = side == Bg::WHITE ? static_cast<int16_t>(mid - 10 - s * PITCH)
                                                 : static_cast<int16_t>(mid + 10 + s * PITCH);
            drawChecker(tft, cx, cy, side);
            if (s + 1 == shown && selected_ == Bg::BAR && side == toMove_) {
                tft.drawCircle(cx, cy, R, hilite());
                tft.drawCircle(cx, cy, R - 1, hilite());
            }
        }
        if (n > 4) {
            char t[4];
            snprintf(t, sizeof(t), "%u", static_cast<unsigned>(n));
            const int16_t cy = side == Bg::WHITE ? static_cast<int16_t>(mid - 10 - 3 * PITCH)
                                                 : static_cast<int16_t>(mid + 10 + 3 * PITCH);
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(side == Bg::WHITE ? ink() : static_cast<uint16_t>(TFT_WHITE));
            tft.drawString(t, cx, cy + 1, 1);
            tft.setTextDatum(TL_DATUM);
        }
    }
}

void BackgammonGame::drawTray(Ui::Renderer& tft) const {
    const Geo& g = geoFor(tall_);
    tft.fillRect(g.trayX, g.by, TRAY_W, g.boardH, trayWood());
    tft.drawRect(g.trayX, g.by, TRAY_W, g.boardH, trayWood());   // a stop, as a point is
    /* Borne-off checkers as edge-on slabs: Black's at the top, beside its
     * home; White's at the bottom, beside its. Fifteen fit either half. */
    for (uint8_t n = 0; n < pos_.off[Bg::BLACK]; ++n) {
        tft.fillRect(g.trayX + 2, g.by + 3 + n * 6, TRAY_W - 4, 4, blackFill());
    }
    for (uint8_t n = 0; n < pos_.off[Bg::WHITE]; ++n) {
        tft.fillRect(g.trayX + 2, g.by + g.boardH - 7 - n * 6, TRAY_W - 4, 4, whiteFill());
    }
    if (isTarget(Bg::OFF)) {
        const int16_t y = toMove_ == Bg::WHITE ? static_cast<int16_t>(g.by + g.boardH / 2) : g.by;
        tft.drawRect(g.trayX, y, TRAY_W, g.boardH / 2, hilite());
        tft.drawRect(g.trayX + 1, y + 1, TRAY_W - 2, g.boardH / 2 - 2, hilite());
    }
}

// ---- the panel -------------------------------------------------------------------

uint8_t BackgammonGame::rollButtonState() const {
    if (phase_ == Phase::DoneReady) return 2;                          // Done
    if (phase_ == Phase::Opening && mode_ != Mode::Remote && mode_ != Mode::Waiting) return 1;
    if (phase_ == Phase::Roll && humanTurn()) return 1;                // Roll
    return 0;                                                          // Roll, greyed
}

bool BackgammonGame::undoEnabled() const {
    return turnCount_ > 0 && humanTurn() &&
           (phase_ == Phase::Moving || phase_ == Phase::DoneReady);
}

void BackgammonGame::drawTurnLine(Ui::Renderer& tft) const {
    const Geo& g = geoFor(tall_);
    tft.fillRect(g.turn.x, g.turn.y, g.turn.w, g.turn.h, Ui::bg());
    const uint8_t side = phase_ == Phase::Over ? winner_ : toMove_;
    tft.fillCircle(g.turn.x + 6, g.turn.y + 8, 6,
                   side == Bg::WHITE ? whiteFill() : blackFill());
    tft.drawCircle(g.turn.x + 6, g.turn.y + 8, 6,
                   side == Bg::WHITE ? whiteEdge() : blackEdge());
    /* Cut to the line by measuring, never at a byte: a letter may be two. */
    char name[48];
    Ui::shortenInto(tft, sideName(side), name, sizeof(name), static_cast<int16_t>(g.turn.w - 16), Ui::Type::Text);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(name, g.turn.x + 16, g.turn.y, 2);
}

void BackgammonGame::drawDice(Ui::Renderer& tft) const {
    const Geo& g = geoFor(tall_);
    tft.fillRect(g.dice.x, g.dice.y, g.dice.w, g.dice.h, Ui::bg());
    if (rolled_.count == 0) {
        return;
    }
    const bool doubles = rolled_.count == 4;
    for (uint8_t k = 0; k < 2; ++k) {
        const uint8_t face = rolled_.value[doubles ? 0 : k];
        /* A die is used once its value is no longer among the dice to play;
         * on doubles, the second die greys when two of the four are gone. */
        bool live = false;
        if (doubles) {
            live = dice_.count > (k == 0 ? 0 : 2);
        } else {
            for (uint8_t i = 0; i < dice_.count; ++i) live = live || dice_.value[i] == face;
        }
        const int16_t x = static_cast<int16_t>(g.dice.x + 2 + k * (DIE + 8));
        /* The edge is a fill under the face, not an outline over it: a fill
         * and an outline of one rectangle is what the d-pad's selector stops
         * at, and a die is never pressed. */
        tft.fillRoundRect(x, g.diceY, DIE, DIE, 5, ink());
        tft.fillRoundRect(x + 1, g.diceY + 1, DIE - 2, DIE - 2, 4, live ? dieFace() : dieUsed());
        const int16_t cx = static_cast<int16_t>(x + DIE / 2);
        const int16_t cy = static_cast<int16_t>(g.diceY + DIE / 2);
        constexpr int16_t D = 8;
        const bool centre = face & 1;
        if (centre) tft.fillCircle(cx, cy, 3, ink());
        if (face >= 2) {
            tft.fillCircle(cx - D, cy - D, 3, ink());
            tft.fillCircle(cx + D, cy + D, 3, ink());
        }
        if (face >= 4) {
            tft.fillCircle(cx + D, cy - D, 3, ink());
            tft.fillCircle(cx - D, cy + D, 3, ink());
        }
        if (face == 6) {
            tft.fillCircle(cx - D, cy, 3, ink());
            tft.fillCircle(cx + D, cy, 3, ink());
        }
    }
    if (doubles) {
        char line[64];
        snprintf(line, sizeof(line), tr("double, %u left"), static_cast<unsigned>(dice_.count));
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(line, g.dice.x + 2, g.diceY + DIE + 3, 1);
    }
}

void BackgammonGame::drawNews(Ui::Renderer& tft) const {
    const Geo& g = geoFor(tall_);
    tft.fillRect(g.news.x, g.news.y, g.news.w, g.news.h, Ui::bg());
    /* The pip count: how far each side still has to go. Watching it fall is
     * most of what a young player learns about racing. */
    char pips[48];
    snprintf(pips, sizeof(pips), tr("W%u B%u"), static_cast<unsigned>(Bg::pipCount(pos_, Bg::WHITE)),
             static_cast<unsigned>(Bg::pipCount(pos_, Bg::BLACK)));
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(pips, g.news.x + 2, g.news.y, 1);
    /* Two lines of the message under the pips. drawWrappedText() draws a
     * line only where the whole of its pitch fits, and Hindi's is 20 rows to
     * Latin's 18, so a box of 38 held one line and the rest of the sentence
     * was lost (issue 175). Two of its pitch: still above Roll, 2px away. */
    const int16_t pitch = max<int16_t>(18, Lang::lineHeight(Ui::Type::Text));
    Ui::drawWrappedText(tft, tr(message_),
                        Rect{g.news.x, static_cast<int16_t>(g.news.y + 12), g.news.w,
                             max<int16_t>(38, static_cast<int16_t>(2 * pitch))},
                        Ui::text(), Ui::Type::Text, Align::Left);
}

void BackgammonGame::drawButtons(Ui::Renderer& tft, bool sure) const {
    const Geo& g = geoFor(tall_);
    for (const Rect& r : {g.roll, g.undo, g.action}) {
        tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    }
    const uint8_t roll = rollButtonState();
    if (roll == 2) {
        Ui::drawButton(tft, g.roll, tr("Done"), Ui::success(), Ui::outline(),
                       Ui::inkFor(Ui::success()));
    } else {
        Ui::drawPagerButton(tft, g.roll, tr("Roll"), roll == 1);
    }
    Ui::drawPagerButton(tft, g.undo, tr("Undo"), undoEnabled());
    if (mode_ == Mode::Waiting) {
        /* Takes the invitation back, at one press: nothing is lost by it. */
        Ui::drawButton(tft, g.action, tr("Cancel"), Ui::panel(), Ui::outline(), Ui::text());
    } else if (phase_ == Phase::Over) {
        Ui::drawButton(tft, g.action, tr("New game"), Ui::success(), Ui::outline(),
                       Ui::inkFor(Ui::success()));
    } else if (sure) {
        Ui::drawButton(tft, g.action, tr("Sure?"), Ui::warning(), Ui::outline(), Ui::inkFor(Ui::warning()));
    } else {
        Ui::drawButton(tft, g.action, tr("End"), Ui::panel(), Ui::outline(), Ui::text());
    }
    Ui::setNextStop(tft, phase_ == Phase::Over ? g.action : Rect{0, 0, 0, 0});   // never End
}

void BackgammonGame::drawPanel(Ui::Renderer& tft) {
    const uint16_t turn = static_cast<uint16_t>(
        toMove_ | (phase_ == Phase::Over ? 2 : 0) | (winner_ << 2) |
        (static_cast<uint8_t>(mode_) << 3));
    if (turn != drawnTurn_) {
        drawTurnLine(tft);
        drawnTurn_ = turn;
    }
    uint32_t dice = 2166136261U;
    for (uint8_t i = 0; i < Bg::MAX_DICE; ++i) {
        dice = fnv(fnv(dice, rolled_.value[i]), dice_.value[i]);
    }
    dice = fnv(fnv(dice, rolled_.count), dice_.count);
    if (dice != drawnDice_) {
        drawDice(tft);
        drawnDice_ = dice;
    }
    uint32_t news = fnv(fnv(2166136261U, static_cast<uint8_t>(Bg::pipCount(pos_, Bg::WHITE))),
                        static_cast<uint8_t>(Bg::pipCount(pos_, Bg::BLACK)));
    for (const char* c = message_; *c != 0; ++c) news = fnv(news, static_cast<uint8_t>(*c));
    if (news != drawnNews_) {
        drawNews(tft);
        drawnNews_ = news;
    }
    const bool sure = phase_ != Phase::Over && millis() < confirmUntilMs_;
    const uint16_t buttons = static_cast<uint16_t>(rollButtonState() | (undoEnabled() ? 4 : 0) |
                                                   (sure ? 8 : 0) | (phase_ == Phase::Over ? 16 : 0) |
                                                   (mode_ == Mode::Waiting ? 32 : 0));
    if (buttons != drawnButtons_) {
        drawButtons(tft, sure);
        drawnButtons_ = buttons;
        confirmShown_ = sure;
    }
}

// ---- the lobby -----------------------------------------------------------------------

/* One console in the room: who it is and what it is doing, which is also
 * whether the row is a button. See RowKind. */
void BackgammonGame::drawSeatRow(Ui::Renderer& tft, const Rect& r, const NearbySeat& seat) {
    const RowKind kind = rowKind(seat);
    char label[128] = {0};
    auto phrase = [&](const char* who, const char* partner) {
        switch (kind) {
            case RowKind::Invites: snprintf(label, sizeof(label), tr("%s invites you"), who); break;
            case RowKind::Asking:
                snprintf(label, sizeof(label), tr("%s is asking %s"), who, partner);
                break;
            case RowKind::Playing:
                snprintf(label, sizeof(label), tr("%s is playing %s"), who, partner);
                break;
            case RowKind::PlayBusy:
                snprintf(label, sizeof(label), tr("Play %s (in a game)"), who);
                break;
            case RowKind::Play: snprintf(label, sizeof(label), tr("Play %s"), who); break;
        }
    };
    /* The owner's names for the two consoles when they fit the row, and the
     * tags they advertise -- four characters, which always fit -- when not. */
    phrase(PeerNames::of(seat.name, seat.deviceId),
         PeerNames::of(seat.partnerName, seat.partner));
    if (tft.textWidth(label, 2) > r.w - 12) {
        phrase(seat.deviceId, seat.partner);
    }
    if (!rowPressable(kind)) {
        /* Busy with somebody else, and so not a button: a flat fill with no
         * outline and no shadow. A fill and an outline of one rectangle is
         * what the d-pad's selector stops at, and this must not be a stop. */
        tft.fillRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::surface());
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::muted(), Ui::surface());
        tft.drawString(label, r.x + r.w / 2, r.y + r.h / 2, 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    const bool invites = kind == RowKind::Invites;
    Ui::drawButton(tft, r, label, invites ? Ui::success() : Ui::surface(), Ui::outline(),
                   invites ? Ui::inkFor(Ui::success()) : Ui::text());
}

void BackgammonGame::renderLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    tft.fillRect(0, TOP_BAR_HEIGHT, w, h - TOP_BAR_HEIGHT, Ui::bg());
    /* A game of the player's own that this lobby came up in front of is
     * carried on from its row, and the row says so. */
    Ui::drawButton(tft, lobbyRowRect(0),
                   savedBehind_ == Mode::Local ? tr("Carry on: two players") : tr("Two players"),
                   Ui::panel(), Ui::outline(), Ui::text());
    Ui::drawButton(tft, lobbyRowRect(1),
                   savedBehind_ == Mode::Computer ? tr("Carry on: the computer")
                                                  : tr("Play the computer"),
                   Ui::panel(), Ui::outline(), Ui::text());
    Ui::setNextStop(tft, lobbyRowRect(savedBehind_ == Mode::Computer ? 1 : 0));
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        drawSeatRow(tft, lobbyRowRect(static_cast<uint8_t>(i + 2)), seats_[i]);
    }
    /* Why a game just vanished, else what nearby play is and who can switch
     * it on -- an administrator, since the radio is admin-only; playing is not. */
    /* A low battery outranks the usual note, below a note about a game that
     * just ended: a console that dies mid-game cannot tell anyone. */
    const bool low = lobbyNote_[0] == 0 && seatCount_ > 0 && host.batteryLow();
    /* The note is an English literal, translated here, or a line already
     * composed. */
    const char* note = lobbyNote_[0] != 0 ? tr(lobbyNote_)
                       : low              ? tr("Battery low: a nearby game may not finish.")
                       : seatCount_ > 0   ? tr("Moves travel by Bluetooth. Anyone near hears them.")
                                          : tr("An administrator can switch Beacon and Nearby on.");
    tft.setTextDatum(BC_DATUM);
    tft.setTextColor(Ui::readOn(lobbyNote_[0] != 0 || low ? Ui::warning() : Ui::muted(), Ui::bg()), Ui::bg());
    const uint8_t font = lobbyNote_[0] != 0 ? 2 : 1;
    /* One line where it fits, which is landscape; two on portrait's
     * narrower canvas, the second on the line the one would have used. */
    if (tft.textWidth(note, font) <= w - 16) {
        tft.drawString(note, w / 2, h - 4, font);
    } else {
        char lines[2][Ui::WRAP_LINE_MAX];
        const uint8_t n = Ui::wrapLines(tft, note, static_cast<int16_t>(w - 16), font, lines, 2);
        const int16_t lineH = max<int16_t>(font == 1 ? 11 : 17, Lang::lineHeight(font));
        for (uint8_t i = 0; i < n && i < 2; ++i) {
            tft.drawString(lines[i], w / 2, static_cast<int16_t>(h - 4 - (n - 1 - i) * lineH), font);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

// ---- the render passes ------------------------------------------------------------------

void BackgammonGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    takeCanvas(tft);
    const Geo& g = geoFor(tall_);
    Ui::clear(tft);
    host.drawTopBar(title());
    if (mode_ == Mode::Lobby) {
        lobbyStale_ = true;
        return;
    }
    tft.fillRect(g.bx - 2, g.by - 2, g.boardR - g.bx + 4, g.boardH + 4, wood());
    for (uint8_t i = 0; i < Bg::POINTS; ++i) {
        drawPoint(tft, i);
    }
    drawBar(tft);
    drawTray(tft);
    dirtyPlaces_ = 0;
    drawnTurn_ = 0xFFFF;
    drawnDice_ = 0xFFFFFFFFU;
    drawnNews_ = 0xFFFFFFFFU;
    drawnButtons_ = 0xFFFF;
    pausePainted_ = false;   // the board was just repainted under it
    drawPause(tft);
}

void BackgammonGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    takeCanvas(tft);
    if (mode_ == Mode::Lobby) {
        if (lobbyStale_) {
            renderLobby(host);
            lobbyStale_ = false;
        }
        return;
    }
    if (dirtyPlaces_ != 0) {
        pausePainted_ = false;   // a place under the card
        for (uint8_t i = 0; i < Bg::POINTS; ++i) {
            if (dirtyPlaces_ & (1UL << i)) drawPoint(tft, i);
        }
        if (dirtyPlaces_ & (1UL << Bg::BAR)) drawBar(tft);
        if (dirtyPlaces_ & (1UL << Bg::OFF)) drawTray(tft);
        dirtyPlaces_ = 0;
    }
    drawPanel(tft);
    drawPause(tft);
}

Rect BackgammonGame::stopsRect() const {
    const Geo& g = geoFor(tall_);
    return Rect{static_cast<int16_t>(g.bx - 2), static_cast<int16_t>(g.by - 2),
                static_cast<int16_t>(g.trayX + TRAY_W - g.bx + 2), static_cast<int16_t>(g.boardH + 4)};
}
static_assert(LAND.trayX + TRAY_W <= LAND.turn.x && PORT.by + PORT.boardH + 2 <= PORT.turn.y,
              "the board's stops would take in the panel's buttons");

Rect BackgammonGame::boardArea() const {
    const Geo& g = geoFor(tall_);
    return Rect{static_cast<int16_t>(g.bx - 2), static_cast<int16_t>(g.by - 2),
                static_cast<int16_t>(g.boardR - g.bx + 4), static_cast<int16_t>(g.boardH + 4)};
}

#if GUME_HAS_NAV_KEYS
/* A point's stop is under its triangle and checkers, and the bar's and the
 * tray's under theirs, so each is drawn again whole. */
bool BackgammonGame::repaintUnderRing(AppContext& host, const Rect& box) {
    takeCanvas(host.display());
    if (mode_ == Mode::Lobby) return false;
    const uint8_t place = placeAt(static_cast<int16_t>(box.x + box.w / 2),
                                  static_cast<int16_t>(box.y + box.h / 2));
    if (place == Bg::NO_POINT) return false;
    Ui::Renderer& tft = host.display();
    if (place == Bg::BAR) {
        drawBar(tft);
    } else if (place == Bg::OFF) {
        drawTray(tft);
    } else {
        drawPoint(tft, place);
    }
    return true;
}
#endif
