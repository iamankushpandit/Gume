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
#include "engine/RecentQuestions.h"
#include "ui/Ui.h"

#include "LevelGoal.h"
#include "PencilMathCourse.h"
#include "catalog/GameListings.h"

/* Pencil Math: adding, taking away, times and dividing, written out on
 * squared paper one digit to a box, the way they are in an exercise book.
 *
 * The point is the method, so every step of it is a box of its own and is
 * CHECKED before the sum goes on: the 1 carried over the tens, the 7 a borrow
 * leaves behind, the 0 under the ones before multiplying by the tens, the 3
 * left over and carried in front of the next digit of a division. A screen
 * that only checked the answer would never notice a player who can get the
 * answer but has not got the method.
 *
 * Each operation is a course track of its own (PencilMathCourse.h). Its first
 * DEMO_LEVELS levels are taught: a sum is worked through first, box by box,
 * with the boxes each step comes from lit; then the player works sums with
 * the question for each box on the screen. After that the player works every
 * box unprompted, and Hint gives the question and lights the sources. A wrong
 * digit is shown in red and may be tried again; a second miss writes it in,
 * with the working, and a tap carries on. A sum earns a star, and counts
 * towards the level, only if every box went in right first time.
 *
 * Plays in portrait: the whole state is the sum and the boxes filled, and the
 * layout is a function of the canvas (PencilMathLayout.h), so turning the device
 * redraws the same sum upright. */
class PencilMathGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
    bool playsInPortrait() const override { return true; }

private:
    using Op = PencilMathSheet::Op;

    /* Pick: choosing the operation. Demo: a sum being worked through for the
     * player to watch; DemoDone: it has been, waiting for a tap. Working: a
     * box is waiting for a digit. Shown: the second miss wrote one in, and its
     * working stays up until a tap. Solved: the sum is done, until a tap. */
    enum class Phase : uint8_t { Pick, Demo, DemoDone, Working, Shown, Solved };
    enum class Cell : uint8_t { Empty, Right, Given };

    // PencilMathGame.cpp: what happens.
    void choose(AppContext& host, Op op);
    void newProblem();
    void startDemo(uint32_t now);
    void tickDemo(uint32_t now);
    void tickBlink(uint32_t now);
    void restartBlink();
    bool showArrival(uint8_t done, uint32_t now);
    void showNext(uint32_t now);
    void tickGhost(uint32_t now);
    void startGhost(uint8_t from, uint8_t to, uint8_t digit, bool corner, bool ends, uint32_t now);
    void clearGhost();
    void enter(AppContext& host, uint8_t digit);
    void nextStep();
    void finishProblem(AppContext& host);
    void touchStep(uint8_t index);
    void touchCell(uint8_t packed);
    bool lit() const;
    uint8_t level() const { return ladder_.level(); }

    // PencilMathDraw.cpp: every pixel.
    void drawPicker(AppContext& host);
    void drawHeader(Ui::Renderer& tft);
    void drawKeys(Ui::Renderer& tft);
    void drawSheet(Ui::Renderer& tft, bool whole);
    void drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col);
    void drawStrip(Ui::Renderer& tft);
    Rect cellRect(uint8_t row, uint8_t col) const;
    void measureSheet(int16_t w, int16_t h);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    RecentQuestions recent_;
    PencilMathSheet::Problem prob_{};
    Cell cell_[PencilMathSheet::MAX_STEPS] = {};
    Op op_ = Op::Add;
    uint8_t levels_[PencilMathSheet::OP_COUNT] = {};
    Phase phase_ = Phase::Pick;
    uint8_t step_ = 0;
    uint8_t tries_ = 0;     // misses on the box up now
    uint8_t misses_ = 0;    // misses on the whole sum
    uint8_t wrong_ = 0xFF;  // the wrong digit last pressed into the box up now
    bool hintOn_ = false;
    bool banner_ = false;   // the level's name over its first sum
    bool announce_ = false;
    bool demoNext_ = false; // the next sum is worked for the player first
    uint8_t demoStage_ = 0;
    uint32_t demoAt_ = 0;
    /* The box waiting for a digit blinks, so a young player can see where
     * the next number goes without being told: lit on its first frame, and
     * again every time it changes. */
    bool blinkOn_ = true;
    uint32_t blinkAt_ = 0;
    /* Where a carry comes from, shown on a taught level and in a worked
     * example: when a column makes 14 and the 4 is written, the 1 flashes in
     * the small box over the next column -- and if there is no next column,
     * then drops into the answer row beside the 4, so the 14 is seen whole.
     * ghostCell_ is where the 1 is drawn now (NO_CELL: none), ghostTo_ where
     * it ends up. Drawn in the warning colour and never as a written digit:
     * the player still writes the carry. */
    uint8_t ghostCell_ = PencilMathSheet::NO_CELL;
    uint8_t ghostTo_ = PencilMathSheet::NO_CELL;
    uint8_t ghostDigit_ = 0;
    uint8_t ghostStage_ = 0;
    bool ghostShown_ = false;
    /* The same, in a box's corner: the 1 a borrowed ten makes (flashes, then
     * stays as the written mark), or what a division leaves over (flashes
     * where the player is about to write it). */
    bool ghostCorner_ = false;
    bool ghostEnds_ = false;
    uint32_t ghostAt_ = 0;
    /* The player wrote the column's tens where its ones go -- the 1 of 14.
     * Not a slip to mark wrong on a taught level: a thing to explain. */
    bool tensTyped_ = false;

    uint16_t stars_ = 0;
    uint16_t best_ = 0;
    bool bestSaid_ = false;

    /* The paper's geometry for the sum and canvas it was measured for. */
    int16_t sheetX_ = 0, sheetY_ = 0, cellW_ = 0, bigH_ = 0, smallH_ = 0;
    int16_t rowY_[PencilMathSheet::MAX_ROWS + 1] = {};
    /* The whole sheet of squared paper the sum is written on. */
    int16_t paperX_ = 0, paperY_ = 0, paperW_ = 0, paperH_ = 0;

    /* What needs painting: one bit a box, and the other parts whole. */
    uint8_t dirtyCells_[PencilMathSheet::MAX_ROWS] = {};
    bool drawnSheet_ = false;
    bool drawnKeys_ = false;
    bool drawnStrip_ = false;
    bool drawnHeader_ = false;
    bool drawnPicker_ = false;
};
