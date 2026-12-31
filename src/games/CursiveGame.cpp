// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CursiveGame.h"

#include "engine/Heard.h"
#include "CursiveGlyphData.h"
#include "engine/AppRegistry.h"

namespace {

/* Higher is better, and it never resets. The number is how many letters and
 * words have been finished, so it grows for as long as a young player keeps
 * practising -- which is the whole of what this game is for. There is no win
 * condition to score against and inventing one would turn handwriting practice
 * into a test. */

/* Two alphabets and words, no digits: there is no such thing as a cursive 7.
 * The fourth tab slot, which Trace uses, is simply left empty -- LetterTracer
 * keeps Prev where it is rather than sliding it up, because a control that
 * moves depending on which game you opened is a control you have to look for.
 *
 * Three modes, and the third is the point of cursive.
 *
 * Letters teach the shapes; words are where joining up actually happens, and a
 * young player who can draw a lone 'c' still has to learn that 'cat' is one movement
 * across the page. Short words only, two and three letters: see WORD_WIDTH_CAP
 * in tools/gen_cursive_glyphs.py for why that is what makes them big enough.
 *
 * The word set traces at a tighter dot spacing than a single letter, which
 * still fills more of the canvas than a whole word does.
 *
 * SMALL DOTS, EVERYWHERE IN CURSIVE. Its letters are loops, and inside a
 * tight one two runs of dots pass within a few pixels of each other -- at the
 * printed letters' radius they merge and the shape is lost, which is what
 * players reported as dots too big to tell apart. One pixel of radius, against
 * print's two; the dot being aimed at keeps its own size either way.
 *
 * NO TURN ARROWS, ANYWHERE IN CURSIVE. Each stroke gets one numbered arrow
 * beside its start and nothing more. The arrows that used to appear at every
 * bend were the first thing players in testing -- young players, most of
 * whom had never seen joined writing -- said confused them: a cursive letter
 * is loops all the way through, and an arrow at each one is noise. The dots
 * already say where to go next. */
constexpr LetterTracer::Set CURSIVE_SETS[] = {
    {"ABC", 0, 26, 0, nullptr, false, false, LetterTracer::NO_ALPHABET, 1},
    {"abc", 26, 26, 0, nullptr, false, false, LetterTracer::NO_ALPHABET, 1},
    {Lang::key("Words"), CURSIVE_WORD_FIRST, CURSIVE_WORD_COUNT, 14, CURSIVE_WORDS, true, false,
     LetterTracer::NO_ALPHABET, 1},
};

}   // namespace

const char* CursiveGame::title() const {
    return cursiveAppMetadata().screenTitle != nullptr
        ? cursiveAppMetadata().screenTitle
        : cursiveAppMetadata().title;
}

void CursiveGame::begin(AppContext& host) {
    /* Authored to the canvas's own shape rather than to a square, so a
     * joined word gets the full width instead of being letterboxed into a
     * square and then squashed. tools/gen_cursive_glyphs.py emits into the
     * same box; the two numbers have to agree, and CURSIVE_COORD_W/H are
     * generated alongside the table so they cannot drift. */
    tracer_.configure(CURSIVE_GLYPHS, CURSIVE_SETS,
                      sizeof(CURSIVE_SETS) / sizeof(CURSIVE_SETS[0]),
                      CURSIVE_COORD_W, CURSIVE_COORD_H);
    /* The player's stage says which tab opens and how much help is drawn;
     * every tab is still a tap away. */
    course_.start(TracingCourse::CURSIVE_STAGES, TracingCourse::CURSIVE_STAGE_COUNT,
                  host.courseLevel());
    const uint8_t set = course_.current().set;
    tracer_.begin(host, set == TracingCourse::ANY_SET ? 0 : set, course_.current().aids);
    practised_ = host.getScore(cursiveAppMetadata().score->bestKey);
    markFullDirty();
}

void CursiveGame::countFinished(AppContext& host) {
    Heard::finished();
    if (!course_.finished(tracer_.setIndex())) return;
    host.setCourseLevel(course_.stage());
    tracer_.setNote(&course_.current());
    tracer_.setAids(course_.current().aids);
    host.pulseRgb(0, 255, 40, 450);
    host.playSound(Sound::LevelUp);
}

/* Straight back to the letter or word and the dots already traced, as in
 * Trace: Again, Prev, Next and the tabs are this screen's own ways on. The
 * practised count is written through as it goes, so it needs nothing here. */
Game::Keep CursiveGame::keepsGame() const {
    return Keep::Quietly;
}

void CursiveGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    (void)awayMs;
    tracer_.resume();
}

void CursiveGame::update(AppContext& host, const TouchPoint& touch) {
    tracer_.update(host, touch);

    /* One more letter or word finished.
     *
     * Written through on every completion rather than batched on the way out:
     * a young player who traces four letters and then has the console taken off them
     * should keep the four, and one NVS write per completed letter is nothing
     * -- a completion takes tens of seconds of finger-dragging, so this is
     * about as far from a hot path as this firmware has.
     *
     * saveBestScore as well as setScore, because the Scores app reads the best
     * and for this game the best and the total are the same number. */
    if (tracer_.takeCompleted()) {
        ++practised_;
        host.setScore(cursiveAppMetadata().score->bestKey, practised_);
        host.saveBestScore(cursiveAppMetadata().score->bestKey, practised_,
                           cursiveAppMetadata().score->lowerIsBetter);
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

void CursiveGame::render(AppContext& host) {
    tracer_.render(host, title(), needsFullRender());
}

#if GUME_HAS_NAV_KEYS
bool CursiveGame::repaintUnderRing(AppContext& host, const Rect& box) {
    return tracer_.repaintUnderRing(host.display(), box);
}
#endif
