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
#include "GreCourse.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/*
 * GRE vocabulary trainer: a study mode and a scored quiz.
 *
 * The odd one out in this catalog -- every other screen is aimed at a small
 * player, this one at whoever is sitting the test. Denser text and smaller
 * fonts are appropriate here; the 30px minimum touch target is not, and still
 * applies.
 *
 * It is a course (engine/Course.h, GreCourse.h): the player's level is kept
 * between visits, a Course::QuestionDeck deals every word once per pass, and
 * a word that was missed -- or marked "Didn't" in study -- comes back a few
 * words later.
 */
class GreWordsGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void render(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
    bool playsInPortrait() const override { return true; }

    /* The widest any layout wraps, in columns of font 1: what the line
     * buffers below hold. Public so the layouts can be held to it. */
    static constexpr uint8_t WRAP_LINES   = 4;
    static constexpr uint8_t WRAP_COLS    = 44;   // fits ~280px at font 1

private:
    enum class Mode : uint8_t { Flip, Quiz };

    static constexpr uint8_t OPTION_COUNT = 4;

    /* Geometry of the canvas it is given: landscape or portrait. */
    Rect flipTabRect(int16_t w) const;
    Rect quizTabRect(int16_t w) const;
    Rect cardRect(int16_t w, int16_t h) const;
    Rect optionRect(uint8_t i, int16_t w, int16_t h) const;
    Rect studyRect(uint8_t i, int16_t w, int16_t h) const;   // Knew it, Didn't, Next

    void nextWord();
    void buildOptions();
    /* Wrap once per round into fixed buffers. Re-wrapping every frame is the
     * classic "rebuild content that did not change" mistake, and drawing via
     * Arduino String would allocate on every line of every frame. */
    void rewrapIfStale(uint8_t cardCols, uint8_t quizCols);
    static void wrapInto(const char* src, char dst[WRAP_LINES][WRAP_COLS + 1],
                         uint8_t& lineCount, uint8_t cols);

    void answer(AppContext& host, bool correct);

    void renderFlip(AppContext& host);
    void renderQuiz(AppContext& host);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    GreCourse::Kind kind_ = GreCourse::Kind::Meaning;
    bool announce_ = false;   // the footer names the new level
    /* The quiz's top line when it is not the word: the meaning to recall,
     * or the sentence with its gap. */
    char    quizLines_[2][WRAP_COLS + 1] = {};
    uint8_t quizLineCount_ = 0;
    Mode     mode_        = Mode::Flip;
    uint16_t currentWord_ = 0;
    bool     cardFlipped_ = false;
    uint32_t score_       = 0;
    uint16_t streak_      = 0;

    uint16_t optionIndices_[OPTION_COUNT] = {};
    uint8_t  correctOption_ = 0;
    int8_t   chosenOption_  = -1;      // -1 = unanswered this round
    uint32_t revealUntilMs_ = 0;

    char    meaningLines_[WRAP_LINES][WRAP_COLS + 1] = {};
    uint8_t meaningLineCount_ = 0;
    char    exampleLines_[WRAP_LINES][WRAP_COLS + 1] = {};
    uint8_t exampleLineCount_ = 0;
    bool    wrapStale_ = true;
    uint8_t wrappedCardCols_ = 0;   // the columns the lines above were wrapped at
    uint8_t wrappedQuizCols_ = 0;
};
