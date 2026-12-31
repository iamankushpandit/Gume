// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The course under Circuits: twelve levels, from "current needs a closed
 * loop" to resistors side by side read on a meter, and the puzzles each one
 * sets. Pure C++ like CircuitSim.h; test/host/circuits_course_test.cpp builds
 * and proves it.
 *
 * A puzzle is a picture of the lattice, five rows of seven characters:
 *
 *     "o-o?o-o"     junction, edge, junction, edge, junction, edge, junction
 *     "B . . L"     the four edges going down from that row
 *     "o.o.o.o"
 *     "| . . |"
 *     "o-o-o-o"
 *
 *   .  nothing        - |  wire         ?  a socket the player fills
 *   B  the battery, + at the left or upper end      b  + at the other end
 *   L  bulb   S  switch   A  ammeter   1 2 3 4 6  a resistor of that many ohms
 *
 * with it one answer (a part for each socket in reading order), the parts
 * offered, and what the powered circuit has to do. Every puzzle is dealt four
 * ways round -- as drawn, mirrored left to right, top to bottom, and both --
 * so a level of three pictures is twelve puzzles. */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "CircuitSim.h"
#include "ui/Lang.h"

namespace CircuitsCourse {

using Circuit::Board;
using Circuit::EDGES;
using Circuit::Part;
using Circuit::Sim;

constexpr uint8_t LEVEL_COUNT = 12;
constexpr uint8_t MAX_TRAY = 4;
constexpr uint8_t MIRRORS = 4;
constexpr uint8_t ANY = 0xFF;
/* The longest line the screen has room for under its header. */
constexpr uint8_t MAX_TEXT = 38;

struct Goal {
    uint8_t bright;       // bulbs at full brightness with every switch closed
    uint8_t dim;          // bulbs lit but not fully
    uint8_t litOff;       // bulbs still lit with every switch open, or ANY
    uint16_t milliAmps;   // what the meter must read, or 0
};

struct Puzzle {
    const char* rows[5];
    const char* solution;
    const char* tray;
    Goal goal;
    uint8_t volts;
    const char* text;
};

struct Level {
    const char* name;
    const char* fact;          // said when a circuit works
    const Puzzle* puzzles;
    uint8_t count;
};

/* 1. A loop with one gap in it. */
constexpr Puzzle LOOP[] = {
    {{"o-o?o.o", "B . L .", "o-o-o.o", ". . . .", "o.o.o.o"}, "w", "w",
     {1, 0, ANY, 0}, 3, Lang::key("Close the gap to light the bulb.")},
    {{"o-o-o-o", "B . . L", "o.o.o.o", "| . . ?", "o-o-o-o"}, "w", "w",
     {1, 0, ANY, 0}, 3, Lang::key("Close the gap to light the bulb.")},
    {{"o-oLo-o", "| . . |", "o.o.o.o", "B . . ?", "o-o-o-o"}, "w", "w",
     {1, 0, ANY, 0}, 3, Lang::key("Close the gap to light the bulb.")},
};

/* 2. More gaps than are needed: one leads nowhere, one is a short cut round
 *    the bulb. */
constexpr Puzzle GAPS[] = {
    {{"o?o-o-o", "B . . L", "o.o.o.o", "| . . |", "o-o?o-o"}, "ww", "w",
     {1, 0, ANY, 0}, 3, Lang::key("Close every gap to light the bulb.")},
    {{"o-o?o-o", "B ? . L", "o-o-o-o", ". . . .", "o.o.o.o"}, "w_", "w",
     {1, 0, ANY, 0}, 3, Lang::key("Light the bulb. One gap is a trap!")},
    {{"o?o-o?o", "B . L .", "o-o-o.o", ". . . .", "o.o.o.o"}, "w_", "w",
     {1, 0, ANY, 0}, 3, Lang::key("Light the bulb. Which gap matters?")},
};

/* 3. Conductors and insulators. */
constexpr Puzzle CONDUCT[] = {
    {{"o-o?o.o", "B . L .", "o-o-o.o", ". . . .", "o.o.o.o"}, "k", "ket",
     {1, 0, ANY, 0}, 3, Lang::key("Which one lets the current through?")},
    {{"o-o-o-o", "B . . L", "o.o.o.o", "| . . ?", "o-o-o-o"}, "n", "ent",
     {1, 0, ANY, 0}, 3, Lang::key("Which one lets the current through?")},
    {{"o-oLo-o", "| . . |", "o.o.o.o", "B . . ?", "o-o-o-o"}, "k", "tek",
     {1, 0, ANY, 0}, 3, Lang::key("Which one lets the current through?")},
    {{"o-o-o?o", "B . . |", "o.o.o.o", "| . . L", "o-o-o-o"}, "n", "netk",
     {1, 0, ANY, 0}, 3, Lang::key("Which one lets the current through?")},
};

/* 4. A switch has to sit in the loop it controls. */
constexpr Puzzle SWITCH[] = {
    {{"o-o?o-o", "B . . L", "o.o.o.o", "| . . |", "o-o?o-o"}, "sw", "ws",
     {1, 0, 0, 0}, 3, Lang::key("Add a switch that turns the bulb off.")},
    {{"o?o-o?o", "B . L .", "o-o-o.o", ". . . .", "o.o.o.o"}, "s_", "ws",
     {1, 0, 0, 0}, 3, Lang::key("Add a switch that turns the bulb off.")},
    {{"o-o?o-o", "B ? . L", "o-o-o-o", ". . . .", "o.o.o.o"}, "s_", "ws",
     {1, 0, 0, 0}, 3, Lang::key("Add a switch that turns the bulb off.")},
};

/* 5. The loop needs something to light, and wire alone is a short. */
constexpr Puzzle BULB[] = {
    {{"o-o?o-o", "B . . ?", "o.o.o.o", "| . . |", "o-o-o-o"}, "lw", "wl",
     {1, 0, ANY, 0}, 3, Lang::key("No bulb yet! Light one, bright.")},
    {{"o-oSo-o", "B . . ?", "o-o?o-o", ". . . .", "o.o.o.o"}, "lw", "wl",
     {1, 0, ANY, 0}, 3, Lang::key("No bulb yet! Light one, bright.")},
    {{"o-o-o.o", "B ? ? .", "o-o-o.o", ". . . .", "o.o.o.o"}, "l_", "wl",
     {1, 0, ANY, 0}, 3, Lang::key("No bulb yet! Light one, bright.")},
};

/* 6. Series: two bulbs on one path share the voltage. */
constexpr Puzzle SERIES[] = {
    {{"o-o?o-o", "B . . L", "o.o.o.o", "| . . |", "o-o?o-o"}, "lw", "wl",
     {0, 2, ANY, 0}, 3, Lang::key("Put two bulbs on one path.")},
    {{"o?o-o?o", "B . . |", "o.o.o.o", "| . . |", "o-o?o-o"}, "llw", "wl",
     {0, 2, ANY, 0}, 3, Lang::key("Put two bulbs on one path.")},
    {{"o-o?o-o", "B . . ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "ll", "wl",
     {0, 2, ANY, 0}, 3, Lang::key("Put two bulbs on one path.")},
};

/* 7. Parallel: a path each, and each gets the whole voltage. */
constexpr Puzzle PARALLEL[] = {
    {{"o-o-o.o", "B ? ? .", "o-o-o.o", ". . . .", "o.o.o.o"}, "ll", "wl",
     {2, 0, ANY, 0}, 3, Lang::key("Light two bulbs, both bright.")},
    {{"o-o-o?o", "B . L ?", "o-o-o?o", ". . . .", "o.o.o.o"}, "wlw", "wl",
     {2, 0, ANY, 0}, 3, Lang::key("Light two bulbs, both bright.")},
    {{"o-o-o-o", "B . ? ?", "o.o.o.o", "| . | |", "o-o-o-o"}, "ll", "wl",
     {2, 0, ANY, 0}, 3, Lang::key("Light two bulbs, both bright.")},
};

/* 8. Cells in a row add their voltage, the right way round -- and too much
 *    of it burns a bulb out. */
constexpr Puzzle CELLS[] = {
    {{"o-oLo-o", "B . . L", "o.o.o.o", "| . . |", "o-o?o-o"}, "c", "wc",
     {2, 0, ANY, 0}, 3, Lang::key("Too dim! Add a cell to help.")},
    {{"o?o-o-o", "B . . L", "o.o.o.o", "| . . |", "o-o?o-o"}, "lc", "wlc",
     {2, 0, ANY, 0}, 3, Lang::key("Two bright bulbs on one path.")},
    {{"o-o?o-o", "B . . L", "o-o-o-o", ". . . .", "o.o.o.o"}, "w", "wc",
     {1, 0, ANY, 0}, 3, Lang::key("Light the bulb. Do not burn it out.")},
    {{"o?oLo-o", "B . . L", "o.o.o.o", "? . . |", "o-o?o-o"}, "lcc", "wlc",
     {3, 0, ANY, 0}, 3, Lang::key("Three bright bulbs on one path.")},
};

/* 9. A switch controls its own path and nothing else. */
constexpr Puzzle CONTROL[] = {
    {{"o-o-o-o", "B . ? ?", "o.o.o.o", "| . ? ?", "o-o-o-o"}, "llws", "wls",
     {2, 0, 1, 0}, 3, Lang::key("One bulb stays on. One switches off.")},
    {{"o-o-o-o", "B ? ? ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "lll", "wl",
     {3, 0, ANY, 0}, 3, Lang::key("Light three bulbs, all bright.")},
    {{"o?o-o-o", "B . ? ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "sll", "wls",
     {2, 0, 0, 0}, 3, Lang::key("One switch for two bright bulbs.")},
    {{"o?o?o-o", "B . . ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "sll", "wls",
     {0, 2, 0, 0}, 3, Lang::key("Two dim bulbs and one switch.")},
};

/* 10. A resistor takes its share of the voltage. */
constexpr Puzzle RESIST[] = {
    {{"o-o?o-o", "B . . L", "o-o-o-o", ". . . .", "o.o.o.o"}, "3", "w3",
     {0, 1, ANY, 0}, 3, Lang::key("Make the bulb glow dim.")},
    {{"o-o-o-o", "B . . L", "o.o.o.o", "| . . ?", "o-o-o-o"}, "3", "w36",
     {1, 0, ANY, 0}, 6, Lang::key("6 V is too much. Protect the bulb.")},
    {{"o-oLo-o", "| . . |", "o.o.o.o", "B . . ?", "o-o-o-o"}, "6", "w36",
     {1, 0, ANY, 0}, 9, Lang::key("9 V is too much. Protect the bulb.")},
    {{"o?o-o?o", "B . . L", "o-o-o-o", ". . . .", "o.o.o.o"}, "33", "w3",
     {1, 0, ANY, 0}, 9, Lang::key("9 V is too much. Protect the bulb.")},
    {{"o-oLo-o", "B . . L", "o.o.o.o", "| . . |", "o-o?o-o"}, "6", "w36",
     {2, 0, ANY, 0}, 12, Lang::key("12 V. Light both bulbs, bright.")},
};

/* 11. Ohm's law: amps = volts / ohms, and ohms in a row add. */
constexpr Puzzle OHM[] = {
    {{"o-oAo-o", "B . . ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "3", "236",
     {0, 0, ANY, 2000}, 6, Lang::key("Make the meter read 2 A.")},
    {{"o-oAo-o", "B . . |", "o.o.o.o", "| . . ?", "o-o-o-o"}, "4", "2346",
     {0, 0, ANY, 3000}, 12, Lang::key("Make the meter read 3 A.")},
    {{"o?oAo?o", "B . . |", "o-o-o-o", ". . . .", "o.o.o.o"}, "24", "w24",
     {0, 0, ANY, 1000}, 6, Lang::key("Make the meter read 1 A.")},
    {{"o-oAo-o", "B . . 2", "o.o.o.o", "| . . ?", "o-o-o-o"}, "4", "246",
     {0, 0, ANY, 2000}, 12, Lang::key("Make the meter read 2 A.")},
    {{"o-o?o-o", "B . . A", "o-o-o-o", ". . . .", "o.o.o.o"}, "6", "236",
     {0, 0, ANY, 1500}, 9, Lang::key("Make the meter read 1.5 A.")},
};

/* 12. Resistors side by side: every path adds its own current. */
constexpr Puzzle NETWORK[] = {
    {{"oAo-o-o", "B . ? ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "66", "6",
     {0, 0, ANY, 2000}, 6, Lang::key("Make the meter read 2 A.")},
    {{"o-o-o-o", "B . ? ?", "o.o.o.o", "| . | |", "oAo-o-o"}, "6z", "6z",
     {0, 0, ANY, 3000}, 12, Lang::key("Make the meter read 3 A.")},
    {{"oAo-o-o", "B ? ? ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "666", "6",
     {0, 0, ANY, 3000}, 6, Lang::key("Make the meter read 3 A.")},
    {{"oAo2o-o", "B . ? ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "44", "46",
     {0, 0, ANY, 3000}, 12, Lang::key("Make the meter read 3 A.")},
    {{"oAo?o-o", "B . ? ?", "o-o-o-o", ". . . .", "o.o.o.o"}, "366", "w36",
     {0, 0, ANY, 2000}, 12, Lang::key("Make the meter read 2 A.")},
};

template <uint8_t N>
constexpr uint8_t countOf(const Puzzle (&)[N]) { return N; }

constexpr Level LEVELS[LEVEL_COUNT] = {
    {Lang::key("Close the loop"), Lang::key("Current needs a closed loop."), LOOP, countOf(LOOP)},
    {Lang::key("Mind the gaps"), Lang::key("One gap anywhere stops the current."), GAPS, countOf(GAPS)},
    {Lang::key("What conducts?"), Lang::key("Metal lets the current through."), CONDUCT, countOf(CONDUCT)},
    {Lang::key("Add a switch"), Lang::key("A switch opens and closes the loop."), SWITCH, countOf(SWITCH)},
    {Lang::key("Add the bulb"), Lang::key("The bulb slows the current down."), BULB, countOf(BULB)},
    {Lang::key("One path"), Lang::key("On one path, bulbs share the voltage."), SERIES, countOf(SERIES)},
    {Lang::key("Two paths"), Lang::key("Each path gets the whole voltage."), PARALLEL, countOf(PARALLEL)},
    {Lang::key("More cells"), Lang::key("Cells in a row add their voltage."), CELLS, countOf(CELLS)},
    {Lang::key("Switch it"), Lang::key("A switch controls its own path."), CONTROL, countOf(CONTROL)},
    {Lang::key("Resistors"), Lang::key("A resistor takes some of the voltage."), RESIST, countOf(RESIST)},
    {Lang::key("Ohm's law"), Lang::key("Amps = volts / ohms."), OHM, countOf(OHM)},
    {Lang::key("Side by side"), Lang::key("Every path adds its own current."), NETWORK, countOf(NETWORK)},
};

constexpr uint8_t clampLevel(uint8_t level) {
    return level < 1 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
constexpr const Level& levelOf(uint8_t level) { return LEVELS[clampLevel(level) - 1]; }
constexpr uint16_t poolSize(uint8_t level) {
    return static_cast<uint16_t>(levelOf(level).count * MIRRORS);
}
/* From "More cells" on, how many volts the battery gives is part of the
 * question; before that it is a number in the way. */
constexpr bool showsVolts(uint8_t level) { return level >= 8; }

inline void levelLine(uint8_t level, char* out, size_t size, Lang::Words tr = Lang::asIs) {
    snprintf(out, size, tr("Level %u: %s"), static_cast<unsigned>(clampLevel(level)),
             tr(levelOf(level).name));
}

/* What a level shows before its first puzzle: the parts it brings in, one
 * card each -- the part as it is drawn on the board, what it is called and
 * what it does. A player meets a part here before being asked to use it. */
struct Card {
    Part part;
    uint8_t glow;           // how a bulb is shown: Circuit::GLOW_OFF, _DIM, _BRIGHT
    const char* name;
    const char* does;       // two lines, MAX_CARD_TEXT letters each at most
    const char* more;
};
constexpr uint8_t MAX_CARDS = 4;
constexpr uint8_t MAX_CARD_TEXT = 38;
constexpr uint8_t MAX_CARD_NAME = 13;

struct Lesson {
    uint8_t count;
    Card cards[MAX_CARDS];
};

constexpr Lesson LESSONS[LEVEL_COUNT] = {
    {3, {{Part::Cell, Circuit::GLOW_OFF, Lang::key("Cell"), Lang::key("A cell pushes current round a loop."),
          Lang::key("The long plate is its + end.")},
         {Part::Wire, Circuit::GLOW_OFF, Lang::key("Wire"), Lang::key("Wire carries the current."),
          Lang::key("It joins one part to the next.")},
         {Part::Bulb, Circuit::GLOW_OFF, Lang::key("Bulb"), Lang::key("A bulb lights up when current"),
          Lang::key("flows through it.")}}},
    {1, {{Part::Gap, Circuit::GLOW_OFF, Lang::key("Gap"), Lang::key("A gap is a break in the loop."),
          Lang::key("Current cannot jump across it.")}}},
    {4, {{Part::Coin, Circuit::GLOW_OFF, Lang::key("Coin"), Lang::key("A coin is metal."),
          Lang::key("Metal conducts: current gets through.")},
         {Part::Nail, Circuit::GLOW_OFF, Lang::key("Nail"), Lang::key("A nail is metal too."),
          Lang::key("It conducts, just like wire.")},
         {Part::Eraser, Circuit::GLOW_OFF, Lang::key("Eraser"), Lang::key("An eraser is rubber."),
          Lang::key("Rubber insulates: no current.")},
         {Part::Stick, Circuit::GLOW_OFF, Lang::key("Stick"), Lang::key("A stick is wood."),
          Lang::key("Wood insulates as well.")}}},
    {1, {{Part::Switch, Circuit::GLOW_OFF, Lang::key("Switch"), Lang::key("A switch opens and closes the loop."),
          Lang::key("Closed, current flows. Open, it stops.")}}},
    {2, {{Part::Bulb, Circuit::GLOW_BRIGHT, Lang::key("Bulb"), Lang::key("A bulb holds the current back"),
          Lang::key("and turns it into light.")},
         {Part::Wire, Circuit::GLOW_OFF, Lang::key("Short circuit"), Lang::key("Wire alone holds nothing back."),
          Lang::key("Too much current flows: a short.")}}},
    {1, {{Part::Bulb, Circuit::GLOW_DIM, Lang::key("One path"), Lang::key("Bulbs in a row share one path."),
          Lang::key("They share the push, so they are dim.")}}},
    {1, {{Part::Bulb, Circuit::GLOW_BRIGHT, Lang::key("Two paths"), Lang::key("Bulbs side by side get a path each."),
          Lang::key("Each gets the whole push: bright.")}}},
    {2, {{Part::Cell, Circuit::GLOW_OFF, Lang::key("Cells"), Lang::key("Each cell pushes with 3 volts."),
          Lang::key("In a row, facing one way, they add.")},
         {Part::CellRev, Circuit::GLOW_OFF, Lang::key("Turned round"), Lang::key("A cell facing the other way"),
          Lang::key("pushes back and takes 3 volts away.")}}},
    {1, {{Part::Switch, Circuit::GLOW_OFF, Lang::key("Switch"), Lang::key("A switch stops only its own path."),
          Lang::key("Put it where the current must pass.")}}},
    {1, {{Part::R3, Circuit::GLOW_OFF, Lang::key("Resistor"), Lang::key("A resistor holds current back."),
          Lang::key("More ohms, less current.")}}},
    {1, {{Part::Meter, Circuit::GLOW_OFF, Lang::key("Ammeter"), Lang::key("An ammeter counts current, in amps."),
          Lang::key("Amps = volts / ohms.")}}},
    {1, {{Part::R6, Circuit::GLOW_OFF, Lang::key("Side by side"), Lang::key("Each resistor carries its own current."),
          Lang::key("Add them up for the total.")}}},
};

constexpr const Lesson& lessonOf(uint8_t level) { return LESSONS[clampLevel(level) - 1]; }

constexpr Part partFor(char c) {
    return c == 'w' ? Part::Wire : c == 'l' ? Part::Bulb : c == 's' ? Part::Switch
         : c == 'c' ? Part::Cell : c == 'C' ? Part::CellRev : c == 'k' ? Part::Coin
         : c == 'n' ? Part::Nail : c == 'e' ? Part::Eraser : c == 't' ? Part::Stick
         : c == '1' ? Part::R1 : c == '2' ? Part::R2 : c == '3' ? Part::R3
         : c == '4' ? Part::R4 : c == '6' ? Part::R6 : c == 'z' ? Part::R12
         : Part::Gap;
}

/* What a part is called on its button: six letters at most, and in a
 * translation no wider than TRAY_NAME_ROOM, in pixels of the canvas, which is
 * what is left between the part's picture and the button's frame. A switch,
 * a cell in Russian, a bulb and an eraser in Portuguese are wider, so each has a form of its
 * own ("a part's button" in lang/); the lesson's card says the whole word.
 * circuits_course_test.cpp measures every language. */
constexpr int TRAY_NAME_ROOM = 38;
inline const char* partName(Part p) {
    switch (p) {
        case Part::Wire: return Lang::key("Wire");
        case Part::Bulb: return Lang::key("Bulb");
        case Part::Switch: return Lang::key("Switch");
        case Part::Cell:
        case Part::CellRev: return Lang::key("Cell");
        case Part::Coin: return Lang::key("Coin");
        case Part::Nail: return Lang::key("Nail");
        case Part::Eraser: return Lang::key("Eraser");
        case Part::Stick: return Lang::key("Stick");
        case Part::R1: return Lang::key("1 ohm");
        case Part::R2: return Lang::key("2 ohm");
        case Part::R3: return Lang::key("3 ohm");
        case Part::R4: return Lang::key("4 ohm");
        case Part::R6: return Lang::key("6 ohm");
        case Part::R12: return Lang::key("12 ohm");
        default: return "";
    }
}

struct Question {
    Board board;               // the sockets empty
    Part solution[EDGES];      // one answer: a part for every socket
    Part tray[MAX_TRAY];
    uint8_t trayCount;
    Goal goal;
    const char* text;
};

constexpr Part fixedPart(char c) {
    return (c == '-' || c == '|') ? Part::Wire : c == 'B' ? Part::Cell
         : c == 'b' ? Part::CellRev : c == 'L' ? Part::Bulb : c == 'S' ? Part::Switch
         : c == 'A' ? Part::Meter : c == '?' ? Part::Gap
         : (c >= '1' && c <= '6') ? partFor(c) : Part::None;
}

constexpr Part flipped(Part p) {
    return p == Part::Cell ? Part::CellRev : p == Part::CellRev ? Part::Cell : p;
}

/* Where an edge lands when the lattice is mirrored, and whether its two
 * ends change places (which turns a cell round). */
inline uint8_t mirrored(uint8_t edge, bool leftRight, bool topBottom, bool& swapsEnds) {
    using namespace Circuit;
    swapsEnds = false;
    if (isHorizontal(edge)) {
        uint8_t row = edge / (COLS - 1);
        uint8_t col = edge % (COLS - 1);
        if (leftRight) {
            col = static_cast<uint8_t>(COLS - 2 - col);
            swapsEnds = true;
        }
        if (topBottom) row = static_cast<uint8_t>(ROWS - 1 - row);
        return hEdge(row, col);
    }
    uint8_t row = static_cast<uint8_t>((edge - H_EDGES) / COLS);
    uint8_t col = static_cast<uint8_t>((edge - H_EDGES) % COLS);
    if (leftRight) col = static_cast<uint8_t>(COLS - 1 - col);
    if (topBottom) {
        row = static_cast<uint8_t>(ROWS - 2 - row);
        swapsEnds = true;
    }
    return vEdge(row, col);
}

/* Puzzle number `item` of a level: which picture, and which way round. */
inline void make(uint8_t level, uint16_t item, Question& q) {
    using namespace Circuit;
    const Level& lv = levelOf(level);
    const Puzzle& p = lv.puzzles[(item / MIRRORS) % lv.count];
    const bool leftRight = (item & 1) != 0;
    const bool topBottom = (item & 2) != 0;

    const char* answer = p.solution;
    for (uint8_t line = 0; line < 5; ++line) {
        const bool across = (line % 2) == 0;
        const uint8_t row = line / 2;
        const uint8_t n = across ? COLS - 1 : COLS;
        for (uint8_t col = 0; col < n; ++col) {
            const char c = p.rows[line][across ? 1 + col * 2 : col * 2];
            const uint8_t from = across ? hEdge(row, col) : vEdge(row, col);
            bool swaps = false;
            const uint8_t to = mirrored(from, leftRight, topBottom, swaps);
            Part fixed = fixedPart(c);
            Part solved = fixed;
            if (c == '?') {
                solved = partFor(*answer);
                if (*answer != '\0') ++answer;
            }
            if (swaps) {
                fixed = flipped(fixed);
                solved = flipped(solved);
            }
            q.board.part[to] = fixed;
            q.board.slot[to] = c == '?';
            q.solution[to] = solved;
        }
    }
    q.board.volts = p.volts;
    q.trayCount = 0;
    for (const char* t = p.tray; *t != '\0' && q.trayCount < MAX_TRAY; ++t) {
        q.tray[q.trayCount++] = partFor(*t);
    }
    q.goal = p.goal;
    q.text = p.text;
}

enum class Verdict : uint8_t {
    Works,
    Short,
    Blown,
    NoLoop,
    Insulator,
    CellWrong,
    TooFew,
    TooMany,
    TooDim,
    TooBright,
    SwitchNeeded,   // a bulb the switch should turn off stays on
    MustStayOn,     // a bulb that should stay on goes off with the switch
    CurrentHigh,
    CurrentLow,
};

/* Power on: both ways the switches can be, and what that makes of the goal. */
inline Verdict judge(const Board& board, const Goal& goal, Sim& on, Sim& off) {
    Circuit::solve(board, true, on);
    Circuit::solve(board, false, off);
    if (on.shorted || off.shorted) return Verdict::Short;
    if (on.blown > 0) return Verdict::Blown;
    if (!on.flowing) {
        bool cell = false;
        for (uint8_t e = 0; e < EDGES; ++e) {
            if (!board.slot[e]) continue;
            if (Circuit::isInsulator(board.part[e])) return Verdict::Insulator;
            if (Circuit::isCell(board.part[e])) cell = true;
        }
        return cell ? Verdict::CellWrong : Verdict::NoLoop;
    }
    const uint8_t want = static_cast<uint8_t>(goal.bright + goal.dim);
    if (on.lit() < want) return Verdict::TooFew;
    if (on.lit() > want) return Verdict::TooMany;
    if (on.bright < goal.bright) return Verdict::TooDim;
    if (on.bright > goal.bright) return Verdict::TooBright;
    if (goal.litOff != ANY) {
        if (off.lit() > goal.litOff) return Verdict::SwitchNeeded;
        if (off.lit() < goal.litOff) return Verdict::MustStayOn;
    }
    if (goal.milliAmps != 0) {
        const int32_t slack = goal.milliAmps / 50;
        if (on.meterMilliAmps > goal.milliAmps + slack) return Verdict::CurrentHigh;
        if (on.meterMilliAmps < goal.milliAmps - slack) return Verdict::CurrentLow;
    }
    return Verdict::Works;
}

/* True when the switches being open or closed is part of the goal, so the
 * screen shows the circuit both ways. */
constexpr bool showsBothWays(const Goal& goal) { return goal.litOff != ANY; }

/* "2 A", "1.5 A", "0.75 A": to the nearest hundredth. */
inline void formatAmps(int32_t milliAmps, char* out, size_t size) {
    const uint32_t hundredths = static_cast<uint32_t>((milliAmps < 0 ? 0 : milliAmps) + 5) / 10;
    const unsigned whole = hundredths / 100;
    const unsigned frac = hundredths % 100;
    if (frac == 0) {
        snprintf(out, size, "%u A", whole);
    } else if (frac % 10 == 0) {
        snprintf(out, size, "%u.%u A", whole, frac / 10);
    } else {
        snprintf(out, size, "%u.%02u A", whole, frac);
    }
}

/* What the screen says about a circuit that was powered. */
inline void verdictLine(uint8_t level, Verdict verdict, const Goal& goal, const Sim& on,
                        char* out, size_t size, Lang::Words tr = Lang::asIs) {
    char read[16];
    char want[16];
    formatAmps(on.meterMilliAmps, read, sizeof(read));
    formatAmps(goal.milliAmps, want, sizeof(want));
    /* Whether too dim means "share less" or just "more current". */
    const bool paths = level >= 6 && level <= 9;
    switch (verdict) {
        case Verdict::Works:
            if (goal.milliAmps != 0) {
                snprintf(out, size, "%s. %s", read, tr(levelOf(level).fact));
            } else {
                snprintf(out, size, "%s", tr(levelOf(level).fact));
            }
            break;
        case Verdict::Short: snprintf(out, size, "%s", tr("Short circuit! Too much current.")); break;
        case Verdict::Blown: snprintf(out, size, "%s", tr("Too much voltage: a bulb burns out.")); break;
        case Verdict::NoLoop: snprintf(out, size, "%s", tr("No loop: the current cannot get round.")); break;
        case Verdict::Insulator: snprintf(out, size, "%s", tr("That does not let the current through.")); break;
        case Verdict::CellWrong: snprintf(out, size, "%s", tr("No current. Is a cell the wrong way?")); break;
        case Verdict::TooFew: snprintf(out, size, "%s", tr("Not enough bulbs are lit.")); break;
        case Verdict::TooMany: snprintf(out, size, "%s", tr("Too many bulbs are lit.")); break;
        case Verdict::TooDim:
            snprintf(out, size, "%s", paths ? tr("Too dim: the bulbs share one path.")
                                        : tr("Too dim: it needs more current."));
            break;
        case Verdict::TooBright:
            snprintf(out, size, "%s", paths ? tr("Too bright: put them on one path.")
                                        : tr("Too bright: it needs less current."));
            break;
        case Verdict::SwitchNeeded: snprintf(out, size, "%s", tr("The switch must turn the bulb off.")); break;
        case Verdict::MustStayOn: snprintf(out, size, "%s", tr("One bulb must stay on.")); break;
        case Verdict::CurrentHigh: snprintf(out, size, tr("%s is too much. Aim for %s."), read, want); break;
        case Verdict::CurrentLow: snprintf(out, size, tr("%s is too little. Aim for %s."), read, want); break;
    }
}

}  // namespace CircuitsCourse
