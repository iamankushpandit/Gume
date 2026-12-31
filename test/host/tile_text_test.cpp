// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of where a launcher tile's title and subtitle stand
// (src/ui/TileText.h): in every language, on every panel the console runs
// on, landscape and upright, nothing of a line is painted outside its tile
// or on the tile's frame, and every language whose letters are their cells
// is laid out exactly as it was before Hindi had a rule of its own; and a
// tile's name and subtitle are a pair of the type scale, never one size
// (issue 193: on the Tab A lying down they were).
//
// Issue 158: on the 2.8-inch board in Hindi, three lines of Hindi -- the
// title and two of subtitle -- were taller than a landscape tile, and the
// launcher drew them out over its edges. Nothing measured a height: the
// launcher took its smallest writing without asking whether it fitted, and
// tools/check_lang.py measures widths.
//
// Every number is read out of the file that holds it: the tiles' rows from
// src/ui/LauncherLayout.cpp, each language's room above and below a line from
// the boards' tables (src/ui/LangGlyphs.cpp) and the PC build's
// (host/src/HostLangGlyphs.cpp), the cells from src/ui/Lang.cpp. A number
// that moves there is checked again here.
//
// From the repository root:
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/tile_text_test.cpp -o /tmp/tile_text && /tmp/tile_text

#include <cctype>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include "ui/LetterRail.h"
#include "ui/TileText.h"

#define CHECK(cond, ...)                                             \
    do {                                                             \
        ++checks;                                                    \
        if (!(cond)) {                                               \
            if (++failures <= 40) {                                  \
                std::printf("FAILED line %d: %s: ", __LINE__, #cond); \
                std::printf(__VA_ARGS__);                            \
                std::printf("\n");                                   \
            }                                                        \
        }                                                            \
    } while (0)

static long checks = 0;
static int failures = 0;

using TileText::Line;

/* ---- the numbers, from the files that hold them -------------------------- */

static std::string packedSource(const char* path) {
    std::ifstream in(path);
    std::stringstream all;
    all << in.rdbuf();
    std::string out;
    for (const char c : all.str()) {
        if (!std::isspace(static_cast<unsigned char>(c))) out += c;
    }
    return out;
}

static std::string packed(const char* text) {
    std::string out;
    for (const char* c = text; *c; ++c) {
        if (!std::isspace(static_cast<unsigned char>(*c))) out += *c;
    }
    return out;
}

/* The `count` numbers that follow `first` (and then `then`) in a source
 * file, each after the next comma. White space does not count. */
static void numbersAfter(const char* path, const char* first, const char* then, int* out, int count) {
    const std::string source = packedSource(path);
    size_t at = source.find(packed(first));
    if (at != std::string::npos) {
        at += packed(first).size();
        at = source.find(packed(then), at);
        if (at != std::string::npos) at += packed(then).size();
    }
    for (int i = 0; i < count; ++i) {
        const bool found = at != std::string::npos && at < source.size() &&
                           std::isdigit(static_cast<unsigned char>(source[at]));
        CHECK(found, "no number %d after \"%s\" \"%s\" in %s", i, first, then, path);
        out[i] = found ? std::atoi(source.c_str() + at) : 0;
        if (!found) return;
        at = source.find(',', at);
        if (at != std::string::npos) ++at;
    }
}

static int numberAfter(const char* path, const char* first, const char* then = "") {
    int n = 0;
    numbersAfter(path, first, then, &n, 1);
    return n;
}

static const char* const LAYOUT = "src/ui/LauncherLayout.cpp";

struct Numbers {
    /* [0] landscape, [1] upright. */
    int header[2] = {numberAfter(LAYOUT, "LAUNCHER_HEADER_H_WIDE ="),
                     numberAfter(LAYOUT, "LAUNCHER_HEADER_H_TALL =")};
    int footer = numberAfter(LAYOUT, "FOOTER_H =");
    int gap = numberAfter("src/ui/LauncherLayout.h", "TILE_GAP =");
    int wideRows = numberAfter(LAYOUT, "Grid GRID_WIDE{2,");
    int denseTile = numberAfter(LAYOUT, "MIN_DENSE_TILE_W =");
    int iconHalf = numberAfter("src/ui/LauncherIconArt.h", "ICON_HALF =");
    int cell[3] = {};
    Numbers() { numbersAfter("src/ui/Lang.cpp", "CELL[LANG_FONTS] = {", "", cell, 3); }
};

/* A language as the launcher measures it: the room over and under a line of
 * each font, by font 1, 2 and 4. */
struct Language {
    const char* name;
    int above[3];
    int below[3];
};

static Language tables(const char* name, const char* path) {
    Language l{name, {}, {}};
    numbersAfter(path, "LANG_TALL_ABOVE[LANG_FONTS] = {", "", l.above, 3);
    numbersAfter(path, "LANG_TALL_BELOW[LANG_FONTS] = {", "", l.below, 3);
    return l;
}

static int fontIndex(int font) { return font == 1 ? 0 : (font == 2 ? 1 : 2); }

static Line line(const Numbers& n, const Language& l, int font) {
    const int i = fontIndex(font);
    return Line{static_cast<int16_t>(n.cell[i]), static_cast<int16_t>(l.above[i]),
                static_cast<int16_t>(l.below[i])};
}

/* ---- the tiles ------------------------------------------------------------ */

/* LauncherLayout::tileRect()'s height, and grid()'s rows upright. */
static int tileHeight(const Numbers& n, bool upright, int w, int h) {
    int rows = n.wideRows;
    if (upright) {
        const int rail = LetterRail::columnWidth(static_cast<int16_t>(w < h ? w : h));
        const int usable = w - rail - n.gap;
        rows = (usable - n.gap * 4) / 3 >= n.denseTile ? 3 : 2;
    }
    return (h - n.header[upright ? 1 : 0] - n.footer - n.gap * (rows + 1)) / rows;
}

/* LauncherLayout::tileRect()'s width upright, with the narrowest rail there
 * is -- one column of letters -- so the widest tile, and so every case where
 * drawTileContents() may double the icon. */
static int uprightTileWidth(const Numbers& n, int w, int h) {
    const int rail = LetterRail::columnWidth(static_cast<int16_t>(w < h ? w : h));
    const int usable = w - rail - n.gap;
    const int cols = (usable - n.gap * 4) / 3 >= n.denseTile ? 3 : 2;
    return (w - (rail + n.gap / 2) - n.gap * (cols + 1)) / cols;
}

/* The rows a line of height `height` centred on `centre` covers: from `top`
 * up to, not including, `foot`. */
struct Span {
    int top;
    int foot;
};
static Span span(int centre, int height) { return Span{centre - height / 2, centre - height / 2 + height}; }

/* The panels the console runs on, landscape: the 2.8- and 3.2-inch boards,
 * the Galaxy Tab A (and at 512x384 since issue 129), the Raspberry Pi at
 * 720p, the 4-inch board, and 640x360. Upright
 * is each turned a quarter. */
struct Panel {
    int w, h;
};
static const Panel PANELS[] = {{320, 240}, {341, 256}, {426, 240}, {480, 320}, {512, 384}, {640, 360}};

static const int TITLE_FONTS[] = {4, 2};
static const int SUB_FONTS[] = {2, 1};

int main() {
    const Numbers n;
    const Language latin{"English, Spanish, French, Russian and Portuguese", {0, 0, 0}, {0, 0, 0}};
    const Language languages[] = {
        latin,
        tables("Hindi on a board", "src/ui/LangGlyphs.cpp"),
        tables("Hindi on the PC build, Linux and Android", "host/src/HostLangGlyphs.cpp"),
    };
    CHECK(languages[1].above[0] > 0 && languages[2].above[0] > 0, "Hindi's tables say its lines are tall");

    for (const Panel& p : PANELS) {
        for (const bool upright : {false, true}) {
            const int w = upright ? p.h : p.w;
            const int h = upright ? p.w : p.h;
            /* The Raspberry Pi's screen is a television: it does not turn
             * (ScreenTurns::possible()), so 426x240 is never upright. */
            if (upright && p.w == 426) continue;
            const int tileH = tileHeight(n, upright, w, h);
            for (const Language& l : languages) {
                const bool tall = l.above[0] + l.below[0] > 0;
                for (const int tf : TITLE_FONTS) {
                    for (const int sf : SUB_FONTS) {
                        const Line title = line(n, l, tf);
                        const Line sub = line(n, l, sf);
                        const int pitch = TileText::pitch(sub, 1);
                        if (!upright) {
                            const uint8_t lines = TileText::wideLines(title, sub, 1, tileH);
                            const TileText::WideRows rows = TileText::wideRows(title, sub, 1, lines, tileH);
                            if (!tall) {
                                /* As it always was: two lines, the block of
                                 * two centred on the tile's middle, 4px
                                 * under the title and two a line between. */
                                const int block = title.height() + 4 + (sub.height() + 2) + sub.height();
                                const int top = tileH / 2 - block / 2;
                                CHECK(lines == 2, "%s, %dx%d: %d lines", l.name, w, h, lines);
                                CHECK(rows.title == top + title.height() / 2 &&
                                          rows.sub1 == top + title.height() + 4 + sub.height() / 2 &&
                                          rows.sub2 == rows.sub1 + sub.height() + 2,
                                      "%s, %dx%d, fonts %d/%d: rows moved to %d %d %d", l.name, w, h, tf,
                                      sf, rows.title, rows.sub1, rows.sub2);
                                continue;
                            }
                            /* A tall language's lines are painted whole, so
                             * all of each stands between the frames. */
                            const int least = TileText::FRAME;
                            const int most = tileH - TileText::FRAME;
                            const Span t = span(rows.title, title.height());
                            CHECK(t.top >= least && t.foot <= most,
                                  "%s, %dx%d, tile %d high, fonts %d/%d: title on rows %d..%d", l.name, w, h,
                                  tileH, tf, sf, t.top, t.foot - 1);
                            if (lines >= 1) {
                                const Span s1 = span(rows.sub1, sub.height());
                                const Span one = span(lines == 2 ? rows.sub1 + pitch / 2 : rows.sub1, sub.height());
                                CHECK(s1.top >= t.foot && one.top >= t.foot && one.foot <= most,
                                      "%s, %dx%d, fonts %d/%d: subtitle on rows %d..%d, title to %d",
                                      l.name, w, h, tf, sf, s1.top, one.foot - 1, t.foot - 1);
                            }
                            if (lines == 2) {
                                const Span s2 = span(rows.sub2, sub.height());
                                CHECK(s2.foot <= most, "%s, %dx%d, fonts %d/%d: second line to row %d of %d",
                                      l.name, w, h, tf, sf, s2.foot - 1, tileH);
                            }
                        } else {
                            /* Upright: two lines in every language, the
                             * icon over the title and the last line off the
                             * frame. Only a tall language is moved by it;
                             * the rest is its fractions of the tile. */
                            const int icons[] = {n.iconHalf, 2 * n.iconHalf};
                            for (const int iconHalf : icons) {
                                /* drawTileContents() doubles the icon beside a
                                 * title of 24px or more, in a tile at least 1.6
                                 * times the 108x96 it was drawn for. */
                                const float scale = std::min(uprightTileWidth(n, w, h) / 108.0f, tileH / 96.0f);
                                if (iconHalf > n.iconHalf && (title.height() < 24 || scale < 1.6f)) continue;
                                /* Asked for where the tile stands on the panel,
                                 * as the launcher asks, and read from its own
                                 * top: at 0 a rule that forgot the top passed. */
                                const int16_t top = static_cast<int16_t>(n.header[1] + n.gap);
                                TileText::UprightRows rows =
                                    TileText::uprightRows(title, sub, 1, top, static_cast<int16_t>(tileH),
                                                          static_cast<int16_t>(iconHalf));
                                for (int16_t* row : {&rows.icon, &rows.title, &rows.sub1, &rows.sub2}) {
                                    *row = static_cast<int16_t>(*row - top);
                                }
                                const Span t = span(rows.title, title.height());
                                const Span s2 = span(rows.sub2, sub.height());
                                const Span s1 = span(rows.sub1, sub.height());
                                if (!tall) {
                                    CHECK(rows.sub2 == static_cast<int>(tileH * 0.906f) &&
                                              rows.title == static_cast<int>(tileH * 0.708f - pitch) &&
                                              rows.icon == static_cast<int>(tileH * 0.3125f),
                                          "%s upright, %dx%d: rows moved", l.name, w, h);
                                    continue;
                                }
                                /* Only the sizes chooseStyles() can take for
                                 * an upright tile: the smallest always, a
                                 * larger one where its height test passes. */
                                const bool titleOk = tf == 2 || title.height() <= tileH / 4;
                                const bool subOk = sf == 1 || title.height() + 2 * (sub.height() + 2) <= tileH * 52 / 100;
                                if (!titleOk || !subOk) continue;
                                CHECK(s2.foot <= tileH - TileText::FRAME,
                                      "%s upright, %dx%d, tile %d high, fonts %d/%d: last line to row %d", l.name, w,
                                      h, tileH, tf, sf, s2.foot - 1);
                                CHECK(s1.top >= t.foot, "%s upright, %dx%d, fonts %d/%d: subtitle %d under title %d",
                                      l.name, w, h, tf, sf, s1.top, t.foot - 1);
                                CHECK(rows.icon - iconHalf >= TileText::FRAME && rows.icon + iconHalf <= t.top + title.above,
                                      "%s upright, %dx%d, tile %d, fonts %d/%d, icon %d: icon %d..%d, title from %d",
                                      l.name, w, h, tileH, tf, sf, iconHalf, rows.icon - iconHalf,
                                      rows.icon + iconHalf, t.top);
                            }
                        }
                    }
                }
            }
        }
    }

    /* The case that was reported: Hindi, the 2.8-inch board, landscape, at
     * the launcher's smallest writing. One line of subtitle, on every tile. */
    {
        const Line title = line(n, languages[1], 2);
        const Line sub = line(n, languages[1], 1);
        const int tileH = tileHeight(n, false, 320, 240);
        CHECK(TileText::wideBlock(title, sub, 1, 2) > tileH, "Hindi's three lines were taller than the tile");
        CHECK(TileText::wideLines(title, sub, 1, tileH) == 1, "one line of subtitle in Hindi at 320x240");
    }

    /* Issue 193: the name and its subtitle are chosen as a pair, never two
     * alike. Every pair is a step of the type scale apart, largest first, and
     * whatever fits answers -- every pattern of yes and no -- choosePair()
     * gives the largest that fits, or the smallest, and so never two alike. */
    {
        using TileText::PAIRS;
        using TileText::PAIR_COUNT;
        const uint8_t scale[] = {Ui::Type::Display, Ui::Type::Text, Ui::Type::Caption};
        CHECK(PAIR_COUNT >= 2, "%u pairs", PAIR_COUNT);
        for (uint8_t i = 0; i < PAIR_COUNT; ++i) {
            int step = -1;
            for (int s = 0; s + 1 < 3; ++s) {
                if (scale[s] == PAIRS[i].title && scale[s + 1] == PAIRS[i].sub) step = s;
            }
            CHECK(step >= 0, "pair %u is fonts %u/%u, not a step of the scale", i, PAIRS[i].title, PAIRS[i].sub);
            if (i > 0) CHECK(Ui::Type::height(PAIRS[i].title) < Ui::Type::height(PAIRS[i - 1].title), "pair %u not smaller", i);
        }
        for (unsigned pattern = 0; pattern < (1u << PAIR_COUNT); ++pattern) {
            const uint8_t got = TileText::choosePair([&](const TileText::Sizes& p) {
                for (uint8_t i = 0; i < PAIR_COUNT; ++i) {
                    if (&PAIRS[i] == &p) return ((pattern >> i) & 1u) != 0;
                }
                return false;
            });
            uint8_t want = PAIR_COUNT - 1;
            for (uint8_t i = 0; i + 1 < PAIR_COUNT; ++i) {
                if ((pattern >> i) & 1u) { want = i; break; }
            }
            CHECK(got == want, "fits pattern %u: pair %u, wanted %u", pattern, got, want);
            CHECK(PAIRS[got].title != PAIRS[got].sub, "fits pattern %u: two alike", pattern);
        }
        /* And on every panel, both ways up, in every language, with the
         * heights chooseStyles() asks of a tile: one pair, never two alike. */
        for (const Panel& p : PANELS) {
            for (const bool upright : {false, true}) {
                const int w = upright ? p.h : p.w;
                const int h = upright ? p.w : p.h;
                const int tileH = tileHeight(n, upright, w, h);
                for (const Language& l : languages) {
                    const uint8_t got = TileText::choosePair([&](const TileText::Sizes& s) {
                        const Line title = line(n, l, s.title);
                        const Line sub = line(n, l, s.sub);
                        if (upright) return title.height() <= tileH / 4 &&
                                            title.height() + 2 * (sub.height() + 2) <= tileH * 52 / 100;
                        return title.height() + 8 + 12 <= tileH &&
                               title.height() + 4 + 2 * sub.height() + 2 + 8 <= tileH;
                    });
                    CHECK(PAIRS[got].title != PAIRS[got].sub, "%s, %dx%d: fonts %u/%u", l.name, w, h,
                          PAIRS[got].title, PAIRS[got].sub);
                }
            }
        }
    }

    std::printf("tile_text_test: %ld checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
