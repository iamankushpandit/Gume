// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's PanelArt::drawPicture(): a generated picture -- a chess piece,
 * Human Body's figure -- filled from the outline its generator wrote beside
 * the board's one-bit mask (HostPictureArt.h), at the panel's real
 * resolution and anti-aliased, into the box the mask would fill.
 *
 * The mask is a few dozen pixels a side and drawn for a board's panel; on a
 * television every logical pixel is a 3x3 block, and a knight drawn from 32
 * of them each way was a mosaic. The outline is the same shape the mask was
 * made from, fitted by the same script, so the two land in the same place.
 *
 * Even-odd fill, as the generators fill: a rook's window is a hole. A
 * symmetrical picture (the body: its mask is the drawing's left half and
 * that half's mirror) comes as the left half, cut at the middle, and is
 * filled with its mirror, the two meeting exactly at the middle. `grow` widens the coverage by
 * that many logical pixels all round, for an outline drawn under the
 * picture. Each size is rasterised once and kept. At a UI scale of 1 it
 * declines, so a 320x240 window draws the board's mask. */

#include <TFT_eSPI.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <vector>

#include "HostPictureArt.h"
#include "ui/PanelArt.h"

namespace {

const HostPictureArt::Shape* shapeFor(uint8_t picture) {
    if (picture >= PanelArt::PICTURE_CHESS_PAWN && picture < PanelArt::PICTURE_CHESS_PAWN + 6) {
        return &CHESS_SHAPES[picture - PanelArt::PICTURE_CHESS_PAWN];
    }
    if (picture == PanelArt::PICTURE_BODY) return &BODY_SHAPE[0];
    const int organs = ORGAN_SHAPES_PARTS, bones = BONE_SHAPES_PARTS;
    if (picture >= PanelArt::PICTURE_ORGAN && picture < PanelArt::PICTURE_ORGAN + organs) {
        return &ORGAN_SHAPES[picture - PanelArt::PICTURE_ORGAN];
    }
    if (picture >= PanelArt::PICTURE_ORGAN_FOLDS && picture < PanelArt::PICTURE_ORGAN_FOLDS + organs) {
        const int8_t n = ORGAN_FOLDS[picture - PanelArt::PICTURE_ORGAN_FOLDS];
        return n < 0 ? nullptr : &ORGAN_SHAPES[organs + n];
    }
    if (picture >= PanelArt::PICTURE_BONE && picture < PanelArt::PICTURE_BONE + bones) {
        return &BONE_SHAPES[picture - PanelArt::PICTURE_BONE];
    }
    if (picture >= PanelArt::PICTURE_BONE_FOLDS && picture < PanelArt::PICTURE_BONE_FOLDS + bones) {
        const int8_t n = BONE_FOLDS[picture - PanelArt::PICTURE_BONE_FOLDS];
        return n < 0 ? nullptr : &BONE_SHAPES[bones + n];
    }
    return nullptr;
}

/* Even-odd coverage of `s` scaled into `w` x `h` real pixels, moved by
 * (`ox`, `oy`) real pixels, on a canvas `cw` x `ch`; 4x4 supersampled. */
std::vector<float> fill(const HostPictureArt::Shape& s, float sx, float sy, float ox, float oy,
                        int cw, int ch) {
    constexpr int SS = 4;
    const int W = cw * SS, H = ch * SS;
    std::vector<uint8_t> parity(static_cast<size_t>(W) * H, 0);
    const float unitsW = static_cast<float>(s.unitsW) / HostPictureArt::UNIT;
    for (int pass = 0; pass < (s.mirror ? 2 : 1); ++pass) {
        const bool mirror = pass == 1;
        uint16_t start = 0;
        for (uint16_t k = 0; k < s.outlines; ++k) {
            const uint16_t end = s.ends[k];
            for (uint16_t i = start; i < end; ++i) {
                const uint16_t j = (i + 1 < end) ? i + 1 : start;
                float ax = static_cast<float>(s.xy[i * 2]) / HostPictureArt::UNIT;
                float bx = static_cast<float>(s.xy[j * 2]) / HostPictureArt::UNIT;
                if (mirror) {
                    ax = unitsW - ax;
                    bx = unitsW - bx;
                }
                const float ay = static_cast<float>(s.xy[i * 2 + 1]) / HostPictureArt::UNIT;
                const float by = static_cast<float>(s.xy[j * 2 + 1]) / HostPictureArt::UNIT;
                const float x0 = (ox + ax * sx) * SS, y0 = (oy + ay * sy) * SS;
                const float x1 = (ox + bx * sx) * SS, y1 = (oy + by * sy) * SS;
                if (y0 == y1) continue;
                const float lo = std::min(y0, y1), hi = std::max(y0, y1);
                const int r0 = std::max(0, static_cast<int>(std::ceil(lo - 0.5f)));
                const int r1 = std::min(H - 1, static_cast<int>(std::floor(hi - 0.5f)));
                for (int row = r0; row <= r1; ++row) {
                    if (row + 0.5f >= hi) continue;   // half-open in y, so a vertex counts once
                    const float t = (row + 0.5f - y0) / (y1 - y0);
                    int xs = static_cast<int>(std::ceil(x0 + (x1 - x0) * t - 0.5f));
                    xs = std::max(0, std::min(W, xs));
                    uint8_t* line = &parity[static_cast<size_t>(row) * W];
                    for (int col = xs; col < W; ++col) line[col] ^= 1u;
                }
            }
            start = end;
        }
    }   // the mirror, for a symmetrical picture
    std::vector<float> cover(static_cast<size_t>(cw) * ch, 0.0f);
    for (int y = 0; y < ch; ++y) {
        for (int x = 0; x < cw; ++x) {
            int sum = 0;
            for (int j = 0; j < SS; ++j) {
                const uint8_t* line = &parity[static_cast<size_t>(y * SS + j) * W + x * SS];
                for (int i = 0; i < SS; ++i) sum += line[i];
            }
            cover[static_cast<size_t>(y) * cw + x] = static_cast<float>(sum) / (SS * SS);
        }
    }
    return cover;
}

/* Coverage widened by `r` real pixels: each pixel takes the most of any
 * within that distance, its edge kept soft by the distance's fraction. */
std::vector<float> grown(const std::vector<float>& a, int w, int h, float r) {
    if (r <= 0.0f) return a;
    const int R = static_cast<int>(std::ceil(r));
    std::vector<float> out(a.size(), 0.0f);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float best = 0.0f;
            for (int dy = -R; dy <= R && best < 1.0f; ++dy) {
                const int yy = y + dy;
                if (yy < 0 || yy >= h) continue;
                for (int dx = -R; dx <= R; ++dx) {
                    const int xx = x + dx;
                    if (xx < 0 || xx >= w) continue;
                    const float c = a[static_cast<size_t>(yy) * w + xx];
                    if (c <= best) continue;
                    const float d = std::sqrt(static_cast<float>(dx * dx + dy * dy));
                    const float reach = std::min(1.0f, std::max(0.0f, r + 0.5f - d));
                    best = std::max(best, c * reach);
                }
            }
            out[static_cast<size_t>(y) * w + x] = best;
        }
    }
    return out;
}

struct Drawn {
    int w = 0, h = 0;
    std::vector<uint8_t> alpha;
};

}   // namespace

bool PanelArt::drawPicture(TFT_eSPI& panel, uint8_t picture, float x, float y, float w, float h,
                           float grow, uint16_t colour) {
    const int scale = panel.frameScale();
    const HostPictureArt::Shape* s = shapeFor(picture);
    if (scale < 2 || s == nullptr || w <= 0.0f || h <= 0.0f) return false;

    /* Where the box starts, in real pixels, and the real-pixel phase of that
     * start: the picture is rasterised at that phase, so a fractional box
     * lands where it is rather than on the nearest pixel. */
    const float rx = x * scale, ry = y * scale;
    const int pad = static_cast<int>(std::ceil(std::max(0.0f, grow) * scale)) + 1;
    const int left = static_cast<int>(std::floor(rx)) - pad;
    const int top = static_cast<int>(std::floor(ry)) - pad;
    const float phaseX = rx - std::floor(rx), phaseY = ry - std::floor(ry);
    const int cw = static_cast<int>(std::ceil(w * scale + phaseX)) + 2 * pad;
    const int ch = static_cast<int>(std::ceil(h * scale + phaseY)) + 2 * pad;
    if (cw > 4096 || ch > 4096) return false;

    using Key = std::tuple<uint8_t, int, int, int, int, int>;
    static std::map<Key, Drawn> cache;
    const Key key{picture, static_cast<int>(std::lround(w * scale * 8)),
                  static_cast<int>(std::lround(h * scale * 8)),
                  static_cast<int>(std::lround(phaseX * 8)), static_cast<int>(std::lround(phaseY * 8)),
                  static_cast<int>(std::lround(grow * scale * 8))};
    auto it = cache.find(key);
    if (it == cache.end()) {
        const float sx = w * scale / (static_cast<float>(s->unitsW) / HostPictureArt::UNIT);
        const float sy = h * scale / (static_cast<float>(s->unitsH) / HostPictureArt::UNIT);
        std::vector<float> cover = fill(*s, sx, sy, pad + phaseX, pad + phaseY, cw, ch);
        cover = grown(cover, cw, ch, grow * scale);
        Drawn d;
        d.w = cw;
        d.h = ch;
        d.alpha.resize(cover.size());
        for (size_t k = 0; k < cover.size(); ++k) {
            d.alpha[k] = static_cast<uint8_t>(std::min(1.0f, cover[k]) * 255.0f + 0.5f);
        }
        it = cache.emplace(key, std::move(d)).first;
    }
    const Drawn& d = it->second;
    const int32_t lx = static_cast<int32_t>(std::floor(static_cast<float>(left) / scale));
    const int32_t ly = static_cast<int32_t>(std::floor(static_cast<float>(top) / scale));
    panel.blendArt(lx, ly, left - lx * scale, top - ly * scale, d.alpha.data(), d.w, d.h, colour);
    return true;
}
