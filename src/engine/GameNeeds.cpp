// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "GameNeeds.h"

#include "../hal/PlayAbilities.h"
#include <string.h>

namespace GameNeeds {
namespace {
struct Entry {
    const char* id;
    uint8_t needs;      // required: without these the game is dimmed
    uint8_t nice = 0;   // better with, played without
};
constexpr Entry ENTRIES[] = {
    {"trace", PlayAbilities::DRAWING | PlayAbilities::FAST_SCREEN},
    {"cursive", PlayAbilities::DRAWING | PlayAbilities::FAST_SCREEN},
    /* Traced with a finger, or a dot at a time with OK: it is for the
     * RG40XX V as well, so it does not ask for drawing as Trace does. */
    {"likho", PlayAbilities::FAST_SCREEN},
    {"maze", PlayAbilities::DRAGGING | PlayAbilities::FAST_SCREEN},
    {"whack", PlayAbilities::QUICK_TAPS | PlayAbilities::FAST_SCREEN},
    {"crossword", PlayAbilities::TYPING},
    /* Told apart by colour alone, or timed by the picture changing. Odd One
     * Out is not here on purpose: a card that is odd only by its colour is
     * marked as well where colour cannot be relied on (OddOneCourse.h). */
    {"colormix", PlayAbilities::COLOUR},
    {"shapecolor", PlayAbilities::COLOUR},
    {"flags", PlayAbilities::COLOUR},
    {"stateflags", PlayAbilities::COLOUR},
    {"mosaic", PlayAbilities::COLOUR, PlayAbilities::NEARBY},
    {"ludo", PlayAbilities::COLOUR, PlayAbilities::NEARBY},
    {"cinnamon", PlayAbilities::COLOUR | PlayAbilities::FAST_SCREEN},
    {"piano", PlayAbilities::FAST_SCREEN},
    /* Played against the computer or passing one console; another console
     * in the room is a bonus. A need a game is unsure of belongs here, not
     * above: a wrong entry above hides a game that works. */
    {"chess", 0, PlayAbilities::NEARBY},
    {"go", 0, PlayAbilities::NEARBY},
    {"backgammon", 0, PlayAbilities::NEARBY},
    {"seabattle", 0, PlayAbilities::NEARBY},
    {"mancala", 0, PlayAbilities::NEARBY},
    {"mirabble", 0, PlayAbilities::NEARBY},
    {"micropoly", 0, PlayAbilities::NEARBY},
};
}   // namespace

uint8_t of(const char* gameId) {
    if (gameId == nullptr) return 0;
    for (const Entry& e : ENTRIES) {
        if (strcmp(e.id, gameId) == 0) return e.needs;
    }
    return 0;
}

bool playableWith(const char* gameId, uint8_t gives) {
    const uint8_t needs = of(gameId);
    return (needs & gives) == needs;
}

bool playableHere(const char* gameId) {
    return playableWith(gameId, PlayAbilities::provided());
}

uint8_t niceOf(const char* gameId) {
    if (gameId == nullptr) return 0;
    for (const Entry& e : ENTRIES) {
        if (strcmp(e.id, gameId) == 0) return e.nice;
    }
    return 0;
}

uint8_t missingHere(const char* gameId) {
    return static_cast<uint8_t>(niceOf(gameId) & ~PlayAbilities::provided());
}

uint8_t listedCount() { return static_cast<uint8_t>(sizeof(ENTRIES) / sizeof(ENTRIES[0])); }

const char* listedId(uint8_t index) { return index < listedCount() ? ENTRIES[index].id : nullptr; }

}   // namespace GameNeeds
