// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: wordsearch

// Host-side test of src/games/WordSearchScenes.h: every word Word Search can
// hide has a scene to play when it is found.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/word_search_scenes_test.cpp -o word_search_scenes_test && ./word_search_scenes_test
//
// Every word in WORDS has exactly one row; every row names a word in WORDS
// (a row for a word taken off the list is a scene nobody will see); every
// scene, tint and variant is one the drawing knows. A new word added to the
// list fails here until it is given a scene -- Shine, the fallback, if
// nothing better fits, but chosen rather than defaulted.

#include "WordSearchScenes.h"

#include <cstdio>
#include <cstring>

namespace W = WordSearch;

static int failures = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            if (++failures <= 20) {                              \
                std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                        \
                std::printf("\n");                               \
            }                                                    \
        }                                                        \
    } while (0)

static uint8_t variantsOf(uint8_t scene) {
    switch (scene) {
        case W::Drop: return 4;
        case W::Swim: return 4;
        case W::Trot: return 3;
        case W::Fly: return 3;
        case W::Hop: return 2;
        case W::Grow: return 3;
        case W::Chime: return 4;
        case W::Glint: return 4;
        case W::Spin: return 3;
        case W::Rain: return 2;
        case W::Drift: return 2;
        default: return 1;
    }
}

int main() {
    unsigned shine = 0;
    unsigned used[W::SCENE_COUNT] = {};
    for (uint16_t i = 0; i < W::WORD_COUNT; ++i) {
        unsigned rows = 0;
        for (uint16_t j = 0; j < W::WORD_ART_COUNT; ++j) {
            if (std::strcmp(W::WORD_ART[j].word, W::WORDS[i]) == 0) ++rows;
        }
        CHECK(rows == 1, "%s has %u scene rows, wants exactly one", W::WORDS[i], rows);
        const W::WordArt a = W::artFor(W::WORDS[i]);
        if (a.scene == W::Shine) ++shine;
    }
    for (uint16_t j = 0; j < W::WORD_ART_COUNT; ++j) {
        const W::WordArt& a = W::WORD_ART[j];
        bool listed = false;
        for (uint16_t i = 0; i < W::WORD_COUNT && !listed; ++i) listed = std::strcmp(a.word, W::WORDS[i]) == 0;
        CHECK(listed, "%s has a scene but is not in WORDS", a.word);
        CHECK(a.scene < W::SCENE_COUNT, "%s: scene %u out of range", a.word, a.scene);
        CHECK(a.tint < W::TINT_COUNT, "%s: tint %u out of range", a.word, a.tint);
        if (a.scene < W::SCENE_COUNT) {
            CHECK(a.variant < variantsOf(a.scene), "%s: variant %u is not one its scene draws", a.word, a.variant);
            ++used[a.scene];
        }
    }
    for (uint8_t s = 0; s < W::SCENE_COUNT; ++s) {
        CHECK(used[s] > 0, "scene %u is drawn for no word", s);
    }
    /* The fallback is for the few words no scene draws well, not most. */
    CHECK(shine * 10 <= W::WORD_COUNT, "%u of %u words fall back to Shine", shine, W::WORD_COUNT);

    if (failures != 0) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("ok: %u words, %u scenes, %u on the fallback\n", W::WORD_COUNT,
                static_cast<unsigned>(W::SCENE_COUNT), shine);
    return 0;
}
