// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Tracing: a finger follows a glyph's strokes, in their order and their way.
 *
 * The strokes are walked in steps of the same length, and nothing of the walk
 * is kept but where it is: the guide is one walk from end to end, and the
 * player's own is another that goes a step whenever the finger is near enough
 * to the next one. The ink of a step covers the mark that stood there, so
 * nothing is ever rubbed out. */
#include "engine.h"

static const bge_trace* trace;
static const uint16_t* glyphs;
static bge_box paper, side;
static int32_t at, done, answered, started;
static int32_t near, radius, step, last_x, last_y;

/* ---- the walk ----------------------------------------------------------- */

static int32_t scale, left, top;        /* of the glyph on the panel, scale in 1/256 */
static int32_t least[2], most[2];       /* where the glyph's points lie in the box of its letters */
static int32_t pen;                     /* the colour of its guide */
static const uint8_t* point;            /* the one being walked to */
static int32_t strokes, points;         /* how many are left */
static int32_t x, y;                    /* where the walk is, in 1/16 of a pixel */

static int32_t to_x(void) { return left * 16 + (point[0] * scale >> 4); }
static int32_t to_y(void) { return top * 16 + (point[1] * scale >> 4); }

static const uint8_t* glyph(void) { return (const uint8_t*)glyphs + glyphs[3 + trace->item[at].glyph]; }

static void measure(void) {
    const uint8_t* p = glyph();
    int32_t lines = *p++, n, i;
    least[0] = least[1] = 255;
    most[0] = most[1] = 0;
    while (lines-- > 0) {
        n = *p++ * 2;
        for (i = 0; i < n; ++i) {
            if (*p < least[i & 1]) least[i & 1] = *p;
            if (*p > most[i & 1]) most[i & 1] = *p;
            ++p;
        }
    }
}

/* The glyph itself as large as goes in the box and in its middle, but no more
 * than twice as large as the box of all its letters would be: a small letter
 * was lost on the paper, and a full stop is not to fill it. The pen goes with
 * the box. */
static void lay_out(const bge_box* b) {
    int32_t i, room, side = b->w < b->h ? b->w : b->h;
    measure();
    radius = side / 50 + 2;
    step = radius / 2 + 1;
    scale = 0xFFFF;
    for (i = 0; i < 2; ++i) {
        room = (i ? b->h : b->w) * 512 / glyphs[i];
        if (room < scale) scale = room;
    }
    for (i = 0; i < 2; ++i) {
        room = ((i ? b->h : b->w) - 6 * radius) * 256 / (most[i] - least[i] + 1);
        if (room < scale) scale = room;
    }
    left = b->x + b->w / 2 - ((least[0] + most[0]) * scale >> 9);
    top = b->y + b->h / 2 - ((least[1] + most[1]) * scale >> 9);
}

/* To the beginning of the next stroke; 0 when there is none. */
static int32_t next_stroke(void) {
    if (strokes-- <= 0) return 0;
    points = *point++ - 1;
    x = to_x();
    y = to_y();
    point += 2;
    return 1;
}

static void walk_from_start(void) {
    const uint8_t* g = glyph();
    strokes = *g;
    point = g + 1;
    next_stroke();
}

static int32_t size_of(int32_t v) { return v < 0 ? -v : v; }

/* Near enough to the root of a sum of squares: 4% out at the most. */
static int32_t length_of(int32_t dx, int32_t dy) {
    dx = size_of(dx);
    dy = size_of(dy);
    int32_t more = dx > dy ? dx : dy, less = dx + dy - more;
    int32_t bent = (more * 7 + less * 4) >> 3;
    return bent > more ? bent : more;
}

/* One step on: 1 along the stroke, 2 at the start of another, 0 at the end. */
static int32_t walk(void) {
    int32_t go = step << 4;
    while (points > 0) {
        int32_t dx = to_x() - x, dy = to_y() - y, far = length_of(dx, dy);
        if (far > go) {
            x += dx * go / far;
            y += dy * go / far;
            return 1;
        }
        x += dx;
        y += dy;
        go -= far;
        point += 2;
        --points;
    }
    return next_stroke() ? 2 : 0;
}

static void dot(int32_t r, int32_t colour) { braino_fill_circle(x >> 4, y >> 4, r, colour); }

/* ---- drawing ------------------------------------------------------------ */

/* Dots some steps apart, or a pale line, and a larger mark where each stroke
 * begins. */
static void draw_glyph(int32_t r, int32_t every) {
    int32_t n = 0, went = 2;
    walk_from_start();
    do {
        if (went == 2) n = 0;
        if (n++ % every == 0) dot(went == 2 ? r + 1 : r, pen);
        went = walk();
    } while (went);
}

static void draw_paper(void) {
    braino_button(paper.x - 2, paper.y - 2, paper.w + 4, paper.h + 4, 0xFFFF, bge.accent);
    lay_out(&paper);
    pen = bge.soft;
    if (trace->guide == BGE_GUIDE_DOTS) draw_glyph(radius / 3 + 1, 4);
    else if (trace->guide == BGE_GUIDE_ARROW) draw_glyph(radius, 1);
    walk_from_start();
    dot(radius, bge.accent);
}

/* Beside it: the picture, and the word or the letter. With no guide on the
 * paper, the shape itself, small. */
static bge_box part_of_side;

static void draw_side_picture(void) {
    int32_t pic = trace->item[at].pic;
    bge_box* b = &part_of_side;
    *b = side;
    b->h = side.h * 2 / 3;
    if (trace->guide == BGE_GUIDE_NONE) {
        lay_out(b);
        pen = bge.ink;
        draw_glyph(1, 1);
    } else if (pic != BGE_NO_PIC) {
        bge_pic_in(b, pic, -1);
    } else {
        b->h = 0;
    }
}

static void draw_side_words(void) {
    const bge_trace_item* item = &trace->item[at];
    bge_box* b = &part_of_side;
    b->y += b->h;
    b->h = side.h - b->h;
    bge_words(b, item->word ? item->word : item->label, bge.ink, bge.ground);
}

static void place(void) {
    paper = bge.field;
    paper.x += 6;
    paper.y += 6;
    paper.w -= 12;
    paper.h -= 12;
    side = paper;
    if (bge.w > bge.h) {
        paper.w = paper.w * 5 / 8;
        side.x += paper.w + 6;
        side.w -= paper.w + 6;
    } else {
        paper.h = paper.h * 5 / 8;
        side.y += paper.h + 6;
        side.h -= paper.h + 6;
    }
    near = (paper.w < paper.h ? paper.w : paper.h) / (4 + 3 * trace->care);
}

/* ---- the round ---------------------------------------------------------- */

static void enter(void) {
    trace = bge_find(BGE_S_PART + BGE_P_TRACE);
    glyphs = bge_find(BGE_S_GLYPHS);
    if (bge.preview) at = bge.item;
    else if (!started) at = bge_random(trace->count / trace->round) * trace->round;
    started = 1;
    done = answered = 0;
    bge.n = 1;
    bge.of = trace->round;
    if (bge.preview) bge.it = trace->item[at].label;
    place();
}

/* The letter that was traced, large, on the page that follows it. */
static void answer(void) {
    lay_out(&bge.beside);
    pen = bge.accent;
    draw_glyph(radius, 1);
}

/* The next glyph; a round takes up where the last one ended. */
static void next_item(void) {
    answered = 0;
    if (++at >= trace->count) at = 0;
    if (++done >= trace->round) bge_done();
    else ++bge.n;
}

static void draw(void) {
    if (answered) next_item();
    if (done >= trace->round) return;
    draw_side_picture();
    draw_side_words();
    draw_paper();
}

/* The finger is at (fx, fy): every step near it is inked, a few at a time, so
 * that it has to be followed and cannot be waited out. */
static void ink_near(int32_t fx, int32_t fy) {
    int32_t steps = 4;
    while (steps-- > 0 && !answered && length_of(fx - (x >> 4), fy - (y >> 4)) <= near) {
        dot(radius, 0x18C5);
        if (!walk()) {
            answered = 1;
            bge_good(trace->item[at].label);
        } else {
            dot(radius, bge.accent);
        }
    }
}

static void frame(void) {
    int32_t i;
    if (bge.left_out) {
        answered = 1;
        redraw();
        return;
    }
    if (bge.tap) {
        last_x = bge.x;
        last_y = bge.y;
    }
    if (!bge.down) return;
    for (i = 1; i <= 4; ++i) ink_near(last_x + (bge.x - last_x) * i / 4, last_y + (bge.y - last_y) * i / 4);
    last_x = bge.x;
    last_y = bge.y;
}

const bge_part bge_trace_part = {enter, frame, draw, answer};
