// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include <initializer_list>

#include "ui/LogoMask.h"
#include "ui/RingColour.h"

/* The player picker: where the mark, the heading, every bubble and the foot
 * stand, and what colour a bubble is. Pure C++; test/host/player_bubbles_test.cpp
 * runs exactly this in every theme and on every panel. ProfileApp presses it,
 * ProfileDraw.cpp draws it, and the tour and LauncherLayout read it.
 *
 * ONE AXIS, THE MARK FIRST (issue 187, the owner's choice of 2026-12-24).
 * Everything stands on the panel's middle: the Braino mark at the top with
 * air above it, "Choose your profile" under it, and the players as one group
 * centred in what is left -- a row that is not full centred, not set left.
 * The signs are small in the top right corner, the battery at the bottom
 * left, Done at the bottom right for the administrator, and the copyright
 * centred at the foot. There is no strip across the top.
 *
 * THERE ARE SIX PLACES, always: five players at most and Guest, and in the
 * administrator's session, while there are fewer than five, Add Player is
 * one more bubble of the group.
 *
 * NOTHING TOUCHES A BUBBLE. The d-pad's selector stops on a fill and an
 * outline of one rectangle, and a rounded rectangle whose radius is half its
 * side is a circle, so a bubble is a stop like any button and its ring is
 * round. Two things follow. The selector takes a control that holds the middle
 * of another for the panel under it, so a pencil's middle is outside the
 * square its bubble stands in, or the bubble could not be reached with keys.
 * And taking the ring off paints the bubble's edge back plain, so a pencil or
 * an administrator's sign over that edge would be left with a bite in it. */
namespace PlayerBubbles {

constexpr uint8_t PLACES = 6;
constexpr int16_t SIGN = 18;        // Ui::CONTROL_H: a corner sign
constexpr int16_t FOOT_H = 34;      // the row Done and the battery are on
constexpr int16_t SIDE = 6;
constexpr int16_t NAME_H = 16;      // Ui::Type::Text
constexpr int16_t DISPLAY_H = 26;   // Ui::Type::Display
constexpr int16_t ABOVE = 7;        // over a bubble: the ring of the one in use, the shield
constexpr int16_t RING = 3;         // from the edge of the bubble in use to its ring
constexpr int16_t RING_W = 2;
/* From a bubble's edge to its shield and its pencil: past the ring of the
 * player in use, so the two stand at one place whoever is in use. */
constexpr int16_t CLEAR = RING + RING_W + 3;
constexpr int16_t FINGER = 28;      // how far round its middle a pencil is pressed from
constexpr int16_t STOP_AIR = 4;     // from a pencil to the edge of its stop: the ring's rows and one
constexpr int16_t STOP_CORNER = 6;
constexpr int16_t SMALL_SHORT = 240;   // the 2.8-inch board's short side
constexpr int16_t BOARD_SHORT = 320;   // the 4-inch board's: no board's is longer
constexpr int16_t SMALL_D = 42;        // a bubble on the 2.8-inch board, as it was
constexpr int16_t LEAST_D = 32;        // a bubble a finger finds at once

struct Box {
    int16_t x, y, w, h;
};

struct Place {
    int16_t cx, cy, r;      // the bubble
    int16_t px, py, pr;     // its pencil, and how far the d-pad's stop reaches round it
    int16_t lx, ly, lr;     // the administrator's sign; both signs reach lr from their middle
    int16_t nameY;          // the top of the name
    Box cell;               // the bubble and its name: what a press may land on
};

constexpr int16_t i16(int v) { return static_cast<int16_t>(v); }

/* ---- the mark and the heading ---------------------------------------------
 *
 * The mark is the first thing the eye meets and clearly wider than two
 * bubbles. On the 2.8-inch board it is the wordmark's own 26 rows; on any
 * panel no larger than the 4-inch board it is 32, a mask of its own
 * (Ui::Logo::WordBig), because a board draws a mask pixel for pixel and one
 * enlarged is blocks; larger than that -- a tablet's layout -- an eighth of
 * the short side, never more than three fifths of the width, drawn from the
 * artwork (ui/PanelArt.h).
 *
 * Two frames hold it. On a large panel the mark has air above it and the
 * signs stand in the corner above its line, with the heading at Display. On
 * a small board, and on any panel whose rows that frame would leave the
 * administrator's six places smaller than a small board's -- a television's
 * 480x270 is one -- the frame is compact: the mark near the top with the
 * signs beside it, and the heading at Text. Which one a panel gets is decided
 * by the panel alone, so every reader of it agrees. */
enum class Mark : uint8_t { Word, WordBig };   // Ui::Logo::Word, Ui::Logo::WordBig

/* Two signs, the padlock and the speaker, as every board has. */
constexpr int16_t TWO_SIGNS = 2 * SIGN + 4;

struct Frame {
    bool small;             // the 2.8-inch board's short side, or shorter
    bool compact;           // the signs beside the mark, the heading at Text
    Mark mark;
    float zoom;             // the mark over its mask: 1 on every board
    int16_t markW, markH, markTop;
    int16_t markX;          // its left edge: centred, or as near it as the signs allow
    int16_t signsY;         // the top of the corner signs
    int16_t headY, headH;   // the heading's row
};

/* What the picker is showing, measured by whoever draws it: the bubbles set
 * out depend on how many places there are, on the pencils (the
 * administrator's session, issue 188) and on how wide the names are. */
struct Look {
    uint8_t count = PLACES;     // the places taken: the players, Guest and Add Player
    bool pencils = false;       // a pencil beside each player
    bool done = false;          // Done at the foot's right
    int16_t widest = 0;         // the widest name, in Text
    int16_t copyW = 0;          // the copyright's width
    int16_t batteryW = 0;       // the battery badge's, 0 on a board with none
    int16_t signsW = TWO_SIGNS; // the corner's signs together
};

/* The foot: the copyright centred on Done's row between the battery and
 * Done, or on a line of its own above them where it does not fit there. */
struct Foot {
    int16_t copyY;          // the top of the copyright
    int16_t above;          // the last row the group may take
};

inline Foot foot(int16_t w, int16_t h, const Look& look) {
    const int left = 10 + look.batteryW + 8;
    const int right = look.done ? w - 94 - 8 : w - 8;
    const int x = (w - look.copyW) / 2;
    if (x >= left && x + look.copyW <= right) return Foot{i16(h - 22), i16(h - FOOT_H)};
    const int y = h - FOOT_H - 12;
    return Foot{i16(y), i16(y - 6)};
}

struct Group {
    bool fitted;            // false: nothing fitted, and the least bubble was taken
    uint8_t rows;
    uint8_t inRow[3];
    int16_t d, r, lr, pr;
    int16_t pitch;          // between two middles in a row
    int16_t pitchY;         // between two middles in a column
    int16_t top;            // the first row's middle
    int16_t freeTop, freeBottom;
};

/* From a bubble's edge to the top of its name: under the ring of the one in use. */
constexpr int16_t nameGap(int r) { return i16(RING + RING_W + 3 + r / 30); }
/* Between two rows: half a bubble where there is room, and never under a
 * fifth of one, or six rows. */
constexpr int leastRowGap(int d) { return d / 5 > 6 ? d / 5 : 6; }
constexpr int16_t lrOf(int r) { return i16(r / 3 < 7 ? 7 : r / 3 > 12 ? 12 : r / 3); }
constexpr int blockOf(int d) { return ABOVE + d + nameGap(d / 2) + NAME_H; }

/* Between two middles in a row: half a bubble between bubbles, room for the
 * names side by side, and in the administrator's look a pencil plainly
 * nearer its own bubble than the next -- half as much air again on the far
 * side, beside the bubble in use too, which is a little bigger. Twice the
 * air was tried: upright on the Tab A it took the bubbles down to 60. */
inline int pitchOf(int d, const Look& look, int16_t w, int cols) {
    const int lr = lrOf(d / 2);
    int p = d * 3 / 2;
    const int most = (w - 2 * SIDE) / cols;     // past this a name is cut to its column
    const int names = look.widest + 12 < most ? look.widest + 12 : most;
    if (names > p) p = names;
    /* An administrator's sign clear of the ring of the bubble before it. */
    const int r0 = d / 2;
    const int sign = r0 + 1 + r0 / 30 + RING + RING_W + (r0 + CLEAR + r0 / 30 + lr) * 90 / 100 + lr + 1;
    if (sign > p) p = sign;
    if (look.pencils) {
        const int own = CLEAR + STOP_AIR;       // from a bubble's edge to its pencil
        const int grow = 1 + d / 60;                    // the bubble in use: see place()
        const int pencil = d + own + (own * 3 + 1) / 2 + 2 * lr + grow;
        if (pencil > p) p = pencil;
        /* And a finger's width to press it in, on its own row, between the
         * bubble's edge there and the column's (see place() and hit()). */
        const int r = d / 2, dy = (r + CLEAR + lr + STOP_AIR) * 35 / 100;
        const int big = r + 1 + r / 30;                 // the bubble in use's edge
        int edge = 0;
        while ((edge + 1) * (edge + 1) + dy * dy <= big * big) ++edge;
        const int finger = 2 * (edge + 2 + FINGER);
        if (finger > p) p = finger;
    }
    return p;
}

/* How far a group reaches past the middles at its ends, either way: the ring
 * of the one in use, a name, the administrator's sign, a pencil. The same
 * both ways, so the middles stand on the axis. */
inline int reachOf(int d, const Look& look, int pitch) {
    const int r = d / 2, lr = lrOf(r);
    int reach = r + 1 + r / 30 + RING + RING_W;
    const int name = (look.widest < pitch - 2 ? look.widest : pitch - 2) / 2;
    if (name > reach) reach = name;
    const int shield = (r + CLEAR + r / 30 + lr) * 90 / 100 + lr;
    if (shield > reach) reach = shield;
    if (look.pencils) {
        const int pencil = r + CLEAR + 2 * (lr + STOP_AIR);
        if (pencil > reach) reach = pencil;
    }
    return reach;
}

/* The largest bubble rows of these lengths take on this panel, or 0. */
inline int largest(const uint8_t* rows, int n, int d0, const Look& look, int16_t w, int room) {
    int cols = 0;
    for (int i = 0; i < n; ++i) cols = rows[i] > cols ? rows[i] : cols;
    for (int d = d0; d >= LEAST_D; d -= 2) {
        const int pitch = pitchOf(d, look, w, cols);
        const bool across = 2 * reachOf(d, look, pitch) + (cols - 1) * pitch + 2 * SIDE <= w;
        const bool down = n * blockOf(d) + (n - 1) * leastRowGap(d) <= room;
        if (across && down) return d;
    }
    return 0;
}

inline Frame frameAs(int16_t w, int16_t h, int16_t signsW, bool compact) {
    const int shortSide = w < h ? w : h;
    Frame f{};
    f.small = shortSide <= SMALL_SHORT;
    f.compact = compact;
    f.zoom = 1.0f;
    int centre;
    if (f.small) {
        f.mark = Mark::Word;
        f.markW = LogoMask::WORD_WIDTH;
        f.markH = LogoMask::WORD_HEIGHT;
        centre = LogoMask::WORD_CENTRE;
    } else if (shortSide <= BOARD_SHORT) {
        f.mark = Mark::WordBig;
        f.markW = LogoMask::WORD_BIG_WIDTH;
        f.markH = LogoMask::WORD_BIG_HEIGHT;
        centre = LogoMask::WORD_BIG_CENTRE;
    } else {
        int mh = (shortSide + 4) / 8;
        while (mh > LogoMask::WORD_HEIGHT &&
               mh * LogoMask::WORD_WIDTH * 10 > w * 6 * LogoMask::WORD_HEIGHT) {
            --mh;
        }
        f.mark = Mark::Word;
        f.zoom = static_cast<float>(mh) / LogoMask::WORD_HEIGHT;
        f.markH = i16(mh);
        f.markW = i16(static_cast<int>(LogoMask::WORD_WIDTH * f.zoom + 0.5f));
        centre = static_cast<int>(LogoMask::WORD_CENTRE * f.zoom + 0.5f);
    }
    int x = w / 2 - centre;                     // where it looks centred: the sign hangs off
    if (compact) {
        /* The signs beside it: the mark as near the middle as clears them,
         * by the margin a notice in its place keeps from them too. */
        const int most = w - 8 - signsW - 8 - f.markW;
        if (x > most) x = most < 8 ? 8 : most;
        f.markTop = 8;
        f.signsY = i16(f.markTop + (f.markH - SIGN) / 2);
        f.headY = i16(f.markTop + f.markH + 5);
        f.headH = NAME_H;
    } else {
        /* Air above it, a twentieth of the short side and never less than
         * the signs' row, so they stand in the corner above the mark's line. */
        const int air = (shortSide * 5 + 50) / 100;
        f.markTop = i16(air >= 6 + SIGN + 6 ? air : 6 + SIGN + 6);
        f.signsY = 6;
        f.headY = i16(f.markTop + f.markH + (f.markH * 35 + 50) / 100);
        f.headH = DISPLAY_H;
    }
    f.markX = i16(x);
    return f;
}

/* The rows, as the owner chose them: lying, up to four in one row, five as
 * three and two, six as three and three; upright, up to three in one row and
 * four to six in two. Where the panel is too narrow for that and rows of two
 * leave a bubble a fifth larger, rows of two. */
inline Group groupIn(const Frame& f, int16_t w, int16_t h, const Look& look) {
    const Foot ft = foot(w, h, look);
    Group g{};
    g.freeTop = i16(f.headY + f.headH + 2 + (f.compact ? 5 : 10));
    g.freeBottom = ft.above;
    const int room = g.freeBottom - g.freeTop;
    const int n = look.count < 1 ? 1 : look.count > PLACES ? PLACES : look.count;
    const bool lying = w > h;
    uint8_t pref[3] = {0, 0, 0}, alt[3] = {0, 0, 0};
    int prefN = 1, altN = 0;
    if (n <= (lying ? 4 : 3)) {
        pref[0] = static_cast<uint8_t>(n);
    } else {
        pref[0] = static_cast<uint8_t>((n + 1) / 2);
        pref[1] = static_cast<uint8_t>(n / 2);
        prefN = 2;
    }
    if (lying && n == 4) {
        alt[0] = 2;
        alt[1] = 2;
        altN = 2;
    } else if (!lying && n >= 3) {
        for (int k = 0; k < n; k += 2) alt[altN++] = static_cast<uint8_t>(n - k >= 2 ? 2 : 1);
    }
    int d0 = f.small ? SMALL_D : f.markH * 8 / 5;
    if (!f.small && d0 > h / 4) d0 = h / 4;
    d0 &= ~1;
    const int dPref = largest(pref, prefN, d0, look, w, room);
    const int dAlt = altN > 0 ? largest(alt, altN, d0, look, w, room) : 0;
    const bool useAlt = dAlt * 5 > dPref * 6;
    const uint8_t* rows = useAlt ? alt : pref;
    g.rows = static_cast<uint8_t>(useAlt ? altN : prefN);
    for (int i = 0; i < 3; ++i) g.inRow[i] = rows[i];
    int d = useAlt ? dAlt : dPref;
    g.fitted = d > 0;
    if (d == 0) d = LEAST_D;
    int cols = 0;
    for (int i = 0; i < g.rows; ++i) cols = g.inRow[i] > cols ? g.inRow[i] : cols;
    g.d = i16(d);
    g.r = i16(d / 2);
    g.lr = lrOf(g.r);
    g.pr = i16(g.lr + STOP_AIR);
    g.pitch = i16(pitchOf(d, look, w, cols));
    if (look.pencils && cols > 1) {
        /* Where the row has room, the columns take it -- up to twice the air
         * beyond a pencil as before it -- so whose pencil is never a
         * question; and a finger has more of a column to press it in. */
        const int own = CLEAR + STOP_AIR;
        const int twice = d + 3 * own + 2 * g.lr + 1 + d / 60;
        const int room = (w - 2 * SIDE - 2 * reachOf(d, look, twice)) / (cols - 1);
        const int wider = twice < room ? twice : room;
        if (wider > g.pitch) g.pitch = i16(wider);
    }
    int rowGap = d / 2;
    if (g.rows > 1) {
        const int slack = (room - g.rows * blockOf(d)) / (g.rows - 1);
        if (slack < rowGap) rowGap = slack < leastRowGap(d) ? leastRowGap(d) : slack;
    }
    g.pitchY = i16(blockOf(d) + rowGap);
    /* Lying, in the middle of what is left; upright, a little high in it --
     * two fifths above and three below -- so the heading and the players
     * belong together. */
    const int total = g.rows * blockOf(d) + (g.rows - 1) * rowGap;
    const int spare = room - total;
    g.top = i16(g.freeTop + (lying ? spare / 2 : spare * 2 / 5) + ABOVE + g.r);
    return g;
}

/* The fullest picker there is: the administrator's six places, with names of
 * an everyday width. A panel whose large frame seats it no smaller than a
 * small board's bubbles keeps that frame. */
inline Look fullest(int16_t signsW) {
    Look look;
    look.pencils = look.done = true;
    look.widest = 60;
    look.copyW = 100;
    look.batteryW = 32;
    look.signsW = signsW;
    return look;
}

/* `signsW` is how wide the corner's signs are together
 * (LauncherLayout::pickerSignsWidth()). */
inline Frame frame(int16_t w, int16_t h, int16_t signsW = TWO_SIGNS) {
    if ((w < h ? w : h) <= SMALL_SHORT) return frameAs(w, h, signsW, true);
    const Frame large = frameAs(w, h, signsW, false);
    const Group g = groupIn(large, w, h, fullest(signsW));
    if (g.fitted && g.d >= SMALL_D) return large;
    return frameAs(w, h, signsW, true);
}

inline Group group(int16_t w, int16_t h, const Look& look) {
    return groupIn(frame(w, h, look.signsW), w, h, look);
}

/* `inUse` is the player the console is with: a little bigger, with a ring two
 * rows wide at r + RING. The shield and the pencil stand at one place from the
 * bubble whoever is in use. */
inline Place place(uint8_t i, int16_t w, int16_t h, const Look& look, bool inUse = false) {
    const Group g = group(w, h, look);
    int k = i, row = 0;
    while (row < g.rows - 1 && k >= g.inRow[row]) {
        k -= g.inRow[row];
        ++row;
    }
    const int cnt = g.inRow[row] > 0 ? g.inRow[row] : 1;
    const int r = g.r;
    Place p;
    p.cx = i16(w / 2 - (cnt - 1) * g.pitch / 2 + k * g.pitch);
    p.cy = i16(g.top + row * g.pitchY);
    p.nameY = i16(p.cy + r + nameGap(r));
    p.cell = Box{i16(p.cx - g.pitch / 2 + 1), i16(p.cy - r - ABOVE + 1), i16(g.pitch - 2),
                 i16(blockOf(g.d))};
    p.r = i16(inUse ? r + 1 + r / 30 : r);
    p.lr = g.lr;
    p.pr = g.pr;
    const int clear = r + CLEAR;
    /* The stop is square, so all of it stands beside the bubble. */
    p.px = i16(p.cx + clear + p.pr);
    p.py = i16(p.cy + (clear + p.pr) * 35 / 100);
    const int ld = clear + r / 30 + p.lr;   // past the ring of a large bubble in use too
    p.lx = i16(p.cx - ld * 90 / 100);
    p.ly = i16(p.cy - ld * 43 / 100);
    return p;
}

/* The rows the group may take: what the d-pad's stops are counted in. */
inline Box region(int16_t w, int16_t h, const Look& look) {
    const Group g = group(w, h, look);
    return Box{0, g.freeTop, w, i16(g.freeBottom - g.freeTop)};
}

/* What the tour puts its ring round: a bubble, the ring of the one in use, the
 * administrator's sign and the pencil. Not the name: its card needs those rows. */
inline Box ringed(const Place& p) {
    const int reach = p.r + RING + RING_W;
    return Box{p.cell.x, i16(p.cy - reach), p.cell.w, i16(2 * reach - 1)};
}

/* Where a notice stands on the picker and Guest's note: in the mark's place,
 * clear of the signs, which are beside the mark on a small board (`lockX`,
 * the leftmost of them) and above it on a larger panel. */
inline Box noticeBox(int16_t w, int16_t h, int16_t lockX) {
    const Frame f = frame(w, h, i16(w - 8 - lockX));
    const int right = f.compact ? lockX - 8 : w - 8;
    return Box{8, i16(f.markTop - 2), i16(right - 8), i16(f.markH + 4)};
}

/* The note about Guest's scores: Guest's bubble, "Playing as Guest", the
 * sentence in `lines` lines and OK, one group with even gaps, standing in the
 * room under the mark as the players do -- in its middle lying down, two
 * fifths down it upright. No copyright: it is on the screen behind. */
struct Note {
    int16_t cy, r;          // Guest's bubble, at w / 2
    int16_t headingY;       // the top of "Playing as Guest", in Display
    int16_t wordsY;         // the top of the sentence's first line, in Text
    Box ok;
};

constexpr int16_t NOTE_HEADING_H = 26;   // Ui::Type::Display
constexpr int16_t NOTE_LINE = 20;        // one line of Text and its leading
constexpr int16_t NOTE_OK_W = 100, NOTE_OK_H = 32;

inline Note note(int16_t w, int16_t h, int16_t signsW, uint8_t lines) {
    const Frame f = frame(w, h, signsW);
    if (lines < 1) lines = 1;
    const int top = f.headY, room = h - 8 - top;
    const int words = lines * NOTE_LINE - 4;
    const int rest = NOTE_HEADING_H + words + NOTE_OK_H;
    int r = f.markH;
    const int most = (room - rest - 3 * 8) / 2;
    if (r > most) r = most;
    if (r < 12) r = 12;
    int gap = (room - 2 * r - rest) / 4;
    if (gap > 24) gap = 24;
    if (gap < 8) gap = 8;
    const int total = 2 * r + rest + 3 * gap;
    const int spare = room > total ? room - total : 0;
    const int y0 = top + (h > w ? spare * 2 / 5 : spare / 2);
    Note n;
    n.r = i16(r);
    n.cy = i16(y0 + r);
    n.headingY = i16(y0 + 2 * r + gap);
    n.wordsY = i16(n.headingY + NOTE_HEADING_H + gap);
    n.ok = Box{i16(w / 2 - NOTE_OK_W / 2), i16(n.wordsY + words + gap), NOTE_OK_W, NOTE_OK_H};
    return n;
}

/* The OK of the note about Guest's scores. */
inline Box noteOk(int16_t w, int16_t h, int16_t signsW, uint8_t lines) { return note(w, h, signsW, lines).ok; }

enum class Hit : uint8_t { None, Bubble, Pencil };

/* A pencil is smaller than a finger, so it is pressed from FINGER round it --
 * but never from inside the bubble, which is the bigger thing and the one a
 * player means, nor from the lower half of the name, nor past the bubble's own
 * column, where the next bubble is. Its own stop, the square the d-pad's ring
 * goes round, is all of it the pencil's, whichever column it reaches into. */
inline bool onPencil(const Place& p, int16_t x, int16_t y) {
    const int dx = x - p.px, dy = y - p.py;
    if (dx >= -p.pr && dx <= p.pr && dy >= -p.pr && dy <= p.pr) return true;
    const auto within = [&](int cx, int cy, int r) {
        const int32_t ex = x - cx, ey = y - cy;
        return ex * ex + ey * ey <= static_cast<int32_t>(r) * r;
    };
    const Box& c = p.cell;
    const bool column = x >= c.x && x < c.x + c.w;
    return column && y < p.nameY + NAME_H / 2 && within(p.px, p.py, FINGER) && !within(p.cx, p.cy, p.r);
}

inline bool onBubble(const Place& p, int16_t x, int16_t y) {
    const Box& c = p.cell;
    return x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h;
}

/* One place alone: its pencil, then its cell. */
inline Hit hit(const Place& p, bool pencil, int16_t x, int16_t y) {
    if (pencil && onPencil(p, x, y)) return Hit::Pencil;
    return onBubble(p, x, y) ? Hit::Bubble : Hit::None;
}

/* A press on the picker: every pencil is judged before any bubble, because a
 * pencil's square reaches into the next player's cell and a press on the
 * pencil must never pick the player beside it. `pencil[i]` says whether
 * place i has one. */
struct Picked {
    int8_t place;   // -1 for none
    Hit hit;
};

inline Picked pick(const Place* places, const bool* pencil, uint8_t n, int16_t x, int16_t y) {
    for (uint8_t i = 0; i < n; ++i) {
        if (pencil[i] && onPencil(places[i], x, y)) return Picked{static_cast<int8_t>(i), Hit::Pencil};
    }
    for (uint8_t i = 0; i < n; ++i) {
        if (onBubble(places[i], x, y)) return Picked{static_cast<int8_t>(i), Hit::Bubble};
    }
    return Picked{-1, Hit::None};
}

/* ---- colour -------------------------------------------------------------- */

/* A player's colour goes with their place, so nothing is stored for it. It is
 * never the only thing that tells two players apart: the letter and the name
 * are there as well. Blue, orange, green, purple, pink. */
constexpr uint16_t HUES[PLACES - 1] = {0x43DD, 0xE343, 0x1CAB, 0x9ABA, 0xD1AD};

constexpr float LETTER = 4.5f;

struct Tones {
    uint16_t fill, ink;
};

/* `hue` a sixteenth at a time towards `to`. */
inline uint16_t towards(uint16_t hue, uint16_t to, int k) {
    const auto ch = [&](int shift, int mask) {
        const int a = (hue >> shift) & mask, b = (to >> shift) & mask;
        return static_cast<uint16_t>(a + (b - a) * k / 16) << shift;
    };
    return static_cast<uint16_t>(ch(11, 0x1F) | ch(5, 0x3F) | ch(0, 0x1F));
}

/* The shade of `hue` nearest it that is seen on `ground` (3:1) and carries a
 * white letter (4.5:1). On a ground of middling lightness there may be none:
 * then the nearest that is seen, under black or white, whichever reads better
 * -- and one of the two always reaches 4.5:1. */
inline Tones tones(uint16_t hue, uint16_t ground) {
    using RingColour::contrast;
    Tones seen{hue, 0xFFFF};
    bool any = false;
    for (int k = 0; k <= 16; ++k) {
        for (const uint16_t to : {uint16_t{0xFFFF}, uint16_t{0x0000}}) {
            const uint16_t c = towards(hue, to, k);
            if (contrast(c, ground) < RingColour::FLOOR) continue;
            if (contrast(c, 0xFFFF) >= LETTER) return Tones{c, 0xFFFF};
            if (!any) seen.fill = c;
            any = true;
        }
    }
    if (contrast(seen.fill, 0x0000) > contrast(seen.fill, 0xFFFF)) seen.ink = 0x0000;
    return seen;
}

}  // namespace PlayerBubbles
