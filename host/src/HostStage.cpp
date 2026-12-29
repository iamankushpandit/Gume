// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostStage.h. */
#include "HostStage.h"

#include "HostTextRun.h"

#include <algorithm>
#include <cmath>

namespace HostStage {

uint32_t seatColour(int seat) {
    static const uint32_t COLOURS[] = {0xFFE8563F, 0xFF3A8FE8, 0xFFF5B82E, 0xFF3CC46A,
                                       0xFFB062E0, 0xFFF07FB4, 0xFF35C9C9, 0xFFF08A2E};
    return COLOURS[(seat < 0 ? 0 : seat) % 8];
}

void Canvas::resize(int realW, int realH, int unit) {
    w_ = realW;
    h_ = realH;
    unit_ = unit < 1 ? 1 : unit;
    px_.assign(static_cast<size_t>(w_) * h_, GROUND);
}

void Canvas::clear(uint32_t c) { std::fill(px_.begin(), px_.end(), c); }

void Canvas::blend(int x, int y, uint32_t c, int a) {
    if (x < 0 || y < 0 || x >= w_ || y >= h_ || a <= 0) return;
    uint32_t& d = px_[static_cast<size_t>(y) * w_ + x];
    if (a >= 255) {
        d = c | 0xFF000000u;
        return;
    }
    uint32_t out = 0xFF000000u;
    for (int sh = 0; sh < 24; sh += 8) {
        const uint32_t s = c >> sh & 0xFF, b = d >> sh & 0xFF;
        out |= ((s * a + b * (255 - a)) / 255) << sh;
    }
    d = out;
}

void Canvas::rect(float x, float y, float w, float h, uint32_t c) {
    const int x0 = std::max(0, static_cast<int>(std::lround(x * unit_)));
    const int y0 = std::max(0, static_cast<int>(std::lround(y * unit_)));
    const int x1 = std::min(w_, static_cast<int>(std::lround((x + w) * unit_)));
    const int y1 = std::min(h_, static_cast<int>(std::lround((y + h) * unit_)));
    for (int j = y0; j < y1; ++j) {
        uint32_t* row = &px_[static_cast<size_t>(j) * w_];
        for (int i = x0; i < x1; ++i) row[i] = c | 0xFF000000u;
    }
}

void Canvas::roundRect(float x, float y, float w, float h, float r, uint32_t c) {
    r = std::min(r, std::min(w, h) / 2);
    const float R = r * unit_;
    const float X0 = x * unit_, Y0 = y * unit_, X1 = (x + w) * unit_, Y1 = (y + h) * unit_;
    const int y0 = std::max(0, static_cast<int>(std::floor(Y0))), y1 = std::min(h_, static_cast<int>(std::ceil(Y1)));
    const int x0 = std::max(0, static_cast<int>(std::floor(X0))), x1 = std::min(w_, static_cast<int>(std::ceil(X1)));
    for (int j = y0; j < y1; ++j) {
        const float py = j + 0.5f;
        for (int i = x0; i < x1; ++i) {
            const float px = i + 0.5f;
            const float cx = std::clamp(px, X0 + R, X1 - R), cy = std::clamp(py, Y0 + R, Y1 - R);
            const float d = std::hypot(px - cx, py - cy) - R;
            const float edge = std::min({px - X0, X1 - px, py - Y0, Y1 - py});
            const float cover = std::min(std::clamp(0.5f - d, 0.f, 1.f), std::clamp(edge + 0.5f, 0.f, 1.f));
            blend(i, j, c, static_cast<int>(cover * 255));
        }
    }
}

void Canvas::disc(float cx, float cy, float r, uint32_t c) {
    const float X = cx * unit_, Y = cy * unit_, R = r * unit_;
    const int y0 = std::max(0, static_cast<int>(Y - R - 1)), y1 = std::min(h_, static_cast<int>(Y + R + 2));
    const int x0 = std::max(0, static_cast<int>(X - R - 1)), x1 = std::min(w_, static_cast<int>(X + R + 2));
    for (int j = y0; j < y1; ++j) {
        for (int i = x0; i < x1; ++i) {
            const float d = std::hypot(i + 0.5f - X, j + 0.5f - Y);
            blend(i, j, c, static_cast<int>(std::clamp(R - d + 0.5f, 0.f, 1.f) * 255));
        }
    }
}

void Canvas::ring(float cx, float cy, float r, float thick, uint32_t c) {
    const float X = cx * unit_, Y = cy * unit_, R = r * unit_, T = thick * unit_ / 2;
    const int y0 = std::max(0, static_cast<int>(Y - R - T - 1)), y1 = std::min(h_, static_cast<int>(Y + R + T + 2));
    const int x0 = std::max(0, static_cast<int>(X - R - T - 1)), x1 = std::min(w_, static_cast<int>(X + R + T + 2));
    for (int j = y0; j < y1; ++j) {
        for (int i = x0; i < x1; ++i) {
            const float d = std::fabs(std::hypot(i + 0.5f - X, j + 0.5f - Y) - R);
            blend(i, j, c, static_cast<int>(std::clamp(T - d + 0.5f, 0.f, 1.f) * 255));
        }
    }
}

void Canvas::arc(float cx, float cy, float r, float thick, float share, uint32_t c) {
    if (share <= 0) return;
    const float PI2 = 6.2831853f, sweep = std::min(share, 1.f) * PI2;
    const float X = cx * unit_, Y = cy * unit_, R = r * unit_, T = thick * unit_ / 2;
    const float ex = X + R * std::sin(sweep), ey = Y - R * std::cos(sweep);
    const int y0 = std::max(0, static_cast<int>(Y - R - T - 1)), y1 = std::min(h_, static_cast<int>(Y + R + T + 2));
    const int x0 = std::max(0, static_cast<int>(X - R - T - 1)), x1 = std::min(w_, static_cast<int>(X + R + T + 2));
    for (int j = y0; j < y1; ++j) {
        for (int i = x0; i < x1; ++i) {
            const float dx = i + 0.5f - X, dy = j + 0.5f - Y;
            float d = std::fabs(std::hypot(dx, dy) - R);
            if (d > T + 1) continue;
            float a = std::atan2(dx, -dy);
            if (a < 0) a += PI2;
            if (a > sweep) d = std::min(std::hypot(dx, dy + R), std::hypot(i + 0.5f - ex, j + 0.5f - ey));
            blend(i, j, c, static_cast<int>(std::clamp(T - d + 0.5f, 0.f, 1.f) * 255));
        }
    }
}

void Canvas::line(float ax, float ay, float bx, float by, float thick, uint32_t c) {
    const float X0 = ax * unit_, Y0 = ay * unit_, X1 = bx * unit_, Y1 = by * unit_, T = thick * unit_ / 2;
    const int y0 = std::max(0, static_cast<int>(std::min(Y0, Y1) - T - 1));
    const int y1 = std::min(h_, static_cast<int>(std::max(Y0, Y1) + T + 2));
    const int x0 = std::max(0, static_cast<int>(std::min(X0, X1) - T - 1));
    const int x1 = std::min(w_, static_cast<int>(std::max(X0, X1) + T + 2));
    const float dx = X1 - X0, dy = Y1 - Y0, len2 = dx * dx + dy * dy;
    for (int j = y0; j < y1; ++j) {
        for (int i = x0; i < x1; ++i) {
            const float px = i + 0.5f - X0, py = j + 0.5f - Y0;
            const float t = len2 > 0 ? std::clamp((px * dx + py * dy) / len2, 0.f, 1.f) : 0.f;
            const float d = std::hypot(px - t * dx, py - t * dy);
            blend(i, j, c, static_cast<int>(std::clamp(T - d + 0.5f, 0.f, 1.f) * 255));
        }
    }
}

void Canvas::polygon(const float* xy, int points, uint32_t c) {
    if (points < 3) return;
    float minY = 1e9f, maxY = -1e9f, minX = 1e9f, maxX = -1e9f;
    for (int k = 0; k < points; ++k) {
        minX = std::min(minX, xy[2 * k] * unit_);
        maxX = std::max(maxX, xy[2 * k] * unit_);
        minY = std::min(minY, xy[2 * k + 1] * unit_);
        maxY = std::max(maxY, xy[2 * k + 1] * unit_);
    }
    const int y0 = std::max(0, static_cast<int>(std::floor(minY)));
    const int y1 = std::min(h_ - 1, static_cast<int>(std::ceil(maxY)));
    const int i0 = std::max(0, static_cast<int>(std::floor(minX)));
    const int i1 = std::min(w_ - 1, static_cast<int>(std::ceil(maxX)));
    if (i1 < i0) return;
    std::vector<float> xs, cover(static_cast<size_t>(i1 - i0 + 1));
    for (int j = y0; j <= y1; ++j) {
        std::fill(cover.begin(), cover.end(), 0.f);
        /* Four rows a pixel, each adding a quarter of what it covers; the
         * pixel is blended once, with the sum. */
        for (int sub = 0; sub < 4; ++sub) {
            const float sy = j + (sub + 0.5f) / 4;
            xs.clear();
            for (int k = 0; k < points; ++k) {
                const int n = (k + 1) % points;
                const float ya = xy[2 * k + 1] * unit_, yb = xy[2 * n + 1] * unit_;
                if ((ya <= sy) == (yb <= sy)) continue;
                const float xa = xy[2 * k] * unit_, xb = xy[2 * n] * unit_;
                xs.push_back(xa + (sy - ya) * (xb - xa) / (yb - ya));
            }
            std::sort(xs.begin(), xs.end());
            for (size_t k = 0; k + 1 < xs.size(); k += 2) {
                const float a = std::max(xs[k], static_cast<float>(i0)), b = std::min(xs[k + 1], i1 + 1.f);
                for (int i = static_cast<int>(std::floor(a)); i < b && i <= i1; ++i) {
                    const float part = std::min(b, i + 1.f) - std::max(a, static_cast<float>(i));
                    if (part > 0) cover[i - i0] += part / 4;
                }
            }
        }
        for (int i = i0; i <= i1; ++i) {
            const float f = cover[i - i0];
            if (f > 0) blend(i, j, c, static_cast<int>(std::min(f, 1.f) * 255 + 0.5f));
        }
    }
}

void Canvas::outline(const float* xy, int points, float thick, uint32_t c) {
    for (int k = 0; k < points; ++k) {
        const int n = (k + 1) % points;
        line(xy[2 * k], xy[2 * k + 1], xy[2 * n], xy[2 * n + 1], thick, c);
    }
}

int Canvas::capPx(float cap) const { return std::max(4, static_cast<int>(std::lround(cap * unit_))); }

float Canvas::textWidth(const std::string& s, float cap) const {
    return static_cast<float>(HostTextRun::width(s.c_str(), capPx(cap))) / unit_;
}

float Canvas::text(float x, float y, const std::string& s, float cap, uint32_t c, Align align, float maxW) {
    float width = textWidth(s, cap);
    while (maxW > 0 && width > maxW && cap > 3) {
        cap *= 0.92f;
        width = textWidth(s, cap);
    }
    if (align == Align::Centre) x -= width / 2;
    if (align == Align::Right) x -= width;
    const int pen = static_cast<int>(std::lround(x * unit_));
    const int base = static_cast<int>(std::lround(y * unit_));
    HostTextRun::walk(s.c_str(), capPx(cap), [&](const HostText::Glyph& g, int gx, int gy) {
        for (int j = 0; j < g.h; ++j) {
            for (int i = 0; i < g.w; ++i) {
                blend(pen + gx + g.xoff + i, base + gy + g.yoff + j, c, g.alpha[j * g.w + i]);
            }
        }
    });
    return width;
}

/* The least a line may stand below the last, in capitals, for the two never
 * to touch: an accent over a capital and a comma or cedilla under the line
 * above it, or Hindi's marks, which reach 1.3 above and 0.6 below
 * (party_stage_test's lineGaps() measures both). */
static float closestLines(const std::string& s) {
    for (const char* p = s.c_str(); *p != '\0';) {
        if (HostTextRun::hindiShape(LangText::next(p))) return 1.95f;
    }
    return 1.7f;
}

Paragraph Canvas::fit(const std::string& s, float maxW, float cap, float lead, int maxLines) const {
    Paragraph p;
    const float deep = (maxLines - 1) * lead, closest = closestLines(s);
    for (float k = 1;; k *= 0.96f) {
        p.lines = wrap(s, maxW, cap * k);
        p.cap = cap * k;
        /* From the capital as it is drawn, which is a whole number of pixels. */
        const float apart = closest * std::max(p.cap, static_cast<float>(capPx(p.cap)) / unit_);
        /* Hindi stands further apart than a caller asks, if it asks too little. */
        p.lead = closest > 1.9f ? std::max(lead * k, apart) : lead * k;
        /* Lines a little closer before letters any smaller. */
        if (maxLines > 0 && p.depth() > deep) {
            p.lead = std::max(std::min(p.lead, apart), deep / (p.lines.size() - 1));
        }
        /* A size too small for capPx() to tell apart is the end of it. */
        if (maxLines <= 0 || p.depth() <= deep + 0.01f || p.cap * unit_ < 4) return p;
    }
}

std::vector<std::string> Canvas::wrap(const std::string& s, float maxW, float cap) const {
    std::vector<std::string> lines;
    std::string line, word;
    auto flush = [&]() {
        if (!line.empty()) lines.push_back(line);
        line.clear();
    };
    for (size_t i = 0; i <= s.size(); ++i) {
        const bool end = i == s.size() || s[i] == ' ' || s[i] == '\n';
        if (!end) {
            word += s[i];
            continue;
        }
        if (!word.empty()) {
            const std::string tryLine = line.empty() ? word : line + " " + word;
            if (!line.empty() && textWidth(tryLine, cap) > maxW) {
                flush();
                line = word;
            } else {
                line = tryLine;
            }
            word.clear();
        }
        if (i < s.size() && s[i] == '\n') flush();
    }
    flush();
    return lines;
}

Paragraph Canvas::paragraph(float x, float y, float maxW, const std::string& s, float cap, float lead, uint32_t c,
                            Align align, int maxLines) {
    const Paragraph p = fit(s, maxW, cap, lead, maxLines);
    const float at = align == Align::Centre ? x + maxW / 2 : align == Align::Right ? x + maxW : x;
    for (size_t i = 0; i < p.lines.size(); ++i) text(at, y + i * p.lead, p.lines[i], p.cap, c, align, maxW);
    return p;
}

void Canvas::button(float x, float y, float w, float h, const std::string& label, bool primary) {
    roundRect(x, y, w, h, h / 4, primary ? ACCENT : CARD);
    const float cap = std::min(h * 0.4f, 10.f);
    text(x + w / 2, y + h / 2 + cap / 2, label, cap, primary ? GROUND : INK, Align::Centre, w - h / 2);
}

void Canvas::qr(float x, float y, float side, int modules, const uint8_t* dark) {
    rect(x, y, side, side, 0xFFFFFFFF);
    const int total = modules + 8;   // four modules of quiet zone each side
    const int S = static_cast<int>(side * unit_);
    const int X = static_cast<int>(x * unit_), Y = static_cast<int>(y * unit_);
    for (int my = 0; my < modules; ++my) {
        for (int mx = 0; mx < modules; ++mx) {
            if (!dark[my * modules + mx]) continue;
            const int i0 = X + (mx + 4) * S / total, i1 = X + (mx + 5) * S / total;
            const int j0 = Y + (my + 4) * S / total, j1 = Y + (my + 5) * S / total;
            for (int j = std::max(0, j0); j < std::min(h_, j1); ++j) {
                for (int i = std::max(0, i0); i < std::min(w_, i1); ++i) px_[static_cast<size_t>(j) * w_ + i] = 0xFF000000u;
            }
        }
    }
}

}   // namespace HostStage
