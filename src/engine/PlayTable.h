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

/* What each course's levels teach, and where to go from them: written by hand,
 * read by the rules (PlayInsight.h). The levels are the README's and each
 * <Game>Course.h's; what they teach is docs/STANDARDS-ALIGNMENT.md's.
 *
 *   R(game, from, to, "what these levels teach",
 *     before, its level,          smaller steps towards them; the same game
 *                                 only where it has a Practice to do them in
 *     otherwise, Picture|Another, the same thing shown differently
 *     next)                       what comes after, once these are sure
 *
 * Trace, Cursive and Likho are not here: their record is letters finished, which are
 * neither right nor wrong, so nobody is ever stuck in them or sure of them.
 *
 * None is a game with nothing here that would honestly help: the rule then
 * says to play it together. The words are for people: only the test and the
 * list it prints hold them, no console does.
 *
 * test/host/play_insight_test.cpp holds the table to the real games and their
 * real numbers of levels, every level of every course in exactly one row. */

/* The games it names. The first three have a Practice at a level. */
#define PLAY_GAMES(X)                                                                          \
    X(counting) X(fingers) X(math) X(shapearith) X(numberline) X(multiply) X(pencilmath)       \
    X(fractions) X(percent) X(money) X(sort) X(roman) X(time) X(calendar) X(shapecolor)        \
    X(spanish) X(signs) X(grewords) X(wordsearch) X(crossword)             \
    X(flags) X(states) X(stateflags) X(statemaps) X(space) X(botany) X(humanbody) X(animals)   \
    X(bodysystems) X(elements) X(circuits) X(colormix) X(memory) X(cinnamon) X(oddone) X(microku)

#define PLAY_TABLE(R)                                                                          \
    R(counting, 1, 2, "counting up to ten things", None, 0, fingers, Picture, shapearith)      \
    R(counting, 3, 7, "to twenty, tens and ones, counting in steps", counting, 2, fingers, Picture, math) \
    R(fingers, 1, 3, "numbers to ten on hands", None, 0, counting, Another, shapearith)        \
    R(fingers, 4, 6, "how many more make ten", fingers, 3, counting, Another, math)            \
    R(shapearith, 1, 4, "adding and taking away to ten, with things to count", counting, 2, fingers, Picture, math) \
    R(shapearith, 5, 8, "nothing, how many more, past ten", fingers, 5, numberline, Picture, math) \
    R(numberline, 1, 5, "adding and taking away as hops, through ten", counting, 3, shapearith, Picture, math) \
    R(numberline, 6, 9, "hops of ten, the nearest ten, equal hops, below nothing", math, 6, None, Another, multiply) \
    R(math, 1, 5, "adding and taking away to twenty", shapearith, 4, numberline, Picture, pencilmath) \
    R(math, 6, 12, "tens and ones, carrying, borrowing, missing numbers", math, 4, numberline, Picture, multiply) \
    R(multiply, 1, 8, "the tables to twelve", math, 6, numberline, Picture, fractions)         \
    R(multiply, 9, 12, "dividing by the tables", numberline, 8, pencilmath, Another, percent)  \
    R(pencilmath, 1, 7, "sums, borrowing, times and dividing on squared paper", math, 8, None, Another, fractions) \
    R(fractions, 1, 9, "naming, comparing and equal fractions", multiply, 1, percent, Picture, percent) \
    R(fractions, 10, 12, "a fraction of a number, adding fractions", multiply, 9, None, Another, percent) \
    R(percent, 1, 5, "parts of a circle in hundredths", fractions, 3, fractions, Picture, money) \
    R(percent, 6, 10, "a percent of a number", multiply, 9, fractions, Picture, money)         \
    R(money, 1, 4, "what coins and notes are worth together", counting, 7, None, Another, percent) \
    R(money, 5, 8, "change", math, 10, numberline, Picture, percent)                           \
    R(sort, 1, 6, "which whole number is larger", counting, 6, numberline, Picture, roman)     \
    R(sort, 7, 10, "below nothing, decimals and fractions in order", fractions, 8, percent, Picture, percent) \
    R(roman, 1, 8, "the Roman letters and their order", sort, 4, None, Another, pencilmath)    \
    R(time, 1, 5, "the hands of a clock", counting, 7, None, Another, calendar)                \
    R(time, 6, 10, "any minute, 24 hours, how long until", numberline, 5, None, Another, calendar) \
    R(calendar, 1, 5, "days, weeks and months on", counting, 5, None, Another, time)           \
    R(shapecolor, 1, 7, "shapes by their sides and turns", None, 0, oddone, Another, oddone)   \
    R(spanish, 1, 10, "first Spanish words", None, 0, None, Another, signs)                    \
    R(grewords, 1, 6, "hard English words", crossword, 6, crossword, Another, spanish)         \
    R(wordsearch, 1, 8, "seeing how a word is spelled", None, 0, None, Another, crossword)     \
    R(crossword, 1, 8, "spelling a word from what it means", wordsearch, 3, wordsearch, Another, grewords) \
    R(flags, 1, 9, "the flags of the world", None, 0, None, Another, states)                   \
    R(states, 1, 8, "the US states and their capitals", None, 0, statemaps, Picture, stateflags) \
    R(stateflags, 1, 5, "the flags of the US states", states, 1, statemaps, Another, flags)    \
    R(statemaps, 1, 5, "the shapes of the US states", states, 1, states, Another, stateflags)  \
    R(space, 1, 8, "the planets, the air and the stars", None, 0, None, Another, elements)     \
    R(botany, 1, 9, "how a plant is made and lives", None, 0, None, Another, animals)          \
    R(botany, 10, 16, "life cycles, habitats and food chains", None, 0, animals, Another, animals) \
    R(humanbody, 1, 12, "organs, bones and staying healthy", None, 0, None, Another, animals)  \
    R(bodysystems, 1, 12, "how the parts of the body work together", humanbody, 3, humanbody, Another, animals) \
    R(animals, 1, 7, "kinds of animals and their bodies", None, 0, None, Another, humanbody)   \
    R(animals, 8, 14, "habitats, food chains and life cycles", None, 0, botany, Another, botany) \
    R(elements, 1, 9, "the elements and their places", None, 0, None, Another, circuits)       \
    R(circuits, 1, 12, "a loop, parts in a row and side by side", None, 0, None, Another, elements) \
    R(colormix, 1, 6, "what two colours make", None, 0, None, Another, oddone)                 \
    R(memory, 1, 8, "remembering places", None, 0, None, Another, cinnamon)                    \
    R(cinnamon, 1, 6, "remembering an order", None, 0, memory, Another, memory)                \
    R(oddone, 1, 8, "finding the one difference that matters", None, 0, shapecolor, Another, microku)
