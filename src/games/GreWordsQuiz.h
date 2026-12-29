// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "GreCourse.h"
#include "GreWordTable.h"
#include "engine/QuizQuestion.h"

/* GRE Words' provider (engine/QuizQuestion.h). The words are what is taught, so they are
 * never translated; only the question round them is. */
namespace GreWordsQuiz {

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace GC = GreCourse;
    const uint16_t word = Quiz::pick(s, GRE_WORD_COUNT);
    const GC::Kind kind = GC::kindFor(level, word, Quiz::stir(s));
    uint16_t options[4];
    uint8_t correct = 0;
    GC::options(level, word, Quiz::stir(s), options, correct);
    const GreWord& w = GRE_WORDS[word];
    if (kind == GC::Kind::Meaning) {
        Quiz::put(q.text, say.tr("What does this word mean?"));
        Quiz::put(q.large, w.word);
    } else if (kind == GC::Kind::Recall) {
        Quiz::putf(q.text, say.tr("Which word means: %s?"), w.meaning);
    } else {
        char gap[160];
        if (!GC::blank(w.example, w.word, gap, sizeof(gap))) return false;
        Quiz::putf(q.text, say.tr("Fill the gap: %s"), gap);
    }
    for (uint8_t i = 0; i < 4; ++i) {
        const GreWord& o = GRE_WORDS[options[i]];
        Quiz::put(q.options[i], kind == GC::Kind::Meaning ? o.meaning : o.word);
    }
    Quiz::answerFirst(q, correct);
    return true;
}

}   // namespace GreWordsQuiz
