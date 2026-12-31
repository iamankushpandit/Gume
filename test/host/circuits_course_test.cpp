// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: circuits

// Host-side test of src/games/CircuitSim.h and CircuitsCourse.h: the circuit
// arithmetic under Circuits, and every puzzle of its twelve levels. Both
// headers are pure C++, and this file is what proves it, since it will not
// compile otherwise.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I test/host/stage -I host/src -I src -I src/games -I host/shim test/host/circuits_course_test.cpp host/src/HostText.cpp host/src/HostLangUtf8.cpp host/src/HostLangStrings.cpp host/src/HostLangGlyphs.cpp src/ui/Lang.cpp src/ui/LangText.cpp -o circuits_course_test && ./circuits_course_test
//
// The arithmetic first: one bulb on one cell is bright, two on one path are
// dim, two side by side are both bright, two cells burn one bulb out, wire
// alone is a short, and a meter reads volts over ohms. Then, for every level
// and every puzzle dealt each of its four ways round: the board has one
// battery and no more sockets than the screen has room to think about; with
// its sockets empty it does not work; the answer the course carries does
// work and uses only parts on the tray; and EVERY way of filling the sockets
// from the tray gets a verdict whose line fits the screen. Nothing the
// player can build is left without something true to say about it. Last, the
// name on every part's button fits there in every language, measured in
// the typeface it is drawn in: French's switch once ran off the panel (issue
// 436).
#include "CircuitsCourse.h"
#include "engine/Course.h"
#include "HostTextRun.h"
#include "ui/Lang.h"

#include <cstdio>
#include <cstring>

using namespace CircuitsCourse;
using Circuit::Board;
using Circuit::EDGES;
using Circuit::Part;
using Circuit::Sim;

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

static Board ring(Part top, Part right, Part bottom, uint8_t volts) {
    Board b;
    for (uint8_t e = 0; e < EDGES; ++e) {
        b.part[e] = Part::None;
        b.slot[e] = false;
    }
    b.volts = volts;
    b.part[Circuit::vEdge(0, 0)] = Part::Cell;
    b.part[Circuit::hEdge(0, 0)] = top;
    b.part[Circuit::vEdge(0, 1)] = right;
    b.part[Circuit::hEdge(1, 0)] = bottom;
    return b;
}

static void testArithmetic() {
    Sim s;
    Circuit::solve(ring(Part::Wire, Part::Bulb, Part::Wire, 3), true, s);
    CHECK(s.bright == 1 && s.dim == 0 && !s.shorted, "one bulb, one cell");
    Circuit::solve(ring(Part::Bulb, Part::Bulb, Part::Wire, 3), true, s);
    CHECK(s.bright == 0 && s.dim == 2, "two bulbs on one path");
    Circuit::solve(ring(Part::Bulb, Part::Bulb, Part::Wire, 6), true, s);
    CHECK(s.bright == 2, "two bulbs, twice the voltage");
    Circuit::solve(ring(Part::Wire, Part::Bulb, Part::Wire, 6), true, s);
    CHECK(s.blown == 1 && s.bright == 0, "one bulb on two cells burns out");
    Circuit::solve(ring(Part::Wire, Part::Wire, Part::Wire, 3), true, s);
    CHECK(s.shorted && s.lit() == 0, "wire alone is a short");
    Circuit::solve(ring(Part::Wire, Part::Gap, Part::Wire, 3), true, s);
    CHECK(!s.flowing && !s.shorted, "a gap stops everything");
    Circuit::solve(ring(Part::Switch, Part::Bulb, Part::Wire, 3), false, s);
    CHECK(s.lit() == 0 && !s.flowing, "an open switch is a gap");
    Circuit::solve(ring(Part::Switch, Part::Bulb, Part::Wire, 3), true, s);
    CHECK(s.bright == 1, "a closed switch is a wire");
    Circuit::solve(ring(Part::Eraser, Part::Bulb, Part::Wire, 3), true, s);
    CHECK(s.lit() == 0, "an eraser does not conduct");
    Circuit::solve(ring(Part::Coin, Part::Bulb, Part::Wire, 3), true, s);
    CHECK(s.bright == 1, "a coin conducts");
    Circuit::solve(ring(Part::Meter, Part::R3, Part::Wire, 6), true, s);
    CHECK(s.meterMilliAmps == 2000, "6 V over 3 ohm reads %ld mA", static_cast<long>(s.meterMilliAmps));
    Circuit::solve(ring(Part::Meter, Part::R4, Part::R2, 9), true, s);
    CHECK(s.meterMilliAmps == 1500, "9 V over 4+2 ohm reads %ld mA", static_cast<long>(s.meterMilliAmps));
    CHECK(s.live(Circuit::hEdge(0, 0)) && !s.live(Circuit::hEdge(2, 2)), "live is where current is");

    /* Two resistors side by side, the meter in the line that feeds both. */
    Board b = ring(Part::Meter, Part::R6, Part::Wire, 6);
    b.part[Circuit::hEdge(0, 1)] = Part::Wire;
    b.part[Circuit::vEdge(0, 2)] = Part::R6;
    b.part[Circuit::hEdge(1, 1)] = Part::Wire;
    Circuit::solve(b, true, s);
    CHECK(s.meterMilliAmps == 2000, "6 V over 6||6 reads %ld mA", static_cast<long>(s.meterMilliAmps));

    char buf[16];
    formatAmps(2000, buf, sizeof(buf));
    CHECK(strcmp(buf, "2 A") == 0, "%s", buf);
    formatAmps(1500, buf, sizeof(buf));
    CHECK(strcmp(buf, "1.5 A") == 0, "%s", buf);
    formatAmps(2727, buf, sizeof(buf));
    CHECK(strcmp(buf, "2.73 A") == 0, "%s", buf);
    formatAmps(999, buf, sizeof(buf));
    CHECK(strcmp(buf, "1 A") == 0, "%s", buf);
}

static bool onTray(const Question& q, Part p) {
    if (p == Part::Gap) return true;
    if (p == Part::CellRev) p = Part::Cell;
    for (uint8_t i = 0; i < q.trayCount; ++i) {
        if (q.tray[i] == p) return true;
    }
    return false;
}

/* Everything a socket can be made to hold from this tray. */
static uint8_t choices(const Question& q, Part* out) {
    uint8_t n = 0;
    out[n++] = Part::Gap;
    for (uint8_t i = 0; i < q.trayCount; ++i) {
        out[n++] = q.tray[i];
        if (q.tray[i] == Part::Cell) out[n++] = Part::CellRev;
    }
    return n;
}

static void testPuzzle(uint8_t level, uint16_t item) {
    Question q;
    make(level, item, q);

    uint8_t slots[EDGES];
    uint8_t slotCount = 0;
    uint8_t cells = 0;
    for (uint8_t e = 0; e < EDGES; ++e) {
        if (q.board.slot[e]) {
            slots[slotCount++] = e;
            CHECK(q.board.part[e] == Part::Gap, "L%u #%u: a socket starts empty", level, item);
            CHECK(onTray(q, q.solution[e]), "L%u #%u: the answer uses a part not offered", level, item);
        } else {
            CHECK(q.solution[e] == q.board.part[e], "L%u #%u: the answer moves a fixed part", level, item);
            if (Circuit::isCell(q.board.part[e])) ++cells;
        }
    }
    CHECK(cells == 1, "L%u #%u: %u batteries", level, item, cells);
    CHECK(slotCount >= 1 && slotCount <= 4, "L%u #%u: %u sockets", level, item, slotCount);
    CHECK(q.trayCount >= 1, "L%u #%u: an empty tray", level, item);
    CHECK(strlen(q.text) <= MAX_TEXT, "L%u #%u: '%s' is too long", level, item, q.text);

    Sim on, off;
    CHECK(judge(q.board, q.goal, on, off) != Verdict::Works,
          "L%u #%u: works with nothing placed", level, item);

    Board solved = q.board;
    for (uint8_t e = 0; e < EDGES; ++e) solved.part[e] = q.solution[e];
    const Verdict answer = judge(solved, q.goal, on, off);
    CHECK(answer == Verdict::Works, "L%u #%u: the course's answer gets verdict %u",
          level, item, static_cast<unsigned>(answer));

    /* Every circuit the player can build. */
    Part options[2 * MAX_TRAY + 1];
    const uint8_t n = choices(q, options);
    uint8_t pick[EDGES] = {};
    uint32_t working = 0;
    uint32_t built = 0;
    char line[96];
    for (;;) {
        Board b = q.board;
        for (uint8_t i = 0; i < slotCount; ++i) b.part[slots[i]] = options[pick[i]];
        const Verdict v = judge(b, q.goal, on, off);
        ++built;
        if (v == Verdict::Works) ++working;
        verdictLine(level, v, q.goal, on, line, sizeof(line));
        CHECK(strlen(line) > 0 && strlen(line) <= MAX_TEXT, "L%u #%u: '%s' is too long", level, item, line);
        uint8_t i = 0;
        while (i < slotCount && ++pick[i] == n) pick[i++] = 0;
        if (i == slotCount) break;
    }
    CHECK(working >= 1, "L%u #%u: nothing works", level, item);
    CHECK(working * 2 <= built, "L%u #%u: %lu of %lu circuits work", level, item,
          static_cast<unsigned long>(working), static_cast<unsigned long>(built));
    if (item % MIRRORS == 0) {
        std::printf("  L%-2u #%-2u %lu of %lu circuits work   %s\n", level, item,
                    static_cast<unsigned long>(working), static_cast<unsigned long>(built), q.text);
    }
}

int main() {
    testArithmetic();

    char line[96];
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        const uint16_t pool = poolSize(level);
        CHECK(pool >= 12 && pool <= Course::QuestionDeck::MAX_ITEMS, "level %u pool %u", level, pool);
        levelLine(level, line, sizeof(line));
        CHECK(strlen(line) <= MAX_TEXT, "'%s' is too long", line);
        std::printf("%s (%u puzzles)\n", line, pool);
        for (uint16_t item = 0; item < pool; ++item) testPuzzle(level, item);

        /* The lesson before it: a card for every part the level brings in,
         * each a part that can be drawn and words that fit the card. */
        const Lesson& lesson = lessonOf(level);
        CHECK(lesson.count >= 1 && lesson.count <= MAX_CARDS, "L%u has %u cards", level, lesson.count);
        for (uint8_t c = 0; c < lesson.count && c < MAX_CARDS; ++c) {
            const Card& card = lesson.cards[c];
            CHECK(card.part != Part::None, "L%u card %u shows nothing", level, c);
            CHECK(card.name && strlen(card.name) >= 1 && strlen(card.name) <= MAX_CARD_NAME,
                  "L%u card %u name", level, c);
            CHECK(card.does && strlen(card.does) >= 1 && strlen(card.does) <= MAX_CARD_TEXT,
                  "L%u card %u: '%s' is too long", level, c, card.does);
            CHECK(card.more && strlen(card.more) >= 1 && strlen(card.more) <= MAX_CARD_TEXT,
                  "L%u card %u: '%s' is too long", level, c, card.more);
        }
    }

    /* Every part a puzzle puts on its tray has been on a card by then:
     * nobody is handed a part they were never shown. */
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        for (uint16_t item = 0; item < poolSize(level); ++item) {
            Question q;
            make(level, item, q);
            for (uint8_t t = 0; t < q.trayCount; ++t) {
                const Part want = q.tray[t];
                bool met = false;
                for (uint8_t l = 1; l <= level && !met; ++l) {
                    const Lesson& lesson = lessonOf(l);
                    for (uint8_t c = 0; c < lesson.count; ++c) {
                        const Part shown = lesson.cards[c].part;
                        if (shown == want || (Circuit::isCell(shown) && Circuit::isCell(want)) ||
                            (Circuit::resistorOhms(shown) > 0 && Circuit::resistorOhms(want) > 0)) {
                            met = true;
                        }
                    }
                }
                CHECK(met, "L%u #%u: %s is on the tray and on no card", level, item, partName(want));
            }
        }
    }

    /* The four ways round are four different boards. */
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        for (uint16_t base = 0; base < poolSize(level); base += MIRRORS) {
            for (uint8_t a = 0; a < MIRRORS; ++a) {
                for (uint8_t b = a + 1; b < MIRRORS; ++b) {
                    Question qa, qb;
                    make(level, base + a, qa);
                    make(level, base + b, qb);
                    CHECK(memcmp(qa.board.part, qb.board.part, sizeof(qa.board.part)) != 0,
                          "L%u #%u and #%u are one board", level, base + a, base + b);
                }
            }
        }
    }

    bool onTray[32] = {};
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        for (uint16_t item = 0; item < poolSize(level); ++item) {
            Question q;
            make(level, item, q);
            for (uint8_t i = 0; i < q.trayCount; ++i) onTray[static_cast<uint8_t>(q.tray[i])] = true;
        }
    }
    /* In the typeface Linux and Android draw, a caption's capital being seven
     * rows of the canvas, at every size from the canvas itself to eight times
     * it, where each letter's width is rounded to the panel's own pixels. */
    for (uint8_t id = 0; id < static_cast<uint8_t>(Lang::Id::Count); ++id) {
        Lang::setCurrent(static_cast<Lang::Id>(id));
        for (uint8_t p = 0; p < 32; ++p) {
            if (!onTray[p]) continue;
            const Part part = static_cast<Part>(p);
            const char* name = part == Part::Switch      ? Lang::trc("a part's button", "Switch")
                               : Circuit::isCell(part) ? Lang::trc("a part's button", "Cell")
                               : part == Part::Bulb     ? Lang::trc("a part's button", "Bulb")
                               : part == Part::Eraser   ? Lang::trc("a part's button", "Eraser")
                                                       : Lang::tr(partName(part));
            for (int capPx = 7; capPx <= 56; ++capPx) {
                const int wide = HostTextRun::width(name, capPx);
                const int room = (TRAY_NAME_ROOM * capPx + 6) / 7;   // in whole pixels of the panel, as `wide` is
                CHECK(wide > 0 && wide <= room,
                      "%s, language %u: %.1f pixels wide on a part's button, capitals %d high", partName(part), id,
                      wide * 7.0 / capPx, capPx);
            }
        }
    }
    Lang::setCurrent(Lang::Id::English);

    Course::Ladder ladder;
    ladder.start(LEVEL_COUNT, 0);
    for (int i = 0; i < 200; ++i) ladder.answer(true);
    CHECK(ladder.level() == LEVEL_COUNT, "climbs to the top");

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
