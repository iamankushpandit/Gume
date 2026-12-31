// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The pack: one game as the engine reads it. This file is the one definition
 * of its bytes. tools/game_maker/describe/pack.py writes it from a checked
 * description, tools/game_maker/describe/weld.py puts it at __heap_base in an
 * engine image, and wasm/engine/core.c finds it there.
 *
 * Little-endian. The pack starts at an address that is a multiple of 16, every
 * section starts at a multiple of 4 from the pack's start, and every u16 below
 * lies at an even offset in its section. The engine does not look for
 * mistakes in it: check.py and pack.py have, and the console checks the SHA-256
 * of the whole .wasm, which the pack is inside.
 *
 * Sizes are for a small board, where all of this is memory for as long as the
 * game is open: see README.md beside this file for the sum. */
#pragma once

#include <stdint.h>

#define BGE_FORMAT 1

/* ---- the header, 16 bytes, then the section table ---------------------- */

typedef struct {
    uint8_t kind;      /* BGE_S_* */
    uint8_t zero;
    uint16_t offset;   /* from the pack's start */
    uint16_t bytes;
} bge_section;         /* 6 bytes */

typedef struct {
    uint8_t magic[4];  /* "BGP1" */
    uint16_t format;   /* BGE_FORMAT */
    uint16_t total;    /* bytes of the whole pack, padded to a multiple of 4 */
    uint16_t arena;    /* bytes wanted after it: the largest stage file, or 0 */
    uint8_t parts;     /* bit BGE_P_* for each part the game uses */
    uint8_t flags;     /* BGE_F_* */
    uint8_t page;      /* with BGE_F_PREVIEW: which page, from 0 */
    uint8_t item;      /*   and which item of its part, from 0 */
    uint16_t sections; /* how many entries follow */
    bge_section section[];
} bge_pack;

/* The game opens at `page` and `item`, draws it once and stands still. */
#define BGE_F_PREVIEW 1

enum {
    BGE_S_META = 1, BGE_S_PAGES = 2, BGE_S_NUMBERS = 3, BGE_S_SOUNDS = 4,
    BGE_S_STRINGS = 5, BGE_S_PICS = 6, BGE_S_GLYPHS = 7,
    BGE_S_PART = 16    /* + BGE_P_*: one for each part */
};

/* The parts, in the schema's order. */
enum {
    BGE_P_CHOOSE = 0, BGE_P_TRACE = 1, BGE_P_MOVE = 2, BGE_P_BOARD = 3,
    BGE_P_CARDS = 4, BGE_P_STORY = 5, BGE_P_BEAT = 6, BGE_P_SORT = 7,
    BGE_PARTS = 8
};

/* ---- STRINGS ------------------------------------------------------------
 * One after another: a byte that says how many bytes follow, then those. A
 * string is named by its offset in this section, a bge_ref. The section's
 * first byte is 0, so that ref 0 is "no words"; the same words twice are
 * stored once. No string is longer than 143 bytes.
 *
 * A byte is one of
 *   0x20..0x7E  itself
 *   0x01..0x08  a number put in as it is drawn: the slots below. Each is one
 *               to four digits wide.
 *   0x09        {it}: the letter, the answer or the thing just done
 *   0x80..0x86  a mark for the letter after it, which is plain ASCII. An e
 *               with an acute accent is 0x80 'e', a capital one 0x80 'E'.
 *   0x87        the two letters after it are one: 0x87 'o' 'e'.
 *   0x88, 0x89  the signs that open an exclamation and a question in Spanish
 * Any mark goes with any letter, so there is no table of letters to keep in
 * step. What has no mark here (sharp s) is written in ASCII by the packer or refused by the check. */
typedef uint16_t bge_ref;

enum {
    BGE_SLOT_SCORE = 1,   /* {score}  points in this round */
    BGE_SLOT_GOAL = 2,    /* {goal}   what is needed */
    BGE_SLOT_LIVES = 3,   /* {lives} */
    BGE_SLOT_STAGE = 4,   /* {stage}  from 1 */
    BGE_SLOT_BEST = 5,    /* {best}   the player's best so far */
    BGE_SLOT_TIME = 6,    /* {time}   seconds left */
    BGE_SLOT_N = 7,       /* {n}      which question, letter or thing this is, from 1 */
    BGE_SLOT_OF = 8,      /* {of}     how many there are in this round */
    BGE_SLOT_IT = 9       /* {it}     words, not a number */
};
enum {
    BGE_MARK_ACUTE = 0x80, BGE_MARK_GRAVE = 0x81, BGE_MARK_CIRCUMFLEX = 0x82,
    BGE_MARK_DIAERESIS = 0x83, BGE_MARK_TILDE = 0x84, BGE_MARK_CEDILLA = 0x85,
    BGE_MARK_RING = 0x86, BGE_MARK_JOIN = 0x87,
    BGE_SIGN_EXCLAIM = 0x88, BGE_SIGN_ASK = 0x89
};
#define BGE_STRING_MOST 143

/* ---- the sixteen colours ------------------------------------------------
 * A colour is its place in the schema's list, and the digit of a picture's
 * grid. RGB565, so a page that draws one uses the same numbers. */
#define BGE_COLOURS { \
    0x10C7 /* night  */, 0x18C5 /* ink    */, 0xFFFF /* white  */, 0xFEA0 /* sun    */, \
    0xFCA3 /* orange */, 0xE1C7 /* red    */, 0xFC77 /* pink   */, 0x9AB9 /* violet */, \
    0x4A94 /* indigo */, 0x2BBB /* blue   */, 0x7E9E /* sky    */, 0x1D33 /* teal   */, \
    0x3D8B /* green  */, 0x24A8 /* leaf   */, 0xEEF6 /* sand   */, 0x9CF4 /* grey   */ }

/* ---- META, 10 bytes ----------------------------------------------------- */
typedef struct {
    bge_ref title;
    uint8_t ground, ink, accent;   /* colours */
    uint8_t parts;                 /* how many: 1 to 3 */
    uint8_t part[3];               /* BGE_P_*, main first */
    uint8_t zero;
} bge_meta;                        /* 10 bytes */

/* ---- PAGES: u16 count, then the pages in the order of the description --- */
enum { BGE_START = 0, BGE_PLAY = 1, BGE_RIGHT = 2, BGE_WRONG = 3, BGE_BETWEEN = 4, BGE_END = 5, BGE_LOST = 6 };
enum { BGE_GO_PLAY = 0, BGE_GO_START = 1, BGE_GO_AGAIN = 2, BGE_GO_HOME = 3 };
#define BGE_NO_PIC 0xFF

typedef struct {
    bge_ref label;   /* 0: no such button */
    uint8_t goes;    /* BGE_GO_* */
    uint8_t zero;
} bge_button_of;

/* What the words of each kind of page are:
 *   all but play   lines in the middle, under the picture or beside it
 *   play     words[0] is the line at the top while it is played
 *            ("Stars {score} of {goal}"); words[1] a line under it that says
 *            what to do. A button that goes to play is "leave this one out".
 * A game that is lost shows its lost page, or its end page if it has none:
 * where nothing can be won, running out of hearts or time is only the end.
 * After an answer the right or the wrong page is shown if there is one. Two or
 * three play pages are for two or three parts, in the parts' order. */
typedef struct {
    uint8_t kind;            /* BGE_START ... */
    uint8_t pic;             /* a picture, or BGE_NO_PIC */
    bge_ref words[3];
    bge_button_of button[2];
} bge_page;                  /* 16 bytes */

/* ---- NUMBERS, 8 bytes ---------------------------------------------------
 * `harder` is what each stage after the first adds. A game of one stage gets
 * harder too: a step every five points, eight steps at the most. */
#define BGE_FASTER 1
#define BGE_MORE 2
typedef struct {
    uint8_t lives, goal, stages, speed;
    uint8_t harder;          /* BGE_FASTER, BGE_MORE, or both */
    uint8_t zero;
    uint16_t seconds;
} bge_numbers;

/* ---- SOUNDS, 4 bytes: the numbers of braino_sound(), BGE_QUIET for none -- */
#define BGE_QUIET 0xFF
typedef struct { uint8_t good, bad, win, lose; } bge_sounds;

/* ---- PICS ---------------------------------------------------------------
 * u16 count, u16 offset[count] from the section's start, then the pictures.
 * One is 16 rows of 16, as runs that never cross the end of a row, a byte a
 * run: high nibble 1 to 15, that many of the colour in the low nibble; high
 * nibble 0, low nibble + 1 with nothing drawn. A picture may name all sixteen
 * colours and still have holes. */

/* ---- GLYPHS: what is traced ---------------------------------------------
 * u16 width, u16 height of the box the points are in; u16 count, u16
 * offset[count] from the section's start; then the glyphs. One is a byte for
 * how many strokes, then for each a byte for how many points (2 or more) and
 * those as x, y, a byte each. The engine lays its own dots along the lines
 * between the points, so the packer leaves out every point that is less than
 * about a two-hundredth of the box off the line without it: a cursive letter
 * is then some 40 bytes. y goes down. */

/* ---- one section for each part ------------------------------------------ */

typedef struct {
    bge_ref ask, answer, wrong[3];   /* wrong: 0 for one that is not there */
    uint8_t pic;
    uint8_t count;                   /* how many of `pic` in a row, or 0 */
} bge_choose_item;                   /* 12 bytes */
typedef struct {
    uint8_t count, mixed;            /* mixed: 1, or 0 for as written */
    bge_choose_item item[];
} bge_choose;

enum { BGE_GUIDE_NONE = 0, BGE_GUIDE_DOTS = 1, BGE_GUIDE_ARROW = 2 };
typedef struct {
    bge_ref label, word;             /* the letter itself; the word beside it */
    uint8_t glyph, pic;
} bge_trace_item;                    /* 6 bytes */
typedef struct {
    uint8_t count, guide, care, round;
    bge_trace_item item[];
} bge_trace;

enum { BGE_STEER_SIDES = 0, BGE_STEER_FINGER = 1, BGE_STEER_RISE = 2, BGE_STEER_JUMP = 3 };
enum { BGE_PLAYER = 0, BGE_STILL = 1, BGE_FALLS = 2, BGE_RISES = 3, BGE_ACROSS = 4, BGE_CHASES = 5,
       BGE_ALONG = 6 };
/* What happens when the player touches a thing, when something thrown hits it
 * (BGE_NOTHING, BGE_POINT or BGE_POWERS), and when it leaves the field by
 * itself (BGE_NOTHING, or BGE_LIFE for a heart).
 *
 * BGE_STEER_JUMP is a game on the ground: the player stands on it at the left,
 * a tap jumps and gravity brings it down. What goes BGE_ALONG lies on the
 * ground and comes along it from the right, one at a time; its `away` may be
 * BGE_POINT too, and is when the player is past it. What goes BGE_ACROSS
 * there comes from the right as well, as high as a jump. The two are used with
 * each other only. */
enum { BGE_NOTHING = 0, BGE_POINT = 1, BGE_LIFE = 2, BGE_WIN = 3, BGE_WALL = 4, BGE_POWERS = 5 };
enum { BGE_UP = 0, BGE_DOWN = 1, BGE_RIGHTWARD = 2 };
enum { BGE_NO_POWER = 0, BGE_THROW_MORE = 1, BGE_SLOW = 2, BGE_SAFE = 3 };
typedef struct {
    uint8_t pic, moves, touch, many, big;
    uint8_t hit, away;
    uint8_t rare;                    /* 1: comes now and then, not all the time */
} bge_thing;                         /* 8 bytes */
/* The player throws when there is a picture for it: `throws` at a time side by
 * side, and again once none of them is left on the screen. A power lasts
 * `lasts` seconds: two more at a throw, everything at half its speed, or
 * nothing that takes a heart. */
typedef struct {
    uint8_t count, steer;
    uint8_t throw_pic;               /* BGE_NO_PIC: nothing is thrown */
    uint8_t throw_way, throws;       /* BGE_UP ...; 1 to 3 */
    uint8_t power, lasts;
    uint8_t ground;                  /* BGE_STEER_JUMP: the ground's colour + 1; else 0 */
    bge_thing thing[];
} bge_move;                          /* 8 bytes, then the things */

enum { BGE_IS_PLAYER = 0, BGE_IS_GOAL = 1, BGE_IS_POINT = 2, BGE_IS_DANGER = 3, BGE_IS_WALKER = 4 };
typedef struct { uint8_t pic, is; } bge_legend;
typedef struct {
    uint8_t rows, cols;
    bge_legend legend[6];
    uint8_t cell[];                  /* rows * cols: 0 floor, 1 wall, 2 + a place in legend */
} bge_board;

typedef struct { bge_ref a, b; uint8_t a_pic, b_pic; } bge_pair;   /* 6 bytes */
typedef struct {
    uint8_t count, zero;
    bge_pair pair[];
} bge_cards;

/* A scene with no choice is an ending. The first in the list is where the
 * story starts. */
typedef struct {
    bge_ref text;
    uint8_t pic, choices;
    struct { bge_ref say; uint8_t to, zero; } choice[2];   /* to: a place in the list, from 0 */
} bge_scene;                         /* 12 bytes */
typedef struct {
    uint8_t count, zero;
    bge_scene scene[];
} bge_story;

typedef struct {
    uint8_t tempo;                   /* beats a minute; a step is half a beat */
    uint8_t quicken, steps, zero;
    uint8_t hit[4];                  /* bit n % 8 of hit[n / 8]: step n is an x */
} bge_beat;                          /* 8 bytes */

typedef struct { bge_ref name; uint8_t pic, bin; } bge_sorted;    /* 4 bytes */
typedef struct {
    uint8_t bins, count;
    bge_sorted row[];                /* the bins first (their `bin` is 0), then the things */
} bge_sort;

/* The packer is Python: what a C compiler makes of these is what it must
 * write, so no compiler may put anything between the fields. */
_Static_assert(sizeof(bge_section) == 6 && sizeof(bge_pack) == 16, "the header");
_Static_assert(sizeof(bge_meta) == 10 && sizeof(bge_page) == 16, "META and PAGES");
_Static_assert(sizeof(bge_numbers) == 8 && sizeof(bge_sounds) == 4, "NUMBERS and SOUNDS");
_Static_assert(sizeof(bge_choose_item) == 12 && sizeof(bge_choose) == 2, "CHOOSE");
_Static_assert(sizeof(bge_trace_item) == 6 && sizeof(bge_trace) == 4, "TRACE");
_Static_assert(sizeof(bge_thing) == 8 && sizeof(bge_move) == 8, "MOVE");
_Static_assert(sizeof(bge_board) == 14 && sizeof(bge_pair) == 6, "BOARD and CARDS");
_Static_assert(sizeof(bge_scene) == 12 && sizeof(bge_beat) == 8, "STORY and BEAT");
_Static_assert(sizeof(bge_sorted) == 4 && sizeof(bge_sort) == 2, "SORT");
