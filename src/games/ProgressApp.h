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
#include "engine/GameSubjects.h"
#include "engine/PlayInsight.h"
#include "engine/PlayRecord.h"
#include "ui/Ui.h"

/* How each player is getting on, for the administrator alone.
 *
 * Two pages, and what to do is at the top of both. One player: the one thing
 * to do, and a word for each subject. A subject: what to do there, what goes
 * well, what is hard. The numbers are engine/PlayRecord's, the words and the
 * suggestions engine/PlayInsight's, which is also where the rules are written
 * down; this screen only shows them.
 *
 * THREE THINGS IT NEVER DOES. It never shows two players together: there is
 * nothing here to compare one with another by. It never gives a mark. And it
 * never leaves: nothing here goes to a phone, the air, the cable or the log
 * (tools/check_privacy.py), and both pages say so.
 *
 * Landscape, like Settings. */
class ProgressApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;

private:
    static constexpr uint8_t SUBJECTS = GameSubjects::COUNT;
    static constexpr uint8_t NONE = 0xFF;

    void showPlayer(GameHost& host);          // read all five subjects
    void showSubject(GameHost& host, uint8_t subject);   // or NONE, the first page
    void ask(GameHost& host);                            // the other words of the suggestion
    /* A subject's record, and its games out of `subjects`: which subject each
     * game of the list is in, NONE for one not played here. */
    void read(GameHost& host, uint8_t subject, const uint8_t* subjects);
    void drawPlayer(GameHost& host);
    void drawSubject(GameHost& host);
    void drawTip(GameHost& host, const Rect& r, uint8_t subject);
    int16_t drawFoot(Ui::Renderer& tft);
    void sentence(GameHost& host, uint8_t subject, char* out, size_t size) const;

    uint8_t player_ = 0;
    uint8_t subject_ = NONE;                  // NONE: the player's page
    uint8_t cameFrom_ = NONE;                 // the subject just closed
    uint8_t first_ = 0;                       // the subject whose suggestion is said first
    bool asked_ = false;                      // the question mark, or the game's name
    uint16_t today_ = 0;
    /* What each subject's page says, worked out as the player is read. */
    struct Said {
        PlayInsight::View all, best, hard;    // `hard`: the suggestion's game
        const char* bestId = nullptr;
        PlayInsight::Tip tip;
    };
    Said said_[SUBJECTS];
    Rect tipRect_{0, 0, 0, 0};                // as drawn: what a press is judged against
    Rect gameRect_{0, 0, 0, 0};
    int16_t foot_ = 0;
    PlayInsight::Line lines_[PlayRecord::GAMES];
    uint8_t lineCount_ = 0;
    PlayRecord::File file_;                   // the subject read last
};
