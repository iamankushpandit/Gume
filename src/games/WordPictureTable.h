// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Which picture each word of Word Search ends on. The drawings are in the
 * group files, W_<word> each, in the bytes WordPictures.h describes. */

#include <string.h>

#include "WordPicturesAnimals.h"
#include "WordPicturesFood.h"
#include "WordPicturesThings.h"
#include "WordPicturesSky.h"

namespace WordPictures {

struct Picture {
    const char* word;
    const uint8_t* shapes;
};
#define ROW(word) {#word, W_##word}
constexpr Picture PICTURES[] = {
    ROW(CRAB), ROW(CAT), ROW(COW), ROW(LION), ROW(OWL), ROW(FISH), ROW(FROG), ROW(DOG), ROW(FOX), ROW(WOLF),
    ROW(BEAR), ROW(PANDA), ROW(KOALA), ROW(TIGER), ROW(KITTEN), ROW(MOUSE), ROW(RAT), ROW(PIG), ROW(HORSE),
    ROW(ZEBRA), ROW(DONKEY), ROW(CAMEL), ROW(DEER), ROW(GOAT), ROW(YAK), ROW(EMU), ROW(RABBIT), ROW(MONKEY),
    ROW(OTTER), ROW(SEAL), ROW(TURTLE), ROW(SNAKE), ROW(ANT), ROW(BUG), ROW(BEE), ROW(MOTH), ROW(SPIDER),
    ROW(BAT), ROW(ROBIN), ROW(EAGLE), ROW(GOOSE), ROW(PARROT), ROW(HEN), ROW(DUCK), ROW(SWAN),
    ROW(APPLE), ROW(PEAR), ROW(LIME), ROW(PLUM), ROW(FIG), ROW(GRAPE), ROW(LEMON), ROW(MANGO), ROW(ORANGE),
    ROW(TOMATO), ROW(BANANA), ROW(EGG), ROW(PEANUT), ROW(NUT), ROW(HONEY), ROW(CAKE), ROW(MILK), ROW(JAM),
    ROW(JAR), ROW(CUP), ROW(RICE), ROW(PAN), ROW(BREAD), ROW(PLATE), ROW(CORN), ROW(CARROT),
    ROW(EAR), ROW(TREE), ROW(CASTLE), ROW(CAR), ROW(LEG), ROW(ARM), ROW(SOCK), ROW(SHOE), ROW(COAT),
    ROW(DOOR), ROW(JACKET), ROW(HAT), ROW(LOG), ROW(BOX), ROW(BOOK), ROW(BASKET), ROW(DESK), ROW(TABLE),
    ROW(CHAIR), ROW(BALL), ROW(TOY), ROW(BUTTON), ROW(NEST), ROW(PEN), ROW(INK), ROW(PENCIL), ROW(BRUSH),
    ROW(PAINT), ROW(RUG), ROW(MAP), ROW(GEM), ROW(KEY), ROW(GOLD), ROW(ZIP), ROW(RING), ROW(BUS), ROW(VAN),
    ROW(CAB), ROW(TRAIN), ROW(TRUCK), ROW(ROAD), ROW(BOAT), ROW(SHIP), ROW(KITE), ROW(ROCKET), ROW(BELL),
    ROW(DRUM), ROW(LAMP), ROW(PIANO), ROW(CLOCK), ROW(BED), ROW(DEN), ROW(WEB), ROW(NET), ROW(ELF),
    ROW(PUPPET), ROW(OAK), ROW(MAPLE), ROW(FOREST), ROW(LEAF), ROW(PLANT), ROW(SEED), ROW(GARDEN),
    ROW(FARM),
    ROW(RAIN), ROW(STORM), ROW(SNOW), ROW(WINTER), ROW(SUN), ROW(SUMMER), ROW(STAR), ROW(MOON), ROW(CLOUD),
    ROW(SKY), ROW(WIND), ROW(EARTH), ROW(PLANET), ROW(ROCK), ROW(HILL), ROW(MUD), ROW(SAND), ROW(SEA),
    ROW(OCEAN), ROW(LAKE), ROW(RIVER), ROW(WATER), ROW(BEACH), ROW(ICE),
};
#undef ROW
constexpr uint16_t PICTURE_COUNT = sizeof(PICTURES) / sizeof(PICTURES[0]);

/* The word's own picture, or nullptr. */
inline const uint8_t* pictureOf(const char* word) {
    for (const Picture& p : PICTURES) {
        if (strcmp(p.word, word) == 0) return p.shapes;
    }
    return nullptr;
}

}  // namespace WordPictures
