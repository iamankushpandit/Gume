// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the engine's files are to each other. core.c is the game around the
 * parts: the pages, the points, the lives, the clock, the stages. A part
 * (m_choose.c, m_trace.c ...) is one way of playing, and knows its own section
 * of the pack and nothing of any other part. An image is core.c, text.c, pic.c,
 * one to three parts and the file that lists them (parts_<set>.c, written by
 * tools/game_maker/engine/build.py).
 *
 * TWO THINGS DECIDE HOW THIS IS WRITTEN, and both are the smallest board's
 * (README.md beside this file). Every byte of code is about three there. And
 * on an ESP32 a function keeps 48 bytes of stack for every instruction it has
 * run until it returns, but gives them back at the top of a loop. So functions
 * are short and side by side, not inside each other; what a frame has to do is
 * a list of jobs that core.c goes through in one loop, a part's three among
 * them, each from the bottom of the stack. tools/wasm_depth.py measures it, and build.py refuses an image that
 * goes deeper than the smallest console allows. */
#pragma once

#include "../braino.h"
#include "pack.h"

typedef struct { int32_t x, y, w, h; } bge_box;

/* ---- what a part gives core.c ------------------------------------------
 *
 *   enter()    a round of this part begins: bge.item is where in its list (0,
 *              except in a preview). Set everything up; draw nothing.
 *   redraw()   draw all of it into bge.field, which is clear.
 *   frame()    called while it is being played, every 20 ms: a press is in
 *              bge.tap, a finger in bge.down, bge.x, bge.y. Draw what changed.
 *
 *   answer()   draw what was just done into bge.beside, on the page that says
 *              it was right when that page has no picture of its own.
 *
 * After bge_good() or bge_bad() with words, core.c calls neither frame() nor
 * redraw() until the player has seen the answer, and then redraw(): the part
 * goes on to its next item there. */
typedef struct {
    void (*enter)(void);
    void (*frame)(void);
    void (*redraw)(void);
    void (*answer)(void);       /* or 0 */
} bge_part;

/* In parts_<set>.c: by BGE_P_*, 0 for a part this image has not got. */
extern const bge_part* const bge_parts[BGE_PARTS];

extern const bge_part bge_choose_part, bge_trace_part, bge_move_part, bge_board_part,
    bge_cards_part, bge_story_part, bge_beat_part, bge_sort_part;

/* ---- what core.c tells everybody ---------------------------------------- */

typedef struct {
    int32_t now, dt;        /* milliseconds of play, and since the last frame (60 at the
                             * most): time stands still while a page is up or the console
                             * sleeps */
    int32_t w, h;           /* the whole area */
    bge_box field;          /* the part's: under the line at the top, above any button */
    bge_box beside;         /* where answer() draws */
    int32_t tap;            /* 1 in the frame a finger comes down */
    int32_t down, x, y;     /* x and y keep the last place after it has left */
    union {
        int32_t slot[9];    /* by BGE_SLOT_* - 1: what words may show */
        struct {
            int32_t score;  /* points in this round of this part */
            int32_t goal;   /* what is needed, or 0 */
            int32_t lives;
            int32_t stage;  /* from 1 */
            int32_t best;
            int32_t left;   /* seconds on the clock, or 0 */
            int32_t n, of;  /* the part's: which of how many this is */
            int32_t it;     /* the words of the last answer; a part sets it in enter() for
                             * a preview of the page that follows one */
        };
    };
    int32_t speed;          /* 1 to 9: the game's, and more with each stage if it says so */
    int32_t more;           /* how many more of each thing: 0, or one a stage after the first */
    int32_t item;           /* where a preview opens */
    int32_t preview;        /* 1: draw it once, as if in the middle of play */
    int32_t left_out;       /* 1 in the frame "leave this one out" is pressed */
    uint16_t ground, ink, accent, soft;   /* soft: between ground and ink, for guides and edges */
} bge_state;

extern bge_state bge;

/* What happened in the part. `words` is what the page that follows says
 * (the letter just traced, the right answer), or BGE_GO_ON where play does not
 * stop for it: a star that was caught. Each returns 1 when that ended the
 * round, and then the part does nothing more. */
#define BGE_GO_ON 0xFFFF
int32_t bge_good(bge_ref words);
int32_t bge_bad(bge_ref words);
/* The part has no more to give: its last item, its last pair, the way out. */
void bge_done(void);
/* Everything is to be drawn again before the next frame: for a new item. (It
 * is also what the console calls after a wake.) */
void redraw(void);

/* A part's frame() or redraw() that has more to do than the stack is deep for
 * leaves some of it here: each is called when what is running has returned,
 * in this order, six at the most. */
void bge_next(void (*what)(void));

/* A part's section of the pack, and any other's; 0 when it is not there. */
const void* bge_find(int32_t kind);
/* 0 to below - 1; the same every time in a preview. */
int32_t bge_random(int32_t below);
void bge_cue(int32_t sound);
void bge_shuffle(uint8_t* list, int32_t count);
/* 1 when this frame's press is in the box. */
int32_t bge_pressed(const bge_box* b);
/* A button with words on it, one or two lines, or a picture (words 0). */
void bge_button(const bge_box* b, bge_ref words, int32_t pic, int32_t fill);
/* Box number i of n in `in`, in rows of `cols`, `gap` apart. */
void bge_cell(bge_box* out, const bge_box* in, int32_t i, int32_t n, int32_t cols, int32_t gap);
void bge_fill(const bge_box* b, int32_t colour);
/* Black or white, whichever is read on that colour. */
int32_t bge_on(int32_t colour);

/* ---- text.c ------------------------------------------------------------- */

#define BGE_LINE 18         /* from one line of words to the next */
#define BGE_TOP 22          /* the line of words over a round */
/* How wide a string is on one line. */
int32_t bge_width(bge_ref s);
/* One line, its left end at x. */
void bge_text(int32_t x, int32_t y, bge_ref s, int32_t fg, int32_t bg);
/* In lines no wider than the box less 4 on each side, each in its middle and all of them in the
 * middle of its height; as many lines as it is tall for. */
void bge_words(const bge_box* b, bge_ref s, int32_t fg, int32_t bg);
/* How many lines that takes at this width. */
int32_t bge_lines(bge_ref s, int32_t width);

/* ---- pic.c -------------------------------------------------------------- */

int32_t bge_colour(int32_t index);   /* RGB565 */
/* A rectangle cut to the rows from bge_clip_top to bge_clip_end, and what
 * bge_pic() draws with. A part whose things come in from above the field or go
 * out below it sets the two in enter(); core.c opens them for every page. */
extern int32_t bge_clip_top, bge_clip_end;
void bge_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t colour);
/* Picture `pic` at a whole scale, 16 * scale on a side. Where it has holes the
 * colour `under` is drawn, or nothing when that is below 0. Nothing at all for
 * BGE_NO_PIC. */
void bge_pic(int32_t pic, int32_t x, int32_t y, int32_t scale, int32_t under);
/* As large as goes in the box, in its middle. */
void bge_pic_in(const bge_box* b, int32_t pic, int32_t under);
/* On an accent button: to the left (-1), to the right (1) or up (0). */
void bge_arrow(const bge_box* pad, int32_t way);

/* ---- deck.c: things asked one after another ----------------------------- */

#define BGE_RIGHT_ONE 0x24A8           /* leaf and red: which answer was which */
#define BGE_WRONG_ONE 0xE1C7
void bge_deck(int32_t count, int32_t mixed);   /* sets bge.n and bge.of too */
int32_t bge_deck_item(void);
/* On to the next, this one `again` later if it was missed; 0 when there is none. */
int32_t bge_deck_go(int32_t again);
/* The field in two: what is asked, and its answers, 6 apart. Says how many go
 * in a row, when the widest of them is so many pixels. */
int32_t bge_ask_boxes(bge_box* over, bge_box* under, int32_t answers, int32_t widest);
