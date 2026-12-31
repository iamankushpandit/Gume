// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.
#include "LikhoGame.h"

#include "LikhoGlyphData.h"
#include "engine/AppRegistry.h"
#include "engine/Heard.h"

namespace {

/* As small as Cursive's: Hindi's letters are full of small turns. */
constexpr uint8_t DOT_RADIUS = 1;

/* The label is what a tab says where no picture is drawn, which is nowhere
 * on a screen; the tab shows the set's first letters themselves. */
constexpr LetterTracer::Set LIKHO_SETS[] = {
    {"", LIKHO_VOWEL_FIRST, LIKHO_VOWEL_COUNT + LIKHO_CONSONANT_COUNT, LIKHO_SPACING, LIKHO_LETTER_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[0], true, true},
    {"", LIKHO_MATRA_FIRST, LIKHO_MATRA_COUNT, LIKHO_MATRA_SPACING, LIKHO_MATRA_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[1], true, true, LIKHO_MATRA_PALE},
    /* One row of the barakhadi: showRow() puts in which. */
    {"", 0, 1, LIKHO_ROW_SPACING, LIKHO_ROW_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[2], true, true, nullptr, nullptr, false,
     LIKHO_ROW_GLYPHS, LIKHO_ROW_ADDS, true},
    {"", LIKHO_WORD_FIRST, LIKHO_WORD_COUNT, LIKHO_WORD_SPACING, LIKHO_WORD_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[3], false, false, nullptr, LIKHO_WORD_MEANINGS, true},
};
constexpr uint8_t SET_COUNT = sizeof(LIKHO_SETS) / sizeof(LIKHO_SETS[0]);

/* The stages are TracingCourse.h's, which knows no letter: every vowel and
 * every consonant once, and the matras in three parts, each a few whole matras and
 * the next beginning where the last one ended. */
constexpr bool matrasInTurn() {
    int at = 0;
    for (const TracingCourse::Stage& s : TracingCourse::LIKHO_STAGES) {
        if (s.set != 1) continue;
        if (s.from != at || s.need % LIKHO_MATRA_STEPS != 0) return false;
        at += s.need;
    }
    return at == LIKHO_MATRA_COUNT;
}
static_assert(matrasInTurn(), "a matra would be missed");
static_assert(TracingCourse::LIKHO_STAGES[0].need == LIKHO_VOWEL_COUNT, "every vowel once");
static_assert(TracingCourse::LIKHO_STAGES[1].need == LIKHO_CONSONANT_COUNT &&
              TracingCourse::LIKHO_STAGES[1].from == LIKHO_VOWEL_COUNT, "every consonant once");
static_assert(LIKHO_VOWEL_FIRST + LIKHO_VOWEL_COUNT == LIKHO_CONSONANT_FIRST, "the letters are one set");
static_assert(LIKHO_ROW_COUNT <= LikhoRows::MOST_ROWS, "a row with no place to keep it");

uint8_t signsIn(uint8_t row) { return LIKHO_ROWS[row].count; }

}   // namespace

const char* LikhoGame::title() const {
    return likhoAppMetadata().title;
}

void LikhoGame::begin(AppContext& host) {
    static_assert(SET_COUNT == SETS, "a tab each");
    for (uint8_t i = 0; i < SETS; ++i) sets_[i] = LIKHO_SETS[i];
    tracer_.configure(LIKHO_GLYPHS, sets_, SETS, LIKHO_COORD_W, LIKHO_COORD_H);
    LikhoRows::Place read{};
    host.loadBlob(LikhoRows::KEY, &read, sizeof(read));
    place_ = LikhoRows::restored(read, LIKHO_ROW_COUNT, signsIn);
    /* The stage says which tab opens and how much help is drawn; every tab is
     * still a tap away. */
    course_.start(TracingCourse::LIKHO_STAGES, TracingCourse::LIKHO_STAGE_COUNT, host.courseLevel());
    if (course_.current().set == ROWS_SET) course_.already(LikhoRows::doneCount(place_, LIKHO_ROW_COUNT));
    const uint8_t set = course_.current().set;
    phase_ = Phase::Trace;
    tracer_.begin(host, set == TracingCourse::ANY_SET ? 0 : set, course_.current().aids, course_.current().from);
    practised_ = host.getScore(likhoAppMetadata().score->bestKey);
    /* Left in the middle of a row: back to that sign, whatever the stage. */
    if (place_.open != 0 && LikhoRows::missed(place_, signs()) != LikhoRows::NO_SIGN) {
        showRow(host, place_.sign);
    } else if (set == ROWS_SET) {
        pickLetter(host);
    }
    markFullDirty();
}

uint8_t LikhoGame::signs() const {
    return signsIn(place_.row);
}

void LikhoGame::savePlace(AppContext& host) {
    host.saveBlob(LikhoRows::KEY, &place_, sizeof(place_));
}

void LikhoGame::pickLetter(AppContext& host) {
    if (tracer_.setIndex() != ROWS_SET) tracer_.open(ROWS_SET, 0);   // its tab is the lit one
    phase_ = Phase::Pick;
    pressed_.change();
    if (place_.open != 0) {
        place_.open = 0;
        savePlace(host);
    }
    markFullDirty();
}

void LikhoGame::openRow(AppContext& host, uint8_t row) {
    LikhoRows::openRow(place_, row, signsIn(row));
    showRow(host, place_.sign);
}

void LikhoGame::showRow(AppContext& host, uint8_t sign) {
    const LikhoRow& row = LIKHO_ROWS[place_.row];
    LetterTracer::Set& s = sets_[ROWS_SET];
    s.own = &LIKHO_ROW_GLYPHS[row.first];
    s.names = &LIKHO_ROW_SOUNDS[row.first];
    s.adds = &LIKHO_ROW_ADDS[row.first];
    s.count = row.count;
    phase_ = Phase::Trace;
    place_.open = 1;
    place_.sign = sign;
    tracer_.setWritten(place_.written[place_.row]);
    tracer_.open(ROWS_SET, sign);
    savePlace(host);
    markFullDirty();
}

void LikhoGame::rowDone(AppContext& host) {
    phase_ = Phase::RowDone;
    pressed_.change();
    place_.open = 0;
    savePlace(host);
    markFullDirty();
}

void LikhoGame::countFinished(AppContext& host) {
    Heard::finished();
    if (tracer_.setIndex() == ROWS_SET) {
        const bool whole = LikhoRows::wrote(place_, tracer_.entry(), signs());
        tracer_.setWritten(place_.written[place_.row]);
        savePlace(host);
        if (whole) host.playSound(Sound::LevelUp);
        /* The barakhadi's own stage counts rows. One that counts anything
         * counts a sign as it counts a letter. */
        if (!whole && course_.current().set == ROWS_SET) return;
    }
    if (!course_.finished(tracer_.setIndex())) return;
    if (course_.current().set == ROWS_SET) course_.already(LikhoRows::doneCount(place_, LIKHO_ROW_COUNT));
    host.setCourseLevel(course_.stage());
    tracer_.setNote(&course_.current());
    tracer_.setAids(course_.current().aids);
    host.pulseRgb(0, 255, 40, 450);
    host.playSound(Sound::LevelUp);
}

void LikhoGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    (void)awayMs;
    tracer_.resume();
}

void LikhoGame::update(AppContext& host, const TouchPoint& touch) {
    const bool withheld = pressed_.read(touch.down, millis());
    if (phase_ != Phase::Trace) {
        if (tracer_.behind(host.display(), touch)) markFullDirty();
        pressScreen(host, withheld ? TouchPoint{} : touch);
        return;
    }
    tracer_.update(host, touch);
    if (tracer_.takeCompleted()) {
        /* Written at every letter, as Cursive does: a letter takes far longer
         * than the write. The Scores app reads the best. */
        ++practised_;
        host.setScore(likhoAppMetadata().score->bestKey, practised_);
        host.saveBestScore(likhoAppMetadata().score->bestKey, practised_,
                           likhoAppMetadata().score->lowerIsBetter);
        countFinished(host);
    }
    const LetterTracer::Asked asked = tracer_.takeAsked();
    if (asked == LetterTracer::Asked::After) {
        const uint8_t missed = LikhoRows::missed(place_, signs());
        if (missed == LikhoRows::NO_SIGN) rowDone(host);
        else showRow(host, missed);
    } else if (asked != LetterTracer::Asked::Nothing) {
        pickLetter(host);
    }
    if (phase_ != Phase::Trace) return;
    /* Kept as the player turns to another sign of the row, and let go when
     * they turn to another tab. */
    const bool inRow = tracer_.setIndex() == ROWS_SET;
    if (inRow && place_.sign != tracer_.entry()) {
        place_.sign = tracer_.entry();
        savePlace(host);
    } else if (!inRow && place_.open != 0) {
        place_.open = 0;
        savePlace(host);
    }
    const bool full = tracer_.takeFullDirty();
    const bool any = tracer_.takeDirty();
    if (full) {
        markFullDirty();
    } else if (any) {
        markDirty();
    }
}

void LikhoGame::render(AppContext& host) {
    if (phase_ != Phase::Trace) {
        drawScreen(host);
        return;
    }
    tracer_.render(host, title(), needsFullRender());
}

#if GUME_HAS_NAV_KEYS
bool LikhoGame::repaintUnderRing(AppContext& host, const Rect& box) {
    return phase_ == Phase::Trace && tracer_.repaintUnderRing(host.display(), box);
}
#endif
