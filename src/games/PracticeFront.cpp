// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See PracticeFront.h. */

#include "PracticeFront.h"

#include <stdio.h>

#include "BoardConfig.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {

constexpr int16_t MARGIN = 12;
constexpr int16_t GAP = 8;
constexpr int16_t HEAD_Y = TOP_BAR_HEIGHT + 6;   // a font 2 heading under the bar
constexpr int16_t GRID_TOP = TOP_BAR_HEIGHT + 34;
constexpr int16_t CARD_TOP = TOP_BAR_HEIGHT + 36;

bool tall(int16_t w, int16_t h) { return h > w; }

/* Text on a filled shape. Ui::drawLabel() paints the screen's background
 * behind its text, which on a button or a cell is a dark box round every
 * word; this paints the shape's own colour, and takes no String. */
void say(Ui::Renderer& tft, const char* s, int16_t x, int16_t y, uint8_t font, uint16_t fg,
         uint16_t bg, uint8_t datum = MC_DATUM) {
    tft.setTextColor(fg, bg);
    tft.setTextDatum(datum);
    tft.drawString(s, x, y, font);
    tft.setTextDatum(TL_DATUM);
}

uint8_t columnsFor(uint8_t levels, int16_t w, int16_t h) {
    if (tall(w, h)) return levels <= 4 ? 2 : 3;
    return levels <= 6 ? 3 : 4;
}

/* Both layouts hold the largest game, twelve levels, with cells a finger can
 * find and three lines of text: checked here so a change of margin cannot
 * squeeze one out unnoticed. */
constexpr int16_t cellH(int16_t h, uint8_t rows) {
    return static_cast<int16_t>((h - GRID_TOP - GAP - GAP * (rows - 1)) / rows);
}
static_assert(cellH(GAME_CANVAS_HEIGHT, 3) >= 44, "landscape level cells are too short for three lines");
static_assert(cellH(GAME_CANVAS_WIDTH, 4) >= 44, "portrait level cells are too short for three lines");

}  // namespace

void PracticeFront::open(uint8_t levelCount, NameFn name, uint8_t ladderLevel) {
    levels_ = levelCount == 0 ? 1 : (levelCount > Practice::MAX_LEVELS ? Practice::MAX_LEVELS : levelCount);
    name_ = name;
    ladder_ = ladderLevel == 0 ? 1 : ladderLevel;
    level_ = ladder_;
    practising_ = false;
    visitOpen_ = false;
    stage_ = Stage::Card;
}

Rect PracticeFront::playRect(int16_t w, int16_t h) const {
    if (tall(w, h)) {
        const int16_t bh = static_cast<int16_t>((h - CARD_TOP - MARGIN - GAP) / 2);
        return Rect{MARGIN, CARD_TOP, static_cast<int16_t>(w - 2 * MARGIN), bh};
    }
    const int16_t bw = static_cast<int16_t>((w - 2 * MARGIN - GAP) / 2);
    return Rect{MARGIN, CARD_TOP, bw, static_cast<int16_t>(h - CARD_TOP - MARGIN)};
}

Rect PracticeFront::practiceRect(int16_t w, int16_t h) const {
    const Rect p = playRect(w, h);
    if (tall(w, h)) return Rect{p.x, static_cast<int16_t>(p.y + p.h + GAP), p.w, p.h};
    return Rect{static_cast<int16_t>(p.x + p.w + GAP), p.y, p.w, p.h};
}

Rect PracticeFront::backRect(int16_t w, int16_t h) const {
    (void)h;
    return Rect{static_cast<int16_t>(w - MARGIN - 60), static_cast<int16_t>(TOP_BAR_HEIGHT + 3), 60, 24};
}

Rect PracticeFront::levelRect(uint8_t level, int16_t w, int16_t h) const {
    const uint8_t cols = columnsFor(levels_, w, h);
    const uint8_t rows = static_cast<uint8_t>((levels_ + cols - 1) / cols);
    const int16_t cw = static_cast<int16_t>((w - 2 * MARGIN - GAP * (cols - 1)) / cols);
    int16_t ch = cellH(h, rows);
    if (ch > 64) ch = 64;   // a game with few levels gets buttons, not slabs
    const uint8_t i = static_cast<uint8_t>(level - 1);
    return Rect{static_cast<int16_t>(MARGIN + (i % cols) * (cw + GAP)),
                static_cast<int16_t>(GRID_TOP + (i / cols) * (ch + GAP)), cw, ch};
}

Rect PracticeFront::levelsRect(int16_t w, int16_t h) {
    (void)h;
    return Rect{static_cast<int16_t>(w - 10 - 58), static_cast<int16_t>(TOP_BAR_HEIGHT + 4), 58, 24};
}

void PracticeFront::drawLevelsButton(Ui::Renderer& tft, int16_t w, int16_t h) {
    Ui::drawButton(tft, levelsRect(w, h), tr("Levels"), Ui::panel(), Ui::outline(), Ui::text(), false, 2);
}

bool PracticeFront::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed || stage_ == Stage::Decided) return false;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    if (stage_ == Stage::Card) {
        if (playRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            practising_ = false;
            stage_ = Stage::Decided;
            host.playSound(Sound::Select);
            return true;
        }
        if (practiceRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (!visitOpen_) {
                host.practiceBegin(levels_);
                visitOpen_ = true;
            }
            stage_ = Stage::Levels;
            host.playSound(Sound::Select);
            return true;
        }
        return false;
    }
    /* The picker. */
    if (backRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        stage_ = Stage::Card;
        return true;
    }
    for (uint8_t n = 1; n <= levels_; ++n) {
        if (levelRect(n, w, h).contains(touch.x, touch.y, GAP / 2)) {
            level_ = n;
            practising_ = true;
            stage_ = Stage::Decided;
            host.playSound(Sound::Select);
            return true;
        }
    }
    return false;
}

void PracticeFront::backToLevels() {
    if (practising_) stage_ = Stage::Levels;
}

void PracticeFront::end(AppContext& host) {
    if (visitOpen_) host.practiceEnd();
    visitOpen_ = false;
    practising_ = false;
}

void PracticeFront::render(AppContext& host, const char* title) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title);
    if (stage_ == Stage::Card) {
        /* A visit to the picker that went back to the card is still open; if
         * the player now chooses Play it stays open, harmlessly, until the
         * game is left. */
        renderCard(tft);
    } else {
        renderLevels(host, tft);
    }
}

void PracticeFront::renderCard(Ui::Renderer& tft) {
    const int16_t w = tft.width(), h = tft.height();
    say(tft, tr("How would you like to play?"), static_cast<int16_t>(w / 2),
        static_cast<int16_t>(HEAD_Y + 10), 2, Ui::text(), Ui::bg());

    char line[96];
    const Rect play = playRect(w, h);
    const uint16_t fill = Ui::accent();
    const uint16_t ink = Ui::onFill(fill);
    Ui::drawButton(tft, play, "", fill, Ui::outline(), ink, false, 2);
    const int16_t pcx = static_cast<int16_t>(play.x + play.w / 2);
    const int16_t pcy = static_cast<int16_t>(play.y + play.h / 2);
    say(tft, tr("Play"), pcx, static_cast<int16_t>(pcy - 13), 4, ink, fill);
    snprintf(line, sizeof(line), tr("Level %u"), static_cast<unsigned>(ladder_));
    say(tft, line, pcx, static_cast<int16_t>(pcy + 10), 2, ink, fill);
    say(tft, tr("up a level as you go"), pcx, static_cast<int16_t>(pcy + 27), 1, ink, fill);

    const Rect prac = practiceRect(w, h);
    Ui::drawButton(tft, prac, "", Ui::panel(), Ui::outline(), Ui::text(), false, 2);
    const int16_t qcx = static_cast<int16_t>(prac.x + prac.w / 2);
    const int16_t qcy = static_cast<int16_t>(prac.y + prac.h / 2);
    say(tft, tr("Practice"), qcx, static_cast<int16_t>(qcy - 13), 4, Ui::text(), Ui::panel());
    say(tft, tr("Pick any level"), qcx, static_cast<int16_t>(qcy + 10), 2, Ui::text(), Ui::panel());
    say(tft, tr("and do it again"), qcx, static_cast<int16_t>(qcy + 27), 1, Ui::muted(), Ui::panel());
}

void PracticeFront::renderLevels(AppContext& host, Ui::Renderer& tft) {
    const int16_t w = tft.width(), h = tft.height();
    say(tft, tr("Practise which level?"), MARGIN, static_cast<int16_t>(HEAD_Y + 10), 2, Ui::text(),
        Ui::bg(), ML_DATUM);
    Ui::drawButton(tft, backRect(w, h), tr("Back"), Ui::panel(), Ui::outline(), Ui::text(), false, 2);

    char line[64];
    for (uint8_t n = 1; n <= levels_; ++n) {
        const Rect r = levelRect(n, w, h);
        const bool here = n == ladder_;
        const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::panel());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, here ? Ui::accent() : Ui::outline());
        if (here) tft.drawRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, 5, Ui::accent());

        const int16_t top = static_cast<int16_t>(r.y + (r.h - 38) / 2);
        snprintf(line, sizeof(line), tr("Level %u"), static_cast<unsigned>(n));
        say(tft, line, cx, static_cast<int16_t>(top + 8), 2, Ui::text(), Ui::panel());
        const char* name = name_ ? name_(n) : nullptr;
        if (name != nullptr && name[0] != 0) {
            say(tft, Ui::fitted(tft, tr(name), static_cast<int16_t>(r.w - 6), 1).c_str(), cx,
                static_cast<int16_t>(top + 23), 1, Ui::muted(), Ui::panel());
        }
        const Practice::Summary s = host.practiceSummary(n);
        if (s.tried == 0) {
            snprintf(line, sizeof(line), "%s", tr("new"));
        } else {
            snprintf(line, sizeof(line), "%u%% %u.%us", static_cast<unsigned>(s.percent()),
                     static_cast<unsigned>(s.pace() / 10), static_cast<unsigned>(s.pace() % 10));
        }
        const uint16_t c = s.tried == 0 ? Ui::muted()
                                        : (s.percent() >= 80 ? Ui::success()
                                                             : (s.percent() >= 50 ? Ui::warning() : Ui::error()));
        say(tft, line, cx, static_cast<int16_t>(top + 34), 1, Ui::readOn(c, Ui::panel()), Ui::panel());
    }
}
