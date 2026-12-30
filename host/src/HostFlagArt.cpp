// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The large flags and state outlines (HostFlagArt.h). */

#include "HostFlagArt.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "HostInflate.h"
#include "HostPictureArt.h"

namespace {

using HostFlagArt::Flag;
using HostFlagArt::Kind;

uint32_t u16(const uint8_t* p) { return p[0] | static_cast<uint32_t>(p[1]) << 8; }
uint32_t u32(const uint8_t* p) { return u16(p) | u16(p + 2) << 16; }

const HostPictureArt::Shape* outline(const char* code) {
    for (int i = 0; i < STATE_SHAPES_COUNT; ++i) {
        if (std::memcmp(STATE_SHAPE_CODES + i * 2, code, 2) == 0) return &STATE_SHAPES[i];
    }
    return nullptr;
}

uint32_t mix(uint32_t over, uint32_t under, uint32_t a) {
    uint32_t out = 0;
    for (int s = 0; s <= 16; s += 8) {
        const uint32_t o = over >> s & 255u, u = under >> s & 255u;
        out |= ((o * a + u * (255u - a) + 127u) / 255u) << s;
    }
    return out;
}

/* Which of `from` pixels each of `to` is made of, and how much of each
 * (their shares add up to ONE): the area it covers when the picture is made
 * smaller, a straight line between the two nearest when it is made larger. */
constexpr int ONE = 4096;
struct Taps {
    struct Tap {
        int first, count;
        size_t share;
    };
    std::vector<Tap> taps;
    std::vector<int> shares;
    int most = 0;

    Taps(int from, int to) {
        const double k = static_cast<double>(from) / to;
        for (int i = 0; i < to; ++i) {
            const double lo = k > 1.0 ? i * k : (i + 0.5) * k - 1.0;
            const double hi = k > 1.0 ? lo + k : lo + 2.0;
            const int first = std::max(0, static_cast<int>(std::floor(lo + 1e-9)));
            const int end = std::min(from, static_cast<int>(std::ceil(hi - 1e-9)));
            std::vector<double> part;
            double sum = 0.0;
            for (int s = first; s < end; ++s) {
                const double p = k > 1.0 ? std::min(hi, s + 1.0) - std::max(lo, static_cast<double>(s))
                                         : 1.0 - std::fabs(s + 0.5 - (lo + 1.0));
                part.push_back(std::max(0.0, p));
                sum += part.back();
            }
            const size_t at = shares.size();
            int left = ONE;
            size_t big = 0;
            for (size_t j = 0; j < part.size(); ++j) {
                const int share = static_cast<int>(std::lround(part[j] / sum * ONE));
                shares.push_back(share);
                left -= share;
                if (part[j] > part[big]) big = j;
            }
            shares[at + big] += left;
            taps.push_back({first, end - first, at});
            most = std::max(most, end - first);
        }
    }
};

bool drawFlag(const Flag& flag, int w, int h, uint32_t ground, uint32_t* out) {
    std::vector<uint8_t> pixels(static_cast<size_t>(flag.w) * flag.h);
    if (!HostInflate::inflate(flag.packed, flag.size, pixels.data(), pixels.size())) return false;
    /* On its ground from the start, so only plain colours are mixed below. */
    uint32_t colours[256] = {};
    for (uint32_t i = 0; i < flag.count; ++i) {
        const uint8_t* c = flag.colours + i * 4;
        colours[i] = mix(static_cast<uint32_t>(c[0]) << 16 | static_cast<uint32_t>(c[1]) << 8 | c[2], ground, c[3]);
    }

    /* Many rows of a flag are the row above again. Each is known by the first
     * of its kind, and nothing is worked out twice for them. */
    std::vector<int> like(flag.h, 0);
    const uint8_t* px = pixels.data();
    for (int y = 1; y < flag.h; ++y) {
        like[y] = std::memcmp(px + static_cast<size_t>(y) * flag.w, px + static_cast<size_t>(y - 1) * flag.w,
                              flag.w) == 0 ? like[y - 1] : y;
    }

    const Taps across(flag.w, w), down(flag.h, h);
    struct Row {
        int of = -1;
        std::vector<uint16_t> rgb;   // sixteen times the colour
    };
    std::vector<Row> rows(static_cast<size_t>(down.most) + 1);
    auto wide = [&](int source, int first) -> const uint16_t* {
        Row* use = nullptr;
        for (Row& r : rows) {
            if (r.of == source) return r.rgb.data();
            if (r.of < like[first]) use = &r;   // the picture has gone past it
        }
        if (use == nullptr) use = &rows[0];
        use->of = source;
        use->rgb.resize(static_cast<size_t>(w) * 3);
        const uint8_t* line = px + static_cast<size_t>(source) * flag.w;
        for (int x = 0; x < w; ++x) {
            const Taps::Tap& t = across.taps[x];
            const int* share = &across.shares[t.share];
            uint32_t r = 0, g = 0, b = 0;
            for (int i = 0; i < t.count; ++i) {
                const uint32_t c = colours[line[t.first + i]];
                r += (c >> 16) * share[i];
                g += (c >> 8 & 255u) * share[i];
                b += (c & 255u) * share[i];
            }
            uint16_t* o = &use->rgb[static_cast<size_t>(x) * 3];
            o[0] = static_cast<uint16_t>(r >> 8);
            o[1] = static_cast<uint16_t>(g >> 8);
            o[2] = static_cast<uint16_t>(b >> 8);
        }
        return use->rgb.data();
    };

    std::vector<uint32_t> sum(static_cast<size_t>(w) * 3);
    int before = -1;   // the one kind of row the last was made of, if it was
    for (int y = 0; y < h; ++y, out += w) {
        const Taps::Tap& t = down.taps[y];
        const int kind = like[t.first] == like[t.first + t.count - 1] ? like[t.first] : -1;
        if (kind < 0 || kind != before) {
            std::fill(sum.begin(), sum.end(), 1u << 15);
            for (int i = 0; i < t.count;) {
                const int source = like[t.first + i];
                uint32_t share = 0;
                for (; i < t.count && like[t.first + i] == source; ++i) share += down.shares[t.share + i];
                const uint16_t* line = wide(source, t.first);
                for (size_t k = 0; k < sum.size(); ++k) sum[k] += line[k] * share;
            }
            for (int x = 0; x < w; ++x) {
                const uint32_t* s = &sum[static_cast<size_t>(x) * 3];
                out[x] = (s[0] >> 16) << 16 | (s[1] >> 16) << 8 | s[2] >> 16;
            }
            before = kind;
        } else {
            std::copy(out - w, out, out);
        }
    }
    return true;
}

void drawOutline(const HostPictureArt::Shape& s, int w, int h, uint32_t ground, uint32_t ink, uint32_t* out) {
    const std::vector<float> cover =
        HostPictureArt::fill(s, w * static_cast<float>(HostPictureArt::UNIT) / s.unitsW,
                             h * static_cast<float>(HostPictureArt::UNIT) / s.unitsH, 0.0f, 0.0f, w, h);
    uint32_t shades[17];   // fill() counts sixteenths
    for (uint32_t i = 0; i <= 16; ++i) shades[i] = mix(ink, ground, (i * 255u + 8u) / 16u);
    for (size_t i = 0; i < cover.size(); ++i) out[i] = shades[static_cast<int>(cover[i] * 16.0f + 0.5f)];
}

/* The one picture kept. */
struct Last {
    Kind kind = HostFlagArt::COUNTRY_FLAG;
    char code[2] = {0, 0};
    int w = 0, h = 0;
    uint32_t ground = 0, ink = 0;
    std::vector<uint32_t> px;
};

}   // namespace

bool HostFlagArt::find(const uint8_t* f, size_t size, Kind kind, const char* code, Flag& out) {
    constexpr size_t HEAD = 16, ENTRY = 12;
    if (size < HEAD || std::memcmp(f, "BFLG", 4) != 0) return false;
    const uint32_t total = u32(f + 4), flags = u16(f + 8), w = u16(f + 10), h = u16(f + 12);
    const size_t index = HEAD + u16(f + 14);
    if (total > size || w == 0 || h == 0 || w > 4096 || h > 4096) return false;
    if (index + flags * ENTRY > total) return false;
    const uint8_t* entry = f + index;
    for (uint32_t i = 0; i < flags; ++i, entry += ENTRY) {
        if (entry[0] != kind || entry[1] != code[0] || entry[2] != code[1]) continue;
        const uint32_t at = u32(entry + 4), packed = u32(entry + 8), count = entry[3] + 1u;
        if (at > total || packed > total - at || count * 4 > total - at - packed) return false;
        out.colours = f + at;
        out.count = count;
        out.packed = f + at + count * 4;
        out.size = packed;
        out.w = static_cast<int>(w);
        out.h = static_cast<int>(h);
        return true;
    }
    return false;
}

bool HostFlagArt::newer(Kind kind, const char* code) {
    return kind == STATE_FLAG && code != nullptr && (std::memcmp(code, "MN", 3) == 0 || std::memcmp(code, "UT", 3) == 0);
}

bool HostFlagArt::fit(Kind kind, const char* code, int boxW, int boxH, int& w, int& h) {
    if (code == nullptr || std::strlen(code) != 2 || boxW <= 0 || boxH <= 0) return false;
    double wide = 0, tall = 0;
    if (kind == STATE_MAP) {
        const HostPictureArt::Shape* s = outline(code);
        if (s == nullptr) return false;
        wide = s->unitsW;
        tall = s->unitsH;
    } else {
        Flag flag;
        if (!find(brainoFlagsFile, brainoFlagsSize, kind, code, flag)) return false;
        wide = flag.w;
        tall = flag.h;
    }
    const double k = std::min(boxW / wide, boxH / tall);
    w = std::max(1, std::min(boxW, static_cast<int>(std::lround(wide * k))));
    h = std::max(1, std::min(boxH, static_cast<int>(std::lround(tall * k))));
    return true;
}

bool HostFlagArt::draw(Kind kind, const char* code, int w, int h, uint32_t ground, uint32_t ink,
                       const std::function<void(int, const uint32_t*)>& row) {
    int fw = 0, fh = 0;
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || !fit(kind, code, w, h, fw, fh)) return false;
    ground &= 0xFFFFFFu;
    ink = kind == STATE_MAP ? ink & 0xFFFFFFu : 0;
    static Last last;
    if (last.px.empty() || last.kind != kind || std::memcmp(last.code, code, 2) != 0 || last.w != w ||
        last.h != h || last.ground != ground || last.ink != ink) {
        last.px.assign(static_cast<size_t>(w) * h, ground);
        if (kind == STATE_MAP) {
            drawOutline(*outline(code), w, h, ground, ink, last.px.data());
        } else {
            Flag flag;
            if (!find(brainoFlagsFile, brainoFlagsSize, kind, code, flag) ||
                !drawFlag(flag, w, h, ground, last.px.data())) {
                last.px.clear();
                return false;
            }
        }
        last.kind = kind;
        std::memcpy(last.code, code, 2);
        last.w = w;
        last.h = h;
        last.ground = ground;
        last.ink = ink;
    }
    for (int y = 0; y < h; ++y) row(y, &last.px[static_cast<size_t>(y) * w]);
    if (w > KEPT / h) std::vector<uint32_t>().swap(last.px);
    return true;
}
