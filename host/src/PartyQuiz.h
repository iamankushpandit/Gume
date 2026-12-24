// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The quizzes group play borrows from the console's own games, and the one
 * shape every one of them is asked in.
 *
 * Each four-answer quiz in src/games/ keeps its questions in a pure
 * <Game>Course.h: levels, a question, the right answer and the wrong ones a
 * player would really give. The group quiz (HostPartyQuiz.cpp) asks those
 * same questions with the question on the television and the answers on
 * every phone. It knows nothing about any one course: an adapter turns a
 * course's question into a PartyQuiz::Question, and adding a quiz is one
 * adapter and one line in a table (PartyQuizzes.cpp; the three that need
 * map-n-flag's pictures are in PartyQuizMaps.cpp).
 *
 * Rules an adapter keeps:
 *  - **The course decides the question.** An adapter copies what the course
 *    made; it never writes its own wrong answers, so a group plays exactly
 *    the questions a player meets alone.
 *  - **options[0] is the answer.** The game shuffles them.
 *  - **A question that needs what the stage cannot show is refused**
 *    (make() returns false and another is drawn): a pie to pick from, a body
 *    with a part lit, a plant with an arrow, a circle to shade.
 *  - **Words are composed through `tr`.** make() is handed the translation
 *    (Lang::tr for the screen, Lang::asIs for bookkeeping) and passes it to
 *    the course, whose functions already take one; the adapter's own
 *    sentences go through it too. What a course keeps in English and its
 *    game translates as it draws (Space's options, a country's name), the
 *    adapter translates as it copies. What the game never translates -- the
 *    Spanish being taught, a GRE word, a state's name -- stays as it is.
 *  - **Text is in the firmware's encoding** (UTF-8 plus Lang's private
 *    forms) and is cut only by LangText::copy(), never at a byte count.
 *    jsonText() turns it into UTF-8 for the phones; the stage draws it whole.
 *
 * Pure C++ with no screen and no sockets: test/host/party_quiz_test.cpp asks
 * every level of every text quiz.
 */

#include "ui/Lang.h"

#include <cstdint>

namespace PartyQuiz {

/* Room for a translation: a letter may take three bytes (Hindi), so each is
 * about three times what the longest English needs. */
constexpr int TEXT_MAX = 400;
constexpr int SUBJECT_MAX = 96;
constexpr int OPTION_MAX = 96;

/* What the television draws above the answers, besides words. */
enum class Picture : uint8_t {
    None,
    Flag,       // code: a country's ISO 3166 alpha-2
    StateFlag,  // code: a US state's postal code
    StateMap,   // code: the same
    Clock,      // a: minutes past twelve, 0..719; b: 1 for a mark every minute
    Pie,        // a of b shaded
    TwoPies,    // a/b on the left, c/d on the right, each labelled
};

struct Question {
    char text[TEXT_MAX];        // the line that asks: "Which country's flag is this?"
    char subject[SUBJECT_MAX];  // drawn large, or empty: "7 x 8 = ?", "el perro"
    char options[4][OPTION_MAX];
    uint8_t count;              // 2, 3 or 4 options
    Picture picture;
    char code[4];
    uint16_t a, b, c, d;
};

inline void clear(Question& q) { q = Question{}; }

/* One course, as group play asks it. */
struct Source {
    const char* id;      // the game's own id: "flags", "space"
    const char* title;   // as the launcher names the game, in English (Lang::key)
    uint8_t levels;
    const char* (*levelName)(uint8_t level);   // 1..levels, in English
    /* A question of `level`, drawn from `seed`, its words through `tr`. The
     * same level and seed make the same question whatever `tr` is, so it can
     * be made again in another language. False when the seed gave a
     * question this stage cannot ask: draw again with another. */
    bool (*make)(uint8_t level, uint32_t seed, Question& q, Lang::Words tr);
};

/* The quizzes asked in words, sums and clocks (PartyQuizzes.cpp). */
const Source* textSources(int& count);
/* The ones asked with a flag or a state's outline (PartyQuizMaps.cpp). */
const Source* pictureSources(int& count);

}   // namespace PartyQuiz
