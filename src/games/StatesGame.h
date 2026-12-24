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
#include "StatesCourse.h"
#include "ui/Ui.h"
#include "StateData.h"
#include "catalog/GameListings.h"

/*
 * US States and capitals.
 *
 * Alternates both directions -- "capital of Texas?" and "Austin is the capital
 * of?" -- because recognising a capital is not the same skill as recalling one.
 *
 * Difficulty tiers mirror the flag game: Easy 9, Medium 27, Hard all 50.
 */
class StatesGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void render(AppContext& host) override;
    /* No round ends, so the tally is the game: one answer is worth coming
     * back to, a tap on the difficulty alone is not. */
    Keep keepsGame() const override {
        return (current_ != nullptr && rounds_ > 0) ? Keep::Ask : Keep::No;
    }
    void resume(AppContext& host, uint32_t awayMs) override;
    bool playsInPortrait() const override { return true; }

private:
    enum class Phase : uint8_t { Asking, Feedback };

    static constexpr uint8_t OPTION_COUNT = 4;

    /* Geometry of the canvas it is given: landscape or portrait. */
    Rect answerRect(uint8_t i, int16_t w, int16_t h) const;
    Rect tierRect(int16_t w) const;
    void startLevel();
    bool canOffer(const StateFact* cand, bool close) const;
    void newQuestion();

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    uint8_t pool_[64] = {};        // STATE_FACTS rows of the level
    uint8_t states_ = 0;           // how many of them
    uint16_t item_ = 0;
    bool announce_ = false;        // the prompt names the new level

    StatesCourse::Dir mode_ = StatesCourse::Dir::CapitalOf;
    Phase phase_ = Phase::Asking;

    const StateFact* current_ = nullptr;
    const StateFact* options_[OPTION_COUNT] = {};
    uint8_t correctBtn_ = 0;
    int8_t  selected_   = -1;
    bool    lastCorrect_ = false;

    uint32_t feedbackUntil_ = 0;
    uint16_t score_  = 0;
    uint16_t rounds_ = 0;
};
