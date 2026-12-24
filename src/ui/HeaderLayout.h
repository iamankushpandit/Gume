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

/* THE HOME SCREEN'S HEADER, as one rule and no places (issue 207, the owner's
 * description of 2026-12-24). Pure: it is told what is there and how wide the
 * time, the name and the ID are, and it answers every rectangle -- the drawing,
 * the presses, the d-pad's stops, the tour and the notice's room all read it
 * through LauncherLayout. test/host/header_layout_test.cpp holds it over every
 * subset of signs.
 *
 * At the left the brand, and the name's button on the lower row, with the
 * console's ID while the beacon is on: beside the name where the panel is wide
 * enough for it in every case, else above it, left edges in line.
 *
 * At the right, straight columns from the right edge, one gap between them:
 *   - the narrow signs are ONE LIST in order of rank (Sign, below), only those
 *     that are there. With the sync check counted, the upper row takes the
 *     larger half and the lower the rest: the upper row is the list's first
 *     part and then the check, the lower row the list's end, each row read
 *     from the left and aligned from the right, so every sign stands exactly
 *     over or under another and nothing leaves a hole;
 *   - the wide things, the time over the battery, are one column of their
 *     own, second from the right; one alone stands half way between the rows.
 * No sign is given a place: the speaker is in the corner only because it is
 * the list's last.
 *
 * One gap everywhere, GAP, shrunk for every column alike down to LEAST_GAP
 * where the name or the ID needs the room. A thin line stands between the left
 * part and the signs, half way, never further than LINE_MOST from them and
 * with LINE_FREE free on both sides. */

namespace HeaderLayout {

/* The narrow signs, in order of rank. Search is the magnifier, shown while the
 * letters down the side are off. */
enum Sign : uint8_t { Bluetooth, Card, Wifi, Gear, Search, Phone, Rotate, Lock, Speaker, Check, KINDS };
constexpr uint16_t signBit(Sign s) { return static_cast<uint16_t>(1u << s); }

struct Box {
    int16_t x, y, w, h;
    bool empty() const { return w <= 0 || h <= 0; }
    bool contains(int16_t px, int16_t py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    int16_t right() const { return static_cast<int16_t>(x + w); }
    int16_t cx() const { return static_cast<int16_t>(x + w / 2); }
    int16_t cy() const { return static_cast<int16_t>(y + h / 2); }
};

constexpr int16_t CELL = 15;        // Ui::SIGN_H: every narrow sign's box
constexpr int16_t SLOT = 18;        // Ui::CONTROL_H: what a ring goes round
constexpr int16_t EDGE = 8;         // in from the right edge
constexpr int16_t GAP = 9;
constexpr int16_t LEAST_GAP = 6;
constexpr int16_t LINE_FREE = 3;    // free on either side of the line
constexpr int16_t LINE_MOST = 12;   // the furthest the line stands from the signs
constexpr int16_t LINE_END = 5;     // its ends, in from the band's
constexpr int16_t ID_AIR = 5;       // from the name to the ID beside it
constexpr int16_t ID_H = CELL;
constexpr int16_t NAME_H = SLOT;
constexpr int16_t NAME_PAD = 5;     // the outline and four columns, either side of the name
constexpr int16_t NAME_TIGHT = 2;   // the outline and one, where there is no room
constexpr int16_t ID_WIDE_FROM = 480;
constexpr int16_t TIME_MOST = 39;   // "12:48P"
constexpr int16_t BATTERY_MOST = 28;

/* The rows, lying down (a 48-row header) and upright (78, under the mark's
 * row and its rule at 30). */
constexpr int16_t WIDE_TOP = 0, WIDE_BOTTOM = 48, WIDE_UPPER = 13, WIDE_LOWER = 35;
constexpr int16_t TALL_TOP = 31, TALL_BOTTOM = 78, TALL_UPPER = 42, TALL_LOWER = 63;

struct Facts {
    int16_t w = 320;
    bool tall = false;
    uint16_t signs = 0;          // signBit() of each sign that is there
    int16_t timeW = 0;           // 0: no time
    int16_t batteryW = 0;        // 0: no battery
    int16_t leftEnd = 0;         // where the brand ends, on the upper row (0 upright)
    int16_t nameX = 0;           // where the name's button starts
    int16_t nameTextW = 0;       // the name in Text, and in Caption
    int16_t nameCaptionW = 0;
    int16_t idW = 0;             // 0 while the beacon is off
    int16_t nameMostW = 9 * 11;  // the widest name of nine letters, in Text, for where the ID stands

    bool operator==(const Facts& o) const {
        return w == o.w && tall == o.tall && signs == o.signs && timeW == o.timeW && batteryW == o.batteryW &&
               leftEnd == o.leftEnd && nameX == o.nameX && nameTextW == o.nameTextW &&
               nameCaptionW == o.nameCaptionW && idW == o.idW && nameMostW == o.nameMostW;
    }
};

struct Layout {
    bool fits = false;           // every rule kept; false only where nothing could be
    int16_t gap = GAP;
    int16_t top = 0, bottom = 0, upperCy = 0, lowerCy = 0;
    Box sign[KINDS] = {};        // each narrow sign's CELL box, empty when not there
    Box press[KINDS] = {};       // where a press is that sign's
    Box time = {}, battery = {};
    Box name = {};               // the button, its outline included
    bool caption = false;        // the name in Caption
    int16_t textX = 0, textW = 0;// where the name starts, and the most it may take
    Box id = {};
    bool idBeside = false;
    int16_t lineX = 0, lineY0 = 0, lineY1 = 0;
    int16_t left = 0;            // the first column of signs
    uint8_t upper = 0, lower = 0;
};

namespace detail {

inline int16_t i16(int v) { return static_cast<int16_t>(v); }

struct Columns {
    int16_t x[KINDS + 1];        // narrow columns from the right, then
    int16_t wideX;               // the wide one, -1 where there is none
    int16_t left;                // the leftmost of all
    uint8_t narrow;
};

inline Columns columns(int16_t w, uint8_t narrow, int16_t wideW, int16_t gap) {
    Columns c{};
    c.narrow = narrow;
    c.wideX = -1;
    int cur = w - EDGE;
    for (uint8_t j = 0; j < narrow; ++j) {
        if (j == 1 && wideW > 0) {
            c.wideX = i16(cur - wideW);
            cur = c.wideX - gap;
        }
        c.x[j] = i16(cur - CELL);
        cur = c.x[j] - gap;
    }
    if (narrow <= 1 && wideW > 0) {
        c.wideX = i16(cur - wideW);
        cur = c.wideX - gap;
    }
    c.left = i16(cur + gap);
    return c;
}

/* The left part's end, the first free column, for a name button `nameW` wide. */
inline int16_t leftPart(const Facts& f, int16_t nameW, bool beside) {
    int end = f.nameX + nameW;
    if (f.idW > 0 && beside) end += ID_AIR + f.idW;
    int upper = f.leftEnd;
    if (f.idW > 0 && !beside && f.nameX + f.idW > upper) upper = f.nameX + f.idW;
    return i16(end > upper ? end : upper);
}

/* Room for the line, with LINE_FREE on both sides of it. */
inline bool room(int16_t leftEnd, int16_t left) { return left >= leftEnd + 2 * LINE_FREE + 1; }

inline uint8_t count(uint16_t signs) {
    uint8_t n = 0;
    for (uint8_t s = 0; s < KINDS; ++s) n = static_cast<uint8_t>(n + ((signs >> s) & 1u));
    return n;
}

inline int16_t wideOf(const Facts& f) { return f.timeW > f.batteryW ? f.timeW : f.batteryW; }


/* With no battery (issue 207, the owner's drawing of 24 December): the time
 * and the check end the upper row, and the list is split where the two rows
 * come out nearest in width; on a tie the lower row takes the extra sign. The
 * wider row is packed at the gap, the narrower spread to the same two ends
 * with gaps a pixel apart at most -- unless it has fewer than three things,
 * which are packed to the right. */
struct Spread {
    uint8_t k = 0;                 // signs of the list in the upper row
    uint8_t up = 0, down = 0;      // things in each row, the time one of them
    int16_t upX[KINDS + 1] = {};   // the upper row left to right: k signs, the time, the check
    int16_t downX[KINDS] = {};     // the lower row left to right
    int16_t left = 0;
};

inline int16_t rowWidth(const int16_t* ws, uint8_t m, int16_t gap) {
    int total = 0;
    for (uint8_t i = 0; i < m; ++i) total += ws[i];
    return i16(m == 0 ? 0 : total + gap * (m - 1));
}

inline void placeRow(const int16_t* ws, uint8_t m, int16_t right, int16_t gap, int16_t span, int16_t* xs) {
    if (m == 0) return;
    const int16_t packed = rowWidth(ws, m, gap);
    if (m >= 3 && span > packed) {
        int total = 0;
        for (uint8_t i = 0; i < m; ++i) total += ws[i];
        const int free = span - total, base = free / (m - 1), extra = free % (m - 1);
        int x = right - span;
        for (uint8_t i = 0; i < m; ++i) {
            xs[i] = i16(x);
            x += ws[i] + base + (i < extra ? 1 : 0);
        }
        return;
    }
    int x = right - packed;
    for (uint8_t i = 0; i < m; ++i) {
        xs[i] = i16(x);
        x += ws[i] + gap;
    }
}

inline Spread spread(const Facts& f, uint8_t n, bool check, int16_t gap) {
    Spread sp;
    int16_t up[KINDS + 1], down[KINDS];
    auto rows = [&](uint8_t k, uint8_t& u, uint8_t& d) {
        u = 0;
        d = 0;
        for (uint8_t i = 0; i < k; ++i) up[u++] = CELL;
        up[u++] = f.timeW;
        if (check) up[u++] = CELL;
        for (uint8_t i = k; i < n; ++i) down[d++] = CELL;
    };
    int best = 1 << 30;
    for (uint8_t k = 0; k <= n; ++k) {
        uint8_t u, d;
        rows(k, u, d);
        int diff = rowWidth(up, u, gap) - rowWidth(down, d, gap);
        if (diff < 0) diff = -diff;
        if (diff < best) {   // strictly: a tie keeps the smaller k
            best = diff;
            sp.k = k;
        }
    }
    rows(sp.k, sp.up, sp.down);
    const int16_t U = rowWidth(up, sp.up, gap), D = rowWidth(down, sp.down, gap);
    const int16_t span = U > D ? U : D;
    const int16_t right = i16(f.w - EDGE);
    placeRow(up, sp.up, right, gap, span, sp.upX);
    placeRow(down, sp.down, right, gap, span, sp.downX);
    sp.left = i16(right - span);
    return sp;
}

}  // namespace detail

/* Is the ID beside the name at this width? Only where it fits in every case:
 * every sign there is, the widest time and name. A fact about the panel, so
 * it never moves with what is on. */
inline bool idBeside(const Facts& f) {
    if (f.w < ID_WIDE_FROM || f.idW <= 0) return false;
    const uint8_t n = KINDS;
    const detail::Columns c = detail::columns(f.w, static_cast<uint8_t>((n + 1) / 2),
                                      TIME_MOST > BATTERY_MOST ? TIME_MOST : BATTERY_MOST, LEAST_GAP);
    return detail::room(detail::leftPart(f, static_cast<int16_t>(f.nameMostW + 2 * NAME_PAD), true), c.left);
}

inline Layout layout(const Facts& f) {
    using namespace detail;
    Layout L;
    L.top = f.tall ? TALL_TOP : WIDE_TOP;
    L.bottom = f.tall ? TALL_BOTTOM : WIDE_BOTTOM;
    L.upperCy = f.tall ? TALL_UPPER : WIDE_UPPER;
    L.lowerCy = f.tall ? TALL_LOWER : WIDE_LOWER;

    /* The list in order, the check apart: it ends the upper row. */
    Sign list[KINDS];
    uint8_t n = 0;
    for (uint8_t s = 0; s < Check; ++s) {
        if (f.signs & signBit(static_cast<Sign>(s))) list[n++] = static_cast<Sign>(s);
    }
    const bool check = (f.signs & signBit(Check)) != 0;
    const uint8_t all = static_cast<uint8_t>(n + (check ? 1 : 0));
    const bool spreadRows = f.timeW > 0 && f.batteryW <= 0;   // no battery: see detail::spread()
    const uint8_t up = static_cast<uint8_t>((all + 1) / 2);
    const uint8_t down = static_cast<uint8_t>(all - up);
    const int16_t wideW = wideOf(f);
    L.idBeside = idBeside(f);
    auto leftAt = [&](int16_t g) {
        return spreadRows ? spread(f, n, check, g).left : columns(f.w, up, wideW, g).left;
    };

    /* The name: in Text with the widest gap that leaves the line its room,
     * then in Caption, then tight, then cut to what is left. */
    struct Try { bool caption; int16_t pad; };
    const Try tries[] = {{false, NAME_PAD}, {true, NAME_PAD}, {true, NAME_TIGHT}};
    int16_t nameW = 0;
    bool found = false;
    for (const Try& t : tries) {
        const int16_t text = t.caption ? f.nameCaptionW : f.nameTextW;
        nameW = i16(text + 2 * t.pad);
        for (int16_t g = GAP; g >= LEAST_GAP; --g) {
            if (room(leftPart(f, nameW, L.idBeside), leftAt(g))) {
                L.gap = g;
                L.caption = t.caption;
                L.textX = i16(f.nameX + t.pad);
                L.textW = i16(nameW - t.pad - 1);
                found = true;
                break;
            }
        }
        if (found) break;
    }
    if (!found) {   // cut: the name has what the line leaves it
        L.gap = LEAST_GAP;
        L.caption = true;
        /* An ID above the name is on another row and takes nothing from it. */
        const int16_t others = L.idBeside ? i16(leftPart(f, 0, true) - f.nameX) : i16(0);
        nameW = i16(leftAt(LEAST_GAP) - (2 * LINE_FREE + 1) - f.nameX - (others > 0 ? others : 0));
        if (nameW < 2 * NAME_TIGHT + 2) nameW = i16(2 * NAME_TIGHT + 2);
        L.textX = i16(f.nameX + NAME_TIGHT);
        L.textW = i16(nameW - 2 * NAME_TIGHT - 1);
    }
    L.name = Box{f.nameX, i16(L.lowerCy - NAME_H / 2), nameW, NAME_H};
    if (f.idW > 0) {
        L.id = L.idBeside ? Box{i16(L.name.right() + ID_AIR), i16(L.lowerCy - ID_H / 2), f.idW, ID_H}
                          : Box{f.nameX, i16(L.upperCy - ID_H / 2), f.idW, ID_H};
    }

    /* The signs. */
    Sign upRow[KINDS], downRow[KINDS];
    uint8_t u = 0, d = 0;
    if (spreadRows) {
        const Spread sp = spread(f, n, check, L.gap);
        for (uint8_t i = 0; i < n; ++i) (i < sp.k ? upRow[u++] : downRow[d++]) = list[i];
        if (check) upRow[u++] = Check;
        for (uint8_t i = 0; i < sp.k; ++i) L.sign[upRow[i]] = Box{sp.upX[i], i16(L.upperCy - CELL / 2), CELL, CELL};
        L.time = Box{sp.upX[sp.k], i16(L.upperCy - 8), f.timeW, 16};
        if (check) L.sign[Check] = Box{sp.upX[sp.k + 1], i16(L.upperCy - CELL / 2), CELL, CELL};
        for (uint8_t i = 0; i < d; ++i) L.sign[downRow[i]] = Box{sp.downX[i], i16(L.lowerCy - CELL / 2), CELL, CELL};
        L.left = sp.left;
        L.upper = static_cast<uint8_t>(u);
        L.lower = d;
    } else {
        /* The upper row is the list's first part and the check, the lower
         * the list's end, each aligned from the right to the columns. */
        const Columns c = columns(f.w, up, wideW, L.gap);
        const uint8_t fromList = static_cast<uint8_t>(check ? up - 1 : up);
        for (uint8_t i = 0; i < n; ++i) (i < fromList ? upRow[u++] : downRow[d++]) = list[i];
        if (check) upRow[u++] = Check;
        for (uint8_t i = 0; i < u; ++i) L.sign[upRow[i]] = Box{c.x[u - 1 - i], i16(L.upperCy - CELL / 2), CELL, CELL};
        for (uint8_t i = 0; i < d; ++i) L.sign[downRow[i]] = Box{c.x[d - 1 - i], i16(L.lowerCy - CELL / 2), CELL, CELL};
        if (wideW > 0) {
            const int16_t mid = i16((L.upperCy + L.lowerCy) / 2);
            if (f.timeW > 0) L.time = Box{i16(c.wideX + (wideW - f.timeW) / 2), i16(L.upperCy - 8), f.timeW, 16};
            if (f.batteryW > 0) {   // under the time, or alone half way between the rows
                L.battery = Box{i16(c.wideX + (wideW - f.batteryW) / 2),
                                i16((f.timeW > 0 ? L.lowerCy : mid) - CELL / 2), f.batteryW, CELL};
            }
        }
        L.left = c.left;
        L.upper = up;
        L.lower = down;
    }

    /* The line: half way between the left part and the signs, never further
     * than LINE_MOST from them, with LINE_FREE free on both sides. */
    const int16_t leftEnd = leftPart(f, nameW, L.idBeside);
    int16_t x = i16((leftEnd + L.left - 1) / 2);
    if (x < L.left - LINE_MOST) x = i16(L.left - LINE_MOST);
    if (x < leftEnd + LINE_FREE) x = i16(leftEnd + LINE_FREE);
    if (x > L.left - LINE_FREE - 1) x = i16(L.left - LINE_FREE - 1);
    L.lineX = x;
    L.lineY0 = i16(L.top + LINE_END);
    L.lineY1 = i16(L.bottom - LINE_END);
    L.fits = found;

    /* Presses: each sign's reaches half way to its neighbours in its row and
     * to the line, the panel's right edge, the band's top or bottom, and half
     * way between the rows. */
    const int16_t mid = i16((L.upperCy + L.lowerCy + 1) / 2);
    for (int row = 0; row < 2; ++row) {
        const Sign* r = row == 0 ? upRow : downRow;
        const uint8_t k = row == 0 ? u : d;
        const int16_t y0 = row == 0 ? L.top : mid;
        const int16_t y1 = row == 0 ? mid : L.bottom;
        const Box& wide = row == 0 ? (f.timeW > 0 ? L.time : L.battery) : L.battery;
        for (uint8_t i = 0; i < k; ++i) {
            const Box& s = L.sign[r[i]];
            int16_t lo = i16(L.lineX + 1), hi = f.w;
            /* The nearest thing either side in this row: a sign, or the wide column. */
            for (uint8_t j = 0; j < k; ++j) {
                if (j == i) continue;
                const Box& o = L.sign[r[j]];
                if (o.right() <= s.x) { const int16_t m = i16((o.right() + s.x) / 2); if (m > lo) lo = m; }
                if (o.x >= s.right()) { const int16_t m = i16((s.right() + o.x) / 2); if (m < hi) hi = m; }
            }
            if (!wide.empty()) {
                if (wide.right() <= s.x) { const int16_t m = i16((wide.right() + s.x) / 2); if (m > lo) lo = m; }
                if (wide.x >= s.right()) { const int16_t m = i16((s.right() + wide.x) / 2); if (m < hi) hi = m; }
            }
            L.press[r[i]] = Box{lo, y0, i16(hi - lo), i16(y1 - y0)};
        }
    }
    return L;
}

/* A sign's slot: SLOT square round its CELL, what a ring goes round. */
inline Box slot(const Box& cell) {
    if (cell.empty()) return Box{0, 0, 0, 0};
    return Box{static_cast<int16_t>(cell.x - (SLOT - CELL) / 2), static_cast<int16_t>(cell.y - (SLOT - CELL) / 2),
               SLOT, SLOT};
}

}  // namespace HeaderLayout
