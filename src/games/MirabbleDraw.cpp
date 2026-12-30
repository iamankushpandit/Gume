// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MirabbleGame.h"
#include "ui/Lang.h"
#include "ui/Stops.h"
#include "engine/PeerNames.h"

using Lang::tr;

/* Board geometry and every pixel of Mirabble.
 *
 * Nothing on the board repaints wholesale during play. Each of the 121
 * squares has a dirty bit and is drawn by an idempotent function that paints
 * its whole box: the square, its bonus mark, and a tile if one is on it. A
 * tile laid, taken back or arriving from the other console repaints one
 * square; a turn played repaints the squares it touched and the last turn's.
 * The panel is four parts, each repainted only when what it shows changed.
 * A full repaint is for entering the screen, a new game and the pause card
 * going away. */

namespace {

// ---- the board: every rectangle below is derived from these ----------------
constexpr int16_t CELL = 18;              // a square and the line beside it
constexpr int16_t SQ = CELL - 1;          // the square itself
constexpr int16_t BX = 4;
constexpr int16_t BY = 34;
constexpr int16_t FRAME = 3;
constexpr int16_t BOARD_PX = Mb::SIZE * CELL;
constexpr int16_t PANEL_X = BX + BOARD_PX + FRAME + 6;
constexpr int16_t PANEL_W = GAME_CANVAS_WIDTH - PANEL_X - 3;

constexpr int16_t TILE_W = 24;
constexpr int16_t TILE_H = 26;
constexpr int16_t TILE_GAP = 3;
constexpr int16_t RACK_Y = 74;
constexpr int16_t RACK_PITCH = TILE_H + 2;
/* The picked-up ring is drawn one pixel outside its slot (PICK_OUT), so the
 * area the rack clears reaches that far round every slot. */
constexpr int16_t PICK_OUT = 1;
constexpr Rect RACK_CLEAR{PANEL_X - PICK_OUT, RACK_Y - PICK_OUT, PANEL_W + 2 * PICK_OUT,
                          2 * RACK_PITCH + PICK_OUT};
static_assert(BX + BOARD_PX + FRAME <= RACK_CLEAR.x, "clearing the rack would bite the board's frame");
constexpr Rect BAG_RECT{PANEL_X + 3 * (TILE_W + TILE_GAP), RACK_Y + RACK_PITCH, TILE_W + 1, TILE_H};

constexpr Rect SCORE_RECT0{PANEL_X, 33, PANEL_W, 18};
constexpr Rect SCORE_RECT1{PANEL_X, 53, PANEL_W, 18};
constexpr Rect NEWS_RECT{PANEL_X, RACK_Y + 2 * RACK_PITCH, PANEL_W, 18};
constexpr Rect PLAY_RECT{PANEL_X, 150, PANEL_W, 26};
constexpr int16_t HALF_W = (PANEL_W - 4) / 2;
constexpr Rect RECALL_RECT{PANEL_X, 180, HALF_W, 23};
constexpr Rect SWAP_RECT{PANEL_X + PANEL_W - HALF_W, 180, HALF_W, 23};
constexpr Rect ACTION_RECT{PANEL_X, 207, PANEL_W, 26};

static_assert(4 * TILE_W + 3 * TILE_GAP <= PANEL_W, "four rack tiles overflow the panel");
static_assert(BY + BOARD_PX + FRAME <= GAME_CANVAS_HEIGHT, "the board falls off the canvas");
static_assert(SCORE_RECT1.y + SCORE_RECT1.h <= RACK_CLEAR.y, "the scores run into the rack");
static_assert(RACK_CLEAR.y + RACK_CLEAR.h <= NEWS_RECT.y, "the rack runs into the news");
static_assert(NEWS_RECT.y + NEWS_RECT.h <= PLAY_RECT.y, "the news runs into Play");
static_assert(PLAY_RECT.y + PLAY_RECT.h + Ui::BUTTON_SHADOW_DY <= RECALL_RECT.y, "Play's shadow");
static_assert(RECALL_RECT.y + RECALL_RECT.h + Ui::BUTTON_SHADOW_DY <= ACTION_RECT.y, "Recall's shadow");
static_assert(ACTION_RECT.y + ACTION_RECT.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "End's shadow falls off the canvas");
static_assert(PANEL_X + PANEL_W + Ui::BUTTON_SHADOW_DX <= GAME_CANVAS_WIDTH, "the panel is too wide");

// ---- colours: board art, fixed in every theme like Chess's squares ---------
uint16_t frame()      { return Ui::rgb(24, 66, 72); }
uint16_t plain()      { return Ui::rgb(220, 231, 218); }
uint16_t word3()      { return Ui::rgb(224, 86, 70); }
uint16_t word2()      { return Ui::rgb(244, 166, 150); }
uint16_t letter3()    { return Ui::rgb(44, 116, 196); }
uint16_t letter2()    { return Ui::rgb(148, 202, 238); }
uint16_t starGold()   { return Ui::rgb(255, 204, 64); }
uint16_t tileFace()   { return Ui::rgb(252, 234, 186); }
uint16_t tileEdge()   { return Ui::rgb(194, 150, 86); }
uint16_t tileSheen()  { return Ui::rgb(255, 248, 226); }
uint16_t newFace()    { return Ui::rgb(255, 208, 92); }
uint16_t newEdge()    { return Ui::rgb(206, 140, 30); }
uint16_t theirFace()  { return Ui::rgb(206, 240, 214); }
uint16_t theirEdge()  { return Ui::rgb(96, 166, 120); }
uint16_t greyFace()   { return Ui::rgb(186, 186, 190); }
uint16_t greyEdge()   { return Ui::rgb(120, 120, 126); }
uint16_t ink()        { return Ui::rgb(52, 36, 22); }
uint16_t pick()       { return Ui::rgb(40, 196, 255); }
uint16_t sack()       { return Ui::rgb(196, 148, 92); }
uint16_t sackDark()   { return Ui::rgb(124, 84, 46); }
uint16_t seatColour(uint8_t seat) {
    return seat == 0 ? Ui::rgb(255, 178, 48) : Ui::rgb(84, 176, 255);
}

uint32_t fnv(uint32_t h, uint8_t b) { return (h ^ b) * 16777619U; }

}   // namespace

// ---- geometry ------------------------------------------------------------------

Rect MirabbleGame::cellRect(uint8_t cell) {
    return Rect{static_cast<int16_t>(BX + Mb::col(cell) * CELL),
                static_cast<int16_t>(BY + Mb::row(cell) * CELL), SQ, SQ};
}

Rect MirabbleGame::slotRect(uint8_t slot) {
    const uint8_t rowIdx = slot < 4 ? 0 : 1;
    const uint8_t k = slot < 4 ? slot : static_cast<uint8_t>(slot - 4);
    return Rect{static_cast<int16_t>(PANEL_X + k * (TILE_W + TILE_GAP)),
                static_cast<int16_t>(RACK_Y + rowIdx * RACK_PITCH), TILE_W, TILE_H};
}

Rect MirabbleGame::rackArea() {
    return Rect{PANEL_X, RACK_Y, PANEL_W, 2 * RACK_PITCH - 2};
}

Rect MirabbleGame::boardArea() {
    return Rect{static_cast<int16_t>(BX - FRAME), static_cast<int16_t>(BY - FRAME),
                static_cast<int16_t>(BOARD_PX + 2 * FRAME - 1),
                static_cast<int16_t>(BOARD_PX + 2 * FRAME - 1)};
}

Rect MirabbleGame::playRect() { return PLAY_RECT; }
Rect MirabbleGame::recallRect() { return RECALL_RECT; }
Rect MirabbleGame::swapRect() { return SWAP_RECT; }
Rect MirabbleGame::actionRect() { return ACTION_RECT; }

Rect MirabbleGame::lobbyRowRect(uint8_t row) {
    return Rect{10, static_cast<int16_t>(68 + row * 34), 300, 30};
}

namespace {
constexpr int16_t LEVEL_CHIP_W = 92;
constexpr int16_t LEVEL_CHIP_GAP = 8;
}   // namespace

Rect MirabbleGame::computerRect() {
    Rect r = lobbyRowRect(1);
    r.w = static_cast<int16_t>(r.w - LEVEL_CHIP_W - LEVEL_CHIP_GAP);
    return r;
}

Rect MirabbleGame::levelChipRect() {
    const Rect row = lobbyRowRect(1);
    static_assert(Ui::CHIP_H <= 30, "the chip shares the computer's row");
    return Rect{static_cast<int16_t>(row.x + row.w - LEVEL_CHIP_W), row.y, LEVEL_CHIP_W, row.h};
}

Rect MirabbleGame::resultRect() {
    return Rect{static_cast<int16_t>(BX + 19), static_cast<int16_t>(BY + 46), 160, 104};
}

uint8_t MirabbleGame::cellAt(int16_t x, int16_t y) {
    if (x < BX - 2 || y < BY - 2 || x >= BX + BOARD_PX + 1 || y >= BY + BOARD_PX + 1) {
        return Mb::NO_CELL;
    }
    int16_t c = static_cast<int16_t>((x - BX) / CELL);
    int16_t r = static_cast<int16_t>((y - BY) / CELL);
    if (c < 0) c = 0;
    if (r < 0) r = 0;
    if (c >= Mb::SIZE) c = Mb::SIZE - 1;
    if (r >= Mb::SIZE) r = Mb::SIZE - 1;
    return Mb::cellAt(static_cast<uint8_t>(r), static_cast<uint8_t>(c));
}

// ---- tiles ---------------------------------------------------------------------

/* A tile's value, in font 1 with its bottom-right corner at (right, bottom).
 * It was a hand-plotted digit three pixels by five, which on a scaled panel
 * -- every tablet -- came out as specks; the font goes through the same
 * renderer as the letter beside it, so it is as sharp as the letter. */
void MirabbleGame::drawValue(Ui::Renderer& tft, int16_t right, int16_t bottom, uint8_t value, uint16_t colour) {
    if (value > 9) return;
    const char text[2] = {static_cast<char>('0' + value), 0};
    tft.setTextDatum(BR_DATUM);
    tft.setTextColor(colour);
    tft.drawString(text, right, bottom, 1);
    tft.setTextDatum(MC_DATUM);
}

void MirabbleGame::drawTile(Ui::Renderer& tft, const Rect& r, uint8_t letter, uint8_t tone) {
    uint16_t face = tileFace();
    uint16_t edge = tileEdge();
    switch (tone) {
        case 1:
        case 4: face = newFace(); edge = newEdge(); break;
        case 2: face = theirFace(); edge = theirEdge(); break;
        case 5: face = greyFace(); edge = greyEdge(); break;
        default: break;
    }
    const bool big = r.h >= TILE_H;
    const int16_t rad = big ? 4 : 3;
    /* A bevel: the edge colour is the tile's body, the face sits up and to
     * the left of it, and a pale line along the top catches the light. The
     * edge is a fill, not an outline: the square under it is the stop. */
    tft.fillRoundRect(r.x, r.y, r.w, r.h, rad, edge);
    tft.fillRoundRect(r.x, r.y, r.w - 1, r.h - 2, rad, face);
    tft.drawFastHLine(r.x + rad, r.y + 1, r.w - 2 * rad - 1, tone == 5 ? face : tileSheen());
    char s[2] = {Mb::glyph(letter), 0};
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink());
    /* The value sits in the face's bottom-right corner, clear of the letter:
     * the face is r.w - 1 by r.h - 2, and font 1's digits are 5 by 7. */
    if (big) {
        tft.drawString(s, r.x + 10, r.y + 13, 4);
        drawValue(tft, static_cast<int16_t>(r.x + r.w - 3), static_cast<int16_t>(r.y + r.h - 3),
                  Mb::letterValue(letter), ink());
    } else {
        tft.drawString(s, r.x + 6, r.y + 8, 2);
        drawValue(tft, static_cast<int16_t>(r.x + r.w - 2), static_cast<int16_t>(r.y + r.h - 2),
                  Mb::letterValue(letter), ink());
    }
    tft.setTextDatum(TL_DATUM);
}

// ---- the board --------------------------------------------------------------------

void MirabbleGame::drawCell(Ui::Renderer& tft, uint8_t cell) const {
    const Rect r = cellRect(cell);
    const Mb::Bonus b = Mb::bonus(cell);
    uint16_t fill = plain();
    const char* label = nullptr;
    uint16_t labelInk = TFT_WHITE;
    switch (b) {
        case Mb::Bonus::Word3: fill = word3(); label = "3W"; break;
        case Mb::Bonus::Word2: fill = word2(); label = "2W"; labelInk = Ui::rgb(120, 40, 36); break;
        case Mb::Bonus::Letter3: fill = letter3(); label = "3L"; break;
        case Mb::Bonus::Letter2: fill = letter2(); label = "2L"; labelInk = Ui::rgb(22, 70, 120); break;
        case Mb::Bonus::Star: fill = word2(); break;
        default: break;
    }
    /* A fill and an outline of the one square: the d-pad's selector stops
     * on it, and the outline in its own colour changes nothing. */
    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    tft.drawRect(r.x, r.y, r.w, r.h, fill);

    uint8_t letter = st_.board[cell];
    uint8_t tone = 0;
    if (letter == Mb::EMPTY) {
        for (uint8_t i = 0; i < pending_.count; ++i) {
            if (pending_.p[i].cell == cell) {
                letter = pending_.p[i].letter;
                tone = 1;
            }
        }
        if (phase_ == Phase::Remote) {
            for (uint8_t i = 0; i < rx_.count; ++i) {
                if (rx_.p[i].cell == cell) {
                    letter = rx_.p[i].letter;
                    tone = 2;
                }
            }
        }
    } else {
        /* The other side's last turn, so a young player can see what changed. */
        const bool theirs = mode_ == Mode::Local || static_cast<uint8_t>(1 - st_.toMove) != rackSeat();
        for (uint8_t i = 0; i < lastCount_ && theirs; ++i) {
            if (lastCells_[i] == cell) tone = 2;
        }
    }
    if (letter != Mb::EMPTY) {
        drawTile(tft, r, letter, tone);
        return;
    }
    const int16_t cx = static_cast<int16_t>(r.x + SQ / 2);
    const int16_t cy = static_cast<int16_t>(r.y + SQ / 2);
    if (b == Mb::Bonus::Star) {
        Ui::drawStarShape(tft, cx, cy, 7, starGold(), true);
    } else if (label != nullptr) {
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(labelInk);
        tft.drawString(label, cx + 1, cy + 1, 1);
        tft.setTextDatum(TL_DATUM);
    }
}

// ---- the panel -----------------------------------------------------------------------

uint8_t MirabbleGame::playState() const {
    if (!boardLive()) return 0;
    if (swapMode_) return 3;
    if (pending_.count == 0 || !preview_.ok()) return 0;
    return millis() < sureUntilMs_ ? 2 : 1;
}

void MirabbleGame::drawScores(Ui::Renderer& tft) const {
    for (uint8_t seat = 0; seat < Mb::PLAYERS; ++seat) {
        const Rect r = seat == 0 ? SCORE_RECT0 : SCORE_RECT1;
        const bool active = !st_.over && st_.toMove == seat && mode_ != Mode::Waiting;
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        if (active) tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, Ui::surface());
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        if (st_.over && (st_.winner == seat || st_.winner == Mb::DRAW)) {
            Ui::drawStarShape(tft, r.x + 8, cy, 7, seatColour(seat), true);
        } else {
            tft.fillCircle(r.x + 8, cy, 5, seatColour(seat));
            if (active) tft.drawCircle(r.x + 8, cy, 6, Ui::text());
        }
        /* Cut by measuring, never at a byte: a letter may be two. */
        char name[48];
        Ui::shortenInto(tft, seatName(seat), name, sizeof(name), static_cast<int16_t>(r.w - 52), Ui::Type::Text);
        char score[6];
        snprintf(score, sizeof(score), "%u", static_cast<unsigned>(st_.score[seat]));
        tft.setTextColor(Ui::text());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(name, r.x + 17, cy + 1, 2);
        tft.setTextDatum(MR_DATUM);
        tft.drawString(score, r.x + r.w - 4, cy + 1, 2);
        tft.setTextDatum(TL_DATUM);
    }
}

void MirabbleGame::drawRack(Ui::Renderer& tft) const {
    tft.fillRect(RACK_CLEAR.x, RACK_CLEAR.y, RACK_CLEAR.w, RACK_CLEAR.h, Ui::bg());
    if (phase_ == Phase::Handover && !st_.over) {
        /* Face down until the player whose turn it is says they are holding
         * the console. One button: the whole rack. */
        const Rect r = rackArea();
        Ui::drawButton(tft, Rect{r.x, static_cast<int16_t>(r.y + 6), static_cast<int16_t>(r.w - 2),
                                 static_cast<int16_t>(r.h - 14)},
                       tr("Show tiles"), Ui::accent(), Ui::outline(), Ui::onFill(Ui::accent()));
        return;
    }
    const uint8_t seat = rackSeat();
    for (uint8_t i = 0; i < Mb::RACK; ++i) {
        const Rect r = slotRect(i);
        /* The well the tile sits in: a fill and an outline of one rounded
         * rectangle, so an empty slot is still a place the selector can be. */
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
        const uint8_t letter = st_.rack[seat][i];
        if (letter == Mb::EMPTY || slotPending(i) || mode_ == Mode::Waiting) continue;
        if (selected_ == i) {
            /* Picked up: gold, and ringed. Not lifted out of its well -- a
             * fill reaching past the well would hide the slot from the
             * d-pad's selector, which finds it by the well's outline. */
            drawTile(tft, r, letter, 4);
            tft.drawRoundRect(r.x - PICK_OUT, r.y - PICK_OUT, r.w + 2 * PICK_OUT, r.h + 2 * PICK_OUT, 5,
                              pick());
            tft.drawRoundRect(r.x, r.y, r.w - 1, r.h - 2, 4, pick());
        } else {
            drawTile(tft, r, letter, (swapMarks_ & (1U << i)) ? 5 : 3);
        }
    }
    /* The bag, with what is left in it. */
    const Rect b = BAG_RECT;
    tft.fillRoundRect(b.x + 1, b.y + 7, b.w - 2, b.h - 7, 7, sack());
    tft.fillRect(b.x + 8, b.y + 2, b.w - 16, 6, sack());
    tft.fillRect(b.x + 6, b.y + 6, b.w - 12, 2, sackDark());
    char n[4];
    snprintf(n, sizeof(n), "%u", static_cast<unsigned>(st_.bagCount));
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink());
    tft.drawString(n, b.x + b.w / 2, b.y + 17, 2);
    tft.setTextDatum(TL_DATUM);
}

void MirabbleGame::drawNews(Ui::Renderer& tft) const {
    const Rect r = NEWS_RECT;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    if (message_[0] == 0) return;
    /* An English literal is translated here; a composed line already is.
     * Cut to the strip at font 1 if it does not fit at font 2. */
    const char* text = tr(message_);
    const uint8_t font = tft.textWidth(text, Ui::Type::Text) <= r.w - 8 ? 2 : 1;
    char fit[96];
    Ui::fitInto(tft, text, fit, sizeof(fit), static_cast<int16_t>(r.w - 8), font);
    uint16_t colour = tone_ == 0 ? Ui::muted() : Ui::text();
    if (tone_ >= 2) {
        /* A pill: a fault to fix, or a Mirabble to celebrate. */
        const uint16_t fill = tone_ == 3 ? starGold() : Ui::warning();
        tft.fillRoundRect(r.x, r.y, r.w, r.h, r.h / 2, fill);
        colour = tone_ == 3 ? ink() : Ui::onFill(fill);
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(colour);
    tft.drawString(fit, r.x + r.w / 2, r.y + r.h / 2 + 1, font);
    tft.setTextDatum(TL_DATUM);
}

void MirabbleGame::drawButtons(Ui::Renderer& tft, bool sure) const {
    for (const Rect& r : {PLAY_RECT, RECALL_RECT, SWAP_RECT, ACTION_RECT}) {
        tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    }
    const uint8_t play = playState();
    char label[48];
    if (play == 1) {
        snprintf(label, sizeof(label), tr("Play +%u"), static_cast<unsigned>(preview_.score));
        Ui::drawButton(tft, PLAY_RECT, label, Ui::success(), Ui::outline(), Ui::onFill(Ui::success()));
    } else if (play == 2) {
        Ui::drawButton(tft, PLAY_RECT, tr("Sure? Play"), Ui::warning(), Ui::outline(),
                       Ui::onFill(Ui::warning()));
    } else if (play == 3) {
        uint8_t n = 0;
        for (uint8_t i = 0; i < Mb::RACK; ++i) n = static_cast<uint8_t>(n + ((swapMarks_ >> i) & 1));
        if (n == 0) {
            snprintf(label, sizeof(label), "%s", tr("Pass"));
        } else {
            snprintf(label, sizeof(label), tr("Swap %u"), static_cast<unsigned>(n));
        }
        Ui::drawButton(tft, PLAY_RECT, label, Ui::accent(), Ui::outline(), Ui::onFill(Ui::accent()));
    } else {
        Ui::drawPagerButton(tft, PLAY_RECT, tr("Play"), false);
    }
    const bool live = boardLive();
    if (swapMode_) {
        Ui::drawPagerButton(tft, RECALL_RECT, tr("Back"), true);
    } else {
        Ui::drawPagerButton(tft, RECALL_RECT, tr("Undo"), live && pending_.count > 0);
    }
    Ui::drawPagerButton(tft, SWAP_RECT, tr("Swap"), live && pending_.count == 0 && !swapMode_);
    if (mode_ == Mode::Waiting) {
        Ui::drawButton(tft, ACTION_RECT, tr("Cancel"), Ui::panel(), Ui::outline(), Ui::text());
    } else if (phase_ == Phase::Over) {
        Ui::drawButton(tft, ACTION_RECT, tr("New game"), Ui::success(), Ui::outline(),
                       Ui::onFill(Ui::success()));
    } else if (sure) {
        Ui::drawButton(tft, ACTION_RECT, tr("Sure?"), Ui::warning(), Ui::outline(),
                       Ui::onFill(Ui::warning()));
    } else {
        Ui::drawButton(tft, ACTION_RECT, tr("End"), Ui::panel(), Ui::outline(), Ui::text());
    }
    Ui::setNextStop(tft, phase_ == Phase::Over ? ACTION_RECT : Rect{0, 0, 0, 0});   // never End
}

void MirabbleGame::drawResult(Ui::Renderer& tft) const {
    const Rect r = resultRect();
    /* Fills only -- a border is a larger fill under the card -- so the card
     * is not a stop for the selector; New game, on the panel, is. */
    tft.fillRoundRect(r.x + 3, r.y + 4, r.w, r.h, 10, Ui::shade(frame(), 60));
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 10, starGold());
    tft.fillRoundRect(r.x + 3, r.y + 3, r.w - 6, r.h - 6, 8, Ui::panel());
    char title[96];
    if (st_.winner == Mb::DRAW) {
        snprintf(title, sizeof(title), "%s", tr("A draw!"));
    } else if (mode_ == Mode::Local) {
        snprintf(title, sizeof(title), tr("%s wins!"), seatName(st_.winner));
    } else {
        snprintf(title, sizeof(title), "%s", st_.winner == rackSeat() ? tr("You win!") : tr("Good game!"));
    }
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text());
    const uint8_t font = tft.textWidth(title, 4) <= r.w - 16 ? 4 : 2;
    tft.drawString(title, r.x + r.w / 2, r.y + 12, font);
    for (uint8_t seat = 0; seat < Mb::PLAYERS; ++seat) {
        const int16_t y = static_cast<int16_t>(r.y + 48 + seat * 20);
        tft.fillCircle(r.x + 26, y + 7, 5, seatColour(seat));
        char name[48];
        Ui::shortenInto(tft, seatName(seat), name, sizeof(name), static_cast<int16_t>(r.w - 100), Ui::Type::Text);
        char score[6];
        snprintf(score, sizeof(score), "%u", static_cast<unsigned>(st_.score[seat]));
        tft.setTextDatum(TL_DATUM);
        tft.drawString(name, r.x + 38, y, 2);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(score, r.x + r.w - 22, y, 2);
    }
    tft.setTextDatum(TL_DATUM);
}

void MirabbleGame::drawPanel(Ui::Renderer& tft) {
    uint32_t scores = 2166136261U;
    scores = fnv(fnv(scores, st_.score[0] & 0xFF), st_.score[0] >> 8);
    scores = fnv(fnv(scores, st_.score[1] & 0xFF), st_.score[1] >> 8);
    scores = fnv(fnv(fnv(fnv(scores, st_.toMove), st_.over), st_.winner), static_cast<uint8_t>(mode_));
    if (scores != drawnScores_) {
        drawScores(tft);
        drawnScores_ = scores;
    }
    uint32_t rack = fnv(fnv(2166136261U, static_cast<uint8_t>(phase_)), static_cast<uint8_t>(mode_));
    const uint8_t seat = rackSeat();
    for (uint8_t i = 0; i < Mb::RACK; ++i) rack = fnv(rack, st_.rack[seat][i]);
    uint8_t pendingMask = 0;
    for (uint8_t i = 0; i < pending_.count; ++i) pendingMask |= static_cast<uint8_t>(1U << pendingSlot_[i]);
    rack = fnv(fnv(fnv(fnv(rack, pendingMask), selected_), swapMarks_), st_.bagCount);
    rack = fnv(rack, seat);
    if (rack != drawnRack_) {
        drawRack(tft);
        drawnRack_ = rack;
    }
    uint32_t news = fnv(2166136261U, tone_);
    for (const char* c = message_; *c != 0; ++c) news = fnv(news, static_cast<uint8_t>(*c));
    if (news != drawnNews_) {
        drawNews(tft);
        drawnNews_ = news;
    }
    const bool sure = phase_ != Phase::Over && millis() < confirmUntilMs_;
    uint32_t buttons = fnv(fnv(2166136261U, playState()), static_cast<uint8_t>(preview_.score));
    buttons = fnv(fnv(fnv(buttons, swapMarks_), pending_.count), static_cast<uint8_t>(mode_));
    buttons = fnv(fnv(fnv(buttons, sure), static_cast<uint8_t>(phase_)), swapMode_);
    buttons = fnv(buttons, boardLive());
    if (buttons != drawnButtons_) {
        drawButtons(tft, sure);
        drawnButtons_ = buttons;
        confirmShown_ = sure;
    }
}

// ---- the lobby -------------------------------------------------------------------------

void MirabbleGame::drawSeatRow(Ui::Renderer& tft, const Rect& r, const NearbySeat& seat) {
    const RowKind kind = rowKind(seat);
    char label[128] = {0};
    auto phrase = [&](const char* who, const char* partner) {
        switch (kind) {
            case RowKind::Invites: snprintf(label, sizeof(label), tr("%s invites you"), who); break;
            case RowKind::Asking: snprintf(label, sizeof(label), tr("%s is asking %s"), who, partner); break;
            case RowKind::Playing: snprintf(label, sizeof(label), tr("%s is playing %s"), who, partner); break;
            case RowKind::PlayBusy: snprintf(label, sizeof(label), tr("Play %s (in a game)"), who); break;
            case RowKind::Play: snprintf(label, sizeof(label), tr("Play %s"), who); break;
        }
    };
    phrase(PeerNames::of(seat.name, seat.deviceId),
           PeerNames::of(seat.partnerName, seat.partner));
    if (tft.textWidth(label, 2) > r.w - 12) phrase(seat.deviceId, seat.partner);
    if (!rowPressable(kind)) {
        /* Busy, so not a button: a flat fill, no outline, no shadow. */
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

void MirabbleGame::renderLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    tft.fillRect(0, TOP_BAR_HEIGHT, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT - TOP_BAR_HEIGHT, Ui::bg());
    /* The name, spelled in tiles: the game says what it is before a word of
     * explanation. Fills only, so none of them is a stop. */
    static const char NAME[] = "MIRABBLE";
    constexpr int16_t n = sizeof(NAME) - 1;
    constexpr int16_t w = n * TILE_W + (n - 1) * TILE_GAP;
    const int16_t x0 = static_cast<int16_t>((GAME_CANVAS_WIDTH - w) / 2);
    for (int16_t i = 0; i < n; ++i) {
        const Rect r{static_cast<int16_t>(x0 + i * (TILE_W + TILE_GAP)),
                     static_cast<int16_t>(36 + ((i & 1) ? 2 : 0)), TILE_W, TILE_H};
        drawTile(tft, r, static_cast<uint8_t>(NAME[i] - 'A' + 1), i == 0 ? 1 : 3);
    }
    Ui::drawButton(tft, lobbyRowRect(0),
                   savedBehind_ == Mode::Local ? tr("Carry on: two players") : tr("Two players"),
                   Ui::panel(), Ui::outline(), Ui::text());
    Ui::drawButton(tft, computerRect(),
                   savedBehind_ == Mode::Computer ? tr("Carry on: computer") : tr("Play the computer"),
                   Ui::panel(), Ui::outline(), Ui::text());
    Ui::setNextStop(tft, savedBehind_ == Mode::Computer ? computerRect() : lobbyRowRect(0));
    Ui::drawChip(tft, levelChipRect(), tr("Level"), levelName(level_));
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        drawSeatRow(tft, lobbyRowRect(static_cast<uint8_t>(i + 2)), seats_[i]);
    }
    const bool low = lobbyNote_[0] == 0 && seatCount_ > 0 && host.batteryLow();
    /* The note is an English literal, translated here, or a line already
     * composed. */
    const char* note = lobbyNote_[0] != 0 ? tr(lobbyNote_)
                       : low              ? tr("Battery low: a nearby game may not finish.")
                       : seatCount_ > 0   ? tr("Tiles travel by Bluetooth. Anyone near hears them.")
                                          : tr("An administrator can switch Beacon and Nearby on.");
    tft.setTextDatum(BC_DATUM);
    tft.setTextColor(Ui::readOn(lobbyNote_[0] != 0 || low ? Ui::warning() : Ui::muted(), Ui::bg()), Ui::bg());
    tft.drawString(note, GAME_CANVAS_WIDTH / 2, GAME_CANVAS_HEIGHT - 4, lobbyNote_[0] != 0 ? 2 : 1);
    tft.setTextDatum(TL_DATUM);
}

// ---- the render passes -------------------------------------------------------------------

void MirabbleGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    if (mode_ == Mode::Lobby) {
        lobbyStale_ = true;
        return;
    }
    const Rect area = boardArea();
    tft.fillRoundRect(area.x, area.y, area.w, area.h, 4, frame());
    for (uint8_t c = 0; c < Mb::CELLS; ++c) drawCell(tft, c);
    for (uint32_t& d : dirty_) d = 0;
    drawnScores_ = drawnRack_ = drawnNews_ = drawnButtons_ = 0xFFFFFFFFU;
    resultShown_ = false;
    pausePainted_ = false;
    drawPause(tft);
}

void MirabbleGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (mode_ == Mode::Lobby) {
        if (lobbyStale_) {
            renderLobby(host);
            lobbyStale_ = false;
            levelStale_ = false;
        } else if (levelStale_) {
            /* A press on the chip changes the chip and nothing else. */
            Ui::drawChip(tft, levelChipRect(), tr("Level"), levelName(level_));
            levelStale_ = false;
        }
        return;
    }
    bool any = false;
    for (uint8_t c = 0; c < Mb::CELLS; ++c) {
        if (dirty_[c >> 5] & (1UL << (c & 31))) {
            drawCell(tft, c);
            any = true;
        }
    }
    if (any) {
        for (uint32_t& d : dirty_) d = 0;
        pausePainted_ = false;   // a square under the card
        resultShown_ = false;
    }
    drawPanel(tft);
    if (phase_ == Phase::Over && !resultShown_) {
        drawResult(tft);
        resultShown_ = true;
    }
    drawPause(tft);
}

#if GUME_HAS_NAV_KEYS
/* A square's stop is under its tile, a slot's under its tile: each is drawn
 * again whole. */
bool MirabbleGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (mode_ == Mode::Lobby) return false;
    Ui::Renderer& tft = host.display();
    const int16_t x = static_cast<int16_t>(box.x + box.w / 2);
    const int16_t y = static_cast<int16_t>(box.y + box.h / 2);
    const uint8_t cell = cellAt(x, y);
    if (cell != Mb::NO_CELL && boardArea().contains(x, y, 0)) {
        drawCell(tft, cell);
        return true;
    }
    if (rackArea().contains(x, y, 0)) {
        drawRack(tft);
        return true;
    }
    return false;
}
#endif
