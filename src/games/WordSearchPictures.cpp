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

/* A word has just been found: its first letter's cell and its last's, so that
 * it is scratched in the order it reads whichever end was marked first. The
 * red line and anything held go. */
void WordSearchGame::openPictures(uint16_t word, uint8_t from, uint8_t to) {
    picture_ = WP::pictureOf(WS::WORDS[word]);
    if (picture_ == nullptr) return;
    pictureRun_ = WS::runOf(from, to, WS::MAX_COLS);
    pictureStart_ = millis();
    strokesDue_ = 0;
    scratched_.none();
    wrongFrom_ = wrongTo_ = NONE;
    anchor_ = dragTo_ = NONE;
    dragging_ = false;
    markDirty();
}

void WordSearchGame::openPictures(const WS::Placed& w) {
    openPictures(w.word, static_cast<uint8_t>(w.row * WS::MAX_COLS + w.col),
                 static_cast<uint8_t>(w.endRow() * WS::MAX_COLS + w.endCol()));
}

/* Which of the word's boxes a cell is, or NONE. */
uint8_t WordSearchGame::pictureBox(uint8_t cell) const {
    for (uint8_t i = 0; picturesUp() && i < pictureRun_.boxes; ++i) {
        if (pictureRun_.cell(i) == cell) return i;
    }
    return NONE;
}

/* False once the letters are due back: their time is up, or anything was
 * pressed. */
bool WordSearchGame::tickPictures(const TouchPoint& touch, uint32_t now) {
    uint32_t ran = now - pictureStart_;
    const uint32_t out = WS::scratchedAt(pictureRun_.boxes);
    uint8_t box, stroke;
    /* Frames too slow for a stroke each: the time to enjoy it starts when the
     * last one is drawn, not when it was due. */
    if (ran > out && scratched_.next(static_cast<uint8_t>(pictureRun_.boxes * WS::STROKES), box, stroke)) {
        pictureStart_ += ran - out;
        if (hintCell_ != NONE) hintUntil_ += ran - out;
        ran = out;
    }
    if (touch.justPressed || ran >= out + WS::ENJOY_MS) {
        closePictures(now);
        return false;
    }
    strokesDue_ = WS::strokesDue(ran, pictureRun_.boxes);
    if (scratched_.next(strokesDue_, box, stroke)) markDirty();
    return true;
}

/* The letters come back: each box is painted again as the cell it is. A hint
 * lit when the word was found has this time added, so it is not spent. */
void WordSearchGame::closePictures(uint32_t now) {
    if (hintCell_ != NONE) hintUntil_ += now - pictureStart_;
    for (uint8_t i = 0; i < pictureRun_.boxes; ++i) {
        const uint8_t cell = pictureRun_.cell(i);
        if (scratched_.any(i)) drawnLook_[cell / WS::MAX_COLS][cell % WS::MAX_COLS] = Stale;
    }
    picture_ = nullptr;
    markDirty();
}

/* The next stroke, in the panel's own pixels, a row of it at a time. One and
 * no more, so a frame costs the same whatever it has to catch up with; the
 * host test counts it. */
void WordSearchGame::drawPictures(Ui::Renderer& tft) {
    uint8_t box, stroke;
    if (!scratched_.next(strokesDue_, box, stroke)) return;
    const uint8_t cell = pictureRun_.cell(box);
    const Rect r = cellRect(cell / WS::MAX_COLS, cell % WS::MAX_COLS);
    int16_t x = r.x, y = r.y, w = r.w, h = r.h;
    tft.toPanel(x, y, w, h);
    Ui::Renderer& panel = *tft.physicalRenderer();
    const int16_t fine = panel.finePixels();
    w = static_cast<int16_t>(w * fine);
    h = static_cast<int16_t>(h * fine);
    if (!drawing_.is(picture_, w, h, Ui::text(), Ui::surface())) {
        drawing_.make(picture_, w, h, Ui::text(), Ui::surface());
    }
    uint16_t dots[WP::ROW_MAX];
    for (int16_t row = 0; row < h; ++row) {
        const int16_t to = WS::scratchedTo(stroke + 1, row, w, h);
        for (int16_t from = WS::scratchedTo(stroke, row, w, h); from < to;) {
            const int16_t end = to - from > WP::ROW_MAX ? static_cast<int16_t>(from + WP::ROW_MAX) : to;
            drawing_.row(row, from, end, dots);
            panel.drawFineRow(x * fine + from, y * fine + row, dots, static_cast<uint16_t>(end - from));
            from = end;
        }
    }
    scratched_.drew(box);
}
