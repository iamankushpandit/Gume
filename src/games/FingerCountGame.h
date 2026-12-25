// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "FingersCourse.h"
#include "LevelGoal.h"
#include "PracticeFront.h"
#include "engine/Course.h"
#include "engine/Game.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/*
 * Finger Counting, as a course (FingersCourse.h).
 *
 * Trains the numbers to ten on two hands in BOTH directions: reading how many
 * fingers are up (or down, or on both hands together) and tapping the number,
 * and raising a number -- or changing the number already up -- and then
 * tapping Done. From level 3 it is Done that answers, so a player tapping
 * fingers without counting can be wrong; on levels 1 and 2 the count is said
 * as it goes and the question ends when it is reached.
 */
class FingerCountGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* renderStatic() is the clear and the top bar; renderDynamic() repaints
     * only what changed, tracked by the drawn* members: a finger tapped
     * repaints its own hand, nothing else. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* Endless: worth coming back to once a point is scored. */
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void end(AppContext& host) override;

private:
    /* The level questions come from: the ladder's when playing, the one the
     * player picked when practising. */
    uint8_t level() const { return front_.practising() ? front_.level() : ladder_.level(); }
    /* Play or Practice has been chosen: a fresh round at level(). */
    void startRound();
    /* Practising, the Levels button holds the right-hand end of the header
     * and the prompt line: how far across those two rows may draw. */
    int16_t rowSpan(int16_t w, int16_t h) const;
    static constexpr uint8_t FINGER_COUNT = FingersCourse::FINGERS;
    static constexpr uint8_t OPTION_COUNT = 4;

    /* The hands' geometry is the canvas's: see layoutFor() in the .cpp. */
    Rect answerRect(uint8_t i, int16_t w, int16_t h) const;
    Rect doneRect(int16_t w, int16_t h) const;
    bool isUp(uint8_t idx) const { return ((raised_ >> idx) & 1U) != 0; }
    void drawHand(Ui::Renderer& tft, uint8_t hand) const;
    void drawPrompt(Ui::Renderer& tft) const;
    void drawHint(Ui::Renderer& tft) const;
    void newQuestion();
    void judge(AppContext& host, bool right);
    bool answered() const { return selected_ >= 0; }

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    /* Play or Practice, on the way in (games/PracticeFront.h). */
    PracticeFront front_;
    /* When the question on screen was dealt: practice records how long each
     * answer took. */
    uint32_t questionAt_ = 0;
    FingersCourse::Question q_;
    uint16_t item_ = 0;
    uint16_t raised_ = 0;          // the hands as they are now
    int8_t selected_ = -1;         // the button pressed, or 4 for Done; -1 not yet
    bool lastCorrect_ = false;
    bool announce_ = false;
    bool showLevel_ = false;
    uint16_t score_  = 0;
    uint16_t rounds_ = 0;

    bool drawnQuestion_ = false;
    uint16_t drawnRaised_ = 0xFFFF;
    uint8_t drawnHint_ = 0xFF;     // 0xFF: not drawn; otherwise a state number
    uint8_t drawnUp_ = 0xFF;
    uint8_t drawnButton_[OPTION_COUNT + 1] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint16_t drawnScore_ = 0xFFFF;
    uint16_t drawnRounds_ = 0xFFFF;
    uint8_t drawnLevel_ = 0xFF;
};
