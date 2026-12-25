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
 * The firmware's text as UTF-8, for a phone.
 *
 * Lang::tr() hands back text in the firmware's own encoding (ui/LangText.h):
 * UTF-8, plus the current language's one-byte page, plus Hindi as the row of
 * shapes it is drawn with, shaped when the tables were made. The television
 * draws that as it is. A phone's browser wants UTF-8 and shapes Hindi itself,
 * so the group games send what they say through here (HostParty::jsonText).
 *
 * The page is read back into the characters it stands for. A run of Hindi
 * shapes is looked up whole in a table tools/gen_lang.py writes beside the
 * host's glyphs: every Hindi word the translations use, as its shapes and as
 * the UTF-8 it was shaped from -- some 4,700 words, where a second copy of
 * every translation in UTF-8 would be over a megabyte. Two words run
 * together (a format put one straight after another) are found as the
 * longest word that starts the run, then the next.
 *
 * Text that is already UTF-8 -- a player's name, an English literal, a "x"
 * sign -- comes back unchanged. Linux and Android only: the boards have no
 * phones. test/host/party_lang_test.cpp reads every translation back.
 */

#include <cstdint>
#include <string>

namespace HostLangUtf8 {

/* `text`, in the encoding of the language that is current, as UTF-8. */
std::string of(const char* text);
inline std::string of(const std::string& text) { return of(text.c_str()); }

}   // namespace HostLangUtf8

/* Written by tools/gen_lang.py into host/src/HostLangGlyphs.cpp: word i is
 * HOST_LANG_WORD_SHAPES[SHAPES_AT[i] .. SHAPES_AT[i+1]) (private numbers,
 * sorted) and HOST_LANG_WORD_TEXT[TEXT_AT[i] .. TEXT_AT[i+1]). */
extern const uint32_t HOST_LANG_WORD_COUNT;
extern const uint32_t HOST_LANG_WORD_SHAPES_AT[];
extern const uint16_t HOST_LANG_WORD_SHAPES[];
extern const uint32_t HOST_LANG_WORD_TEXT_AT[];
extern const char HOST_LANG_WORD_TEXT[];
