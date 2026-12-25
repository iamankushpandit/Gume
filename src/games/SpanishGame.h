// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "engine/Course.h"
#include "LevelGoal.h"
#include "SpanishCourse.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* First words of Spanish, both ways round: the Spanish, pick what it means;
 * the English, pick the Spanish. One topic a level -- greetings, numbers,
 * colors, animals, family, food, the body, school and home, the days -- and
 * then all of them mixed.
 *
 * It is the four-button quiz layout Math, Space and Roman share, with the
 * same rects. Every answer, right or wrong, is followed by the pair
 * ("el perro = the dog") and one line of grammar for the topic, so a wrong
 * tap still teaches the word.
 *
 * The panel's fonts have no accented letters, so every word is folded to
 * ASCII by SpanishCourse::fold() and the marks are drawn over the letters
 * here, in drawWord(). */
class SpanishGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase, like Space: renderStatic() is the clear and the top bar
     * only, and the question panel is dynamic so a new question does not
     * cost a 320x240 wipe. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* A score, or an answer still on show, is worth coming back to. Nothing
     * here is timed, so there is no resume(). */
    Keep keepsGame() const override {
        return (score_ > 0 || answered_) ? Keep::Ask : Keep::No;
    }

private:
    Rect answerRect(uint8_t index) const;
    Rect questionRect() const;
    Rect noteRect() const;
    void newQuestion();
    void drawQuestion(Ui::Renderer& tft);
    void drawNote(Ui::Renderer& tft);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    SpanishCourse::Question q_ = {};
    uint16_t item_ = 0;
    bool announce_ = false;   // the strip names the new level

    /* Painted state, so a repaint can skip what has not moved. 0 unanswered,
     * 1 correct, 2 wrong -- answering changes at most two of the four. */
    uint8_t drawnButton_[4] = {};
    uint16_t drawnScore_ = 0xFFFF;
    uint16_t drawnStreak_ = 0xFFFF;
    bool drawnHeader_ = false;
    bool drawnQuestion_ = false;
    uint8_t drawnNote_ = 0xFF;

    uint16_t score_ = 0;
    uint16_t streak_ = 0;
    uint16_t best_ = 0;
    int8_t selected_ = -1;
    bool answered_ = false;
};
