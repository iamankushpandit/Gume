// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: elements

// Host-side test of src/games/ElementAtom.h and ElementGroups.h against the
// real element tables, compiled through the PC build's Arduino shim.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games -I host/shim test/host/element_atom_test.cpp src/games/ElementData.cpp src/games/ElementDataTable.cpp src/games/ElementAtomTable.cpp -o element_atom_test && ./element_atom_test
//
// The atom card: every element's shells hold exactly its atomic number of
// electrons, no shell holds more than 2n^2, the outer shell no more than
// eight (Palladium's full eighteen aside), the shells known by heart are
// right (silver 2, 8, 18, 18, 1), neutrons are never negative and only
// hydrogen has none; the rings fit inside their space and the orbit maths
// spaces a shell's electrons evenly. The groups: every element is in
// exactly one family and one state, the families and states match the data,
// every description wraps into the panel, every label into its button, and
// every family's tint reads at 7:1 or better under the ink onFill() picks.
#include "ElementAtom.h"
#include "ElementGroups.h"
#include "ElementMarks.h"
#include "ElementData.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            if (failures <= 25) {                                             \
                printf("FAIL %s:%d: ", __FILE__, __LINE__);                   \
                printf(__VA_ARGS__);                                          \
                printf("\n");                                                 \
            }                                                                 \
        }                                                                     \
    } while (0)

/* Greedy word wrap at `cols` characters a line: how many lines `text`
 * needs. Font 1 is six pixels a character on every board. */
static int linesNeeded(const char* text, int cols) {
    int lines = 0;
    const char* p = text;
    while (*p) {
        while (*p == ' ') ++p;
        if (!*p) break;
        int used = 0;
        const char* lineStart = p;
        while (*p) {
            const char* w = p;
            while (*w && *w != ' ') ++w;
            const int len = static_cast<int>(w - p);
            const int need = used == 0 ? len : used + 1 + len;
            if (need > cols && used > 0) break;
            used = need;
            p = w;
            while (*p == ' ') ++p;
        }
        if (p == lineStart) return 99;   // a word longer than the line
        ++lines;
    }
    return lines;
}

static double channel(double c) {
    c /= 255.0;
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}
static double luminance(ElementGroups::Rgb c) {
    return 0.2126 * channel(c.r) + 0.7152 * channel(c.g) + 0.0722 * channel(c.b);
}
static double contrast(double a, double b) {
    return a > b ? (a + 0.05) / (b + 0.05) : (b + 0.05) / (a + 0.05);
}

/* The marks of the gases and the liquids, on the squares they are drawn on:
 * the small board's both ways up, the 4-inch board's and a television's. */
static void checkMarks() {
    using namespace ElementMarks;
    /* `x0`..`y1` is where the symbol's letters are. */
    struct Square { int16_t w, h; float scale; int16_t x0, y0, x1, y1; };
    const Square squares[] = {
        {16, 14, 1.0f, 2, 3, 13, 10}, {12, 18, 1.0f, 0, 5, 11, 12},
        {24, 19, 1.333f, 6, 8, 17, 15}, {32, 28, 2.0f, 6, 10, 26, 20}, {64, 42, 3.0f, 16, 12, 48, 25},
    };
    for (const Square& q : squares) {
        int count[2] = {}, top[2] = {};
        for (int s = 0; s < 2; ++s) {
            const Shape shape = s == 0 ? Shape::Gas : Shape::Liquid;
            for (int16_t y = 0; y < q.h; ++y) {
                int along = 0;
                for (int16_t x = 0; x < q.w; ++x) {
                    CHECK(!covers(Shape::None, x, y, q.w, q.h, q.scale), "a solid is plain");
                    if (!covers(shape, x, y, q.w, q.h, q.scale)) continue;
                    ++count[s];
                    ++along;
                    if (y < q.h / 2) ++top[s];
                    CHECK(!(x >= q.x0 && x <= q.x1 && y >= q.y0 && y <= q.y1), "%dx%d: over the symbol", q.w, q.h);
                    const int16_t deep = shape == Shape::Gas ? y : static_cast<int16_t>(q.h - 1 - y);
                    CHECK(deep < depth(shape, q.scale), "%dx%d: a row that is not drawn", q.w, q.h);
                }
                if (s == 1 && y == q.h - 1) CHECK(along == q.w, "%dx%d: a gap in the pool", q.w, q.h);
            }
        }
        /* Apart by place and shape: one in the top corner, one along the foot. */
        CHECK(count[0] >= 15 && top[0] == count[0], "%dx%d: a gas's corner is %d pixels", q.w, q.h, count[0]);
        CHECK(count[1] > q.w && top[1] == 0, "%dx%d: a liquid's pool is %d pixels", q.w, q.h, count[1]);
    }
}

/* The line round each family, on the whole chart: on every side where another
 * family or nobody is, on no other, and closed at every corner. */
static void checkBoundaries() {
    using namespace ElementMarks;
    const auto family = [](int col, int row, int own) -> uint8_t {
        if ((row > 7) != (own > 7)) return NOBODY;   // the two rows below stand on their own
        for (uint8_t i = 0; i < ELEMENT_ATOM_COUNT; ++i) {
            if (ELEMENTS[i].col == col && ELEMENTS[i].row == row) return ELEMENTS[i].category;
        }
        return NOBODY;
    };
    const auto around = [&](const ElementFact& e) {
        Around a{};
        for (int dy = 0; dy < 3; ++dy) {
            for (int dx = 0; dx < 3; ++dx) a.at[dy][dx] = family(e.col + dx - 1, e.row + dy - 1, e.row);
        }
        return a;
    };
    int lines = 0;
    for (uint8_t i = 0; i < ELEMENT_ATOM_COUNT; ++i) {
        const ElementFact& e = ELEMENTS[i];
        const Around a = around(e);
        const uint8_t g = edges(a);
        const int across[4][3] = {{TOP, 0, -1}, {RIGHT, 1, 0}, {BOTTOM, 0, 1}, {LEFT, -1, 0}};
        for (const auto& s : across) {
            const bool on = g & s[0];
            const uint8_t near = family(e.col + s[1], e.row + s[2], e.row);
            CHECK(on == (near != e.category), "%s: side %d", e.symbol, s[0]);
            lines += on;
        }
        /* A side with a line has it to both its corners, and the square at
         * the other end of a corner says the same of it. */
        CHECK(!(g & TOP) || (corner(a, 0, 0) && corner(a, 1, 0)), "%s: open at the top", e.symbol);
        CHECK(!(g & RIGHT) || (corner(a, 1, 0) && corner(a, 1, 1)), "%s: open at the right", e.symbol);
        CHECK(!(g & BOTTOM) || (corner(a, 0, 1) && corner(a, 1, 1)), "%s: open at the foot", e.symbol);
        CHECK(!(g & LEFT) || (corner(a, 0, 0) && corner(a, 0, 1)), "%s: open at the left", e.symbol);
        for (uint8_t j = 0; j < ELEMENT_ATOM_COUNT; ++j) {
            const ElementFact& o = ELEMENTS[j];
            const int dx = o.col - e.col, dy = o.row - e.row;
            if ((o.row > 7) != (e.row > 7) || dx < 0 || dx > 1 || dy < -1 || dy > 1 || (dx == 0 && dy != 1)) continue;
            const Around b = around(o);
            for (int cx = dx; cx <= 1; ++cx) {
                for (int cy = dy > 0 ? 1 : 0; cy <= (dy < 0 ? 0 : 1); ++cy) {
                    CHECK(corner(a, cx, cy) == corner(b, cx - dx, cy - dy), "%s and %s: their corner", e.symbol, o.symbol);
                }
            }
        }
    }
    CHECK(lines > 100, "%d sides have a line", lines);

    /* A full paint's lines are those same sides, each once. */
    Grid grid;
    memset(&grid, NOBODY, sizeof(grid));
    for (uint8_t i = 0; i < ELEMENT_ATOM_COUNT; ++i) grid.at[gridRow(ELEMENTS[i].row)][ELEMENTS[i].col] = ELEMENTS[i].category;
    uint8_t across[GRID_ROWS][GRID_COLS] = {}, along[GRID_ROWS][GRID_COLS] = {};
    int runs = 0;
    ElementMarks::lines(grid, [&](bool down, uint8_t gap, uint8_t first, uint8_t last) {
        ++runs;
        CHECK(first >= 1 && first <= last && last < (down ? GRID_ROWS : GRID_COLS) - 1, "run %d leaves the chart", runs);
        for (uint8_t i = first; i <= last; ++i) ++(down ? along[i][gap] : across[gap][i]);
    });
    for (uint8_t i = 0; i < ELEMENT_ATOM_COUNT; ++i) {
        const ElementFact& e = ELEMENTS[i];
        const uint8_t g = edges(around(e)), r = gridRow(e.row), c = e.col;
        CHECK(across[r - 1][c] == !!(g & TOP) && across[r][c] == !!(g & BOTTOM) && along[r][c - 1] == !!(g & LEFT) &&
                  along[r][c] == !!(g & RIGHT), "%s: a full paint's lines are not its own", e.symbol);
    }
    CHECK(runs < 70, "a full paint draws %d lines", runs);
    printf("a full paint draws %d lines\n", runs);
}

int main() {
    // ---- shells and neutrons ----
    for (uint8_t i = 0; i < ELEMENT_ATOM_COUNT; ++i) {
        const ElementFact& e = ELEMENTS[i];
        const uint8_t n = ElementAtom::shellCount(i);
        CHECK(n >= 1 && n <= ELEMENT_MAX_SHELLS, "%s: %u shells", e.symbol, n);
        unsigned sum = 0;
        for (uint8_t s = 0; s < ELEMENT_MAX_SHELLS; ++s) {
            const uint8_t c = ElementAtom::electronsIn(i, s);
            if (s < n) {
                CHECK(c > 0, "%s: shell %u empty inside the atom", e.symbol, s);
                CHECK(c <= 2 * (s + 1) * (s + 1), "%s: shell %u holds %u", e.symbol, s, c);
            } else {
                CHECK(c == 0, "%s: shell %u holds %u past the last", e.symbol, s, c);
            }
            sum += c;
        }
        CHECK(sum == e.z, "%s: shells hold %u electrons, not %u", e.symbol, sum, e.z);
        const uint8_t outer = ElementAtom::electronsIn(i, static_cast<uint8_t>(n - 1));
        CHECK(outer <= 8 || strcmp(e.symbol, "Pd") == 0, "%s: outer shell of %u", e.symbol, outer);
        /* A shell the stepper moves holds at most 32: its buffers are 32. */
        for (uint8_t s = 0; s < n; ++s) CHECK(ElementAtom::electronsIn(i, s) <= 32, "%s", e.symbol);

        const int neutrons = ElementAtom::neutrons(i);
        CHECK(neutrons >= 0, "%s: %d neutrons", e.symbol, neutrons);
        CHECK(e.z == 1 ? neutrons == 0 : neutrons > 0, "%s: %d neutrons", e.symbol, neutrons);
        /* Heavier than the one before, give or take: a mass number never
         * falls by more than a few (argon to potassium, tellurium to iodine). */
        if (i > 0) {
            const int a = e.z + neutrons;
            const int before = ELEMENTS[i - 1].z + ElementAtom::neutrons(static_cast<uint8_t>(i - 1));
            CHECK(a >= before - 4, "%s: mass %d after %d", e.symbol, a, before);
        }
    }
    struct Known { const char* sym; uint8_t shells[7]; uint8_t neutrons; };
    const Known known[] = {
        {"H", {1}, 0},           {"He", {2}, 2},           {"C", {2, 4}, 6},
        {"O", {2, 6}, 8},        {"Na", {2, 8, 1}, 12},    {"K", {2, 8, 8, 1}, 20},
        {"Fe", {2, 8, 14, 2}, 30}, {"Cu", {2, 8, 18, 1}, 35}, {"Ag", {2, 8, 18, 18, 1}, 61},
        {"Au", {2, 8, 18, 32, 18, 1}, 118}, {"U", {2, 8, 18, 32, 21, 9, 2}, 146},
        {"Og", {2, 8, 18, 32, 32, 18, 8}, 176},
    };
    for (const Known& k : known) {
        uint8_t i = 0;
        while (i < ELEMENT_ATOM_COUNT && strcmp(ELEMENTS[i].symbol, k.sym) != 0) ++i;
        CHECK(i < ELEMENT_ATOM_COUNT, "%s missing", k.sym);
        if (i >= ELEMENT_ATOM_COUNT) continue;
        for (uint8_t s = 0; s < ELEMENT_MAX_SHELLS; ++s) {
            CHECK(ElementAtom::electronsIn(i, s) == k.shells[s], "%s shell %u: %u, want %u",
                  k.sym, s, ElementAtom::electronsIn(i, s), k.shells[s]);
        }
        CHECK(ElementAtom::neutrons(i) == k.neutrons, "%s: %u neutrons, want %u", k.sym,
              ElementAtom::neutrons(i), k.neutrons);
    }

    // ---- rings and orbits ----
    for (uint8_t count = 1; count <= ELEMENT_MAX_SHELLS; ++count) {
        int16_t last = 0;
        for (uint8_t s = 0; s < count; ++s) {
            const int16_t r = ElementAtom::ringRadius(s, count, 22, 60);
            CHECK(r >= 22 && r <= 60, "ring %u of %u at %d", s, count, r);
            if (s > 0) CHECK(r - last >= 6, "rings %u and %u of %u only %d apart", s - 1, s, count, r - last);
            last = r;
        }
    }
    for (uint8_t shell = 0; shell < ELEMENT_MAX_SHELLS; ++shell) {
        for (uint8_t n = 1; n <= 32; ++n) {
            for (uint32_t ms = 0; ms < 30000; ms += 977) {
                for (uint8_t k = 0; k < n; ++k) {
                    const uint16_t a = ElementAtom::electronTurn(shell, k, n, ms);
                    const uint16_t b = ElementAtom::electronTurn(shell, static_cast<uint8_t>((k + 1) % n), n, ms);
                    const uint16_t gap = static_cast<uint16_t>(b - a);
                    const uint16_t even = static_cast<uint16_t>(65536u / n);
                    CHECK(n == 1 || (gap + 1 >= even && gap <= even + 1), "shell %u, %u electrons: gap %u", shell, n, gap);
                }
            }
        }
        /* Slow enough not to strobe: on the landscape atom's rings a dot
         * moves under 7px in a 120ms round of three frames -- its own width
         * and a bit, never a jump. */
        const double ring = ElementAtom::ringRadius(shell, ELEMENT_MAX_SHELLS, 22, 62);
        const double pxPerMs = 2.0 * 3.14159265 * ring / ElementAtom::orbitMs(shell);
        CHECK(pxPerMs * 120.0 < 7.0, "shell %u moves %.1f px a round", shell, pxPerMs * 120.0);
    }

    // ---- groups ----
    unsigned familyCount[10] = {};
    unsigned stateCount[3] = {};
    for (uint8_t i = 0; i < ELEMENT_COUNT; ++i) {
        const ElementFact& e = ELEMENTS[i];
        unsigned families = 0;
        unsigned states = 0;
        for (uint8_t g = 1; g < ElementGroups::COUNT; ++g) {
            if (!ElementGroups::holds(g, e.category, e.state)) continue;
            if (ElementGroups::isFamily(g)) ++families;
            if (ElementGroups::isState(g)) ++states;
        }
        CHECK(families == 1 && states == 1, "%s in %u families, %u states", e.symbol, families, states);
        CHECK(ElementGroups::holds(ElementGroups::NONE, e.category, e.state), "%s", e.symbol);
        CHECK(ElementGroups::holds(ElementGroups::ofFamily(e.category), e.category, e.state), "%s", e.symbol);
        ++familyCount[e.category];
        ++stateCount[e.state];
    }
    CHECK(stateCount[ELEM_GAS] == 11 && stateCount[ELEM_LIQUID] == 2,
          "%u gases, %u liquids", stateCount[ELEM_GAS], stateCount[ELEM_LIQUID]);
    for (uint8_t f = 0; f < 10; ++f) CHECK(familyCount[f] > 0, "family %u empty", f);
    {
        uint8_t i = 0;
        while (strcmp(ELEMENTS[i].symbol, "Ne") != 0) ++i;
        CHECK(ElementGroups::holds(ElementGroups::GAS, ELEMENTS[i].category, ELEMENTS[i].state), "Ne a gas");
        CHECK(ElementGroups::holds(ElementGroups::ofFamily(ELEM_NOBLE), ELEMENTS[i].category, ELEMENTS[i].state), "Ne noble");
        CHECK(!ElementGroups::holds(ElementGroups::SOLID, ELEMENTS[i].category, ELEMENTS[i].state), "Ne no solid");
    }

    checkMarks();
    checkBoundaries();

    bool picked[ElementGroups::COUNT] = {};
    for (uint8_t slot = 0; slot < ElementGroups::COUNT; ++slot) {
        const uint8_t g = ElementGroups::PICK_ORDER[slot];
        CHECK(g < ElementGroups::COUNT && !picked[g], "pick order slot %u", slot);
        if (g < ElementGroups::COUNT) picked[g] = true;
    }
    for (uint8_t g = 0; g < ElementGroups::COUNT; ++g) {
        const char* d = ElementGroups::describe(g);
        const char* l = ElementGroups::label(g);
        CHECK(strlen(d) <= ElementGroups::DESC_MAX, "%s: description %zu long", l, strlen(d));
        CHECK(d[strlen(d) - 1] == '.' || d[strlen(d) - 1] == '!', "%s: not a sentence", l);
        /* The corner panel: 156px of font 1 by two lines in landscape,
         * 115px by three in portrait (ElementsGroups.cpp, gapRect - 10). */
        CHECK(linesNeeded(d, 156 / 6) <= 2, "%s: description needs %d lines in landscape", l, linesNeeded(d, 26));
        CHECK(linesNeeded(d, 115 / 6) <= 3, "%s: description needs %d lines in portrait", l, linesNeeded(d, 19));
        /* A picker button: two lines of font 1 in 92px (landscape's 100 - 8). */
        CHECK(linesNeeded(l, 92 / 6) <= 2, "%s: label needs %d lines", l, linesNeeded(l, 15));
        CHECK(strlen(l) <= 19, "%s: label too long for the panel's title", l);
    }

    for (uint8_t f = 0; f < 10; ++f) {
        const double lum = luminance(ElementGroups::familyTint(f));
        const double best = std::fmax(contrast(lum, 0.0), contrast(lum, 1.0));
        CHECK(best >= 7.0, "family %u tint reads at only %.2f:1", f, best);
    }

    printf("element_atom_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
