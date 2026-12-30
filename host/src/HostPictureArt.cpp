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

#include "HostFlagArt.h"
#include "HostPictureArt.h"
#include "map_n_flag.h"
#include "ui/PanelArt.h"
#include "ui/Renderer.h"
#include "ui/Ui.h"

using HostPictureArt::fill;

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

/* Which picture of map-n-flag's this is: the caller has only the pointer. */
static const char* mapNFlagCode(const mnf_img_t* image, HostFlagArt::Kind& kind) {
    for (size_t i = 0; i < mnf_count(); ++i) {
        const mnf_country_t* c = mnf_at(i);
        if (c->flag == image) {
            kind = HostFlagArt::COUNTRY_FLAG;
            return c->iso2;
        }
    }
    for (size_t i = 0; i < mnf_state_count(); ++i) {
        const mnf_state_t* s = mnf_state_at(i);
        if (s->flag == image || s->map == image) {
            kind = s->flag == image ? HostFlagArt::STATE_FLAG : HostFlagArt::STATE_MAP;
            return s->iso2;
        }
    }
    return nullptr;
}

bool PanelArt::drawImage(Ui::Renderer& on, const void* image, const Rect& box, uint16_t ground,
                         uint16_t ink) {
    Ui::Renderer* panel = on.physicalRenderer();
    const int fine = panel->finePixels();
    HostFlagArt::Kind kind = HostFlagArt::COUNTRY_FLAG;
    const char* code = fine < 2 || image == nullptr ? nullptr
                                                     : mapNFlagCode(static_cast<const mnf_img_t*>(image), kind);
    if (code == nullptr) return false;
    auto real = [fine](float origin, float at, float scale) {
        return static_cast<int>(std::lround((origin + at * scale) * fine));
    };
    const int left = real(on.imageOriginX(), box.x, on.imageScaleX());
    const int top = real(on.imageOriginY(), box.y, on.imageScaleY());
    const int boxW = real(on.imageOriginX(), box.x + box.w, on.imageScaleX()) - left;
    const int boxH = real(on.imageOriginY(), box.y + box.h, on.imageScaleY()) - top;
    int pw = 0, ph = 0;
    if (!HostFlagArt::fit(kind, code, boxW, boxH, pw, ph)) return false;
    auto wide = [](uint16_t c) {
        const uint32_t r = c >> 11, g = c >> 5 & 63u, b = c & 31u;
        return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
    };
    std::vector<uint16_t> line(pw);
    return HostFlagArt::draw(kind, code, pw, ph, wide(ground), wide(ink), [&](int row, const uint32_t* c) {
        for (int i = 0; i < pw; ++i) {
            line[i] = static_cast<uint16_t>((c[i] >> 8 & 0xF800u) | (c[i] >> 5 & 0x07E0u) | (c[i] >> 3 & 0x1Fu));
        }
        panel->drawFineRow(left + (boxW - pw) / 2, top + (boxH - ph) / 2 + row, line.data(),
                           static_cast<uint16_t>(pw));
    });
}
