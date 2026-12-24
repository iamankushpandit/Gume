// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* WHERE A NOTICE GOES ON A SCREEN WITH NO TOP BAR: a place with nothing to
 * press in it, on every panel and either way up. A strip along the bottom of
 * the panel lay over Prev and Next on the launcher, over Add Player and Done
 * on the player picker and over Back and Next in the setup.
 *
 * Arithmetic only, from the rectangles LauncherLayout lays the controls out
 * in, so test/host/notice_place_test.cpp can hold every place here clear of
 * every one of them. The screen that has the place draws the notice in it and
 * puts back what was there (Game::drawNotice()). */

#include "ui/LauncherLayout.h"
#include "ui/Ui.h"

namespace NoticePlace {

/* The narrowest place a notice is put in: two lines of the small font. */
constexpr int16_t MIN_W = 120;

/* The launcher's pager row between Prev and Next, 6px clear of both: the page
 * number's place, and a notice's where it is wide enough. */
inline Rect pagerMiddle(int16_t w, int16_t h) {
    const Rect prev = LauncherLayout::pagerPrevRect(w, h);
    const Rect next = LauncherLayout::pagerNextRect(w, h);
    const int16_t x = static_cast<int16_t>(prev.x + prev.w + 6);
    return Rect{x, static_cast<int16_t>(prev.y - 2), static_cast<int16_t>(next.x - 6 - x),
                static_cast<int16_t>(prev.h + 4)};
}

/* The row across the top with the mark in it, on the launcher held upright
 * and on the player picker: what it says besides the mark is the copyright,
 * and that is the notice's place, or the whole row where that is too narrow,
 * as it is on a panel 240 wide. */
inline Rect markRow(int16_t w, int16_t markEnd, int16_t rowH) {
    const int16_t x = static_cast<int16_t>(markEnd + 8);
    if (w - 8 - x >= MIN_W) return Rect{x, 2, static_cast<int16_t>(w - 8 - x), rowH};
    return Rect{8, 2, static_cast<int16_t>(w - 16), rowH};
}

enum class On : uint8_t { Header, MarkRow, Pager };

struct Launcher {
    On on;
    Rect r;
};

/* Where the header's left part ends, for launcher()'s `textEnd`: the name's
 * button, the copyright, or the console's ID, which stands beside the name on
 * a wide panel while the beacon is on. A notice that did not know of the ID
 * was drawn over it. */
inline int16_t leftPartEnd(Board::LayoutMode mode, int16_t w, int16_t nameEnd, int16_t copyEnd) {
    const HeaderLayout::Box& id = LauncherLayout::header(mode, w).id;
    int16_t end = nameEnd > copyEnd ? nameEnd : copyEnd;
    if (!id.empty() && id.right() > end) end = id.right();
    return end;
}

/* The launcher's. In landscape the header's empty space, from `textEnd` --
 * where the player's name, the copyright under it or the console's ID ends
 * (leftPartEnd()) -- to what
 * the console says and does (LauncherLayout::groupLeft()). Where that is too narrow, and held upright, the middle of
 * the pager row; and upright on a panel too narrow for that, the mark's row. */
inline Launcher launcher(bool tall, int16_t w, int16_t h, int16_t textEnd, int16_t markEnd,
                         int16_t dividerX, int16_t headerH) {
    if (!tall) {
        const int16_t x0 = static_cast<int16_t>(textEnd + 12);
        const int16_t x1 = static_cast<int16_t>(dividerX - 8);
        if (x1 - x0 >= MIN_W) {
            return Launcher{On::Header, Rect{x0, 4, static_cast<int16_t>(x1 - x0),
                                             static_cast<int16_t>(headerH - 8)}};
        }
    }
    const Rect middle = pagerMiddle(w, h);
    if (!tall || middle.w >= MIN_W) return Launcher{On::Pager, middle};
    return Launcher{On::MarkRow, markRow(w, markEnd, 28)};
}

/* The first-time setup's: its title's place, left of the header's controls. */
inline Rect setupTitle(int16_t lockX) {
    return Rect{8, 2, static_cast<int16_t>(lockX - 16), 25};
}

/* Profiles' pages, each with the control its title stands beside or over,
 * which the page draws from here: a player's Games and Theme and saver, with
 * Back at the right; the PIN pad, with Back at the left; a player's menu,
 * over its first button; and a name, over its field. */
inline Rect playerBack(int16_t w) { return Rect{static_cast<int16_t>(w - 72), 4, 64, 24}; }
inline Rect playerPage(int16_t w) {
    return Rect{8, 2, static_cast<int16_t>(playerBack(w).x - 16), 26};
}

inline Rect pinBack() { return Rect{6, 6, 52, 22}; }
inline Rect pinPage(int16_t w) {
    const int16_t x = static_cast<int16_t>(pinBack().x + pinBack().w + 8);
    return Rect{x, 2, static_cast<int16_t>(w - 8 - x), 25};
}

constexpr int16_t menuTop(bool tall) { return tall ? 76 : 64; }
inline Rect playerMenu(int16_t w) { return Rect{8, 22, static_cast<int16_t>(w - 16), 34}; }

constexpr int16_t NAME_FIELD_Y = 28;
inline Rect playerName(int16_t w) { return Rect{8, 1, static_cast<int16_t>(w - 16), 25}; }

}   // namespace NoticePlace
