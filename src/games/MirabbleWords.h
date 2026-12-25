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

/* Mirabble's word list, as the generated table stores it.
 *
 * ENABLE, the public-domain word-game list, two to eight letters: about
 * 80,000 words, front-coded into bits in buckets of WORD_BUCKET (the packing
 * is described in tools/gen_mirabble_words.py, which writes
 * MirabbleWordTable.cpp from tools/third_party/wordlist/). Word `i` of the
 * whole list is shortest first, then alphabetical.
 *
 * Three ways in: isWord() for a lookup, wordAt() for one word by index, and
 * WordCursor for reading the list in order, which is what the computer does
 * -- it never goes back to the index, so a whole pass costs one read of the
 * table.
 *
 * Pure: no Arduino, so test/host/mirabble_rules_test.cpp builds it. */
namespace Mb {

constexpr uint8_t MIN_WORD_LEN = 2;
constexpr uint8_t MAX_WORD_LEN = 8;
constexpr uint8_t WORD_BUCKET = 32;

extern const uint8_t WORD_BITS[];
extern const uint32_t BUCKET_START[];
/** The first bucket of each length; [MAX_WORD_LEN + 1] is one past the last. */
extern const uint16_t FIRST_BUCKET_BY_LEN[MAX_WORD_LEN + 2];
extern const uint16_t WORD_COUNT_BY_LEN[MAX_WORD_LEN + 1];
extern const uint32_t WORD_COUNT;
extern const uint32_t WORD_BIT_COUNT;

/** Is `len` letters at `text`, upper case, a word on the list? */
bool isWord(const char* text, uint8_t len);

/* Word `index` of the whole list copied to `out` (which must hold
 * MAX_WORD_LEN). Returns its length, 0 past the end. */
uint8_t wordAt(uint32_t index, char* out);

/** The list read in order, one word per next(). */
struct WordCursor {
    uint32_t bit;       // where the next word starts in WORD_BITS
    uint16_t inLen;     // the next word's place among the words of its length
    uint8_t len;        // the length being read; 0 once the list is done
    char word[MAX_WORD_LEN];   // the word next() last read, not terminated

    void begin();
    /** Read the next word into `word` and `len`; false past the last. */
    bool next();
};

/* ---- Easy's words ------------------------------------------------------------
 *
 * The words the computer plays at Easy: about a thousand everyday words of up
 * to five letters, every one also on the list above, written by hand in
 * tools/gen_mirabble_easy_words.py (which writes MirabbleEasyWordTable.cpp).
 * One block of letters per length, sorted: word `i` of length `n` is at
 * EASY_WORDS_BY_LEN[n] + i * n. The player is never checked against it. */
constexpr uint8_t EASY_MAX_WORD_LEN = 5;

extern const char* const EASY_WORDS_BY_LEN[EASY_MAX_WORD_LEN + 1];
extern const uint16_t EASY_COUNT_BY_LEN[EASY_MAX_WORD_LEN + 1];
extern const uint16_t EASY_WORD_COUNT;

/** Is `len` letters at `text`, upper case, one of Easy's words? */
bool isEasyWord(const char* text, uint8_t len);
/* Easy's word `index`, shortest first, as a pointer into the table (not
 * terminated); its length in `len`, 0 past the end. */
const char* easyWordAt(uint16_t index, uint8_t& len);

}   // namespace Mb
