// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ui/Lang.h"
#include "ui/LangText.h"

namespace Ui { class Renderer; }
struct Rect;

/* ONE FORM FOR A QUIZ QUESTION, whichever quiz asks it.
 *
 * A quiz that asks a question with four answers has a PROVIDER: what subject
 * it is, how many levels it has, "make a question of this level from this
 * seed" and, where the question needs one, "draw its picture in this box".
 * Mix Bag asks every provider there is and names no quiz; a quiz added
 * tomorrow with a provider is in it by itself.
 *
 * A provider is constants and functions, never a screen: only one game is
 * built at a time (engine/ScreenArena.h), and Mix Bag is that game. What it
 * asks comes from the same functions the quiz's own screen asks -- its pure
 * <Game>Course.h, and <Game>Quiz.h for what used to be in the screen's .cpp
 * -- so there is no second copy of a table, a question or a wrong answer.
 *
 * Which game has which provider is QuizProviders.cpp. Pure C++. */
namespace Quiz {

/* What a question is about: a row of Mix Bag's graph. Kept in a player's
 * practice record by number, so append, never insert. */
enum class Subject : uint8_t { Numbers, Fractions, Time, Words, Places, Living, Science, Count };
constexpr uint8_t SUBJECT_COUNT = static_cast<uint8_t>(Subject::Count);

/** The subject's name in English: draw it through Lang::tr(). */
const char* subjectName(Subject subject);
/** What Mix Bag's practice record calls all of them. In English, for tr(). */
const char* everySubject();

/* Room for a translation: three bytes for each letter of the longest the
 * courses write (Space's TEXT_MAX is 112, its options 24). */
constexpr uint16_t TEXT_SIZE = 340;
constexpr uint8_t SUBJECT_SIZE = 96;
constexpr uint8_t OPTION_SIZE = 76;
constexpr uint8_t FACT_SIZE = 108;

struct Question {
    char text[TEXT_SIZE];           // the question, translated
    char large[SUBJECT_SIZE];       // drawn large under it -- a sum, a word -- or empty
    char options[4][OPTION_SIZE];   // translated; options[0] is the answer, the game shuffles
    char fact[FACT_SIZE];           // ENGLISH, or empty: said after an answer
    uint8_t level;                  // the level it was asked at
    bool pictured;                  // the provider's draw() has a picture for it
    bool wide;                      // a strip under the words, not a square beside them
    /* What that picture needs, in the provider's own meaning. */
    uint8_t kind;
    char code[4];
    uint16_t a, b, c;
    uint32_t places;
};

/* How the words are said. The console passes Lang::tr() and the rest
 * (speech() in QuizProviders.h); a test speaks English. */
struct Speech {
    Lang::Words tr;
    const char* (*colour)(uint8_t swatch);
    const char* (*country)(const char* iso2);   // null for one with no flag
};

struct Provider {
    const char* id;         // the game's own id
    Subject subject;
    uint8_t tracks;         // the game keeps a level for each (Calendar's two)
    uint8_t (*levels)(uint8_t track);
    /* A question of `level` decided by `seed` alone. `q` arrives zeroed.
     * False when what came up cannot be asked with four answers -- a pie to
     * pick, a part to point at -- and ask() draws another. */
    bool (*make)(uint8_t track, uint8_t level, uint32_t seed, Question& q, const Speech& say);
    /* The picture, inside `box` and nowhere else; null for a quiz with none. */
    void (*draw)(Ui::Renderer& tft, const Question& q, const Rect& box);
};

template <uint8_t N>
uint8_t levels(uint8_t) { return N; }

/* ---- for the providers ---- */

/** Another number from the same seed. */
inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/** An item number of a pool, never of an empty one. */
inline uint16_t pick(uint32_t& s, uint16_t pool) { return static_cast<uint16_t>(stir(s) % (pool ? pool : 1)); }

template <size_t N>
void put(char (&out)[N], const char* text) {
    LangText::copy(out, N, text ? text : "");
}

/** printf into `out` through a line of its own, so that a translation too
 *  long is cut between letters. The format is often a translation. */
template <size_t N>
void putf(char (&out)[N], const char* format, ...) {
    char line[TEXT_SIZE];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    LangText::copy(out, N, line);
}

/** options[correct] moved to options[0], where the answer is kept. */
inline void answerFirst(Question& q, uint8_t correct) {
    if (correct == 0 || correct > 3) return;
    char t[OPTION_SIZE];
    memcpy(t, q.options[0], OPTION_SIZE);
    memcpy(q.options[0], q.options[correct], OPTION_SIZE);
    memcpy(q.options[correct], t, OPTION_SIZE);
}

/** A course question whose four options are numbers. */
template <typename C>
bool numbers(const C& c, Question& q) {
    for (uint8_t i = 0; i < 4; ++i) putf(q.options[i], "%d", static_cast<int>(c.options[i]));
    answerFirst(q, c.correct);
    return true;
}

/** Space, Animals, Botany and Human Body: the text already said, the options
 *  and the fact in English, options[0] the answer. */
template <typename C>
bool words(const C& c, Question& q, const Speech& say) {
    put(q.text, c.text);
    for (uint8_t i = 0; i < 4; ++i) put(q.options[i], say.tr(c.options[i]));
    put(q.fact, c.fact);
    return true;
}

/* A question from `p` at `level` (0, a player who has never opened the quiz,
 * is its first), decided by `seed` alone, so the same one can be made again
 * in another language or when a missed one comes back. A level with nothing
 * that can be asked here is asked from the nearest easier one that has, then
 * from the nearest harder. */
inline bool ask(const Provider& p, uint8_t track, uint8_t level, uint32_t seed, Question& q, const Speech& say) {
    if (track >= p.tracks) track = 0;
    const uint8_t top = p.levels(track);
    if (level == 0) level = 1;
    if (level > top) level = top;
    uint32_t s = seed ^ 0x9E3779B9UL;
    if (s == 0) s = 1;
    for (uint8_t i = 0; i < top; ++i) {
        const uint8_t at = static_cast<uint8_t>(i < level ? level - i : i + 1);
        for (uint8_t tries = 0; tries < 24; ++tries) {
            memset(&q, 0, sizeof(q));
            if (p.make(track, at, stir(s), q, say)) {
                q.level = at;
                return true;
            }
        }
    }
    return false;
}

}   // namespace Quiz
