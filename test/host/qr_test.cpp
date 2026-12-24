// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of host/src/HostQr: party mode's QR codes. Run by CI through
// tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I host/src test/host/qr_test.cpp host/src/HostQr.cpp -o qr_test && ./qr_test
//
// It checks the structure a reader relies on: the size for each version, the
// three finder patterns, the timing lines, the dark module, and that the
// format word decodes to level M with a valid BCH remainder. Given a folder
// as its argument it also writes each code as a PGM, which is how the codes
// were read back by an independent decoder (OpenCV's) when this was written.
#include "HostQr.h"

#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

static bool finderAt(const HostQr::Code& q, int x0, int y0) {
    for (int dy = 0; dy < 7; ++dy) {
        for (int dx = 0; dx < 7; ++dx) {
            const int m = std::max(std::abs(dx - 3), std::abs(dy - 3));
            if (q.at(x0 + dx, y0 + dy) != (m != 2)) return false;
        }
    }
    return true;
}

static void structure(const char* text, int wantSize) {
    const HostQr::Code q = HostQr::encode(text);
    CHECK(q.size == wantSize);
    if (q.size != wantSize) {
        std::printf("  '%s': size %d, wanted %d\n", text, q.size, wantSize);
        return;
    }
    const int n = q.size;
    CHECK(finderAt(q, 0, 0) && finderAt(q, n - 7, 0) && finderAt(q, 0, n - 7));
    bool timing = true;
    for (int i = 8; i < n - 8; ++i) timing &= q.at(i, 6) == (i % 2 == 0) && q.at(6, i) == (i % 2 == 0);
    CHECK(timing);
    CHECK(q.at(8, n - 8));
    /* The format word, read round the top-left finder. */
    int bits = 0;
    for (int i = 0; i <= 5; ++i) bits |= q.at(8, i) << i;
    bits |= q.at(8, 7) << 6 | q.at(8, 8) << 7 | q.at(7, 8) << 8;
    for (int i = 9; i < 15; ++i) bits |= q.at(14 - i, 8) << i;
    bits ^= 0x5412;
    CHECK((bits >> 13) == 0);   // level M
    int rem = bits;
    for (int i = 14; i >= 10; --i) {
        if (rem >> i & 1) rem ^= 0x537 << (i - 10);
    }
    CHECK(rem == 0);
    /* And the copy round the other two must agree. */
    int copy = 0;
    for (int i = 0; i < 8; ++i) copy |= q.at(n - 1 - i, 8) << i;
    for (int i = 8; i < 15; ++i) copy |= q.at(8, n - 15 + i) << i;
    CHECK((copy ^ 0x5412) == bits);
}

static void writePgm(const char* dir, int index, const HostQr::Code& q) {
    const int quiet = 4, scale = 8, side = (q.size + 2 * quiet) * scale;
    std::string path = std::string(dir) + "/qr" + std::to_string(index) + ".pgm";
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P5 %d %d 255\n", side, side);
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
            const bool d = q.at(x / scale - quiet, y / scale - quiet);
            std::fputc(d ? 0 : 255, f);
        }
    }
    std::fclose(f);
}

int main(int argc, char** argv) {
    static const char* const texts[] = {
        "http://192.168.4.1/",
        "WIFI:T:WPA;S:Braino-7K2Q;P:kite-moss-4821;;",
        "http://10.0.0.23:8080/",
        "Braino party mode: phones as controllers, served on the console's own network.",
        "A longer text that pushes the encoder into version nine, where the version "
        "information blocks appear beside two finder patterns and there are six alignment marks.",
    };
    const int sizes[] = {25, 33, 25, 37, 53};
    for (int i = 0; i < 5; ++i) {
        structure(texts[i], sizes[i]);
        if (argc > 1) writePgm(argv[1], i, HostQr::encode(texts[i]));
    }
    std::string big(300, 'x');
    CHECK(HostQr::encode(big.c_str()).size == 0);
    std::printf("qr_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
