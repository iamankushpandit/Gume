// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the row of buttons under a step of the first-time setup
// (src/engine/SetupFooter.h): Back, Leave setup, Skip and Next stand in one
// row on every panel, whole, apart and in that order, whatever the language
// makes of the words; the row ends where the panel's margins are; and the
// places are the same whichever of the four a step shows. And that the
// selector, whose control has gone, goes to the right one of them.
//
// That every language's words fit the narrowest panel is
// tools/check_lang.py's: it knows the words (lang_fit.py's STRIPS).
//
// From the repository root:
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/setup_footer_test.cpp -o /tmp/setup_footer && /tmp/setup_footer

#include <cstdio>
#include <initializer_list>

#include "engine/SetupFooter.h"
#include "ui/FocusMath.h"

using namespace SetupFooter;

static long checks = 0;
static int failures = 0;
#define CHECK(cond, ...)                                              \
    do {                                                              \
        ++checks;                                                     \
        if (!(cond)) {                                                \
            if (++failures <= 40) {                                   \
                std::printf("FAILED line %d: %s: ", __LINE__, #cond); \
                std::printf(__VA_ARGS__);                             \
                std::printf("\n");                                    \
            }                                                         \
        }                                                             \
    } while (0)

static constexpr int16_t MARGIN = 8;    // SetupDraw.cpp's
static constexpr int16_t PANELS[] = {240, 320, 480, 640, 800, 1280};

static int16_t roomOf(int16_t panel) { return static_cast<int16_t>(panel - 2 * MARGIN); }

/* Every row whose words fit: whole, in order, a gap apart, from margin to
 * margin, and as even as the words allow. */
static void checkRow(int16_t panel, const int16_t (&words)[COUNT]) {
    const int16_t room = roomOf(panel);
    Span at[COUNT];
    share(words, MARGIN, room, at);
    const auto say = [&](const char* what, int i) {
        CHECK(false, "%s: button %d of words %d %d %d %d on %d", what, i, words[0], words[1],
              words[2], words[3], panel);
    };
    ++checks;
    if (at[Back].x != MARGIN) say("does not begin at the margin", 0);
    ++checks;
    if (at[Next].x + at[Next].w != panel - MARGIN) say("does not end at the margin", 3);
    int16_t narrowest = at[0].w;
    for (int i = 0; i < COUNT; ++i) {
        ++checks;
        if (at[i].w < words[i] + AIR) say("narrower than its words", i);
        if (at[i].w < narrowest) narrowest = at[i].w;
        ++checks;
        if (i > 0 && at[i].x != at[i - 1].x + at[i - 1].w + GAP) say("not a gap from the one before", i);
    }
    /* A button wider than the narrowest is one whose words asked for it, or
     * Leave setup with the pixels that would not divide. */
    for (int i = 0; i < COUNT; ++i) {
        ++checks;
        if (at[i].w > narrowest && at[i].w != words[i] + AIR && i != Leave) say("wide for no reason", i);
    }
}

static void testRows() {
    for (const int16_t panel : PANELS) {
        for (int16_t back = 16; back <= 72; back += 4) {
            for (int16_t leave = 16; leave <= 110; leave += 6) {
                for (int16_t skip = 16; skip <= 72; skip += 4) {
                    for (int16_t next = 16; next <= 72; next += 4) {
                        const int16_t words[COUNT] = {back, leave, skip, next};
                        const int need = back + leave + skip + next + COUNT * AIR + (COUNT - 1) * GAP;
                        CHECK(fits(words, roomOf(panel)) == (need <= roomOf(panel)),
                              "%d of words %d %d %d %d needs %d of %d", panel, back, leave, skip, next,
                              need, roomOf(panel));
                        if (need <= roomOf(panel)) checkRow(panel, words);
                    }
                }
            }
        }
    }
}

/* The words as the panel's own letters have them, English first: the font 2
 * widths of Back, Leave setup, Skip, Next, and of Start and Finish. */
struct Said {
    const char* language;
    int16_t words[COUNT];
    int16_t start;
    int16_t finish;
};
static const Said SAID[] = {
    {"English", {28, 74, 25, 26}, 31, 36},
    {"French",  {41, 42, 40, 32}, 57, 29},
    {"Hindi",   {27, 57, 25, 21}, 21, 17},
    {"Portuguese", {38, 25, 32, 34}, 52, 51},
    {"Russian", {40, 41, 54, 37}, 44, 46},
    {"Spanish", {34, 29, 37, 24}, 50, 42},
};

/* On the first page and the last, Next's place is Start's and Finish's: its
 * end stays where it was, it is as wide as its words need where the place of
 * Skip leaves the room, and it never reaches Leave setup. */
static void testGrown() {
    for (const int16_t panel : PANELS) {
        for (const Said& said : SAID) {
            if (!fits(said.words, roomOf(panel))) continue;
            Span at[COUNT];
            share(said.words, MARGIN, roomOf(panel), at);
            for (int16_t own = 8; own <= 160; ++own) {
                const Span g = grown(at[Next], at[Skip], own);
                CHECK(g.x + g.w == at[Next].x + at[Next].w, "%s on %d: %d wide words move its end",
                      said.language, panel, own);
                CHECK(g.w >= at[Next].w, "%s on %d: narrower than Next", said.language, panel);
                CHECK(g.x >= at[Skip].x, "%s on %d: over Leave setup", said.language, panel);
                CHECK(g.w >= own + AIR || g.x == at[Skip].x, "%s on %d: %d wide words have %d",
                      said.language, panel, own, g.w);
            }
            for (const int16_t own : {said.start, said.finish}) {
                CHECK(grown(at[Next], at[Skip], own).w >= own + AIR, "%s on %d: Start or Finish cut",
                      said.language, panel);
            }
        }
    }
}

/* The row on the smallest panel, held upright, in numbers anybody can check
 * against a picture of it. */
static void testSmallest() {
    const int16_t words[COUNT] = {28, 74, 25, 26};
    CHECK(fits(words, roomOf(240)), "the English words need more than 240 upright has");
    Span at[COUNT];
    share(words, MARGIN, roomOf(240), at);
    CHECK(at[Back].x == 8 && at[Back].w == 40, "Back is %d wide at %d", at[Back].w, at[Back].x);
    CHECK(at[Leave].x == 54 && at[Leave].w == 86, "Leave setup is %d wide at %d", at[Leave].w, at[Leave].x);
    CHECK(at[Skip].x == 146 && at[Skip].w == 40, "Skip is %d wide at %d", at[Skip].w, at[Skip].x);
    CHECK(at[Next].x == 192 && at[Next].w == 40, "Next is %d wide at %d", at[Next].w, at[Next].x);
}

static FocusMath::Box box(const Span& s) {
    FocusMath::Box b;
    b.x0 = s.x;
    b.x1 = static_cast<int16_t>(s.x + s.w - 1);
    b.y0 = 208;
    b.y1 = 233;
    return b;
}

/* The selector whose control is not on the step that came up goes to the
 * nearest that is. From Skip, on a step that has none, that is Next and not
 * the way out; from a Next that is dimmed it is Skip. */
static void testSelector() {
    for (const int16_t panel : PANELS) {
        for (const Said& said : SAID) {
            if (!fits(said.words, roomOf(panel))) continue;
            Span at[COUNT];
            share(said.words, MARGIN, roomOf(panel), at);
            const FocusMath::Box noSkip[] = {box(at[Back]), box(at[Leave]), box(at[Next])};
            CHECK(FocusMath::follow(noSkip, 3, box(at[Skip])) == 2,
                  "%s on %d: from Skip the selector goes to %d", said.language, panel,
                  FocusMath::follow(noSkip, 3, box(at[Skip])));
            const FocusMath::Box dimmed[] = {box(at[Back]), box(at[Leave]), box(at[Skip])};
            CHECK(FocusMath::follow(dimmed, 3, box(at[Next])) == 2,
                  "%s on %d: from a dimmed Next the selector goes to %d", said.language, panel,
                  FocusMath::follow(dimmed, 3, box(at[Next])));
            /* And right along the row reaches each of the four in turn. */
            const FocusMath::Box all[] = {box(at[Back]), box(at[Leave]), box(at[Skip]), box(at[Next])};
            for (int i = 0; i + 1 < COUNT; ++i) {
                CHECK(FocusMath::step(all, COUNT, all[i], 1, 0) == i + 1,
                      "%s on %d: right from button %d goes to %d", said.language, panel, i,
                      FocusMath::step(all, COUNT, all[i], 1, 0));
                CHECK(FocusMath::step(all, COUNT, all[i + 1], -1, 0) == i,
                      "%s on %d: left from button %d goes to %d", said.language, panel, i + 1,
                      FocusMath::step(all, COUNT, all[i + 1], -1, 0));
            }
        }
    }
}

int main() {
    testRows();
    testGrown();
    testSmallest();
    testSelector();
    if (failures != 0) {
        std::printf("setup_footer_test: %d of %ld checks failed\n", failures, checks);
        return 1;
    }
    std::printf("setup_footer_test: %ld checks passed\n", checks);
    return 0;
}
