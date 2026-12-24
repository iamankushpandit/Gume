// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Word Search: the card a found word's picture is built on, over the middle
 * of the grid. The bytes and how they are drawn are WordPictures.h's; this is
 * when each part goes on, and how the grid comes back.
 *
 * Nothing on it is ever cleared: a part is painted over the last, and the
 * cells under the card are the only ones painted when it goes. */

#include "WordSearchGame.h"
#include "WordSearchLayout.h"
#include "WordPictureTable.h"

namespace {
namespace WP = WordPictures;

/* A part every so often, then the finished picture to look at, with a blink
 * in the middle of it where the picture has one. */
constexpr uint32_t PART_MS = 300;
constexpr uint32_t ENJOY_MS = 2400;
constexpr uint32_t BLINK_AT_MS = 1000;
constexpr uint32_t BLINK_FOR_MS = 180;

/* The picture, and under it the word. */
constexpr int16_t CARD_W = 124;
constexpr int16_t CARD_H = 150;
constexpr int16_t PICTURE = 116;
constexpr int16_t PICTURE_Y = 5;
static_assert(PICTURE_Y + PICTURE + Ui::Type::height(Ui::Type::Display) < CARD_H,
              "the word under the picture does not fit on its card");
static_assert(CARD_W * CARD_H < GAME_CANVAS_WIDTH * GAME_CANVAS_HEIGHT / 4,
              "the card is too big to be a stop: the selector takes it for a panel");
static_assert(CARD_H <= WordSearch::layoutForTwo(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH).area.h &&
              CARD_H <= WordSearch::layoutForTwo(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT).area.h,
              "the picture's card is taller than the grid's place");

bool meets(const Rect& a, const Rect& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}
}  // namespace

Rect WordSearchGame::cardRect() const {
    const Rect a = layout().area;
    return Rect{static_cast<int16_t>(a.x + (a.w - CARD_W) / 2),
                static_cast<int16_t>(a.y + (a.h - CARD_H) / 2), CARD_W, CARD_H};
}

/* A word has just been found. The red line and anything held go: the card is
 * all there is to look at. */
void WordSearchGame::openCard(uint16_t word) {
    const uint8_t* picture = WP::pictureOf(WordSearch::WORDS[word]);
    if (picture == nullptr) return;
    cardWord_ = word;
    cardPicture_ = picture;
    cardStart_ = millis();
    cardParts_ = 1;
    cardBlink_ = false;
    drawnParts_ = 0;
    drawnBlink_ = false;
    wrongFrom_ = wrongTo_ = NONE;
    anchor_ = dragTo_ = NONE;
    dragging_ = false;
    markDirty();
}

/* False once the card is gone. A press finishes the picture; a press on the
 * finished picture closes it, and so does time. */
bool WordSearchGame::tickCard(const TouchPoint& touch, uint32_t now) {
    const uint8_t parts = WP::partsIn(cardPicture_);
    const uint32_t built = (parts - 1u) * PART_MS;
    uint32_t ran = now - cardStart_;
    if (touch.justPressed) {
        if (cardParts_ >= parts) {
            closeCard(now);
            return false;
        }
        cardStart_ = now - built;
        ran = built;
    }
    if (ran >= built + ENJOY_MS) {
        closeCard(now);
        return false;
    }
    const uint8_t due = ran >= built ? parts : static_cast<uint8_t>(1 + ran / PART_MS);
    const bool blink = ran >= built + BLINK_AT_MS && ran < built + BLINK_AT_MS + BLINK_FOR_MS &&
                       WP::blinks(cardPicture_);
    if (due != cardParts_ || blink != cardBlink_) {
        cardParts_ = due;
        cardBlink_ = blink;
        markDirty();
    }
    return true;
}

/* A hint lit when the word was found has the time the card took added, so it
 * is not spent behind it. */
void WordSearchGame::closeCard(uint32_t now) {
    if (hintCell_ != NONE) hintUntil_ += now - cardStart_;
    cardPicture_ = nullptr;
    markDirty();
}

bool WordSearchGame::underCard(uint8_t row, uint8_t col) const {
    return meets(cellRect(row, col), cardRect());
}

/* The card, then whichever parts it does not have yet. A fill and an outline
 * of one box: the card is the one control while it is up, so the d-pad's
 * selector goes to it and OK finishes or closes the picture. */
void WordSearchGame::drawCard(Ui::Renderer& tft) {
    const Rect r = cardRect();
    WP::Painter<Ui::Renderer> painter(
        tft, WP::Place{static_cast<float>(r.x + (r.w - PICTURE) / 2), static_cast<float>(r.y + PICTURE_Y),
                       static_cast<float>(PICTURE), Ui::text(), Ui::surface()});
    if (drawnParts_ == 0) {
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, Ui::surface());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::text());
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(WordSearch::WORDS[cardWord_], r.x + r.w / 2,
                       r.y + PICTURE_Y + PICTURE + Ui::Type::height(Ui::Type::Display) / 2 + 1,
                       Ui::Type::Display);
        tft.setTextDatum(TL_DATUM);
    }
    while (drawnParts_ < cardParts_) painter.part(cardPicture_, drawnParts_++);
    if (drawnBlink_ != cardBlink_) {
        const uint8_t parts = WP::partsIn(cardPicture_);
        painter.part(cardPicture_, cardBlink_ ? parts : static_cast<uint8_t>(parts - 1));
        drawnBlink_ = cardBlink_;
    }
}
