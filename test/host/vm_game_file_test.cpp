// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the file a whole game is (src/vm/GameFile.h): what a card
// may hold, damaged, cut short, changed under a game or made to do harm, and
// what the console then does.
//
// The files are written here, byte by byte from the layout's own words, not
// by the tool that packs games: so the reader is held to the layout. A small
// program in one of them is opened, given its memory and run.
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc test/host/vm_game_file_test.cpp src/vm/Rv32.cpp -o /tmp/vm_game_file && /tmp/vm_game_file

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <random>
#include <vector>

#include "vm/GameFile.h"
#include "vm/Rv32.h"

static long checks = 0;
#define CHECK(cond)                                                \
    do {                                                           \
        ++checks;                                                  \
        if (!(cond)) {                                             \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);  \
            std::exit(1);                                          \
        }                                                          \
    } while (0)

using namespace Vm;
using Bytes = std::vector<uint8_t>;
using Is = GameFile::Is;

static constexpr uint16_t API = 3;

/* The CRC-32 as it is defined, a bit at a time. */
static uint32_t crc(const uint8_t* p, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        for (int i = 0; i < 8; ++i) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1;
    }
    return ~c;
}
static void put32(Bytes& b, size_t at, uint32_t v) { for (int i = 0; i < 4; ++i) b[at + i] = static_cast<uint8_t>(v >> 8 * i); }
static void put16(Bytes& b, size_t at, uint32_t v) { b[at] = static_cast<uint8_t>(v); b[at + 1] = static_cast<uint8_t>(v >> 8); }
static uint32_t get32(const Bytes& b, size_t at) { return b[at] | b[at + 1] << 8 | b[at + 2] << 16 | static_cast<uint32_t>(b[at + 3]) << 24; }
static void fill(Bytes& b) { b.resize((b.size() + 511) / 512 * 512); }
static void headSum(Bytes& b) { put32(b, 68, crc(b.data(), 68)); }

struct Pic { uint16_t number, w, h; uint8_t form; Bytes body; };

static Bytes made(const std::vector<uint32_t>& code, const Bytes& fixed, const Bytes& data, uint32_t changes, const std::vector<Pic>& pics) {
    Bytes b(512);
    for (uint32_t c : code) { b.resize(b.size() + 4); put32(b, b.size() - 4, c); }
    b.insert(b.end(), fixed.begin(), fixed.end());
    fill(b);
    const uint32_t program = static_cast<uint32_t>(b.size());
    b.insert(b.end(), data.begin(), data.end());
    fill(b);
    const uint32_t list = pics.empty() ? 0 : static_cast<uint32_t>(b.size());
    b.resize(b.size() + (pics.size() * 16 + 511) / 512 * 512);
    for (size_t i = 0; i < pics.size(); ++i) {
        const size_t r = list + i * 16;
        put16(b, r, pics[i].number); put16(b, r + 2, pics[i].w); put16(b, r + 4, pics[i].h);
        b[r + 6] = pics[i].form;
        put32(b, r + 8, static_cast<uint32_t>(b.size()));
        put32(b, r + 12, static_cast<uint32_t>(pics[i].body.size()));
        b.insert(b.end(), pics[i].body.begin(), pics[i].body.end());
        fill(b);
    }
    const uint32_t sums = static_cast<uint32_t>(b.size());
    b.resize(sums + sums / 512 * 4);
    for (uint32_t p = 1; p < sums / 512; ++p) put32(b, sums + p * 4, crc(&b[p * 512], 512));
    const uint32_t whole = crc(&b[sums], sums / 512 * 4);
    fill(b);
    memcpy(b.data(), "BRV1", 4);
    put16(b, 4, 1); put16(b, 6, 3);
    put32(b, 8, static_cast<uint32_t>(b.size()));
    put32(b, 12, program); put32(b, 16, static_cast<uint32_t>(data.size()));
    put32(b, 20, changes); put32(b, 24, 1024);
    put32(b, 28, 0); put32(b, 32, PROGRAM_AT + 512); put32(b, 36, 0);
    put32(b, 40, list); put32(b, 44, static_cast<uint32_t>(pics.size()));
    put32(b, 48, sums); put32(b, 52, whole);
    headSum(b);
    return b;
}

struct Lent : Env {
    std::map<void*, size_t> held;
    int takes = 0, fail = -1;
    bool go = true;
    void* take(size_t n) override {
        if (takes++ == fail) return nullptr;
        void* p = malloc(n);
        memset(p, 0xA5, n);
        held[p] = n;
        return p;
    }
    void give(void* p) override { CHECK(held.erase(p) == 1); free(p); }
    uint32_t micros() override { return 0; }
    bool keepGoing() override { return go; }
};

struct Card : PieceSource {
    Bytes b;
    std::function<void(uint32_t, uint8_t*, uint32_t)> spoil;
    uint32_t gone = 0xFFFFFFFF;   // a read at or after this place fails
    int reads = 0;
    bool read(uint32_t at, uint8_t* dst, uint32_t n) override {
        CHECK(at % PIECE == 0 && n % PIECE == 0 && n);
        ++reads;
        if (at + n > gone || at + n > b.size()) return false;
        memcpy(dst, &b[at], n);
        if (spoil) spoil(at, dst, n);
        return true;
    }
};

struct Kept : Hasher {
    Bytes all;
    void more(const uint8_t* p, uint32_t n) override { all.insert(all.end(), p, p + n); }
};

struct Console : Calls {
    std::vector<int32_t> said;
    int32_t call(uint32_t number, const int32_t a[7], Rv32&) override { said.push_back(static_cast<int32_t>(number)); said.push_back(a[0]); return 0; }
};

static uint32_t lui(uint32_t d, uint32_t v) { return (v & 0xFFFFF000u) | d << 7 | 0x37; }
static uint32_t lw(uint32_t d, uint32_t a, uint32_t i) { return i << 20 | a << 15 | 2 << 12 | d << 7 | 3; }
static uint32_t addi(uint32_t d, uint32_t a, uint32_t i) { return i << 20 | a << 15 | d << 7 | 0x13; }
static constexpr uint32_t ECALL = 0x73, RET = 0x8067;

/* A game that says one number of its memory and one of its fixed data, and
 * enough of both to be over several pieces. */
static const std::vector<Pic> PICS = {{1, 4, 2, 1, Bytes(700, 7)}, {1, 8, 4, 1, Bytes(30, 8)}, {1, 4096, 3072, 2, Bytes(1500, 9)},
                                      {3, 4, 2, 1, Bytes(24, 1)}, {900, 100, 100, 2, Bytes(512, 2)}};
static Bytes game(const std::vector<Pic>& pics = PICS) {
    const std::vector<uint32_t> code = {lui(5, MEMORY_AT), lw(10, 5, 600), addi(17, 0, 5), ECALL,
                                        lui(5, PROGRAM_AT), lw(10, 5, 1536), addi(17, 0, 6), ECALL, RET};
    Bytes fixed(2000);
    for (size_t i = 0; i < fixed.size(); ++i) fixed[i] = static_cast<uint8_t>(i * 7);
    Bytes data(700);
    put32(data, 600, 123456);
    return made(code, fixed, data, 1600, pics);
}

static Is opens(const Bytes& b, uint16_t api = API) {
    Card card;
    card.b = b;
    Lent lent;
    Is is;
    {
        GameFile f;
        is = f.open(card, static_cast<uint32_t>(b.size()), api, lent, nullptr);
        CHECK(is == Is::Good || (lent.held.empty() && !f.isOpen()));
    }
    CHECK(lent.held.empty());
    return is;
}

int main() {
    const Bytes good = game();
    const uint32_t size = static_cast<uint32_t>(good.size()), program = get32(good, 12), sums = get32(good, 48), list = get32(good, 40);

    {   /* Opened, given its memory and run; what was hashed is the whole file. */
        Card card;
        card.b = good;
        Lent lent;
        Kept kept;
        GameFile f;
        CHECK(f.open(card, size, API, lent, &kept) == Is::Good);
        CHECK(kept.all == good);
        CHECK(f.room().memory == 2624 && f.room().program == program);
        Bytes memory(f.room().memory, 0xEE);
        CHECK(f.firstValues(memory.data()));
        CHECK(get32(memory, 600) == 123456 && memory[699] == 0 && memory[700] == 0 && memory.back() == 0);
        Pages pages;
        CHECK(pages.begin(f.head().program, f.sums(), 4096, 2, card, lent));
        Console console;
        Rv32 cpu;
        cpu.begin(pages, memory.data(), static_cast<uint32_t>(memory.size()), console, lent);
        CHECK(cpu.run(f.head().frame));
        CHECK((console.said == std::vector<int32_t>{5, 123456, 6, static_cast<int32_t>(get32(good, 1536))}));
        /* Its own header, its first values, its pictures and the sums are not its to read. */
        for (uint32_t at : {0u, 68u, program, list, sums, size - 4}) {
            uint32_t v;
            CHECK(!cpu.read(PROGRAM_AT + at, &v, 4));
        }
    }

    {   /* Which picture is shown, and that all of it comes. */
        Card card;
        card.b = good;
        Lent lent;
        GameFile f;
        CHECK(f.open(card, size, API, lent, nullptr) == Is::Good);
        const auto at = [&](int i) { return get32(good, list + 16 * i + 8); };
        CHECK(f.find(1, 4, 2) == at(0) && f.find(1, 8, 4) == at(1) && f.find(1, 5, 5) == at(2) && f.find(1, 2, 4) == at(2));
        CHECK(f.find(3, 4, 2) == at(3) && f.find(900, 7, 7) == at(4));
        CHECK(!f.find(3, 2, 4) && !f.find(2, 4, 2) && !f.find(0, 4, 2) && !f.find(-1, 4, 2) && !f.find(901, 1, 1));
        CHECK(!f.find(65537, 4, 2) && !f.find(65536 + 3, 4, 2));
        uint8_t two[1024];
        CHECK(f.read(at(0), two, 1024) && two[0] == 7 && two[699] == 7 && two[700] == 0);
        CHECK(!f.read(at(0) + 4, two, 512) && !f.read(at(0), two, 100) && !f.read(sums, two, 512) && !f.read(sums - 512, two, 1024) && !f.read(0xFFFFFE00u, two, 1024));
        /* Wrong once and right the second time is right. */
        int times = 0;
        card.spoil = [&](uint32_t a, uint8_t* p, uint32_t) { if (a == at(1) && !times++) p[3] ^= 1; };
        CHECK(f.read(at(1), two, 512) && times == 2 && two[3] == 8);
        /* The card's list damaged under the game: said, not taken for "no such picture". */
        GameFile g;
        card.spoil = nullptr;
        CHECK(g.open(card, size, API, lent, nullptr) == Is::Good);
        card.b[list + 17] ^= 4;
        CHECK(g.find(1, 4, 2) == Album::LOST);
    }

    /* Many pictures: a list and sums over many pieces. */
    {
        std::vector<Pic> many;
        for (int i = 0; i < 900; ++i) many.push_back({static_cast<uint16_t>(2 * i + 2), 10, 10, 1, Bytes(20, static_cast<uint8_t>(i))});
        Card card;
        card.b = game(many);
        Lent lent;
        GameFile f;
        CHECK(f.open(card, static_cast<uint32_t>(card.b.size()), API, lent, nullptr) == Is::Good);
        for (int i = 0; i < 900; ++i) {
            uint8_t p[512];
            const uint32_t a = f.find(2 * i + 2, 10, 10);
            CHECK(a && a != Album::LOST && f.read(a, p, 512) && p[0] == static_cast<uint8_t>(i));
            CHECK(!f.find(2 * i + 1, 10, 10));
        }
    }

    /* A byte wrong anywhere: in the part that says what is where, the program
     * or the sums it is not opened; anywhere else it opens (the approval's
     * SHA-256 is what refuses it) and that piece is never handed out. */
    for (uint32_t at = 0; at < size; at += at < 72 ? 1 : 5) {
        Bytes b = good;
        b[at] ^= 0x10;
        const Is is = opens(b);
        const bool noticed = at < 72 || (at >= 512 && at < program) || (at >= sums && at < sums + sums / 512 * 4);
        CHECK((is != Is::Good) == noticed);
        if (at < 4) CHECK(is == Is::NotAGame);
        if (is != Is::Good || at < 512 || at >= sums) continue;
        Card card;
        card.b = b;
        Lent lent;
        GameFile f;
        CHECK(f.open(card, size, API, lent, nullptr) == Is::Good);
        for (uint32_t p = 512; p < sums; p += 512) {
            uint8_t piece[512];
            CHECK(f.read(p, piece, 512) == (p != at / 512 * 512));
        }
        Bytes memory(f.room().memory);
        CHECK(f.firstValues(memory.data()) == !(at >= program && at < program + 1024));
    }

    /* Cut short, longer, too small, empty. */
    for (uint32_t n = 0; n <= size + 1024; n += 256) {
        Bytes b = good;
        b.resize(n);
        CHECK((opens(b) == Is::Good) == (n == size));
    }

    {   /* A later layout or API is said to be newer, whatever else is in it. */
        Bytes b = good;
        put16(b, 4, 2);
        CHECK(opens(b) == Is::Newer);
        b = good;
        put16(b, 6, API + 1);
        headSum(b);
        CHECK(opens(b) == Is::Newer && opens(b, API + 1) == Is::Good && opens(good, API - 1) == Is::Newer);
    }

    /* Another card, or the same file changed, in the middle of a game. */
    {
        Card card;
        card.b = good;
        Lent lent;
        GameFile f;
        CHECK(f.open(card, size, API, lent, nullptr) == Is::Good);
        Bytes other = game({{1, 4, 2, 1, Bytes(700, 6)}, {1, 8, 4, 1, Bytes(30, 8)}, {1, 4096, 3072, 2, Bytes(1500, 9)}, {3, 4, 2, 1, Bytes(24, 1)}, {900, 100, 100, 2, Bytes(512, 2)}});
        CHECK(other.size() == good.size() && opens(other) == Is::Good);
        card.b = other;                                 // whole in itself, and not what was opened
        uint8_t p[512];
        CHECK(!f.read(get32(good, list + 8), p, 512));
        card.b = good;
        CHECK(f.read(get32(good, list + 8), p, 512));   // and back again
    }

    /* No memory at any point, a card that goes at any point, and a stop. */
    int most = 0;
    for (int fail = 0; fail < 12; ++fail) {
        Card card;
        card.b = good;
        Lent lent;
        lent.fail = fail;
        GameFile f;
        const Is is = f.open(card, size, API, lent, nullptr);
        CHECK(is == Is::Good || is == Is::NoMemory);
        CHECK(is == Is::Good || lent.held.empty());
        most += is == Is::NoMemory;
        if (is != Is::Good) continue;
        lent.fail = lent.takes;
        Bytes memory(f.room().memory);
        CHECK(!f.firstValues(memory.data()));
        lent.fail = -1;
        CHECK(f.firstValues(memory.data()));
    }
    CHECK(most == 3);                                   // the large reads are done without
    for (uint32_t gone = 0; gone < size; gone += 512) {
        Card card;
        card.b = good;
        card.gone = gone;
        Lent lent;
        GameFile f;
        CHECK(f.open(card, size, API, lent, nullptr) == Is::Unread && lent.held.empty());
    }
    {
        Card card;
        card.b = good;
        Lent lent;
        lent.go = false;
        GameFile f;
        CHECK(f.open(card, size, API, lent, nullptr) == Is::Stopped && lent.held.empty());
    }

    /* Heads made to do harm, their own sum right: whatever is taken for good
     * holds every promise the rest of the console relies on. */
    std::mt19937 any(5);
    int taken = 0;
    for (int i = 0; i < 60000; ++i) {
        Bytes b = good;
        const uint32_t odd[] = {0, 1, 4, 16, 511, 512, 1024, program, list, sums, size, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFE00, 0xFFFFFFF0, 65536, 4096, PROGRAM_AT + 516, PROGRAM_AT + 511, MEMORY_AT};
        for (int k = 1 + static_cast<int>(any() % 3); k--;) {
            const uint32_t field = 2 + any() % 15;
            put32(b, field * 4, any() % 4 ? odd[any() % (sizeof(odd) / sizeof(odd[0]))] : any() % (2 * size));
        }
        if (any() % 2) { const uint32_t r = list + any() % 80; b[r] = static_cast<uint8_t>(any()); }
        for (uint32_t p = 1; p < sums / 512; ++p) put32(b, sums + p * 4, crc(&b[p * 512], 512));
        put32(b, 52, crc(&b[sums], sums / 512 * 4));
        headSum(b);
        Card card;
        card.b = b;
        Lent lent;
        GameFile f;
        if (f.open(card, size, API, lent, nullptr) != Is::Good) continue;
        ++taken;
        const GameHead& h = f.head();
        CHECK(h.program <= PROGRAM_MAX && h.program <= size && h.changes + h.stack <= MEMORY_MAX && h.data <= h.changes && h.sums < size);
        CHECK(h.frame - PROGRAM_AT >= 512 && h.frame - PROGRAM_AT < h.program && h.frame % 4 == 0);
        Bytes memory(f.room().memory);
        f.firstValues(memory.data());
        for (int n : {1, 3, 900}) {
            const uint32_t a = f.find(n, 4, 2);
            uint8_t p[512];
            if (a && a != Album::LOST) CHECK(a % 512 == 0 && a < h.sums && f.read(a, p, 512));
        }
    }
    CHECK(taken > 100);
    std::printf("vm_game_file_test: %ld checks, 0 failures; %d made-up heads were taken for good\n", checks, taken);
    return 0;
}
