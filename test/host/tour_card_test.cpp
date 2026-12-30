// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the card the tour's words are on (src/engine/TourCard.h):
// it never shows more lines than it has room for, it is put where it hides
// nothing of what its page has a ring round wherever there is such a place,
// and the most lines each page may take (MOST_LINES) is exactly what the rows
// of the screen in the picture leave room for on the two smallest panels --
// and every other panel the console runs on has room for as many.
//
// The rows are the launcher's, the player picker's and a player's list's own:
// their numbers are read out of the files that lay those screens out, so a
// row that moves there is a page that is checked again here.
// tools/check_lang.py holds every page's words, in every language, to the
// same table.
//
// From the repository root:
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/tour_card_test.cpp -o /tmp/tour_card && /tmp/tour_card

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "engine/TourCard.h"
#include "games/PlayerBubbles.h"
#include "ui/HeaderLayout.h"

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

using SetupFlow::TourPage;

/* From one line to the next, as SetupTour.cpp has it: 18, and 20 in Hindi. */
static const int16_t LINE_HEIGHTS[] = {18, 20};

/* ---- the numbers the screens are laid out by ---------------------------- */

/* The number that follows `first`, and then `then` after it, in a source
 * file. White space does not count, so a file can be reformatted; a number
 * that cannot be found fails the test, which must then be told where it went. */
/* The picker the tour shows: the administrator's, every place, a pencil
 * beside each player (ProfileApp::lookOf(host, true)). */
static PlayerBubbles::Look adminLook() {
    PlayerBubbles::Look look;
    look.pencils = look.done = true;
    look.widest = 60;
    return look;
}

static int numberAfter(const char* path, const char* first, const char* then = "") {
    const auto packed = [](const std::string& text) {
        std::string out;
        for (const char c : text) {
            if (!std::isspace(static_cast<unsigned char>(c))) out += c;
        }
        return out;
    };
    std::ifstream in(path);
    std::stringstream all;
    all << in.rdbuf();
    const std::string source = packed(all.str());
    size_t at = source.find(packed(first));
    if (at != std::string::npos) {
        at += packed(first).size();
        at = source.find(packed(then), at);
    }
    if (at != std::string::npos) at += packed(then).size();
    const bool found = at != std::string::npos && at < source.size() &&
                       std::isdigit(static_cast<unsigned char>(source[at]));
    CHECK(found, "no number after \"%s\" \"%s\" in %s", first, then, path);
    return found ? std::atoi(source.c_str() + at) : 0;
}

static const char* const LAYOUT = "src/ui/LauncherLayout.cpp";
static const char* const PLAYERS = "src/games/ProfileApp.cpp";

/* The middle of the lower row of the header's signs, from the rule that lays
 * them out: the padlock and the speaker are in it on every console. */
static int lowerRow(bool tall) {
    HeaderLayout::Facts f;
    f.tall = tall;
    f.w = tall ? 240 : 320;
    f.signs = HeaderLayout::signBit(HeaderLayout::Wifi) | HeaderLayout::signBit(HeaderLayout::Lock) |
              HeaderLayout::signBit(HeaderLayout::Speaker) | HeaderLayout::signBit(HeaderLayout::Check);
    f.timeW = 32;
    const int cy = HeaderLayout::layout(f).lowerCy;
    CHECK(cy > 0, "no lower row in the header, tall %d", tall ? 1 : 0);
    return cy;
}

struct Numbers {
    /* [0] landscape, [1] portrait. */
    int header[2] = {numberAfter(LAYOUT, "LAUNCHER_HEADER_H_WIDE ="),
                     numberAfter(LAYOUT, "LAUNCHER_HEADER_H_TALL =")};
    int control = numberAfter("src/ui/Ui.h", "CONTROL_H =");
    /* Under the last row of the header's controls. */
    int controlsEnd[2] = {lowerRow(false) + control / 2, lowerRow(true) + control / 2};
    int footer = numberAfter(LAYOUT, "FOOTER_H =");
    int gap = numberAfter("src/ui/LauncherLayout.h", "TILE_GAP =");
    int wideRows = numberAfter(LAYOUT, "Grid GRID_WIDE{2,");
    int denseTile = numberAfter(LAYOUT, "MIN_DENSE_TILE_W =");
    int pagerUp = numberAfter(LAYOUT, "Rect pagerPrevRect(", "(screenH -");
    int listTop = numberAfter(PLAYERS, "Rect ProfileApp::gameCheckRect(", "Rect{8, static_cast<int16_t>(");
    int listH = numberAfter(PLAYERS, "Rect ProfileApp::gameCheckRect(", "(screenW - 16),");
};

/* ---- what each page has a ring round ------------------------------------ */

struct Rows {
    int16_t top;
    int16_t bottom;
};

/* A tile's row on the launcher, as LauncherLayout::tileRect() lays it out. */
static Rows tileRows(const Numbers& n, int panelH, bool tall, int rows, int row) {
    const int tileH = (panelH - n.header[tall] - n.footer - n.gap * (rows + 1)) / rows;
    const int y = n.header[tall] + n.gap + row * (tileH + n.gap);
    return {static_cast<int16_t>(y - TourCard::RING),
            static_cast<int16_t>(y + tileH + TourCard::RING)};
}

/* The rows a page's ring may be in on a panel of this height. The Cards page
 * has one for each row of tiles: Expansions stands where its translated title
 * sorts it. A page about the header is held to all of it. */
static std::vector<Rows> ringsOf(TourPage page, const Numbers& n, int panelW, int panelH, bool tall,
                                 int gridRows) {
    const auto ring = [](int top, int h) {
        return Rows{static_cast<int16_t>(top - TourCard::RING),
                    static_cast<int16_t>(top + h + TourCard::RING)};
    };
    std::vector<Rows> rings;
    switch (page) {
        case TourPage::Tiles:   // side by side, in the first row
        case TourPage::Group:
            rings.push_back(tileRows(n, panelH, tall, gridRows, 0));
            break;
        case TourPage::Cards:
            for (int row = 0; row < gridRows; ++row) {
                rings.push_back(tileRows(n, panelH, tall, gridRows, row));
            }
            break;
        case TourPage::Name:
        case TourPage::Lock:
        case TourPage::Gear:
        case TourPage::Game:
            rings.push_back({0, static_cast<int16_t>(n.header[tall] + TourCard::RING)});
            break;
        case TourPage::Picker: {   // the first player, and then their pencil
            const auto p = PlayerBubbles::place(0, static_cast<int16_t>(panelW),
                                                static_cast<int16_t>(panelH), adminLook(), true);
            const auto box = PlayerBubbles::ringed(p);
            rings.push_back(ring(box.y, box.h));
            break;
        }
        case TourPage::Edit: {
            const auto p = PlayerBubbles::place(0, static_cast<int16_t>(panelW),
                                                static_cast<int16_t>(panelH), adminLook(), true);
            rings.push_back(ring(p.py - p.pr, 2 * p.pr + 1));
            break;
        }
        case TourPage::Games:
            rings.push_back(ring(n.listTop, n.listH));
            break;
        case TourPage::Pages:
        case TourPage::Apps:
            break;
    }
    return rings;
}

/* Whether a card of this many lines hides nothing its page is about, in any
 * language's line height. */
static bool roomFor(TourPage page, const Numbers& n, int panelW, int panelH, bool tall,
                    int gridRows, uint8_t lines) {
    for (const int16_t lineH : LINE_HEIGHTS) {
        const int16_t cardH = TourCard::height(lines, lineH);
        if (page == TourPage::Pages) {
            /* Beside the rail, under the header, and over the Prev and Next
             * under them, which have a ring each. */
            const int pager = panelH - n.pagerUp - TourCard::RING;
            if (n.header[tall] + cardH + TourCard::GROUND > pager) return false;
            continue;
        }
        for (const Rows& r : ringsOf(page, n, panelW, panelH, tall, gridRows)) {
            const int16_t y = TourCard::top(static_cast<int16_t>(panelH),
                                            static_cast<int16_t>(n.header[tall]), r.top, r.bottom,
                                            cardH);
            if (!TourCard::onPanel(y, cardH, static_cast<int16_t>(panelH))) return false;
            if (!TourCard::clears(y, cardH, r.top, r.bottom)) return false;
            /* Nor any control in the header, unless the ring is there. */
            if (r.top > n.controlsEnd[tall] && y - TourCard::GROUND < n.controlsEnd[tall]) {
                return false;
            }
        }
    }
    return true;
}

static uint8_t mostFor(TourPage page, const Numbers& n, int panelW, int panelH, bool tall,
                       int gridRows) {
    uint8_t most = 0;
    while (most < TourCard::MAX_LINES &&
           roomFor(page, n, panelW, panelH, tall, gridRows, static_cast<uint8_t>(most + 1))) {
        ++most;
    }
    return most;
}

/* The sizes the screens are laid out on: the boards', and what a display's
 * mode comes to over each scale the interface may be drawn at, the largest
 * whole number that leaves 320x240 down to 1 (host/CLAUDE.md). */
struct Panel {
    int w;
    int h;
};
static std::vector<Panel> panels() {
    std::vector<Panel> all = {{320, 240}, {480, 320}};
    const Panel modes[] = {{640, 480},   {720, 480},   {720, 576},   {800, 480},   {800, 600},
                           {848, 480},   {1024, 600},  {1024, 768},  {1280, 720},  {1280, 800},
                           {1280, 1024}, {1360, 768},  {1366, 768},  {1440, 900},  {1600, 900},
                           {1600, 1200}, {1680, 1050}, {1920, 1080}, {1920, 1200}, {2560, 1440},
                           {3840, 2160}};
    for (const Panel& m : modes) {
        for (int scale = 1; m.w / scale >= 320 && m.h / scale >= 240; ++scale) {
            all.push_back({m.w / scale, m.h / scale});
        }
    }
    return all;
}

/* Two rows of tiles or three on a panel held upright: LauncherLayout::grid(). */
static int uprightRows(const Numbers& n, int w) {
    const int cell = w / 18 < 15 ? 15 : w / 18 > 28 ? 28 : w / 18;
    return (w - cell - 5 * n.gap) / 3 >= n.denseTile ? 3 : 2;
}

static void theTable() {
    const Numbers n;
    unsigned rows = 0;
    for (const TourCard::Most& most : TourCard::MOST_LINES) {
        ++rows;
        const unsigned page = static_cast<unsigned>(most.page);
        CHECK(page < SetupFlow::TOUR_PAGE_COUNT && most.page != TourPage::Apps, "page %u", page);
        unsigned same = 0;
        for (const TourCard::Most& other : TourCard::MOST_LINES) same += other.page == most.page;
        CHECK(same == 1, "page %u has %u rows", page, same);

        /* Exactly what fits on the two smallest panels, no less: a number
         * nobody had to choose. */
        const uint8_t upright = mostFor(most.page, n, 240, 320, true, 2);
        const uint8_t wide = mostFor(most.page, n, 320, 240, false, n.wideRows);
        CHECK(most.upright == upright, "page %u upright: %u, and %u fit", page, most.upright,
              upright);
        CHECK(most.wide == wide, "page %u wide: %u, and %u fit", page, most.wide, wide);

        for (const Panel& p : panels()) {
            for (uint8_t lines = 1; lines <= most.wide; ++lines) {
                CHECK(roomFor(most.page, n, p.w, p.h, false, n.wideRows, lines),
                      "page %u, %u lines on %dx%d", page, lines, p.w, p.h);
            }
            for (uint8_t lines = 1; lines <= most.upright; ++lines) {
                CHECK(roomFor(most.page, n, p.h, p.w, true, uprightRows(n, p.h), lines),
                      "page %u, %u lines on %dx%d", page, lines, p.h, p.w);
            }
        }
    }
    CHECK(rows == SetupFlow::TOUR_PAGE_COUNT - 1u, "%u pages in the table", rows);
}

/* However many lines the words need, no more are drawn than were written, and
 * the card is no taller than those. This is what was missing: a page of eight
 * lines read past the end of the seven it had room for. */
static void neverMoreThanThereIsRoomFor() {
    for (unsigned needed = 0; needed <= 0xFF; ++needed) {
        const uint8_t shown = TourCard::linesShown(static_cast<uint8_t>(needed));
        CHECK(shown <= TourCard::MAX_LINES && shown <= needed, "%u of %u", shown, needed);
        CHECK(needed > TourCard::MAX_LINES || shown == needed, "%u of %u", shown, needed);
    }
    CHECK(TourCard::height(TourCard::MAX_LINES, 20) < 240 - TourCard::EDGE, "taller than a panel");
}

/* Wherever there is a place on the panel that hides nothing of the ring, that
 * is where the card goes; at the foot of the panel if the foot is one. */
static void whereItGoes() {
    const Numbers n;
    for (const bool tall : {false, true}) {
        const int16_t headerH = static_cast<int16_t>(n.header[tall]);
        for (const int16_t panelH : {static_cast<int16_t>(tall ? 320 : 240), int16_t{480}}) {
            for (uint8_t lines = 1; lines <= TourCard::MAX_LINES; ++lines) {
                for (const int16_t lineH : LINE_HEIGHTS) {
                    const int16_t cardH = TourCard::height(lines, lineH);
                    const int16_t foot = static_cast<int16_t>(panelH - TourCard::EDGE - cardH);
                    /* The highest place on the panel and the lowest: further
                     * up or further down than those there is none, so if
                     * neither is clear of the ring, nowhere is. */
                    int16_t highest = 0;
                    while (!TourCard::onPanel(highest, cardH, panelH)) ++highest;
                    int16_t lowest = panelH;
                    while (!TourCard::onPanel(lowest, cardH, panelH)) --lowest;
                    for (int16_t top = 0; top < panelH; top = static_cast<int16_t>(top + 2)) {
                        for (int16_t bottom = static_cast<int16_t>(top + 1); bottom <= panelH;
                             bottom = static_cast<int16_t>(bottom + 3)) {
                            const bool any = TourCard::clears(highest, cardH, top, bottom) ||
                                             TourCard::clears(lowest, cardH, top, bottom);
                            const int16_t y = TourCard::top(panelH, headerH, top, bottom, cardH);
                            CHECK(TourCard::onPanel(y, cardH, panelH), "%d of %d rows, card %d", y,
                                  panelH, cardH);
                            CHECK(!any || TourCard::clears(y, cardH, top, bottom),
                                  "ring %d to %d on %d rows, card %d put at %d", top, bottom, panelH,
                                  cardH, y);
                            CHECK(!TourCard::clears(foot, cardH, top, bottom) || y == foot,
                                  "ring %d to %d on %d rows, card %d put at %d", top, bottom, panelH,
                                  cardH, y);
                        }
                    }
                }
            }
        }
    }
}

int main() {
    neverMoreThanThereIsRoomFor();
    whereItGoes();
    theTable();
    std::printf("tour_card_test: %ld checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
