// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a quiz and sorting share: things asked one after another, a missed one
 * again later, and answers to press under them. An image without either has
 * none of this. */
#include "engine.h"

#define MOST 96

static uint8_t deck[MOST];
static int32_t place, length;

void bge_deck(int32_t count, int32_t mixed) {
    for (length = 0; length < count; ++length) deck[length] = (uint8_t)length;
    if (mixed) bge_shuffle(deck, count);
    place = 0;
    if (bge.preview) deck[0] = (uint8_t)bge.item;
    bge.n = 1;
    bge.of = bge.goal ? bge.goal : count;
}

int32_t bge_deck_item(void) { return deck[place]; }

int32_t bge_deck_go(int32_t again) {
    if (again && length < MOST) deck[length++] = deck[place];
    if (++place >= length) return 0;
    if (!again) ++bge.n;
    return 1;
}

/* The answers take the foot of the field, all in one row where the widest goes
 * into it, else two in a row; 34 to 60 tall. */
int32_t bge_ask_boxes(bge_box* over, bge_box* under, int32_t answers, int32_t widest) {
    int32_t cols = (widest + 16) * answers <= bge.w - 12 ? answers : 2;
    int32_t rows = (answers + cols - 1) / cols, tall = bge.field.h / 5;
    if (tall < 34) tall = 34;
    if (tall > 60) tall = 60;
    *over = bge.field;
    over->x += 6;
    over->w -= 12;
    *under = *over;
    under->h = rows * (tall + 6) - 6;
    under->y = bge.field.y + bge.field.h - under->h - 6;
    over->h -= under->h + 10;
    return cols;
}
