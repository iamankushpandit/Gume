// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of what the Compatibility screen says
// (src/engine/Compatibility.h): a row for every ability, the needs of a
// game in order, which kinds of console play it, and that the table of
// consoles agrees with the profiles the Linux consoles are run from
// (host/consoles/*.conf, the `plays` key).
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/compatibility_test.cpp -o /tmp/compatibility && /tmp/compatibility

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "engine/Compatibility.h"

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

using namespace Compatibility;

/* A profile's `plays` line as HostConsole.cpp reads it, with the panel's two
 * added as HostPlayAbilities.cpp adds them. -1 if the file has no such line. */
static int profilePlays(const char* path) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("plays", 0) != 0) continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::istringstream words(line.substr(eq + 1));
        std::string word;
        int plays = PlayAbilities::PANEL | PlayAbilities::EXTRAS;
        while (words >> word) {
            if (word == "drawing") plays |= PlayAbilities::DRAWING;
            else if (word == "dragging") plays |= PlayAbilities::DRAGGING;
            else if (word == "quick-taps") plays |= PlayAbilities::QUICK_TAPS;
            else if (word == "typing") plays |= PlayAbilities::TYPING;
        }
        return plays;
    }
    return -1;
}

static const Platform* named(const char* name) {
    for (size_t i = 0; i < PLATFORM_COUNT; ++i) {
        if (std::strcmp(PLATFORMS[i].name, name) == 0) return &PLATFORMS[i];
    }
    return nullptr;
}

int main() {
    /* Every ability has one row, and the rows cover exactly ALL. */
    uint8_t seen = 0;
    for (size_t i = 0; i < NEED_COUNT; ++i) {
        CHECK((seen & NEEDS[i].bit) == 0);
        CHECK(NEEDS[i].label != nullptr && NEEDS[i].label[0] != '\0');
        seen |= NEEDS[i].bit;
    }
    CHECK(seen == PlayAbilities::ALL);
    CHECK((PlayAbilities::CONTROLS & PlayAbilities::PANEL) == 0);

    /* A game's needs, in the rows' order. */
    const uint8_t trace = PlayAbilities::DRAWING | PlayAbilities::FAST_SCREEN;
    CHECK(needCount(0) == 0);
    CHECK(needAt(0, 0, 0) == nullptr);
    CHECK(needCount(trace) == 2);
    CHECK(needAt(trace, 0, 0)->bit == PlayAbilities::DRAWING);
    CHECK(needAt(trace, 0, 1)->bit == PlayAbilities::FAST_SCREEN);
    CHECK(needAt(trace, 0, 2) == nullptr);
    /* What is missing comes first, whatever its place in the table. */
    CHECK(needAt(trace, PlayAbilities::DRAWING, 0)->bit == PlayAbilities::FAST_SCREEN);
    CHECK(needAt(trace, PlayAbilities::DRAWING, 1)->bit == PlayAbilities::DRAWING);
    for (unsigned needs = 0; needs <= PlayAbilities::ALL; ++needs) {
        for (unsigned gives = 0; gives <= PlayAbilities::ALL; ++gives) {
            uint8_t rows = 0, n = 0;
            bool given = false, ordered = true;
            while (const Need* need = needAt(static_cast<uint8_t>(needs), static_cast<uint8_t>(gives), n)) {
                const bool has = (gives & need->bit) != 0;
                if (given && !has) ordered = false;
                given = has;
                rows |= need->bit;
                ++n;
            }
            CHECK(ordered && rows == needs && n == needCount(static_cast<uint8_t>(needs)));
        }
    }

    /* The page never runs past the room there is, in a font 16 high or in
     * Hindi's 19 and 20, with a title of one line or two and up to two kinds
     * of console, one of which may take two lines: 151 is the 320x240 canvas between the bar and OK. Every
     * need two games at once could have today gets its row. */
    for (int16_t lineH : {16, 19, 20}) {
        for (uint8_t lines = 3; lines <= 6; ++lines) {
            for (uint8_t needs = 0; needs <= NEED_COUNT; ++needs) {
                const Layout l = layout(155, lines, needs, lineH);
                CHECK(lines * lineH + (l.rows + 1) * l.rowH + 2 * l.gap <= 155 || l.rows <= 1);
                CHECK(l.rowH > lineH && l.rowH <= (lineH < ROW_MOST ? ROW_MOST : lineH + 1));
                CHECK(l.rows <= needs && (needs == 0 || l.rows >= 1));
                if (needs <= 2 && lines <= 4) CHECK(l.rows == needs);
                if (needs <= (lines <= 5 ? 3 : 2) && lineH == 16) CHECK(l.rows == needs);
            }
        }
    }
    CHECK(needCount(PlayAbilities::ALL) == NEED_COUNT);

    /* A console plays a game when it gives every part of it. */
    CHECK(plays(PlayAbilities::ALL, trace));
    CHECK(plays(PlayAbilities::PANEL, 0));
    CHECK((PlayAbilities::EXTRAS & (PlayAbilities::CONTROLS | PlayAbilities::PANEL)) == 0);
    CHECK(!plays(PlayAbilities::PANEL, trace));
    CHECK(!plays(PlayAbilities::DRAWING, trace));

    /* There is always somewhere a game plays: the first row gives everything. */
    CHECK(PLATFORMS[0].gives == PlayAbilities::ALL);
    for (unsigned needs = 0; needs <= PlayAbilities::ALL; ++needs) {
        CHECK(platformAt(static_cast<uint8_t>(needs), 0) != nullptr);
        uint8_t n = 0;
        while (const Platform* p = platformAt(static_cast<uint8_t>(needs), n)) {
            CHECK(plays(p->gives, static_cast<uint8_t>(needs)));
            ++n;
        }
        CHECK(n <= PLATFORM_COUNT);
    }
    /* A game that needs nothing plays everywhere; Maze only on a touchscreen. */
    CHECK(platformAt(0, PLATFORM_COUNT - 1) != nullptr);
    CHECK(platformAt(0, PLATFORM_COUNT) == nullptr);
    CHECK(platformAt(PlayAbilities::DRAGGING, 1) == nullptr);

    /* A game an image was built without is never said to be on a touchscreen
     * console, because those are the images without it; State Flags and State
     * Maps need nothing, so the other two kinds have them. */
    for (unsigned needs = 0; needs <= PlayAbilities::ALL; ++needs) {
        uint8_t n = 0;
        while (const Platform* p = elsewhereAt(static_cast<uint8_t>(needs), n)) {
            CHECK(p != &PLATFORMS[0] && plays(p->gives, static_cast<uint8_t>(needs)));
            ++n;
        }
        CHECK(n + 1u <= PLATFORM_COUNT);
    }
    CHECK(elsewhereAt(0, 0) == &PLATFORMS[1] && elsewhereAt(0, 1) == &PLATFORMS[2]);
    CHECK(elsewhereAt(0, 2) == nullptr);
    CHECK(elsewhereAt(PlayAbilities::DRAGGING, 0) == nullptr);

    /* The table says what the consoles' own profiles say. */
    const Platform* pi = named("A Raspberry Pi connected to a TV, driven by a phone");
    const Platform* rg = named("An Anbernic RG40XX V");
    CHECK(pi != nullptr && rg != nullptr);
    const int piZeroW = profilePlays("host/consoles/raspberrypi-zero-w.conf");
    const int piZero2W = profilePlays("host/consoles/raspberrypi-zero-2-w.conf");
    const int anbernic = profilePlays("host/consoles/anbernic-rg40xx-v.conf");
    CHECK(piZeroW >= 0 && piZero2W >= 0 && anbernic >= 0);
    if (pi != nullptr) {
        CHECK(pi->gives == piZeroW);
        CHECK(pi->gives == piZero2W);
    }
    if (rg != nullptr) CHECK(rg->gives == anbernic);

    std::printf("compatibility_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
