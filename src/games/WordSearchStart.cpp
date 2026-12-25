// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The way in: Word Search's three ways to play, each a card with a picture
 * of it (Ui::ModeCard), under the game's name in letter boxes. */
#include "WordSearchGame.h"
#include "WordSearchCourse.h"
#include "ui/Lang.h"
#include "ui/ModeCards.h"
#include "ui/Type.h"

namespace {
namespace WS = WordSearch;
constexpr uint8_t WAYS = 3;
constexpr uint8_t SIDE = 4;                // a picture's grid is 4 by 4
constexpr int16_t LIST_W = 24;             // three letters of a word beside it
constexpr int16_t LIST_GAP = 5;

/* Where everything is. `box` is a picture's letter box, `title` the name's. */
struct Start {
    Rect card;
    int16_t dx, dy;
    int16_t box, title, titleY;
    int16_t footY;                         // the row of letters, 0 for none
};
constexpr Start startFor(int16_t w, int16_t h) {
    return h > w ? Start{Rect{8, 63, static_cast<int16_t>(w - 16), 77}, 0, 85, 16, 19, 36, 0}
                 : Start{Rect{5, 61, 98, 149}, 106, 0, 15, 20, 35, 220};
}
constexpr int16_t pictureW(const Start& s) { return static_cast<int16_t>(SIDE * s.box + LIST_GAP + LIST_W); }
constexpr bool startFits(int16_t w, int16_t h) {
    const Start s = startFor(w, h);
    return s.titleY + s.title + 4 <= s.card.y && s.card.x + 2 * s.dx + s.card.w + 4 <= w &&
           s.card.y + 2 * s.dy + s.card.h + 4 <= (s.footY != 0 ? s.footY : h) && s.footY + s.box <= h &&
           pictureW(s) + 6 <= s.card.w && SIDE * s.box + 9 <= s.card.h && 11 * s.title <= w;
}
static_assert(startFits(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT) && startFits(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the way in does not fit its canvas");

/* CAT along the top, SUN down the right, FOX down the second column. */
constexpr char GRID[SIDE * SIDE + 1] = "CATSRFEUKOBNDXIW";
constexpr uint16_t CAT = 0x0007, SUN = 0x0888, FOX = 0x2220;   // a bit a box
constexpr const char* LIST[3] = {"CAT", "SUN", "FOX"};

void letter(Ui::Renderer& tft, char ch, int16_t cx, int16_t cy, uint16_t ink, uint8_t role) {
    const char text[2] = {ch, '\0'};
    tft.setTextColor(ink);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(text, cx, cy, role);
    tft.setTextDatum(TL_DATUM);
}

/* A letter box; no outline, so that no d-pad stops on a picture. */
void letterBox(Ui::Renderer& tft, char ch, int16_t x, int16_t y, int16_t box, uint16_t fill, uint16_t ink) {
    tft.fillRect(x, y, box - 1, box - 1, fill);
    letter(tft, ch, static_cast<int16_t>(x + box / 2), static_cast<int16_t>(y + (box - 1) / 2), ink, Ui::Type::Text);
}

/* One letter, larger, under a glass lighter than what it lies on. */
void drawGlass(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, char ch) {
    const uint16_t rim = Ui::seenOn(Ui::warning(), Ui::panel());
    const uint16_t glass = Ui::rgb(236, 243, 250);
    const int16_t from = static_cast<int16_t>(radius * 7 / 10), to = static_cast<int16_t>(radius * 17 / 10);
    /* The handle is two triangles: lines side by side come apart on a panel
     * the canvas is stretched to. */
    tft.fillTriangle(cx + from + 3, cy + from - 2, cx + from - 2, cy + from + 3, cx + to - 2, cy + to + 3, rim);
    tft.fillTriangle(cx + from + 3, cy + from - 2, cx + to + 3, cy + to - 2, cx + to - 2, cy + to + 3, rim);
    tft.fillCircle(cx, cy, radius + 2, rim);
    tft.fillCircle(cx, cy, radius, glass);
    letter(tft, ch, static_cast<int16_t>(cx + 1), static_cast<int16_t>(cy + 1), Ui::inkFor(glass), Ui::Type::Display);
}

/* A player: a head and round shoulders. Both are drawn alike -- square ones
 * looked like a padlock -- and it is their words that have a shape. */
void drawPerson(Ui::Renderer& tft, int16_t cx, int16_t y, uint16_t colour) {
    tft.fillCircle(cx, y + 5, 5, colour);
    tft.fillCircle(cx, y + 21, 9, colour);
    tft.fillRect(cx - 9, y + 22, 19, 9, Ui::panel());
}
}  // namespace

Rect WordSearchGame::chooseRect(uint8_t index) const {
    const Start s = startFor(canvasW_, canvasH_);
    return Rect{static_cast<int16_t>(s.card.x + index * s.dx), static_cast<int16_t>(s.card.y + index * s.dy),
                s.card.w, s.card.h};
}

void WordSearchGame::drawWay(Ui::Renderer& tft, uint8_t way, const Rect& r, int16_t box) const {
    const uint16_t marked[2] = {way == 0 ? Ui::success() : playerColour(0), playerColour(1)};
    for (uint8_t i = 0; i < SIDE * SIDE; ++i) {
        const int16_t x = static_cast<int16_t>(r.x + i % SIDE * box), y = static_cast<int16_t>(r.y + i / SIDE * box);
        const uint16_t bit = static_cast<uint16_t>(1u << i);
        const int8_t mark = way == 0 ? ((CAT & bit) != 0 ? 0 : -1)
                          : way == 1 ? -1 : (FOX & bit) != 0 ? 0 : (SUN & bit) != 0 ? 1 : -1;
        const uint16_t fill = mark < 0 ? Ui::surface() : marked[mark];
        if (way == 2 && mark == 0) {
            tft.fillRect(x, y, box - 1, box - 1, Ui::surface());
            tft.fillCircle(x + (box - 1) / 2, y + (box - 1) / 2, box / 2 - 1, fill);
            letter(tft, GRID[i], static_cast<int16_t>(x + box / 2), static_cast<int16_t>(y + (box - 1) / 2), Ui::onFill(fill),
                   Ui::Type::Text);
        } else {
            letterBox(tft, GRID[i], x, y, box, fill, mark < 0 ? Ui::text() : Ui::onFill(fill));
        }
    }
    const int16_t x = static_cast<int16_t>(r.x + SIDE * box + LIST_GAP);
    if (way == 2) {
        for (uint8_t p = 0; p < 2; ++p) {
            drawPerson(tft, static_cast<int16_t>(x + LIST_W / 2), static_cast<int16_t>(r.y + 4 + p * r.h / 2), marked[p]);
        }
        return;
    }
    const int16_t step = static_cast<int16_t>(r.h / 3);
    for (uint8_t i = 0; i < 3; ++i) {
        const int16_t cy = static_cast<int16_t>(r.y + step / 2 + i * step);
        if (way == 1) {
            tft.fillRect(x, cy + 5, LIST_W, 1, Ui::text());
            continue;
        }
        tft.setTextColor(i == 0 ? Ui::onFillSoft(Ui::panel()) : Ui::text());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(LIST[i], x, cy, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        if (i == 0) tft.fillRect(x - 1, cy, LIST_W, 2, Ui::seenOn(Ui::success(), Ui::panel()));
    }
    if (way == 1) {
        drawGlass(tft, static_cast<int16_t>(r.x + box * 3 / 2), static_cast<int16_t>(r.y + box * 5 / 2 - 6), 13, 'O');
    }
}

void WordSearchGame::drawChoose(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const Start s = startFor(canvasW_, canvasH_);
    /* Nothing is kept for a player's first visit: level 1, as begin() has it. */
    const auto levelIn = [&host](uint8_t track) -> uint8_t {
        const uint8_t kept = host.courseLevel(track);
        return kept != 0 ? kept : 1;
    };
    const Ui::ModeCard ways[WAYS] = {
        {Lang::key("Word list"), Lang::key("Find each word"), levelIn(0), last_ == 1},
        {Lang::key("No list"), Lang::key("Find all you can"), levelIn(WS::NO_LIST_TRACK), last_ == 2},
        {Lang::key("2 players"), Lang::key("Take turns"), 0, last_ == 3},
    };
    /* The game's name, as its words are found. */
    constexpr const char* NAME = "WORDSEARCH";
    int16_t x = static_cast<int16_t>((canvasW_ - 10 * s.title - s.title / 2) / 2);
    for (uint8_t i = 0; NAME[i] != '\0'; ++i) {
        const uint16_t fill = i < 4 ? Ui::success() : Ui::accent();
        if (i == 4) x = static_cast<int16_t>(x + s.title / 2);
        letterBox(tft, NAME[i], x, s.titleY, s.title, fill, Ui::onFill(fill));
        x = static_cast<int16_t>(x + s.title);
    }
    const Rect first = Ui::modeCardPicture(chooseRect(0), pictureW(s), static_cast<int16_t>(SIDE * s.box - 1));
    const bool large = Ui::modeCardsLarge(tft, ways, WAYS, chooseRect(0), first);
    for (uint8_t i = 0; i < WAYS; ++i) {
        const Rect card = chooseRect(i);
        const Rect picture = Ui::modeCardPicture(card, first.w, first.h);
        Ui::drawModeCard(tft, card, ways[i], picture, large);
        drawWay(tft, i, picture, s.box);
    }
    /* A quiet row of letters under them: whole boxes, in the middle. */
    if (s.footY == 0) return;
    constexpr const char* FOOT = "QKTREEXMBZPLUMVWJDS";
    constexpr int16_t FOOT_BOX = 15, FOOT_COUNT = 19;
    x = static_cast<int16_t>((canvasW_ - FOOT_COUNT * FOOT_BOX) / 2);
    const uint16_t ground = Ui::mix(Ui::bg(), Ui::surface(), 60);
    for (uint8_t i = 0; i < FOOT_COUNT; ++i) {
        tft.fillRect(x + i * FOOT_BOX, s.footY, FOOT_BOX - 1, FOOT_BOX - 1, ground);
        letter(tft, FOOT[i], static_cast<int16_t>(x + i * FOOT_BOX + FOOT_BOX / 2), static_cast<int16_t>(s.footY + FOOT_BOX / 2),
               Ui::mix(ground, Ui::muted(), 55), Ui::Type::Caption);
    }
}
