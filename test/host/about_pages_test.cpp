// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: about

// Host-side test of About's pages (src/games/AboutPages.h).
//
// Paging: a page some consoles do not have -- the phones page, where phones
// cannot join -- is never reached by Prev or Next and is not counted; a page
// that takes two screens is read through both, Prev retraces Next, and the
// counter numbers every screen once, in order.
//
// What is said: which pages each kind of console shows, and the Wi-Fi and
// time-zone lines for every combination of clock sync, phones, the update
// check and a chosen zone.
//
// Laying out: the Placer puts blocks one under the other and never lets one
// ink the rows of the block above it, nor past the panel's foot unless it is
// alone on its screen; every block lands on exactly one screen, in order, and
// a screen always takes at least one, so a reader always moves on. And where
// letters keep inside their cells (English), a block stands exactly `gap`
// under the one before -- the rows the screens were drawn at before there was
// a Placer.
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/about_pages_test.cpp -o /tmp/about_pages && /tmp/about_pages

#include <cstdio>
#include <cstdlib>

#include "games/AboutPages.h"

namespace {

int checks = 0;
int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

using AboutPages::Spot;

/* Walks Next from the first screen to the end and Prev back: every screen of
 * every shown page, numbered 1..total in order, none of a page not shown. */
void walk(const uint8_t* screens, uint8_t count) {
    Spot seen[256];
    uint16_t n = 0;
    Spot at = AboutPages::settle(Spot{0, 0}, screens, count);
    for (;;) {
        seen[n++] = at;
        CHECK(screens[at.page] > 0);
        CHECK(at.screen < screens[at.page]);
        CHECK(AboutPages::ordinal(at, screens) == n);
        const Spot on = AboutPages::next(at, screens, count);
        if (AboutPages::same(on, at)) break;
        CHECK(on.page > at.page || (on.page == at.page && on.screen == at.screen + 1));
        at = on;
    }
    CHECK(n == AboutPages::total(screens, count));
    for (uint16_t i = n - 1; i > 0; --i) {
        CHECK(AboutPages::same(AboutPages::prev(seen[i], screens), seen[i - 1]));
    }
    CHECK(AboutPages::same(AboutPages::prev(seen[0], screens), seen[0]));
}

uint32_t rng = 12345;
uint32_t roll(uint32_t n) {
    rng = rng * 1103515245u + 12345u;
    return (rng >> 16) % n;
}

struct Block {
    int16_t gap, above, cells, below;
};

/* Lays `blocks` out screen by screen, as AboutApp::measure() does, and
 * checks every screen. Returns how many screens it took. */
uint8_t layOut(const Block* blocks, uint8_t n, int16_t end, int16_t endBelow, int16_t bottom) {
    uint8_t first = 0;
    uint8_t screens = 0;
    uint8_t landed[64] = {};
    for (;;) {
        AboutPages::Placer placer(first, end, endBelow, bottom);
        int16_t inkEnd = static_cast<int16_t>(end + endBelow);
        uint8_t placed = 0;
        for (uint8_t i = 0; i < n; ++i) {
            const Block& b = blocks[i];
            const int16_t y = placer.place(b.gap, b.above, b.cells, b.below);
            if (y == AboutPages::Placer::NOWHERE) continue;
            ++landed[i];
            ++placed;
            CHECK(i >= first);
            CHECK(y - b.above >= inkEnd);                       // never on the block above
            CHECK(y + b.cells + b.below <= bottom || placed == 1);  // never past the foot, unless alone
            inkEnd = static_cast<int16_t>(y + b.cells + b.below);
        }
        CHECK(placed >= 1);
        ++screens;
        const uint8_t stop = placer.stopped();
        if (stop == AboutPages::NONE) break;
        CHECK(stop > first);
        CHECK(stop == first + placed);                          // the screen ends where it stopped
        first = stop;
        if (screens > n) {
            CHECK(false);
            break;
        }
    }
    for (uint8_t i = 0; i < n; ++i) CHECK(landed[i] == 1);
    return screens;
}

}  // namespace

int main() {
    /* Nothing skipped, one screen each: every page, numbered as before. */
    uint8_t one[30];
    for (uint8_t i = 0; i < 30; ++i) one[i] = 1;
    for (uint8_t count = 1; count < 30; ++count) walk(one, count);
    CHECK(AboutPages::total(one, 20) == 20);
    CHECK(AboutPages::ordinal(Spot{7, 0}, one) == 8);
    CHECK(AboutPages::same(AboutPages::next(Spot{19, 0}, one, 20), Spot{19, 0}));
    CHECK(AboutPages::same(AboutPages::prev(Spot{0, 0}, one), Spot{0, 0}));

    /* One page not shown, wherever it sits -- the phones page is after the
     * radios, which move with the build's optional pages. */
    for (uint8_t count = 3; count < 30; ++count) {
        for (uint8_t skip = 1; skip < count; ++skip) {
            uint8_t screens[30];
            for (uint8_t i = 0; i < count; ++i) screens[i] = i == skip ? 0 : 1;
            walk(screens, count);
        }
    }
    uint8_t phones[20];
    for (uint8_t i = 0; i < 20; ++i) phones[i] = i == 11 ? 0 : 1;
    CHECK(AboutPages::same(AboutPages::next(Spot{10, 0}, phones, 20), Spot{12, 0}));
    CHECK(AboutPages::same(AboutPages::prev(Spot{12, 0}, phones), Spot{10, 0}));
    CHECK(AboutPages::ordinal(Spot{12, 0}, phones) == 12);
    CHECK(AboutPages::total(phones, 20) == 19);

    /* Which pages a console shows: the phones page exactly where phones can
     * join, the card page exactly where cards are taken, each whatever the
     * other's answer is, and every other page everywhere. */
    for (int phonesHere = 0; phonesHere < 2; ++phonesHere) {
        for (int cards = 0; cards < 2; ++cards) {
            const AboutPages::Console c{phonesHere != 0, cards != 0};
            CHECK(AboutPages::shown(AboutPages::About::Anything, c));
            CHECK(AboutPages::shown(AboutPages::About::Phones, c) == (phonesHere != 0));
            CHECK(AboutPages::shown(AboutPages::About::Cards, c) == (cards != 0));
        }
    }

    /* The Wi-Fi line, every answer. "Clock only" is said where the clock is
     * the only thing, which the daily update check makes nowhere today. */
    {
        using AboutPages::WifiLine;
        using AboutPages::wifiLine;
        CHECK(wifiLine(true, false, true) == WifiLine::ClockUpdates);
        CHECK(wifiLine(true, true, true) == WifiLine::ClockPhonesUpdates);
        CHECK(wifiLine(true, false, false) == WifiLine::Clock);
        CHECK(wifiLine(true, true, false) == WifiLine::ClockPhones);
        CHECK(wifiLine(false, false, true) == WifiLine::Off);
        CHECK(wifiLine(false, false, false) == WifiLine::Off);
        CHECK(wifiLine(false, true, true) == WifiLine::OffPhones);
        CHECK(wifiLine(false, true, false) == WifiLine::OffPhones);
    }
    /* The time-zone line: a lookup is claimed only while one is made. */
    {
        using AboutPages::ZoneLine;
        using AboutPages::zoneLine;
        CHECK(zoneLine(true, false) == ZoneLine::EachStart);
        CHECK(zoneLine(true, true) == ZoneLine::NoLookup);
        CHECK(zoneLine(false, false) == ZoneLine::None);
        CHECK(zoneLine(false, true) == ZoneLine::None);
    }

    /* Pages of several screens: Prev from a page's first screen lands on the
     * LAST screen of the page before, and the counter counts screens. */
    const uint8_t two[6] = {1, 2, 0, 3, 1, 2};
    walk(two, 6);
    CHECK(AboutPages::total(two, 6) == 9);
    CHECK(AboutPages::same(AboutPages::prev(Spot{3, 0}, two), Spot{1, 1}));
    CHECK(AboutPages::same(AboutPages::next(Spot{1, 1}, two, 6), Spot{3, 0}));
    CHECK(AboutPages::ordinal(Spot{3, 2}, two) == 6);
    for (uint16_t t = 0; t < 2000; ++t) {
        uint8_t screens[24];
        const uint8_t count = static_cast<uint8_t>(1 + roll(24));
        for (uint8_t i = 0; i < count; ++i) screens[i] = static_cast<uint8_t>(roll(4));
        screens[roll(count)] = static_cast<uint8_t>(1 + roll(3));   // at least one page shown
        walk(screens, count);
    }

    /* A reader on a screen that went away is put on the nearest one. */
    CHECK(AboutPages::same(AboutPages::settle(Spot{1, 1}, one, 20), Spot{1, 0}));
    CHECK(AboutPages::same(AboutPages::settle(Spot{3, 2}, two, 6), Spot{3, 2}));
    CHECK(AboutPages::same(AboutPages::settle(Spot{2, 0}, two, 6), Spot{0, 0}));
    CHECK(AboutPages::same(AboutPages::settle(Spot{5, 7}, two, 6), Spot{5, 1}));

    /* English: letters inside their cells, so the rows are the gaps exactly.
     * The radio page, as it was drawn at 320x240: heading cell 48..64, then
     * 74, 88, 104, the Bluetooth heading at 126, 150, 166, 180. */
    {
        AboutPages::Placer p(0, 64, 0, 194);
        CHECK(p.place(10, 0, 8, 0) == 74);
        CHECK(p.place(6, 0, 8, 0) == 88);
        CHECK(p.place(8, 0, 8, 0) == 104);
        CHECK(p.place(14, 0, 16, 0) == 126);
        CHECK(p.place(8, 0, 8, 0) == 150);
        CHECK(p.place(8, 0, 8, 0) == 166);
        CHECK(p.place(6, 0, 8, 0) == 180);
        CHECK(p.stopped() == AboutPages::NONE);
    }
    /* Hindi on the PC build: font 1 stands 4 rows over its cell and 5 under,
     * so the same three lines go 9 apart from cell to cell, not 6. */
    {
        AboutPages::Placer p(0, 64, 2, 194);
        CHECK(p.place(10, 4, 8, 5) == 74);
        CHECK(p.place(6, 4, 8, 5) == 91);
        CHECK(p.place(6, 4, 8, 5) == 108);
    }
    /* A block that would end a row past the foot starts the next screen. */
    {
        AboutPages::Placer p(0, 64, 0, 194);
        CHECK(p.place(10, 0, 112, 0) == 74);   // ends at 186
        CHECK(p.place(6, 0, 8, 0) == AboutPages::Placer::NOWHERE);
        CHECK(p.stopped() == 1);
        CHECK(p.place(6, 0, 8, 0) == AboutPages::Placer::NOWHERE);   // and nothing after it
        CHECK(p.stopped() == 1);
        AboutPages::Placer q(1, 64, 0, 194);
        CHECK(q.place(10, 0, 112, 0) == AboutPages::Placer::NOWHERE);
        CHECK(q.place(6, 0, 8, 0) == 70);
        CHECK(q.stopped() == AboutPages::NONE);
    }
    /* Exactly to the foot fits. */
    {
        AboutPages::Placer p(0, 64, 0, 194);
        CHECK(p.place(10, 0, 112, 0) == 74);
        CHECK(p.place(0, 0, 8, 0) == 186);
        CHECK(p.stopped() == AboutPages::NONE);
    }
    /* A label goes where its value fits under it, or starts the next screen
     * with it: "Built" at 170 and its line 6 under it would end at 192, so
     * it is placed; at 178 the line would end at 200, so it waits. */
    {
        AboutPages::Placer p(0, 64, 0, 194);
        CHECK(p.place(10, 0, 88, 0) == 74);          // ends at 162
        CHECK(p.place(8, 0, 8, 0, 14) == 170);       // the line under ends at 192
        CHECK(p.place(6, 0, 8, 0) == 184);
        AboutPages::Placer q(0, 64, 0, 194);
        CHECK(q.place(10, 0, 96, 0) == 74);          // ends at 170
        CHECK(q.place(8, 0, 8, 0, 14) == AboutPages::Placer::NOWHERE);
        CHECK(q.stopped() == 1);
        /* Alone on a screen, a label is placed whatever follows it. */
        AboutPages::Placer r(0, 64, 0, 80);
        CHECK(r.place(10, 0, 8, 0, 400) == 74);
    }

    /* Any blocks, any language, any panel. */
    for (uint16_t t = 0; t < 5000; ++t) {
        Block blocks[40];
        const uint8_t n = static_cast<uint8_t>(1 + roll(40));
        const int16_t bottom = static_cast<int16_t>(150 + roll(200));
        for (uint8_t i = 0; i < n; ++i) {
            blocks[i].gap = static_cast<int16_t>(roll(20));
            blocks[i].above = static_cast<int16_t>(roll(6));
            blocks[i].below = static_cast<int16_t>(roll(6));
            /* Now and then one taller than any screen: it goes alone. */
            blocks[i].cells = static_cast<int16_t>(roll(50) == 0 ? 400 : 8 + roll(80));
        }
        layOut(blocks, n, 64, static_cast<int16_t>(roll(4)), bottom);
    }

    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
