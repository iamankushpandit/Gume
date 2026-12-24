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
#include "RomanCourse.h"
#include "catalog/GameListings.h"

/* Roman numerals, both ways round, with the key on the screen.
 *
 * This is a TEACHING screen, so two things are deliberate. The symbol key is
 * always visible and grows as the level does -- a young player meeting L for the
 * first time should be able to look it up rather than guess, because the skill
 * being built is reading the notation, not remembering seven letters. And
 * every answer is followed by the number taken apart: "XIV = X + IV = 10 + 4".
 * That decomposition is the whole idea; being told only that you were wrong
 * teaches nothing about where the four came from.
 *
 * The wrong answers are chosen rather than random, for the same reason. The
 * classic mistake is reading a subtractive pair as an addition -- XIV as
 * 10 + 1 + 5 -- so that misreading is one of the four buttons whenever it
 * differs from the right answer, and writing 4 as IIII is offered whenever the
 * question runs the other way. A distractor a player would never pick teaches
 * nothing either. */
class RomanGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }

private:
    static constexpr uint8_t TEXT_MAX = 24;

    /* Each asks the layout for the canvas it is given (RomanGame.cpp). */
    Rect answerRect(uint8_t index, int16_t w, int16_t h) const;
    Rect keyRect(int16_t w, int16_t h) const;
    Rect questionRect(int16_t w, int16_t h) const;
    Rect noteRect(int16_t w, int16_t h) const;

    /* The level of the question on screen: the ladder may have moved on the
     * answer still showing. */
    uint8_t level() const { return q_.level; }
    void startLevel();
    void newQuestion();
    void drawKey(Ui::Renderer& tft);
    void drawQuestion(Ui::Renderer& tft);
    void drawNote(Ui::Renderer& tft);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    /* Levels 1-3 are numbered and dealt whole; 4-8 draw, and no question
     * comes back within ten. */
    Course::QuestionDeck deck_;
    RecentQuestions recent_;
    RomanCourse::Question q_;
    uint16_t item_ = 0;
    bool announce_ = false;
    bool banner_ = false;

    uint16_t value_ = 1;
    /* True: the numeral is shown and the answer is a number. False: the number
     * is shown and the answer is a numeral. Both directions from the first
     * level -- reading and writing are different skills and a player who has
     * only ever read them cannot write one. */
    bool askNumber_ = true;
    char subject_[TEXT_MAX] = {};
    char options_[4][TEXT_MAX] = {};
    uint8_t correctButton_ = 0;

    uint8_t drawnButton_[4] = {};
    uint16_t drawnScore_ = 0xFFFF;
    uint8_t drawnKeyLevel_ = 0xFF;
    bool drawnHeader_ = false;
    bool drawnQuestion_ = false;
    uint8_t drawnNote_ = 0xFF;

    uint16_t score_ = 0;
    uint16_t streak_ = 0;
    uint16_t best_ = 0;
    int8_t selected_ = -1;
    bool answered_ = false;
};
