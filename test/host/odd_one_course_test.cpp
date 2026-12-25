// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: oddone

// Host-side test of src/games/OddOneCourse.h: the levels of Odd One Out and
// the grids each one deals. The header is pure C++, and this file is what
// proves it, since it will not compile otherwise.
//
// Not run by CI and not picked up by pio test. Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/odd_one_course_test.cpp -o odd_one_course_test && ./odd_one_course_test
//
// For every level, over many grids: exactly one card is alone in anything
// that can be seen -- colour, shape, size, or which way a triangle points --
// and it is the card the round says; the difference is the kind the level
// asks; the odd card is bigger and smaller, up and down, about equally often;
// it is in each of the nine places; sizes stay readable on a card; and on the
// ignore-the-rest levels the cards really do differ among themselves.
// And with colour left out -- a panel with none, or a player who cannot tell
// two of them apart -- the odd card is still alone in something: a colour
// round's odd card, and no other card, carries the mark, and holeDrawn()
// draws it on both of those and nowhere else, so on a colour panel in any
// other theme a colour round still asks the colour.
// And OddOneTimes.h: a saved blob of an unknown version starts over; the
// fastest per level is kept only when beaten and the chart is shown against
// the one before; bars scale to the longer time and never vanish; the
// seconds read to a tenth and never "0.0 s"; the gap between the two bars is
// counted in the tenths they are labelled with, and the heading says it.
#include "OddOneCourse.h"
#include "OddOneTimes.h"
#include "engine/Course.h"

#include <cstdio>
#include <cstring>

using namespace OddOneCourse;

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            if (failures < 40) {                                              \
                std::printf("FAIL %s:%d: %s -- ", __FILE__, __LINE__, #cond); \
                std::printf(__VA_ARGS__);                                     \
                std::printf("\n");                                            \
            }                                                                 \
        }                                                                     \
    } while (0)

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
};

/* What can be seen of a card, one attribute at a time. Colour is attribute
 * 0, so 1 and up are what is left on a panel without it, the hole last. */
constexpr int ATTRIBUTES = 5;
constexpr int HOLE = ATTRIBUTES - 1;
static int seen(const Card& c, int attribute) {
    switch (attribute) {
        case 0: return c.colour;
        case 1: return static_cast<int>(c.shape);
        case 2: return c.size;
        case 3: return c.shape == Shape::Triangle ? (c.upsideDown ? 1 : 0) : 2;
        default: return holeDrawn(c, false, false) ? 1 : 0;
    }
}

int main() {
    CHECK(shade(0xF9EA, true, 40) != 0xF9EA && shade(0xF9EA, false, 40) != 0xF9EA, "shade moves");
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        char line[64];
        CHECK(levelLine(level, line, sizeof(line)) <= LEVEL_LINE_MAX, "line fits: %s", line);
        Rng rng(level * 7919U);
        int place[CARDS] = {};
        int bigger = 0;
        int smaller = 0;
        int downOdd = 0;
        int upOdd = 0;
        int kinds[4] = {};
        int noisy = 0;
        const int rounds = 40000;
        for (int k = 0; k < rounds; ++k) {
            Round r;
            deal(level, rng.next(), r);
            CHECK(r.level == level && r.odd < CARDS, "round");
            ++place[r.odd];
            ++kinds[static_cast<int>(r.kind)];
            int alone = 0;
            bool oddAlone = false;
            bool oddAloneInKind = false;
            bool oddAloneWithoutColour = false;
            bool varied = false;
            for (int a = 0; a < ATTRIBUTES; ++a) {
                int distinct = 0;
                for (uint8_t i = 0; i < CARDS; ++i) {
                    int count = 0;
                    for (uint8_t j = 0; j < CARDS; ++j) {
                        if (seen(r.cards[i], a) == seen(r.cards[j], a)) ++count;
                    }
                    if (count == 1) {
                        CHECK(i == r.odd, "level %u card %u alone in attribute %d, odd is %u", level, i,
                              a, r.odd);
                        if (i == r.odd) {
                            oddAlone = true;
                            if (a == static_cast<int>(r.kind)) oddAloneInKind = true;
                            if (a != 0) oddAloneWithoutColour = true;
                        }
                        ++alone;
                    } else {
                        CHECK(count >= 3, "level %u attribute %d value shared by only %d", level, a,
                              count);
                    }
                    if (i != r.odd) {
                        bool first = true;
                        for (uint8_t j = 0; j < i; ++j) {
                            if (j != r.odd && seen(r.cards[i], a) == seen(r.cards[j], a)) first = false;
                        }
                        if (first) ++distinct;
                    }
                }
                if (distinct > 1) varied = true;
            }
            CHECK(oddAlone && oddAloneInKind, "level %u the odd card is alone in its kind", level);
            CHECK(oddAloneWithoutColour, "level %u kind %d can be answered only by colour", level,
                  static_cast<int>(r.kind));
            for (uint8_t i = 0; i < CARDS; ++i) {
                const Card& c = r.cards[i];
                const bool hole = i == r.odd && r.kind == Kind::Colour;
                CHECK((seen(c, HOLE) == 1) == hole,
                      "level %u card %u a hole only in a colour round's odd card", level, i);
                CHECK(holeDrawn(c, true, true) == hole && holeDrawn(c, false, true) == hole,
                      "level %u card %u the hole in the Colour-safe theme", level, i);
                CHECK(!holeDrawn(c, true, false),
                      "level %u card %u no hole where the colour can be seen", level, i);
            }
            for (uint8_t i = 0; i < CARDS; ++i) {
                CHECK(r.cards[i].size >= 6 && r.cards[i].size <= 19, "size readable");
            }
            const Card& odd = r.cards[r.odd];
            const Card& other = r.cards[(r.odd + 1) % CARDS];
            if (r.kind == Kind::Size) {
                if (odd.size > other.size) ++bigger; else ++smaller;
            }
            if (r.kind == Kind::Turn) {
                if (odd.upsideDown) ++downOdd; else ++upOdd;
            }
            if (varied) ++noisy;
            switch (level) {
                case 1: case 6: CHECK(r.kind == Kind::Colour, "level %u colour", level); break;
                case 2: CHECK(r.kind == Kind::Shape, "level 2 shape"); break;
                case 3: CHECK(r.kind == Kind::Size, "level 3 size"); break;
                case 4: CHECK(r.kind == Kind::Turn, "level 4 turn"); break;
                default: break;
            }
            if (level <= 6) CHECK(!varied, "level %u the other cards are alike", level);
            if (level == 7) CHECK(varied, "level 7 the other cards vary");
        }
        for (uint8_t i = 0; i < CARDS; ++i) {
            CHECK(place[i] * 100 > rounds * 9 && place[i] * 100 < rounds * 13, "level %u place %u %d",
                  level, i, place[i]);
        }
        if (bigger + smaller > 0) {
            CHECK(bigger * 100 > (bigger + smaller) * 40 && smaller * 100 > (bigger + smaller) * 40,
                  "level %u bigger %d smaller %d", level, bigger, smaller);
        }
        if (downOdd + upOdd > 0) {
            CHECK(downOdd * 100 > (downOdd + upOdd) * 40 && upOdd * 100 > (downOdd + upOdd) * 40,
                  "level %u down %d up %d", level, downOdd, upOdd);
        }
        std::printf("level %u %-17s kinds %d/%d/%d/%d  noisy %d\n", level, levelName(level), kinds[0],
                    kinds[1], kinds[2], kinds[3], noisy);
    }

    Course::Ladder ladder;
    ladder.start(LEVEL_COUNT, 0);
    for (int i = 0; i < 200; ++i) ladder.answer(true);
    CHECK(ladder.level() == LEVEL_COUNT, "climbs to the top");

    {
        using namespace OddOneTimes;
        Save save{};
        save.version = 7;
        save.mode = 1;
        save.bestMs[0] = 500;
        sanitise(save);
        CHECK(save.version == SAVE_VERSION && save.mode == 0 && save.bestMs[0] == 0,
              "an unknown blob starts over");
        save.mode = 9;
        sanitise(save);
        CHECK(modeOf(save) == Mode::Timed, "a bad mode is Timed");
        save.mode = 1;
        sanitise(save);
        CHECK(modeOf(save) == Mode::Practice, "Practice is kept");

        Result r = record(save, 3, 1500);
        CHECK(r.newBest && r.fastestMs == 0 && save.bestMs[2] == 1500, "first time is the fastest");
        r = record(save, 3, 1800);
        CHECK(!r.newBest && r.fastestMs == 1500 && save.bestMs[2] == 1500, "slower keeps the best");
        r = record(save, 3, 1200);
        CHECK(r.newBest && r.fastestMs == 1500 && save.bestMs[2] == 1200, "faster replaces it");
        r = record(save, 3, 1200);
        CHECK(!r.newBest, "a tie is not a new best");
        r = record(save, 0, 900);
        CHECK(r.newBest && save.bestMs[0] == 900, "level 0 is level 1");
        r = record(save, 99, 900);
        CHECK(r.newBest && save.bestMs[LEVEL_COUNT - 1] == 900, "past the top is the top level");
        CHECK(save.bestMs[1] == 0, "other levels untouched");

        CHECK(toMs(0) == 1 && toMs(999) == 1 && toMs(1500000) == 1500 && toMs(4000000000u) == 0xFFFF,
              "milliseconds clamp");
        CHECK(barWidth(1000, 1000, 96, 4) == 96, "the longer fills");
        CHECK(barWidth(500, 1000, 96, 4) == 48, "half is half");
        CHECK(barWidth(1, 60000, 96, 4) == 4, "never shorter than the least");
        CHECK(barWidth(700, 0, 96, 4) == 96, "nothing to compare fills");

        char text[16];
        seconds(1240, text, sizeof(text));
        CHECK(std::strcmp(text, "1.2 s") == 0, "1240 ms reads %s", text);
        seconds(1250, text, sizeof(text));
        CHECK(std::strcmp(text, "1.3 s") == 0, "1250 ms reads %s", text);
        seconds(20, text, sizeof(text));
        CHECK(std::strcmp(text, "0.1 s") == 0, "20 ms reads %s", text);
        seconds(0xFFFF, text, sizeof(text));
        CHECK(std::strcmp(text, "65.5 s") == 0, "the longest reads %s", text);

        /* The gap, in the tenths the bars are labelled with. */
        char head[40];
        Result g{1640, 1240, false};
        CHECK(gapTenths(g) == 4, "1.6 behind 1.2 is 4 tenths, got %d", gapTenths(g));
        CHECK(!chartHeading(g, head, sizeof(head)), "behind is not good news");
        CHECK(std::strcmp(head, "0.4 s behind your fastest") == 0, "behind reads %s", head);
        g = Result{940, 1240, true};
        CHECK(gapTenths(g) == -3, "0.9 ahead of 1.2 is -3, got %d", gapTenths(g));
        CHECK(chartHeading(g, head, sizeof(head)), "ahead is good news");
        CHECK(std::strcmp(head, "New fastest! 0.3 s faster") == 0, "ahead reads %s", head);
        g = Result{1210, 1240, true};
        CHECK(gapTenths(g) == 0 && chartHeading(g, head, sizeof(head)) &&
                  std::strcmp(head, "New fastest, only just!") == 0,
              "a hair faster reads %s", head);
        g = Result{1240, 1210, false};
        CHECK(!chartHeading(g, head, sizeof(head)) && std::strcmp(head, "Same as your fastest!") == 0,
              "a hair slower reads %s", head);
        g = Result{2140, 0, true};
        CHECK(chartHeading(g, head, sizeof(head)) && std::strcmp(head, "New fastest!") == 0,
              "the first reads %s", head);
        g = Result{12340, 2000, false};
        chartHeading(g, head, sizeof(head));
        CHECK(std::strcmp(head, "10.3 s behind your fastest") == 0, "a long gap reads %s", head);
        /* Every pair of times the bars can show: the gap and the two figures
         * agree, and the heading fits its buffer. */
        for (uint32_t you = 1; you <= 0xFFFF; you += 97) {
            for (uint32_t fast = 1; fast <= 0xFFFF; fast += 911) {
                const Result p{static_cast<uint16_t>(you), static_cast<uint16_t>(fast), you < fast};
                CHECK(gapTenths(p) == static_cast<int>(tenthsOf(p.youMs)) - tenthsOf(p.fastestMs),
                      "gap agrees with the figures");
                chartHeading(p, head, sizeof(head));
                CHECK(std::strlen(head) < 30, "heading %s fits", head);
            }
        }
    }

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
