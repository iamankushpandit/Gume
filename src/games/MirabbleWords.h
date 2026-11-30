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
 * One block of upper-case letters per word length, each block sorted, so
 * word `i` of length `n` starts at WORDS_BY_LEN[n] + i * n and a lookup is a
 * binary search with a fixed stride: no pointers, no index, nothing at run
 * time. The list itself is written by hand in tools/gen_mirabble_words.py;
 * regenerate rather than edit MirabbleWordTable.cpp.
 *
 * Pure: no Arduino, so test/host/mirabble_rules_test.cpp builds it. */
namespace Mb {

constexpr uint8_t MIN_WORD_LEN = 2;
constexpr uint8_t MAX_WORD_LEN = 8;

extern const char* const WORDS_BY_LEN[MAX_WORD_LEN + 1];
extern const uint16_t WORD_COUNT_BY_LEN[MAX_WORD_LEN + 1];
extern const uint16_t WORD_COUNT;

/** Is `len` letters at `text`, upper case, a word on the list? */
bool isWord(const char* text, uint8_t len);

/* Word `index` of the whole list, shortest first, copied to `out` (which must
 * hold MAX_WORD_LEN). Returns its length, 0 past the end. */
uint8_t wordAt(uint16_t index, char* out);

}   // namespace Mb
