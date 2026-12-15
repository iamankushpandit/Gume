// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: which little scene plays across a word's cells when it is
 * found. Pure data -- no Arduino, no drawing -- so that
 * test/host/word_search_scenes_test.cpp can hold every word in
 * WordSearchCourse.h to having one, and no row here to naming a word the
 * course does not have. The drawing is WordSearchArt.cpp.
 *
 * A row names its word rather than sitting at the word's index: a word
 * inserted in WORDS must not slide every later word onto its neighbour's
 * scene, the same reason course levels are keyed by id. */

#include <stdint.h>
#include <string.h>

#include "WordSearchCourse.h"

namespace WordSearch {

/* What plays. Grouped by kind; Shine is the fallback, a light passing along
 * the word, for a word no scene draws well (LEG, DOOR, CHAIR). */
enum Scene : uint8_t {
    Shine,     // a sparkle sweeping along the word
    Waves,     // water rising, crests rolling the way the word reads
    Rain,      // drops falling from a cloud; variant 1 adds lightning
    Snow,      // flakes falling, a drift building at the foot
    Sun,       // the sun crossing the word, rays turning
    Twinkle,   // a star in each cell growing and twinkling at night
    Moon,      // a crescent crossing a night sky
    Drift,     // a cloud drifting through; variant 1 is wind streaks
    Drop,      // something falls into each cell and settles (variant: shape)
    Swim,      // a creature swimming along the word (variant: where it swims)
    Fly,       // a creature flying along the word, wings beating
    Trot,      // a four-legged animal walking along the word
    Hop,       // a creature hopping along the word
    Slither,   // a snake winding along the word
    Grow,      // a plant growing up in each cell (variant: what it bears)
    Drive,     // a vehicle driving along a road
    Launch,    // rockets rising through each cell
    Chime,     // rings spreading from something that sounds or glows
    Glint,     // a precious thing catching the light (variant: which)
    Spin,      // something round turning (variant: globe, ringed planet, clock)
    Web,       // threads spun out from the middle
    Paint,     // a stroke painted along the word
    Steam,     // steam rising from something warm
    SCENE_COUNT
};

/* The fixed art colours a subject needs -- an orange fox is orange in every
 * theme, as the launcher icons' art is. The scene's ground is the theme's
 * where the subject allows it. */
enum Tint : uint8_t {
    Grey, Brown, Orange, Pink, White, Black, Yellow, Red, Green, Purple,
    Blue, Tan, Gold, Lime, TINT_COUNT
};

/* Variants, per scene. */
enum : uint8_t {
    DROP_ROUND = 0, DROP_FRUIT = 1, DROP_BLOCK = 2, DROP_ROCK = 3,
    SWIM_UNDER = 0, SWIM_SURFACE = 1, SWIM_SHELL = 2, SWIM_BOAT = 3,
    TROT_PLAIN = 0, TROT_STRIPES = 1, TROT_SPOTS = 2,
    FLY_BIRD = 0, FLY_STRIPED = 1, FLY_KITE = 2,
    HOP_ROUND = 0, HOP_EARS = 1,
    GROW_TREE = 0, GROW_FLOWER = 1, GROW_ROOT = 2,
    CHIME_BELL = 0, CHIME_DRUM = 1, CHIME_GLOW = 2, CHIME_KEYS = 3,
    GLINT_GEM = 0, GLINT_RING = 1, GLINT_KEY = 2, GLINT_COIN = 3,
    SPIN_GLOBE = 0, SPIN_RINGED = 1, SPIN_CLOCK = 2,
};

struct WordArt {
    const char* word;
    uint8_t scene;
    uint8_t tint;
    uint8_t variant;
};

constexpr WordArt WORD_ART[] = {
    // Water and weather, sky and night
    {"SEA", Waves, Blue, 0},      {"LAKE", Waves, Blue, 0},     {"RIVER", Waves, Blue, 0},
    {"WATER", Waves, Blue, 0},    {"BEACH", Waves, Tan, 0},     {"OCEAN", Waves, Blue, 0},
    {"RAIN", Rain, Blue, 0},      {"STORM", Rain, Yellow, 1},
    {"SNOW", Snow, White, 0},     {"WINTER", Snow, White, 0},
    {"SUN", Sun, Yellow, 0},      {"SUMMER", Sun, Orange, 0},
    {"STAR", Twinkle, Yellow, 0},
    {"MOON", Moon, Yellow, 0},    {"BED", Moon, Yellow, 0},     {"DEN", Moon, Yellow, 0},
    {"CLOUD", Drift, White, 0},   {"SKY", Drift, White, 0},     {"WIND", Drift, White, 1},
    // Earth and things that fall and settle
    {"ROCK", Drop, Grey, DROP_ROCK},   {"LOG", Drop, Brown, DROP_BLOCK},
    {"HILL", Drop, Green, DROP_ROCK},  {"NEST", Drop, Tan, DROP_ROUND},
    {"BOX", Drop, Brown, DROP_BLOCK},  {"BOOK", Drop, Blue, DROP_BLOCK},
    {"BASKET", Drop, Tan, DROP_BLOCK}, {"DESK", Drop, Brown, DROP_BLOCK},
    {"TABLE", Drop, Brown, DROP_BLOCK}, {"CHAIR", Drop, Red, DROP_BLOCK},
    {"CASTLE", Drop, Grey, DROP_BLOCK}, {"HAT", Drop, Black, DROP_BLOCK},
    {"BALL", Drop, Red, DROP_ROUND},   {"TOY", Drop, Blue, DROP_ROUND},
    {"BUTTON", Drop, Pink, DROP_ROUND}, {"EGG", Drop, White, DROP_ROUND},
    // Fruit and food
    {"APPLE", Drop, Red, DROP_FRUIT},  {"PEAR", Drop, Lime, DROP_FRUIT},
    {"LIME", Drop, Lime, DROP_FRUIT},  {"PLUM", Drop, Purple, DROP_FRUIT},
    {"FIG", Drop, Purple, DROP_FRUIT}, {"GRAPE", Drop, Purple, DROP_FRUIT},
    {"LEMON", Drop, Yellow, DROP_FRUIT}, {"MANGO", Drop, Orange, DROP_FRUIT},
    {"ORANGE", Drop, Orange, DROP_FRUIT}, {"TOMATO", Drop, Red, DROP_FRUIT},
    {"BANANA", Drop, Yellow, DROP_FRUIT}, {"PEANUT", Drop, Tan, DROP_ROUND},
    {"NUT", Drop, Brown, DROP_ROUND},  {"HONEY", Drop, Gold, DROP_ROUND},
    {"CAKE", Drop, Pink, DROP_BLOCK},  {"MILK", Drop, White, DROP_BLOCK},
    {"JAM", Drop, Red, DROP_BLOCK},    {"JAR", Drop, Orange, DROP_BLOCK},
    {"CUP", Steam, Red, 0},            {"RICE", Steam, White, 0},
    {"PAN", Steam, Black, 0},          {"BREAD", Steam, Tan, 0},
    {"PLATE", Steam, White, 0},
    // Plants
    {"TREE", Grow, Green, GROW_TREE},  {"OAK", Grow, Green, GROW_TREE},
    {"MAPLE", Grow, Red, GROW_TREE},   {"FOREST", Grow, Green, GROW_TREE},
    {"LEAF", Grow, Lime, GROW_TREE},   {"PLANT", Grow, Lime, GROW_TREE},
    {"SEED", Grow, Lime, GROW_TREE},   {"GARDEN", Grow, Pink, GROW_FLOWER},
    {"FARM", Grow, Yellow, GROW_FLOWER}, {"CORN", Grow, Yellow, GROW_FLOWER},
    {"CARROT", Grow, Orange, GROW_ROOT},
    // Animals that walk
    {"CAT", Trot, Orange, TROT_PLAIN}, {"DOG", Trot, Brown, TROT_PLAIN},
    {"FOX", Trot, Orange, TROT_PLAIN}, {"PIG", Trot, Pink, TROT_PLAIN},
    {"COW", Trot, White, TROT_SPOTS},  {"ANT", Trot, Black, TROT_PLAIN},
    {"RAT", Trot, Grey, TROT_PLAIN},   {"YAK", Trot, Brown, TROT_PLAIN},
    {"EMU", Trot, Brown, TROT_PLAIN},  {"BEAR", Trot, Brown, TROT_PLAIN},
    {"LION", Trot, Gold, TROT_PLAIN},  {"GOAT", Trot, White, TROT_PLAIN},
    {"WOLF", Trot, Grey, TROT_PLAIN},  {"DEER", Trot, Tan, TROT_SPOTS},
    {"CRAB", Trot, Red, TROT_PLAIN},   {"TIGER", Trot, Orange, TROT_STRIPES},
    {"ZEBRA", Trot, White, TROT_STRIPES}, {"HORSE", Trot, Brown, TROT_PLAIN},
    {"MOUSE", Trot, Grey, TROT_PLAIN}, {"CAMEL", Trot, Tan, TROT_PLAIN},
    {"PANDA", Trot, White, TROT_SPOTS}, {"KOALA", Trot, Grey, TROT_PLAIN},
    {"DONKEY", Trot, Grey, TROT_PLAIN}, {"KITTEN", Trot, Orange, TROT_STRIPES},
    // Animals that hop, swim, fly, slither or spin
    {"FROG", Hop, Green, HOP_ROUND},   {"HEN", Hop, White, HOP_ROUND},
    {"BUG", Hop, Red, HOP_ROUND},      {"ELF", Hop, Green, HOP_EARS},
    {"RABBIT", Hop, White, HOP_EARS},  {"MONKEY", Hop, Brown, HOP_EARS},
    {"PUPPET", Hop, Pink, HOP_EARS},
    {"FISH", Swim, Orange, SWIM_UNDER}, {"SEAL", Swim, Grey, SWIM_UNDER},
    {"OTTER", Swim, Brown, SWIM_UNDER}, {"DUCK", Swim, Yellow, SWIM_SURFACE},
    {"SWAN", Swim, White, SWIM_SURFACE}, {"TURTLE", Swim, Green, SWIM_SHELL},
    {"BOAT", Swim, Red, SWIM_BOAT},    {"SHIP", Swim, White, SWIM_BOAT},
    {"BEE", Fly, Yellow, FLY_STRIPED}, {"MOTH", Fly, Tan, FLY_STRIPED},
    {"OWL", Fly, Brown, FLY_BIRD},     {"BAT", Fly, Black, FLY_BIRD},
    {"ROBIN", Fly, Red, FLY_BIRD},     {"EAGLE", Fly, Brown, FLY_BIRD},
    {"GOOSE", Fly, White, FLY_BIRD},   {"PARROT", Fly, Green, FLY_BIRD},
    {"KITE", Fly, Red, FLY_KITE},
    {"SNAKE", Slither, Green, 0},
    {"WEB", Web, White, 0},            {"NET", Web, White, 0},
    {"SPIDER", Web, Black, 0},
    // Things that go
    {"CAR", Drive, Red, 0},            {"BUS", Drive, Yellow, 0},
    {"VAN", Drive, White, 0},          {"CAB", Drive, Yellow, 0},
    {"TRAIN", Drive, Green, 0},        {"TRUCK", Drive, Blue, 0},
    {"ROAD", Drive, Grey, 0},          {"ROCKET", Launch, White, 0},
    // Sound, light, shine and turning
    {"BELL", Chime, Gold, CHIME_BELL}, {"DRUM", Chime, Red, CHIME_DRUM},
    {"LAMP", Chime, Yellow, CHIME_GLOW}, {"PIANO", Chime, Black, CHIME_KEYS},
    {"GEM", Glint, Purple, GLINT_GEM}, {"ICE", Glint, White, GLINT_GEM},
    {"RING", Glint, Gold, GLINT_RING}, {"KEY", Glint, Gold, GLINT_KEY},
    {"GOLD", Glint, Gold, GLINT_COIN}, {"ZIP", Glint, Grey, GLINT_KEY},
    {"EARTH", Spin, Blue, SPIN_GLOBE}, {"PLANET", Spin, Orange, SPIN_RINGED},
    {"CLOCK", Spin, White, SPIN_CLOCK},
    // Marks made along the word
    {"PEN", Paint, Blue, 0},           {"INK", Paint, Black, 0},
    {"PENCIL", Paint, Yellow, 0},      {"BRUSH", Paint, Red, 0},
    {"PAINT", Paint, Purple, 0},       {"RUG", Paint, Red, 0},
    {"MUD", Paint, Brown, 0},          {"SAND", Paint, Tan, 0},
    {"MAP", Paint, Green, 0},
    // The rest: a light passing along the word
    {"LEG", Shine, White, 0},          {"ARM", Shine, White, 0},
    {"EAR", Shine, White, 0},          {"SOCK", Shine, White, 0},
    {"SHOE", Shine, White, 0},         {"COAT", Shine, White, 0},
    {"DOOR", Shine, White, 0},         {"JACKET", Shine, White, 0},
};
constexpr uint16_t WORD_ART_COUNT = sizeof(WORD_ART) / sizeof(WORD_ART[0]);

/* The scene for a word; Shine for one with no row, which the host test
 * makes impossible for anything in WORDS. Called once per word found. */
inline WordArt artFor(const char* word) {
    for (uint16_t i = 0; i < WORD_ART_COUNT; ++i) {
        if (strcmp(WORD_ART[i].word, word) == 0) return WORD_ART[i];
    }
    return WordArt{word, Shine, White, 0};
}

}  // namespace WordSearch
