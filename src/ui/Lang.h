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
enum class Id : uint8_t { English = 0, Spanish, French, Hindi, Russian, Count };

constexpr uint8_t COUNT = static_cast<uint8_t>(Id::Count);

/** The language's name in English: "Spanish". */
const char* englishName(Id id);

/** The language's name in itself, UTF-8: what a chooser shows. */
const char* ownName(Id id);

/** Whether this image carries the language. A chooser offers only these. */
bool available(Id id);

Id current();

/** Anything this image does not carry leaves the screens in English. */
void setCurrent(Id id);

/** `english` in the current language, or `english` itself. Never null for a
 *  non-null argument, never allocates, and the result lives for ever. */
const char* tr(const char* english);

}  // namespace Lang
