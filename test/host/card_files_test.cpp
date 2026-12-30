// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The list of a card game's data files, as it stands in its game.wasm.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc -fsanitize=address,undefined test/host/card_files_test.cpp -o /tmp/card_files && /tmp/card_files
 */
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "wasm/CardFiles.h"

static int checks = 0, failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        ++checks;                                               \
        if (!(cond)) {                                          \
            ++failures;                                         \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond); \
        }                                                       \
    } while (0)

using Bytes = std::vector<uint8_t>;

static Bytes listOf(size_t bytes, const std::string& name = "braino.files", uint8_t id = 0) {
    Bytes body;
    body.push_back(static_cast<uint8_t>(name.size()));
    for (char c : name) body.push_back(static_cast<uint8_t>(c));
    for (size_t i = 0; i < bytes; ++i) body.push_back(static_cast<uint8_t>(i));
    Bytes out{id};
    size_t n = body.size();
    do {
        out.push_back(static_cast<uint8_t>((n & 0x7F) | (n > 0x7F ? 0x80 : 0)));
        n >>= 7;
    } while (n);
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

static Bytes wasm(std::initializer_list<Bytes> sections) {
    Bytes out{0, 'a', 's', 'm', 1, 0, 0, 0};
    for (const Bytes& s : sections) out.insert(out.end(), s.begin(), s.end());
    return out;
}

// At exactly its size on the heap, so a byte read past the end is caught.
struct Got {
    bool ok;
    uint8_t count;
    int first;
};
static Got readOf(const Bytes& b, size_t n) {
    std::unique_ptr<uint8_t[]> p(new uint8_t[n]);
    for (size_t i = 0; i < n; ++i) p[i] = b[i];
    const uint8_t* hashes = nullptr;
    uint8_t count = 99;
    const bool ok = CardFiles::read(p.get(), static_cast<uint32_t>(n), hashes, count);
    if (ok && count) CHECK(hashes + count * CardFiles::HASH <= p.get() + n);
    return {ok, count, ok && count ? hashes[0] : -1};
}
static Got readOf(const Bytes& b) { return readOf(b, b.size()); }

int main() {
    Got g = readOf(wasm({}));
    CHECK(g.ok && g.count == 0);
    g = readOf(wasm({listOf(20, "name"), listOf(5, "x", 1)}));   // other sections are passed over
    CHECK(g.ok && g.count == 0);
    g = readOf(wasm({listOf(64, "braino.files", 11)}));          // and one that only looks like it
    CHECK(g.ok && g.count == 0);
    for (size_t n = 1; n <= CardFiles::MOST; ++n) {
        g = readOf(wasm({listOf(4, "name"), listOf(32 * n)}));
        CHECK(g.ok && g.count == n && g.first == 0);
    }
    CHECK(!readOf(wasm({listOf(0)})).ok);
    CHECK(!readOf(wasm({listOf(31)})).ok);
    CHECK(!readOf(wasm({listOf(33)})).ok);
    CHECK(!readOf(wasm({listOf(32 * (CardFiles::MOST + 1))})).ok);
    CHECK(!readOf(wasm({listOf(32), listOf(32)})).ok);           // which of two would be checked?

    const Bytes whole = wasm({listOf(4, "name"), listOf(96), listOf(7, "after")});
    for (size_t n = 0; n < whole.size(); ++n) readOf(whole, n);  // cut anywhere
    for (size_t at = 8; at < whole.size(); ++at) {
        for (int v : {0x00, 0x7F, 0x80, 0xFF}) {
            Bytes wrong = whole;
            wrong[at] = static_cast<uint8_t>(v);
            CHECK(readOf(wrong).count <= CardFiles::MOST);
        }
    }

    char name[12];
    CHECK(CardFiles::nameOf(1, name) && std::string(name) == "data1.bin");
    CHECK(CardFiles::nameOf(8, name) && std::string(name) == "data8.bin");
    CHECK(!CardFiles::nameOf(0, name));
    CHECK(!CardFiles::nameOf(9, name));

    std::printf("card_files_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
