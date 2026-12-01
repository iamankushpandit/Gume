// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to PanelArt (src/ui/PanelArt.h): the product mark drawn
 * from its SVG at the panel's real resolution, anti-aliased, instead of the
 * one-bit mask drawn as blocks of the UI scale.
 *
 * It is the same art and the same fitting the mask was made with --
 * HostSplash::markPart() is tools/gen_logo_mask.py's select(), bounds() and
 * rasterise() -- so it lands on the mask's own ink, at the mask's height.
 * The mask still decides two things, because it is what the firmware laid
 * out: where the art stops and the trade mark sign begins (the gap
 * gen_logo_mask.py cut at, found the same way), and the sign's box, which is
 * drawn in FreeSans at that height. At a UI scale of 1 the mask IS the art,
 * one pixel to one, so it declines and the board's picture stays exact. */

#include <TFT_eSPI.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

#include "HostSplash.h"
#include "HostText.h"
#include "ui/PanelArt.h"

namespace {

struct Drawn {
    int artW = 0;                 // the art, in real pixels
    std::vector<uint8_t> art;     // artW x height*scale
    int tmX = -1, tmY = 0;        // the sign's box, in the mask's pixels
    int tmW = 0, tmH = 0;
};

bool ink(const uint8_t* bits, int16_t stride, int x, int y) {
    return (bits[y * stride + (x >> 3)] >> (7 - (x & 7))) & 1u;
}

HostSplash::MarkPart partOf(uint8_t which) {
    switch (which) {
        case 1: case 2: return HostSplash::MarkPart::Wordmark;   // Word, WordSmall
        case 4: case 5: return HostSplash::MarkPart::Icon;       // Icon, IconBig
        default: return HostSplash::MarkPart::Badge;             // Badge, BadgeMid
    }
}

/* Where the sign is in the mask: the ink right of the first gap after the
 * art's own width (gen_logo_mask.py's centre cut). A mask no wider than its
 * art has none: the sign is left off the small marks (TM_MIN_PX), and a gap
 * inside the name must not be taken for one. None for the brain. */
void findSign(Drawn& d, const uint8_t* bits, int16_t w, int16_t h, int16_t stride,
              int artLogical) {
    if (w <= artLogical + 2) return;
    std::vector<int> cols;
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            if (ink(bits, stride, x, y)) {
                cols.push_back(x);
                break;
            }
        }
    }
    int cut = -1;
    for (size_t k = 0; k + 1 < cols.size(); ++k) {
        if (cols[k + 1] - cols[k] > 1 && cols[k] >= artLogical - 2) {
            cut = cols[k];
            break;
        }
    }
    if (cut < 0) return;
    int top = h, bottom = -1, right = cut;
    for (int x = cut + 1; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            if (!ink(bits, stride, x, y)) continue;
            top = std::min(top, y);
            bottom = std::max(bottom, y);
            right = std::max(right, x);
        }
    }
    if (bottom < 0) return;
    int left = cut + 1;
    while (left < right) {
        bool any = false;
        for (int y = top; y <= bottom && !any; ++y) any = ink(bits, stride, left, y);
        if (any) break;
        ++left;
    }
    d.tmX = left;
    d.tmY = top;
    d.tmW = right - left + 1;
    d.tmH = bottom - top + 1;
}

}   // namespace

/* ClockArt's strokes at the real resolution: every real pixel in their box
 * asks how far it lies from the nearest piece's centre line, in real pixels,
 * and is covered by how far inside the stroke that is -- the same test
 * ClockArt makes a logical pixel at a time, made s times finer each way. */
bool PanelArt::drawCapsules(TFT_eSPI& panel, const float* p, uint16_t count, uint16_t colour) {
    const int s = panel.frameScale();
    if (s < 2 || !p || count == 0) return false;   // at 1:1 the board's own fill is exact
    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    for (uint16_t i = 0; i < count; ++i) {
        const float* q = p + i * 5;
        minX = std::min(minX, std::min(q[0], q[2]) - q[4]);
        maxX = std::max(maxX, std::max(q[0], q[2]) + q[4]);
        minY = std::min(minY, std::min(q[1], q[3]) - q[4]);
        maxY = std::max(maxY, std::max(q[1], q[3]) + q[4]);
    }
    const int x0 = static_cast<int>(std::floor(minX)) - 1;
    const int y0 = static_cast<int>(std::floor(minY)) - 1;
    const int w = (static_cast<int>(std::ceil(maxX)) + 2 - x0) * s;
    const int h = (static_cast<int>(std::ceil(maxY)) + 2 - y0) * s;
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return false;
    std::vector<uint8_t> alpha(static_cast<size_t>(w) * h, 0);
    for (int j = 0; j < h; ++j) {
        const float ly = y0 + (j + 0.5f) / s;
        for (int i = 0; i < w; ++i) {
            const float lx = x0 + (i + 0.5f) / s;
            float best = 1e9f;
            for (uint16_t k = 0; k < count; ++k) {
                const float* q = p + k * 5;
                if (ly < std::min(q[1], q[3]) - q[4] - 1.0f || ly > std::max(q[1], q[3]) + q[4] + 1.0f) {
                    continue;
                }
                const float dx = q[2] - q[0], dy = q[3] - q[1];
                const float len2 = dx * dx + dy * dy;
                float t = len2 > 0.0f ? ((lx - q[0]) * dx + (ly - q[1]) * dy) / len2 : 0.0f;
                t = std::max(0.0f, std::min(1.0f, t));
                const float ex = q[0] + dx * t - lx, ey = q[1] + dy * t - ly;
                const float d = std::sqrt(ex * ex + ey * ey) - q[4];
                if (d < best) best = d;
            }
            const float cover = 0.5f - best * s;   // in real pixels
            if (cover > 0.0f) {
                alpha[static_cast<size_t>(j) * w + i] =
                    static_cast<uint8_t>(std::min(1.0f, cover) * 255.0f + 0.5f);
            }
        }
    }
    panel.blendArt(x0, y0, 0, 0, alpha.data(), w, h, colour);
    return true;
}

bool PanelArt::drawArc(TFT_eSPI& panel, int16_t cx, int16_t cy, int16_t radius, int16_t fromDeg,
                       int16_t toDeg, uint16_t colour) {
    if (panel.frameScale() < 2) return false;   // at 1:1 the pixels are the art
    panel.drawArcReal(cx, cy, radius, fromDeg, toDeg, colour);
    return true;
}

bool PanelArt::drawLogo(TFT_eSPI& panel, uint8_t which, int16_t x0, int16_t y0,
                        const uint8_t* bits, int16_t width, int16_t height, int16_t stride,
                        uint16_t colour) {
    const int scale = panel.frameScale();
    if (scale < 2 || !bits || height <= 0) return false;

    static std::map<std::pair<int, int>, Drawn> cache;
    const auto key = std::make_pair(static_cast<int>(which), scale);
    auto it = cache.find(key);
    if (it == cache.end()) {
        Drawn d;
        const HostSplash::MarkPart part = partOf(which);
        const std::vector<float> cover = HostSplash::markPart(part, height * scale, d.artW);
        if (d.artW <= 0) return false;
        if (part != HostSplash::MarkPart::Icon) {
            findSign(d, bits, width, height, stride, (d.artW + scale - 1) / scale);
        }
        d.art.resize(cover.size());
        for (size_t k = 0; k < cover.size(); ++k) {
            d.art[k] = static_cast<uint8_t>(cover[k] * 255.0f + 0.5f);
        }
        it = cache.emplace(key, std::move(d)).first;
    }
    const Drawn& d = it->second;
    panel.blendArt(x0, y0, 0, 0, d.art.data(), d.artW, height * scale, colour);

    /* The sign, in FreeSans, its capitals the height of the mask's sign. */
    if (d.tmX >= 0) {
        const int cap = d.tmH * scale;
        int pen = d.tmX * scale;
        const int baseline = (d.tmY + d.tmH) * scale;
        for (const char c : {'T', 'M'}) {
            const HostText::Glyph* g = HostText::glyph(cap, 1000, static_cast<uint32_t>(c));
            if (!g) return true;   // the art is down; a missing sign is no reason to redraw
            if (g->w > 0) {
                panel.blendArt(x0, y0, pen + g->xoff, baseline + g->yoff, g->alpha.data(), g->w,
                               g->h, colour);
            }
            pen += g->advance;
        }
    }
    return true;
}
