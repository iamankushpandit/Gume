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

#include "hal/PlayAbilities.h"
#include "ui/Lang.h"

/* What the Compatibility screen says, worked out with no screen: the words
 * for each thing a game can need, and the kinds of console that give them.
 * Pure, so test/host/compatibility_test.cpp can hold it.
 *
 * The words are English; the screen translates them as it draws them. A
 * platform is named as a kind of console a person can own, never as a
 * build: "A touchscreen console" is every ESP32 board there is. */
namespace Compatibility {

struct Need {
    uint8_t bit;            // one of PlayAbilities' bits
    const char* label;      // what the game needs, as the row's words
};

/* In the order the rows are drawn: what the hands do, then what the panel
 * shows. One entry per bit of PlayAbilities::ALL. */
constexpr Need NEEDS[] = {
    {PlayAbilities::DRAWING, Lang::key("Drawing with a finger")},
    {PlayAbilities::DRAGGING, Lang::key("Dragging with a finger")},
    {PlayAbilities::QUICK_TAPS, Lang::key("Quick taps on the screen")},
    {PlayAbilities::TYPING, Lang::key("A keyboard to type on")},
    {PlayAbilities::COLOUR, Lang::key("A colour screen")},
    {PlayAbilities::FAST_SCREEN, Lang::key("A fast screen")},
    {PlayAbilities::NEARBY, Lang::key("Other consoles nearby")},
};
constexpr size_t NEED_COUNT = sizeof(NEEDS) / sizeof(NEEDS[0]);
static_assert(NEED_COUNT == PlayAbilities::COUNT, "a row for every ability, and no more");

struct Platform {
    const char* name;
    uint8_t gives;
};

/* The kinds of console Braino is published for, and what each one's own
 * controls and panel give. The Linux consoles' answers are their profiles'
 * (the `plays` key of each file in host/consoles/) with the panel's two added, as
 * HostPlayAbilities.cpp adds them; compatibility_test reads those files and
 * fails if a row here has drifted from them. */
constexpr Platform PLATFORMS[] = {
    {Lang::key("A touchscreen console"), PlayAbilities::ALL},
    {Lang::key("A Raspberry Pi with a phone"),
     PlayAbilities::DRAWING | PlayAbilities::TYPING | PlayAbilities::PANEL | PlayAbilities::EXTRAS},
    {Lang::key("An Anbernic RG40XX V"), PlayAbilities::PANEL | PlayAbilities::EXTRAS},
};
constexpr size_t PLATFORM_COUNT = sizeof(PLATFORMS) / sizeof(PLATFORMS[0]);

/** Whether a console giving `gives` plays a game needing `needs`. */
constexpr bool plays(uint8_t gives, uint8_t needs) { return (needs & gives) == needs; }

/** How many of a game's needs there are: the rows the screen draws. */
constexpr uint8_t needCount(uint8_t needs) {
    uint8_t n = 0;
    for (size_t i = 0; i < NEED_COUNT; ++i) {
        if (needs & NEEDS[i].bit) ++n;
    }
    return n;
}

/** The nth need of a game, in NEEDS' order; nullptr past the last. */
constexpr const Need* needAt(uint8_t needs, uint8_t n) {
    for (size_t i = 0; i < NEED_COUNT; ++i) {
        if (!(needs & NEEDS[i].bit)) continue;
        if (n == 0) return &NEEDS[i];
        --n;
    }
    return nullptr;
}

/** The nth kind of console that plays a game needing `needs`; nullptr past
 *  the last. A touchscreen console gives everything, so there is always one. */
constexpr const Platform* platformAt(uint8_t needs, uint8_t n) {
    for (size_t i = 0; i < PLATFORM_COUNT; ++i) {
        if (!plays(PLATFORMS[i].gives, needs)) continue;
        if (n == 0) return &PLATFORMS[i];
        --n;
    }
    return nullptr;
}

}   // namespace Compatibility
