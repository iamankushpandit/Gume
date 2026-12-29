// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Braino WebAssembly spike: a graphics stress app.
 *
 * Not a game. Nine workloads, six seconds each, round and round, each one
 * announced to the console with braino_mark() so its frame rate and timing
 * are logged separately:
 *
 *   rects-call   300 random rectangles a frame, one host call each
 *   rects-batch  the same 300, in one fill_rects() call
 *   sprites      48 keyed 16x16 sprites bouncing, each erased and redrawn
 *   plasma       a 128x96 plasma computed in wasm every frame, blitted in strips
 *   lines        96 lines of a turning star, erased and redrawn
 *   text         16 rows of changing text
 *   fullscreen   the whole app area blitted every frame, in strips
 *   long         one long function that draws at its very end
 *   nested       eight functions one inside another, the innermost drawing
 *
 * The first two separate the interpreter's per-call cost from the panel's;
 * plasma is the one where the wasm code itself does the work; fullscreen is
 * the SPI ceiling. A tap moves on to the next workload.
 *
 * The last two are about shape, not speed. On an ESP32 a game's depth is the
 * length of the way through its functions (src/wasm/WasmDepth.h), so these go
 * as deep as a game may: tools/wasm_depth.py puts this app just under the
 * limit, and the console logs how much of the stack was really used when the
 * app closes. A console that ends it for going too deep gives a game less
 * than it promises.
 *
 * Built with clang alone (no libc): see build.sh. */

#include "../braino.h"

#define SCENE_MS 6000
#define RECTS 300
#define SPRITES 48
#define SPR 16
#define PLASMA_W 128
#define PLASMA_H 96
#define LINES 96

/* clang may lower loops to these even with -nostdlib. */
void* memset(void* d, int c, unsigned long n) {
    unsigned char* p = (unsigned char*)d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
void* memcpy(void* d, const void* s, unsigned long n) {
    unsigned char* p = (unsigned char*)d;
    const unsigned char* q = (const unsigned char*)s;
    while (n--) *p++ = *q++;
    return d;
}

static int32_t W, H;
static uint32_t rng = 0x9E3779B9u;
static uint32_t rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

static int8_t sinT[256];
static uint16_t palette[256];
/* One scratch buffer for the rectangles, the plasma and the fullscreen
 * strips, which never run at once. Pictures go out a strip at a time, never
 * whole: an ESP32 without PSRAM has about 47 KB of heap with the console up,
 * and linear memory, the runtime, its native stack and its compiled code all
 * come out of that. A 12 KB picture buffer left no room for the code. */
#define PIXBUF 1792   /* 3.5 KB: just under the 300 rectangles it shares with */
static union {
    uint16_t pix[PIXBUF];
    braino_rect rects[RECTS];
} scratch;
#define pixbuf scratch.pix
#define rects scratch.rects
#define ARTS 2   /* two designs, not four: each is 512 bytes of the heap */
static uint16_t ballArt[ARTS][SPR * SPR];

#define BG 0x0000
#define KEY 0xF81F

static void say(const char* s) { braino_log(s, braino_strlen(s)); }

static int itoa10(int32_t v, char* out) {
    char tmp[12];
    int n = 0, len = 0;
    uint32_t u = v < 0 ? (uint32_t)(-v) : (uint32_t)v;
    do { tmp[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    if (v < 0) out[len++] = '-';
    while (n) out[len++] = tmp[--n];
    return len;
}

static void buildTables(void) {
    /* sin over a quarter by its Taylor series, mirrored: no libm. */
    for (int i = 0; i < 64; ++i) {
        float x = (float)i * (3.14159265f / 128.0f);
        float x2 = x * x;
        float s = x * (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f)));
        int8_t v = (int8_t)(s * 127.0f);
        sinT[i] = v;
        sinT[127 - i] = v;
        sinT[128 + i] = (int8_t)-v;
        sinT[255 - i] = (int8_t)-v;
    }
    for (int i = 0; i < 256; ++i) {
        uint8_t r = (uint8_t)(128 + sinT[i]);
        uint8_t g = (uint8_t)(128 + sinT[(i + 85) & 255]);
        uint8_t b = (uint8_t)(128 + sinT[(i + 170) & 255]);
        palette[i] = braino_rgb(r, g, b);
    }
    static const uint16_t tint[ARTS] = {0xF800, 0x07E0};
    for (int k = 0; k < ARTS; ++k) {
        for (int y = 0; y < SPR; ++y) {
            for (int x = 0; x < SPR; ++x) {
                int dx = 2 * x - (SPR - 1), dy = 2 * y - (SPR - 1);
                int d = dx * dx + dy * dy;
                uint16_t c = KEY;
                if (d < 15 * 15) c = tint[k];
                if (d < 6 * 6 && dx < 0 && dy < 0) c = 0xFFFF;   /* a highlight */
                ballArt[k][y * SPR + x] = c;
            }
        }
    }
}

/* ---- scenes ---------------------------------------------------------- */

static void randomRects(void) {
    for (int i = 0; i < RECTS; ++i) {
        uint32_t r = rnd();
        rects[i].w = (int16_t)(4 + (r & 15));
        rects[i].h = (int16_t)(4 + ((r >> 4) & 15));
        rects[i].x = (int16_t)((r >> 8) % (uint32_t)(W - rects[i].w));
        rects[i].y = (int16_t)((r >> 16) % (uint32_t)(H - rects[i].h));
        rects[i].colour = (uint16_t)rnd();
    }
}

static void sceneRectsCall(void) {
    randomRects();
    for (int i = 0; i < RECTS; ++i)
        braino_fill_rect(rects[i].x, rects[i].y, rects[i].w, rects[i].h, rects[i].colour);
}

static void sceneRectsBatch(void) {
    randomRects();
    braino_fill_rects(rects, RECTS);
}

static struct { int16_t x, y, dx, dy; } balls[SPRITES];

static void spritesEnter(void) {
    for (int i = 0; i < SPRITES; ++i) {
        balls[i].x = (int16_t)(rnd() % (uint32_t)(W - SPR));
        balls[i].y = (int16_t)(rnd() % (uint32_t)(H - SPR));
        balls[i].dx = (int16_t)((rnd() % 5) + 1) * ((rnd() & 1) ? 1 : -1);
        balls[i].dy = (int16_t)((rnd() % 5) + 1) * ((rnd() & 1) ? 1 : -1);
    }
}

static void sceneSprites(void) {
    /* Erase every old box first, then draw every ball, so a ball is never
     * erased by its neighbour's erase. */
    for (int i = 0; i < SPRITES; ++i) braino_fill_rect(balls[i].x, balls[i].y, SPR, SPR, BG);
    for (int i = 0; i < SPRITES; ++i) {
        balls[i].x += balls[i].dx;
        balls[i].y += balls[i].dy;
        if (balls[i].x < 0) { balls[i].x = 0; balls[i].dx = -balls[i].dx; }
        if (balls[i].y < 0) { balls[i].y = 0; balls[i].dy = -balls[i].dy; }
        if (balls[i].x > W - SPR) { balls[i].x = (int16_t)(W - SPR); balls[i].dx = -balls[i].dx; }
        if (balls[i].y > H - SPR) { balls[i].y = (int16_t)(H - SPR); balls[i].dy = -balls[i].dy; }
        braino_sprite(balls[i].x, balls[i].y, SPR, SPR, ballArt[i % ARTS], KEY);
    }
}

static void scenePlasma(int32_t t) {
    int t1 = t >> 3, t2 = t >> 4, t3 = t >> 5;
    const int rowsPer = PIXBUF / PLASMA_W;
    for (int y0 = 0; y0 < PLASMA_H; y0 += rowsPer) {
        int rows = PLASMA_H - y0 < rowsPer ? PLASMA_H - y0 : rowsPer;
        uint16_t* p = pixbuf;
        for (int y = y0; y < y0 + rows; ++y) {
            int ry = sinT[(y * 3 + t2) & 255];
            for (int x = 0; x < PLASMA_W; ++x) {
                int v = sinT[(x * 2 + t1) & 255] + ry + sinT[((x + y) * 2 + t3) & 255] +
                        sinT[((x * x + y * y) >> 6) & 255];
                *p++ = palette[(v >> 1) & 255];
            }
        }
        braino_blit((W - PLASMA_W) / 2, (H - PLASMA_H) / 2 + y0, PLASMA_W, rows, pixbuf);
    }
}

static int16_t lineEnds[LINES][2];
static int linesDrawn;

static void sceneLines(int32_t t) {
    int cx = W / 2, cy = H / 2, rad = (H / 2) - 4;
    for (int i = 0; i < linesDrawn; ++i) braino_line(cx, cy, lineEnds[i][0], lineEnds[i][1], BG);
    for (int i = 0; i < LINES; ++i) {
        int a = (i * 256 / LINES + (t >> 4)) & 255;
        int x = cx + (sinT[(a + 64) & 255] * rad) / 127;
        int y = cy + (sinT[a] * rad) / 127;
        lineEnds[i][0] = (int16_t)x;
        lineEnds[i][1] = (int16_t)y;
        braino_line(cx, cy, x, y, palette[(i * 8 + (t >> 3)) & 255]);
    }
    linesDrawn = LINES;
}

static int32_t frameNo;

static void sceneText(int32_t t) {
    char buf[40];
    for (int row = 0; row < 16; ++row) {
        int n = 0;
        const char* label = "row ";
        while (*label) buf[n++] = *label++;
        n += itoa10(row, buf + n);
        buf[n++] = ' ';
        buf[n++] = 'f';
        buf[n++] = '=';
        n += itoa10(frameNo, buf + n);
        buf[n++] = ' ';
        buf[n++] = 't';
        buf[n++] = '=';
        n += itoa10(t, buf + n);
        braino_text(4, 2 + row * 13, buf, n, row & 1 ? 1 : 2, palette[(row * 16 + frameNo) & 255], BG);
    }
}

static void sceneFullscreen(int32_t t) {
    /* Strips of the whole width, as many rows as the buffer holds. */
    int rowsPer = PIXBUF / W;
    for (int y0 = 0; y0 < H; y0 += rowsPer) {
        int rows = H - y0 < rowsPer ? H - y0 : rowsPer;
        uint16_t* p = pixbuf;
        for (int y = 0; y < rows; ++y) {
            uint16_t c = palette[((y0 + y) + (t >> 3)) & 255];
            for (int x = 0; x < W; ++x) *p++ = (uint16_t)(c ^ (x & 0x1F));
        }
        braino_blit(0, y0, W, rows, pixbuf);
    }
}

/* ---- shapes ----------------------------------------------------------- */

/* Volatile, and never inlined, so the compiler can neither shorten the way
 * through these nor put one inside another. Four of the interpreter's
 * instructions a step. */
static volatile uint32_t mixed;
#define APART static __attribute__((noinline)) void
#define STEP mixed = (mixed ^ 0x9E3779B9u) + 0x9E37u;
#define STEPS4 STEP STEP STEP STEP
#define STEPS16 STEPS4 STEPS4 STEPS4 STEPS4

APART drawMixed(void) {
    char buf[12];
    braino_text(4, 4, buf, itoa10((int32_t)(mixed & 0xFFFF), buf), 2, 0xFFFF, BG);
}

APART sceneLong(void) {
    STEPS16 STEPS4 STEP STEP
    drawMixed();
}

#define NEST(name, inner) APART name(void) { STEP inner(); }
NEST(nest1, drawMixed)
NEST(nest2, nest1)
NEST(nest3, nest2)
NEST(nest4, nest3)
NEST(nest5, nest4)
NEST(nest6, nest5)
NEST(nest7, nest6)

APART sceneNested(void) {
    STEP
    nest7();
}

/* ---- the loop -------------------------------------------------------- */

static const char* const NAMES[] = {"rects-call", "rects-batch", "sprites", "plasma",
                                    "lines", "text", "fullscreen", "long", "nested"};
#define SCENES ((int)(sizeof(NAMES) / sizeof(NAMES[0])))

static int scene = -1;
static int32_t sceneStart;
static int wasDown;

static void enter(int s, int32_t now) {
    scene = s % SCENES;
    sceneStart = now;
    braino_fill_rect(0, 0, W, H, BG);
    linesDrawn = 0;
    if (scene == 2) spritesEnter();
    braino_mark(NAMES[scene], braino_strlen(NAMES[scene]));
}

BRAINO_EXPORT("init") void init(void) {
    W = braino_screen_w();
    H = braino_screen_h();
    buildTables();
    say("stress: tables built");
}

BRAINO_EXPORT("frame") void frame(int32_t now) {
    braino_touch touch;
    const int down = braino_touch_read(&touch);
    if (scene < 0) enter(0, now);
    else if ((down && !wasDown) || now - sceneStart >= SCENE_MS) enter(scene + 1, now);
    wasDown = down;

    switch (scene) {
        case 0: sceneRectsCall(); break;
        case 1: sceneRectsBatch(); break;
        case 2: sceneSprites(); break;
        case 3: scenePlasma(now); break;
        case 4: sceneLines(now); break;
        case 5: sceneText(now); break;
        case 6: sceneFullscreen(now); break;
        case 7: sceneLong(); break;
        default: sceneNested(); break;
    }
    ++frameNo;
}
