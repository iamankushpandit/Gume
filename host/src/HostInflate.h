// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

/* Unpacks a raw DEFLATE stream (RFC 1951), for the flags the build carries
 * (HostFlagArt.cpp). Written here rather than brought in: the files it reads
 * are this repository's own and small, and a library would be one more thing
 * in every image. Pure C++, and it trusts nothing it reads: every index into
 * the input and the output is checked before it is used, so a damaged stream
 * is refused, never followed. test/host/sharp_art_test.cpp holds it. */
namespace HostInflate {

class Reader {
public:
    Reader(const uint8_t* in, size_t size, uint8_t* out, size_t room)
        : in_(in), size_(size), out_(out), room_(room) {}

    /* True only if the stream ends properly and fills `room` exactly. */
    bool run() {
        bool last = false;
        while (!last) {
            last = bits(1) != 0;
            const uint32_t kind = bits(2);
            if (bad_) return false;
            if (kind == 0 ? !stored() : kind == 1 ? !fixedCodes() : kind == 2 ? !ownCodes() : true) return false;
        }
        return !bad_ && at_ == room_;
    }

private:
    static constexpr int MAX_BITS = 15;

    /* A Huffman code as how many codes each length has, and the symbols in
     * the order of their codes. */
    struct Code {
        uint16_t count[MAX_BITS + 1] = {};
        uint16_t symbol[288] = {};

        /* False if the lengths ask for more codes than there are. A code with
         * some left over is allowed: a flag of one repeated distance has one. */
        bool build(const uint8_t* lengths, int n) {
            for (uint16_t& c : count) c = 0;
            for (int i = 0; i < n; ++i) ++count[lengths[i]];
            count[0] = 0;
            int left = 1;
            uint16_t start[MAX_BITS + 2] = {};
            for (int len = 1; len <= MAX_BITS; ++len) {
                left = left * 2 - count[len];
                if (left < 0) return false;
                start[len + 1] = static_cast<uint16_t>(start[len] + count[len]);
            }
            for (int i = 0; i < n; ++i) {
                if (lengths[i] != 0) symbol[start[lengths[i]]++] = static_cast<uint16_t>(i);
            }
            return true;
        }
    };

    uint32_t bits(int n) {
        while (held_ < n) {
            if (pos_ >= size_) {
                bad_ = true;
                return 0;
            }
            hold_ |= static_cast<uint32_t>(in_[pos_++]) << held_;
            held_ += 8;
        }
        const uint32_t v = hold_ & ((1u << n) - 1u);
        hold_ >>= n;
        held_ -= n;
        return v;
    }

    int symbol(const Code& c) {
        int code = 0, first = 0, index = 0;
        for (int len = 1; len <= MAX_BITS; ++len) {
            code |= static_cast<int>(bits(1));
            if (bad_) return -1;
            const int here = c.count[len];
            if (code - here < first) return c.symbol[index + (code - first)];
            index += here;
            first = (first + here) << 1;
            code <<= 1;
        }
        return -1;
    }

    bool stored() {
        hold_ = 0;   // the rest of the byte the header ended in
        held_ = 0;
        if (size_ - pos_ < 4) return false;
        const uint32_t len = in_[pos_] | in_[pos_ + 1] << 8, check = in_[pos_ + 2] | in_[pos_ + 3] << 8;
        pos_ += 4;
        if (len != (~check & 0xFFFFu) || size_ - pos_ < len || room_ - at_ < len) return false;
        for (uint32_t i = 0; i < len; ++i) out_[at_++] = in_[pos_++];
        return true;
    }

    bool fixedCodes() {
        uint8_t lengths[288 + 30];
        for (int i = 0; i < 288; ++i) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        for (int i = 0; i < 30; ++i) lengths[288 + i] = 5;
        return literals_.build(lengths, 288) && distances_.build(lengths + 288, 30) && body();
    }

    bool ownCodes() {
        static const uint8_t ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        const int nLit = static_cast<int>(bits(5)) + 257, nDist = static_cast<int>(bits(5)) + 1;
        const int nCode = static_cast<int>(bits(4)) + 4;
        if (bad_ || nLit > 286 || nDist > 30) return false;
        uint8_t lengths[286 + 30] = {};
        for (int i = 0; i < nCode; ++i) lengths[ORDER[i]] = static_cast<uint8_t>(bits(3));
        if (bad_ || !literals_.build(lengths, 19)) return false;
        const Code lengthCode = literals_;
        for (uint8_t& l : lengths) l = 0;
        for (int i = 0; i < nLit + nDist;) {
            const int s = symbol(lengthCode);
            if (s < 0) return false;
            if (s < 16) {
                lengths[i++] = static_cast<uint8_t>(s);
                continue;
            }
            uint8_t value = 0;
            int times = 0;
            if (s == 16) {
                if (i == 0) return false;
                value = lengths[i - 1];
                times = 3 + static_cast<int>(bits(2));
            } else {
                times = s == 17 ? 3 + static_cast<int>(bits(3)) : 11 + static_cast<int>(bits(7));
            }
            if (bad_ || i + times > nLit + nDist) return false;
            while (times-- > 0) lengths[i++] = value;
        }
        return lengths[256] != 0 && literals_.build(lengths, nLit) && distances_.build(lengths + nLit, nDist) &&
               body();
    }

    bool body() {
        static const uint16_t LEN[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                         31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static const uint8_t LEN_MORE[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                             2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        static const uint16_t DIST[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,
                                          33,  49,  65,  97,  129, 193,  257,  385,  513,  769,
                                          1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
        static const uint8_t DIST_MORE[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                              6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        for (;;) {
            int s = symbol(literals_);
            if (s < 0) return false;
            if (s == 256) return true;
            if (s < 256) {
                if (at_ >= room_) return false;
                out_[at_++] = static_cast<uint8_t>(s);
                continue;
            }
            s -= 257;
            if (s >= 29) return false;
            size_t len = LEN[s] + bits(LEN_MORE[s]);
            const int d = symbol(distances_);
            if (d < 0 || d >= 30) return false;
            const size_t back = DIST[d] + bits(DIST_MORE[d]);
            if (bad_ || back > at_ || len > room_ - at_) return false;
            for (; len > 0; --len, ++at_) out_[at_] = out_[at_ - back];
        }
    }

    const uint8_t* in_;
    size_t size_, pos_ = 0;
    uint8_t* out_;
    size_t room_, at_ = 0;
    uint32_t hold_ = 0;
    int held_ = 0;
    bool bad_ = false;
    Code literals_, distances_;
};

inline bool inflate(const uint8_t* in, size_t size, uint8_t* out, size_t room) {
    return Reader(in, size, out, room).run();
}

}   // namespace HostInflate
