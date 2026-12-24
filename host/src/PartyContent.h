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
 * What party mode's games ask about: places for the pin drop, things to
 * draw, questions to bluff, words to spell, things to compare in Which is
 * more?, and the lists Name one checks answers against. Plain tables, in
 * PartyContent.cpp, chosen for a room of young players and grown-ups
 * together. A bluff question's answer is a fact that can be checked in any
 * encyclopaedia; popular "facts" that turn out to be disputed are left out,
 * since the game tells the room the answer is true.
 *
 * The pin drop also asks about countries, from the world map itself
 * (PartyWorldMap.h), so the places here are the landmarks a country's name
 * cannot stand for.
 *
 * A Which is more? figure is a round, widely published value. Two are only
 * ever compared when one is at least half as much again as the other
 * (PartyRules::fairPair), so the answer the room is told stays true however
 * the figure is rounded, and the television shows them as "about".
 *
 * Which of these words are translated, and which stay English:
 *  - A place's name and a Which is more? thing's name are shown in the
 *    console's language. They are English here, marked with Lang::key() so
 *    the translations have them, and the game translates each with
 *    Lang::tr() as it shows it. The question a measure asks and the figure
 *    with its unit are Which is more?'s own sentences (HostPartyMore.cpp).
 *  - How Name one asks for a list is a whole sentence with the letter at
 *    %s, translated the same way. The answers it accepts stay English: a
 *    phone types them and they are checked against these lists.
 *  - The words to draw, the bluff questions and answers, and the spelling
 *    words and sentences stay English, because they are what is drawn,
 *    typed and spelt; those games say so in the lobby (englishWords()).
 */

#include <cstdint>

namespace PartyContent {

struct Place { const char* name; float lat, lon; };
struct Bluff { const char* question; const char* answer; };
struct Spell { const char* word; const char* sentence; };   // the sentence has ___ for the word

extern const Place PLACES[];
extern const int PLACE_COUNT;
extern const char* const DRAW_WORDS[];
extern const int DRAW_WORD_COUNT;
extern const Bluff BLUFFS[];
extern const int BLUFF_COUNT;
extern const Spell SPELLS[];
extern const int SPELL_COUNT;

/* Which is more?: what is measured. The game says the question it asks and
 * the unit its figures are shown in. */
enum class Measure : uint8_t { Height, Weight, Speed, River, People };
struct Fact { const char* name; Measure measure; double value; };   // metres, kg, km/h, km, people
extern const Fact FACTS[];
extern const int FACT_COUNT;

/* Name one: a category, how it is asked for -- one sentence, with %s where
 * the letter goes ("An animal beginning with %s"), English to be passed
 * through Lang::tr() -- and the answers it accepts, in English. */
struct NameList { const char* id; const char* prompt; const char* const* names; int count; };
extern const NameList NAME_LISTS[];
extern const int NAME_LIST_COUNT;

}   // namespace PartyContent
