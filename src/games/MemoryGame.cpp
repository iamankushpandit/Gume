// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MemoryGame.h"
#include "engine/AppRegistry.h"
#include "engine/ContentLoader.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t CARD_BACK = 0x24BD;
constexpr uint16_t CARD_FRONT = 0x39EF;
constexpr uint16_t MATCHED = 0x07F3;
constexpr uint16_t ACCENT = 0xE8E4;
constexpr uint16_t YELLOW = 0xFEC0;
constexpr int16_t GRID_TOP = TOP_BAR_HEIGHT + 30;
constexpr int16_t GRID_GAP = 4;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number. Portrait lays the same board out
 * TURNED -- a board wider than tall is shown with its rows as columns, so the
 * full board's six across become six down and its cards grow rather than
 * shrink. A card keeps its index and its face; only where it is drawn moves,
 * and a card's neighbours stay its neighbours. Every draw and every hit test
 * asks layoutFor() with the canvas it has now, so a device pivoted mid-round
 * redraws the same cards, turned or not, with the same ones face up. */
struct Layout {
    int16_t gridTop, sideMargin, bottomMargin;   // the box the grid is centred in
    bool turnsWideBoards;                        // show a board with more columns than rows turned
    int16_t panelX, panelY, panelW, panelH;      // the "You matched all!" panel
    int16_t titleY, lineY;                       // its two lines' centres
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{GRID_TOP, 10, 10, true,
                 10, static_cast<int16_t>(h / 2 - 32), static_cast<int16_t>(w - 20), 64,
                 static_cast<int16_t>(h / 2 - 12), static_cast<int16_t>(h / 2 + 16)}
        : Layout{GRID_TOP, 10, 4, false,
                 50, 92, 220, 56,
                 112, 136};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.panelX >= 0 && LAND.panelX + LAND.panelW <= GAME_CANVAS_WIDTH &&
                  PORT.panelX >= 0 && PORT.panelX + PORT.panelW <= GAME_CANVAS_HEIGHT,
              "the win panel would leave the canvas");
static_assert(LAND.panelY + LAND.panelH <= GAME_CANVAS_HEIGHT &&
                  PORT.panelY + PORT.panelH <= GAME_CANVAS_WIDTH,
              "the win panel would leave the canvas");
/* "You matched all!" is 189px at font 4, the widest line the panel draws
 * ("Level 8: Belong together" is 155px at font 2). */
static_assert(LAND.panelW - 12 >= 189 && PORT.panelW - 12 >= 189,
              "the win panel is narrower than its title");
/* The counters' strip, 8..168 under the bar, must stay above the grid. */
static_assert(LAND.gridTop >= TOP_BAR_HEIGHT + 28 && PORT.gridTop >= TOP_BAR_HEIGHT + 28,
              "the grid would reach the counters");
static_assert(8 + 160 <= GAME_CANVAS_HEIGHT, "the counters' strip is wider than the portrait canvas");

}

const char* MemoryGame::title() const {
    return memoryAppMetadata().screenTitle != nullptr
        ? memoryAppMetadata().screenTitle
        : memoryAppMetadata().title;
}

void MemoryGame::begin(AppContext& host) {
    /* Read once a visit, not on the tap that deals the next board. */
    fromCard_ = host.content().loadMemoryConfig(config_);
    bestMoves_ = static_cast<uint16_t>(host.getScore(memoryAppMetadata().score->bestKey, 0));
    ladder_.start(MemoryCourse::LEVEL_COUNT, host.courseLevel());    deck_.reset(MemoryCourse::poolSize(ladder_.level()));
    climbed_ = false;
    newRound(host);
    markDirty();
}

/* A board with a card turned is a board of remembered places. A finished one
 * is not: its best is saved, and the next tap only deals again. */
Game::Keep MemoryGame::keepsGame() const {
    return (!allMatched() && (moves_ > 0 || first_ >= 0)) ? Keep::Ask : Keep::No;
}

/* A mismatched pair was face up when the player left. It stays up for the
 * rest of its look rather than turning over before they have seen it again.
 * begin() is not run, which is the point: it reshuffles the board. */
void MemoryGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (resolving_) {
        movedOn(resolveAt_, awayMs);
    }
}

void MemoryGame::newRound(AppContext& host) {
    (void)host;
    if (fromCard_) {
        board_.level = 0;
        board_.rows = config_.rows;
        board_.cols = config_.cols;
        board_.pairs = min<uint8_t>(MAX_MEMORY_PAIRS, board_.total() / 2);
        const uint8_t n = board_.total();
        for (uint8_t i = 0; i < n; ++i) board_.cards[i] = i;   // pair i/2, either half
        for (int i = n - 1; i > 0; --i) {
            const uint8_t j = random(i + 1);
            const uint8_t tmp = board_.cards[i];
            board_.cards[i] = board_.cards[j];
            board_.cards[j] = tmp;
        }
    } else {
        MemoryCourse::deal(ladder_.level(), deck_, esp_random(), board_);
    }
    for (uint8_t i = 0; i < MAX_MEMORY_CARDS; ++i) {
        visible_[i] = false;
        matched_[i] = false;
    }
    first_ = -1;
    second_ = -1;
    moves_ = 0;
    resolveAt_ = 0;
    resolving_ = false;
}

/* Card `index` is row index / cols, column index % cols of the board as
 * dealt. Turned, that card is drawn at row `col`, column `row`: the board's
 * first row becomes its first column, and every card keeps its neighbours. */
Rect MemoryGame::cardRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const bool turned = l.turnsWideBoards && board_.cols > board_.rows;
    const uint8_t totalCols = turned ? board_.rows : board_.cols;
    const uint8_t totalRows = turned ? board_.cols : board_.rows;
    const int16_t maxCellW = (w - 2 * l.sideMargin - GRID_GAP * (totalCols - 1)) / totalCols;
    const int16_t maxCellH = (h - l.gridTop - l.bottomMargin - GRID_GAP * (totalRows - 1)) / totalRows;
    const int16_t cell = min<int16_t>(maxCellW, maxCellH);
    const int16_t gridW = totalCols * cell + (totalCols - 1) * GRID_GAP;
    const int16_t gridH = totalRows * cell + (totalRows - 1) * GRID_GAP;
    const int16_t startX = (w - gridW) / 2;
    const int16_t startY = l.gridTop + (h - l.gridTop - gridH) / 2;
    const uint8_t dealtRow = index / board_.cols;
    const uint8_t dealtCol = index % board_.cols;
    const uint8_t row = turned ? dealtCol : dealtRow;
    const uint8_t col = turned ? dealtRow : dealtCol;
    return Rect{static_cast<int16_t>(startX + col * (cell + GRID_GAP)), static_cast<int16_t>(startY + row * (cell + GRID_GAP)), cell, cell};
}

int8_t MemoryGame::cardAt(int16_t x, int16_t y, int16_t w, int16_t h) const {
    const uint8_t total = this->total();
    for (uint8_t i = 0; i < total; ++i) {
        if (cardRect(i, w, h).contains(x, y, TOUCH_HIT_SLOP)) {
            return i;
        }
    }
    return -1;
}

bool MemoryGame::allMatched() const {
    const uint8_t total = this->total();
    for (uint8_t i = 0; i < total; ++i) {
        if (!matched_[i]) {
            return false;
        }
    }
    return true;
}

void MemoryGame::update(AppContext& host, const TouchPoint& touch) {
    if (resolving_ && millis() >= resolveAt_) {
        visible_[first_] = false;
        visible_[second_] = false;
        first_ = -1;
        second_ = -1;
        resolving_ = false;
        markDirty();
    }

    if (!touch.justPressed || resolving_) {
        return;
    }

    if (allMatched()) {
        /* Tapping past the finished board deals the next one. That is a
         * choice being made, not an answer being marked -- Victory already
         * sounded when the last pair went down. */
        climbed_ = false;
        newRound(host);
        host.playSound(Sound::Select);
        /* A layout change, not a content one: every card is reshuffled and
         * turned back over, the counter resets, and the win panel has to go.
         * Asking for a full repaint is what makes all three correct without a
         * special case for any of them. */
        markFullDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int8_t index = cardAt(touch.x, touch.y, tft.width(), tft.height());
    if (index < 0 || matched_[index] || visible_[index]) {
        return;
    }

    visible_[index] = true;
    if (first_ < 0) {
        first_ = index;
        /* Turning the first card of a pair over. The second one is silent
         * here because it is immediately followed by the match or the
         * mismatch, and two sounds 30ms apart read as one bad one. */
        host.playSound(Sound::Reveal);
    } else {
        second_ = index;
        ++moves_;
        if (board_.pairOf(first_) == board_.pairOf(second_)) {
            matched_[first_] = true;
            matched_[second_] = true;
            first_ = -1;
            second_ = -1;
            if (allMatched()) {
                /* The board is clear. HighScore if it took fewer moves than
                 * ever before, Victory otherwise -- and neither is the Coin
                 * that an ordinary pair gets, because finishing is not just
                 * another match. */
                const bool counts = fromCard_ || MemoryCourse::keepsBest(board_.level);
                const bool best = counts &&
                    host.saveBestScore(memoryAppMetadata().score->bestKey, moves_, true);
                if (best) {
                    bestMoves_ = moves_;
                }
                /* The board is the answer: few moves for its pairs is right,
                 * many is wrong, in between says nothing. */
                Course::Ladder::Step step = Course::Ladder::Step::Stay;
                if (!fromCard_) {
                    const int8_t verdict = MemoryCourse::judge(board_.pairs, moves_);
                    if (verdict != 0) step = ladder_.answer(verdict > 0);
                    if (step != Course::Ladder::Step::Stay) {
                        host.setCourseLevel(ladder_.level());
                        deck_.reset(MemoryCourse::poolSize(ladder_.level()));
                    }
                }
                host.pulseRgb(0, 255, 40, 450);
                if (step == Course::Ladder::Step::Up) {
                    climbed_ = true;
                    host.playSound(Sound::LevelUp);
                } else {
                    host.playSound(best ? Sound::HighScore : Sound::Victory);
                }
            } else {
                host.pulseRgb(0, 255, 40, 220);
                host.playSound(Sound::Coin);
            }
        } else {
            resolving_ = true;
            resolveAt_ = millis() + 900UL;
            host.beepError();
        }
    }
    markDirty();
}

/* One card, face and all. The fill covers the whole card rect, so it erases
 * whatever face was there; the outline goes back on top because the fill would
 * otherwise paint over it. Only the shadow is left alone -- it is drawn once in
 * renderStatic() and never moves. */
void MemoryGame::drawCard(Ui::Renderer& tft, uint8_t index, uint8_t face) {
    const Rect r = cardRect(index, tft.width(), tft.height());
    const uint16_t fill = face == FACE_MATCHED ? MATCHED
                        : (face == FACE_FRONT ? CARD_FRONT : CARD_BACK);
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, TFT_DARKGREY);
    if (face == FACE_BACK) {
        tft.fillCircle(r.x + r.w / 2, r.y + r.h / 2, min(r.w, r.h) / 7, ACCENT);
        return;
    }
    char label[MemoryCourse::FACE_MAX + 12];
    if (fromCard_) {
        snprintf(label, sizeof(label), "%s", config_.symbols[board_.pairOf(index)].c_str());
    } else {
        board_.faceOf(index, label, sizeof(label));
    }
    const uint8_t font = tft.textWidth(label, 4) <= r.w - 8 ? 4 : 2;
    /* The ink is chosen against the card: black on the slate front read at
     * about 2:1. */
    tft.setTextColor(Ui::onFill(fill), fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(label, r.x + r.w / 2, r.y + r.h / 2, font);
    tft.setTextDatum(TL_DATUM);
}

void MemoryGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    /* The card shadows. Their rects come from cardRect(), which depends on the
     * board shape and not on any card's state, and their colour is a constant
     * -- so they are the same pixels for the whole round however many cards get
     * turned over. Drawing them here rather than per card halves what a card
     * costs to repaint. */
    const uint8_t total = this->total();
    for (uint8_t i = 0; i < total; ++i) {
        const Rect r = cardRect(i, tft.width(), tft.height());
        tft.fillRoundRect(r.x + 2, r.y + 3, r.w, r.h, 6, 0xBDF7);
    }

    /* The panel has just been wiped, so nothing on it is what we last drew.
     * Resetting the trackers is what makes renderDynamic() repaint everything
     * on this pass and only the differences afterwards. */
    for (uint8_t i = 0; i < MAX_MEMORY_CARDS; ++i) {
        drawnFace_[i] = FACE_NONE;
    }
    drawnMoves_ = 0xFFFF;
    drawnBest_ = 0xFFFF;
    drawnPanel_ = false;
}

void MemoryGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    const uint8_t total = this->total();
    for (uint8_t i = 0; i < total; ++i) {
        const uint8_t face = matched_[i] ? FACE_MATCHED
                           : (visible_[i] ? FACE_FRONT : FACE_BACK);
        if (face == drawnFace_[i]) {
            continue;   // already on the panel
        }
        drawCard(tft, i, face);
        drawnFace_[i] = face;
    }

    /* Both counters are cleared before they are written. "Moves" grows harmlessly
     * (9 -> 10) but newRound() resets it, and "Best" only ever falls, so both can
     * get NARROWER -- and drawString paints only behind the glyphs it draws, so
     * the tail of the old number would stay. The grid starts at GRID_TOP, which
     * is 30px below the bar, so this rect cannot reach a card. */
    if (moves_ != drawnMoves_ || bestMoves_ != drawnBest_) {
        tft.fillRect(8, TOP_BAR_HEIGHT + 2, 160, 26, Ui::bg());
        char line[72];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(line, sizeof(line), tr("Moves %u"), static_cast<unsigned>(moves_));
        tft.drawString(line, 8, TOP_BAR_HEIGHT + 2, 2);
        /* Below the full board the level is what is worth reading; the best
         * is kept for the full board only. */
        char wide[MemoryCourse::LEVEL_LINE_MAX + 1];
        if (!fromCard_ && !MemoryCourse::keepsBest(board_.level)) {
            MemoryCourse::levelLine(board_.level, wide, sizeof(wide), Lang::tr);
        } else if (bestMoves_ > 0) {
            snprintf(wide, sizeof(wide), tr("Best %u"), static_cast<unsigned>(bestMoves_));
        } else {
            snprintf(wide, sizeof(wide), "%s", tr("Best --"));
        }
        tft.drawString(wide, 8, TOP_BAR_HEIGHT + 18, 1);
        drawnMoves_ = moves_;
        drawnBest_ = bestMoves_;
        goal_.forget();
    }

    /* Beside the level's line, right of all it can clear. A step is a board
     * cleared in few moves, so the dots move with the last pair; a board
     * from the card moves no level and has none. */
    if (!fromCard_) {
        constexpr int16_t GOAL_W = 60;
        goal_.draw(tft, ladder_, climbed_ && allMatched(),
                   Rect{static_cast<int16_t>(tft.width() - 6 - GOAL_W), TOP_BAR_HEIGHT + 5, GOAL_W, 10});
    }

    /* Painted once when the board comes out. It never has to be erased here:
     * the only way off a finished board is newRound(), which is a layout change
     * and asks for a full repaint. */
    if (allMatched() && !drawnPanel_) {
        const int16_t w = tft.width();
        const Layout l = layoutFor(w, tft.height());
        tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
        tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::success());
        tft.setTextColor(Ui::readOn(Ui::success(), Ui::panel()), Ui::panel());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(tr("You matched all!"), static_cast<int16_t>(w / 2), l.titleY, 4);
        if (climbed_) {
            /* A step up names the level the next board is from. */
            char next[MemoryCourse::LEVEL_LINE_MAX + 1];
            MemoryCourse::levelLine(ladder_.level(), next, sizeof(next), Lang::tr);
            tft.setTextColor(Ui::readOn(YELLOW, Ui::panel()), Ui::panel());
            tft.drawString(next, static_cast<int16_t>(w / 2), l.lineY, 2);
        } else {
            tft.drawString(tr("Tap to play again"), static_cast<int16_t>(w / 2), l.lineY, 2);
        }
        tft.setTextDatum(TL_DATUM);
        drawnPanel_ = true;
    }
}
