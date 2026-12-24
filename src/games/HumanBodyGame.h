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
#include "HumanBodyCourse.h"
#include "LevelGoal.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* A course about the human body: the senses, the organs and what each does,
 * bones, muscles and joints, breathing, blood, food's journey and keeping
 * well.
 *
 * Beside every question stands a body outline in the theme's colours;
 * on the bones level, and for any bone or joint, its sixteen-bone skeleton
 * is drawn inside it. The body, every organ, muscle and bone are
 * HumanBodyArt's, generated from anatomy drawings by tools/gen_body_art.py:
 * a board draws their one-bit masks, a platform that draws finer than the
 * canvas fills the outlines they were made from (PanelArt's PICTURE_BODY,
 * PICTURE_ORGAN and PICTURE_BONE). A where-is-it question lights
 * one part on it and asks which part that is; every other question lights
 * its part once it is answered, so what was just learned is shown where it
 * lives. Every answer, right or wrong, is followed by one plain sentence
 * saying why, as in Space.
 *
 * Landscape only: the body is a tall column on the left of the canvas and
 * the quiz is the four-button family's, narrowed to the right of it. */
class HumanBodyGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* renderStatic() is the clear and the top bar; the body, the question,
     * the strip and the buttons are dynamic, each behind its own tracker. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* A score, or a fact still on show, is worth coming back to. Nothing is
     * timed, so there is no resume(). */
    Keep keepsGame() const override {
        return (score_ > 0 || answered_) ? Keep::Ask : Keep::No;
    }

private:
    Rect answerRect(uint8_t index) const;
    void newQuestion();
    /* q_ from madeLevel_, item_ and madeSeed_, in the language current now. */
    void makeQuestion();
    uint8_t level() const { return ladder_.level(); }
    uint8_t shownPart() const;
    uint8_t figureState() const;
    void drawFigure(Ui::Renderer& tft, uint8_t part, bool skeleton);
    void drawSkeleton(Ui::Renderer& tft);
    void drawPart(Ui::Renderer& tft, uint8_t part);
    void drawQuestion(Ui::Renderer& tft);
    void drawNote(Ui::Renderer& tft);

    Course::Ladder ladder_;
    LevelGoal goal_;                     // the dots beside the level
    Course::QuestionDeck deck_;
    HumanBodyCourse::Question q_ = {};   // options[0] is the answer
    uint16_t item_ = 0;
    /* What q_ was made from, so that it can be made again in another
     * language: its text is translated when it is made. */
    uint8_t madeLevel_ = 1;
    uint32_t madeSeed_ = 0;
    Lang::Id madeIn_ = Lang::Id::English;
    bool announce_ = false;              // the strip names the new level

    /* Which table option each button shows; the answer is options[0]. */
    uint8_t order_[4] = {0, 1, 2, 3};
    uint8_t correctButton_ = 0;

    /* Painted state. A button: 0 unanswered, 1 correct, 2 wrong, 3 not
     * there (a true-or-false question has two), 0xFF unknown. */
    uint8_t drawnButton_[4] = {};
    uint16_t drawnScore_ = 0xFFFF;
    uint16_t drawnStreak_ = 0xFFFF;
    bool drawnHeader_ = false;
    bool drawnQuestion_ = false;
    uint8_t drawnNote_ = 0xFF;
    uint8_t drawnPart_ = 0xFF;   // figureState() as painted

    uint16_t score_ = 0;
    uint16_t streak_ = 0;
    uint16_t best_ = 0;
    int8_t selected_ = -1;
    bool answered_ = false;
};
