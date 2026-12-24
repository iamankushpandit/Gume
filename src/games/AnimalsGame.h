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
#include "AnimalsCourse.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* A course about how animals live: the groups, babies' names, body parts,
 * what animals eat, where they live and how they fit there, food chains,
 * life cycles and facts worth telling someone.
 *
 * It is Space's screen, rect for rect -- the four-button quiz family in
 * src/games/CLAUDE.md -- because two screens with the same shape should not
 * put their buttons in two nearly-identical places. Like Space it teaches
 * before it scores: every answer, right or wrong, is followed by one plain
 * sentence saying why, because a player told only that a whale is not a
 * fish has learned less than one told it breathes air and feeds its baby
 * milk. */
class AnimalsGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase, like Math. renderStatic() is the clear and the top bar and
     * nothing else -- the question panel is DYNAMIC, because a new question
     * must not cost a 320x240 wipe. See docs/RENDER_AUDIT.md. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* A score, or a fact still on show, is worth coming back to. Nothing here
     * is timed, so there is no resume(): the fact waits for the next press. */
    Keep keepsGame() const override {
        return (score_ > 0 || answered_) ? Keep::Ask : Keep::No;
    }
    bool playsInPortrait() const override { return true; }

private:
    /* Geometry of the canvas it is given: landscape or portrait. */
    Rect answerRect(uint8_t index, int16_t w, int16_t h) const;
    Rect questionRect(int16_t w, int16_t h) const;
    Rect noteRect(int16_t w, int16_t h) const;
    void newQuestion();
    /* q_ from madeLevel_, item_ and madeSeed_, in the language current now. */
    void makeQuestion();
    uint8_t level() const;
    void drawQuestion(Ui::Renderer& tft);
    void drawNote(Ui::Renderer& tft);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    AnimalsCourse::Question q_ = {};   // options[0] is the answer
    uint16_t item_ = 0;
    /* What q_ was made from, so that it can be made again in another
     * language: its text is translated when it is made. */
    uint8_t madeLevel_ = 1;
    uint32_t madeSeed_ = 0;
    Lang::Id madeIn_ = Lang::Id::English;
    bool announce_ = false;          // the strip names the new level

    /* Which table option each button shows. The correct answer is always
     * options[0] in the table, so this is what stops it being the same button
     * every time. */
    uint8_t order_[4] = {0, 1, 2, 3};
    uint8_t correctButton_ = 0;

    /* Painted state, so a repaint can skip what has not moved. 0 unanswered,
     * 1 correct, 2 wrong -- answering changes at most two of the four. */
    uint8_t drawnButton_[4] = {};
    uint16_t drawnScore_ = 0xFFFF;
    uint16_t drawnStreak_ = 0xFFFF;
    bool drawnHeader_ = false;
    bool drawnQuestion_ = false;
    /* The strip under the panel carries two different things: one line of
     * prompt before an answer, up to two lines of fact after one. Tracked as
     * a state rather than a bool so the first paint cannot be skipped. */
    uint8_t drawnNote_ = 0xFF;

    uint16_t score_ = 0;
    uint16_t streak_ = 0;
    uint16_t best_ = 0;
    int8_t selected_ = -1;
    bool answered_ = false;
};
