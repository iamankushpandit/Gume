// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

/* How translated text is written down, and the one reader of it.
 *
 * Every string the screens hold is valid UTF-8 plus two private forms, both
 * made of bytes UTF-8 can never begin a character with, so no file name,
 * network name or English literal is ever mistaken for one:
 *
 *   80..BF            one byte: entry 0..63 of the current language's page
 *                     (LangText::setPage) -- Russian's letters, Spanish's
 *                     accents, the Hindi glyphs drawn most often.
 *   F8..FF 80..BF     two bytes: private glyph 0..511, the same in every
 *                     language. Devanagari is shaped when the firmware is
 *                     built (tools/gen_lang.py), and these are the shapes.
 *
 * That is what lets Hindi run on a board with no shaper, and what keeps a
 * Russian sentence at a byte a letter, so it costs the flash and fits the
 * fixed buffers an English one does. snprintf() copies it like any text.
 *
 * What it costs is that a byte in the middle of a string says nothing on its
 * own. NEVER cut such a string at a byte count or step back through it: use
 * safeLength() and copy(), which read from the front and end between
 * characters -- and between a Hindi letter and the vowel sign that is drawn
 * before, above or below it.
 *
 * Pure C++; test/host/lang_text_test.cpp. */
namespace LangText {

/** next() answers a private glyph n as PRIVATE + n; everything else is the
 *  Unicode code point. The private-use area, so the two never meet. */
constexpr uint16_t PRIVATE = 0xE000;
constexpr uint16_t PRIVATE_MAX = 512;
/** Not PAGE_SIZE: 32-bit Android defines that as a macro. */
constexpr uint8_t PAGE_CODES = 64;

/** The current language's one-byte codes: PAGE_CODES entries, or null for a
 *  language with none (English). Lang::setCurrent() sets it. */
void setPage(const uint16_t* page);

/** Reads one character and moves `s` past it. 0 for a byte that begins
 *  nothing -- a character cut short by a full buffer -- which draws nothing. */
uint16_t next(const char*& s);

/** Whether every byte is ASCII: the panel driver can draw it unaided. */
bool plain(const char* s);

/** The most bytes of `s`, at most `maxBytes`, that end between characters. */
size_t safeLength(const char* s, size_t maxBytes);

/** strlcpy() that ends between characters. Always terminated. */
void copy(char* dst, size_t size, const char* src);

/** Writes `code` as next() reads it, terminated: at most 4 bytes. */
void encode(uint16_t code, char out[4]);

}  // namespace LangText
