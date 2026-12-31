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
#include "engine/QuizProviders.h"
#include "ui/Lang.h"
#include "ui/Ui.h"
#include "LevelGoal.h"
#include "MixBagDeal.h"
#include "MixBagLayout.h"
#include "MixBagRun.h"
#include "catalog/GameListings.h"

/* Mix Bag: questions from every quiz on the console, mixed.
 *
 * It asks nothing of its own. Each question comes from a quiz's provider
 * (engine/QuizQuestion.h), at the level this player has reached in that quiz,
 * and a quiz hidden from the player, or not played on this console, gives
 * none. It names no quiz, no subject and no kind of picture: a new quiz with
 * a provider is here by itself.
 *
 * Mix Bag has levels of its own (MixBagRun.h, LEVEL_COUNT), a Course::Ladder
 * over the mixed questions: at level 1 each is asked at the player's level in
 * its quiz, and every level up asks all of them one harder. An answer here
 * moves no quiz's level. A quiz's level is that quiz's own evidence, a run of
 * its questions, and one mixed question is not that.
 *
 * Practice has no clock and waits for a press after every answer; Timed is
 * played against one. Both end at the fifth wrong answer (MixBagRun.h) and on
 * a graph of right out of asked in each subject. Every answer goes into the
 * player's practice record with the subject where a course has its level, so
 * the page after the graph can show the last thirty days.
 *
 * MixBagGame.cpp is the flow, MixBagDraw.cpp the choice and the question,
 * MixBagResult.cpp the graph and the days, over MixBagLayout.h. */
class MixBagGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    void end(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
    bool playsInPortrait() const override { return true; }

private:
    enum class Phase : uint8_t { Choose, Play, Result, Days };

    void startRun(AppContext& host, MixBag::Mode mode);
    void collect(AppContext& host);
    void record(AppContext& host);
    void newQuestion(AppContext& host);
    void makeQuestion();
    void answer(AppContext& host, int8_t button);
    void keepScore(AppContext& host);
    void finish(AppContext& host);
    void updatePlay(AppContext& host, const TouchPoint& touch);
    void updateDays(AppContext& host, const TouchPoint& touch, int16_t w, int16_t h);
    void loadDays(AppContext& host);
    uint32_t best(AppContext& host, MixBag::Mode mode) const;

    void renderChoose(AppContext& host);
    void renderResult(AppContext& host);
    void renderDays(AppContext& host);
    void drawHeader(Ui::Renderer& tft);
    void drawClock(Ui::Renderer& tft);
    int16_t scoreWidth(Ui::Renderer& tft) const;
    void drawPanel(Ui::Renderer& tft);
    void drawNote(Ui::Renderer& tft);
    MixBagLayout::Look lookOf() const;
    static constexpr uint8_t NOTE_LINES = 5;
    uint8_t noteLines(Ui::Renderer& tft, int16_t width, char (*lines)[Ui::WRAP_LINE_MAX]) const;
    void drawAnswers(Ui::Renderer& tft);

    Phase phase_ = Phase::Choose;
    MixBag::Mode mode_ = MixBag::Mode::Practice;
    MixBag::Run run_;
    MixBagDeal::Bag bag_;
    Course::Ladder ladder_;
    LevelGoal goal_;
    bool justUp_ = false;               // this answer moved the level up
    bool newLevel_ = false;             // and this is the first question there
    MixBagDeal::Ticket ticket_;

    /* The quizzes there are: each one's place among the playable games and
     * its subject, a bit a quiz in the bag. */
    uint8_t quizCount_ = 0;
    uint8_t place_[MixBagDeal::QUIZ_MAX] = {};
    uint8_t subject_[MixBagDeal::QUIZ_MAX] = {};
    uint32_t subjectsOffered_ = 0;      // this game's rows on the graph

    Quiz::Source source_;               // the quiz being asked
    Quiz::Question q_ = {};
    Lang::Id madeIn_ = Lang::Id::English;
    uint8_t order_[4] = {0, 1, 2, 3};   // the option each button shows
    int8_t selected_ = -1;
    bool answered_ = false;
    bool none_ = false;                 // no quiz to ask from
    bool newBest_ = false;
    bool recording_ = false;            // the practice record is open
    uint32_t bestShown_ = 0;
    uint32_t moveOnAt_ = 0;             // Timed: when the next question comes; 0 for a press
    uint32_t deafUntil_ = 0;            // it came by itself: no press is its answer yet; 0 for none

    /* The page of days: 0 is every subject, then the subject + 1. */
    uint8_t dayView_ = 0;
    uint8_t dayCount_ = 0;
    uint16_t dayKey_[Practice::DAYS] = {};
    Practice::Summary daySum_[Practice::DAYS];

    /* What is on the panel. */
    bool drawnPanel_ = false;
    bool drawnHeader_ = false;
    bool drawnNote_ = false;
    bool questionGone_ = false;         // the explanation has the whole panel
    uint16_t drawnSecond_ = 0xFFFF;
    uint8_t drawnButton_[4] = {0xFF, 0xFF, 0xFF, 0xFF};
};
