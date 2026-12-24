// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SortGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t TILE = 0x24BD;
constexpr uint16_t LOCKED = 0x37F0;
constexpr uint16_t WRONG = 0xF9EA;
constexpr uint16_t YELLOW = 0xFEC0;
namespace SC = SortCourse;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the one
 * this screen always had, number for number: three tiles across, two down,
 * and the sorted panel laid over the bottom row. Portrait sets the tiles in
 * the middle of the space under the instruction, larger than in landscape:
 * three as one column of wide tiles read top to bottom, four to six two
 * across with a short last row centred -- never one tile left on its own at
 * the side -- and the sorted panel has a row of its own under them. Its header is one row
 * as landscape's is, with the best streak said as "Best" to fit. Every draw
 * and hit test asks layoutFor() with the canvas it has now, so a device
 * pivoted mid-round redraws the same tiles, locked ones green, the other
 * way up. */
struct Layout {
    int16_t tileX, tileY, tileW, tileH, colStep, rowStep;
    uint8_t cols;
    int16_t leftClearW, rightClearW;        // the header's two halves
    Rect sorted;                            // the panel once every tile is locked
    bool shortBest;                         // "Best 3" for "Best streak 3"
    bool centred;                           // portrait: see tileRect()
    int16_t singleW;                        // a tile when three stand in one column
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{12, 78, static_cast<int16_t>((w - 36) / 2), 56,
                 static_cast<int16_t>((w - 36) / 2 + 12), 64, 2,
                 140, 70,
                 {12, 270, static_cast<int16_t>(w - 24), 42}, true, true, 160}
        : Layout{24, 82, 76, 44, 92, 58, 3,
                 150, 150,
                 {58, 178, 204, 42}, false, false, 76};
}

/* Both layouts against the canvas: GAME_CANVAS_* appear here alone. */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    const uint8_t rows = static_cast<uint8_t>((SC::MAX_TILES + l.cols - 1) / l.cols);
    return l.tileY >= 55 + 18 &&                                   // under the instruction
           l.tileX + (l.cols - 1) * l.colStep + l.tileW <= w &&
           l.tileY + (rows - 1) * l.rowStep + l.tileH + Ui::BUTTON_SHADOW_DY <= h &&
           l.colStep >= l.tileW + 6 && l.rowStep >= l.tileH + 6 &&
           10 + l.leftClearW <= w - 8 - l.rightClearW &&           // the halves do not meet
           l.sorted.x >= 0 && l.sorted.x + l.sorted.w <= w && l.sorted.y + l.sorted.h <= h &&
           /* A tile's label is at most five characters of font 4 (the course
             * test holds it), about 70px. */
           l.tileW - 12 >= 64;
}
static_assert(fits(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), "the landscape layout does not fit");
static_assert(fits(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), "the portrait layout does not fit");
/* In portrait the sorted panel has a row of its own, below every tile, and
 * one column of three is as wide as the canvas allows. */
static_assert(PORT.sorted.y - 4 >= PORT.tileY + 2 * PORT.rowStep + PORT.tileH + Ui::BUTTON_SHADOW_DY,
              "the portrait sorted panel would cover a tile");
static_assert(PORT.singleW <= GAME_CANVAS_HEIGHT - 24 && PORT.singleW >= PORT.tileW,
              "one column of portrait tiles");

}

const char* SortGame::title() const {
    return sortAppMetadata().screenTitle != nullptr
        ? sortAppMetadata().screenTitle
        : sortAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * the level does not. It used to be the rounds finished this visit. */
void SortGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(sortAppMetadata().score->bestKey, 0));
    ladder_.start(SC::LEVEL_COUNT, host.courseLevel());
    recent_.reset();
    directions_ = 0;
    climbed_ = false;
    newRound();
    markDirty();
}

Rect SortGame::tileRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    if (!l.centred) {
        const uint8_t col = index % l.cols;
        const uint8_t row = index / l.cols;
        return Rect{static_cast<int16_t>(l.tileX + col * l.colStep),
                    static_cast<int16_t>(l.tileY + row * l.rowStep), l.tileW, l.tileH};
    }
    /* Portrait: the round's tiles as one block in the middle of the space
     * between the instruction and the sorted panel. The count is the round's,
     * so a pivot mid-round puts every tile back where this says. */
    const uint8_t count = round_.count;
    const uint8_t cols = count <= 3 ? 1 : l.cols;
    const int16_t tw = cols == 1 ? l.singleW : l.tileW;
    const uint8_t rows = static_cast<uint8_t>((count + cols - 1) / cols);
    const int16_t blockH = static_cast<int16_t>((rows - 1) * l.rowStep + l.tileH);
    const int16_t room = static_cast<int16_t>(l.sorted.y - 4 - l.tileY);
    const int16_t top = static_cast<int16_t>(l.tileY + (room - blockH) / 2);
    const uint8_t row = index / cols;
    const uint8_t col = index % cols;
    const uint8_t inRow = row == rows - 1 ? static_cast<uint8_t>(count - row * cols) : cols;
    const int16_t rowW = static_cast<int16_t>((inRow - 1) * l.colStep + tw);
    return Rect{static_cast<int16_t>((w - rowW) / 2 + col * l.colStep),
                static_cast<int16_t>(top + row * l.rowStep), tw, l.tileH};
}

void SortGame::newRound() {
    /* New numbers, every tile unlocked, the direction possibly reversed and the
     * sorted panel off. A layout change, and it lives here so no caller can
     * deal a round and forget. */
    markFullDirty();
    for (uint8_t tries = 0; tries < 20; ++tries) {
        SC::deal(ladder_.level(), esp_random(), directions_, round_);
        if (!recent_.recentlyUsed(SC::token(round_))) break;
    }
    recent_.remember(SC::token(round_));
    directions_ = SC::remember(directions_, round_.ascending);
    for (uint8_t i = 0; i < SC::MAX_TILES; ++i) locked_[i] = false;
    next_ = 0;
    slipped_ = false;
    flashTile_ = -1;
    flashUntil_ = 0;
}

bool SortGame::allLocked() const {
    return next_ >= round_.count;
}

int8_t SortGame::touchedTile(int16_t x, int16_t y, int16_t w, int16_t h) const {
    for (uint8_t i = 0; i < round_.count; ++i) {
        if (!locked_[i] && tileRect(i, w, h).contains(x, y, TOUCH_HIT_SLOP)) {
            return i;
        }
    }
    return -1;
}

/* Rounds sorted, or tiles already locked in this one -- including a board
 * sorted and waiting for the tap that counts it -- are worth coming back to. */
Game::Keep SortGame::keepsGame() const {
    return (score_ > 0 || next_ > 0) ? Keep::Ask : Keep::No;
}

/* A tile's flash finishes its moment rather than being cut short. */
void SortGame::resume(AppContext&, uint32_t awayMs) {
    movedOn(flashUntil_, awayMs);
}

void SortGame::update(AppContext& host, const TouchPoint& touch) {
    if (flashUntil_ > 0 && millis() > flashUntil_) {
        flashUntil_ = 0;
        flashTile_ = -1;
        markDirty();
    }

    if (!touch.justPressed) {
        return;
    }

    if (allLocked()) {
        newRound();
        climbed_ = false;
        markDirty();
        return;
    }

    const int8_t tile = touchedTile(touch.x, touch.y, host.display().width(),
                                    host.display().height());
    if (tile < 0) {
        return;
    }

    if (tile == round_.order[next_]) {
        locked_[tile] = true;
        flashTile_ = tile;
        flashError_ = false;
        flashUntil_ = millis() + 350UL;
        ++next_;
        if (!allLocked()) {
            host.beepOk();
        } else {
            /* The round is the answer: right with no slip in it. */
            ++score_;
            if (!slipped_) {
                ++streak_;
                if (host.saveBestScore(sortAppMetadata().score->bestKey, streak_, false)) {
                    bestStreak_ = streak_;
                }
            }
            const Course::Ladder::Step step = ladder_.answer(!slipped_);
            if (step != Course::Ladder::Step::Stay) {
                host.setCourseLevel(ladder_.level());
                recent_.reset();
            }
            if (step == Course::Ladder::Step::Up) {
                climbed_ = true;
                host.pulseRgb(0, 255, 40, 450);
                host.playSound(Sound::LevelUp);
            } else {
                host.beepOk();
            }
        }
    } else {
        /* Wrong: the streak goes, and the round now counts as a miss, but the
         * board stays to be finished. */
        streak_ = 0;
        slipped_ = true;
        flashTile_ = tile;
        flashError_ = true;
        flashUntil_ = millis() + 500UL;
        host.beepError();
    }
    markDirty();
}

void SortGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    /* The direction is fixed for the round, and a new round is a full repaint,
     * so this is static even though it is not constant. */
    Ui::drawLabel(tft, Rect{10, 55, static_cast<int16_t>(tft.width() - 20), 18},
                  round_.ascending ? tr("Tap smallest to largest") : tr("Tap largest to smallest"),
                  Ui::text(), 2, Align::Center);

    for (uint8_t i = 0; i < 6; ++i) {
        drawnTile_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnBest_ = 0xFFFF;
    drawnSorted_ = false;
}

void SortGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    for (uint8_t i = 0; i < round_.count; ++i) {
        const uint8_t state = static_cast<uint8_t>((locked_[i] ? 1 : 0) |
                              (flashTile_ == static_cast<int8_t>(i)
                                   ? (flashError_ ? 2 : 4) : 0));
        if (state == drawnTile_[i]) {
            continue;
        }
        uint16_t fill = locked_[i] ? LOCKED : TILE;
        uint16_t text = locked_[i] ? TFT_BLACK : TFT_WHITE;
        if (flashTile_ == static_cast<int8_t>(i)) {
            fill = flashError_ ? WRONG : LOCKED;
            text = TFT_BLACK;
        }
        char label[8];
        SC::text(round_.tiles[i], label, sizeof(label));
        /* drawButton fills its rect opaquely, so a tile erases the tile that
         * was there and the flash needs no clearing of its own. */
        Ui::drawButton(tft, tileRect(i, w, h), label, fill, Ui::outline(), text, false, 4);
        drawnTile_[i] = state;
    }

    if (score_ != drawnScore_ || bestStreak_ != drawnBest_) {
        tft.fillRect(10, 33, l.leftClearW, 20, Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - 8 - l.rightClearW), 33, l.rightClearW, 20, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        char buf[96];
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u  Rounds %u"), static_cast<unsigned>(round_.level),
                 static_cast<unsigned>(score_));
        tft.drawString(buf, 10, 35, 2);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), l.shortBest ? tr("Best %u") : tr("Best streak %u"),
                 static_cast<unsigned>(bestStreak_));
        /* The narrow canvas has room for this or for the dots. */
        if (!l.shortBest) tft.drawString(buf, static_cast<int16_t>(w - 8), 35, 2);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnBest_ = bestStreak_;
        goal_.forget();
    }

    /* A step is a round sorted without a slip, so the dots move at its end. */
    {
        char buf[96];
        snprintf(buf, sizeof(buf), tr("Level %u  Rounds %u"), static_cast<unsigned>(round_.level),
                 static_cast<unsigned>(score_));
        const int16_t from = static_cast<int16_t>(10 + tft.textWidth(buf, Ui::Type::Text) + 7);
        int16_t to = static_cast<int16_t>(w - 6);
        if (!l.shortBest) {
            snprintf(buf, sizeof(buf), tr("Best streak %u"), static_cast<unsigned>(bestStreak_));
            to = static_cast<int16_t>(w - 8 - tft.textWidth(buf, Ui::Type::Text) - 4);
        }
        goal_.between(tft, ladder_, climbed_ && allLocked(), from, to, 35);
    }

    /* Painted once. It overlaps the bottom row of tiles, but it never has to be
     * taken off: the only way past a sorted board is a tap, which deals a new
     * round and asks for a full repaint. A step up names the new level on it. */
    if (allLocked() && !drawnSorted_) {
        const Rect& p = l.sorted;
        tft.fillRoundRect(p.x, p.y, p.w, p.h, 8, Ui::panel());
        tft.drawRoundRect(p.x, p.y, p.w, p.h, 8, Ui::success());
        char line[SC::LEVEL_LINE_MAX + 1];
        uint16_t colour = Ui::success();
        if (climbed_) {
            SC::levelLine(ladder_.level(), line, sizeof(line), Lang::tr);
            colour = YELLOW;
        } else {
            snprintf(line, sizeof(line), "%s", slipped_ ? tr("Sorted - tap next") : tr("Sorted first time!"));
        }
        tft.setTextColor(Ui::readOn(colour, Ui::panel()), Ui::panel());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(line, static_cast<int16_t>(p.x + p.w / 2),
                       static_cast<int16_t>(p.y + p.h / 2), 2);
        tft.setTextDatum(TL_DATUM);
        drawnSorted_ = true;
    }
}
