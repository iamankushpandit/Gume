// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A quiz: something is asked, and one of two to four answers is right. A
 * question that was missed comes again later. */
#include "engine.h"

static const bge_choose* quiz;
static const bge_choose_item* item;
static bge_box over, under;
static uint8_t order[4];               /* which answer each button has: 0 is the right one */
static int32_t answers, cols, pressed;       /* the button that was, or -1 */
static bge_box pictures, words;

static bge_ref answer_of(int32_t i) { return order[i] ? item->wrong[order[i] - 1] : item->answer; }

static void take_item(void) {
    int32_t i, widest = 0;
    item = &quiz->item[bge_deck_item()];
    pressed = -1;
    for (answers = 1; answers < 4 && item->wrong[answers - 1]; ++answers) {}
    for (i = 0; i < answers; ++i) {
        order[i] = (uint8_t)i;
        if (bge_width(answer_of(i)) > widest) widest = bge_width(answer_of(i));
    }
    bge_shuffle(order, answers);
    cols = bge_ask_boxes(&over, &under, answers, widest);
}

static void enter(void) {
    quiz = bge_find(BGE_S_PART + BGE_P_CHOOSE);
    bge_deck(quiz->count, quiz->mixed);
    take_item();
    if (bge.preview) bge.it = item->answer;
}

/* When one has been pressed, the right one is told from it. */
static int32_t fill_of(int32_t i) {
    if (pressed < 0) return bge.accent;
    if (!order[i]) return BGE_RIGHT_ONE;
    return i == pressed ? BGE_WRONG_ONE : bge.soft;
}

static void draw_answers(void) {
    int32_t i;
    bge_box b;
    for (i = 0; i < answers; ++i) {
        bge_cell(&b, &under, i, answers, cols, 6);
        bge_button(&b, answer_of(i), BGE_NO_PIC, fill_of(i));
    }
}

/* The picture once, or as many times as there are to count. */
static void draw_pictures(void) {
    const bge_box* b = &pictures;
    int32_t i, n = item->count ? item->count : 1, row = 1, best = 0;
    bge_box one;
    for (i = 1; i <= n; ++i) {             /* as large as they can be */
        int32_t wide = b->w / i, tall = b->h / ((n + i - 1) / i);
        if (tall < wide) wide = tall;
        if (wide > best) {
            best = wide;
            row = i;
        }
    }
    for (i = 0; i < n; ++i) {
        bge_cell(&one, b, i, n, row, 2);
        bge_pic_in(&one, item->pic, -1);
    }
}

static void draw_question(void) {
    pictures = words = over;
    if (item->pic != BGE_NO_PIC) {
        words.h = bge_lines(item->ask, over.w - 8) * BGE_LINE + 6;
        pictures.h -= words.h;
        words.y += pictures.h;
        bge_next(draw_pictures);
    }
    bge_words(&words, item->ask, bge.ink, bge.ground);
}

static void draw(void) {
    if (pressed >= 0) {
        if (!bge_deck_go(order[pressed])) {
            bge_done();
            return;
        }
        take_item();
    }
    bge_next(draw_question);
    bge_next(draw_answers);
}

static void frame(void) {
    int32_t i;
    bge_box b;
    if (!bge.tap) return;
    for (i = 0; i < answers; ++i) {
        bge_cell(&b, &under, i, answers, cols, 6);
        if (bge_pressed(&b)) pressed = i;
    }
    if (pressed < 0) return;
    if (order[pressed]) bge_bad(item->answer);
    else bge_good(item->answer);
    bge_next(draw_answers);
}

const bge_part bge_choose_part = {enter, frame, draw, 0};
