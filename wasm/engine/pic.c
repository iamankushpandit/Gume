// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The sixteen colours, and pictures of 16 by 16 drawn as runs (pack.h). */
#include "engine.h"

static const uint16_t colours[16] = BGE_COLOURS;

int32_t bge_clip_top, bge_clip_end;

int32_t bge_colour(int32_t index) { return colours[index & 15]; }

void bge_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t colour) {
    int32_t end = y + h;
    if (y < bge_clip_top) y = bge_clip_top;
    if (end > bge_clip_end) end = bge_clip_end;
    if (end > y) braino_fill_rect(x, y, w, end - y, colour);
}

void bge_pic(int32_t pic, int32_t x, int32_t y, int32_t scale, int32_t under) {
    const uint16_t* table = bge_find(BGE_S_PICS);
    int32_t at = 0;                       /* 0 to 255: the pixel the run starts at */
    if (pic == BGE_NO_PIC) return;
    const uint8_t* run = (const uint8_t*)table + table[1 + pic];
    do {
        int32_t length = *run >> 4, colour = under;
        if (length) colour = colours[*run & 15];
        else length = (*run & 15) + 1;
        if (colour >= 0) {
            bge_rect(x + (at & 15) * scale, y + (at >> 4) * scale, length * scale, scale, colour);
        }
        at += length;
        ++run;
    } while (at < 256);
}

void bge_pic_in(const bge_box* b, int32_t pic, int32_t under) {
    int32_t scale = ((b->w < b->h ? b->w : b->h) - 4) / 16;
    if (scale < 1) scale = 1;
    bge_pic(pic, b->x + b->w / 2 - 8 * scale, b->y + b->h / 2 - 8 * scale, scale, under);
}

void bge_arrow(const bge_box* pad, int32_t way) {
    int32_t i, x = pad->x + pad->w / 2, y = pad->y + pad->h / 2;
    for (i = 0; i < 12; ++i) {
        if (way) braino_fill_rect(x + way * (6 - i), y - i, 1, 2 * i + 1, bge_on(bge.accent));
        else braino_fill_rect(x - i, y - 6 + i, 2 * i + 1, 1, bge_on(bge.accent));
    }
}
