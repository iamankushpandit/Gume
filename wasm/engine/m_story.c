// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A story: a scene, and one or two ways on. A scene with none is an ending. */
#include "engine.h"

static const bge_story* story;
static const bge_scene* scene;
static bge_box over, under, picture;

static int32_t ways(void) { return scene->choices ? scene->choices : 1; }

static void enter(void) {
    story = bge_find(BGE_S_PART + BGE_P_STORY);
    scene = &story->scene[bge.item];
    bge.n = 1;
    bge.of = story->count;
}

static void draw_picture(void) { bge_pic_in(&picture, scene->pic, -1); }
static void draw_text(void) { bge_words(&over, scene->text, bge.ink, bge.ground); }

static void draw_ways(void) {
    int32_t i;
    bge_box b;
    for (i = 0; i < ways(); ++i) {
        bge_cell(&b, &under, i, ways(), ways(), 6);
        if (scene->choices) {
            bge_button(&b, scene->choice[i].say, BGE_NO_PIC, bge.accent);
        } else {
            braino_button(b.x, b.y, b.w, b.h, bge.accent, bge.ink);
            bge_arrow(&b, 1);
        }
    }
}

static void draw(void) {
    bge_box b;
    bge_ask_boxes(&over, &under, 2, bge.w);
    b = over;
    if (scene->pic != BGE_NO_PIC) {
        if (bge.w > bge.h) {
            b.w = over.w * 2 / 5;
            over.x += b.w;
            over.w -= b.w;
        } else {
            b.h = over.h / 2;
            over.y += b.h;
            over.h -= b.h;
        }
        picture = b;
        bge_next(draw_picture);
    }
    bge_next(draw_text);
    bge_next(draw_ways);
}

static void frame(void) {
    int32_t i;
    bge_box b;
    for (i = 0; i < ways(); ++i) {
        bge_cell(&b, &under, i, ways(), ways(), 6);
        if (!bge_pressed(&b)) continue;
        braino_sound(BRAINO_SELECT);
        if (!scene->choices) {
            bge_done();
            return;
        }
        scene = &story->scene[scene->choice[i].to];
        ++bge.n;
        redraw();
        return;
    }
}

const bge_part bge_story_part = {enter, frame, draw, 0};
