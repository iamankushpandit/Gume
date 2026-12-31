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
 * (bge_clip_top, bge_clip_end).
 *
 * A GAME ON THE GROUND IS FAIR BECAUSE OF HOW IT IS MEASURED, not because
 * somebody chose good numbers. A jump is so long and so high as the widest and
 * the tallest thing in the game ask for, with JUMP_SPARE_MS to press in, and
 * it is measured along the ground, so what comes twice as fast is jumped in
 * half the time and just as far. Two things never come closer to each other
 * than a jump and LAND_MS more. So every one can be jumped, at every speed;
 * test_engine.py tries them all. */
#include "engine.h"

#define MOST 24
#define FINE 8                 /* places are kept in eighths of a pixel */
#define SAFE_MS 1200           /* after a life is lost, nothing takes another */
#define SHOTS 5                /* thrown at once, a power's two among them */
#define SHOT 6                 /* the kind of what is thrown: after the six things */
#define NO_SHOT 7
#define SPENT 8                /* has hit, and is still on the panel */
#define JUMP_SPARE_MS 400
#define LAND_MS 600
#define SPLASH_MS 2500         /* and one who ran into one of them has this long, not SAFE_MS */
#define EARLY_MS 150           /* a tap this long before the player lands is a jump as it lands */
#define DASHES 5

typedef struct {
    int32_t x, y;              /* the top left corner */
    int32_t kind;
    int32_t state;             /* of what lies on the ground */
} body;

/* RESTING and more: a rare thing that does not come this time, and how many
 * times it has not. It comes every second to fourth time and never the first:
 * the house at the end of the road is not the first thing on it. */
enum { COMING, PAST, RESTING };

static const bge_move* move;
static body bodies[MOST];      /* the player is the first */
static body shots[SHOTS];
static bge_thing shot;
static int32_t count, unit, field_w, field_h, safe_until, power_until, power_shown, had_more;
static int32_t want_x, want_y, rising;
static int32_t line, deep;     /* the ground: its edge from the field's top, and its height, in pixels */
static int32_t ground_colour, scrolled, asked_at, flown, jump_long, jump_high;
static uint8_t top_row[6], end_row[6];   /* of each thing's picture: where it begins, and the row after it */
static int32_t pads_h;         /* the row of arrows under the field: 40, and more on a large panel */

static const bge_thing* thing_of(const body* b) { return b->kind >= SHOT ? &shot : &move->thing[b->kind]; }
static int32_t scale_of(const body* b) { return unit * thing_of(b)->big; }
static int32_t side_of(const body* b) { return scale_of(b) * 16 * FINE; }

/* Between 0 and most. */
static int32_t held(int32_t v, int32_t most) { return v < 0 ? 0 : v > most ? most : v; }

static int32_t jumps(void) { return move->steer == BGE_STEER_JUMP; }

/* ---- drawing ------------------------------------------------------------ */

/* What is drawn next is cut to the air (0) or to the ground (1), and the
 * colour that is behind it there. Without a ground it is all air. */
static int32_t behind(int32_t half) {
    bge_clip_top = bge.field.y;
    bge_clip_end = bge.field.y + field_h / FINE;
    if (half) bge_clip_top += line;
    else if (jumps()) bge_clip_end = bge.field.y + line;
    return half ? ground_colour : bge.ground;
}

/* With `holes` what is behind it is left as it is. */
static void draw_pic(const body* b, int32_t holes) {
    int32_t half;
    if (b->x >= field_w) return;
    for (half = 0; half <= jumps(); ++half) {
        int32_t under = behind(half);
        bge_pic(thing_of(b)->pic, b->x / FINE, bge.field.y + (b->y >> 3), scale_of(b), holes ? -1 : under);
    }
}

static void draw_body(const body* b) {
    if (b->state < RESTING) draw_pic(b, 0);
}

static void rub(int32_t x, int32_t y, int32_t w, int32_t h) {
    int32_t half;
    if (x >= bge.w) return;
    for (half = 0; half <= jumps(); ++half) {
        int32_t colour = behind(half);
        bge_rect(x, y, w, h, colour);
    }
}

/* The ground where a body was and no longer is. */
static void uncover(const body* b, int32_t old_x, int32_t old_y) {
    int32_t side = scale_of(b) * 16, x = b->x / FINE, y = b->y >> 3;
    int32_t dx = x - (old_x / FINE), dy = y - (old_y >> 3);
    old_x /= FINE;
    old_y = (old_y >> 3) + bge.field.y;
    y += bge.field.y;
    if (dx >= side || dx <= -side || dy >= side || dy <= -side) {
        rub(old_x, old_y, side, side);
        return;
    }
    if (dy) rub(old_x, dy > 0 ? old_y : y + side, side, dy > 0 ? dy : -dy);
    if (dx) rub(dx > 0 ? old_x : x + side, old_y, dx > 0 ? dx : -dx, side);
}

static int32_t throws(void) { return move->throw_pic != BGE_NO_PIC; }

/* Side to side has two pads and one between them to throw, tap to rise and tap
 * to jump one, and the finger none. */
static int32_t pads(void) {
    if (move->steer == BGE_STEER_SIDES) return 2 + throws();
    return move->steer >= BGE_STEER_RISE;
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

/* The player's square has rubbed out some of what it jumps over. */
static void draw_in_front(void) {
    int32_t i, side = side_of(&bodies[0]);
    for (i = 1; i < count; ++i) {
        const body* b = &bodies[i];
        if (b->state < RESTING && b->x < bodies[0].x + side && b->x + side_of(b) > bodies[0].x) draw_pic(b, 1);
    }
}

static void draw_bodies(void) {
    int32_t i = count;
    while (i-- > 0) draw_body(&bodies[i]);
    if (jumps()) draw_in_front();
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

/* Marks on the ground that go by with it: each is drawn where it is now, and
 * rubbed out where it was `went` pixels ago. */
static void draw_dashes(int32_t went) {
    int32_t i, wide = 10 * unit, all = bge.w + wide, y = bge.field.y + line + deep - 3 * unit;
    int32_t dark = ground_colour >> 1 & 0x7BEF;
    for (i = 0; i < DASHES; ++i) {
        int32_t x = (i * all / DASHES + all - scrolled / FINE) % all - wide;
        braino_fill_rect(x, y, wide, unit, dark);
        if (went) braino_fill_rect(x + wide, y, went, unit, ground_colour);
    }
}

static void draw_ground(void) {
    braino_fill_rect(0, bge.field.y + line, bge.w, deep, ground_colour);
    draw_dashes(0);
}

static void draw(void) {
    draw_pads();
    if (jumps()) draw_ground();
    draw_bodies();
    draw_power();
}

/* ---- where things start ------------------------------------------------- */

static int32_t touching(const body* a, const body* b) {
    int32_t sa = side_of(a), sb = side_of(b), reach = (sa + sb) * 3 / 8;
    int32_t dx = a->x + sa / 2 - b->x - sb / 2, dy = a->y + sa / 2 - b->y - sb / 2;
    return dx < reach && dx > -reach && dy < reach && dy > -reach;
}

/* ---- on the ground ---- */

/* The rows of a picture that something is drawn in. */
static void measure(int32_t i) {
    const uint16_t* table = bge_find(BGE_S_PICS);
    const uint8_t* run = (const uint8_t*)table + table[1 + move->thing[i].pic];
    int32_t at = 0;
    top_row[i] = 16;
    end_row[i] = 16;
    if (move->thing[i].pic == BGE_NO_PIC) top_row[i] = 0;
    else do {
        int32_t length = *run >> 4;
        if (length) {
            if (top_row[i] == 16) top_row[i] = at >> 4;
            end_row[i] = (at >> 4) + 1;
        } else {
            length = (*run & 15) + 1;
        }
        at += length;
        ++run;
    } while (at < 256);
}

/* A puddle, a hole: what is no higher than half its picture lies in the ground. */
static int32_t lies(int32_t kind) { return end_row[kind] - top_row[kind] <= 8; }

/* How high the player has to be to be over it. */
static int32_t height_of(const body* b) {
    if (lies(b->kind)) return 4 * unit * FINE;
    return (end_row[b->kind] - top_row[b->kind]) * scale_of(b) * FINE * 3 / 4;
}

/* Where it is when it is on the ground: what lies in it is level with its
 * edge, what stands on it stands a little way in. */
static int32_t rest_y(const body* b) {
    if (b != bodies && lies(b->kind)) return (line - top_row[b->kind] * scale_of(b)) * FINE;
    return (line + 3 * unit - end_row[b->kind] * scale_of(b)) * FINE;
}

static int32_t power_of(int32_t which) { return move->power == which && bge.now < power_until; }

/* How far the ground goes in so many milliseconds. */
static int32_t along(int32_t ms) { return field_w * (bge.speed + 6) * ms / (power_of(BGE_SLOW) ? 50000 : 25000); }

/* The ground is as deep as what lies in it. */
static void measure_ground(void) {
    int32_t i, high;
    deep = 14 * unit;
    for (i = 0; i < move->count; ++i) {
        measure(i);
        high = (end_row[i] - top_row[i]) * unit * move->thing[i].big + 4 * unit;
        if (move->thing[i].moves == BGE_ALONG && lies(i) && high > deep) deep = high;
    }
    line = field_h / FINE - deep;
    ground_colour = move->ground ? bge_colour(move->ground - 1) : bge.soft;
    scrolled = flown = 0;
    asked_at = -EARLY_MS;
}

/* As far and as high as the widest and the tallest thing ask for: over seven
 * tenths of its length a jump is higher than half its height. */
static void measure_jump(void) {
    int32_t i, wide = 0;
    body b = {0, 0, 0, 0};
    jump_high = side_of(bodies) * 5 / 4;
    for (i = 0; i < move->count; ++i) {
        b.kind = i;
        if (move->thing[i].moves != BGE_ALONG) continue;
        if (side_of(&b) > wide) wide = side_of(&b);
        if (height_of(&b) * 2 > jump_high) jump_high = height_of(&b) * 2;
    }
    if (jump_high > rest_y(bodies)) jump_high = rest_y(bodies);
    jump_long = (side_of(bodies) + wide) * 15 / 14 + along(JUMP_SPARE_MS);
}

static int32_t rests(const body* b) {
    int32_t times = b->state < RESTING ? 0 : b->state - RESTING;
    if (!thing_of(b)->rare || bge.preview) return COMING;
    return times && !bge_random(4 - times) ? COMING : RESTING + 1 + times;
}

/* Behind the last of those that come, and never the same way round: two that
 * are still to come may change places. */
static void place_along(body* b) {
    int32_t i, last = 0, space;
    body* other = &bodies[bge_random(count)];
    space = jump_long + along(LAND_MS) + 24 * unit * FINE;
    for (i = 1; i < count; ++i) {
        if (&bodies[i] != b && thing_of(&bodies[i])->moves == BGE_ALONG && bodies[i].x > last) last = bodies[i].x;
    }
    last += space;
    b->y = rest_y(b);
    b->state = rests(b);
    b->x = last;
    if (bge.preview) return;
    if (last < field_w) last = field_w;
    b->x = last + bge_random(space / (2 + bge.more));
    if (other != b && other != bodies && thing_of(other)->moves == BGE_ALONG && other->x >= field_w) {
        last = other->x;
        other->x = b->x;
        b->x = last;
    }
}

/* In the air: only one who jumps is there. */
static void place_over(body* b) {
    b->x = field_w + bge_random(field_w) * (thing_of(b)->rare ? 5 : 1);
    if (bge.preview) b->x = field_w * 2 / 3;
    b->y = rest_y(bodies) + (side_of(bodies) - side_of(b)) / 2 - jump_high + bge_random(jump_high / 4);
}

static int32_t on_ground(const body* b) { return jumps() && thing_of(b)->moves == BGE_ALONG; }

/* The player and a thing. */
static int32_t meets(const body* b) {
    int32_t apart, reach = (side_of(b) + side_of(bodies)) * 3 / 8;
    if (!on_ground(b)) return touching(b, bodies);
    apart = b->x + side_of(b) / 2 - bodies[0].x - side_of(bodies) / 2;
    return b->state == COMING && apart < reach && apart > -reach && rest_y(bodies) - bodies[0].y < height_of(b);
}

/* ---- and everywhere else ---- */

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
    if (on_ground(b)) {
        place_along(b);
        return;
    }
    b->state = COMING;
    if (jumps()) {
        place_over(b);
        return;
    }
    do place(b);
    while (--tries && touching(b, &bodies[0]));
}

static void add(int32_t kind, int32_t many) {
    while (many-- > 0 && count < MOST) {
        body* b = &bodies[count++];
        b->kind = kind;
        b->state = RESTING;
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
    if (jumps()) {
        want_x = field_w / 8;
        want_y = rest_y(me);
    }
    me->state = COMING;
    me->x = want_x;
    me->y = want_y;
    rising = 0;
}

/* "More" is more of what moves by itself and is met all the time. */
static int32_t thing_of_more(int32_t i) {
    const bge_thing* t = &move->thing[i];
    return t->moves > BGE_STILL && !t->rare;
}

static int32_t the_player(void) {
    int32_t i = 0;
    while (move->thing[i].moves != BGE_PLAYER) ++i;
    return i;
}

static void add_things(void) {
    int32_t i, player = the_player();
    for (i = 0; i < move->count; ++i) {
        if (i != player) add(i, move->thing[i].many + (thing_of_more(i) ? bge.more : 0));
    }
}

static void enter(void) {
    int32_t i;
    move = bge_find(BGE_S_PART + BGE_P_MOVE);
    field_w = bge.field.w * FINE;
    pads_h = bge.field.h / 7;
    if (pads_h < 40) pads_h = 40;
    field_h = (bge.field.h - (pads() ? pads_h : 0)) * FINE;
    unit = (field_w < field_h ? field_w : field_h) / (150 * FINE);
    if (unit < 1) unit = 1;
    count = 0;
    power_until = power_shown = 0;
    if (jumps()) measure_ground();
    add(the_player(), 1);
    place_player();
    if (jumps()) bge_next(measure_jump);
    bge_next(add_things);
    had_more = bge.more;
    for (i = 0; i < SHOTS; ++i) shots[i].kind = NO_SHOT;
    shot.pic = move->throw_pic;
    shot.big = 1;
    safe_until = bge.now + SAFE_MS;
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

/* A piece of a curve whose ends are on the ground. */
static void jump(body* me) {
    int32_t part;
    if (bge.tap) asked_at = bge.now;
    if (!flown) {
        if (bge.now - asked_at >= EARLY_MS) return;
        asked_at = -EARLY_MS;
        braino_sound(BRAINO_TAP);
    }
    flown += along(bge.dt);
    if (flown > jump_long) flown = 0;
    part = flown * 128 / (jump_long / 8);
    me->y = rest_y(me) - jump_high * (part * (1024 - part) / 256) / 1024;
}

static void move_ground(void) {
    int32_t was = scrolled / FINE;
    scrolled += along(bge.dt);
    draw_dashes(scrolled / FINE - was);
    if (scrolled / FINE >= bge.w + 10 * unit) scrolled -= (bge.w + 10 * unit) * FINE;
}

static void move_player(body* me) {
    int32_t side = side_of(me), by = field_w * bge.dt / 700;
    steer();
    if (move->steer == BGE_STEER_RISE) by = field_h;
    me->x = nearer(me->x, held(want_x, field_w - side), by);
    me->y = nearer(me->y, held(want_y, field_h - side), by);
    if (me->y == 0 || me->y == field_h - side) rising = 0;
}

static void move_thing(body* b, int32_t i) {
    int32_t by = field_h * (bge.speed + 2 + i % 3) * bge.dt / (power_of(BGE_SLOW) ? 40000 : 20000);
    if (jumps()) {
        by = along(bge.dt);
        b->x -= on_ground(b) ? by : by * 5 / 4;
        return;
    }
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
    if (jumps()) return b->x <= -side_of(b);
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
        safe_until = bge.now + (jumps() ? SPLASH_MS : SAFE_MS);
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
    if (jumps()) jump(me);
    else move_player(me);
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

/* What lies on the ground has got away when the player is past it. One that
 * was run through while nothing takes a heart counts for nothing. */
static void pass(body* b) {
    if (b->state != COMING) return;
    if (meets(b)) {
        b->state = PAST;
    } else if (b->x + side_of(b) * 7 / 8 < bodies[0].x + side_of(bodies) / 8) {
        b->state = PAST;
        happens(thing_of(b)->away);
    }
}

static void step_thing(int32_t i) {
    body* b = &bodies[i];
    int32_t old_x = b->x, old_y = b->y;
    move_thing(b, i);
    if (gone(b)) {
        if (!on_ground(b)) happens(thing_of(b)->away);
        place_clear(b);
    } else if ((meets(b) && happens(thing_of(b)->touch)) || is_hit(b)) {
        place_clear(b);
    } else if (on_ground(b)) {
        pass(b);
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

static void step_shots(void) {
    int32_t i;
    if (throws()) throw_all();
    for (i = 0; i < SHOTS; ++i) step_shot(&shots[i]);
}

static void step_things(void) {
    int32_t i;
    for (i = 1; i < count; ++i) step_thing(i);
}

static void draw_all(void) {
    draw_bodies();
    draw_power();
}

static void frame(void) {
    if (jumps()) {
        if (!flown) measure_jump();
        bge_next(move_ground);
    }
    bge_next(step_player);
    bge_next(step_shots);
    bge_next(step_things);
    bge_next(add_more);
    bge_next(draw_all);
}

const bge_part bge_move_part = {enter, frame, draw, 0};
