// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WordSearchGame.h"
#include "WordSearchLayout.h"
#include "ui/Lang.h"

using Lang::tr;

#include <stdio.h>
#include <string.h>

namespace {
namespace WS = WordSearch;
}

WS::Layout WordSearchGame::layout() const {
    return two_ ? WS::layoutForTwo(canvasW_, canvasH_) : WS::layoutFor(canvasW_, canvasH_);
}

int16_t WordSearchGame::cellSize() const {
    const Rect a = layout().area;
    int16_t s = WS::MAX_CELL;
    if (puzzle_.rows > 0 && a.h / puzzle_.rows < s) s = static_cast<int16_t>(a.h / puzzle_.rows);
    if (puzzle_.cols > 0 && a.w / puzzle_.cols < s) s = static_cast<int16_t>(a.w / puzzle_.cols);
    return s;
}

/* The cells, centred in the grid's area both ways, so a small early grid
 * does not leave a gap between itself and the word list. */
Rect WordSearchGame::gridRect() const {
    const Rect a = layout().area;
    const int16_t s = cellSize();
    const int16_t w = static_cast<int16_t>(s * puzzle_.cols);
    const int16_t h = static_cast<int16_t>(s * puzzle_.rows);
    return Rect{static_cast<int16_t>(a.x + (a.w - w) / 2),
                static_cast<int16_t>(a.y + (a.h - h) / 2), w, h};
}

/* One cell's box, a pixel in from its neighbours on every side. */
Rect WordSearchGame::cellRect(uint8_t row, uint8_t col) const {
    const Rect g = gridRect();
    const int16_t s = cellSize();
    return Rect{static_cast<int16_t>(g.x + col * s + 1), static_cast<int16_t>(g.y + row * s + 1),
                static_cast<int16_t>(s - 2), static_cast<int16_t>(s - 2)};
}

uint8_t WordSearchGame::cellAt(int16_t x, int16_t y) const {
    const Rect g = gridRect();
    if (!g.contains(x, y, 0)) return NONE;
    const int16_t s = cellSize();
    const uint8_t r = static_cast<uint8_t>((y - g.y) / s);
    const uint8_t c = static_cast<uint8_t>((x - g.x) / s);
    if (r >= puzzle_.rows || c >= puzzle_.cols) return NONE;
    return static_cast<uint8_t>(r * WS::MAX_COLS + c);
}

Rect WordSearchGame::wordRowRect(uint8_t index) const {
    const WS::Layout l = layout();
    const uint8_t col = static_cast<uint8_t>(index / l.perColumn);
    const uint8_t row = static_cast<uint8_t>(index % l.perColumn);
    return Rect{static_cast<int16_t>(l.wordsX + col * l.wordW),
                static_cast<int16_t>(l.wordsY + (hasGoal() && canvasW_ > canvasH_ ? WS::GOAL_H : 0) +
                                     row * WS::WORD_STEP),
                l.wordW, WS::WORD_STEP};
}

Rect WordSearchGame::hintRect() const {
    return layout().hint;
}

/* Is (row, col) on the straight line from one cell to another? */
bool WordSearchGame::onLine(uint8_t from, uint8_t to, uint8_t row, uint8_t col) const {
    if (from == NONE) return false;
    const int r1 = from / WS::MAX_COLS, c1 = from % WS::MAX_COLS;
    if (to == NONE) return r1 == row && c1 == col;
    const int r2 = to / WS::MAX_COLS, c2 = to % WS::MAX_COLS;
    if (!WS::inLine(static_cast<uint8_t>(r1), static_cast<uint8_t>(c1),
                    static_cast<uint8_t>(r2), static_cast<uint8_t>(c2))) {
        return r1 == row && c1 == col;        // not a line yet: only the end held
    }
    const int dr = (r2 > r1) - (r2 < r1), dc = (c2 > c1) - (c2 < c1);
    int r = r1, c = c1;
    while (true) {
        if (r == row && c == col) return true;
        if (r == r2 && c == c2) return false;
        r += dr;
        c += dc;
    }
}

WordSearchGame::Look WordSearchGame::lookOf(uint8_t row, uint8_t col) const {
    if (two_) return lookOfTwo(row, col);
    if (wrongFrom_ != NONE && onLine(wrongFrom_, wrongTo_, row, col)) return Wrong;
    if (onLine(anchor_, dragTo_, row, col)) return Picked;
    if (hintCell_ != NONE && hintCell_ == row * WS::MAX_COLS + col) return Hinted;
    if (noList_) return lookOfNoList(row, col);
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if ((found_ & (1u << i)) != 0 && WS::covers(puzzle_.words[i], row, col)) return Found;
    }
    return Plain;
}

/* A fill and an outline of the one box -- which is also what makes every
 * cell a stop for the d-pad -- then the letter. Paints the whole box. */
void WordSearchGame::drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const {
    const Rect r = cellRect(row, col);
    if (two_) {
        drawCellTwo(tft, row, col, look);
        return;
    }
    const uint16_t fill = look == Found  ? Ui::success()
                        : look == Hinted ? Ui::warning()
                        : look == Picked ? Ui::accent()
                        : look == Wrong  ? Ui::error()
                                         : Ui::surface();
    const uint16_t ink = look == Plain ? Ui::text() : Ui::onFill(fill);
    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    tft.drawRect(r.x, r.y, r.w, r.h, look == Plain ? Ui::outline() : fill);
    const char letter[2] = {puzzle_.grid[row][col], '\0'};
    tft.setTextColor(ink, fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(letter, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2 + 1), 2);
    tft.setTextDatum(TL_DATUM);
}

/* One word of the list; a found one is muted and struck through. */
void WordSearchGame::drawWordRow(Ui::Renderer& tft, uint8_t index) const {
    if (two_) {
        drawWordRowTwo(tft, index);
        return;
    }
    const Rect r = wordRowRect(index);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    if (index >= puzzle_.count) return;
    const bool found = (found_ & (1u << index)) != 0;
    const char* word = WS::WORDS[puzzle_.words[index].word];
    tft.setTextColor(found ? Ui::muted() : Ui::text(), Ui::bg());
    tft.setTextDatum(ML_DATUM);
    tft.drawString(word, static_cast<int16_t>(r.x + 2), static_cast<int16_t>(r.y + r.h / 2), 2);
    tft.setTextDatum(TL_DATUM);
    if (found) {
        const int16_t w = static_cast<int16_t>(tft.textWidth(word, 2));
        tft.fillRect(static_cast<int16_t>(r.x + 1), static_cast<int16_t>(r.y + r.h / 2),
                     static_cast<int16_t>(w + 2), 2, Ui::success());
    }
}

/* The level, its name -- or, for a finished puzzle, that it is -- and how
 * far the next level is. */
void WordSearchGame::drawLevel(Ui::Renderer& tft) const {
    char buf[48];
    const WS::Layout l = layout();
    const Rect& LEVEL_RECT = l.level;
    const Rect& NAME_RECT = l.name;
    tft.fillRect(LEVEL_RECT.x, LEVEL_RECT.y, LEVEL_RECT.w, LEVEL_RECT.h, Ui::bg());
    tft.setTextColor(Ui::text(), Ui::bg());
    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(puzzle_.level));
    tft.drawString(buf, static_cast<int16_t>(LEVEL_RECT.x + 2), LEVEL_RECT.y, 2);

    tft.fillRect(NAME_RECT.x, NAME_RECT.y, NAME_RECT.w, NAME_RECT.h, Ui::bg());
    if (phase_ == Phase::Done) {
        const bool all = found_ == (1u << puzzle_.count) - 1;
        if (announce_ || all) {
            snprintf(buf, sizeof(buf), "%s", announce_ ? tr("Level up!") : tr("All found!"));
        } else {
            snprintf(buf, sizeof(buf), tr("You found %u"), static_cast<unsigned>(finds_.count));
        }
        char fitted[48];
        Ui::fitInto(tft, buf, fitted, sizeof(fitted), static_cast<int16_t>(NAME_RECT.w - 2), Ui::Type::Caption);
        tft.setTextColor(announce_ || all ? Ui::readOn(Ui::success(), Ui::bg()) : Ui::text(), Ui::bg());
        tft.drawString(fitted, static_cast<int16_t>(NAME_RECT.x + 2),
                       static_cast<int16_t>(NAME_RECT.y + 2), Ui::Type::Caption);
    } else {
        tft.setTextColor(Ui::muted(), Ui::bg());
        /* Eleven letters in English; a translation is fitted to the room. */
        char name[48];
        Ui::fitInto(tft, tr(WS::levelOf(puzzle_.level).name), name, sizeof(name),
                    static_cast<int16_t>(NAME_RECT.w - 4), Ui::Type::Caption);
        tft.drawString(name, static_cast<int16_t>(NAME_RECT.x + 2),
                       static_cast<int16_t>(NAME_RECT.y + 2), Ui::Type::Caption);
    }
    drawGoal(tft);
}

/* How many more right puzzles to the next level: a dot for each one it takes,
 * full for each one in hand, and the number still to go. In landscape the
 * number is under the dots, upright it is beside them. A puzzle with too many
 * slips can owe more than a level takes: then every dot is empty and the
 * number says how many. */
void WordSearchGame::drawGoal(Ui::Renderer& tft) const {
    if (!hasGoal()) return;
    const Rect r = layout().goal;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    /* Just stepped up: the dots are all full, and the next puzzle starts a
     * new row of them. */
    const int8_t inHand = announce_ ? static_cast<int8_t>(WS::GOAL_DOTS) : ladder_.meter();
    const bool wide = canvasW_ > canvasH_;
    const int16_t cy = static_cast<int16_t>(wide ? r.y + 5 : r.y + 6);
    for (uint8_t i = 0; i < WS::GOAL_DOTS; ++i) {
        const int16_t cx = static_cast<int16_t>(r.x + 2 + WS::DOT_R + i * WS::DOT_STEP);
        tft.fillCircle(cx, cy, WS::DOT_R, i < inHand ? Ui::success() : Ui::muted());
        if (i >= inHand) tft.fillCircle(cx, cy, WS::DOT_R - 1, Ui::bg());
    }
    if (announce_) return;
    char text[48], fitted[48];
    snprintf(text, sizeof(text), tr("%u to go"), static_cast<unsigned>(WS::GOAL_DOTS - inHand));
    const int16_t x = static_cast<int16_t>(wide ? r.x + 2 : r.x + WS::GOAL_DOTS * WS::DOT_STEP + 4);
    Ui::fitInto(tft, text, fitted, sizeof(fitted), static_cast<int16_t>(r.x + r.w - x), Ui::Type::Caption);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(fitted, x, static_cast<int16_t>(wide ? r.y + 11 : r.y + 3), Ui::Type::Caption);
}

void WordSearchGame::drawHint(Ui::Renderer& tft) const {
    Ui::drawButton(tft, hintRect(), tr("Hint"), Ui::panel(), Ui::outline(), Ui::text());
}

void WordSearchGame::renderStatic(AppContext& host) {
    canvasW_ = static_cast<int16_t>(host.display().width());
    canvasH_ = static_cast<int16_t>(host.display().height());
    Ui::clear(host.display());
    host.drawTopBar(title());
    if (phase_ == Phase::Choose) drawChoose(host.display());
    if (phase_ == Phase::Result) drawResult(host.display());
    drawnGrid_ = false;
    drawnPanel_ = false;
}

void WordSearchGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    canvasW_ = static_cast<int16_t>(tft.width());
    canvasH_ = static_cast<int16_t>(tft.height());
    if (phase_ == Phase::Choose || phase_ == Phase::Result) return;   // drawn whole, above

    if (!drawnGrid_) {
        const Rect a = layout().area;
        tft.fillRect(a.x, a.y, a.w, a.h, Ui::bg());
        memset(drawnLook_, Stale, sizeof(drawnLook_));
        drawnGrid_ = true;
        drawnCard_ = false;
        drawnParts_ = 0;
        drawnBlink_ = false;
    } else if (drawnCard_ && !cardUp()) {
        /* The card has gone: its own box, and the cells it was over. */
        const Rect r = cardRect();
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        for (uint8_t row = 0; row < puzzle_.rows; ++row) {
            for (uint8_t col = 0; col < puzzle_.cols; ++col) {
                if (underCard(row, col)) drawnLook_[row][col] = Stale;
            }
        }
        drawnCard_ = false;
    }
    /* A cell repaints when its look changed; one under the card waits until
     * the card has gone. */
    for (uint8_t r = 0; r < puzzle_.rows; ++r) {
        for (uint8_t c = 0; c < puzzle_.cols; ++c) {
            const Look look = lookOf(r, c);
            if (look == drawnLook_[r][c] || (drawnCard_ && underCard(r, c))) continue;
            drawCell(tft, r, c, look);
            drawnLook_[r][c] = look;
        }
    }
    if (cardUp()) {
        drawCard(tft);
        drawnCard_ = true;
    }

    if (two_) {
        renderPanelTwo(tft);
        return;
    }
    if (noList_) {
        renderPanelNoList(tft);
        return;
    }
    if (!drawnPanel_) {
        for (uint8_t i = 0; i < WS::MAX_WORDS; ++i) drawWordRow(tft, i);
        drawHint(tft);
        drawLevel(tft);
        drawnFound_ = found_;
        drawnLevel_ = puzzle_.level;
        drawnPhase_ = static_cast<uint8_t>(phase_);
        drawnPanel_ = true;
        return;
    }
    if (drawnFound_ != found_) {
        for (uint8_t i = 0; i < puzzle_.count; ++i) {
            if (((drawnFound_ ^ found_) & (1u << i)) != 0) drawWordRow(tft, i);
        }
        drawnFound_ = found_;
    }
    if (drawnLevel_ != puzzle_.level || drawnPhase_ != static_cast<uint8_t>(phase_)) {
        drawLevel(tft);
        drawnLevel_ = puzzle_.level;
        drawnPhase_ = static_cast<uint8_t>(phase_);
    }
}
