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

#include "WordPictures.h"
#include "WordSearchCourse.h"
#include "WordSearchNoList.h"
#include "WordSearchTurns.h"
#include "WordSearchScratch.h"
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
 * that is not a word, or a hint) it counts as right.
 *
 * Every visit opens on a choice of three. One player, with the list. No
 * list: the same grids, and what is in them is for the player to say, by the
 * rules in WordSearchNoList.h; WordSearchNoList.cpp is all that is its own.
 * And two players, who pass the console
 * and take turns over a puzzle of four words, by the rules in
 * WordSearchTurns.h; WordSearchTwo.cpp is their flow and input,
 * WordSearchTwoDraw.cpp what only they see. It never touches the course. */
namespace WordSearch { struct Layout; }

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
    /* Choose: which way to play. Play and Done: a puzzle, and one finished
     * alone. Beat and Result are two players' alone: what a line was worth,
     * before the turn passes, and how the puzzle ended. */
    enum class Phase : uint8_t { Choose, Play, Done, Beat, Result };
    /* How a cell looks; the order is precedence, highest last. Stale is
     * none of them: painted next frame whatever it is. */
    enum Look : uint8_t { Plain, Found, Hinted, Picked, Wrong,
    /* Two players: a word of player 1's, of player 2's, a letter in one of
     * each, and the line each is marking. */
                          Mark1, Mark2, MarkBoth, Held1, Held2, Stale };
    /* The line over two players' grid. Rule is what a visit's first game
     * says until its first letter is held. */
    enum class Say : uint8_t { Turn, Rule, Crooked, Check, Short, Already, Found, Extra, NoWord, Hint };

    static constexpr uint8_t NONE = 0xFF;

    void newPuzzle();
    void updateChoose(AppContext& host, const TouchPoint& touch);
    void startOne(AppContext& host);
    void startTwo(AppContext& host);
    void startNoList(AppContext& host);
    /* A line made by a drag, or by taps and Check: two players, and no list. */
    void updateLine(AppContext& host, const TouchPoint& touch, uint32_t now);
    void pressLine(AppContext& host, const TouchPoint& touch, uint32_t now);
    void judgeNoList(AppContext& host);
    void finishNoList(AppContext& host);
    void updateNoListDone(AppContext& host, const TouchPoint& touch);
    Look lookOfNoList(uint8_t row, uint8_t col) const;
    void drawFindCount(Ui::Renderer& tft) const;
    void drawFindRow(Ui::Renderer& tft, uint8_t row) const;
    void renderPanelNoList(Ui::Renderer& tft);
    void updateResult(AppContext& host, const TouchPoint& touch);
    void judgeTwo(AppContext& host);
    void hintTwo(AppContext& host);
    void startBeat(Say say, uint32_t ms);
    void endBeat(AppContext& host);
    void letGo(Say say);
    void pick(AppContext& host, uint8_t from, uint8_t to);
    void puzzleDone(AppContext& host);
    void hint(AppContext& host);
    /* The found word's picture, scratched free in each of its boxes
     * (WordSearchPictures.cpp). */
    bool picturesUp() const { return picture_ != nullptr; }
    void openPictures(uint16_t word, uint8_t from, uint8_t to);
    void openPictures(const WordSearch::Placed& word);
    uint8_t pictureBox(uint8_t cell) const;
    bool tickPictures(const TouchPoint& touch, uint32_t now);
    void closePictures(uint32_t now);
    void drawPictures(Ui::Renderer& tft);

    /* Geometry, from the puzzle's shape; every rectangle derives from these. */
    WordSearch::Layout layout() const;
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
    /* Is there a level after this puzzle's, to say how far off it is? */
    bool hasGoal() const { return !two_ && puzzle_.level < WordSearch::LEVEL_COUNT; }
    void drawGoal(Ui::Renderer& tft) const;
    void drawHint(Ui::Renderer& tft) const;

    Rect chooseRect(uint8_t index) const;
    Rect resultButtonRect(uint8_t index) const;
    Look lookOfTwo(uint8_t row, uint8_t col) const;
    uint16_t playerColour(uint8_t player) const;
    void drawCellTwo(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const;
    void drawWordRowTwo(Ui::Renderer& tft, uint8_t index) const;
    /* A player's shape in a box: a disc for 1, a square for 2, with or
     * without the number in it. */
    void drawBadge(Ui::Renderer& tft, uint8_t player, const Rect& box, uint16_t colour,
                   bool numbered) const;
    void drawChip(Ui::Renderer& tft, uint8_t player) const;
    void drawMessage(Ui::Renderer& tft) const;
    void drawCheck(Ui::Renderer& tft) const;
    void renderPanelTwo(Ui::Renderer& tft);
    /* The way in (WordSearchStart.cpp): a card for each way to play, and
     * the picture on it. */
    void drawChoose(AppContext& host) const;
    void drawWay(Ui::Renderer& tft, uint8_t way, const Rect& r, int16_t box) const;
    void drawResult(Ui::Renderer& tft) const;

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

    /* The word being scratched: its picture's bytes (nullptr while there is
     * none), its cells, when it was found, and how many
     * strokes there should be and which there are. drawing_ is the picture read
     * out of its bytes, about 2 KB, kept so that no stroke reads it again; the
     * games share one arena as big as the largest, so it costs no RAM. */
    const uint8_t* picture_ = nullptr;
    WordSearch::Run pictureRun_ = {0, 1, 0};
    uint32_t pictureStart_ = 0;
    uint8_t strokesDue_ = 0;
    WordSearch::Scratched scratched_;
    WordPictures::Drawing drawing_;

    /* Two players. given_ is the words the line now shown red gave away,
     * liftedAt_ when a drag's finger came up: its line is judged
     * LIFT_GRACE_MS later, unless the finger is back. */
    bool two_ = false;
    bool noList_ = false;
    bool ruled_ = false;           // Rule has been said, this visit
    uint8_t last_ = 0;             // the way played last, from 1; 0 for none
    WordSearch::Finds finds_;
    WordSearch::Match match_;
    Say say_ = Say::Turn;
    uint8_t sayWord_ = 0;
    uint8_t given_ = 0;
    uint32_t liftedAt_ = 0;

    uint16_t score_ = 0;
    uint16_t streak_ = 0;

    bool drawnGrid_ = false;
    bool drawnPanel_ = false;
    uint8_t drawnLook_[WordSearch::MAX_ROWS][WordSearch::MAX_COLS] = {};
    uint8_t drawnFound_ = 0;
    uint8_t drawnLevel_ = 0;
    uint8_t drawnPhase_ = NONE;
    uint8_t drawnSay_ = NONE;
    uint8_t drawnTurn_ = NONE;
    bool drawnCheck_ = false;
    uint8_t drawnFinds_ = 0;
};
