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
#include "engine/PracticeLog.h"
#include "hal/Board.h"
#include "ui/Lang.h"
#include "ui/Ui.h"
#include "wasm/CardScores.h"

/*
 * Best and worst result per game for the current player (Mine tab).
 * Device-wide best and its holder (Device tab).
 * The current player's practice, game by game, and a chart of it day by day,
 * overall and per level (Practice tab, ScoresPractice.cpp).
 *
 * Only games that have actually been played appear. Games where a lower
 * number is better (Maze time, Slide moves) are labelled so the pair is not
 * read backwards.
 */
class ScoresApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void render(GameHost& host) override;

private:
    enum Tab : uint8_t {
        Mine = 0,
        Device = 1,
        Practice = 2,
    };
    static constexpr uint8_t TAB_COUNT = 3;

    static constexpr uint8_t ROWS_PER_PAGE = 5;
    static constexpr uint8_t MAX_DEVICE_ROWS = 32;  // >= scored playable apps
    static constexpr uint8_t MAX_PRACTICE_ROWS = 16; // >= PRACTICE_GAME_COUNT

    struct DeviceBest {
        uint8_t catalogIndex;
        uint32_t value;
        uint8_t holder;  // profile index, 0xFF = nobody
    };

    /* One practised game in the list: its PRACTICE_GAMES index and the
     * whole record summed. Built once on entering the tab -- each is a file
     * read -- never per frame. */
    struct PracticeRow {
        uint8_t game;
        Practice::Summary sum;
    };

    /* Every rect is measured against the live panel. This screen had not one
     * reference to the panel's size -- 302 lines of literals describing a
     * 320x240 board -- so on anything larger it drew itself into the top-left
     * corner and left the rest empty. The formulas below reproduce the old
     * numbers exactly at 320x240, so the board this was written for is
     * unchanged. */
    Rect rowRect(uint8_t row, int16_t screenW, int16_t screenH) const;
    /* Each tab as wide as its label measures, so three fit a 240px portrait
     * panel; the room after the last is the tab-row note's. */
    Rect tabRect(uint8_t tab, Ui::Renderer& tft) const;
    Rect tabRowNoteRect(Ui::Renderer& tft, int16_t screenW) const;
    void drawTabRowNote(Ui::Renderer& tft, const char* text, bool tryLargeFont,
                        int16_t screenW) const;
    Rect prevRect(int16_t screenW, int16_t screenH) const;
    Rect nextRect(int16_t screenW, int16_t screenH) const;
    Rect switchRect(int16_t screenW, int16_t screenH) const;
    uint8_t playedCount(GameHost& host) const;
    void buildDeviceTable(GameHost& host);
    uint8_t deviceRowCount() const;

    /* The Practice tab: ScoresPractice.cpp. */
    void buildPracticeTable(GameHost& host);
    void openPractice(GameHost& host, uint8_t row);
    void loadPracticeView();
    bool practiceViewHasData(uint8_t view) const;
    void updatePractice(GameHost& host, const TouchPoint& touch, int16_t sW, int16_t sH);
    void renderPracticeList(GameHost& host, Ui::Renderer& tft, int16_t sW, int16_t sH);
    void renderPracticeDetail(Ui::Renderer& tft, int16_t sW, int16_t sH);
    Rect chartRect(int16_t screenW, int16_t screenH) const;

    Tab activeTab_ = Tab::Mine;
    uint8_t page_ = 0;

    DeviceBest deviceRows_[MAX_DEVICE_ROWS];
    uint8_t deviceRowCount_ = 0;
    /* A typed name, or "Player 2" in the language of the screens, which is
     * longer in bytes than any name somebody can type. */
    char holderNames_[Board::MAX_PLAYERS][32];
    Lang::Id namesIn_ = Lang::Id::Count;
    bool deviceStale_ = true;

    PracticeRow practiceRows_[MAX_PRACTICE_ROWS];
    uint8_t practiceRowCount_ = 0;
    /* The next PRACTICE_GAMES entry to read while the list is being built,
     * or SCAN_DONE. One file a frame: eleven reads in one frame would blow
     * the frame budget several times over. */
    static constexpr uint8_t SCAN_DONE = 0xFF;
    uint8_t practiceScan_ = SCAN_DONE;
    void practiceScanStep(GameHost& host);
    /* The game open in the chart, as a practiceRows_ index, or -1 for the
     * list; and which view of it: 0 overall, n level n. */
    int8_t practiceOpen_ = -1;
    uint8_t practiceView_ = 0;
    /* The open game's record and the series the chart draws, derived when
     * the view changes. A member, not a local: the record is 2,192 bytes,
     * too much for the loop task's stack to carry for a frame. */
    Practice::Log practiceLog_;
    uint16_t seriesKey_[Practice::DAYS];
    Practice::Summary seriesSum_[Practice::DAYS];
    uint8_t seriesCount_ = 0;
#if GUME_CARD_GAMES
    /* The active player's bests in the games of the card that is in, read
     * once in begin(): after the built-in games on the Mine tab. */
    CardScores::List card_;
#endif
};
