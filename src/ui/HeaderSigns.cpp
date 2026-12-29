// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/HeaderSigns.h"

#include <math.h>
#include <stdio.h>

/* THE SIGNS OF A HEADER, one family (Ui.h has the rule: SIGN_H, SIGN_LINE,
 * inkFor()). Everything in this file is a drawing and nothing else -- no
 * board, no radio, no palette but the ink of the ground it is given -- so
 * test/host/header_signs_test.cpp can draw every one of them the way the
 * panel does and measure the pixels.
 *
 * A closed shape is made of the panel's fills, which a platform that smooths
 * shapes smooths, and by which the PC build tells which sign it is looking
 * at (iconDrawn() in host/src/HostTft.cpp: change the parts of a control
 * here and change it there). A line is given twice: as round-ended strokes
 * for a platform that can draw them finer than a pixel, and as a mask for
 * a board, drawn to the same strokes a pixel at a time. */

namespace Ui {

namespace {

constexpr int16_t REACH = SIGN_H / 2;   // from the middle row to the first and the last
constexpr float STROKE_R = SIGN_LINE / 2.0f;

constexpr uint8_t WIFI_ARC_1[] = {
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x07, 0xC0,   // .....#####.....
    0x0F, 0xE0,   // ....#######....
    0x04, 0x40,   // .....#...#.....
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
};
constexpr uint8_t WIFI_ARC_2[] = {
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x07, 0xC0,   // .....#####.....
    0x1F, 0xF0,   // ...#########...
    0x38, 0x38,   // ..###.....###..
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
};
constexpr uint8_t WIFI_ARC_3[] = {
    0x0F, 0xE0,   // ....#######....
    0x3F, 0xF8,   // ..###########..
    0xF8, 0x3E,   // #####.....#####
    0xC0, 0x06,   // ##...........##
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
};
constexpr uint8_t BLE_RUNE[] = {
    0x0C, 0x00,   // ....##....
    0x0E, 0x00,   // ....###...
    0x0F, 0x00,   // ....####..
    0xCD, 0x80,   // ##..##.##.
    0xEC, 0xC0,   // ###.##..##
    0x7D, 0x80,   // .#####.##.
    0x3F, 0x00,   // ..######..
    0x1E, 0x00,   // ...####...
    0x3F, 0x00,   // ..######..
    0x7D, 0x80,   // .#####.##.
    0xEC, 0xC0,   // ###.##..##
    0xCD, 0x80,   // ##..##.##.
    0x0F, 0x00,   // ....####..
    0x0E, 0x00,   // ....###...
    0x0C, 0x00,   // ....##....
};
constexpr uint8_t WAVE_IN[] = {
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x60,   // .........##....
    0x00, 0x60,   // .........##....
    0x00, 0x30,   // ..........##...
    0x00, 0x30,   // ..........##...
    0x00, 0x30,   // ..........##...
    0x00, 0x60,   // .........##....
    0x00, 0x60,   // .........##....
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
};
constexpr uint8_t WAVE_OUT[] = {
    0x00, 0x00,   // ...............
    0x00, 0x10,   // ...........#...
    0x00, 0x38,   // ..........###..
    0x00, 0x1C,   // ...........###.
    0x00, 0x0C,   // ............##.
    0x00, 0x06,   // .............##
    0x00, 0x06,   // .............##
    0x00, 0x06,   // .............##
    0x00, 0x06,   // .............##
    0x00, 0x06,   // .............##
    0x00, 0x0C,   // ............##.
    0x00, 0x1C,   // ...........###.
    0x00, 0x38,   // ..........###..
    0x00, 0x10,   // ...........#...
    0x00, 0x00,   // ...............
};
constexpr uint8_t TICK[] = {
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x30,   // ..........##...
    0x00, 0x30,   // ..........##...
    0x00, 0x60,   // .........##....
    0x18, 0xC0,   // ...##...##.....
    0x1D, 0xC0,   // ...###.###.....
    0x0F, 0x80,   // ....#####......
    0x07, 0x00,   // .....###.......
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
    0x00, 0x00,   // ...............
};

/* A line sign: `points` joined by strokes, in the sign's own rows and
 * columns (a pixel's middle at +0.5), or the mask of the same picture. */
void strokes(Ui::Renderer& tft, int16_t x, int16_t y, const float (*points)[2], uint8_t count,
             const uint8_t* mask, int16_t maskW, uint16_t colour) {
    constexpr uint8_t MOST = 8;
    float pieces[MOST][5];
    uint8_t n = 0;
    for (uint8_t i = 0; i + 1 < count && n < MOST; ++i, ++n) {
        pieces[n][0] = x + points[i][0];
        pieces[n][1] = y + points[i][1];
        pieces[n][2] = x + points[i + 1][0];
        pieces[n][3] = y + points[i + 1][1];
        pieces[n][4] = STROKE_R;
    }
    if (tft.drawCapsulesArt(&pieces[0][0], n, colour)) return;
    tft.drawMask(x, y, mask, maskW, SIGN_H, static_cast<int16_t>((maskW + 7) / 8), colour);
}

/* An arc as strokes: its middle, its radius and two degrees, 0 to the right
 * and clockwise. */
void arc(Ui::Renderer& tft, int16_t x, int16_t y, float cx, float cy, float radius, float from,
         float to, const uint8_t* mask, int16_t maskW, uint16_t colour) {
    constexpr uint8_t POINTS = 7;
    float points[POINTS][2];
    for (uint8_t i = 0; i < POINTS; ++i) {
        const float a = (from + (to - from) * i / (POINTS - 1)) * 0.01745329f;
        points[i][0] = cx + radius * cosf(a);
        points[i][1] = cy + radius * sinf(a);
    }
    strokes(tft, x, y, points, POINTS, mask, maskW, colour);
}

/* OFF: one slash for every sign that has an off, corner to corner of the box
 * and no further, so a sign that is off is the size of the same sign on. A
 * line of the ground is cut either side of it, or over a filled shape it
 * would be nothing but a thicker shape. */
void slash(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t ink, uint16_t bg) {
    const int16_t x = static_cast<int16_t>(cx - REACH), y = static_cast<int16_t>(cy - REACH);
    const float far = SIGN_H - STROKE_R;
    const float line[2][5] = {{x + STROKE_R, y + STROKE_R, x + far, y + far, STROKE_R + 1.0f},
                              {x + STROKE_R, y + STROKE_R, x + far, y + far, STROKE_R}};
    if (tft.drawCapsulesArt(line[0], 1, bg)) {
        tft.drawCapsulesArt(line[1], 1, ink);
        return;
    }
    /* Three across is two square to the line, which is what the strokes are;
     * the ground first, so that neither edge is cut into by the next row. */
    for (int16_t half = SIGN_LINE; half >= SIGN_LINE - 1; --half) {
        for (int16_t i = 0; i < SIGN_H; ++i) {
            for (int16_t col = static_cast<int16_t>(i - half); col <= i + half; ++col) {
                if (col < 0 || col >= SIGN_H) continue;
                tft.drawPixel(static_cast<int16_t>(x + col), static_cast<int16_t>(y + i),
                              half == SIGN_LINE ? bg : ink);
            }
        }
    }
}

int16_t middleX(const Rect& r) { return static_cast<int16_t>(r.x + r.w / 2); }
int16_t middleY(const Rect& r) { return static_cast<int16_t>(r.y + r.h / 2); }

}   // namespace

/* THE HOUSE, a sign like the others. It was drawn to its press area, 22 by
 * 20 beside an 18-pixel padlock. The doorway is punched in the ground, which
 * is what makes it read as a doorway. */
void drawHomeIcon(Ui::Renderer& tft, const Rect& r, uint16_t bg) {
    const uint16_t ink = inkFor(bg);
    const int16_t cx = middleX(r), top = static_cast<int16_t>(middleY(r) - REACH);
    tft.fillTriangle(cx, top, static_cast<int16_t>(cx - REACH), static_cast<int16_t>(top + REACH),
                     static_cast<int16_t>(cx + REACH), static_cast<int16_t>(top + REACH), ink);
    tft.fillRoundRect(static_cast<int16_t>(cx - 5), static_cast<int16_t>(top + REACH), 11,
                      static_cast<int16_t>(SIGN_H - REACH), 1, ink);
    tft.fillRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(top + SIGN_H - 5), 3, 5, bg);
}

/* The padlock at any size: a sign in a header, and large on the lock screen.
 * Every width is odd, so that it has a middle column and both halves are the
 * same; the keyhole was drawn half a pixel off it. */
void drawLockIcon(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg) {
    const int16_t cx = middleX(r);
    const int16_t bodyW = static_cast<int16_t>(max<int16_t>(8, static_cast<int16_t>(r.w - r.w / 4)) | 1);
    const int16_t bodyH = max<int16_t>(7, static_cast<int16_t>(r.h / 2));
    const int16_t bodyX = static_cast<int16_t>(cx - bodyW / 2);
    const int16_t bodyY = static_cast<int16_t>(r.y + r.h - bodyH);
    const int16_t shackleW = static_cast<int16_t>((bodyW - bodyW / 3) | 1);
    const int16_t shackleH = static_cast<int16_t>(bodyY - r.y + bodyH / 2);
    const int16_t shackleX = static_cast<int16_t>(cx - shackleW / 2);
    const int16_t stroke = max<int16_t>(SIGN_LINE, static_cast<int16_t>(r.w / 12));

    /* The shackle is the top half of a rounded rect; the body is painted over
     * its lower half afterwards, which is what turns a ring into a hoop. The
     * inside is taken out of a filled one rather than drawn as rings one in
     * the other, which leave holes between them where they turn. */
    const int16_t radius = static_cast<int16_t>(shackleW / 2);
    tft.fillRoundRect(shackleX, r.y, shackleW, shackleH, radius, color);
    tft.fillRoundRect(static_cast<int16_t>(shackleX + stroke), static_cast<int16_t>(r.y + stroke),
                      static_cast<int16_t>(shackleW - 2 * stroke),
                      static_cast<int16_t>(shackleH - 2 * stroke),
                      static_cast<int16_t>(radius - stroke), bg);
    tft.fillRoundRect(bodyX, bodyY, bodyW, bodyH,
                      max<int16_t>(2, static_cast<int16_t>(bodyW / 6)), color);

    const int16_t keyR = max<int16_t>(1, static_cast<int16_t>(bodyW / 8));
    const int16_t keyCy = static_cast<int16_t>(bodyY + bodyH / 2 - keyR / 2);
    const int16_t slotHalf = static_cast<int16_t>(keyR / 2);
    tft.fillCircle(cx, keyCy, keyR, bg);
    tft.fillRect(static_cast<int16_t>(cx - slotHalf), keyCy, static_cast<int16_t>(2 * slotHalf + 1),
                 static_cast<int16_t>(bodyH / 3), bg);
}

/* THE ADMINISTRATOR: a shield with a star taken out of it. It was the padlock,
 * which a few rows above it on the same screen turns the screen off
 * (issue 181).
 *
 * The parts overlap where they meet, or a platform that smooths each one
 * leaves a seam between them. The star is filled from its centre, a triangle
 * an edge; its inner corners stand at 0.55 of its points, fatter than a drawn
 * star's, so that its two feet are still joined to it 15 rows tall. */
void drawAdminSign(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg) {
    const int16_t cx = middleX(r), cy = middleY(r);
    const int16_t half = static_cast<int16_t>(min<int16_t>(r.w, r.h) / 2);
    const int16_t side = static_cast<int16_t>(half - 1);
    const int16_t narrow = static_cast<int16_t>(side * 2 / 3);
    const int16_t shoulder = static_cast<int16_t>(cy + half / 6);
    const int16_t waist = static_cast<int16_t>(cy + half * 2 / 3);
    const auto at = [](int v) { return static_cast<int16_t>(v); };

    tft.fillRoundRect(at(cx - side), at(cy - half), at(2 * side + 1), at(shoulder - (cy - half) + 2), 1, color);
    tft.fillRect(at(cx - narrow), shoulder, at(2 * narrow + 1), at(waist - shoulder + 1), color);
    for (int8_t s = -1; s <= 1; s += 2) {
        tft.fillTriangle(at(cx + s * side), at(shoulder + 1), at(cx + s * (narrow - 1)), at(shoulder + 1),
                         at(cx + s * narrow), waist, color);
    }
    tft.fillTriangle(at(cx - narrow), waist, at(cx + narrow), waist, cx, at(cy + half), color);

    const int16_t starY = static_cast<int16_t>(cy - half / 7);
    int16_t px[10], py[10];
    for (uint8_t i = 0; i < 10; ++i) {
        const float angle = 0.62831853f * i, reach = half * (i % 2 == 0 ? 0.58f : 0.58f * 0.55f);
        px[i] = at(cx + static_cast<int16_t>(lroundf(sinf(angle) * reach)));
        py[i] = at(starY - static_cast<int16_t>(lroundf(cosf(angle) * reach)));
    }
    for (uint8_t i = 0; i < 10; ++i) {
        const uint8_t next = static_cast<uint8_t>((i + 1) % 10);
        tft.fillTriangle(cx, starY, px[i], py[i], px[next], py[next], bg);
    }
}

/* EDIT: a pencil. Its point is cut back to the wood, and there is a gap before
 * its rubber: without the two it was a slanted wedge, which reads as a blade
 * (issue 184). Like the shield it stands bare on the ground, as tall as a
 * header's signs on a small panel.
 *
 * In sevenths of half its height. `up` is a corner of its upper long side and
 * `down` of its lower one, `a` along from where the point ends; the point
 * itself is the corner at the bottom left. The point is laid down again a
 * step into the body, over the seam a platform that smooths leaves there. */
void drawEditSign(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg) {
    const int16_t cx = middleX(r), cy = middleY(r);
    const float unit = static_cast<float>(min<int16_t>(r.w, r.h) / 2) / 7.0f;
    constexpr float WIDE = 5, BODY = 5, GAP = 2, WHOLE = 14 - WIDE;
    struct Spot { int16_t x, y; };
    const auto at = [&](float x, float y) {
        return Spot{static_cast<int16_t>(cx + lroundf(x * unit)), static_cast<int16_t>(cy + lroundf(y * unit))};
    };
    const auto up = [&](float a) { return at(-7 + a, 7 - WIDE - a); };
    const auto down = [&](float a) { return at(-7 + WIDE + a, 7 - a); };
    const auto tri = [&](Spot a, Spot b, Spot c, uint16_t ink) {
        tft.fillTriangle(a.x, a.y, b.x, b.y, c.x, c.y, ink);
    };
    const auto piece = [&](float from, float to) {
        tri(up(from), up(to), down(to), color);
        tri(up(from), down(to), down(from), color);
    };
    const Spot point = at(-7, 7);
    piece(0, BODY);
    tri(point, up(0), down(0), color);
    tri(point, up(1), down(1), color);
    piece(BODY + GAP, WHOLE);
    tri(at(-5, 3.2f), at(-3.2f, 5), at(-5, 5), bg);
}

/* THE GEAR: a wheel, eight teeth and a bore, built from fills.
 *
 * It was eight outlined quadrilaterals round three concentric outlines, placed
 * with float trigonometry and truncated to pixels. Truncation rounds towards
 * the origin of the PANEL, not of the gear, so the teeth on the left and top
 * came out a pixel longer than the ones opposite; and at 18px an outline of a
 * tooth is three or four stray pixels. Read off the device it was a dotted
 * ring -- a cookie, or a film reel -- and it was a different cookie at every
 * size it was drawn at.
 *
 * So: no trigonometry and no outlines. Four teeth on the axes are rectangles,
 * and the four between them are the same tooth turned an eighth of a turn,
 * which on a pixel grid is a diamond. Everything is an integer offset from the
 * centre pixel, mirrored, so the glyph is symmetric by construction; and every
 * part is a filled shape, which is what a platform that smooths shapes
 * (ui/PanelArt.h) can smooth. `bg` is what the bore is punched back out in --
 * the padlock's keyhole is done the same way, for the same reason.
 *
 * Proportions come off the rect: it is 18px in a header and 34px on the
 * Settings tile. */
void drawGearIcon(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg) {
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t outer = static_cast<int16_t>((min<int16_t>(r.w, r.h) - 1) / 2);   // 18 -> 8
    const int16_t wheel = static_cast<int16_t>(outer * 3 / 4);                      // 6
    const int16_t bore = max<int16_t>(2, static_cast<int16_t>(outer * 3 / 8));      // 3
    const int16_t half = max<int16_t>(1, static_cast<int16_t>((outer + 2) / 6));    // 1: a 3px tooth
    const int16_t wide = static_cast<int16_t>(2 * half + 1);
    const int16_t len = static_cast<int16_t>(outer - wheel + 1);   // one row into the wheel

    tft.fillRect(static_cast<int16_t>(cx - half), static_cast<int16_t>(cy - outer), wide, len, color);
    tft.fillRect(static_cast<int16_t>(cx - half), static_cast<int16_t>(cy + outer - len + 1), wide, len, color);
    tft.fillRect(static_cast<int16_t>(cx - outer), static_cast<int16_t>(cy - half), len, wide, color);
    tft.fillRect(static_cast<int16_t>(cx + outer - len + 1), static_cast<int16_t>(cy - half), len, wide, color);

    /* Halfway up a tooth, along the diagonal: (wheel + outer) / 2 * cos 45. */
    const int16_t d = static_cast<int16_t>(((wheel + outer) * 181 + 256) / 512);
    const int16_t tip = static_cast<int16_t>(half + 1);
    for (int8_t sy = -1; sy <= 1; sy += 2) {
        for (int8_t sx = -1; sx <= 1; sx += 2) {
            const int16_t tx = static_cast<int16_t>(cx + sx * d);
            const int16_t ty = static_cast<int16_t>(cy + sy * d);
            tft.fillTriangle(static_cast<int16_t>(tx - tip), ty, static_cast<int16_t>(tx + tip), ty,
                             tx, static_cast<int16_t>(ty - tip), color);
            tft.fillTriangle(static_cast<int16_t>(tx - tip), ty, static_cast<int16_t>(tx + tip), ty,
                             tx, static_cast<int16_t>(ty + tip), color);
        }
    }

    tft.fillCircle(cx, cy, wheel, color);
    tft.fillCircle(cx, cy, bore, bg);
}

void drawPhoneIcon(Ui::Renderer& tft, const Rect& r, uint16_t bg) {
    if (r.w <= 0 || r.h <= 0) return;
    /* A solid body, its screen cut out of it, and the button under the
     * screen: the padlock's way of drawing, so the two are one family. */
    const uint16_t ink = inkFor(bg);
    const int16_t cx = middleX(r), y = static_cast<int16_t>(middleY(r) - REACH);
    tft.fillRoundRect(static_cast<int16_t>(cx - 4), y, 9, SIGN_H, 2, ink);
    tft.fillRect(static_cast<int16_t>(cx - 4 + SIGN_LINE), static_cast<int16_t>(y + SIGN_LINE),
                 static_cast<int16_t>(9 - 2 * SIGN_LINE), 8, bg);
    tft.fillCircle(cx, static_cast<int16_t>(y + SIGN_H - 3), 1, bg);
}

void drawRotateIcon(Ui::Renderer& tft, const Rect& r, bool locked, uint16_t bg) {
    if (r.w <= 0 || r.h <= 0) return;
    /* Two arrows chasing each other round a ring, clockwise: the ring is a
     * disc with its middle taken out, cut at the top and the bottom, with an
     * arrowhead at the end of each half running into its cut. The ring is
     * small enough for the heads, which stand out of it, to end at the box:
     * it used to fill the box, and the heads made it the tallest sign. */
    const uint16_t ink = inkFor(bg);
    const int16_t cx = middleX(r), cy = middleY(r);
    constexpr int16_t HEAD = 2;
    constexpr int16_t MID = REACH - HEAD;   // the ring's line, where a head sits on it
    tft.fillCircle(cx, cy, MID + 1, ink);
    tft.fillCircle(cx, cy, MID + 1 - SIGN_LINE, bg);
    /* The cuts and the heads: along the top the ring runs rightwards, along
     * the bottom leftwards, each half a turn of 180 degrees from the other. */
    for (int8_t s = -1; s <= 1; s = static_cast<int8_t>(s + 2)) {
        const int16_t line = static_cast<int16_t>(cy + s * MID);
        tft.fillRect(static_cast<int16_t>(s < 0 ? cx - 3 : cx - 2), static_cast<int16_t>(line - 1), 6, 3, bg);
        tft.fillTriangle(static_cast<int16_t>(cx + s * 3), static_cast<int16_t>(line - HEAD),
                         static_cast<int16_t>(cx + s * 3), static_cast<int16_t>(line + HEAD),
                         static_cast<int16_t>(cx - s), line, ink);
    }
    if (locked) slash(tft, cx, cy, ink, bg);
}

void drawSpeakerIcon(Ui::Renderer& tft, const Rect& r, bool muted, uint16_t bg) {
    /* A small square body, a cone opening right as tall as the box, and
     * either two waves of sound or the slash. Not a small cross beside it:
     * at this size anything subtler is a smudge, and "muted" has to survive
     * being glanced at from across a room. */
    const uint16_t ink = inkFor(bg);
    const int16_t cx = middleX(r), cy = middleY(r);
    const int16_t x = static_cast<int16_t>(cx - REACH), y = static_cast<int16_t>(cy - REACH);
    const int16_t coneX = static_cast<int16_t>(x + 2), mouth = static_cast<int16_t>(x + REACH);
    /* Two triangles that climb a pixel a row, so the driver rounds nothing
     * and the lower one is the upper one's mirror. */
    tft.fillRect(x, static_cast<int16_t>(cy - 2), REACH + 1, 5, ink);
    tft.fillTriangle(coneX, static_cast<int16_t>(cy - 2), mouth, static_cast<int16_t>(cy - 2),
                     mouth, y, ink);
    tft.fillTriangle(coneX, static_cast<int16_t>(cy + 2), mouth, static_cast<int16_t>(cy + 2),
                     mouth, static_cast<int16_t>(cy + REACH), ink);
    if (muted) {
        slash(tft, cx, cy, ink, bg);
        return;
    }
    arc(tft, x, y, 7.5f, 7.5f, 3.5f, -50, 50, WAVE_IN, SIGN_H, ink);
    arc(tft, x, y, 8.0f, 7.5f, 6.0f, -55, 55, WAVE_OUT, SIGN_H, ink);
}

void drawSyncBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, bool synced, uint16_t bg) {
    /* Told by its shape, not by green or amber: a full disc with the tick cut
     * out of it, or an open ring with an exclamation mark in it. */
    const uint16_t ink = inkFor(bg);
    const int16_t x = static_cast<int16_t>(cx - REACH), y = static_cast<int16_t>(cy - REACH);
    tft.fillCircle(cx, cy, REACH, ink);
    if (synced) {
        static const float TICK_AT[][2] = {{4.0f, 7.7f}, {6.6f, 10.2f}, {11.2f, 5.2f}};
        strokes(tft, x, y, TICK_AT, 3, TICK, SIGN_H, bg);
        return;
    }
    tft.fillCircle(cx, cy, REACH - SIGN_LINE, bg);
    tft.fillRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 4), 3, 5, ink);
    tft.fillRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy + 2), 3, 3, ink);
}

/* A fan of arcs over a dot -- the Wi-Fi convention. This used to be four
 * ascending bars, which is the mobile-signal convention and read as cell data
 * on a device that has no cellular radio at all.
 *
 * The dot is three pixels wide because the fan is odd: it was two, and so
 * stood half a pixel left of the middle its arcs were drawn about, which on a
 * panel that doubles every pixel was a whole one and looked crooked. */
void drawWifiSign(Ui::Renderer& tft, int16_t cx, int16_t cy, bool up, uint8_t lit, uint16_t bg) {
    const uint16_t ink = inkFor(bg);
    const uint16_t off = signUnlit(bg);
    const int16_t x = static_cast<int16_t>(cx - WIFI_W / 2), y = static_cast<int16_t>(cy - REACH);
    static const uint8_t* const ARCS[] = {WIFI_ARC_1, WIFI_ARC_2, WIFI_ARC_3};
    for (uint8_t band = 0; band < 3; ++band) {
        arc(tft, x, y, WIFI_W / 2.0f, SIGN_H - 2.5f, 3.5f + 4.0f * band, -127, -53, ARCS[band], WIFI_W,
            up && lit >= band + 2 ? ink : off);
    }
    tft.fillRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy + REACH - 2), 3, 3,
                 up && lit >= 1 ? ink : off);
    if (!up) slash(tft, cx, cy, ink, bg);
}

void drawBleBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t bg) {
    /* The Bluetooth rune is one continuous stroke through six points: the
     * upright, and two triangles that are each other's mirror about the
     * middle row, so they are the same size and the strokes cross on it. */
    static const float RUNE[][2] = {{1.0f, 4.5f}, {9.0f, 10.5f}, {5.0f, 14.0f},
                                    {5.0f, 1.0f}, {9.0f, 4.5f},  {1.0f, 10.5f}};
    strokes(tft, static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - REACH), RUNE, 6, BLE_RUNE, 10,
            inkFor(bg));
}

/* The magnifier: a ring of SIGN_LINE and its handle to the far corner, so it
 * reaches the box's first and last row and column like the others. */
void drawSearchSign(Ui::Renderer& tft, const Rect& r, uint16_t bg) {
    if (r.w <= 0) return;
    const uint16_t ink = inkFor(bg);
    const int16_t cx = static_cast<int16_t>(r.x + 6), cy = static_cast<int16_t>(r.y + 6);
    tft.drawCircle(cx, cy, 6, ink);
    tft.drawCircle(cx, cy, 5, ink);
    for (int16_t i = 0; i < 5; ++i) {
        const int16_t p = static_cast<int16_t>(10 + i);
        tft.fillRect(static_cast<int16_t>(r.x + p - 1), static_cast<int16_t>(r.y + p - 1), 2, 2, ink);
    }
}

/* The SD card, its corner cut on the top right: full, with its contacts cut
 * out of it, for a card that is in; an outline struck through for an empty
 * slot. Fills only, never a fill and an outline of one rectangle: that shape
 * is what the d-pad's selector records as a control, and this is nothing to
 * press. */
void drawSdSign(Ui::Renderer& tft, int16_t x, int16_t y, bool card, uint16_t bg) {
    const uint16_t ink = inkFor(bg);
    constexpr int16_t CUT = 4;
    auto shape = [&](int16_t in, uint16_t colour) {
        const int16_t l = static_cast<int16_t>(x + in), t = static_cast<int16_t>(y + in);
        const int16_t w = static_cast<int16_t>(SD_W - 2 * in), h = static_cast<int16_t>(SIGN_H - 2 * in);
        tft.fillRect(l, t, static_cast<int16_t>(w - CUT), CUT, colour);
        tft.fillTriangle(static_cast<int16_t>(l + w - CUT - 1), t, static_cast<int16_t>(l + w - CUT - 1),
                         static_cast<int16_t>(t + CUT), static_cast<int16_t>(l + w - 1),
                         static_cast<int16_t>(t + CUT), colour);
        tft.fillRect(l, static_cast<int16_t>(t + CUT), w, static_cast<int16_t>(h - CUT), colour);
    };
    shape(0, ink);
    if (card) {
        for (int16_t i = 0; i < 3; ++i) {
            tft.fillRect(static_cast<int16_t>(x + 2 + 3 * i), static_cast<int16_t>(y + 2), 1, 4, bg);
        }
        return;
    }
    shape(SIGN_LINE, bg);
    slash(tft, static_cast<int16_t>(x + SD_W / 2), static_cast<int16_t>(y + REACH), ink, bg);
}

/* The battery: a shell, a number and a gauge.
 *
 * The shell carries the number, the way both iOS and Android status bars do
 * it: a percentage a parent can read beats eleven pixels of fill they cannot.
 * The fill did not go away -- it became a bordered two-pixel gauge along the
 * inside bottom, so the analogue cue and the digits are both there.
 *
 * It is the family's height, and the one sign wider than the box and with a
 * line of one pixel: seven rows of digits and the gauge under them have to
 * stand clear of the shell in SIGN_H rows, and with a line of two they do
 * not.
 *
 * ONE WIDTH, sized for "100", with the digits centred inside it. It grew with
 * its digits for a while, so it shrank on the way from 10 to 9 -- at the
 * moment it also turned red, which made a status badge look like a glitch.
 * The charger's bolt shares the shell with the digits, so it changes nothing
 * either.
 *
 * LOW is a shape as well as a colour: an exclamation mark behind the number,
 * as it is read ("7!"), and no gauge. On some themes' bars no red both reads and differs from the
 * ink (Pocket's), and not everybody sees red. On the charger the bolt stands
 * there instead, since it is being seen to. */
namespace {

constexpr int16_t BATT_H        = SIGN_H;   // shell height, outline included
constexpr int16_t BATT_PAD      = 3;    // inner padding, each side
constexpr int16_t BATT_TERM_W   = 2;    // the positive terminal nub
constexpr int16_t BATT_MIN_INNER = 11;  // the no-battery case still needs a shell
constexpr int16_t BATT_TRACK_H  = 4;    // border plus the two-pixel gauge fill

/* One place decides what the badge says, so the width helper and the draw
 * routine cannot disagree about it -- which is the only way a measured layout
 * stays honest. No '%' sign: iOS omits it inside the shell for the same
 * reason, and here it is four pixels the launcher header does not have. */
void batteryText(char* out, size_t len, int8_t percent) {
    if (percent < 0) {
        out[0] = '\0';
        return;
    }
    if (percent > 100) percent = 100;
    snprintf(out, len, "%d", static_cast<int>(percent));
}

/* Measured on the widest thing the shell ever holds, whatever it holds now. */
int16_t batteryShellWidth(Ui::Renderer& tft) {
    int16_t inner = static_cast<int16_t>(BATT_PAD * 2 + tft.textWidth("100", Ui::Type::Caption));
    if (inner < BATT_MIN_INNER) inner = BATT_MIN_INNER;
    return static_cast<int16_t>(inner + 2);   // the two outline pixels
}

}  // namespace

int16_t batterySignWidth(Ui::Renderer& tft) {
    return static_cast<int16_t>(batteryShellWidth(tft) + BATT_TERM_W);
}

void drawBatterySign(Ui::Renderer& tft, int16_t cx, int16_t cy, int8_t percent, bool low,
                     bool charging, uint16_t ink, uint16_t bg) {
    char text[8];
    batteryText(text, sizeof(text), percent);

    const int16_t shellW = batteryShellWidth(tft);
    const int16_t totalW = static_cast<int16_t>(shellW + BATT_TERM_W);
    const int16_t bx = static_cast<int16_t>(cx - totalW / 2);
    const int16_t by = static_cast<int16_t>(cy - BATT_H / 2);

    // Shell and positive terminal.
    tft.fillRect(static_cast<int16_t>(bx + 1), static_cast<int16_t>(by + 1),
                 static_cast<int16_t>(shellW - 2), static_cast<int16_t>(BATT_H - 2), bg);
    tft.drawRect(bx, by, shellW, BATT_H, ink);
    tft.drawFastVLine(static_cast<int16_t>(bx + shellW), static_cast<int16_t>(cy - 3), 7, ink);
    tft.drawFastVLine(static_cast<int16_t>(bx + shellW + 1), static_cast<int16_t>(cy - 2), 5, ink);

    const bool mark = low && !charging;
    const int16_t trackX = static_cast<int16_t>(bx + 2);
    const int16_t trackY = static_cast<int16_t>(by + BATT_H - 1 - BATT_TRACK_H);
    const int16_t trackW = static_cast<int16_t>(shellW - 4);
    if (!mark && trackW > 2) {
        tft.drawRect(trackX, trackY, trackW, BATT_TRACK_H, ink);
    }

    // Gauge first, so the digits sit over it rather than under.
    if (!mark && percent > 0 && trackW > 2) {
        const int16_t fillTrack = static_cast<int16_t>(trackW - 2);
        int16_t gw = static_cast<int16_t>((static_cast<int32_t>(percent) * fillTrack) / 100);
        if (gw == 0) gw = 1;
        tft.fillRect(static_cast<int16_t>(trackX + 1), static_cast<int16_t>(trackY + 1),
                     gw, static_cast<int16_t>(BATT_TRACK_H - 2), ink);
    }

    if (text[0] != '\0') {
        /* On the charger, a small bolt beside the digits, the pair centred
         * together -- the number stays, since how full it is is still the
         * question. The shell is sized for "100" alone, so the bolt goes in
         * only where it is measured to fit with a pixel either side: every
         * reading but 100, which on the charger means full. */
        constexpr int16_t BOLT_W = 5;
        constexpr int16_t BOLT_H = 7;
        const int16_t textW = tft.textWidth(text, Ui::Type::Caption);
        const bool bolt =
            charging && BOLT_W + 1 + textW <= static_cast<int16_t>(shellW - 4);
        // The digits' own width ends in a blank column, which makes the gap three.
        constexpr int16_t MARK_GAP = 2;
        const int16_t before = bolt ? BOLT_W + 1 : 0;
        const int16_t after = mark ? MARK_GAP + SIGN_LINE : 0;
        const int16_t groupW = static_cast<int16_t>(before + textW + after);
        const int16_t left = static_cast<int16_t>(bx + (shellW - groupW + 1) / 2);
        if (bolt) {
            /* Two triangles: a zigzag down from the top right to the bottom
             * left, in the digits' ink. */
            const int16_t top = static_cast<int16_t>(cy - 1 - BOLT_H / 2);
            const int16_t mid = static_cast<int16_t>(top + BOLT_H / 2);
            tft.fillTriangle(static_cast<int16_t>(left + BOLT_W - 1), top, left,
                             static_cast<int16_t>(mid + 1), static_cast<int16_t>(left + 2),
                             static_cast<int16_t>(mid + 1), ink);
            tft.fillTriangle(static_cast<int16_t>(left + 2), static_cast<int16_t>(mid - 1),
                             static_cast<int16_t>(left + BOLT_W - 1), static_cast<int16_t>(mid - 1),
                             left, static_cast<int16_t>(top + BOLT_H - 1), ink);
        }
        if (mark) {
            const int16_t markX = static_cast<int16_t>(left + groupW - SIGN_LINE);
            tft.fillRect(markX, static_cast<int16_t>(cy - 4), SIGN_LINE, 5, ink);
            tft.fillRect(markX, static_cast<int16_t>(cy + 3), SIGN_LINE, SIGN_LINE, ink);
        }
        // Centred, so 9 and 100 sit in the same shell without either hugging an end.
        const int16_t penX = static_cast<int16_t>(left + before);
        /* Transparent text: the gauge runs under the glyph box and a filled
         * background would punch a notch out of it. */
        tft.setTextColor(ink);
        tft.setTextDatum(ML_DATUM);
        // On the middle row where there is no gauge under it.
        tft.drawString(text, penX, static_cast<int16_t>(mark ? cy + 1 : cy - 1), Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
    }
}

}   // namespace Ui
