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

/* A finished puzzle stays up this long, with its words all marked. */
constexpr uint32_t DONE_MS = 1800;
/* A line that is not a word shows red this long. */
constexpr uint32_t WRONG_MS = 600;
/* A hint lights the first letter of a word this long. */
constexpr uint32_t HINT_MS = 1600;
/* Slips allowed in a puzzle that still counts as right. */
constexpr uint8_t SLIPS_ALLOWED = 1;

}

const char* WordSearchGame::title() const {
    return wordSearchAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the score starts over,
 * the level does not. */
void WordSearchGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    announce_ = false;
    ladder_.start(WS::LEVEL_COUNT, host.courseLevel());
    newPuzzle();
    markFullDirty();
}

/* A grid with words already found is worth coming back to. */
Game::Keep WordSearchGame::keepsGame() const {
    return Keep::Ask;
}

void WordSearchGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(until_, awayMs);
    movedOn(wrongUntil_, awayMs);
    movedOn(hintUntil_, awayMs);
    movedOn(sceneStart_, awayMs);
}

void WordSearchGame::newPuzzle() {
    /* make() has never failed in the host test's 24,000 puzzles; another
     * seed is the answer if it ever does. */
    while (!WS::make(ladder_.level(), esp_random(), puzzle_)) {
    }
    phase_ = Phase::Play;
    found_ = 0;
    misses_ = 0;
    anchor_ = NONE;
    dragTo_ = NONE;
    dragging_ = false;
    wrongFrom_ = wrongTo_ = NONE;
    hintCell_ = NONE;
    sceneWord_ = NONE;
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
    startScene(static_cast<uint8_t>(word));
    if (hintCell_ != NONE) {
        const WS::Placed& w = puzzle_.words[word];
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

/* The found word's scene starts; one plays at a time, so a word found while
 * the last one's is still running cuts that one short and its cells settle. */
void WordSearchGame::startScene(uint8_t word) {
    sceneWord_ = word;
    sceneArt_ = WS::artFor(WS::WORDS[puzzle_.words[word].word]);
    sceneStart_ = millis();
    sceneStep_ = 0;
}

/* A frame of the scene is due when its step moves on; past the last, the
 * cells go back to Found. Repaints are the word's cells and nothing else. */
void WordSearchGame::tickScene(uint32_t now) {
    if (sceneWord_ == NONE) return;
    const uint32_t ran = now - sceneStart_;
    if (ran >= WordSearchArt::PLAY_MS) {
        sceneWord_ = NONE;
        markDirty();
        return;
    }
    const uint8_t step = static_cast<uint8_t>(ran * WordSearchArt::STEPS / WordSearchArt::PLAY_MS);
    if (step != sceneStep_) {
        sceneStep_ = step;
        markDirty();
    }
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
    Ui::setBoardStops(gridRect(), phase_ == Phase::Play);
    tickScene(now);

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
    return true;
}
#endif
