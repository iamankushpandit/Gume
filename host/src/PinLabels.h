// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * Where Pin drop puts each player's label when the pins are shown.
 *
 * A label is the player's name, how far off they were and what they scored,
 * and it used to sit at one fixed place to the right of its pin. Players who
 * know the answer pin close to it, so close to each other, and their labels
 * were drawn over one another: the round everybody got right was the round
 * nobody could read.
 *
 * Now each label is placed in turn, nearest pin to the target first, at the
 * first place that covers no label already placed, no pin and not the
 * target's marker, and stays inside the map:
 *
 *  1. right of its pin, then left, above, below -- beside it, no line;
 *  2. else the same right and left places stepped up and down by a label's
 *     height at a time, with a leader line from the pin;
 *  3. else anywhere on the map, nearest the pin first, with a leader line.
 *
 * Only a map too small for every label together could still end in an
 * overlap; the eight players a room holds fit on any map the stage draws.
 *
 * Pure, no drawing: the caller measures each label with the canvas that will
 * draw it. Tested by test/host/pin_labels_test.cpp.
 */
#include <algorithm>
#include <cmath>
#include <vector>

namespace PinLabels {

struct Box {
    float x, y, w, h;
    bool overlaps(const Box& o, float gap) const {
        return x < o.x + o.w + gap && o.x < x + w + gap && y < o.y + o.h + gap && o.y < y + h + gap;
    }
    bool inside(const Box& f) const { return x >= f.x && y >= f.y && x + w <= f.x + f.w && y + h <= f.y + f.h; }
};

struct Pin {
    float x, y;   // the pin's centre
    float w, h;   // its label's size
};

struct Placed {
    Box box;      // where the label goes
    bool leader;  // whether a line has to join it to its pin
};

/* `r` is the pin's radius as drawn (its dark rim included), `target` the
 * target marker's centre and radius, `frame` the map. One entry comes back
 * per pin, in the pins' own order. */
inline std::vector<Placed> place(const std::vector<Pin>& pins, float r, float tx, float ty, float tr,
                                 const Box& frame) {
    const int n = static_cast<int>(pins.size());
    std::vector<Placed> out(n, Placed{Box{0, 0, 0, 0}, false});
    const float gap = std::max(1.f, r * 0.35f);

    std::vector<Box> blocked;
    for (const Pin& p : pins) blocked.push_back(Box{p.x - r, p.y - r, 2 * r, 2 * r});
    blocked.push_back(Box{tx - tr, ty - tr, 2 * tr, 2 * tr});

    auto free = [&](const Box& b) {
        if (!b.inside(frame)) return false;
        for (const Box& o : blocked) {
            if (b.overlaps(o, gap)) return false;
        }
        return true;
    };
    /* Pulled inside the frame rather than refused, so a pin by the map's edge
     * still gets the place beside it. */
    auto clamp = [&](Box b) {
        b.x = std::clamp(b.x, frame.x, std::max(frame.x, frame.x + frame.w - b.w));
        b.y = std::clamp(b.y, frame.y, std::max(frame.y, frame.y + frame.h - b.h));
        return b;
    };

    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    auto dist = [&](int i) { return std::hypot(pins[i].x - tx, pins[i].y - ty); };
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return dist(a) < dist(b); });

    const float side = r * 1.4f;
    for (int i : order) {
        const Pin& p = pins[i];
        const Box right{p.x + side, p.y - p.h / 2, p.w, p.h};
        const Box left{p.x - side - p.w, p.y - p.h / 2, p.w, p.h};
        const Box above{p.x - p.w / 2, p.y - side - p.h, p.w, p.h};
        const Box below{p.x - p.w / 2, p.y + side, p.w, p.h};
        bool done = false;
        for (const Box& c : {right, left, above, below}) {
            const Box b = clamp(c);
            if (free(b)) {
                out[i] = Placed{b, false};
                done = true;
                break;
            }
        }
        const float step = p.h + gap;
        for (int k = 1; !done && step * k < frame.h; ++k) {
            for (float dy : {-step * k, step * k}) {
                for (const Box& c : {right, left}) {
                    Box b = c;
                    b.y += dy;
                    if (!b.inside(frame)) continue;
                    if (free(b)) {
                        out[i] = Placed{b, true};
                        done = true;
                        break;
                    }
                }
                if (done) break;
            }
        }
        if (!done) {
            /* The whole map, a label's height and a quarter of its width at a
             * time, the place nearest the pin first. */
            float best = -1;
            Box bestBox = clamp(right);
            const float sx = std::max(1.f, p.w / 4), sy = std::max(1.f, step / 2);
            for (float y = frame.y; y + p.h <= frame.y + frame.h; y += sy) {
                for (float x = frame.x; x + p.w <= frame.x + frame.w; x += sx) {
                    const Box b{x, y, p.w, p.h};
                    if (!free(b)) continue;
                    const float d = std::hypot(x + p.w / 2 - p.x, y + p.h / 2 - p.y);
                    if (best < 0 || d < best) {
                        best = d;
                        bestBox = b;
                    }
                }
            }
            out[i] = Placed{bestBox, true};
        }
        blocked.push_back(out[i].box);
    }
    return out;
}

/* Where a leader line meets its label: the point of the box nearest the pin. */
inline void leaderEnd(const Box& b, float px, float py, float& ex, float& ey) {
    ex = std::clamp(px, b.x, b.x + b.w);
    ey = std::clamp(py, b.y, b.y + b.h);
}

}   // namespace PinLabels
