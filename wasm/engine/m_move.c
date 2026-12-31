// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Things that move and are caught, kept away from or reached.
 *
 * Everything is drawn with the ground in its holes, and what a thing leaves
 * behind as it moves is one or two strips, so nothing blinks. A thing that
 * comes in from above or goes out below is cut at the field's edges
 * (bge_clip_top, bge_clip_end). */
#include "engine.h"

#define MOST 24
#define FINE 8                 /* places are kept in eighths of a pixel */
#define PADS 40                /* the row of arrows under the field */
#define SAFE_MS 1200           /* after a life is lost, nothing takes another */

typedef struct {
    int16_t x, y;              /* the top left corner */
    uint8_t kind, zero;
} body;

static const bge_move* move;
static body bodies[MOST];      /* the player is the first */
static int32_t count, unit, field_w, field_h, safe_until;
static int32_t want_x, want_y, rising;

static const bge_thing* thing_of(const body* b) { return &move->thing[b->kind]; }
static int32_t scale_of(const body* b) { return unit * thing_of(b)->big; }
static int32_t side_of(const body* b) { return scale_of(b) * 16 * FINE; }

/* Between 0 and most. */
static int32_t held(int32_t v, int32_t most) { return v < 0 ? 0 : v > most ? most : v; }

/* ---- drawing ------------------------------------------------------------ */

static void draw_body(const body* b) {
    bge_pic(thing_of(b)->pic, b->x / FINE, bge.field.y + (b->y >> 3), scale_of(b), bge.ground);
}

/* The ground where a body was and no longer is. */
static void uncover(const body* b, int32_t old_x, int32_t old_y) {
    int32_t side = scale_of(b) * 16, x = b->x / FINE, y = b->y >> 3;
    int32_t dx = x - (old_x / FINE), dy = y - (old_y >> 3);
    old_x /= FINE;
    old_y = (old_y >> 3) + bge.field.y;
    y += bge.field.y;
    if (dx >= side || dx <= -side || dy >= side || dy <= -side) {
        bge_rect(old_x, old_y, side, side, bge.ground);
        return;
    }
    if (dy) bge_rect(old_x, dy > 0 ? old_y : y + side, side, dy > 0 ? dy : -dy, bge.ground);
    if (dx) bge_rect(dx > 0 ? old_x : x + side, old_y, dx > 0 ? dx : -dx, side, bge.ground);
}

static void clip_to_field(void) {
    bge_clip_top = bge.field.y;
    bge_clip_end = bge.field.y + field_h / FINE;
}

static void draw_arrow(const bge_box* pad, int32_t way) {
    int32_t i, x = pad->x + pad->w / 2, y = pad->y + pad->h / 2;
    for (i = 0; i < 12; ++i) {
        if (way) braino_fill_rect(x + way * (6 - i), y - i, 1, 2 * i + 1, bge_on(bge.accent));
        else braino_fill_rect(x - i, y - 6 + i, 2 * i + 1, 1, bge_on(bge.accent));
    }
}

/* Side to side has two pads, tap to rise one, and the finger none. */
static int32_t pads(void) { return move->steer == BGE_STEER_SIDES ? 2 : move->steer == BGE_STEER_RISE; }

static void pad_at(bge_box* out, int32_t i) {
    bge_box row = {8, bge.field.y + bge.field.h - PADS + 2, bge.w - 16, PADS - 6};
    bge_cell(out, &row, i, pads(), pads(), 8);
}

static void draw_pads(void) {
    int32_t i, n = pads();
    bge_box b;
    for (i = 0; i < n; ++i) {
        pad_at(&b, i);
        braino_button(b.x, b.y, b.w, b.h, bge.accent, bge.ink);
        draw_arrow(&b, n == 1 ? 0 : i ? 1 : -1);
    }
}

static void draw_bodies(void) {
    int32_t i = count;
    while (i-- > 0) draw_body(&bodies[i]);
}

static void draw(void) {
    draw_pads();
    clip_to_field();
    draw_bodies();
}

/* ---- where things start ------------------------------------------------- */

static int32_t touching(const body* a, const body* b) {
    int32_t sa = side_of(a), sb = side_of(b), reach = (sa + sb) * 3 / 8;
    int32_t dx = a->x + sa / 2 - b->x - sb / 2, dy = a->y + sa / 2 - b->y - sb / 2;
    return dx < reach && dx > -reach && dy < reach && dy > -reach;
}

/* Outside the field, on the side it comes from; what stands still, inside. */
static void place(body* b) {
    int32_t side = side_of(b), moves = thing_of(b)->moves;
    int32_t before = side + bge_random(field_h / 2);
    b->x = (int16_t)bge_random(field_w - side);
    b->y = (int16_t)bge_random(field_h - side);
    if (bge.preview) return;
    if (moves == BGE_FALLS) b->y = (int16_t)-before;
    else if (moves == BGE_RISES) b->y = (int16_t)(field_h + before - side);
    else if (moves == BGE_ACROSS || moves == BGE_CHASES) b->x = (int16_t)-before;
}

/* A thing that stands still is never put on the player. */
static void place_clear(body* b) {
    int32_t tries = 8;
    do place(b);
    while (--tries && touching(b, &bodies[0]));
}

static void add(int32_t kind, int32_t many) {
    while (many-- > 0 && count < MOST) {
        body* b = &bodies[count++];
        b->kind = (uint8_t)kind;
        if (count > 1) place_clear(b);
    }
}

static void place_player(void) {
    body* me = &bodies[0];
    int32_t side = side_of(me);
    want_x = (field_w - side) / 2;
    want_y = field_h - side;
    if (move->steer == BGE_STEER_RISE) {
        want_x = field_w / 5;
        want_y = field_h / 3;
    }
    me->x = (int16_t)want_x;
    me->y = (int16_t)want_y;
    rising = 0;
}

static void enter(void) {
    int32_t i, player = 0;
    move = bge_find(BGE_S_PART + BGE_P_MOVE);
    field_w = bge.field.w * FINE;
    field_h = (bge.field.h - (pads() ? PADS : 0)) * FINE;
    unit = (field_w < field_h ? field_w : field_h) / (150 * FINE);
    if (unit < 1) unit = 1;
    while (move->thing[player].moves != BGE_PLAYER) ++player;
    count = 0;
    add(player, 1);
    place_player();
    for (i = 0; i < move->count; ++i) {
        if (i != player) add(i, move->thing[i].many + bge.more);
    }
    safe_until = bge.now + SAFE_MS;
}

/* ---- moving ------------------------------------------------------------- */

/* From v towards `to`, by no more than `by`. */
static int32_t nearer(int32_t v, int32_t to, int32_t by) {
    if (to > v + by) return v + by;
    if (to < v - by) return v - by;
    return to;
}

static void steer_by_pads(void) {
    int32_t i, side = side_of(&bodies[0]);
    bge_box b;
    if (!bge.down) return;
    if (bge.y * FINE < bge.field.y * FINE + field_h) {
        want_x = bge.x * FINE - side / 2;
        return;
    }
    for (i = 0; i < 2; ++i) {
        pad_at(&b, i);
        if (bge.x >= b.x && bge.x < b.x + b.w) want_x = bodies[0].x + (i ? field_w : -field_w) / 7;
    }
}

static void steer(void) {
    int32_t half = side_of(&bodies[0]) / 2;
    if (move->steer == BGE_STEER_SIDES) {
        steer_by_pads();
    } else if (move->steer == BGE_STEER_FINGER) {
        if (!bge.down) return;
        want_x = bge.x * FINE - half;
        want_y = (bge.y - bge.field.y) * FINE - half;
    } else {
        if (bge.tap) rising = field_h * 9 / 8;
        rising -= field_h * 3 / 2 * bge.dt / 500;
        want_y = bodies[0].y - rising * bge.dt / 1000;
    }
}

static void move_player(body* me) {
    int32_t side = side_of(me), by = field_w * bge.dt / 700;
    steer();
    if (move->steer == BGE_STEER_RISE) by = field_h;
    me->x = (int16_t)nearer(me->x, held(want_x, field_w - side), by);
    me->y = (int16_t)nearer(me->y, held(want_y, field_h - side), by);
    if (me->y == 0 || me->y == field_h - side) rising = 0;
}

static void move_thing(body* b, int32_t i) {
    int32_t by = field_h * (bge.speed + 2 + i % 3) * bge.dt / 20000;
    switch (thing_of(b)->moves) {
        case BGE_FALLS: b->y += by; break;
        case BGE_RISES: b->y -= by; break;
        case BGE_ACROSS: b->x += by; break;
        case BGE_CHASES:
            by = by / 2 + 1;
            b->x = (int16_t)nearer(b->x, bodies[0].x, by);
            b->y = (int16_t)nearer(b->y, bodies[0].y, by);
            break;
    }
}

static int32_t gone(const body* b) {
    int32_t moves = thing_of(b)->moves;
    return (moves == BGE_FALLS && b->y >= field_h) || (moves == BGE_RISES && b->y <= -side_of(b)) ||
           (moves == BGE_ACROSS && b->x >= field_w);
}

/* 1 when the thing is used up and comes again from its side. */
static int32_t touched(const body* b) {
    int32_t touch = thing_of(b)->touch;
    if (touch == BGE_POINT) {
        bge_good(BGE_GO_ON);
    } else if (touch == BGE_WIN) {
        bge_good(BGE_GO_ON);
        bge_done();
    } else if (touch == BGE_LIFE && bge.now >= safe_until) {
        safe_until = bge.now + SAFE_MS;
        bge_bad(BGE_GO_ON);
    } else {
        return 0;
    }
    return 1;
}

static void step_player(void) {
    body* me = &bodies[0];
    int32_t old_x = me->x, old_y = me->y, i;
    move_player(me);
    for (i = 1; i < count; ++i) {
        if (thing_of(&bodies[i])->touch == BGE_WALL && touching(me, &bodies[i])) {
            me->x = (int16_t)old_x;
            me->y = (int16_t)old_y;
        }
    }
    uncover(me, old_x, old_y);
}

static void step_thing(int32_t i) {
    body* b = &bodies[i];
    int32_t old_x = b->x, old_y = b->y;
    move_thing(b, i);
    if (gone(b) || (touching(b, &bodies[0]) && touched(b))) place_clear(b);
    uncover(b, old_x, old_y);
}

static void frame(void) {
    int32_t i;
    clip_to_field();
    step_player();
    for (i = 1; i < count; ++i) step_thing(i);
    draw_bodies();
}

const bge_part bge_move_part = {enter, frame, draw};
