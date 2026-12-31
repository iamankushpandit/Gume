// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Sorting: a thing is shown, and goes into one of two to four boxes. One that
 * went into the wrong box comes again later. */
#include "engine.h"

static const bge_sort* sort;
static const bge_sorted* thing;
static bge_box over, under;
static int32_t cols, pressed;                /* the box that was, or -1 */

static void take_thing(void) {
    int32_t i, widest = 0;
    thing = &sort->row[sort->bins + bge_deck_item()];
    pressed = -1;
    for (i = 0; i < sort->bins; ++i) {
        int32_t wide = bge_width(sort->row[i].name) + (sort->row[i].pic == BGE_NO_PIC ? 0 : 60);
        if (wide > widest) widest = wide;
    }
    cols = bge_ask_boxes(&over, &under, sort->bins, widest);
}

static void enter(void) {
    sort = bge_find(BGE_S_PART + BGE_P_SORT);
    bge_deck(sort->count, 1);
    take_thing();
    if (bge.preview) bge.it = sort->row[thing->bin].name;
}

static bge_box bin_box;
static int32_t bin_no;

static int32_t fill_of(int32_t i) {
    if (pressed < 0) return bge.accent;
    if (i == thing->bin) return BGE_RIGHT_ONE;
    return i == pressed ? BGE_WRONG_ONE : bge.soft;
}

/* A box has its picture beside its name. */
static void draw_name(void) {
    const bge_sorted* bin = &sort->row[bin_no];
    bge_box b;
    bge_cell(&bin_box, &under, bin_no, sort->bins, cols, 6);
    b = bin_box;
    braino_button(b.x, b.y, b.w, b.h, fill_of(bin_no), bge.ink);
    if (bin->pic != BGE_NO_PIC) {
        b.x += b.h;
        b.w -= b.h;
    }
    bin_box.w = b.h;
    bge_words(&b, bin->name, bge_on(fill_of(bin_no)), fill_of(bin_no));
}

static void draw_bins(void) {
    for (bin_no = 0; bin_no < sort->bins; ++bin_no) {
        draw_name();
        bge_pic_in(&bin_box, sort->row[bin_no].pic, -1);
    }
}

static void draw_thing(void) {
    bge_box b = over;
    if (thing->pic != BGE_NO_PIC) {
        b.h -= BGE_LINE + 4;
        bge_pic_in(&b, thing->pic, -1);
        b.y += b.h;
        b.h = BGE_LINE + 4;
    }
    bge_words(&b, thing->name, bge.ink, bge.ground);
}

static void draw(void) {
    if (pressed >= 0) {
        if (!bge_deck_go(pressed != thing->bin)) {
            bge_done();
            return;
        }
        take_thing();
    }
    bge_next(draw_thing);
    bge_next(draw_bins);
}

static void frame(void) {
    int32_t i;
    bge_box b;
    if (!bge.tap) return;
    for (i = 0; i < sort->bins; ++i) {
        bge_cell(&b, &under, i, sort->bins, cols, 6);
        if (bge_pressed(&b)) pressed = i;
    }
    if (pressed < 0) return;
    if (pressed == thing->bin) bge_good(sort->row[thing->bin].name);
    else bge_bad(sort->row[thing->bin].name);
    bge_next(draw_bins);
}

const bge_part bge_sort_part = {enter, frame, draw, 0};
