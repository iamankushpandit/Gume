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
#define SAFE_MS 1200           /* after a life is lost, nothing takes another */
#define SHOTS 5                /* thrown at once, a power's two among them */
#define SHOT 6                 /* the kind of what is thrown: after the six things */
#define NO_SHOT 7
#define SPENT 8                /* has hit, and is still on the panel */

typedef struct {
    int32_t x, y;              /* the top left corner */
    int32_t kind;
} body;

static const bge_move* move;
static body bodies[MOST];      /* the player is the first */
static body shots[SHOTS];
static bge_thing shot;
static int32_t count, unit, field_w, field_h, safe_until, power_until, power_shown, had_more;
static int32_t want_x, want_y, rising;
static int32_t pads_h;         /* the row of arrows under the field: 40, and more on a large panel */

static const bge_thing* thing_of(const body* b) { return b->kind >= SHOT ? &shot : &move->thing[b->kind]; }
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

static int32_t throws(void) { return move->throw_pic != BGE_NO_PIC; }

/* Side to side has two pads and one between them to throw, tap to rise one,
 * and the finger none. */
static int32_t pads(void) {
    if (move->steer == BGE_STEER_SIDES) return 2 + throws();
    return move->steer == BGE_STEER_RISE;
}

static void pad_at(bge_box* out, int32_t i) {
    bge_box row = {8, bge.field.y + bge.field.h - pads_h + 2, bge.w - 16, pads_h - 6};
    bge_cell(out, &row, i, pads(), pads(), 8);
}

static void draw_pads(void) {
    int32_t i, n = pads();
    bge_box b;
    for (i = 0; i < n; ++i) {
        pad_at(&b, i);
        braino_button(b.x, b.y, b.w, b.h, bge.accent, bge.ink);
        if (n == 3 && i == 1) bge_pic_in(&b, move->throw_pic, bge.accent);
        else bge_arrow(&b, n == 1 ? 0 : i ? 1 : -1);
    }
}

static void draw_bodies(void) {
    int32_t i = count;
    while (i-- > 0) draw_body(&bodies[i]);
    for (i = 0; i < SHOTS; ++i) {
        if (shots[i].kind == SHOT) draw_body(&shots[i]);
    }
}

/* What gave the power stands in the line at the top, over a bar that says how
 * long there is of it. */
static void draw_power_bar(int32_t left) {
    int32_t wide = bge.w * left / (move->lasts * 1000);
    braino_fill_rect(0, BGE_TOP - 3, wide, 3, bge.accent);
    braino_fill_rect(wide, BGE_TOP - 3, bge.w - wide, 3, bge.soft);
}

static void draw_power_pic(void) {
    int32_t i = 0, x = bge.w - 34 - 14 * bge.lives;
    while (i < move->count - 1 && move->thing[i].hit != BGE_POWERS && move->thing[i].touch != BGE_POWERS) ++i;
    bge_clip_top = 0;
    if (power_shown) bge_pic(move->thing[i].pic, x, 1, 1, bge.soft);
    else bge_rect(x, 1, 16, 16, bge.soft);
}

static void draw_power(void) {
    int32_t left = power_until - bge.now;
    if (!power_shown) return;
    if (left <= 0) left = power_shown = 0;
    draw_power_bar(left);
    draw_power_pic();
}

static void draw(void) {
    draw_pads();
    clip_to_field();
    draw_bodies();
    draw_power();
}

/* ---- where things start ------------------------------------------------- */

static int32_t touching(const body* a, const body* b) {
    int32_t sa = side_of(a), sb = side_of(b), reach = (sa + sb) * 3 / 8;
    int32_t dx = a->x + sa / 2 - b->x - sb / 2, dy = a->y + sa / 2 - b->y - sb / 2;
    return dx < reach && dx > -reach && dy < reach && dy > -reach;
}

/* Outside the field, on the side it comes from; what stands still, inside. A
 * rare thing has a long way to come. */
static void place(body* b) {
    int32_t side = side_of(b), moves = thing_of(b)->moves;
    int32_t before = side + bge_random(field_h / 2);
    b->x = bge_random(field_w - side);
    b->y = bge_random(field_h - side);
    if (bge.preview) return;
    if (thing_of(b)->rare) before += field_h * 2 + bge_random(field_h * 2);
    if (moves == BGE_FALLS) b->y = -before;
    else if (moves == BGE_RISES) b->y = field_h + before - side;
    else if (moves == BGE_ACROSS || moves == BGE_CHASES) b->x = -before;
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
        b->kind = kind;
        if (count > 1) place_clear(b);
    }
}

static void place_player(void) {
    body* me = &bodies[0];
    int32_t side = side_of(me);
    want_x = (field_w - side) / 2;
    want_y = throws() && move->throw_way == BGE_DOWN ? 0 : field_h - side;
    if (move->steer == BGE_STEER_RISE) {
        want_x = field_w / 5;
        want_y = field_h / 3;
    }
    me->x = want_x;
    me->y = want_y;
    rising = 0;
}

/* "More" is more of what moves by itself and is met all the time. */
static int32_t thing_of_more(int32_t i) {
    const bge_thing* t = &move->thing[i];
    return t->moves > BGE_STILL && !t->rare;
}

static void enter(void) {
    int32_t i, player = 0;
    move = bge_find(BGE_S_PART + BGE_P_MOVE);
    field_w = bge.field.w * FINE;
    pads_h = bge.field.h / 7;
    if (pads_h < 40) pads_h = 40;
    field_h = (bge.field.h - (pads() ? pads_h : 0)) * FINE;
    unit = (field_w < field_h ? field_w : field_h) / (150 * FINE);
    if (unit < 1) unit = 1;
    while (move->thing[player].moves != BGE_PLAYER) ++player;
    count = 0;
    add(player, 1);
    place_player();
    for (i = 0; i < move->count; ++i) {
        if (i != player) add(i, move->thing[i].many + (thing_of_more(i) ? bge.more : 0));
    }
    had_more = bge.more;
    for (i = 0; i < SHOTS; ++i) shots[i].kind = NO_SHOT;
    shot.pic = move->throw_pic;
    shot.big = 1;
    safe_until = bge.now + SAFE_MS;
    power_until = power_shown = 0;
}

/* One more of each: a stage has gone by without a new round. */
static void add_more(void) {
    int32_t i;
    if (bge.more <= had_more) return;
    had_more = bge.more;
    for (i = 0; i < move->count; ++i) add(i, thing_of_more(i));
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
        pad_at(&b, i ? pads() - 1 : 0);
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
    me->x = nearer(me->x, held(want_x, field_w - side), by);
    me->y = nearer(me->y, held(want_y, field_h - side), by);
    if (me->y == 0 || me->y == field_h - side) rising = 0;
}

static int32_t power_of(int32_t which) { return move->power == which && bge.now < power_until; }

static void move_thing(body* b, int32_t i) {
    int32_t by = field_h * (bge.speed + 2 + i % 3) * bge.dt / (power_of(BGE_SLOW) ? 40000 : 20000);
    switch (thing_of(b)->moves) {
        case BGE_FALLS: b->y += by; break;
        case BGE_RISES: b->y -= by; break;
        case BGE_ACROSS: b->x += by; break;
        case BGE_CHASES:
            by = by / 2 + 1;
            b->x = nearer(b->x, bodies[0].x, by);
            b->y = nearer(b->y, bodies[0].y, by);
            break;
    }
}

static int32_t gone(const body* b) {
    int32_t moves = thing_of(b)->moves;
    return (moves == BGE_FALLS && b->y >= field_h) || (moves == BGE_RISES && b->y <= -side_of(b)) ||
           (moves == BGE_ACROSS && b->x >= field_w);
}

/* What a touch, a hit or a thing that got away does; 1 when the thing is used
 * up and comes again from its side. */
static int32_t happens(int32_t what) {
    if (what == BGE_POINT) {
        bge_good(BGE_GO_ON);
    } else if (what == BGE_WIN) {
        bge_good(BGE_GO_ON);
        bge_done();
    } else if (what == BGE_LIFE && bge.now >= safe_until && !power_of(BGE_SAFE)) {
        safe_until = bge.now + SAFE_MS;
        bge_bad(BGE_GO_ON);
    } else if (what == BGE_POWERS) {
        power_until = bge.now + move->lasts * 1000;
        power_shown = 1;
        braino_sound(BRAINO_LEVEL_UP);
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
            me->x = old_x;
            me->y = old_y;
        }
    }
    uncover(me, old_x, old_y);
}

/* By something thrown, which is then gone (step_shot() rubs it out). */
static int32_t is_hit(const body* b) {
    int32_t i;
    if (!thing_of(b)->hit) return 0;
    for (i = 0; i < SHOTS; ++i) {
        if (shots[i].kind == SHOT && touching(b, &shots[i])) {
            shots[i].kind = SPENT;
            return happens(thing_of(b)->hit);
        }
    }
    return 0;
}

static void step_thing(int32_t i) {
    body* b = &bodies[i];
    int32_t old_x = b->x, old_y = b->y;
    move_thing(b, i);
    if (gone(b)) {
        happens(thing_of(b)->away);
        place_clear(b);
    } else if ((touching(b, &bodies[0]) && happens(thing_of(b)->touch)) || is_hit(b)) {
        place_clear(b);
    }
    uncover(b, old_x, old_y);
}

/* ---- throwing ----------------------------------------------------------- */

static int32_t throw_asked(void) {
    bge_box b;
    if (move->steer != BGE_STEER_SIDES || bge.y < bge.field.y + field_h / FINE) return bge.down;
    pad_at(&b, 1);
    return bge.down && bge.x >= b.x && bge.x < b.x + b.w;
}

/* From the middle of the player, side by side. */
static void throw_all(void) {
    const body* me = &bodies[0];
    int32_t i, many = move->throws + (power_of(BGE_THROW_MORE) ? 2 : 0), side = unit * 16 * FINE;
    for (i = 0; i < SHOTS; ++i) {
        if (shots[i].kind != NO_SHOT) return;      /* one that has hit is still to be rubbed out */
    }
    if (!throw_asked()) return;
    braino_sound(BRAINO_TAP);
    for (i = 0; i < many; ++i) {
        int32_t beside = (2 * i - many + 1) * side / 2;
        shots[i].kind = SHOT;
        shots[i].x = me->x + (side_of(me) - side) / 2 + (move->throw_way == BGE_RIGHTWARD ? 0 : beside);
        shots[i].y = me->y + (side_of(me) - side) / 2 + (move->throw_way == BGE_RIGHTWARD ? beside : 0);
    }
}

static void step_shot(body* s) {
    int32_t old_x = s->x, old_y = s->y, by = field_h * bge.dt / 800;
    if (s->kind == NO_SHOT) return;
    if (move->throw_way == BGE_UP) s->y -= by;
    else if (move->throw_way == BGE_DOWN) s->y += by;
    else s->x += by;
    if (s->y < -side_of(s) || s->y > field_h || s->x > field_w) s->kind = NO_SHOT;
    if (s->kind == SPENT) {
        s->kind = NO_SHOT;
        s->y = -field_h;
    }
    uncover(s, old_x, old_y);
}

static void frame(void) {
    int32_t i;
    clip_to_field();
    step_player();
    if (throws()) throw_all();
    for (i = 0; i < SHOTS; ++i) step_shot(&shots[i]);
    for (i = 1; i < count; ++i) step_thing(i);
    add_more();
    draw_bodies();
    draw_power();
}

const bge_part bge_move_part = {enter, frame, draw, 0};
