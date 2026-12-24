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
#include "CinnamonCourse.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

class CinnamonGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase. This screen invented the pattern -- litDrawn_[] is where the
     * "track what is on the panel" idea in docs/RENDER_AUDIT.md came from --
     * so this only moves it onto the base class's flags. Note each half does
     * its own theme save/force/restore; see the .cpp. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void resume(AppContext& host, uint32_t awayMs) override;

private:
    enum class Phase : uint8_t {
        Showing,
        Waiting,
        Good,
        Failed
    };

    Rect padRect(uint8_t index, int16_t w, int16_t h) const;
    void drawPad(Ui::Renderer& tft, uint8_t index, bool lit) const;

    /* Cinnamon used to repaint the whole screen on every step, so each colour in
     * the sequence produced a full-screen flash -- uncomfortable generally and
     * a real risk for anyone photosensitive. We now redraw only the pads whose
     * state actually changed, plus the one-line status strip. */
    bool litDrawn_[4] = {false, false, false, false};
    char statusDrawn_[CinnamonCourse::STATUS_MAX] = {};
    uint16_t scoreDrawn_ = 0xFFFF;
    uint16_t bestDrawn_ = 0xFFFF;
    void newRun();
    void nextRound();
    void appendStep();
    uint8_t expected() const;
    void startShowing();
    int8_t touchedPad(int16_t x, int16_t y, int16_t w, int16_t h) const;
    uint16_t padColor(uint8_t index, bool lit) const;

    uint8_t sequence_[32] = {};
    uint8_t length_ = 0;
    uint8_t showIndex_ = 0;
    uint8_t inputIndex_ = 0;
    int8_t litPad_ = -1;
    Phase phase_ = Phase::Showing;
    uint32_t nextAt_ = 0;
    uint16_t score_ = 0;
    uint16_t bestScore_ = 0;
    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    /* The level the run on screen is playing; the ladder may have moved on
     * since, and the next run takes it up. */
    uint8_t runLevel_ = 1;
    bool climbed_ = false;
    bool won_ = false;
};

