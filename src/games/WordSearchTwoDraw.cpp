// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Word Search: the choice of one player or two, and everything only two
 * players see. A player is a colour and a shape everywhere -- a disc for
 * player 1, a square for player 2 -- so no part of it rests on colour. */

#include "WordSearchGame.h"
#include "WordSearchLayout.h"
#include "ui/Lang.h"

using Lang::tr;

#include <stdio.h>

namespace {
namespace WS = WordSearch;
constexpr int16_t SHAPE = 21;              // a player's shape with its number in it
constexpr int16_t ROW_SHAPE = 9;           // and without, beside a word
constexpr int16_t ROW_TEXT = ROW_SHAPE + 5;

/* The result: two boxes, side by side or one over the other,
 * with a heading above and a line or two buttons below. */
struct Pair {
    Rect box[2];
    int16_t headY;                         // the heading's middle
    int16_t footY;                         // where what is under them starts
};
/* The choice: three boxes, one under another. */
struct Choice {
    Rect first;
    int16_t step;
    int16_t headY;
    int16_t footY;
};
constexpr uint8_t CHOICES = 3;
constexpr Choice choiceFor(int16_t w, int16_t h) {
    return h > w ? Choice{Rect{20, 70, static_cast<int16_t>(w - 40), 58}, 64, 50, 266}
                 : Choice{Rect{20, 48, static_cast<int16_t>(w - 40), 48}, 51, 39, 203};
}
constexpr bool choiceFits(const Choice& c, int16_t h) {
    return c.first.y + (CHOICES - 1) * c.step + c.first.h < c.footY && c.first.h < c.step &&
           Ui::Type::height(Ui::Type::Display) + Ui::Type::height(Ui::Type::Text) + 6 <= c.first.h &&
           c.footY + 2 * Ui::Type::height(Ui::Type::Text) + 4 <= h;
}
constexpr Pair resultPair(int16_t w, int16_t h) {
    return h > w ? Pair{{Rect{20, 84, static_cast<int16_t>(w - 40), 78},
                         Rect{20, 170, static_cast<int16_t>(w - 40), 78}}, 58, 268}
                 : Pair{{Rect{20, 80, 136, 96}, Rect{164, 80, 136, 96}}, 56, 192};
}
constexpr int16_t RESULT_BUTTON_H = 32;
constexpr bool footFits(const Pair& p, int16_t h) {
    return p.box[0].y + p.box[0].h < p.footY && p.box[1].y + p.box[1].h < p.footY &&
           p.footY + 2 * Ui::Type::height(Ui::Type::Text) + 4 <= h;
}
static_assert(choiceFits(choiceFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), GAME_CANVAS_HEIGHT) &&
              choiceFits(choiceFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), GAME_CANVAS_WIDTH) &&
              footFits(resultPair(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), GAME_CANVAS_HEIGHT) &&
              footFits(resultPair(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), GAME_CANVAS_WIDTH),
              "the choice or the result does not fit its canvas");

void centred(Ui::Renderer& tft, const char* text, int16_t cx, int16_t cy, int16_t maxW, uint8_t role) {
    char fitted[96];
    Ui::fitInto(tft, text, fitted, sizeof(fitted), maxW, role);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(fitted, cx, cy, role);
    tft.setTextDatum(TL_DATUM);
}
}  // namespace

uint16_t WordSearchGame::playerColour(uint8_t player) const {
    return player == 0 ? Ui::accent() : WS::secondColour(Ui::accent(), Ui::warning(), Ui::text());
}

void WordSearchGame::drawBadge(Ui::Renderer& tft, uint8_t player, const Rect& box, uint16_t colour,
                               bool numbered) const {
    const int16_t cx = static_cast<int16_t>(box.x + box.w / 2);
    const int16_t cy = static_cast<int16_t>(box.y + box.h / 2);
    if (player == 0) {
        tft.fillCircle(cx, cy, box.w / 2, colour);
    } else {
        /* A pixel in, so it does not look the larger of the two. */
        tft.fillRect(box.x + 1, box.y + 1, box.w - 2, box.h - 2, colour);
    }
    if (!numbered) return;
    const char number[2] = {static_cast<char>('1' + player), '\0'};
    tft.setTextColor(Ui::onFill(colour), colour);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(number, cx + 1, cy + 1, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

/* The order is the player's own line first, then what a line was worth, then
 * whose each found word is. */
WordSearchGame::Look WordSearchGame::lookOfTwo(uint8_t row, uint8_t col) const {
    if (onLine(anchor_, dragTo_, row, col)) return match_.turn == 0 ? Held1 : Held2;
    bool mine[2] = {false, false};
    bool given = false;
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        const uint8_t owner = match_.ownerOf(i);
        if (owner == WS::NOBODY || !WS::covers(puzzle_.words[i], row, col)) continue;
        mine[owner] = true;
        given = given || (given_ & (1u << i)) != 0;
    }
    /* The letters too many are red; the word among them is already the other
     * player's. */
    if (wrongFrom_ != NONE && !given && onLine(wrongFrom_, wrongTo_, row, col)) return Wrong;
    if (hintCell_ != NONE && hintCell_ == row * WS::MAX_COLS + col) return Hinted;
    return mine[0] && mine[1] ? MarkBoth : mine[0] ? Mark1 : mine[1] ? Mark2 : Plain;
}

/* The cell as ever -- a fill and an outline of one box, a stop for the d-pad
 * -- then the player's shape inside it, then the letter. */
void WordSearchGame::drawCellTwo(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const {
    const Rect r = cellRect(row, col);
    const bool held = look == Held1 || look == Held2;
    const uint16_t fill = look == Wrong ? Ui::error() : look == Hinted ? Ui::success() : Ui::surface();
    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    tft.drawRect(r.x, r.y, r.w, r.h, held ? Ui::text() : fill == Ui::surface() ? Ui::outline() : fill);

    uint16_t ground = fill;
    if (look == Mark2 || look == MarkBoth || look == Held2) {
        ground = playerColour(1);
        const int16_t in = held ? 3 : 2;
        tft.fillRect(r.x + in, r.y + in, r.w - 2 * in, r.h - 2 * in, ground);
    }
    if (look == Mark1 || look == MarkBoth || look == Held1) {
        ground = playerColour(0);
        tft.fillCircle(r.x + r.w / 2, r.y + r.h / 2, r.w / 2 - (held || look == MarkBoth ? 2 : 1), ground);
    }
    const char letter[2] = {puzzle_.grid[row][col], '\0'};
    const bool plain = ground == Ui::surface();
    tft.setTextColor(plain ? Ui::text() : Ui::onFill(ground), ground);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(letter, r.x + r.w / 2, r.y + r.h / 2 + 1, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    /* A letter too many is crossed out as well as red: in a theme whose red
     * is nearly black, the line is what tells it from a player's square. */
    if (look == Wrong && given_ != 0) {
        const uint16_t ink = Ui::onFill(fill);
        tft.drawLine(r.x + 2, r.y + 2, r.x + r.w - 3, r.y + r.h - 3, ink);
        tft.drawLine(r.x + 3, r.y + 2, r.x + r.w - 2, r.y + r.h - 3, ink);
    }
}

/* One word of the list; somebody's has their shape before it, and is struck
 * through in their colour. */
void WordSearchGame::drawWordRowTwo(Ui::Renderer& tft, uint8_t index) const {
    const Rect r = wordRowRect(index);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    if (index >= puzzle_.count) return;
    const uint8_t owner = match_.ownerOf(index);
    const char* word = WS::WORDS[puzzle_.words[index].word];
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t x = static_cast<int16_t>(r.x + ROW_TEXT);
    const bool taken = owner != WS::NOBODY;
    tft.setTextColor(taken ? Ui::muted() : Ui::text(), Ui::bg());
    tft.setTextDatum(ML_DATUM);
    tft.drawString(word, x, cy, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    if (!taken) return;
    const uint16_t colour = playerColour(owner);
    drawBadge(tft, owner, Rect{r.x, static_cast<int16_t>(cy - ROW_SHAPE / 2), ROW_SHAPE, ROW_SHAPE},
              colour, false);
    tft.fillRect(x - 1, cy, tft.textWidth(word, Ui::Type::Text) + 2, 2, colour);
}

/* A player's shape and points; whose turn it is, filled in their colour. No
 * outline: it is not a control, and the d-pad must not stop on it. */
void WordSearchGame::drawChip(Ui::Renderer& tft, uint8_t player) const {
    const Rect r = layout().chip[player & 1];
    const bool turn = match_.turn == player;
    const uint16_t colour = playerColour(player);
    const uint16_t fill = turn ? colour : Ui::panel();
    const uint16_t ink = turn ? Ui::onFill(colour) : Ui::text();
    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    drawBadge(tft, player, Rect{static_cast<int16_t>(r.x + 5), static_cast<int16_t>(r.y + (r.h - SHAPE) / 2),
                                SHAPE, SHAPE},
              turn ? ink : colour, true);
    const char score[2] = {static_cast<char>('0' + match_.score(player)), '\0'};
    tft.setTextColor(ink, fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(score, r.x + r.w - 20, r.y + r.h / 2 + 1, Ui::Type::Display);
    tft.setTextDatum(TL_DATUM);
}

/* The line over the grid, after the shape of the player it is about. */
void WordSearchGame::drawMessage(Ui::Renderer& tft) const {
    const Rect r = layout().message;
    char text[96];
    const uint8_t about = say_ == Say::Extra ? WS::Match::other(match_.turn) : match_.turn;
    const unsigned player = about + 1u;
    switch (say_) {
    case Say::Turn: snprintf(text, sizeof(text), tr("Player %u: find a word"), player); break;
    case Say::Found:
        snprintf(text, sizeof(text), tr("Player %u found %s!"), player,
                 WS::WORDS[puzzle_.words[sayWord_].word]);
        break;
    case Say::Extra: snprintf(text, sizeof(text), tr("Extra letters! Player %u scores"), player); break;
    case Say::Crooked: snprintf(text, sizeof(text), "%s", tr("Go in a straight line")); break;
    case Say::Check: snprintf(text, sizeof(text), "%s", tr("Press Check, or change it")); break;
    case Say::Short: snprintf(text, sizeof(text), "%s", tr("Too short. Go again")); break;
    case Say::Already: snprintf(text, sizeof(text), "%s", tr("Already found. Go again")); break;
    case Say::NoWord: snprintf(text, sizeof(text), "%s", tr("No word there. No point")); break;
    case Say::Hint: snprintf(text, sizeof(text), "%s", tr("A word starts at the light")); break;
    }
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    const uint16_t colour = playerColour(about);
    drawBadge(tft, about, Rect{static_cast<int16_t>(r.x + 1), static_cast<int16_t>(r.y + 2), 13, 13},
              colour, false);
    char fitted[96];
    Ui::fitInto(tft, text, fitted, sizeof(fitted), static_cast<int16_t>(r.w - 20), Ui::Type::Text);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(fitted, r.x + 20, r.y + 1, Ui::Type::Text);
}

/* Muted until a line made by taps is waiting to be judged; a drag is judged
 * by lifting the finger. */
void WordSearchGame::drawCheck(Ui::Renderer& tft) const {
    const bool ready = say_ == Say::Check;
    const uint16_t fill = ready ? playerColour(match_.turn) : Ui::surface();
    Ui::drawButton(tft, layout().check, tr("Check"), fill, Ui::outline(),
                   ready ? Ui::onFill(fill) : Ui::muted());
}

void WordSearchGame::renderPanelTwo(Ui::Renderer& tft) {
    const uint8_t found = match_.found();
    const bool all = !drawnPanel_;
    if (all) drawHint(tft);
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if (all || ((drawnFound_ ^ found) & (1u << i)) != 0) drawWordRow(tft, i);
    }
    if (all || drawnTurn_ != match_.turn || drawnFound_ != found) {
        drawChip(tft, 0);
        drawChip(tft, 1);
    }
    /* Every change of turn changes the line over the grid, which names it. */
    if (all || drawnSay_ != static_cast<uint8_t>(say_) || drawnTurn_ != match_.turn) {
        drawMessage(tft);
    }
    const bool ready = say_ == Say::Check;
    if (all || drawnCheck_ != ready) drawCheck(tft);
    drawnFound_ = found;
    drawnTurn_ = match_.turn;
    drawnSay_ = static_cast<uint8_t>(say_);
    drawnCheck_ = ready;
    drawnPanel_ = true;
}

Rect WordSearchGame::chooseRect(uint8_t index) const {
    const Choice c = choiceFor(canvasW_, canvasH_);
    return Rect{c.first.x, static_cast<int16_t>(c.first.y + index * c.step), c.first.w, c.first.h};
}

Rect WordSearchGame::resultButtonRect(uint8_t index) const {
    const Pair p = resultPair(canvasW_, canvasH_);
    const int16_t w = static_cast<int16_t>((canvasW_ - 48) / 2);
    return Rect{static_cast<int16_t>(index == 0 ? 20 : canvasW_ - 20 - w), p.footY, w, RESULT_BUTTON_H};
}

/* Each card is a fill and an outline of one box, a stop for the d-pad. */
void WordSearchGame::drawChoose(Ui::Renderer& tft) const {
    const Choice c = choiceFor(canvasW_, canvasH_);
    tft.setTextColor(Ui::text(), Ui::bg());
    centred(tft, tr("How do you want to play?"), canvasW_ / 2, c.headY, canvasW_ - 16, Ui::Type::Text);
    for (uint8_t i = 0; i < CHOICES; ++i) {
        const Rect r = chooseRect(i);
        const uint16_t fill = Ui::panel();
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, fill);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::outline());
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        const int16_t iconX = static_cast<int16_t>(r.x + 34);
        /* The words before the icon: a control is known by the first words in it. */
        const int16_t x = static_cast<int16_t>(r.x + 68);
        const int16_t w = static_cast<int16_t>(r.w - 74);
        char fitted[96];
        tft.setTextColor(Ui::text(), fill);
        tft.setTextDatum(ML_DATUM);
        Ui::fitInto(tft, i == 0 ? tr("1 player") : i == 1 ? tr("No list") : tr("2 players"), fitted,
                    sizeof(fitted), w, Ui::Type::Display);
        tft.drawString(fitted, x, cy - 8, Ui::Type::Display);
        Ui::fitInto(tft, i == 0 ? tr("At your level") : i == 1 ? tr("Find all you can") : tr("Take turns"),
                    fitted, sizeof(fitted), w, Ui::Type::Text);
        tft.drawString(fitted, x, cy + 12, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        if (i == 1) {
            tft.fillCircle(iconX, cy, SHAPE / 2, Ui::success());
            tft.setTextColor(Ui::onFill(Ui::success()), Ui::success());
            centred(tft, "?", iconX + 1, cy + 1, SHAPE, Ui::Type::Text);
        } else {
            for (uint8_t player = 0; player <= i / 2; ++player) {
                const int16_t left = static_cast<int16_t>(iconX - SHAPE / 2 + (i == 0 ? 0 : player == 0 ? -14 : 14));
                drawBadge(tft, player, Rect{left, static_cast<int16_t>(cy - SHAPE / 2), SHAPE, SHAPE},
                          playerColour(player), true);
            }
        }
    }
    tft.setTextColor(Ui::text(), Ui::bg());
    Ui::drawLines(tft, tr("2 players: extra letters give the word away."),
                  20, c.footY, canvasW_ - 40, Ui::Type::height(Ui::Type::Text) + 2, Ui::Type::Text);
}

void WordSearchGame::drawResult(Ui::Renderer& tft) const {
    const Pair p = resultPair(canvasW_, canvasH_);
    const uint8_t winner = match_.winner();
    char text[96];
    if (winner == WS::NOBODY) {
        snprintf(text, sizeof(text), "%s", tr("A draw!"));
    } else {
        snprintf(text, sizeof(text), tr("Player %u wins!"), winner + 1u);
    }
    tft.setTextColor(Ui::text(), Ui::bg());
    centred(tft, text, canvasW_ / 2, p.headY, canvasW_ - 16, Ui::Type::Display);
    for (uint8_t i = 0; i < 2; ++i) {
        /* A fill and no outline: a result, not a control. */
        const Rect& r = p.box[i];
        const uint16_t colour = playerColour(i);
        const bool won = winner == i;
        const uint16_t fill = won ? colour : Ui::panel();
        const uint16_t ink = won ? Ui::onFill(colour) : Ui::text();
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, fill);
        const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
        const int16_t cy = static_cast<int16_t>(r.y + r.h * 2 / 5);
        drawBadge(tft, i, Rect{static_cast<int16_t>(cx - 14 - SHAPE), static_cast<int16_t>(cy - SHAPE / 2),
                               SHAPE, SHAPE},
                  won ? ink : colour, true);
        const char score[2] = {static_cast<char>('0' + match_.score(i)), '\0'};
        tft.setTextColor(ink, fill);
        centred(tft, score, static_cast<int16_t>(cx + 14), cy, 40, Ui::Type::Display);
        snprintf(text, sizeof(text), tr("Puzzles won: %u"), static_cast<unsigned>(match_.won[i]));
        centred(tft, text, cx, static_cast<int16_t>(r.y + r.h - 16), r.w - 8, Ui::Type::Text);
    }
    Ui::drawButton(tft, resultButtonRect(0), tr("Play again"), Ui::panel(), Ui::outline(), Ui::text());
    Ui::drawButton(tft, resultButtonRect(1), tr("Menu"), Ui::panel(), Ui::outline(), Ui::text());
}
