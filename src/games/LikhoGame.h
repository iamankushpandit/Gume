// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.
#pragma once

#include "LetterTracer.h"
#include "LikhoRows.h"
#include "TracingCourse.h"
#include "engine/TouchSwallow.h"
#include "engine/Game.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* Learn to write Hindi, by tracing.
 *
 * Trace's engine with Hindi's letters, in four levels, a tab each. The letters:
 * the vowels, then the consonants in the rows they are recited in. The matras,
 * by where they stand: after the letter, before it, below, above. A matra has six screens: the vowel it is
 * short for, the matra only, on a letter that stands there pale, all of it,
 * and the matra on three more letters. The barakhadi: a letter the player picks
 * with every matra, a row at a time (LikhoRows.h), with two screens of its own
 * (LikhoRowScreens.cpp). Last the words, those without a matra
 * first, each with how it is read and what it means. The line on top comes last,
 * but for the dot below two of the letters. The strokes are
 * tools/hindi_strokes.py's, written into LikhoGlyphData.cpp by
 * tools/gen_likho_glyphs.py; how each letter is read stands above it.
 *
 * On no ESP32 board (platformio.ini, [esp32_games_out]). */
class LikhoGame : public AppGame {
public:
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void render(AppContext& host) override;
    /* Straight back to the letter: every way on is a control of this screen. */
    Keep keepsGame() const override { return Keep::Quietly; }
    void resume(AppContext& host, uint32_t awayMs) override;
    bool playsInPortrait() const override { return true; }

private:
    /* A finished letter counts towards the stage; a stage up is stored. */
    void countFinished(AppContext& host);

    /* What is up: the tracer, or one of the barakhadi's own two screens. */
    enum class Phase : uint8_t { Trace, Pick, RowDone };
    static constexpr uint8_t ROWS_SET = 2;
    static constexpr uint8_t SETS = 4;

    void pickLetter(AppContext& host);
    void openRow(AppContext& host, uint8_t row);
    /** The row of place_, at one of its signs, in the tracer. */
    void showRow(AppContext& host, uint8_t sign);
    void rowDone(AppContext& host);
    void pressScreen(AppContext& host, const TouchPoint& touch);
    void drawScreen(AppContext& host);
    void savePlace(AppContext& host);
    /** How many signs the row of place_ has. */
    uint8_t signs() const;

    LetterTracer tracer_;
    LetterTracer::Set sets_[SETS] = {};   // the third is the row that is open
    LikhoRows::Place place_ = LikhoRows::fresh();
    Phase phase_ = Phase::Trace;
    TouchSwallow pressed_{TOUCH_DROPOUT_MS};   // the press that brought up a screen of ours
    TracingCourse::Progress course_;
    uint32_t practised_ = 0;   // letters finished, ever: it only goes up
};
