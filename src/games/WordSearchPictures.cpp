// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Word Search: a found word's picture, once in each of its own boxes, rubbed
 * free a stroke at a time (WordSearchScratch.h) and worked out as it is drawn
 * (WordPictures.h). Only the word's boxes are ever painted, and the letters
 * come back as any cell does, in whatever colour they have by then. */

#include "WordSearchGame.h"
#include "WordPictureTable.h"
#include "WordSearchLayout.h"
#include "WordSearchScratch.h"

namespace {
namespace WS = WordSearch;
namespace WP = WordPictures;
}  // namespace

/* A word has just been found, read from one cell to another. The red line and
 * anything held go. */
void WordSearchGame::openPictures(uint16_t word, uint8_t from, uint8_t to) {
    picture_ = WP::pictureOf(WS::WORDS[word]);
    if (picture_ == nullptr) return;
    pictureRun_ = WS::runOf(from, to, WS::MAX_COLS);
    pictureStart_ = millis();
    strokesDue_ = 0;
    drawnStrokes_ = 0;
    wrongFrom_ = wrongTo_ = NONE;
    anchor_ = dragTo_ = NONE;
    dragging_ = false;
    markDirty();
}

/* False once the letters are due back. A press brings every picture out at
 * once; a press with all of them out ends it, and so does time. */
bool WordSearchGame::tickPictures(const TouchPoint& touch, uint32_t now) {
    const uint32_t out = WS::scratchedAt(pictureRun_.boxes);
    uint32_t ran = now - pictureStart_;
    if (touch.justPressed) {
        if (ran >= out) ran = out + WS::ENJOY_MS;
        else pictureStart_ = now - (ran = out);
    }
    if (ran >= out + WS::ENJOY_MS) {
        closePictures(now);
        return false;
    }
    strokesDue_ = WS::strokesDue(ran, pictureRun_.boxes);
    if (drawnStrokes_ < strokesDue_) markDirty();
    return true;
}

/* The letters come back: each box is painted again as the cell it is. A hint
 * lit when the word was found has this time added, so it is not spent. */
void WordSearchGame::closePictures(uint32_t now) {
    if (hintCell_ != NONE) hintUntil_ += now - pictureStart_;
    for (uint8_t i = 0; i < pictureRun_.boxes && drawnStrokes_ > i * WS::STROKES; ++i) {
        const uint8_t cell = pictureRun_.cell(i);
        drawnLook_[cell / WS::MAX_COLS][cell % WS::MAX_COLS] = Stale;
    }
    picture_ = nullptr;
    markDirty();
}

/* The strokes that are due and not yet on the panel, a box's worth in one
 * frame at the most -- or `all` of them, when the grid under them has just
 * been painted afresh, or the pictures would be seen to come out again. */
void WordSearchGame::drawPictures(Ui::Renderer& tft, bool all) {
    while (drawnStrokes_ < strokesDue_) {
        const uint8_t box = drawnStrokes_ / WS::STROKES, first = drawnStrokes_ % WS::STROKES;
        const uint8_t left = static_cast<uint8_t>(strokesDue_ - box * WS::STROKES);
        const uint8_t last = left < WS::STROKES ? left : WS::STROKES;
        scratch(tft, pictureRun_.cell(box), first, last);
        drawnStrokes_ = static_cast<uint8_t>(box * WS::STROKES + last);
        if (!all) return;
    }
}

/* One cell's strokes, from `first` up to `last`, in the panel's own pixels:
 * a row of each at a time, so nothing has to be kept. */
void WordSearchGame::scratch(Ui::Renderer& tft, uint8_t cell, uint8_t first, uint8_t last) const {
    const Rect r = cellRect(cell / WS::MAX_COLS, cell % WS::MAX_COLS);
    int16_t x = r.x, y = r.y, w = r.w, h = r.h;
    tft.toPanel(x, y, w, h);
    Ui::Renderer& panel = *tft.physicalRenderer();
    const int16_t fine = panel.finePixels();
    w = static_cast<int16_t>(w * fine);
    h = static_cast<int16_t>(h * fine);
    const WP::Place at = WP::placeIn(picture_, w, h, Ui::text(), Ui::surface());
    uint16_t dots[WP::ROW_MAX];
    for (int16_t row = 0; row < h; ++row) {
        const int16_t to = WS::scratchedTo(last, row, w, h);
        for (int16_t from = WS::scratchedTo(first, row, w, h); from < to;) {
            const int16_t end = to - from > WP::ROW_MAX ? static_cast<int16_t>(from + WP::ROW_MAX) : to;
            WP::row(picture_, at, row, from, end, dots);
            panel.drawFineRow(x * fine + from, y * fine + row, dots, static_cast<uint16_t>(end - from));
            from = end;
        }
    }
}
