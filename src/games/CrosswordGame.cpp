// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CrosswordGame.h"
#include "engine/AppRegistry.h"
#include "ui/Stops.h"

#include <esp_system.h>   // esp_random(), for dealing the puzzles and the tiles

namespace {
namespace XW = Crossword;

/* A finished puzzle stays up this long, every word green. */
constexpr uint32_t DONE_MS = 1800;
/* A wrong word shows red this long before its letters go back. */
constexpr uint32_t WRONG_MS = 700;
/* Slips allowed in a puzzle that still counts as right. */
constexpr uint8_t SLIPS_ALLOWED = 1;

constexpr AppScoreInfo CROSSWORD_SCORE = {
    "crossword", "Crossword", "cwBest", "pts", false
};

constexpr AppMetadata CROSSWORD_METADATA = {
    "crossword",
    "Crossword",
    nullptr,
    "Fill in the words.",
    "Crossword",
    "Read each clue and spell the word.",
    &CROSSWORD_SCORE,
    LauncherIcon::Crossword,
    49,
    true,
};
}

const AppMetadata& crosswordAppMetadata() {
    return CROSSWORD_METADATA;
}

const char* CrosswordGame::title() const {
    return CROSSWORD_METADATA.title;
}

/* A new visit, or New game from the Carry on card: the score starts over,
 * the level does not. */
void CrosswordGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    announce_ = false;
    ladder_.start(XW::LEVEL_COUNT, host.courseLevel());
    newPuzzle();
    markFullDirty();
}

/* A grid with words already filled in is worth coming back to. */
Game::Keep CrosswordGame::keepsGame() const {
    return Keep::Ask;
}

void CrosswordGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(until_, awayMs);
    movedOn(wrongUntil_, awayMs);
}

void CrosswordGame::newPuzzle() {
    /* make() has never failed in the host test's 24,000 puzzles; another
     * seed is the answer if it ever does. */
    while (!XW::make(ladder_.level(), esp_random(), puzzle_)) {
    }
    phase_ = Phase::Play;
    solved_ = 0;
    misses_ = 0;
    wrongWord_ = NONE;
    for (uint8_t r = 0; r < XW::MAX_ROWS; ++r) {
        for (uint8_t c = 0; c < XW::MAX_COLS; ++c) {
            shown_[r][c] = '\0';
            locked_[r][c] = false;
        }
    }
    typedCount_ = 0;
    sel_ = 0;
    dealTiles();
    drawnAll_ = false;
}

/* The letters typed into the chosen word go back to the tiles. */
void CrosswordGame::clearTyped() {
    const XW::Placed& w = puzzle_.words[sel_];
    for (uint8_t i = 0; i < typedCount_; ++i) {
        shown_[w.rowAt(typedAt_[i])][w.colAt(typedAt_[i])] = '\0';
    }
    typedCount_ = 0;
    tileUsed_ = 0;
}

/* Tiles for the chosen word: the letters of its squares not yet locked. */
void CrosswordGame::dealTiles() {
    const XW::Placed& w = puzzle_.words[sel_];
    char needed[XW::MAX_LEN];
    uint8_t n = 0;
    for (uint8_t k = 0; k < w.len; ++k) {
        if (!locked_[w.rowAt(k)][w.colAt(k)]) needed[n++] = w.word()[k];
    }
    tileCount_ = n == 0 ? 0 : XW::makeTiles(needed, n, XW::levelOf(puzzle_.level).extras, esp_random(), tiles_);
    tileUsed_ = 0;
    typedCount_ = 0;
    ++tilesDealt_;
}

void CrosswordGame::select(uint8_t word) {
    if (word >= puzzle_.count || word == sel_) return;
    clearTyped();
    sel_ = word;
    dealTiles();
    markDirty();
}

/* The next word still to do after the chosen one, in clue order. */
void CrosswordGame::selectNext() {
    for (uint8_t step = 1; step <= puzzle_.count; ++step) {
        const uint8_t i = static_cast<uint8_t>((sel_ + step) % puzzle_.count);
        if (!solved(i)) {
            select(i);
            return;
        }
    }
}

int8_t CrosswordGame::nextSquare() const {
    const XW::Placed& w = puzzle_.words[sel_];
    for (uint8_t k = 0; k < w.len; ++k) {
        if (shown_[w.rowAt(k)][w.colAt(k)] == '\0') return static_cast<int8_t>(k);
    }
    return -1;
}

void CrosswordGame::placeTile(AppContext& host, uint8_t tile) {
    if (tile >= tileCount_ || (tileUsed_ & (1u << tile)) != 0) return;
    const int8_t k = nextSquare();
    if (k < 0) return;
    const XW::Placed& w = puzzle_.words[sel_];
    shown_[w.rowAt(static_cast<uint8_t>(k))][w.colAt(static_cast<uint8_t>(k))] = tiles_[tile];
    tileUsed_ = static_cast<uint16_t>(tileUsed_ | (1u << tile));
    typedTile_[typedCount_] = tile;
    typedAt_[typedCount_] = static_cast<uint8_t>(k);
    ++typedCount_;
    markDirty();
    if (nextSquare() < 0) {
        checkWord(host);
    } else {
        host.playSound(Sound::Tap);
    }
}

void CrosswordGame::takeBack(AppContext& host) {
    if (typedCount_ == 0) return;
    --typedCount_;
    const XW::Placed& w = puzzle_.words[sel_];
    const uint8_t k = typedAt_[typedCount_];
    shown_[w.rowAt(k)][w.colAt(k)] = '\0';
    tileUsed_ = static_cast<uint16_t>(tileUsed_ & ~(1u << typedTile_[typedCount_]));
    host.playSound(Sound::Tap);
    markDirty();
}

/* Every square of the chosen word holds a letter. */
void CrosswordGame::checkWord(AppContext& host) {
    const XW::Placed& w = puzzle_.words[sel_];
    bool right = true;
    for (uint8_t k = 0; k < w.len && right; ++k) {
        right = shown_[w.rowAt(k)][w.colAt(k)] == w.word()[k];
    }
    if (!right) {
        ++misses_;
        wrongWord_ = sel_;
        wrongUntil_ = millis() + WRONG_MS;
        host.beepError();
        return;
    }
    wordSolved(host, sel_);
}

/* A word is right: its squares lock, and so does any word across it that
 * is now complete. Then the next word, or the end of the puzzle. */
void CrosswordGame::wordSolved(AppContext& host, uint8_t word) {
    const XW::Placed& w = puzzle_.words[word];
    for (uint8_t k = 0; k < w.len; ++k) {
        shown_[w.rowAt(k)][w.colAt(k)] = w.word()[k];
        locked_[w.rowAt(k)][w.colAt(k)] = true;
    }
    solved_ = static_cast<uint8_t>(solved_ | (1u << word));
    typedCount_ = 0;
    tileUsed_ = 0;
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if (solved(i)) continue;
        const XW::Placed& o = puzzle_.words[i];
        bool all = true;
        for (uint8_t k = 0; k < o.len && all; ++k) all = locked_[o.rowAt(k)][o.colAt(k)];
        if (all) solved_ = static_cast<uint8_t>(solved_ | (1u << i));
    }
    markDirty();
    if (solved_ == (1u << puzzle_.count) - 1) {
        puzzleDone(host);
        return;
    }
    host.playSound(Sound::Coin);
    selectNext();
}

/* Every word in: the one answer this puzzle gives the course. */
void CrosswordGame::puzzleDone(AppContext& host) {
    const bool right = misses_ <= SLIPS_ALLOWED;
    if (right) {
        ++score_;
        ++streak_;
        host.saveBestScore(CROSSWORD_SCORE.bestKey, streak_, false);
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
    tileCount_ = 0;
    ++tilesDealt_;
    until_ = millis() + DONE_MS;
}

/* The first square of the chosen word still to fill gets its letter, for
 * good. It costs a slip: a puzzle solved by hints is not a puzzle solved. */
void CrosswordGame::hint(AppContext& host) {
    clearTyped();
    const XW::Placed& w = puzzle_.words[sel_];
    const int8_t k = nextSquare();
    if (k < 0) return;
    const uint8_t r = w.rowAt(static_cast<uint8_t>(k)), c = w.colAt(static_cast<uint8_t>(k));
    shown_[r][c] = w.word()[k];
    locked_[r][c] = true;
    ++misses_;
    host.playSound(Sound::Reveal);
    markDirty();
    if (nextSquare() < 0) {
        wordSolved(host, sel_);
    } else {
        dealTiles();
    }
}

/* A square belongs to one word or to two crossing there. Pressing it
 * chooses its word still to do; pressing a crossing of the chosen word
 * turns to the other. A square whose words are all done does nothing. */
void CrosswordGame::pressSquare(AppContext& host, uint8_t row, uint8_t col) {
    uint8_t found[2];
    uint8_t n = 0;
    for (uint8_t i = 0; i < puzzle_.count && n < 2; ++i) {
        if (!solved(i) && XW::letterAt(puzzle_.words[i], row, col) >= 0) found[n++] = i;
    }
    if (n == 0) return;
    uint8_t pick = found[0];
    if (n == 2) {
        pick = found[0] == sel_ ? found[1] : found[1] == sel_ ? found[0] : found[0];
    }
    if (pick == sel_) return;
    host.playSound(Sound::Tap);
    select(pick);
}

void CrosswordGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();
    Ui::setBoardStops(gridRect(), phase_ == Phase::Play);

    if (phase_ == Phase::Done) {
        if (now >= until_) {
            announce_ = false;
            newPuzzle();
            markFullDirty();                  // a new grid, often a new size
        }
        return;
    }
    if (wrongShowing()) {
        if (now >= wrongUntil_) {
            wrongWord_ = NONE;
            clearTyped();
            markDirty();
        }
        return;                               // the red word is being read
    }
    if (!touch.justPressed) return;

    if (hintRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP / 2)) {
        hint(host);
        return;
    }
    if (clueRect().contains(touch.x, touch.y, 0)) {
        host.playSound(Sound::Tap);
        selectNext();
        return;
    }
    if (backRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP / 2)) {
        takeBack(host);
        return;
    }
    for (uint8_t t = 0; t < tileCount_; ++t) {
        if (tileRect(t).contains(touch.x, touch.y, 0)) {
            placeTile(host, t);
            return;
        }
    }
    uint8_t r, c;
    if (squareAt(touch.x, touch.y, r, c)) pressSquare(host, r, c);
}

#if GUME_HAS_NAV_KEYS
/* The ring is drawn inside a square or a tile, across its letter; painting
 * it again puts the letter back. */
bool CrosswordGame::repaintUnderRing(AppContext& host, const Rect& box) {
    const int16_t x = static_cast<int16_t>(box.x + box.w / 2);
    const int16_t y = static_cast<int16_t>(box.y + box.h / 2);
    uint8_t r, c;
    if (squareAt(x, y, r, c)) {
        drawCell(host.display(), r, c, lookOf(r, c));
        return true;
    }
    for (uint8_t t = 0; t < tileCount_; ++t) {
        if (tileRect(t).contains(x, y, 0)) {
            drawTile(host.display(), t);
            return true;
        }
    }
    return false;
}
#endif
