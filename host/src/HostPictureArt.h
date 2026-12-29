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

#include <algorithm>
#include <cmath>
#include <vector>

/* The outlines PanelArt::drawPicture() fills (HostPictureArt.cpp), each
 * written by the generator that made the same picture's one-bit mask, in
 * that mask's own coordinates: tools/gen_chess_sprites.py writes
 * HostChessArt.cpp, tools/gen_body_art.py HostBodyArt.cpp, and
 * tools/gen_sharp_art.py HostStateMapArt.cpp, a state's outline in the small
 * picture's own coordinates. Never typed in. */
namespace HostPictureArt {

/* Fixed point: this many steps to one mask pixel (tools/host_shape_art.py). */
constexpr int UNIT = 32;

struct Shape {
    const int16_t* xy;      // x, y pairs, every outline one after another
    const uint16_t* ends;   // where each outline ends, in points
    uint16_t outlines;
    uint16_t unitsW;        // the mask's size, in UNITs
    uint16_t unitsH;
    bool mirror;            // the mask is symmetrical: average with the mirror
};

/* Even-odd coverage of `s` scaled into `w` x `h` real pixels, moved by
 * (`ox`, `oy`) real pixels, on a canvas `cw` x `ch`, neither over 4096; 4x4
 * supersampled. Only where an edge crosses a row costs anything but the
 * answer itself: a state on a television is half a million pixels, and the
 * Raspberry Pi Zero W has one slow core. */
inline std::vector<float> fill(const HostPictureArt::Shape& s, float sx, float sy, float ox, float oy,
                               int cw, int ch) {
    constexpr int SS = 4;
    constexpr int ACROSS = 15;   // bits a place across a row takes, 4096 * SS and a bit
    const int W = cw * SS, H = ch * SS;
    std::vector<uint32_t> crossings;   // row, then place across it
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
                    if (xs < W) crossings.push_back(static_cast<uint32_t>(row) << ACROSS | static_cast<uint32_t>(xs));
                }
            }
            start = end;
        }
    }   // the mirror, for a symmetrical picture
    std::sort(crossings.begin(), crossings.end());

    /* What is inside is from each odd crossing of a row to the next. A pixel
     * at either end of that has a part of it; those between have all, said
     * once where they begin and once where they end. */
    std::vector<float> cover(static_cast<size_t>(cw) * ch, 0.0f);
    std::vector<int> part(static_cast<size_t>(cw) + 1), step(static_cast<size_t>(cw) + 2);
    size_t at = 0;
    for (int y = 0; y < ch; ++y) {
        bool any = false;
        while (at < crossings.size() && crossings[at] >> ACROSS < static_cast<uint32_t>((y + 1) * SS)) {
            const uint32_t row = crossings[at] >> ACROSS;
            const int from = static_cast<int>(crossings[at++] & ((1u << ACROSS) - 1u));
            const bool ends = at < crossings.size() && crossings[at] >> ACROSS == row;
            const int to = ends ? static_cast<int>(crossings[at++] & ((1u << ACROSS) - 1u)) : W;
            if (!any) {
                std::fill(part.begin(), part.end(), 0);
                std::fill(step.begin(), step.end(), 0);
                any = true;
            }
            if (from / SS == to / SS) {
                part[from / SS] += to - from;
                continue;
            }
            part[from / SS] += SS - from % SS;
            step[from / SS + 1] += SS;
            step[to / SS] -= SS;
            part[to / SS] += to % SS;
        }
        if (!any) continue;
        float* line = &cover[static_cast<size_t>(y) * cw];
        int whole = 0;
        for (int x = 0; x < cw; ++x) {
            whole += step[x];
            line[x] = static_cast<float>(whole + part[x]) / (SS * SS);
        }
    }
    return cover;
}

}   // namespace HostPictureArt

/* Indexed by piece kind - 1, as ChessSprites::MASK is. */
extern const HostPictureArt::Shape CHESS_SHAPES[6];
extern const HostPictureArt::Shape BODY_SHAPE[1];
/* The organs' silhouettes, in HumanBodyArt::Organ's order, then the folds
 * of those that have them; ORGAN_FOLDS says which, or -1. */
extern const HostPictureArt::Shape ORGAN_SHAPES[];
extern const int8_t ORGAN_FOLDS[];
extern const uint8_t ORGAN_SHAPES_PARTS;
/* The bones, in HumanBodyArt::Bone's order, then their shading, likewise. */
extern const HostPictureArt::Shape BONE_SHAPES[];
extern const int8_t BONE_FOLDS[];
extern const uint8_t BONE_SHAPES_PARTS;
/* The states' outlines (HostFlagArt.cpp draws them), and whose each is: two
 * letters a state, in the same order. */
extern const HostPictureArt::Shape STATE_SHAPES[];
extern const char STATE_SHAPE_CODES[];
extern const uint8_t STATE_SHAPES_COUNT;
