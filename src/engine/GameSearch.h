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

/* How the launcher's search finds a game from the letters typed: pure, so
 * test/host/game_search_test.cpp can hold it.
 *
 * A title matches when the letters are found in it, case aside; a match at
 * the start of the title comes before one at the start of a later word,
 * which comes before one inside a word -- "ch" finds Chess before Whack.
 * Nothing typed matches everything, so the list starts as every game. Only
 * ASCII letters are folded; a byte of a translated title is compared as it
 * is, which is all the keypad can type against anyway. */
namespace GameSearch {

constexpr size_t QUERY_MAX = 12;    // letters in the field, without the terminator

enum Rank : uint8_t {
    None = 0,
    Described = 1,  // not in the title: at the start of a word of its description
    Inside = 2,     // inside a word of the title
    WordStart = 3,  // at the start of a word of the title after the first
    TitleStart = 4, // at the start of the title
};

constexpr char folded(char c) {
    return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
}

/** Whether `query` is found in `text` starting at `text`. */
constexpr bool startsWith(const char* text, const char* query) {
    for (; *query != '\0'; ++text, ++query) {
        if (*text == '\0' || folded(*text) != folded(*query)) return false;
    }
    return true;
}

/** How well `title` answers `query`; None if the letters are not in it. */
constexpr Rank rank(const char* title, const char* query) {
    if (title == nullptr || query == nullptr) return None;
    if (query[0] == '\0') return Inside;
    Rank best = None;
    for (const char* at = title; *at != '\0'; ++at) {
        if (!startsWith(at, query)) continue;
        if (at == title) return TitleStart;
        const Rank here = at[-1] == ' ' ? WordStart : Inside;
        if (here > best) best = here;
    }
    return best;
}

/** The better of a title's two answers: as it is drawn and in English. */
constexpr Rank rank(const char* shown, const char* english, const char* query) {
    const Rank a = rank(shown, query);
    const Rank b = rank(english, query);
    return a > b ? a : b;
}

/* True where the letters start a word of a description. Inside a word
 * does not count: one letter would then find every game there is. */
constexpr bool describes(const char* text, const char* query) {
    if (text == nullptr || query == nullptr || query[0] == '\0') return false;
    for (const char* at = text; *at != '\0'; ++at) {
        if ((at == text || at[-1] == ' ') && startsWith(at, query)) return true;
    }
    return false;
}

/* A game's rank by its title, and failing that by what is said about it:
 * `described` is whether describes() found the letters in any of them. */
constexpr Rank rank(const char* shown, const char* english, const char* query, bool described) {
    const Rank title = rank(shown, english, query);
    if (title != None) return title;
    return described ? Described : None;
}

}   // namespace GameSearch
