// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ui/Lang.h"

/* WHAT SPANISH TEACHES, LEVEL BY LEVEL.
 *
 * The first words of Spanish a young player meets at school, one topic a
 * level: hello and goodbye; the numbers to ten; colors; animals; family;
 * food; the body; school and home; the days of the week; and last all of
 * them mixed. Every word is asked both ways round -- the Spanish, pick what
 * it means; the English, pick the Spanish -- because recognising a word and
 * finding it are two different things, and the second is the one that
 * lets a player say something.
 *
 * The wrong options are the other words of the same topic, never noise from
 * elsewhere: "el gato" against "el perro" is the confusion a beginner has,
 * "el gato" against "martes" is not. The nouns carry their article, el or
 * la, because the article is part of the word in Spanish and learning
 * "perro" alone is learning it twice.
 *
 * The panel's fonts are ASCII, and Spanish is not, so every string here is
 * UTF-8 and `fold()` turns it into the ASCII letters plus a list of marks --
 * an acute, a tilde, a diaeresis -- which the game draws above the letter.
 * test/host/spanish_course_test.cpp checks every word folds with nothing
 * left over, fits its button and its panel, and that no question offers the
 * same answer twice.
 *
 * Pure C++, no Arduino. Randomness comes in as a number. */
namespace SpanishCourse {

constexpr uint8_t LEVEL_COUNT = 10;

/* In English, and translated as they are drawn: the explanations are the
 * player's language, the Spanish words in them are the lesson and stay. */
struct Topic {
    const char* name;   // the level's name, as the strip announces it
    const char* tip;    // one line shown under every answer at this level
};

constexpr Topic TOPICS[LEVEL_COUNT] = {
    {Lang::key("Hello and goodbye"), Lang::key("The h in hola is silent: say OH-la.")},
    {Lang::key("Numbers to ten"), Lang::key("Count on your fingers: uno, dos, tres...")},
    {Lang::key("Colors"), Lang::key("A color comes after the thing: el gato negro.")},
    {Lang::key("Animals"), Lang::key("El and la both mean the. Learn them together.")},
    {Lang::key("Family"), Lang::key("Most words ending in -a take la: la hermana.")},
    {Lang::key("Food"), Lang::key("Ask nicely: agua, por favor.")},
    {Lang::key("My body"), Lang::key("More than one? Add -s: los ojos, two eyes.")},
    {Lang::key("School and home"), Lang::key("Mi casa means my house.")},
    {Lang::key("Days of the week"), Lang::key("Spanish days start with a small letter.")},
    {Lang::key("Mix it up"), nullptr},   // each word keeps its own topic's tip
};

inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
inline const char* levelName(uint8_t level) { return TOPICS[clampLevel(level) - 1].name; }

/* The English is under 30 bytes; a translation may take three times that. */
constexpr uint8_t LEVEL_LINE_MAX = 90;
inline int levelLine(uint8_t level, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    return snprintf(out, len, tr("Level %u: %s"), static_cast<unsigned>(clampLevel(level)),
                    tr(levelName(level)));
}

/* One word. `topic` is the level (1..9) that teaches it. */
struct Word {
    uint8_t topic;
    const char* es;   // UTF-8
    const char* en;
};

inline constexpr Word WORDS[] = {
    // ---- 1. Hello and goodbye ----
    {1, "hola", "hello"},
    {1, "adiós", "goodbye"},
    {1, "gracias", "thank you"},
    {1, "por favor", "please"},
    {1, "sí", "yes"},
    {1, "buenos días", "good morning"},
    {1, "buenas noches", "good night"},
    {1, "de nada", "you're welcome"},
    {1, "hasta luego", "see you later"},
    // ---- 2. Numbers to ten ----
    {2, "uno", "one"},
    {2, "dos", "two"},
    {2, "tres", "three"},
    {2, "cuatro", "four"},
    {2, "cinco", "five"},
    {2, "seis", "six"},
    {2, "siete", "seven"},
    {2, "ocho", "eight"},
    {2, "nueve", "nine"},
    {2, "diez", "ten"},
    // ---- 3. Colors ----
    {3, "rojo", "red"},
    {3, "azul", "blue"},
    {3, "verde", "green"},
    {3, "amarillo", "yellow"},
    {3, "blanco", "white"},
    {3, "negro", "black"},
    {3, "rosa", "pink"},
    {3, "morado", "purple"},
    {3, "naranja", "orange"},
    {3, "marrón", "brown"},
    {3, "gris", "gray"},
    // ---- 4. Animals ----
    {4, "el perro", "the dog"},
    {4, "el gato", "the cat"},
    {4, "el pájaro", "the bird"},
    {4, "el pez", "the fish"},
    {4, "la vaca", "the cow"},
    {4, "el caballo", "the horse"},
    {4, "el cerdo", "the pig"},
    {4, "el ratón", "the mouse"},
    {4, "el oso", "the bear"},
    {4, "el conejo", "the rabbit"},
    {4, "el pato", "the duck"},
    {4, "el león", "the lion"},
    // ---- 5. Family ----
    {5, "la madre", "the mother"},
    {5, "el padre", "the father"},
    {5, "el hermano", "the brother"},
    {5, "la hermana", "the sister"},
    {5, "la abuela", "the grandma"},
    {5, "el abuelo", "the grandpa"},
    {5, "el bebé", "the baby"},
    {5, "el tío", "the uncle"},
    {5, "la tía", "the aunt"},
    {5, "la familia", "the family"},
    // ---- 6. Food ----
    {6, "la manzana", "the apple"},
    {6, "el pan", "the bread"},
    {6, "la leche", "the milk"},
    {6, "el agua", "the water"},
    {6, "el queso", "the cheese"},
    {6, "el huevo", "the egg"},
    {6, "el arroz", "the rice"},
    {6, "el plátano", "the banana"},
    {6, "el jugo", "the juice"},
    {6, "el pollo", "the chicken"},
    // ---- 7. My body ----
    {7, "la cabeza", "the head"},
    {7, "la mano", "the hand"},
    {7, "el pie", "the foot"},
    {7, "el ojo", "the eye"},
    {7, "la boca", "the mouth"},
    {7, "la nariz", "the nose"},
    {7, "la oreja", "the ear"},
    {7, "el pelo", "the hair"},
    {7, "el brazo", "the arm"},
    {7, "la pierna", "the leg"},
    // ---- 8. School and home ----
    {8, "el libro", "the book"},
    {8, "el lápiz", "the pencil"},
    {8, "la mesa", "the table"},
    {8, "la silla", "the chair"},
    {8, "la casa", "the house"},
    {8, "la escuela", "the school"},
    {8, "la puerta", "the door"},
    {8, "la ventana", "the window"},
    {8, "la cama", "the bed"},
    {8, "el maestro", "the teacher"},
    // ---- 9. Days of the week ----
    {9, "lunes", "Monday"},
    {9, "martes", "Tuesday"},
    {9, "miércoles", "Wednesday"},
    {9, "jueves", "Thursday"},
    {9, "viernes", "Friday"},
    {9, "sábado", "Saturday"},
    {9, "domingo", "Sunday"},
    {9, "hoy", "today"},
    {9, "mañana", "tomorrow"},
};

constexpr uint16_t WORD_COUNT = sizeof(WORDS) / sizeof(WORDS[0]);

/* The words a level asks about: one topic, or every word on the last. */
inline bool inLevel(uint8_t level, uint16_t word) {
    level = clampLevel(level);
    return level == LEVEL_COUNT || WORDS[word].topic == level;
}

inline uint16_t wordCount(uint8_t level) {
    uint16_t n = 0;
    for (uint16_t w = 0; w < WORD_COUNT; ++w) n += inLevel(level, w) ? 1 : 0;
    return n;
}

/* Every word, asked both ways round. */
inline uint16_t poolSize(uint8_t level) { return static_cast<uint16_t>(wordCount(level) * 2); }

/* The `n`th word of `level`. */
inline uint16_t nthWord(uint8_t level, uint16_t n) {
    for (uint16_t w = 0; w < WORD_COUNT; ++w) {
        if (!inLevel(level, w)) continue;
        if (n == 0) return w;
        --n;
    }
    return 0;
}

/* A word's tip: its own topic's, so the mixed level still teaches. */
inline const char* tipFor(uint16_t word) { return TOPICS[WORDS[word].topic - 1].tip; }

/* -------- What the panel can draw: ASCII, and marks above letters -------- */

enum class Mark : uint8_t { Acute, Tilde, Diaeresis };

constexpr uint8_t FOLD_MAX = 32;
constexpr uint8_t MARK_MAX = 4;

struct Folded {
    char text[FOLD_MAX];     // ASCII
    uint8_t at[MARK_MAX];    // index into text of the marked letter
    Mark mark[MARK_MAX];
    uint8_t marks;
    bool clean;              // false if anything could not be folded
};

/* UTF-8 to ASCII plus marks. Only the lower-case letters Spanish uses are
 * known; anything else becomes '?' and `clean` goes false, which the host
 * test refuses -- so a word typed with a capital accented letter or an
 * inverted question mark cannot reach the panel as a mystery glyph. */
inline void fold(const char* utf8, Folded& out) {
    out.marks = 0;
    out.clean = true;
    uint8_t n = 0;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(utf8);
         *p != 0 && n + 1 < FOLD_MAX; ++p) {
        if (*p < 0x80) {
            out.text[n++] = static_cast<char>(*p);
            continue;
        }
        char base = '?';
        Mark m = Mark::Acute;
        if (*p == 0xC3 && p[1] != 0) {
            switch (p[1]) {
                case 0xA1: base = 'a'; break;
                case 0xA9: base = 'e'; break;
                case 0xAD: base = 'i'; break;
                case 0xB3: base = 'o'; break;
                case 0xBA: base = 'u'; break;
                case 0xB1: base = 'n'; m = Mark::Tilde; break;
                case 0xBC: base = 'u'; m = Mark::Diaeresis; break;
                default: break;
            }
            ++p;
        } else {
            while ((p[1] & 0xC0) == 0x80) ++p;   // skip the rest of the sequence
        }
        if (base == '?') {
            out.clean = false;
        } else if (out.marks < MARK_MAX) {
            out.at[out.marks] = n;
            out.mark[out.marks] = m;
            ++out.marks;
        } else {
            out.clean = false;
        }
        out.text[n++] = base;
    }
    out.text[n] = '\0';
}

/* -------- A question -------- */

enum class Ask : uint8_t {
    Meaning,   // the Spanish; pick what it means
    Say,       // the English; pick the Spanish
};

struct Question {
    uint16_t word;
    Ask ask;
    uint16_t options[4];   // word indices
    uint8_t correct;       // which of the four is `word`
};

inline const char* prompt(Ask ask, Lang::Words tr = Lang::asIs) {
    return ask == Ask::Meaning ? tr("What does this mean?") : tr("Say it in Spanish:");
}

/* What the panel shows, and what each button shows. */
inline const char* subject(const Question& q) {
    return q.ask == Ask::Meaning ? WORDS[q.word].es : WORDS[q.word].en;
}
inline const char* optionText(const Question& q, uint8_t i) {
    return q.ask == Ask::Meaning ? WORDS[q.options[i]].en : WORDS[q.options[i]].es;
}

namespace detail {
inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}
/* A seed scrambled before use: xorshift's first draw from a seed with
 * structure in it leans to some buttons, which the test measured. */
inline uint32_t scramble(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x == 0 ? 0x5EA7C0DEu : x;
}
}  // namespace detail

/* Question `item` of `level` (item < poolSize(level)): even items ask the
 * meaning, odd ones ask for the Spanish. The three wrong options are other
 * words of the answer's own topic, and the answer goes on a random button. */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q) {
    level = clampLevel(level);
    uint32_t s = detail::scramble(seed);
    q.word = nthWord(level, static_cast<uint16_t>(item / 2));
    q.ask = (item % 2 == 0) ? Ask::Meaning : Ask::Say;
    q.correct = static_cast<uint8_t>((detail::stir(s) >> 8) % 4);

    const uint8_t topic = WORDS[q.word].topic;
    uint16_t sameTopic = 0;
    for (uint16_t w = 0; w < WORD_COUNT; ++w) sameTopic += WORDS[w].topic == topic ? 1 : 0;

    for (uint8_t i = 0; i < 4; ++i) q.options[i] = q.word;
    for (uint8_t i = 0; i < 4; ++i) {
        if (i == q.correct) continue;
        for (uint8_t tries = 0; tries < 200; ++tries) {
            /* A random word of the topic: the n'th of `sameTopic`. */
            uint16_t n = static_cast<uint16_t>(detail::stir(s) % sameTopic);
            uint16_t c = 0;
            for (uint16_t w = 0; w < WORD_COUNT; ++w) {
                if (WORDS[w].topic != topic) continue;
                if (n == 0) { c = w; break; }
                --n;
            }
            if (c == q.word) continue;
            bool taken = false;
            for (uint8_t j = 0; j < 4; ++j) taken = taken || (j != i && q.options[j] == c);
            if (taken) continue;
            q.options[i] = c;
            break;
        }
    }
}

/* The line under an answer: the pair, so a wrong answer still teaches it. */
inline int pairLine(uint16_t word, char* out, size_t len) {
    return snprintf(out, len, "%s = %s", WORDS[word].es, WORDS[word].en);
}

}  // namespace SpanishCourse
