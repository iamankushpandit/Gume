// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Course.h"
#include "engine/Game.h"
#include "LevelGoal.h"
#include "ui/Ui.h"

#include "CrosswordCourse.h"
#include "catalog/GameListings.h"

/* A small crossword for young players. A word is chosen by pressing one of
 * its squares, or the clue panel for the next word still to do; its clue
 * shows beside the grid, and a row of letter tiles under it holds that
 * word's letters -- and, from level 4, a few that are not -- shuffled.
 * Pressing a tile puts its letter in the next empty square, Back takes the
 * last one out, and a full word is checked: right, it turns green and stays;
 * wrong, it shows red and its letters go back to the tiles. Typing is
 * deliberately not asked for: the panel's keyboard is too small for a young
 * player's finger, and choosing among a few letters is the part worth
 * practising.
 *
 * The levels, the clues and the generator are in CrosswordCourse.h, pure and
 * host-tested; CrosswordGame.cpp is the flow and the input, CrosswordDraw.cpp
 * every pixel. A puzzle is one answer to the course: finished with at most
 * one slip (a wrong word, or a hint) it counts as right. Landscape only: the
 * grid, the clue beside it and the tiles under both need the width. */
class CrosswordGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Only a new puzzle clears the screen. A letter placed, a word chosen or
     * checked, or a hint repaints the squares, tiles and panel that changed,
     * each painted whole. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif

private:
    enum class Phase : uint8_t { Play, Done };
    /* How a square looks; the order is precedence, highest last. */
    enum Look : uint8_t { Off, Plain, InWord, Next, Solved, Wrong };

    static constexpr uint8_t NONE = 0xFF;

    void newPuzzle();
    void select(uint8_t word);
    void selectNext();
    void clearTyped();
    void dealTiles();
    int8_t nextSquare() const;           // letter index in the chosen word, or -1
    void placeTile(AppContext& host, uint8_t tile);
    void takeBack(AppContext& host);
    void checkWord(AppContext& host);
    void wordSolved(AppContext& host, uint8_t word);
    void puzzleDone(AppContext& host);
    void hint(AppContext& host);
    void pressSquare(AppContext& host, uint8_t row, uint8_t col);
    bool solved(uint8_t word) const { return (solved_ & (1u << word)) != 0; }
    bool wrongShowing() const { return wrongWord_ != NONE; }

    /* Geometry; every rectangle on the screen comes from CrosswordDraw.cpp. */
    int16_t cellSize() const;
    Rect gridRect() const;
    Rect cellRect(uint8_t row, uint8_t col) const;
    bool squareAt(int16_t x, int16_t y, uint8_t& row, uint8_t& col) const;
    Rect tileRect(uint8_t tile) const;
    Rect backRect() const;
    Rect clueRect() const;
    Rect hintRect() const;

    Look lookOf(uint8_t row, uint8_t col) const;
    void drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const;
    void drawTile(Ui::Renderer& tft, uint8_t tile) const;
    void drawTiles(Ui::Renderer& tft) const;
    void drawBack(Ui::Renderer& tft) const;
    void drawClue(Ui::Renderer& tft) const;
    void drawLevel(Ui::Renderer& tft) const;
    void drawHint(Ui::Renderer& tft) const;

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Crossword::Puzzle puzzle_;
    Phase phase_ = Phase::Play;
    uint8_t solved_ = 0;                  // a bit per word in puzzle_.words
    uint8_t misses_ = 0;                  // wrong words and hints, this puzzle
    bool announce_ = false;               // the course just stepped up

    /* What each square shows, and whether that is settled: a solved word's
     * letters and a hinted one are locked; the chosen word's others are
     * typed, and go back to the tiles if it is wrong or left. */
    char shown_[Crossword::MAX_ROWS][Crossword::MAX_COLS] = {};
    bool locked_[Crossword::MAX_ROWS][Crossword::MAX_COLS] = {};
    uint8_t sel_ = 0;

    char tiles_[Crossword::MAX_TILES] = {};
    uint8_t tileCount_ = 0;
    uint16_t tileUsed_ = 0;               // a bit per tile now in a square
    uint8_t typedTile_[Crossword::MAX_LEN] = {};   // which tile went where, in order
    uint8_t typedAt_[Crossword::MAX_LEN] = {};     // ...and the letter index it filled
    uint8_t typedCount_ = 0;

    uint8_t wrongWord_ = NONE;
    uint32_t wrongUntil_ = 0;
    uint32_t until_ = 0;                  // when a finished puzzle gives way

    uint16_t score_ = 0;
    uint16_t streak_ = 0;

    /* What is on the panel now, so a frame repaints only what changed. */
    bool drawnAll_ = false;
    uint8_t drawnLook_[Crossword::MAX_ROWS][Crossword::MAX_COLS] = {};
    char drawnChar_[Crossword::MAX_ROWS][Crossword::MAX_COLS] = {};
    uint8_t tilesDealt_ = 0;              // bumped by every deal
    uint8_t drawnDeal_ = 0;
    uint16_t drawnUsed_ = 0;
    uint8_t drawnSel_ = NONE;
    uint8_t drawnLevel_ = 0;
    uint8_t drawnPhase_ = NONE;
};
