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
#include "ui/Ui.h"

#include "WordSearchArt.h"
#include "WordSearchCourse.h"
#include "catalog/GameListings.h"

/* Find every word hidden in a grid of letters. A word is marked by its two
 * ends: drag from the first letter to the last, or tap its letters -- the
 * first, then any later ones in a line from it, R E D or R then D, found once
 * the line is a word (WordSearch::tapStep()). Tapping is how the d-pad's
 * selector plays it, since a press there is a tap. The levels, the words and the generator are in
 * WordSearchCourse.h, pure and host-tested; WordSearchGame.cpp is the flow
 * and the input, WordSearchDraw.cpp every pixel.
 *
 * A puzzle is one answer to the course: found with at most one slip (a line
 * that is not a word, or a hint) it counts as right. */
class WordSearchGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Only a new puzzle clears the grid. A word found, a line being dragged,
     * a wrong line or a hint repaints the cells whose look changed, each
     * cell a box painted whole. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
    /* Laid out for either canvas, from its width and height (WordSearchDraw.cpp). */
    bool playsInPortrait() const override { return true; }
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif

private:
    enum class Phase : uint8_t { Play, Done };
    /* How a cell looks; the order is precedence, highest last. Playing is
     * a word just found, its scene running across its cells
     * (WordSearchArt.cpp) before they settle to Found. */
    enum Look : uint8_t { Plain, Found, Playing, Hinted, Picked, Wrong };

    static constexpr uint8_t NONE = 0xFF;

    void newPuzzle();
    void pick(AppContext& host, uint8_t from, uint8_t to);
    void puzzleDone(AppContext& host);
    void hint(AppContext& host);
    void startScene(uint8_t word);
    void tickScene(uint32_t now);

    /* Geometry, from the puzzle's shape; every rectangle derives from these. */
    int16_t cellSize() const;
    Rect gridRect() const;
    Rect cellRect(uint8_t row, uint8_t col) const;
    uint8_t cellAt(int16_t x, int16_t y) const;   // row * MAX_COLS + col, or NONE
    Rect wordRowRect(uint8_t index) const;
    Rect hintRect() const;

    bool onLine(uint8_t from, uint8_t to, uint8_t row, uint8_t col) const;
    Look lookOf(uint8_t row, uint8_t col) const;
    void drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const;
    void drawWordRow(Ui::Renderer& tft, uint8_t index) const;
    void drawLevel(Ui::Renderer& tft) const;
    void drawHint(Ui::Renderer& tft) const;

    /* The canvas this frame has: 320x240, or 240x320 in portrait. Read from
     * the display at every entry point, since a pivot can turn it between
     * two frames of one puzzle. */
    int16_t canvasW_ = GAME_CANVAS_WIDTH;
    int16_t canvasH_ = GAME_CANVAS_HEIGHT;

    Course::Ladder ladder_;
    WordSearch::Puzzle puzzle_;
    Phase phase_ = Phase::Play;
    uint8_t found_ = 0;            // a bit per word in puzzle_.words
    uint8_t misses_ = 0;           // wrong lines and hints, this puzzle
    bool announce_ = false;        // the course just stepped up

    /* The line being made: an end held by a tap or a finger, and the other
     * end -- where the finger is now while it drags, or the last tap. */
    uint8_t anchor_ = NONE;
    uint8_t dragTo_ = NONE;
    bool dragging_ = false;

    uint8_t wrongFrom_ = NONE;
    uint8_t wrongTo_ = NONE;
    uint32_t wrongUntil_ = 0;
    uint8_t hintCell_ = NONE;
    uint32_t hintUntil_ = 0;
    uint32_t until_ = 0;           // when a finished puzzle gives way

    /* The scene playing over the word last found: which word, when it
     * started, the frame it is on and the frame last drawn. */
    uint8_t sceneWord_ = NONE;
    WordSearch::WordArt sceneArt_ = {};
    uint32_t sceneStart_ = 0;
    uint8_t sceneStep_ = 0;
    uint8_t sceneDrawn_ = NONE;

    uint16_t score_ = 0;
    uint16_t streak_ = 0;

    bool drawnGrid_ = false;
    bool drawnPanel_ = false;
    uint8_t drawnLook_[WordSearch::MAX_ROWS][WordSearch::MAX_COLS] = {};
    uint8_t drawnFound_ = 0;
    uint8_t drawnLevel_ = 0;
    uint8_t drawnPhase_ = NONE;
};
