// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of how the launcher's search finds a game
// (src/engine/GameSearch.h): what matches, case aside, and which kind of
// match comes first.
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/game_search_test.cpp -o /tmp/game_search && /tmp/game_search

#include <cstdio>
#include <cstdlib>

#include "engine/GameSearch.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using namespace GameSearch;

int main() {
    /* Nothing typed finds everything. */
    CHECK(rank("Chess", "") == Inside);
    CHECK(rank("", "") == Inside);

    /* Case aside, at the start of the title. */
    CHECK(rank("Chess", "ch") == TitleStart);
    CHECK(rank("Chess", "CH") == TitleStart);
    CHECK(rank("chess", "Ch") == TitleStart);
    CHECK(rank("Chess", "Chess") == TitleStart);

    /* At the start of a later word, and inside one. */
    CHECK(rank("Sea Battle", "ba") == WordStart);
    CHECK(rank("Whack", "ch") == None);
    CHECK(rank("Whack", "ac") == Inside);
    CHECK(rank("Tic-Tac-Toe", "tac") == Inside);    // a hyphen is not a space
    CHECK(rank("Word Search", "search") == WordStart);
    /* The best of several places counts. */
    CHECK(rank("Mat Math", "ma") == TitleStart);
    CHECK(rank("Roman Mancala", "man") == WordStart);

    /* Not there, longer than the title, and a space typed. */
    CHECK(rank("Chess", "x") == None);
    CHECK(rank("Go", "Gone") == None);
    CHECK(rank("Sea Battle", "a b") == Inside);
    CHECK(rank("Sea Battle", "sea b") == TitleStart);
    CHECK(rank(nullptr, "a") == None);
    CHECK(rank("Chess", nullptr) == None);

    /* A translated title is found by what is drawn or by its English. */
    CHECK(rank("Ajedrez", "Chess", "ch") == TitleStart);
    CHECK(rank("Ajedrez", "Chess", "aj") == TitleStart);
    CHECK(rank("Ajedrez", "Chess", "dr") == Inside);
    CHECK(rank("Ajedrez", "Chess", "q") == None);
    /* Bytes that are not ASCII letters are compared as they are. */
    CHECK(rank("\xD0\xA8\xD0\xB0\xD1\x85", "Chess", "\xD0\xA8") == TitleStart);

    /* Ranks order the list: start, word, inside, described, none. */
    CHECK(TitleStart > WordStart && WordStart > Inside && Inside > Described && Described > None);

    /* A description is found by the start of a word, and only when the
     * title does not have the letters. */
    CHECK(describes("Times tables.", "tab"));
    CHECK(describes("Times tables.", "TIMES"));
    CHECK(!describes("Times tables.", "able"));
    CHECK(!describes("Times tables.", ""));
    CHECK(!describes(nullptr, "a"));
    CHECK(rank("Multiplication", "Multiplication", "tab", true) == Described);
    CHECK(rank("Multiplication", "Multiplication", "tab", false) == None);
    CHECK(rank("Tables", "Tables", "tab", true) == TitleStart);
    CHECK(rank("Chess", "Chess", "", false) == Inside);

    std::printf("game_search_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
