// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Where everything on the Body Systems screen is, once, for the flow, the
 * drawing and the host test: one layout, worked out for either way up. The
 * body stands in a column on the left with room at both sides for the letters
 * of the places a player can tap; the words and the answers are beside it,
 * and upright the question is over both. Pure, so the test can read it. */

#include "BodySystemsCourse.h"
#include "HumanBodyArt.h"

namespace BodySystemsLayout {

struct Box {
    int16_t x, y, w, h;
};
struct Layout {
    int16_t w, h;
    Box head;           // Level, its dots, Streak
    Box ask;            // the question, then the fact
    Box body;           // the column the body stands in
    Box row;            // the first of the four answers
    int16_t rowStep;
    Box foot;           // the hint, then Next
    Box name;           // an opening: the level's name
    Box intro;          // and what it is about
    Box start;
    Box lamp;           // with all the systems on show, the name of the one lit
    constexpr int16_t bodyX() const { return static_cast<int16_t>(body.x + (body.w - HumanBodyArt::W) / 2); }
    constexpr int16_t bodyY() const { return static_cast<int16_t>(body.y + (body.h - HumanBodyArt::H) / 2); }
    constexpr Box answer(uint8_t i) const {
        return Box{row.x, static_cast<int16_t>(row.y + i * rowStep), row.w, row.h};
    }
    /* Everything the answers can leave behind, shadows and all. */
    constexpr Box answers() const {
        return Box{row.x, row.y, static_cast<int16_t>(w - row.x),
                   static_cast<int16_t>(foot.y - row.y)};
    }
    /* The way so far, a step under the other. Held upright a name has 94
     * pixels, and room under it for a second line. */
    constexpr int16_t wayStep() const { return w < h ? 31 : 17; }
    constexpr int16_t wayWidth() const { return static_cast<int16_t>(w - row.x - 20); }
};

/* An answer's tick, cross or number: how far in its middle is, and what the
 * words leave free for it. */
constexpr int16_t MARK_X = 11;
constexpr int16_t MARK_ROOM = 14;
constexpr int16_t LINE = 17;            // a line of Text
constexpr int16_t BODY_W = 116;

constexpr Layout LANDSCAPE = {
    320, 240, {126, 33, 190, 18}, {126, 53, 192, 54}, {4, 34, BODY_W, 202},
    {126, 109, 190, 23}, 27, {126, 217, 190, 19},
    {126, 38, 192, 50}, {126, 94, 192, 98}, {126, 200, 190, 34}, {126, 178, 190, 17}};
constexpr Layout PORTRAIT = {
    240, 320, {6, 33, 228, 18}, {6, 53, 230, 53}, {4, 108, BODY_W, 188},
    {126, 109, 110, 41}, 47, {6, 298, 230, 19},
    {6, 36, 230, 50}, {126, 108, 112, 150}, {126, 260, 110, 34}, {6, 299, 228, 17}};

constexpr bool holds(const Layout& L) {
    return L.head.y + L.head.h <= L.ask.y && L.ask.h >= 3 * LINE &&
           L.row.x >= L.body.x + L.body.w + 4 && L.row.x + L.row.w + 2 <= L.w &&
           L.ask.y + L.ask.h <= L.row.y && L.row.y + 3 * L.rowStep + L.row.h + 3 <= L.foot.y &&
           L.row.y + BodySystemsCourse::STEPS_MAX * L.wayStep() <= L.foot.y && L.foot.y + L.foot.h + 3 <= L.h &&
           L.body.y + L.body.h <= L.h && L.bodyY() - 2 >= L.body.y &&
           L.bodyY() + HumanBodyArt::H + 2 <= L.body.y + L.body.h &&
           L.name.y + L.name.h <= L.intro.y && L.intro.y + L.intro.h <= L.start.y &&
           L.start.y + L.start.h + 3 <= L.h && L.lamp.y + L.lamp.h <= L.h &&
           (L.lamp.y + L.lamp.h <= L.start.y || L.start.y + L.start.h + 3 <= L.lamp.y) && L.intro.x >= L.body.x + L.body.w + 4;
}
static_assert(holds(LANDSCAPE), "Body Systems does not fit lying down");
static_assert(holds(PORTRAIT), "Body Systems does not fit upright");
static_assert(PORTRAIT.ask.y + PORTRAIT.ask.h <= PORTRAIT.body.y, "the question reaches the body");
static_assert(PORTRAIT.name.y + PORTRAIT.name.h <= PORTRAIT.body.y, "the name reaches the body");
static_assert(LANDSCAPE.lamp.y - LANDSCAPE.intro.y >= 4 * LINE, "no room over the name of the one that is lit");
static_assert(PORTRAIT.body.y + PORTRAIT.body.h <= PORTRAIT.lamp.y, "the body reaches that name");
static_assert(PORTRAIT.body.y + PORTRAIT.body.h <= PORTRAIT.foot.y, "the body reaches the hint");

/* The four places a player can tap, each with a letter beside the body: in
 * the body's pixels, down the figure, one side and then the other, and never
 * nearer than PIN_STEP to the one above on its side. */
constexpr int16_t PIN = 18;
constexpr int16_t PIN_STEP = 22;
struct Pin {
    int16_t x, y;
    char letter;
};
inline void pins(const BodySystemsCourse::Spot (&spot)[4], Pin (&out)[4]) {
    uint8_t order[4] = {0, 1, 2, 3};
    for (uint8_t i = 1; i < 4; ++i) {
        for (uint8_t k = i; k > 0 && spot[order[k]].y < spot[order[k - 1]].y; --k) {
            const uint8_t t = order[k];
            order[k] = order[k - 1];
            order[k - 1] = t;
        }
    }
    const uint8_t first = spot[order[0]].x > spot[order[1]].x ? 1 : 0;
    int16_t last[2] = {-99, -99};
    for (uint8_t k = 0; k < 4; ++k) {
        const uint8_t side = (k + first) & 1;
        int16_t y = static_cast<int16_t>(spot[order[k]].y - PIN / 2);
        if (y < last[side] + PIN_STEP) y = static_cast<int16_t>(last[side] + PIN_STEP);
        if (y < -2) y = -2;
        const int16_t bottom = static_cast<int16_t>(HumanBodyArt::H - PIN - 2);
        if (y > bottom) y = bottom;
        last[side] = y;
        out[order[k]] = Pin{static_cast<int16_t>(side ? HumanBodyArt::W - 2 : 2 - PIN), y,
                            static_cast<char>('A' + k)};
    }
}
constexpr Box pinBox(const Layout& L, const Pin& p) {
    return Box{static_cast<int16_t>(L.bodyX() + p.x), static_cast<int16_t>(L.bodyY() + p.y), PIN, PIN};
}

}   // namespace BodySystemsLayout
