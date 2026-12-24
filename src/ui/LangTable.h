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

/* What tools/gen_lang.py writes for the firmware to read: the translations
 * (LangStrings.cpp) and the glyphs the panel's own fonts lack
 * (LangGlyphs.cpp). Only Lang.cpp, LangText.cpp and LangFont.cpp read these;
 * everything else goes through Lang::tr() and the renderer. */

/* ---- strings ---------------------------------------------------------
 *
 * One sorted list of English strings' hashes serves every language, and each
 * language's pool holds its strings in that order, end to end. Every
 * LANG_BLOCK-th one's offset is kept, so finding a string is a binary search
 * and at most LANG_BLOCK - 1 strings stepped over: six bytes of overhead a
 * string, whatever it is translated into. An empty string is one whose
 * translation is the English. */
constexpr uint8_t LANG_BLOCK = 8;

struct LangStrings {
    const char* pool;
    const uint32_t* blocks;   // where every LANG_BLOCK-th string starts in `pool`
    const uint16_t* page;     // the one-byte codes, LangText::PAGE_CODES of them
    bool tall;                // Devanagari: taller than the line it is drawn on
};

extern const uint16_t LANG_STRING_COUNT;
extern const uint32_t LANG_HASHES[];
/* In Lang::Id order without English, which is the source. */
extern const LangStrings LANG_STRINGS[];
/* "Hindi" in Hindi, for a chooser shown in any language. */
extern const char LANG_HINDI_NAME[];

/* ---- glyphs ---------------------------------------------------------- */

constexpr uint8_t LANG_GLUE_BEFORE = 1;   // drawn with the character before it
constexpr uint8_t LANG_GLUE_AFTER = 2;    // ... with the one after
extern const uint16_t LANG_PRIVATE_COUNT;
extern const uint8_t LANG_PRIVATE_GLUE[];

/* One character at one size. Its ink is `w` x `h` bits, rows end to end and
 * the first in the high bit, its top-left `x` right of the pen and `top` rows
 * below the top of the line's cell. With `w` 0 and `alias` set it is a
 * Cyrillic letter that looks like a Latin one, drawn in the panel's font. */
struct LangGlyph {
    uint16_t bits;      // offset into LANG_GLYPH_BITS
    uint8_t w, h;
    int8_t x, top;
    uint8_t advance;
    char alias;
};

/* The panel fonts in use are 1, 2 and 4: 0, 1 and 2 here. Each size has the
 * LANG_CODE_COUNT Unicode characters in LANG_CODES' order, then the
 * LANG_PRIVATE_COUNT private ones in theirs. */
constexpr uint8_t LANG_FONTS = 3;
extern const uint16_t LANG_CODE_COUNT;
extern const uint16_t LANG_CODES[];   // sorted
extern const LangGlyph* const LANG_GLYPHS[LANG_FONTS];
extern const uint8_t LANG_GLYPH_BITS[];
/* Rows a tall language inks above and below each font's cell. */
extern const uint8_t LANG_TALL_ABOVE[LANG_FONTS];
extern const uint8_t LANG_TALL_BELOW[LANG_FONTS];
