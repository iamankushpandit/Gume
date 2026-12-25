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
#include "ui/Ui.h"

#include "LevelGoal.h"
#include "PercentCourse.h"
#include "catalog/GameListings.h"

class PercentCircleGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase. This screen already reasoned about full versus partial by
     * hand and already filled its own bands before writing into them; the
     * migration only moves the two halves into the methods the base class
     * offers. See docs/RENDER_AUDIT.md. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }

private:
    void startLevel();
    void newRound();
    /* The one answer a question gets, to the ladder. */
    void answer(AppContext& host, bool right, int8_t pressed);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    PercentCourse::Question q_;
    uint16_t item_ = 0;
    bool announce_ = false;
    bool banner_ = false;
    uint16_t score_ = 0;
    uint16_t rounds_ = 0;
    uint16_t streak_ = 0;
    int8_t selected_ = -1;
    uint8_t currentPercent_ = 0;
    bool roundComplete_ = false;

    /* Each asks the layout for the canvas it is given (PercentCircleGame.cpp). */
    Rect optionRect(uint8_t index, int16_t w, int16_t h) const;
    Rect minusRect(int16_t w, int16_t h) const;
    Rect valueRect(int16_t w, int16_t h) const;
    Rect plusRect(int16_t w, int16_t h) const;
    Rect okRect(int16_t w, int16_t h) const;

    void fillSlice(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, float startAngle, float endAngle, uint16_t color) const;
    void drawCircle(Ui::Renderer& tft, uint8_t percent, bool highlight) const;
    void drawOptions(Ui::Renderer& tft) const;
    void drawShadeControls(Ui::Renderer& tft) const;
};
