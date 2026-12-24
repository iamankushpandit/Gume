// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WordSearchGame.h"
#include "engine/AppRegistry.h"
#include "ui/Stops.h"

#include <esp_system.h>   // esp_random(), for dealing the puzzles

namespace {
namespace WS = WordSearch;

/* A finished puzzle stays up this long after its last picture, with its
 * words all marked. */
constexpr uint32_t DONE_MS = 1500;
/* A line that is not a word shows red this long. */
constexpr uint32_t WRONG_MS = 600;
/* A hint lights the first letter of a word this long. */
constexpr uint32_t HINT_MS = 1600;
/* Slips allowed in a puzzle that still counts as right. */
constexpr uint8_t SLIPS_ALLOWED = 1;
/* The way this player played last, marked as the game opens. */
constexpr char WAY_KEY[] = "way";

}

const char* WordSearchGame::title() const {
    return wordSearchAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the score starts over,
 * the level does not. How to play is asked every time. */
void WordSearchGame::begin(AppContext& host) {
    ladder_.start(WS::LEVEL_COUNT, host.courseLevel());
    two_ = noList_ = ruled_ = false;
    last_ = 0;
    host.loadBlob(WAY_KEY, &last_, sizeof(last_));
    phase_ = Phase::Choose;
    markFullDirty();
}

void WordSearchGame::updateChoose(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;
    for (uint8_t i = 0; i < 3; ++i) {
        if (!chooseRect(i).contains(touch.x, touch.y)) continue;
        host.playSound(Sound::Select);
        if (last_ != i + 1) {
            last_ = static_cast<uint8_t>(i + 1);
            host.saveBlob(WAY_KEY, &last_, sizeof(last_));
        }
        i == 0 ? startOne(host) : i == 1 ? startNoList(host) : startTwo(host);
        return;
    }
}

void WordSearchGame::startOne(AppContext& host) {
    two_ = noList_ = false;
    ladder_.start(WS::LEVEL_COUNT, host.courseLevel());
    score_ = 0;
    streak_ = 0;
    announce_ = false;
    newPuzzle();
    markFullDirty();
}

/* A grid with words already found is worth coming back to, one player's or
 * two's. The choice, a result two players have seen and a puzzle whose
 * missed words are lit are not. */
Game::Keep WordSearchGame::keepsGame() const {
    const bool over = phase_ == Phase::Result || (noList_ && phase_ == Phase::Done);
    return phase_ == Phase::Choose || over ? Keep::No : Keep::Ask;
}

void WordSearchGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(until_, awayMs);
    movedOn(wrongUntil_, awayMs);
    movedOn(hintUntil_, awayMs);
    movedOn(pictureStart_, awayMs);
    /* A line still under a finger when the game was left is let go, not
     * judged -- a turn is not lost to the screen going dark. */
    if ((two_ || noList_) && phase_ == Phase::Play && dragging_) letGo(Say::Turn);
}

void WordSearchGame::newPuzzle() {
    /* make() has never failed in the host test's 24,000 puzzles; another
     * seed is the answer if it ever does. */
    while (!WS::make(ladder_.level(), esp_random(), puzzle_, two_ ? WS::WORDS_FOR_TWO : 0)) {
    }
    phase_ = Phase::Play;
    found_ = 0;
    finds_.count = 0;
    misses_ = 0;
    anchor_ = NONE;
    dragTo_ = NONE;
    dragging_ = false;
    liftedAt_ = 0;
    given_ = 0;
    say_ = Say::Turn;
    wrongFrom_ = wrongTo_ = NONE;
    hintCell_ = NONE;
    picture_ = nullptr;
    drawnGrid_ = false;
    drawnPanel_ = false;
}

/* The player has marked a line from one cell to another. */
void WordSearchGame::pick(AppContext& host, uint8_t from, uint8_t to) {
    anchor_ = NONE;
    dragTo_ = NONE;
    const uint8_t r1 = from / WS::MAX_COLS, c1 = from % WS::MAX_COLS;
    const uint8_t r2 = to / WS::MAX_COLS, c2 = to % WS::MAX_COLS;
    if (!WS::inLine(r1, c1, r2, c2)) {
        markDirty();
        return;
    }
    const int8_t word = WS::wordAt(puzzle_, r1, c1, r2, c2);
    if (word >= 0 && (found_ & (1u << word)) != 0) {
        host.playSound(Sound::Tap);           // found already: no harm done
        markDirty();
        return;
    }
    if (word < 0) {
        ++misses_;
        wrongFrom_ = from;
        wrongTo_ = to;
        wrongUntil_ = millis() + WRONG_MS;
        host.beepError();
        markDirty();
        return;
    }
    found_ = static_cast<uint8_t>(found_ | (1u << word));
    const WS::Placed& w = puzzle_.words[word];
    openPictures(w);
    if (hintCell_ != NONE) {
        if (hintCell_ == w.row * WS::MAX_COLS + w.col) hintCell_ = NONE;
    }
    if (found_ == (1u << puzzle_.count) - 1) {
        puzzleDone(host);
    } else {
        host.playSound(Sound::Coin);
    }
    markDirty();
}

/* Every word found: the one answer this puzzle gives the course. */
void WordSearchGame::puzzleDone(AppContext& host) {
    const bool right = misses_ <= SLIPS_ALLOWED;
    if (right) {
        ++score_;
        ++streak_;
        host.saveBestScore(wordSearchAppMetadata().score->bestKey, streak_, false);
    } else {
        streak_ = 0;
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
    }
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else {
        host.beepOk();
    }
    phase_ = Phase::Done;
    hintCell_ = NONE;
    until_ = millis() + DONE_MS;
}

/* Light the first letter of the first word not yet found. It costs a slip:
 * a puzzle solved by hints is not a puzzle solved. */
void WordSearchGame::hint(AppContext& host) {
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if ((found_ & (1u << i)) != 0) continue;
        hintCell_ = static_cast<uint8_t>(puzzle_.words[i].row * WS::MAX_COLS + puzzle_.words[i].col);
        hintUntil_ = millis() + HINT_MS;
        ++misses_;
        host.playSound(Sound::Reveal);
        markDirty();
        return;
    }
}

void WordSearchGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();
    canvasW_ = static_cast<int16_t>(host.display().width());
    canvasH_ = static_cast<int16_t>(host.display().height());
    if (phase_ == Phase::Choose || phase_ == Phase::Result) {
        Ui::clearBoardStops();
        phase_ == Phase::Choose ? updateChoose(host, touch) : updateResult(host, touch);
        return;
    }
    /* The selector stays where it marked the word while its pictures are up:
     * moved to the next control, it would leave an OK too many on Hint. */
    Ui::setBoardStops(gridRect(), phase_ == Phase::Play || picturesUp());
    if (picturesUp()) {
        /* Any press brings the letters back. On one of the word's own boxes
         * that is all it does; anywhere else it is also the press it is, for
         * whoever's turn it is now. */
        const bool own = touch.justPressed && pictureBox(cellAt(touch.x, touch.y)) != NONE;
        if (tickPictures(touch, now)) return;
        if (phase_ == Phase::Beat) endBeat(host);
        if (phase_ == Phase::Done) until_ = now + DONE_MS;
        if (own || !touch.justPressed || phase_ == Phase::Result) return;
    }
    if (noList_ && phase_ == Phase::Done) {
        updateNoListDone(host, touch);
        return;
    }
    if (two_) {
        updateLine(host, touch, now);
        return;
    }

    if (phase_ == Phase::Done) {
        if (now >= until_) {
            announce_ = false;
            newPuzzle();
            markFullDirty();                  // a new grid, often a new size
        }
        return;
    }
    if (wrongFrom_ != NONE && now >= wrongUntil_) {
        wrongFrom_ = wrongTo_ = NONE;
        markDirty();
    }
    if (noList_) {
        updateLine(host, touch, now);
        return;
    }
    if (hintCell_ != NONE && now >= hintUntil_) {
        hintCell_ = NONE;
        markDirty();
    }

    if (touch.justPressed) {
        if (hintRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP / 2)) {
            anchor_ = NONE;
            dragTo_ = NONE;
            dragging_ = false;
            hint(host);
            return;
        }
        const uint8_t cell = cellAt(touch.x, touch.y);
        if (cell == NONE) return;
        if (anchor_ != NONE && !dragging_) {
            /* A later tap of a line made by taps (WS::tapStep()). A tap off
             * the line falls through and starts a new one here. */
            switch (WS::tapStep(puzzle_, WS::MAX_COLS, NONE, anchor_, dragTo_, cell)) {
            case WS::Tap::LetGo:
                anchor_ = NONE;
                dragTo_ = NONE;
                markDirty();
                return;
            case WS::Tap::Word:
                pick(host, anchor_, cell);
                return;
            case WS::Tap::Extend:
                dragTo_ = cell;
                host.playSound(Sound::Tap);
                markDirty();
                return;
            case WS::Tap::Start:
                break;
            }
        }
        anchor_ = cell;
        dragTo_ = NONE;
        dragging_ = true;
        host.playSound(Sound::Tap);
        markDirty();
        return;
    }

    if (dragging_ && touch.down) {
        const uint8_t cell = cellAt(touch.x, touch.y);
        if (cell != NONE && cell != dragTo_) {
            dragTo_ = cell == anchor_ ? NONE : cell;
            markDirty();
        }
        return;
    }

    if (dragging_ && (touch.justReleased || !touch.down)) {
        dragging_ = false;
        /* Let go on another cell: that is the line. Let go where it started:
         * that was a tap, and the end stays held for the second one. */
        if (dragTo_ != NONE && anchor_ != NONE) {
            pick(host, anchor_, dragTo_);
        }
        dragTo_ = NONE;
    }
}

#if GUME_HAS_NAV_KEYS
/* The ring is drawn inside a cell, across its letter; painting the cell
 * again puts the letter back. */
bool WordSearchGame::repaintUnderRing(AppContext& host, const Rect& box) {
    canvasW_ = static_cast<int16_t>(host.display().width());
    canvasH_ = static_cast<int16_t>(host.display().height());
    const uint8_t cell = cellAt(static_cast<int16_t>(box.x + box.w / 2),
                                static_cast<int16_t>(box.y + box.h / 2));
    if (cell == NONE) return false;
    const uint8_t r = cell / WS::MAX_COLS, c = cell % WS::MAX_COLS;
    drawCell(host.display(), r, c, lookOf(r, c));
    if (pictureBox(cell) != NONE) scratched_.again(pictureBox(cell));   // its picture comes out again
    return true;
}
#endif
