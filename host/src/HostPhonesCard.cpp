// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostPhonesCard.h. */
#include "HostPhonesCard.h"

#include "HostTextRun.h"
#include "ui/Lang.h"

#include <algorithm>

namespace HostPhonesCard {
namespace {

constexpr uint32_t PANEL = 0xF0141A24;   // a dark card, nearly opaque
constexpr uint32_t EDGE = 0xFFF5B82E;    // the page's own accent
constexpr uint32_t INK = 0xFFEEF2F8;
constexpr uint32_t DIM = 0xFFAAB4C4;

void fill(std::vector<uint32_t>& px, int w, int x, int y, int fw, int fh, uint32_t c) {
    const int h = static_cast<int>(px.size()) / w;
    for (int j = y < 0 ? 0 : y; j < y + fh && j < h; ++j) {
        for (int i = x < 0 ? 0 : x; i < x + fw && i < w; ++i) px[j * w + i] = c;
    }
}

int textWidth(const std::string& s, int cap) { return HostTextRun::width(s.c_str(), cap); }

/* Text with its baseline at y, over whatever is there, blended. */
void text(std::vector<uint32_t>& px, int w, int x, int y, const std::string& s, int cap, uint32_t colour) {
    const int h = static_cast<int>(px.size()) / w;
    HostTextRun::walk(s.c_str(), cap, [&](const HostText::Glyph& g, int ox, int oy) {
        for (int gy = 0; gy < g.h; ++gy) {
            const int py = y + oy + g.yoff + gy;
            if (py < 0 || py >= h) continue;
            for (int gx = 0; gx < g.w; ++gx) {
                const int pxx = x + ox + g.xoff + gx;
                const uint32_t a = g.alpha[gy * g.w + gx];
                if (pxx < 0 || pxx >= w || a == 0) continue;
                uint32_t& d = px[py * w + pxx];
                uint32_t out = 0xFF000000;
                for (int sh = 0; sh < 24; sh += 8) {
                    const uint32_t c = colour >> sh & 0xFF, b = d >> sh & 0xFF;
                    out |= ((c * a + b * (255 - a)) / 255) << sh;
                }
                d = out;
            }
        }
    });
}

}   // namespace

int paint(std::vector<uint32_t>& px, int w, int h, int unit, const std::string& title,
          const HostQr::Code* qr, const std::vector<std::string>& lines, const std::vector<std::string>& buttons,
          std::vector<Rect>* rects, const HostQr::Code* second) {
    if (rects) rects->clear();
    const int buttonRow = buttons.empty() ? 0 : 26 * unit;
    px.assign(static_cast<size_t>(w) * h, PANEL);
    const int border = unit > 1 ? unit : 1;
    fill(px, w, 0, 0, w, border, EDGE);
    fill(px, w, 0, h - border, w, border, EDGE);
    fill(px, w, 0, 0, border, h, EDGE);
    fill(px, w, w - border, 0, border, h, EDGE);
    const int pad = 8 * unit;
    const int inner = w - 2 * pad;
    int y = pad;

    auto fitted = [&](const std::string& s, int cap) {
        while (cap > 6 && textWidth(s, cap) > inner) --cap;
        return cap;
    };
    if (!title.empty()) {
        const int cap = fitted(title, 10 * unit);
        y += cap;
        text(px, w, pad + (inner - textWidth(title, cap)) / 2, y, title, cap, INK);
        y += cap;
    }
    const bool two = second && second->size > 0;
    if (qr && qr->size > 0) {
        /* Four modules of quiet zone, which readers need, in white. */
        const int caption = two ? 14 * unit : 0;
        const int modules = std::max(qr->size, two ? second->size : 0) + 8;
        const int across = two ? (inner - 8 * unit) / 2 : inner;
        int cell = across / modules;
        const int room = h - y - pad - static_cast<int>(lines.size()) * 14 * unit - buttonRow - caption;
        if (cell * modules > room) cell = room / modules;
        if (cell >= 1) {
            const int side = cell * modules;
            const HostQr::Code* codes[2] = {qr, second};
            const char* captions[2] = {Lang::tr("1. Join the Wi-Fi"), Lang::tr("2. Open Braino")};
            for (int k = 0; k < (two ? 2 : 1); ++k) {
                const HostQr::Code& q = *codes[k];
                const int qs = (q.size + 8) * cell;
                const int slot = two ? pad + k * (across + 8 * unit) : pad;
                const int qx = slot + (across - qs) / 2;
                fill(px, w, qx, y, qs, qs, 0xFFFFFFFF);
                for (int my = 0; my < q.size; ++my) {
                    for (int mx = 0; mx < q.size; ++mx) {
                        if (q.at(mx, my)) fill(px, w, qx + (mx + 4) * cell, y + (my + 4) * cell, cell, cell, 0xFF000000);
                    }
                }
                if (two) {
                    const int cap = 7 * unit;
                    text(px, w, slot + (across - textWidth(captions[k], cap)) / 2, y + side + cap + 3 * unit, captions[k],
                         cap, INK);
                }
            }
            y += side + caption + 4 * unit;
        }
    }
    for (size_t i = 0; i < lines.size(); ++i) {
        const int cap = fitted(lines[i], 7 * unit);
        y += cap + 5 * unit;
        if (y > h - pad - buttonRow) break;
        text(px, w, pad + (inner - textWidth(lines[i], cap)) / 2, y, lines[i], cap, i == 0 ? INK : DIM);
    }
    if (!buttons.empty()) {
        y += 8 * unit;
        const int n = static_cast<int>(buttons.size());
        const int gap = 6 * unit, bh = 18 * unit;
        const int bw = (inner - gap * (n - 1)) / n;
        for (int i = 0; i < n; ++i) {
            const int bx = pad + i * (bw + gap);
            fill(px, w, bx, y, bw, bh, i == 0 ? EDGE : 0xFF2A3446);
            const int cap = fitted(buttons[i], 7 * unit) ;
            const int fit = std::min(cap, bw);
            text(px, w, bx + (bw - textWidth(buttons[i], fit)) / 2, y + (bh + fit) / 2, buttons[i], fit,
                 i == 0 ? 0xFF10141C : INK);
            if (rects) rects->push_back(Rect{bx, y, bx + bw, y + bh});
        }
        y += bh;
    }
    return y + pad;
}

void badge(std::vector<uint32_t>& px, int w, int h, int unit, const std::string& line) {
    px.assign(static_cast<size_t>(w) * h, PANEL | 0xFF000000);   // solid: the title is under it
    const int border = unit > 1 ? unit : 1;
    fill(px, w, 0, 0, w, border, EDGE);
    fill(px, w, 0, h - border, w, border, EDGE);
    fill(px, w, 0, 0, border, h, EDGE);
    fill(px, w, w - border, 0, border, h, EDGE);
    const int inner = w - 8 * unit;
    int cap = h / 2;
    while (cap > 6 && textWidth(line, cap) > inner) --cap;
    text(px, w, (w - textWidth(line, cap)) / 2, (h + cap) / 2, line, cap, INK);
}

}   // namespace HostPhonesCard
