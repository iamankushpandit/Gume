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
#include "MoneyCourse.h"
#include "catalog/GameListings.h"

/* Money: a course in counting coins and notes and making change, in the
 * money the player uses -- picked the first time the game is opened, and
 * again from the chip in its header. The levels, the piles and the wrong
 * amounts are in MoneyCourse.h, the colours in MoneyArt.h; this is the
 * screen. */
class MoneyGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase render. renderStatic() is the clear and the top bar;
     * renderDynamic() is everything else. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
    bool playsInPortrait() const override { return true; }

private:
    /* What the line under the header says. */
    enum class Line : uint8_t { Prompt, Right, Wrong, MakeShort, MakeFewer };

    void startLevel();
    void newRound();
    /* The first answer of a round, to the ladder; later ones say nothing. */
    void record(AppContext& host, bool right);

    /* Each asks the layout for the canvas it is given (MoneyGame.cpp). */
    Rect optionRect(uint8_t index, int16_t w, int16_t h) const;
    Rect trayRect(uint8_t index, int16_t w, int16_t h) const;
    Rect clearRect(int16_t w, int16_t h) const;
    Rect doneRect(int16_t w, int16_t h) const;
    Rect moreRect(uint8_t index, int16_t w, int16_t h) const;

    /* The money in play: chosen, stored for the player, and the picker. */
    void chooseCurrency(AppContext& host, uint8_t currency);

    /* A pile in its box: the notes in a row (or two) over the coins, the
     * box's own size first and a smaller one where that does not fit.
     * `centred` puts it in the middle of the box rather than its top left. */
    void drawPile(Ui::Renderer& tft, const Rect& r, const uint8_t* pieces, uint8_t count,
                  int16_t rowPitch, int16_t radius, int16_t pitch, bool centred, uint8_t font) const;
    void drawOptions(Ui::Renderer& tft) const;
    void drawMake(Ui::Renderer& tft) const;
    void drawMore(Ui::Renderer& tft) const;
    void drawChange(Ui::Renderer& tft) const;
    void drawPicker(Ui::Renderer& tft) const;
    void drawHeader(Ui::Renderer& tft);

    uint8_t currency_ = 0;
    /* The picker is up: the first visit, or the chip was pressed. */
    bool picking_ = true;
    /* Chosen in this power-up. Guest's choice is dropped from storage like
     * every Guest write, and asking again each visit would be a nuisance. */
    bool chosen_ = false;
    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    RecentQuestions recent_;
    MoneyCourse::Round round_;
    uint16_t item_ = 0;
    bool announce_ = false;
    bool banner_ = false;
    uint8_t makeCoins_[MoneyCourse::MAX_BUILT] = {};
    uint8_t makeCount_ = 0;
    uint16_t built_ = 0;
    uint16_t score_ = 0;
    uint16_t rounds_ = 0;
    uint16_t streak_ = 0;
    uint16_t bestStreak_ = 0;
    int8_t selected_ = -1;
    bool roundComplete_ = false;
    bool recorded_ = false;
    Line line_ = Line::Prompt;
};
