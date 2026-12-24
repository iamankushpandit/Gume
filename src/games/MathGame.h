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
#include "LevelGoal.h"
#include "MathCourse.h"
#include "PracticeFront.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

class MathGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase. Only the top bar is static. The equation panel belongs to
     * the question, so it is drawn once per question in renderDynamic():
     * answering recolours at most two of the four buttons and rewrites one
     * line, and the sum above them does not move. See docs/RENDER_AUDIT.md. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* Endless, with no menu and no result screen, so the only empty case is a
     * visit with no correct answer in it yet. The level is not a reason to
     * keep the game: it is stored, and New game finds it where it was. */
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void resume(AppContext& host, uint32_t awayMs) override;
    void end(AppContext& host) override;

private:
    /* The level questions come from: the ladder's when playing, the one the
     * player picked when practising. */
    uint8_t level() const { return front_.practising() ? front_.level() : ladder_.level(); }
    /* Play or Practice has been chosen: a fresh round at level(). */
    void startRound();
    Rect answerRect(uint8_t index, int16_t w, int16_t h) const;
    void startLevel();
    void newQuestion();
    void climb(AppContext& host, Course::Ladder::Step step);
    uint16_t elapsedSeconds() const;
    void formatSeconds(uint16_t seconds, char* out, size_t len) const;
    void updateBest(AppContext& host);
    void drawQuestion(Ui::Renderer& tft);

    /* The question on screen and its four options, all made once when it is
     * dealt (games/MathCourse.h says what each level asks). */
    MathCourse::Question question_;
    /* Where this player is in the course, kept by the runtime between visits,
     * and how the level's questions are dealt: the deck on the five levels
     * small enough to number, so every one comes up before any comes back,
     * and RecentQuestions on the levels above, where there are too many. */
    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    /* Play or Practice, on the way in (games/PracticeFront.h). */
    PracticeFront front_;
    /* When the question on screen was dealt: practice records how long each
     * answer took. */
    uint32_t questionAt_ = 0;
    Course::QuestionDeck deck_;
    RecentQuestions recent_;
    uint16_t item_ = 0;
    /* The level the prompt strip names for this question, after a step up;
     * 0 for how far the next level is. Set for the question after the one
     * that climbed, because that is the first question of the new level. */
    uint8_t announce_ = 0;
    uint8_t announceNext_ = 0;

    /* The same sum, in words.
     *
     * A young player who can answer "12 - 7 = ?" often cannot answer "Nia has 12
     * shells and gives 7 away", and the second is the one that turns up in
     * school and in life. So from level 4 some questions are dressed as a
     * story: the arithmetic underneath is unchanged and so are the four
     * buttons, which is what keeps this a variation on the screen rather than
     * a second screen.
     *
     * A fixed buffer rather than a String, and filled once per question: the
     * memory rule in the root CLAUDE.md is about small allocations repeated
     * for hours, and a quiz question every few seconds is exactly that shape. */
    /* The story is told as it is drawn, from this, so that it is in the
     * language that is current then: a game kept across a change of
     * language would otherwise come back with its question in the old one. */
    uint32_t storySeed_ = 0;
    bool wordProblem_ = false;

    /* What each button currently shows: 0 unanswered, 1 correct, 2 wrong.
     * Answering changes at most TWO of the four -- the right one turns green
     * and the chosen one turns red -- and only ONE when the player was right,
     * because then they are the same button. */
    uint8_t drawnButton_[4] = {};
    uint16_t drawnScore_ = 0xFFFF;
    uint16_t drawnStreak_ = 0xFFFF;
    bool drawnAnswered_ = false;
    bool drawnHeader_ = false;
    /* The equation panel is dynamic, not static: a new question changes it,
     * and a new question must not cost a full repaint. See renderDynamic(). */
    bool drawnQuestion_ = false;
    uint16_t score_ = 0;
    uint16_t streak_ = 0;
    uint16_t bestCorrect_ = 0;
    uint16_t bestSeconds_ = 0;
    uint32_t startedAt_ = 0;
    int8_t selected_ = -1;
    bool answered_ = false;
};
