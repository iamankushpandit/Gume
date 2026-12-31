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

/* The language the screens are in, and the one door to a translated string.
 *
 * English is the language of the source: a string is written in English where
 * it is drawn and looked up through tr(), so a string with no translation
 * comes out in English rather than blank. Never the name a player typed, and
 * never the subject of a game that teaches a language: those are data.
 *
 * The chosen language is a device setting (Board::language()), like the
 * theme; the runtime hands it here at boot and whoever changes it calls
 * both setters, as with Ui::setTheme(). */
namespace Lang {

/* Stored in NVS as a number, so the order is fixed: append, never insert. */
enum class Id : uint8_t { English = 0, Spanish, French, Hindi, Russian, Portuguese, Count };

constexpr uint8_t COUNT = static_cast<uint8_t>(Id::Count);

/** The language's name in English: "Spanish". */
const char* englishName(Id id);

/** The language's name in itself, as the renderer draws it: what a chooser
 *  shows. Every image can draw every name, whatever language it is in. */
const char* ownName(Id id);

/** Whether this image carries the language. A chooser offers only these. */
bool available(Id id);

Id current();

/** Anything this image does not carry leaves the screens in English. */
void setCurrent(Id id);

/** `english` in the current language, or `english` itself. Never null for a
 *  non-null argument, never allocates, and the result lives for ever. It may
 *  be printf()'s format: a translation's placeholders are the English ones,
 *  in the same order (tools/check_lang.py). */
const char* tr(const char* english);

/** tr() for a word that means two things: `context` says which, as in
 *  trc("a button", "Set"). The translations keep the two apart. */
const char* trc(const char* context, const char* english);

/** Marks a string a table holds and tr() is given later, so that the
 *  translations have it. Does nothing: `{Lang::key("Sound"), ...}`. */
constexpr const char* key(const char* english) { return english; }
/** The same for a string trc() is given later, with that context. */
constexpr const char* keyOf(const char*, const char* english) { return english; }

/** What a pure header -- one the host tests build without the tables --
 *  is handed to translate the text it composes: the game passes Lang::tr,
 *  a test leaves it as asIs. Name the parameter `tr`, so that the tools find
 *  the strings it is called on: `void levelLine(..., Lang::Words tr = Lang::asIs)`. */
using Words = const char* (*)(const char*);
inline const char* asIs(const char* english) { return english; }

/** Word `n` of a translated list written as one string of words with spaces
 *  between them, so that a translator sees the months as twelve and not as
 *  "Mar" and "May". Empty past the last. Not word(): the Arduino core has a
 *  macro of that name. */
void nthWord(const char* list, uint8_t n, char* out, size_t size);

/** Rows from one line of text to the next at this panel font: the font's own
 *  height, and more in Hindi, whose vowel signs stand above and below the
 *  line. Wrapped text steps by this and never by a typed-in number. */
int16_t lineHeight(uint8_t font);

/** How far this language's letters stand above a line's cell, and below it,
 *  at a panel font: 0 where they keep inside it. A line drawn at y inks from
 *  y - above() to y + the cell + below(), and paints its ground over all of
 *  it, so two lines closer than that take the tops or the feet off each
 *  other. lineHeight() is the cell and both. */
int16_t above(uint8_t font);
int16_t below(uint8_t font);

/** Whether the current language's text is taller than the font's cell. */
bool tall();

/** Where `title` sorts among the titles in this language, for the launcher's
 *  A to Z: negative when the language sorts as English does. `letter` is the
 *  one it is filed under, as LangText::next() reads it. */
int16_t sortRank(const char* title, uint16_t& letter);

}  // namespace Lang
