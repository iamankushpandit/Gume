// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/*
 * QR code, written from ISO/IEC 18004: function patterns, Reed-Solomon over
 * GF(256) with the polynomial 0x11D, interleaved blocks, the zig-zag
 * placement, the eight masks and their penalty, BCH-coded format and version
 * information. See HostQr.h for what it is for.
 */
#include "HostQr.h"

#include <cstring>

namespace HostQr {
namespace {

constexpr int MAX_VERSION = 10;
/* Level M, versions 1..10: error correction codewords per block, and blocks. */
constexpr int ECC_PER_BLOCK[MAX_VERSION + 1] = {0, 10, 16, 26, 18, 24, 16, 18, 22, 22, 26};
constexpr int BLOCKS[MAX_VERSION + 1] = {0, 1, 1, 1, 2, 2, 4, 4, 4, 5, 5};
constexpr int FORMAT_LEVEL_M = 0;   // the two level bits of the format word: M is 00

int rawModules(int ver) {
    int r = (16 * ver + 128) * ver + 64;
    if (ver >= 2) {
        const int align = ver / 7 + 2;
        r -= (25 * align - 10) * align - 55;
        if (ver >= 7) r -= 36;
    }
    return r;
}
int dataCodewords(int ver) { return rawModules(ver) / 8 - ECC_PER_BLOCK[ver] * BLOCKS[ver]; }

uint8_t gfMul(uint8_t a, uint8_t b) {
    int z = 0;
    for (int i = 7; i >= 0; --i) {
        z = (z << 1) ^ ((z >> 7) * 0x11D);
        z ^= ((b >> i) & 1) * a;
    }
    return static_cast<uint8_t>(z);
}

/* Generator polynomial of `degree`, highest term implied, as coefficients. */
std::vector<uint8_t> rsDivisor(int degree) {
    std::vector<uint8_t> r(degree, 0);
    r[degree - 1] = 1;
    uint8_t root = 1;
    for (int i = 0; i < degree; ++i) {
        for (int j = 0; j < degree; ++j) {
            r[j] = gfMul(r[j], root);
            if (j + 1 < degree) r[j] ^= r[j + 1];
        }
        root = gfMul(root, 0x02);
    }
    return r;
}

std::vector<uint8_t> rsRemainder(const std::vector<uint8_t>& data, const std::vector<uint8_t>& div) {
    std::vector<uint8_t> r(div.size(), 0);
    for (uint8_t b : data) {
        const uint8_t factor = b ^ r[0];
        r.erase(r.begin());
        r.push_back(0);
        for (size_t i = 0; i < r.size(); ++i) r[i] ^= gfMul(div[i], factor);
    }
    return r;
}

struct Grid {
    int size;
    std::vector<uint8_t> dark, fixed;
    explicit Grid(int s) : size(s), dark(s * s, 0), fixed(s * s, 0) {}
    void set(int x, int y, bool d) {
        if (x < 0 || y < 0 || x >= size || y >= size) return;
        dark[y * size + x] = d ? 1 : 0;
        fixed[y * size + x] = 1;
    }
    bool get(int x, int y) const { return dark[y * size + x] != 0; }
};

void finder(Grid& g, int cx, int cy) {
    for (int dy = -4; dy <= 4; ++dy) {
        for (int dx = -4; dx <= 4; ++dx) {
            const int d = dx < 0 ? -dx : dx, e = dy < 0 ? -dy : dy;
            const int m = d > e ? d : e;
            g.set(cx + dx, cy + dy, m != 2 && m != 4);
        }
    }
}

void alignment(Grid& g, int cx, int cy) {
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const int d = dx < 0 ? -dx : dx, e = dy < 0 ? -dy : dy;
            g.set(cx + dx, cy + dy, (d > e ? d : e) != 1);
        }
    }
}

std::vector<int> alignmentPositions(int ver) {
    if (ver == 1) return {};
    const int n = ver / 7 + 2;
    const int size = ver * 4 + 17;
    const int step = (ver * 4 + n * 2 + 1) / (n * 2 - 2) * 2;
    std::vector<int> r(n);
    r[0] = 6;
    for (int i = n - 1, pos = size - 7; i >= 1; --i, pos -= step) r[i] = pos;
    return r;
}

void formatBits(Grid& g, int mask) {
    const int data = FORMAT_LEVEL_M << 3 | mask;
    int rem = data;
    for (int i = 0; i < 10; ++i) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    const int bits = (data << 10 | rem) ^ 0x5412;
    auto bit = [&](int i) { return ((bits >> i) & 1) != 0; };
    for (int i = 0; i <= 5; ++i) g.set(8, i, bit(i));
    g.set(8, 7, bit(6));
    g.set(8, 8, bit(7));
    g.set(7, 8, bit(8));
    for (int i = 9; i < 15; ++i) g.set(14 - i, 8, bit(i));
    for (int i = 0; i < 8; ++i) g.set(g.size - 1 - i, 8, bit(i));
    for (int i = 8; i < 15; ++i) g.set(8, g.size - 15 + i, bit(i));
    g.set(8, g.size - 8, true);   // the dark module
}

void versionBits(Grid& g, int ver) {
    if (ver < 7) return;
    int rem = ver;
    for (int i = 0; i < 12; ++i) rem = (rem << 1) ^ ((rem >> 11) * 0x1F25);
    const long bits = static_cast<long>(ver) << 12 | rem;
    for (int i = 0; i < 18; ++i) {
        const bool b = ((bits >> i) & 1) != 0;
        const int a = g.size - 11 + i % 3, c = i / 3;
        g.set(a, c, b);
        g.set(c, a, b);
    }
}

void functionPatterns(Grid& g, int ver) {
    for (int i = 0; i < g.size; ++i) {
        g.set(6, i, i % 2 == 0);
        g.set(i, 6, i % 2 == 0);
    }
    finder(g, 3, 3);
    finder(g, g.size - 4, 3);
    finder(g, 3, g.size - 4);
    const std::vector<int> pos = alignmentPositions(ver);
    const int n = static_cast<int>(pos.size());
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if ((i == 0 && j == 0) || (i == 0 && j == n - 1) || (i == n - 1 && j == 0)) continue;
            alignment(g, pos[i], pos[j]);
        }
    }
    formatBits(g, 0);   // reserves the cells; written again once the mask is chosen
    versionBits(g, ver);
}

void placeData(Grid& g, const std::vector<uint8_t>& codewords) {
    size_t bit = 0;
    const size_t total = codewords.size() * 8;
    for (int right = g.size - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;
        for (int v = 0; v < g.size; ++v) {
            for (int j = 0; j < 2; ++j) {
                const int x = right - j;
                const bool upward = ((right + 1) & 2) == 0;
                const int y = upward ? g.size - 1 - v : v;
                if (g.fixed[y * g.size + x]) continue;
                if (bit < total) {
                    g.dark[y * g.size + x] = (codewords[bit >> 3] >> (7 - (bit & 7))) & 1;
                    ++bit;
                }
            }
        }
    }
}

bool maskAt(int mask, int x, int y) {
    switch (mask) {
        case 0: return (x + y) % 2 == 0;
        case 1: return y % 2 == 0;
        case 2: return x % 3 == 0;
        case 3: return (x + y) % 3 == 0;
        case 4: return (x / 3 + y / 2) % 2 == 0;
        case 5: return x * y % 2 + x * y % 3 == 0;
        case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
        default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
    }
}

void applyMask(Grid& g, int mask) {
    for (int y = 0; y < g.size; ++y) {
        for (int x = 0; x < g.size; ++x) {
            if (!g.fixed[y * g.size + x] && maskAt(mask, x, y)) g.dark[y * g.size + x] ^= 1;
        }
    }
}

/* The standard's four penalty rules. Lower is easier to read. */
long penalty(const Grid& g) {
    const int n = g.size;
    long score = 0;
    auto runs = [&](bool rows) {
        for (int a = 0; a < n; ++a) {
            int run = 0;
            bool colour = false;
            /* The 1:1:3:1:1 finder-like pattern with four light either side,
             * read straight off the line. */
            for (int b = 0; b < n; ++b) {
                const bool d = rows ? g.get(b, a) : g.get(a, b);
                if (b > 0 && d == colour) {
                    ++run;
                } else {
                    if (run >= 5) score += 3 + (run - 5);
                    colour = d;
                    run = 1;
                }
            }
            if (run >= 5) score += 3 + (run - 5);
            for (int b = 0; b + 10 < n + 4; ++b) {
                static const bool P[11] = {1, 0, 1, 1, 1, 0, 1, 0, 0, 0, 0};
                bool fwd = true, back = true;
                for (int k = 0; k < 11; ++k) {
                    const int i = b + k - 4;   // allow the quiet zone either side
                    const bool d = i < 0 || i >= n ? false : (rows ? g.get(i, a) : g.get(a, i));
                    if (d != P[k]) fwd = false;
                    if (d != P[10 - k]) back = false;
                }
                if (fwd) score += 40;
                if (back) score += 40;
            }
        }
    };
    runs(true);
    runs(false);
    for (int y = 0; y + 1 < n; ++y) {
        for (int x = 0; x + 1 < n; ++x) {
            const bool c = g.get(x, y);
            if (c == g.get(x + 1, y) && c == g.get(x, y + 1) && c == g.get(x + 1, y + 1)) score += 3;
        }
    }
    long dark = 0;
    for (uint8_t d : g.dark) dark += d;
    const long total = static_cast<long>(n) * n;
    const long k = ((dark * 20 - total * 10) < 0 ? -(dark * 20 - total * 10) : (dark * 20 - total * 10)) / total;
    score += k * 10;
    return score;
}

}   // namespace

Code encode(const uint8_t* data, int len) {
    Code out;
    int ver = 1;
    for (; ver <= MAX_VERSION; ++ver) {
        const int countBits = ver <= 9 ? 8 : 16;
        if (4 + countBits + 8 * len <= dataCodewords(ver) * 8) break;
    }
    if (ver > MAX_VERSION || len < 0) return out;

    /* The bit stream: mode, count, bytes, terminator, padding. */
    const int capacity = dataCodewords(ver);
    std::vector<uint8_t> bytes;
    uint32_t acc = 0;
    int accBits = 0;
    auto put = [&](uint32_t v, int bits) {
        for (int i = bits - 1; i >= 0; --i) {
            acc = acc << 1 | ((v >> i) & 1);
            if (++accBits == 8) {
                bytes.push_back(static_cast<uint8_t>(acc));
                acc = 0;
                accBits = 0;
            }
        }
    };
    put(0x4, 4);
    put(static_cast<uint32_t>(len), ver <= 9 ? 8 : 16);
    for (int i = 0; i < len; ++i) put(data[i], 8);
    const int used = static_cast<int>(bytes.size()) * 8 + accBits;
    const int term = capacity * 8 - used < 4 ? capacity * 8 - used : 4;
    put(0, term);
    if (accBits) put(0, 8 - accBits);
    for (uint8_t pad = 0xEC; static_cast<int>(bytes.size()) < capacity; pad ^= 0xEC ^ 0x11) bytes.push_back(pad);

    /* Blocks: the short ones first, each with its error correction, then
     * interleaved. */
    const int blocks = BLOCKS[ver], eccLen = ECC_PER_BLOCK[ver];
    const int rawCodewords = rawModules(ver) / 8;
    const int shortBlocks = blocks - rawCodewords % blocks;
    const int shortLen = rawCodewords / blocks;
    const std::vector<uint8_t> div = rsDivisor(eccLen);
    std::vector<std::vector<uint8_t>> dataBlocks, eccBlocks;
    for (int i = 0, k = 0; i < blocks; ++i) {
        const int dlen = shortLen - eccLen + (i < shortBlocks ? 0 : 1);
        std::vector<uint8_t> d(bytes.begin() + k, bytes.begin() + k + dlen);
        k += dlen;
        eccBlocks.push_back(rsRemainder(d, div));
        dataBlocks.push_back(d);
    }
    std::vector<uint8_t> codewords;
    for (int i = 0; i <= shortLen - eccLen; ++i) {
        for (int j = 0; j < blocks; ++j) {
            if (i < static_cast<int>(dataBlocks[j].size())) codewords.push_back(dataBlocks[j][i]);
        }
    }
    for (int i = 0; i < eccLen; ++i) {
        for (int j = 0; j < blocks; ++j) codewords.push_back(eccBlocks[j][i]);
    }

    Grid base(ver * 4 + 17);
    functionPatterns(base, ver);
    placeData(base, codewords);
    long best = -1;
    for (int mask = 0; mask < 8; ++mask) {
        Grid g = base;
        applyMask(g, mask);
        formatBits(g, mask);
        const long p = penalty(g);
        if (best < 0 || p < best) {
            best = p;
            out.size = g.size;
            out.dark = g.dark;
        }
    }
    return out;
}

Code encode(const char* text) {
    return encode(reinterpret_cast<const uint8_t*>(text), static_cast<int>(std::strlen(text)));
}

}   // namespace HostQr
