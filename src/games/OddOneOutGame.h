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
#include "OddOneCourse.h"
#include "OddOneTimes.h"
#include "catalog/GameListings.h"

/* Odd One Out: a course in seeing a difference. What each level deals, and
 * the guarantee that exactly one card is alone, are in OddOneCourse.h; this
 * is the screen. It opens on a choice of two modes (OddOneTimes.h):
 * Timed, the run against the clock and the other players, and Practice, the
 * same grids with no clock and a Next button. OddOneOutModes.cpp draws and
 * answers the parts that belong to one mode only: the choice, the bar chart
 * after a timed right answer, and Practice's strip. */
class OddOneOutGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase. Within a round the nine cards never change -- a new round is
     * a full repaint -- so what moves is the header and, once answered, a
     * ring round the odd card and round the one tapped. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;

private:
    /* Choose: the two modes, before a run. Play: the grid, in either. */
    enum class Phase : uint8_t { Choose, Play };

    /* A run lasts until five wrong answers in a row; then it is rated
     * against the best run of every other player on this console. A run is
     * ranked by right answers, and between equal counts by the faster
     * average reaction of those right answers. */
    static constexpr uint8_t MISSES_TO_END = 5;
    static constexpr uint8_t MAX_RIVALS = 5;
    static constexpr uint8_t NAME_CAP = 10;

    /* One line of the ranking: another player's best run, or this one. */
    struct Standing {
        char name[NAME_CAP];
        uint16_t right;
        uint32_t avgUs;   // 0 when not recorded
        bool you;
    };

    Rect itemRect(uint8_t index) const;
    int8_t touchedItem(int16_t x, int16_t y) const;
    void newRound();
    void drawItem(Ui::Renderer& tft, uint8_t index) const;
    void loadRivals(AppContext& host);
    void endRun(AppContext& host);
    uint32_t averageUs() const;
    /* Index into rivals_ of the nearest player still ahead of this run, -1
     * when there is none. */
    int8_t targetRival() const;
    static bool ahead(uint16_t aRight, uint32_t aAvgUs, uint16_t bRight, uint32_t bAvgUs);
    void renderTarget(Ui::Renderer& tft) const;
    void renderOver(AppContext& host);
    static Rect againRect();
    static Rect homeRect();

    /* OddOneOutModes.cpp */
    void startRun(AppContext& host);
    void updateChoose(AppContext& host, const TouchPoint& touch);
    void renderChoose(AppContext& host);
    void recordTime(AppContext& host);
    void renderChart(Ui::Renderer& tft) const;
    void renderPracticeStrip(Ui::Renderer& tft) const;
    void renderPracticeHeader(Ui::Renderer& tft) const;
    static Rect chooseRect(uint8_t index);
    static Rect nextRect();
    bool practice() const { return mode_ == OddOneTimes::Mode::Practice; }

    Phase phase_ = Phase::Choose;
    OddOneTimes::Mode mode_ = OddOneTimes::Mode::Timed;
    /* The mode chosen last and the fastest right answer per level, read in
     * begin() and written only when either changes. */
    OddOneTimes::Save save_ = {};
    /* Timed, a right answer: the ring shows alone for a moment, then the
     * chart of this answer against the fastest before it. */
    OddOneTimes::Result chart_ = {};
    bool chartDue_ = false;
    bool chartUp_ = false;
    bool drawnChart_ = false;
    uint32_t chartAt_ = 0;

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    /* Rounds are generated, too many to number: no grid comes back within
     * ten. */
    RecentQuestions recent_;
    OddOneCourse::Round round_;
    bool announce_ = false;
    bool banner_ = false;
    int8_t selected_ = -1;
    bool answered_ = false;
    uint32_t feedbackUntil_ = 0;
    uint16_t score_ = 0;        // right answers this run
    uint16_t rounds_ = 0;
    uint8_t misses_ = 0;        // wrong answers in a row
    bool over_ = false;

    /* Reaction time, in microseconds: from the moment the round's cards
     * finished drawing to the tap. The tap itself is read once a frame, so the
     * figure is as sharp as the frame (20 ms), not the clock; the unit is the
     * clock's. Fastest is this visit's quickest right answer, 0 for none.
     * sumUs_ adds up the right answers' times, for the run's average. */
    uint32_t shownUs_ = 0;
    uint32_t reactionUs_ = 0;
    uint32_t fastestUs_ = 0;
    uint64_t sumUs_ = 0;

    /* The other players' best runs, read once when the game opens and
     * again when a run ends -- storage reads, never per frame. */
    Standing rivals_[MAX_RIVALS];
    uint8_t rivalCount_ = 0;
    bool hasOwnBest_ = false;
    uint16_t ownBestRight_ = 0;
    uint32_t ownBestAvgUs_ = 0;

    /* The ranking shown once a run ends. */
    Standing table_[MAX_RIVALS + 1];
    uint8_t tableCount_ = 0;
    uint8_t place_ = 0;
    bool newBest_ = false;

    uint16_t drawnScore_ = 0xFFFF;
    uint16_t drawnRounds_ = 0xFFFF;
    uint8_t drawnMisses_ = 0xFF;
    bool drawnRings_ = false;
    bool drawnReaction_ = false;
    bool drawnTarget_ = false;
};
