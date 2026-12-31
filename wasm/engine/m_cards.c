// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Pairs: cards face down, two turned at a time. Two that belong together stay,
 * and any other two are turned back. */
#include "engine.h"

enum { DOWN, UP, FOUND };

static const bge_cards* cards;
static uint8_t card[20], state[20];    /* a card: its pair times two, and which of the two */
static int32_t count, cols, first, second, found;
static int32_t stale;                  /* a bit for each card to draw again */

static void cell(bge_box* b, int32_t i) {
    bge_box in = {bge.field.x + 4, bge.field.y + 4, bge.field.w - 8, bge.field.h - 8};
    bge_cell(b, &in, i, count, cols, 4);
}

/* The most nearly square cards there can be. */
static void choose_cols(void) {
    int32_t n, best = 1 << 30;
    for (n = 2; n <= 7; ++n) {
        int32_t rows = (count + n - 1) / n;
        int32_t off = bge.field.w * rows * 2 - bge.field.h * n * 3;
        if (off < 0) off = -off * 2;
        off += (rows * n - count) * bge.field.h;
        if (off < best) {
            best = off;
            cols = n;
        }
    }
}

static void enter(void) {
    int32_t i;
    cards = bge_find(BGE_S_PART + BGE_P_CARDS);
    count = cards->count * 2;
    for (i = 0; i < count; ++i) {
        card[i] = (uint8_t)i;
        state[i] = bge.preview && i < 4 ? FOUND : DOWN;
    }
    bge_shuffle(card, count);
    choose_cols();
    first = second = -1;
    found = 0;
    bge.n = 1;
    bge.of = cards->count;
    if (bge.preview) bge.it = cards->pair[bge.item].b;
}

static void draw_card(int32_t i) {
    const bge_pair* p = &cards->pair[card[i] >> 1];
    int32_t b_side = card[i] & 1, pic = b_side ? p->b_pic : p->a_pic, fill = bge.soft;
    bge_box b;
    cell(&b, i);
    if (state[i] == DOWN) fill = bge.accent;
    if (state[i] == FOUND) fill = BGE_RIGHT_ONE;
    braino_button(b.x, b.y, b.w, b.h, fill, bge.ink);
    if (state[i] == DOWN) return;
    if (pic == BGE_NO_PIC) bge_words(&b, b_side ? p->b : p->a, bge_on(fill), fill);
    else bge_pic_in(&b, pic, -1);
}

/* Two have been seen: they stay, or are turned back. */
static void settle_two(void) {
    if (second < 0) return;
    if (state[first] == UP) state[first] = state[second] = DOWN;
    first = second = -1;
    if (found == cards->count) bge_done();
}

static void draw_stale(void) {
    int32_t i;
    for (i = 0; i < count; ++i) {
        if (stale >> i & 1) draw_card(i);
    }
    stale = 0;
}

static void draw(void) {
    settle_two();
    stale = -1;
    bge_next(draw_stale);
}

static void judge(void) {
    const bge_pair* p = &cards->pair[card[first] >> 1];
    if (card[first] >> 1 != card[second] >> 1) {
        bge_bad(cards->pair[card[second] >> 1].b);
        return;
    }
    state[first] = state[second] = FOUND;
    stale |= 1 << first;
    if (++found < cards->count) ++bge.n;
    bge_good(p->b);
}

static void frame(void) {
    int32_t i;
    bge_box b;
    if (!bge.tap || second >= 0) return;
    for (i = 0; i < count; ++i) {
        cell(&b, i);
        if (state[i] != DOWN || !bge_pressed(&b)) continue;
        state[i] = UP;
        stale |= 1 << i;
        bge_next(draw_stale);
        if (first < 0) {
            first = i;
            braino_sound(BRAINO_TAP);
        } else {
            second = i;
            judge();
        }
        return;
    }
}

const bge_part bge_cards_part = {enter, frame, draw, 0};
