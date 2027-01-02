// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The guest side of Braino's WebAssembly host API: everything a game from a
 * card may call. It is API 3; a game's game.txt says the lowest it needs
 * (`api = 1` for one that uses nothing newer, checked against
 * src/wasm/CardGame.h), and it is what every console that plays
 * card games offers: every ESP32 product image, the Linux card images and
 * the Android build. A call is added under a new API number; none is
 * taken away or changed. wasm/tapsquare/ is a whole game written against
 * it, and docs/WASM_SPIKE.md is the record of how it was arrived at.
 *
 * An app is a .wasm module that imports these functions from the module
 * "braino" and exports two of its own:
 *
 *   void init(void);            once, after the module is loaded
 *   void leave(void);           (may be left out) once, as the game closes:
 *                               Home, another game, or the console asleep for
 *                               a quarter of an hour. Save here: a game is
 *                               never kept, so what it saved is what it goes
 *                               on from. Nothing it draws is seen. Not called
 *                               when the game failed or its card was pulled
 *   void frame(int32_t now);    once per console frame, now = braino_millis()
 *
 * and may export a third, which a console that does not know it ignores:
 *
 *   void redraw(void);          the game's area has been cleared
 *
 * The screen saver, sleep and the lock screen draw over a game, and what it
 * had drawn is gone when it comes back. The console clears the area, calls
 * redraw() and then frame() as before: draw everything there, or note that
 * the next frame() must. A game that draws everything every frame needs no
 * redraw(). One that rubs out what moved with a small black box of its own is
 * not such a game, even if it draws all its pieces every frame: it must
 * export redraw(), or it is started again after a wake and its round is lost.
 * One that has none and does not draw its picture again within a
 * second is started from the beginning, so a game that draws its menu once,
 * or its board once and then only what moves, should export it. What it had
 * left black need not be drawn: the console clears to black. Draw nothing in
 * init(): the area is cleared before the first frame().
 *
 * Every drawing call runs as native code on the console: the app decides
 * WHAT to draw, the console's renderer does the pixels. Coordinates are in
 * the app's own area -- the panel below the top bar -- whose size
 * screen_w()/screen_h() answer; anything outside it is clipped natively, so
 * an app cannot draw over the top bar and Home stays reachable. A position,
 * a size or a radius outside -32768..32767 is not clipped: that call draws
 * nothing at all, so fill the area with screen_w() and screen_h(), never
 * with a huge number.
 *
 * init() and each frame() must return within three seconds, or the console
 * ends the app and goes home. Up to five seconds of waiting for the card in
 * one of them, loading and saving, are not counted.
 *
 * Colours are RGB565. Pixel buffers (blit, sprite) are RGB565 in the app's
 * linear memory, little-endian, 2-byte aligned; the console reads them in
 * place or a few at a time, and checks every pointer against the memory.
 *
 * The console's pacing is its own: frame() is called at most every 20 ms
 * (50 Hz), from the same loop that runs every other screen. */

#pragma once

#include <stdint.h>

#if defined(__wasm__)
#define BRAINO_IMPORT(name) __attribute__((import_module("braino"), import_name(name)))
#define BRAINO_EXPORT(name) __attribute__((export_name(name)))
#else
/* The console's own compiler reads this file too, to hold the numbers below
 * to the firmware's (src/wasm/WasmPlay.cpp); there the calls are only
 * names, declared and never called. */
#define BRAINO_IMPORT(name)
#define BRAINO_EXPORT(name)
#endif

/* One rectangle of a batch for fill_rects(): 12 bytes, packed as declared. */
typedef struct {
    int16_t x, y, w, h;
    uint16_t colour;
    uint16_t pad;
} braino_rect;

typedef struct {
    int32_t down;   /* 1 while the panel is pressed */
    int32_t x, y;   /* in the app's area; meaningful only while down */
} braino_touch;

BRAINO_IMPORT("screen_w")   int32_t braino_screen_w(void);
BRAINO_IMPORT("screen_h")   int32_t braino_screen_h(void);
/* Thousandths of a second since this game was opened: 0 in init(). Time the
 * console spent covered by the saver or asleep is counted. */
BRAINO_IMPORT("millis")     int32_t braino_millis(void);

BRAINO_IMPORT("fill_rect")  void braino_fill_rect(int32_t x, int32_t y, int32_t w, int32_t h,
                                                  int32_t colour);
/* `count` rectangles in one call: the same pixels as `count` fill_rect()
 * calls, minus the interpreter's cost of making them. At most 4096, or the
 * app is stopped; and one call paints at most four times the app's area: the
 * first rectangle that would pass that, and every one after it, is not
 * drawn. */
BRAINO_IMPORT("fill_rects") void braino_fill_rects(const braino_rect* rects, int32_t count);
/* Something the player presses: a filled rectangle with an outline. Draw
 * every button, answer and square that can be pressed with this, and a
 * console with keys, a remote or a phone can select it and press it; the
 * game still reads the press as a touch at its middle. */
BRAINO_IMPORT("button")     void braino_button(int32_t x, int32_t y, int32_t w, int32_t h,
                                               int32_t fill, int32_t edge);
BRAINO_IMPORT("line")       void braino_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                                             int32_t colour);
BRAINO_IMPORT("fill_circle") void braino_fill_circle(int32_t x, int32_t y, int32_t r,
                                                     int32_t colour);
/* w*h RGB565 pixels, row after row. */
BRAINO_IMPORT("blit")       void braino_blit(int32_t x, int32_t y, int32_t w, int32_t h,
                                             const uint16_t* pixels);
/* As blit, but pixels equal to `key` are not drawn. */
BRAINO_IMPORT("sprite")     void braino_sprite(int32_t x, int32_t y, int32_t w, int32_t h,
                                               const uint16_t* pixels, int32_t key);
/* `len` bytes of ASCII at (x, y), top left; font 1 (small) or 2. `bg` < 0
 * draws no background. */
BRAINO_IMPORT("text")       void braino_text(int32_t x, int32_t y, const char* s, int32_t len,
                                             int32_t font, int32_t fg, int32_t bg);

BRAINO_IMPORT("touch")      int32_t braino_touch_read(braino_touch* out);
/* Not given to games yet: always 0. Draw what is pressed with
 * braino_button() and read braino_touch_read(). */
BRAINO_IMPORT("keys")       int32_t braino_keys(void);

/* On a bench only, and nothing at all on a player's console: a line on the
 * log, the first 64 bytes, anything but printable ASCII shown as a full stop.
 * Heard four times a second at most; the rest are counted, and the count is
 * logged when the app closes. */
BRAINO_IMPORT("log")        void braino_log(const char* s, int32_t len);
/* On a bench only, as log(). Names the phase the app is in now ("sprites", "plasma"): the console keeps
 * frame-rate and timing figures per mark, so a benchmark can say which
 * workload cost what. */
BRAINO_IMPORT("mark")       void braino_mark(const char* s, int32_t len);

/* ---- what a game keeps, plays and lights (src/wasm/WasmPlay.cpp) ------
 *
 * Everything below is what the console's own games are given beside the
 * panel, in the same shapes. Storage is the active player's and this app's
 * alone: an app cannot name another app's data or another player's, and
 * nothing Guest saves is kept (the table's slot excepted, as for every game
 * across consoles). No name of anybody's is ever given to an app. */

/* What is too much to hold, a piece at a time: pictures, questions, levels.
 * They are data1.bin to data8.bin in the game's folder, 1 MB together at the
 * most, and its game.wasm has to name them: Braino's own tools do that as they
 * pack a game with the files beside its source, and for one compiled by hand
 * `python tools/game_maker/card.py files <folder>` does, in a copy of Braino's
 * repository, each time game.wasm or a file changes. A game.wasm that names
 * none gets -1 for every read. Reads `len` bytes, 4096 at the most, of
 * data<file>.bin from `at`, and returns how many there were: fewer, or 0, at
 * the end of the file, -1 when it cannot be read now. Always be ready for -1:
 * the card may be out, and an ESP32 board opens its card for each piece only
 * with 17 KB of its memory free, 14,520 bytes of them in one block. The
 * smallest boards have 21 KB for a game when their Wi-Fi is set up, so there
 * every read is -1: have something to show without the file. Reading takes
 * tens of milliseconds on a board: once a question, never every frame. API 2. */
BRAINO_IMPORT("file_read")    int32_t braino_file_read(int32_t file, int32_t at, void* dst, int32_t len);

/* Four slots of at most 512 bytes. A load fills `len` bytes only if that
 * many were saved: give it the same size the save did. A save can be dropped,
 * and a load find nothing though something was saved: an ESP32 board opens
 * its card only with 17 KB of memory free, 14,520 bytes of them in one block,
 * and the smallest boards have 21 KB for a game when their Wi-Fi is set up. So
 * there a game that takes more than 4 KB keeps nothing in these slots, nor in
 * the table's below: be playable from the beginning. What could not be
 * loaded is not saved over. The best score is kept there too. */
BRAINO_IMPORT("store_load")   int32_t braino_store_load(int32_t slot, void* dst, int32_t len);
BRAINO_IMPORT("store_save")   void braino_store_save(int32_t slot, const void* src, int32_t len);
/* The table's slot: a game being played against another console, which
 * belongs to the console whoever is holding it, Guest too. `seat`: who it is
 * played against, so that near_table() finds that console again, or -1. API 4. */
BRAINO_IMPORT("table_load")   int32_t braino_table_load(void* dst, int32_t len);
BRAINO_IMPORT("table_save")   void braino_table_save(int32_t seat, const void* src, int32_t len);
BRAINO_IMPORT("table_clear")  void braino_table_clear(void);
/* The player's best score at this app; score_best() keeps `value` if it
 * beats it and says whether it did. Where there is no room to open the card
 * it is written as the game closes. */
BRAINO_IMPORT("score_get")    int32_t braino_score_get(void);
BRAINO_IMPORT("score_best")   int32_t braino_score_best(int32_t value, int32_t lower_is_better);

/* A cue from the console's sound vocabulary, sixteen a second at most (hal/Sound.h, in its order:
 * 0 Tap, 1 Select, 2 Correct, 3 Wrong, ... up to the held note). Mute holds.
 * The firmware will not build if a number below stops naming the same cue
 * there (static_asserts in src/wasm/WasmPlay.cpp). */
BRAINO_IMPORT("sound")        void braino_sound(int32_t cue);
enum { BRAINO_TAP = 0, BRAINO_SELECT = 1, BRAINO_CORRECT = 2, BRAINO_WRONG = 3,
       BRAINO_COIN = 5, BRAINO_LEVEL_UP = 6, BRAINO_VICTORY = 7, BRAINO_GAME_OVER = 8,
       BRAINO_YOUR_TURN = 14 };
/* The case light, 0xRRGGBB, for at most two seconds. Less than a third of a
 * second after the last time it does nothing. */
BRAINO_IMPORT("light")        void braino_light(int32_t rgb, int32_t ms);
/* 0 .. below-1, from the console's generator. */
BRAINO_IMPORT("random")       int32_t braino_random(int32_t below);
/* Leave for the launcher, after this frame. */
BRAINO_IMPORT("go_home")      void braino_go_home(void);

/* ---- two consoles (API 4) ----------------------------------------------
 *
 * For a game whose game.txt says `nearby` under `needs` or `better-with`; any
 * other is told that there is nobody, and sends nothing. The beacon and Nearby
 * must both be on as well.
 *
 * A console nearby is a SEAT, a number from 0 to 7 that is good while the game
 * is open. The game is never told who it is: near_label() has the console
 * write what it is called, and a game that is saved names the seat
 * (table_save()) and asks for it again (near_table()).
 *
 * A move is five small numbers, exactly what every built-in game sends:
 * session 0-63, ply 0-127, from and to 0-63 but never both 63 (that is
 * near_end()), ack 0-127. 0 to 0 at ply 0 is the presence that answers an
 * invitation, as every built-in game sends it. A number out of range stops the
 * app. Every console in range hears every move: it is a broadcast, not a
 * private line.
 *
 * A session is this game's once it has invited a seat with it, was shown that
 * seat's invitation to this game (near_seat(), near_invite_for_us(),
 * near_take_join()), drew it with near_fresh_session(), or has it with its
 * saved game: table_save() keeps the one last used with that seat. Under any
 * other near_turn_from() hears nothing, and near_publish() and near_end()
 * answer 0. */
#define BRAINO_SEATS 8

typedef struct {
    uint32_t silent_ms;   /* since it was last heard */
    uint8_t seat;
    uint8_t session;
    uint8_t flags;        /* BRAINO_SEAT_* */
    uint8_t pad;
} braino_seat;

enum {
    BRAINO_SEAT_INVITING = 1,        /* offering us a game */
    BRAINO_SEAT_FOR_THIS_GAME = 2,   /* ... of this app */
    BRAINO_SEAT_WE_MOVE_FIRST = 4,   /* if we accept */
    BRAINO_SEAT_IN_GAME = 8,
    BRAINO_SEAT_WITH_US = 16,
    BRAINO_SEAT_ASKING = 32,         /* asking somebody else */
    BRAINO_SEAT_SAME_APP = 64,       /* has this app open too */
    BRAINO_SEAT_GIVE_WAY = 128       /* each asked the other at once, and it is us
                                        who near_stop() and accept theirs */
};

typedef struct {
    uint8_t session, ply, from, to, ack;
    uint8_t ended;   /* they stopped: from and to mean nothing */
    uint8_t pad[2];
} braino_turn;

/* How many are heard now. Then ask each seat, 0 to BRAINO_SEATS - 1: 1 and
 * `out` filled while the console in it is heard, else 0. */
BRAINO_IMPORT("near_count")   int32_t braino_near_count(void);
BRAINO_IMPORT("near_seat")    int32_t braino_near_seat(int32_t seat, braino_seat* out);
/* Writes what that console is called at (x, y), ten letters at most, as text()
 * does: the administrator's name for it, or its own four characters. It is
 * written for a seat that is not heard too. */
BRAINO_IMPORT("near_label")   void braino_near_label(int32_t seat, int32_t x, int32_t y, int32_t font,
                                                     int32_t fg, int32_t bg);
/* A number that this console and that one both work out alike for a session:
 * deal or roll from it and nothing need be sent. 0 with nobody there. */
BRAINO_IMPORT("near_seed")    int32_t braino_near_seed(int32_t seat, int32_t session);
/* The seat the saved game (table_save()) is with, heard or not; -1 for none. */
BRAINO_IMPORT("near_table")   int32_t braino_near_table(void);
/* -1 if it could not go out; else 1 when this console moves first. */
BRAINO_IMPORT("near_invite")  int32_t braino_near_invite(int32_t seat, int32_t session);
BRAINO_IMPORT("near_invite_for_us") int32_t braino_near_invite_for_us(braino_seat* out);
/* A Join pressed on the console's own invitation notice, taken once. */
BRAINO_IMPORT("near_take_join") int32_t braino_near_take_join(braino_seat* out);
/* 1 when it is on the air. 0 is "not now", and nothing went out: 120 a minute
 * is the most, and the same move said again is not counted. */
BRAINO_IMPORT("near_publish") int32_t braino_near_publish(int32_t session, int32_t ply, int32_t from,
                                                          int32_t to, int32_t ack);
BRAINO_IMPORT("near_end")     int32_t braino_near_end(int32_t session, int32_t ply, int32_t ack);
BRAINO_IMPORT("near_stop")    void braino_near_stop(void);
BRAINO_IMPORT("near_stop_later") void braino_near_stop_later(void);
BRAINO_IMPORT("near_turn_from") int32_t braino_near_turn_from(int32_t seat, int32_t session,
                                                              braino_turn* out);
BRAINO_IMPORT("near_silent_ms") int32_t braino_near_silent_ms(int32_t seat);
BRAINO_IMPORT("near_away_ms") int32_t braino_near_away_ms(int32_t seat);
BRAINO_IMPORT("near_fresh_session") int32_t braino_near_fresh_session(int32_t low_bits,
                                                                      int32_t low_bit_count);

/* ---- API 3 ------------------------------------------------------------- */

/* A picture packed with the game, by its number, in the w by h pixels at
 * (x, y): one made exactly that size, or a drawing, which is made any size on
 * a ground of the colour `ground`. Its pixels never pass through the game, so
 * it takes none of the game's memory. 480 by 480 at the most.
 *
 * Returns 1 when it is there. Otherwise the console has filled the place
 * itself, with a frame and "Picture not found" in the player's language, and
 * the game only has to go on -- a quiz with another question: 0 when it has no
 * picture of that number and size, -1 when it is damaged, -2 when there is no
 * memory for it just now.
 *
 * A game.wasm has no pictures of this kind: there the answer is always 0, with
 * "Picture not found" in the place. */
BRAINO_IMPORT("picture")      int32_t braino_picture(int32_t number, int32_t x, int32_t y, int32_t w,
                                                     int32_t h, int32_t ground);

/* Shapes the console fills, many in one call: far quicker than working out
 * their rows in the game. 4096 at most, and one call paints at most about
 * four times the app's area. */
typedef struct {
    int16_t x, y, w, h;
    uint16_t colour;
    uint16_t kind;      /* BRAINO_SHAPE_*; one it does not know draws nothing */
} braino_shape;

enum {
    BRAINO_SHAPE_RECT = 0,
    BRAINO_SHAPE_CLIP = 1,        /* draws nothing: those after it stay inside this rectangle */
    BRAINO_SHAPE_LINE = 2,        /* from x, y to the point w, h */
    BRAINO_SHAPE_WIDE = 3,        /* the same, two pixels wide */
    BRAINO_SHAPE_WIDE_DOWN = 4,   /* and two pixels high as well */
    BRAINO_SHAPE_DISC = 5,        /* its middle x, y; its radius w */
    BRAINO_SHAPE_RING = 6,        /* and the radius of its hole h */
    BRAINO_SHAPE_FRAME = 7,       /* a rectangle's edge, one pixel */
    BRAINO_SHAPE_TRIANGLE = 8     /* x, y; w, h; and the next entry's x, y, which draws nothing itself */
};
BRAINO_IMPORT("fill_shapes")  void braino_fill_shapes(const braino_shape* shapes, int32_t count);

static inline int32_t braino_strlen(const char* s) {
    int32_t n = 0;
    while (s[n]) ++n;
    return n;
}

static inline uint16_t braino_rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
