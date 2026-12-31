// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "GameSubjects.h"

#include "../ui/Lang.h"

#include <stddef.h>
#include <string.h>

namespace GameSubjects {
namespace {

struct Entry {
    const char* id;
    Subject subject;
};

constexpr Entry ENTRIES[] = {
    {"counting", Subject::Numbers},
    {"fingers", Subject::Numbers},
    {"shapearith", Subject::Numbers},
    {"numberline", Subject::Numbers},
    {"math", Subject::Numbers},
    {"multiply", Subject::Numbers},
    {"pencilmath", Subject::Numbers},
    {"fractions", Subject::Numbers},
    {"percent", Subject::Numbers},
    {"money", Subject::Numbers},
    {"sort", Subject::Numbers},
    {"roman", Subject::Numbers},
    {"time", Subject::Numbers},
    {"calendar", Subject::Numbers},
    {"shapecolor", Subject::Numbers},

    {"trace", Subject::Words},
    {"cursive", Subject::Words},
    {"spanish", Subject::Words},
    {"signs", Subject::Words},
    {"grewords", Subject::Words},
    {"wordsearch", Subject::Words},
    {"crossword", Subject::Words},
    {"likho", Subject::Words},

    {"flags", Subject::World},
    {"states", Subject::World},
    {"stateflags", Subject::World},
    {"statemaps", Subject::World},
    {"space", Subject::World},
    {"botany", Subject::World},
    {"humanbody", Subject::World},
    {"animals", Subject::World},
    {"bodysystems", Subject::World},
    {"elements", Subject::World},
    {"circuits", Subject::World},
    {"colormix", Subject::World},
    {"piano", Subject::World},

    {"mixbag", Subject::Puzzles},
    {"memory", Subject::Puzzles},
    {"cinnamon", Subject::Puzzles},
    {"oddone", Subject::Puzzles},
    {"microku", Subject::Puzzles},
    {"slide", Subject::Puzzles},
    {"maze", Subject::Puzzles},
    {"whack", Subject::Puzzles},
    {"dice", Subject::Puzzles},
    {"coinflip", Subject::Puzzles},

    {"chess", Subject::Boards},
    {"tictactoe", Subject::Boards},
    {"ludo", Subject::Boards},
    {"backgammon", Subject::Boards},
    {"go", Subject::Boards},
    {"mancala", Subject::Boards},
    {"seabattle", Subject::Boards},
    {"mosaic", Subject::Boards},
    {"mirabble", Subject::Boards},
    {"micropoly", Subject::Boards},
};

}   // namespace

const char* name(Subject subject) {
    switch (subject) {
        case Subject::Numbers: return Lang::key("Numbers");
        case Subject::Words:   return Lang::key("Words");
        case Subject::World:   return Lang::key("World and science");
        case Subject::Puzzles: return Lang::key("Puzzles");
        case Subject::Boards:  return Lang::key("Board games");
        case Subject::Count:   break;
    }
    return "";
}

Subject of(const char* gameId) {
    for (const Entry& e : ENTRIES) {
        if (strcmp(e.id, gameId) == 0) return e.subject;
    }
    return Subject::Puzzles;
}

}   // namespace GameSubjects
