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
    {"", LIKHO_CONSONANT_FIRST, LIKHO_CONSONANT_COUNT, LIKHO_SPACING, LIKHO_CONSONANT_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[0], true, true},
    {"", LIKHO_VOWEL_FIRST, LIKHO_VOWEL_COUNT, LIKHO_SPACING, LIKHO_VOWEL_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[1], true, true},
    {"", LIKHO_MATRA_FIRST, LIKHO_MATRA_COUNT, LIKHO_MATRA_SPACING, LIKHO_MATRA_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[2], true, true, LIKHO_MATRA_PALE},
    {"", LIKHO_WORD_FIRST, LIKHO_WORD_COUNT, LIKHO_WORD_SPACING, LIKHO_WORD_SOUNDS, false, false,
     LetterTracer::NO_ALPHABET, DOT_RADIUS, &LIKHO_TABS[3], false, false, nullptr, LIKHO_WORD_MEANINGS, true},
};
constexpr uint8_t SET_COUNT = sizeof(LIKHO_SETS) / sizeof(LIKHO_SETS[0]);

/* The stages are TracingCourse.h's, which knows no letter: every consonant and
 * every vowel once, and the matras in three parts, each a few whole matras and
 * the next beginning where the last one ended. */
constexpr bool matrasInTurn() {
    int at = 0;
    for (const TracingCourse::Stage& s : TracingCourse::LIKHO_STAGES) {
        if (s.set != 2) continue;
        if (s.from != at || s.need % LIKHO_MATRA_STEPS != 0) return false;
        at += s.need;
    }
    return at == LIKHO_MATRA_COUNT;
}
static_assert(matrasInTurn(), "a matra would be missed");
static_assert(TracingCourse::LIKHO_STAGES[0].need == LIKHO_CONSONANT_COUNT, "every consonant once");
static_assert(TracingCourse::LIKHO_STAGES[1].need == LIKHO_VOWEL_COUNT, "every vowel once");

}   // namespace

const char* LikhoGame::title() const {
    return likhoAppMetadata().title;
}

void LikhoGame::begin(AppContext& host) {
    tracer_.configure(LIKHO_GLYPHS, LIKHO_SETS, SET_COUNT, LIKHO_COORD_W, LIKHO_COORD_H);
    /* The stage says which tab opens and how much help is drawn; every tab is
     * still a tap away. */
    course_.start(TracingCourse::LIKHO_STAGES, TracingCourse::LIKHO_STAGE_COUNT, host.courseLevel());
    const uint8_t set = course_.current().set;
    tracer_.begin(host, set == TracingCourse::ANY_SET ? 0 : set, course_.current().aids, course_.current().from);
    practised_ = host.getScore(likhoAppMetadata().score->bestKey);
    markFullDirty();
}

void LikhoGame::countFinished(AppContext& host) {
    Heard::finished();
    if (!course_.finished(tracer_.setIndex())) return;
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
    const bool full = tracer_.takeFullDirty();
    const bool any = tracer_.takeDirty();
    if (full) {
        markFullDirty();
    } else if (any) {
        markDirty();
    }
}

void LikhoGame::render(AppContext& host) {
    tracer_.render(host, title(), needsFullRender());
}

#if GUME_HAS_NAV_KEYS
bool LikhoGame::repaintUnderRing(AppContext& host, const Rect& box) {
    return tracer_.repaintUnderRing(host.display(), box);
}
#endif
