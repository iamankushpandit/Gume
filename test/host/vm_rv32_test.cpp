// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the machine a game from a card runs on (src/vm/Rv32.cpp)
// and of the window its program comes through (src/vm/Pages.h).
//
// The answers are not the machine's own. A second machine is written here
// straight from the RISC-V specification, one instruction at a time and with
// no thought for speed, and both run the same programs: every instruction
// with the odd numbers, then many thousand made-up programs, whole and with
// bits turned over. They must agree in every register, every byte of memory
// and in where and whether the program went wrong.
//
// Then what a file that does harm would try: reads and writes outside, jumps
// into nowhere, a program that never comes back, one that waits for the card
// for ever, pieces that come damaged or not at all, console calls with
// pointers outside. The sanitizers watch all of it.
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc test/host/vm_rv32_test.cpp src/vm/Rv32.cpp -o /tmp/vm_rv32 && /tmp/vm_rv32

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

#include "vm/Rv32.h"

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);  \
            std::exit(1);                                          \
        }                                                          \
    } while (0)

using namespace Vm;
using u32 = uint32_t;
using i32 = int32_t;

static float asFloat(u32 v) { float f; memcpy(&f, &v, 4); return f; }
static u32 bits(float f) { u32 v; memcpy(&v, &f, 4); return v; }

/* ---- instructions, as the specification lays them out ----------------------- */
static u32 R(u32 f7, u32 b, u32 a, u32 f3, u32 d, u32 op = 0x33) { return f7 << 25 | b << 20 | a << 15 | f3 << 12 | d << 7 | op; }
static u32 I(i32 i, u32 a, u32 f3, u32 d, u32 op) { return static_cast<u32>(i) << 20 | a << 15 | f3 << 12 | d << 7 | op; }
static u32 addi(u32 d, u32 a, i32 i) { return I(i, a, 0, d, 0x13); }
static u32 load(u32 f3, u32 d, u32 a, i32 i, u32 op = 0x03) { return I(i, a, f3, d, op); }
static u32 store(u32 f3, u32 v, u32 a, i32 i, u32 op = 0x23) {
    const u32 u = static_cast<u32>(i);
    return (u >> 5 & 127) << 25 | v << 20 | a << 15 | f3 << 12 | (u & 31) << 7 | op;
}
static u32 lui(u32 d, u32 v) { return (v & 0xFFFFF000u) | d << 7 | 0x37; }
static u32 branch(u32 f3, u32 a, u32 b, i32 by) {
    const u32 u = static_cast<u32>(by);
    return (u >> 12 & 1) << 31 | (u >> 5 & 63) << 25 | b << 20 | a << 15 | f3 << 12 | (u >> 1 & 15) << 8 | (u >> 11 & 1) << 7 | 0x63;
}
static u32 jal(u32 d, i32 by) {
    const u32 u = static_cast<u32>(by);
    return (u >> 20 & 1) << 31 | (u >> 1 & 1023) << 21 | (u >> 11 & 1) << 20 | (u >> 12 & 255) << 12 | d << 7 | 0x6F;
}
static u32 jalr(u32 d, u32 a, i32 i) { return I(i, a, 0, d, 0x67); }
static u32 fused(u32 op, u32 d, u32 a, u32 b, u32 c) { return c << 27 | b << 20 | a << 15 | 7 << 12 | d << 7 | op; }
static const u32 RET = 0x00008067, ECALL = 0x73;
enum { ra = 1, sp = 2, t0 = 5, t1 = 6, a0 = 10, a1 = 11, a2 = 12, a7 = 17 };
static void set(std::vector<u32>& c, u32 d, u32 v) {
    c.push_back(lui(d, v + 0x800));
    c.push_back(addi(d, d, static_cast<i32>(v << 20) >> 20));
}

/* ---- the second machine ------------------------------------------------------ */
enum End { WELL, NOT_ONE, OUTSIDE, ASTRAY, TOO_LONG };

struct Plain {
    const std::vector<uint8_t>& program;
    std::vector<uint8_t> memory;
    u32 x[32] = {};
    u32 f[32] = {};   // as bits
    u32 pc = 0;
    End end = WELL;

    static constexpr u32 BACK = 0x0FFFFFF0, QUIET = 0x7FC00000;

    bool get(u32 at, u32 n, u32& v) const {
        v = 0;
        for (u32 i = 0; i < n; ++i) {
            const uint64_t a = static_cast<uint64_t>(at) + i;   // no wrapping round
            uint8_t b;
            if (a >= PROGRAM_AT && a - PROGRAM_AT < program.size()) b = program[a - PROGRAM_AT];
            else if (a >= MEMORY_AT && a - MEMORY_AT < memory.size()) b = memory[a - MEMORY_AT];
            else return false;
            v |= static_cast<u32>(b) << (8 * i);
        }
        return true;
    }
    static bool nan(u32 v) { return (v & 0x7F800000) == 0x7F800000 && (v & 0x7FFFFF); }
    static u32 out(float v) { return v != v ? QUIET : bits(v); }
    static u32 toWhole(u32 v, u32 way, bool sign) {
        const double low = sign ? -2147483648.0 : 0.0, high = sign ? 2147483647.0 : 4294967295.0;
        double d = asFloat(v);
        if (nan(v)) return static_cast<u32>(static_cast<int64_t>(high));
        if (std::isinf(d)) return static_cast<u32>(static_cast<int64_t>(d < 0 ? low : high));
        const double down = std::floor(d), over = d - down;
        switch (way) {
            case 0: case 7: d = over > 0.5 || (over == 0.5 && std::fmod(down, 2.0) != 0) ? down + 1 : down; break;
            case 1: d = std::trunc(d); break;
            case 2: d = down; break;
            case 3: d = std::ceil(d); break;
            default: d = over > 0.5 || (over == 0.5 && d > 0) ? down + 1 : down; break;
        }
        d = d < low ? low : d > high ? high : d;
        return static_cast<u32>(static_cast<int64_t>(d));
    }
    static u32 kindOf(u32 v) {
        const u32 e = v >> 23 & 255, m = v & 0x7FFFFF;
        const bool minus = v >> 31;
        if (e == 255 && m) return m >> 22 ? 1u << 9 : 1u << 8;
        const int far = e == 255 ? 0 : e ? 1 : m ? 2 : 3;
        return 1u << (minus ? far : 7 - far);
    }

    /* One instruction; false when it is over. */
    bool step() {
        if (pc == BACK) return false;
        if (pc & 3) { end = ASTRAY; return false; }
        if (pc < PROGRAM_AT || pc - PROGRAM_AT >= program.size()) { end = ASTRAY; return false; }
        u32 w;
        get(pc, 4, w);
        const u32 op = w >> 2 & 31, d = w >> 7 & 31, f3 = w >> 12 & 7, a = w >> 15 & 31, b = w >> 20 & 31, f7 = w >> 25;
        const i32 imm = static_cast<i32>(w) >> 20;
        const u32 A = x[a], B = x[b];
        u32 next = pc + 4, v = 0;
        bool puts = true;
        switch (op) {
            case 0x0D: v = w & 0xFFFFF000u; break;
            case 0x05: v = pc + (w & 0xFFFFF000u); break;
            case 0x1B: {
                const u32 by = (w >> 31 ? 0xFFF00000u : 0) | (w & 0xFF000) | (w >> 9 & 0x800) | (w >> 20 & 0x7FE);
                v = pc + 4;
                next = pc + by;
                if (by & 3) { end = ASTRAY; return false; }
                break;
            }
            case 0x19: if (f3) return bad(); v = pc + 4; next = (A + imm) & ~1u; break;
            case 0x18: {
                const i32 sa = static_cast<i32>(A), sb = static_cast<i32>(B);
                bool is;
                switch (f3) {
                    case 0: is = A == B; break;
                    case 1: is = A != B; break;
                    case 4: is = sa < sb; break;
                    case 5: is = sa >= sb; break;
                    case 6: is = A < B; break;
                    case 7: is = A >= B; break;
                    default: return bad();
                }
                const u32 by = (w >> 31 ? 0xFFFFF000u : 0) | (w << 4 & 0x800) | (w >> 20 & 0x7E0) | (w >> 7 & 0x1E);
                if (is) {
                    if (by & 3) { end = ASTRAY; return false; }
                    next = pc + by;
                }
                puts = false;
                break;
            }
            case 0x00: {
                static const u32 WIDE[8] = {1, 2, 4, 0, 1, 2, 0, 0};
                if (!WIDE[f3]) return bad();
                if (!get(A + imm, WIDE[f3], v)) { end = OUTSIDE; return false; }
                if (f3 == 0) v = static_cast<u32>(static_cast<i32>(v << 24) >> 24);
                if (f3 == 1) v = static_cast<u32>(static_cast<i32>(v << 16) >> 16);
                break;
            }
            case 0x01:
                if (f3 != 2) return bad();
                if (!get(A + imm, 4, v)) { end = OUTSIDE; return false; }
                f[d] = v;
                puts = false;
                break;
            case 0x08: case 0x09: {
                if (f3 > 2 || (op == 9 && f3 != 2)) return bad();
                const uint64_t at = static_cast<u32>(A + static_cast<u32>((static_cast<i32>(w) >> 25) * 32 + static_cast<i32>(d)));
                const u32 n = 1u << f3, from = op == 9 ? f[b] : B;
                if (at < MEMORY_AT || at + n > static_cast<uint64_t>(MEMORY_AT) + memory.size()) { end = OUTSIDE; return false; }
                for (u32 i = 0; i < n; ++i) memory[at - MEMORY_AT + i] = static_cast<uint8_t>(from >> (8 * i));
                puts = false;
                break;
            }
            case 0x03: puts = false; break;   // fence: one game, one thread
            case 0x04: case 0x0C: {
                const bool reg = op == 0x0C;
                const u32 y = reg ? B : static_cast<u32>(imm), by = y & 31;
                if (reg && f7 == 1) { v = times(f3, A, B); break; }
                const bool odd = f7 == 32 && (f3 == 5 || (reg && f3 == 0));
                if ((reg || f3 == 1 || f3 == 5) && f7 && !odd) return bad();
                switch (f3) {
                    case 0: v = odd ? A - y : A + y; break;
                    case 1: v = A << by; break;
                    case 2: v = static_cast<i32>(A) < static_cast<i32>(y); break;
                    case 3: v = A < y; break;
                    case 4: v = A ^ y; break;
                    case 5: v = odd ? static_cast<u32>(static_cast<i32>(A) >> by) : A >> by; break;
                    case 6: v = A | y; break;
                    default: v = A & y; break;
                }
                break;
            }
            /* a*b+c, a*b-c, -(a*b)+c, -(a*b)-c, each rounded once. */
            case 0x10: case 0x11: case 0x12: case 0x13: {
                if (w >> 25 & 3) return bad();
                const float p = asFloat(f[a]), q = asFloat(f[b]), r = asFloat(f[w >> 27]);
                f[d] = out(std::fma(op >= 0x12 ? -p : p, q, op & 1 ? -r : r));
                puts = false;
                break;
            }
            case 0x14:
                if (!floats(f7, f3, d, a, b, v, puts)) return bad();
                break;
            default: return bad();   // a call of the console is tried by itself
        }
        if (puts && d) x[d] = v;
        pc = next;
        return true;
    }
    bool bad() { end = NOT_ONE; return false; }

    static u32 times(u32 f3, u32 A, u32 B) {
        const int64_t sa = static_cast<i32>(A), sb = static_cast<i32>(B);
        const uint64_t ua = A, ub = B;
        switch (f3) {
            case 0: return static_cast<u32>(ua * ub);
            case 1: return static_cast<u32>(static_cast<uint64_t>(sa * sb) >> 32);
            case 2: return static_cast<u32>(static_cast<uint64_t>(sa * static_cast<int64_t>(ub)) >> 32);
            case 3: return static_cast<u32>(ua * ub >> 32);
            case 4: return B ? static_cast<u32>(sa / sb) : 0xFFFFFFFFu;    // in 64 bits nothing overflows
            case 5: return B ? A / B : 0xFFFFFFFFu;
            case 6: return B ? static_cast<u32>(sa % sb) : A;
            default: return B ? A % B : A;
        }
    }
    bool floats(u32 f7, u32 f3, u32 d, u32 a, u32 b, u32& v, bool& puts) {
        const u32 P = f[a], Q = f[b];
        const float p = asFloat(P), q = asFloat(Q);
        puts = false;
        switch (f7) {
            case 0x00: f[d] = out(p + q); return true;
            case 0x04: f[d] = out(p - q); return true;
            case 0x08: f[d] = out(p * q); return true;
            case 0x0C: f[d] = out(static_cast<float>(static_cast<double>(p) / static_cast<double>(q))); return true;
            case 0x2C:
                if (b) return false;
                f[d] = out(static_cast<float>(std::sqrt(static_cast<double>(p))));
                return true;
            case 0x10: {
                if (f3 > 2) return false;
                const u32 sign = f3 == 0 ? Q : f3 == 1 ? ~Q : P ^ Q;
                f[d] = (P & 0x7FFFFFFF) | (sign & 0x80000000u);
                return true;
            }
            case 0x14: {
                if (f3 > 1) return false;
                if (nan(P) && nan(Q)) f[d] = QUIET;
                else if (nan(P)) f[d] = Q;
                else if (nan(Q)) f[d] = P;
                else {   // -0 is less than +0
                    const bool less = p < q || (p == q && P >> 31 && !(Q >> 31));
                    f[d] = less == (f3 == 0) ? P : Q;
                }
                return true;
            }
            case 0x50:
                if (f3 > 2) return false;
                puts = true;
                v = nan(P) || nan(Q) ? 0 : f3 == 0 ? p <= q : f3 == 1 ? p < q : p == q;
                return true;
            case 0x60:
                if (f3 == 5 || f3 == 6 || b > 1) return false;
                puts = true;
                v = toWhole(P, f3, b == 0);
                return true;
            case 0x68:
                if (b > 1) return false;
                f[d] = bits(b == 0 ? static_cast<float>(static_cast<i32>(x[a])) : static_cast<float>(x[a]));
                return true;
            case 0x70:
                if (f3 > 1 || b) return false;
                puts = true;
                v = f3 ? kindOf(P) : P;
                return true;
            case 0x78:
                if (f3 || b) return false;
                f[d] = x[a];
                return true;
            default: return false;
        }
    }
};

/* ---- the console, on a PC ------------------------------------------------------ */
struct Pc : Env {
    uint32_t now = 0, each = 5;
    long blocks = 0, left = 1 << 30;
    bool go = true;
    void* take(size_t n) override {
        if (left <= 0) return nullptr;
        --left;
        ++blocks;
        return malloc(n);
    }
    void give(void* p) override { --blocks; free(p); }
    uint32_t micros() override { return now += each; }
    bool keepGoing() override { return go; }
};
struct File : PieceSource {
    std::vector<uint8_t> bytes;
    std::vector<u32> sums;
    Pc* pc = nullptr;
    uint32_t reads = 0, slow = 0;
    int damage = 0;          // so many reads come wrong
    u32 gone = 0xFFFFFFFF;   // from this read on there is no card
    u32 every = 0, outs = 0; // the card is out at one read in so many, and in at the next
    u32 bad = 0xFFFFFFFF;    // this piece cannot be read, nor anything asked for with it
    void settle() {
        sums.clear();
        for (size_t at = 0; at < bytes.size(); at += PIECE) sums.push_back(sumOf(&bytes[at], PIECE));
    }
    bool read(uint32_t at, uint8_t* dst, uint32_t n) override {
        CHECK(at % PIECE == 0 && n % PIECE == 0 && n && at + n <= bytes.size());
        if (pc) pc->now += slow;
        if (reads++ >= gone) return false;
        if (bad != 0xFFFFFFFF && at / PIECE <= bad && bad < (at + n) / PIECE) return false;
        if (every && reads % every == 0) { ++outs; return false; }
        memcpy(dst, &bytes[at], n);
        if (damage) { --damage; dst[reads % PIECE] ^= 16; }
        return true;
    }
};
struct Silent : Calls {
    int32_t call(uint32_t, const int32_t[7], Rv32&) override { return 0; }
};

struct Ran { bool ok = false; const char* why = ""; u32 where = 0; std::vector<uint8_t> memory; };

static std::vector<uint8_t> asFile(const std::vector<u32>& code, const std::vector<uint8_t>& data = {}) {
    std::vector<uint8_t> f(code.size() * 4);
    if (!code.empty()) memcpy(f.data(), code.data(), f.size());
    f.insert(f.end(), data.begin(), data.end());
    f.resize((f.size() + PIECE - 1) / PIECE * PIECE);
    return f;
}
static Pc pc;
static File file;
static Ran run(const std::vector<uint8_t>& program, u32 window = 4 * PIECE, u32 atOnce = 1, Calls* calls = nullptr, u32 memory = 4096) {
    static Silent silent;
    file.bytes = program;
    file.pc = &pc;
    file.settle();
    Ran r;
    r.memory.assign(memory, 0);
    {
        Pages pages;
        CHECK(pages.begin(static_cast<u32>(program.size()), file.sums.data(), window, atOnce, file, pc));
        Rv32 game;
        game.begin(pages, r.memory.data(), memory, calls ? *calls : silent, pc);
        r.ok = game.run(PROGRAM_AT, 7);
        while (!r.ok && file.every && game.why() == Rv32::NOT_THERE) r.ok = game.goOn();
        if (!r.ok && file.every) CHECK(!game.goOn());   // ended for another reason
        r.why = game.why() ? game.why() : "";
        r.where = game.where();
        CHECK(r.ok == !game.why());
        if (!r.ok) CHECK(!game.run(PROGRAM_AT));   // once ended, ended
    }
    CHECK(pc.blocks == 0);
    return r;
}

/* The code, then every register written where it can be looked at. */
static std::vector<u32> withRegisters(std::vector<u32> code) {
    code.push_back(lui(31, MEMORY_AT));
    for (u32 i = 1; i < 31; ++i) code.push_back(store(2, i, 31, static_cast<i32>(i * 4)));
    for (u32 i = 0; i < 32; ++i) code.push_back(store(2, i, 31, static_cast<i32>(128 + i * 4), 0x27));
    code.push_back(RET);
    return code;
}
static End named(const Ran& r) {
    if (r.ok) return WELL;
    if (strstr(r.why, "outside")) return OUTSIDE;
    if (strstr(r.why, "jumped")) return ASTRAY;
    if (strstr(r.why, "has not")) return NOT_ONE;
    if (strstr(r.why, "three seconds")) return TOO_LONG;
    std::printf("said: %s\n", r.why);
    std::exit(1);
}
/* Both machines, and all they left behind. One still going after `most`
 * instructions has no end to compare: then ours must be ended by the clock,
 * which is made to run fast for it. Says how it ended. */
static End both(const std::vector<uint8_t>& program, u32 window, u32 atOnce, u32 most = 100000) {
    Plain p{program, std::vector<uint8_t>(4096, 0)};
    p.pc = PROGRAM_AT;
    p.x[ra] = Plain::BACK;
    p.x[sp] = MEMORY_AT + 4096;
    p.x[a0] = 7;
    u32 steps = 0;
    while (p.step())
        if (++steps == most) {
            pc.each = 1600000;   // the second look at it is the last
            const Ran r = run(program, window, atOnce);
            pc.each = 5;
            if (named(r) != TOO_LONG) std::printf("after %u: %s at %x\n", most, r.ok ? "well" : r.why, r.where);
            CHECK(named(r) == TOO_LONG);
            return TOO_LONG;
        }
    const Ran r = run(program, window, atOnce);
    const bool same = named(r) == p.end && r.memory == p.memory;
    if (!same) {
        u32 w = 0;
        p.get(p.pc, 4, w);
        std::printf("spec: %d at %x (%08x) after %u; ours: %s at %x\n", p.end, p.pc, w, steps, r.ok ? "well" : r.why, r.where);
        for (u32 i = 0; i < 4096; ++i)
            if (r.memory[i] != p.memory[i]) { std::printf("memory %u: spec %02x ours %02x\n", i, p.memory[i], r.memory[i]); break; }
        std::exit(1);
    }
    return p.end;
}

/* ---- every instruction, with the odd numbers -------------------------------------- */
static const u32 ODD[] = {0, 1, 2, 3, 31, 32, 0x7FF, 0x800, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFF, 0xFFFFFF00, 12345678, 0x8000, 0x80};
static const u32 ODD_FLOATS[] = {0, 0x80000000, 0x3F800000, 0xBF800000, 0x3F000000, 0xBF000000, 0x3FC00000, 0x40200000, 0xC0200000, 0x7F800000,
                                 0xFF800000, 0x7FC00000, 0xFFC00001, 0x7F800001, 1, 0x80000001, 0x7FFFFF, 0x00800000, 0x7F7FFFFF, 0xFF7FFFFF,
                                 0x4F000000, 0xCF000000, 0x4EFFFFFF, 0x4F800000, 0x4F7FFFFF, 0xCF000001, 0x40490FDB, 0x33800000, 0x3EFFFFFF};

static void everyInstruction() {
    for (u32 a : ODD)
        for (u32 b : ODD) {
            std::vector<u32> c;
            set(c, a1, a);
            set(c, a2, b);
            for (u32 f3 = 0; f3 < 8; ++f3) c.push_back(R(0, a2, a1, f3, 13 + f3));
            c.push_back(R(32, a2, a1, 0, 21));
            c.push_back(R(32, a2, a1, 5, 22));
            CHECK(both(asFile(withRegisters(c)), 4 * PIECE, 1) == WELL);
            c.resize(4);
            for (u32 f3 = 0; f3 < 8; ++f3) c.push_back(R(1, a2, a1, f3, 13 + f3));
            for (u32 f3 : {0u, 2u, 3u, 4u, 6u, 7u}) c.push_back(I(static_cast<i32>(b << 20) >> 20, a1, f3, 21 + f3, 0x13));
            c.push_back(I(static_cast<i32>(b & 31), a1, 1, 3, 0x13));
            c.push_back(I(static_cast<i32>(b & 31), a1, 5, 4, 0x13));
            c.push_back(I(static_cast<i32>((b & 31) | 1024), a1, 5, 5, 0x13));
            c.push_back(R(0x68, 0, a1, 7, 1, 0x53));
            c.push_back(R(0x68, 1, a1, 7, 2, 0x53));
            CHECK(both(asFile(withRegisters(c)), 4 * PIECE, 1) == WELL);
            for (u32 f3 : {0u, 1u, 4u, 5u, 6u, 7u}) {
                c.resize(4);
                c.push_back(branch(f3, a1, a2, 8));
                c.push_back(addi(a0, 0, 99));
                CHECK(both(asFile(withRegisters(c)), 4 * PIECE, 1) == WELL);
            }
        }
    for (u32 a : ODD_FLOATS)
        for (u32 b : ODD_FLOATS) {
            std::vector<u32> c;
            set(c, a1, a);
            set(c, a2, b);
            c.push_back(R(0x78, 0, a1, 0, 1, 0x53));
            c.push_back(R(0x78, 0, a2, 0, 2, 0x53));
            u32 d = 3;
            for (u32 f7 : {0x00u, 0x04u, 0x08u, 0x0Cu}) c.push_back(R(f7, 2, 1, 7, d++, 0x53));
            c.push_back(R(0x2C, 0, 1, 7, d++, 0x53));
            for (u32 f3 : {0u, 1u, 2u}) c.push_back(R(0x10, 2, 1, f3, d++, 0x53));
            for (u32 f3 : {0u, 1u}) c.push_back(R(0x14, 2, 1, f3, d++, 0x53));
            for (u32 op : {0x43u, 0x47u, 0x4Bu, 0x4Fu}) { c.push_back(fused(op, d++, 1, 2, 3)); c.push_back(fused(op, d++, 1, 2, 2)); }
            d = 13;
            for (u32 f3 : {0u, 1u, 2u}) c.push_back(R(0x50, 2, 1, f3, d++, 0x53));
            for (u32 way : {0u, 1u, 2u, 3u, 4u, 7u}) for (u32 up : {0u, 1u}) c.push_back(R(0x60, up, 1, way, d++, 0x53));
            c.push_back(R(0x70, 0, 1, 0, d++, 0x53));
            c.push_back(R(0x70, 0, 1, 1, d++, 0x53));
            CHECK(both(asFile(withRegisters(c)), 4 * PIECE, 1) == WELL);
        }
    /* A few written out, so that both are not wrong together. */
    auto one = [](std::vector<u32> c) {
        const Ran r = run(asFile(withRegisters(c)));
        CHECK(r.ok);
        u32 v;
        memcpy(&v, &r.memory[a0 * 4], 4);
        return v;
    };
    CHECK(one({addi(a0, 0, -7), addi(a1, 0, 2), R(1, a1, a0, 4, a0)}) == static_cast<u32>(-3));
    CHECK(one({addi(a0, 0, -7), addi(a1, 0, 2), R(1, a1, a0, 6, a0)}) == static_cast<u32>(-1));
    CHECK(one({addi(a0, 0, 5), R(1, 0, a0, 4, a0)}) == 0xFFFFFFFF && one({addi(a0, 0, 5), R(1, 0, a0, 6, a0)}) == 5);
    CHECK(one({addi(0, 0, 5), addi(a0, 0, 0)}) == 0);
    CHECK(one({addi(a0, 0, 0), addi(a1, 0, 100), R(0, a1, a0, 0, a0), addi(a1, a1, -1), branch(1, a1, 0, -8)}) == 5050);
    CHECK(one({I(0, 0, 0, a0, 0x17)}) == PROGRAM_AT);
    std::vector<u32> c;
    set(c, a1, bits(2.5f));
    c.push_back(R(0x78, 0, a1, 0, 1, 0x53));
    c.push_back(R(0x60, 0, 1, 0, a0, 0x53));   // to the even one
    CHECK(one(c) == 2);
    c.back() = R(0x60, 0, 1, 4, a0, 0x53);     // away from nought
    CHECK(one(c) == 3);
    c.back() = R(0x60, 0, 1, 1, a0, 0x53);
    CHECK(one(c) == 2);
}

/* ---- made-up programs ---------------------------------------------------------------- */
static void madeUpPrograms() {
    std::mt19937 any(20261231);
    auto r = [&](u32 n) { return static_cast<u32>(any() % n); };
    u32 ends[5] = {};
    for (int n = 0; n < 12000; ++n) {
        const u32 pieces = 1 + r(8), words = pieces * PIECE / 4;
        std::vector<u32> c;
        /* Somewhere to read and write, now and then beside it. */
        set(c, 8, MEMORY_AT + 100 + r(3900));
        set(c, 9, PROGRAM_AT + 100 + r(pieces * PIECE - 200));
        for (u32 i = 14; i < 20; ++i) set(c, i, r(3) ? static_cast<u32>(any()) : ODD[r(16)]);
        for (u32 i = 0; i < 8; ++i) c.push_back(R(0x78, 0, 14 + r(6), 0, i, 0x53));
        while (c.size() < words - 66) {
            const u32 d = 14 + r(12), a = r(8) ? 14 + r(12) : r(32), b = 14 + r(12);
            const i32 i = static_cast<i32>(r(4096)) - 2048, near = static_cast<i32>(r(197)) - 100;
            const u32 to = r(words), at = static_cast<u32>(c.size());
            const i32 far = (static_cast<i32>(to) - static_cast<i32>(at)) * 4;
            const bool wild = r(12) == 0;
            switch (r(14)) {
                case 0: case 1: c.push_back(R(r(3) ? 0 : 1, b, a, r(8), d)); break;
                case 2: { static const u32 K[] = {0, 2, 3, 4, 6, 7}; c.push_back(I(i, a, K[r(6)], d, 0x13)); break; }
                case 3: case 4: { static const u32 K[] = {0, 1, 2, 4, 5}; c.push_back(load(K[r(5)], d, r(2) ? 8 : 9, near)); break; }
                case 5: c.push_back(store(r(3), b, 8, near)); break;
                case 6: c.push_back(load(2, r(32), r(2) ? 8 : 9, near, 0x07)); break;
                case 7: c.push_back(store(2, r(32), 8, near, 0x27)); break;
                case 8: { static const u32 F[] = {0, 4, 8, 12}; c.push_back(R(F[r(4)], r(32), r(32), 7, r(32), 0x53)); break; }
                case 9: c.push_back(fused(0x43 + 4 * r(4), r(32), r(32), r(32), r(32))); break;
                case 10: { static const u32 K[] = {0, 1, 4, 5, 6, 7}; c.push_back(branch(K[r(6)], a, b, wild && far > -4096 && far < 4095 ? far : 4 + 4 * static_cast<i32>(r(6)))); break; }
                case 11: c.push_back(jal(r(2) ? 0 : 30, wild ? far : 4 + 4 * static_cast<i32>(r(9)))); break;
                case 12: c.push_back(r(2) ? R(0x60, r(2), r(32), r(4), d, 0x53) : R(0x50, r(32), r(32), r(3), d, 0x53)); break;
                default: c.push_back(r(60) ? lui(d, static_cast<u32>(any())) : static_cast<u32>(any()));
            }
        }
        std::vector<uint8_t> f = asFile(withRegisters(c));
        CHECK(f.size() == pieces * PIECE);
        if (n % 3 == 0)   // and with a few bits turned over
            for (u32 k = 1 + r(6); k--;) f[r(static_cast<u32>(f.size()))] ^= static_cast<uint8_t>(1u << r(8));
        const u32 window = (3 + r(6)) * PIECE, atOnce = 1 + r(4);
        const End end = both(f, window, atOnce, 3000);
        ++ends[end];
        /* And with the card pulled out and put back at every other read. */
        file.every = 2;
        if (end != TOO_LONG) both(f, window, atOnce, 3000);
        file.every = 0;
    }
    std::printf("the card was out %u times\n", file.outs);
    CHECK(file.outs > 10000);
    std::printf("made up: %u to their end, %u no instruction, %u outside, %u astray, %u for ever\n", ends[0], ends[1], ends[2], ends[3], ends[4]);
    CHECK(ends[WELL] > 2000 && ends[NOT_ONE] > 100 && ends[OUTSIDE] > 100 && ends[ASTRAY] > 20 && ends[TOO_LONG] > 20);
    /* Nothing but noise. */
    for (int n = 0; n < 4000; ++n) {
        std::vector<uint8_t> f((1 + r(3)) * PIECE);
        for (uint8_t& b : f) b = static_cast<uint8_t>(any());
        if (n % 2) for (size_t i = 0; i < f.size(); i += 4) f[i] |= 3;
        both(f, 3 * PIECE, 1, 3000);
    }
}

/* ---- the window ------------------------------------------------------------------------- */
static void readsAcrossAnEdge() {
    std::vector<uint8_t> data(1200);
    for (size_t i = 0; i < data.size(); ++i) data[i] = static_cast<uint8_t>(i * 37 + 129);
    for (u32 f3 : {0u, 1u, 2u, 4u, 5u})
        for (u32 at = 440; at < 1100; ++at) {
            std::vector<u32> c;
            set(c, a1, PROGRAM_AT + at);
            c.push_back(load(f3, a0, a1, 0));
            CHECK(both(asFile(withRegisters(c), data), 3 * PIECE, 1) == WELL);
        }
}
/* Forty pieces of program, with a call to its far end and back, through three. */
static void aLongProgramThroughASmallWindow() {
    std::vector<u32> c{addi(t1, ra, 0), addi(a0, 0, 0)};
    for (int i = 0; i < 5000; ++i) c.push_back(addi(a0, a0, 1));
    c.push_back(jal(ra, 5 * 4));
    c.push_back(lui(t0, MEMORY_AT));
    c.push_back(store(2, a0, t0, 0));
    c.push_back(addi(ra, t1, 0));
    c.push_back(RET);
    c.push_back(addi(a0, a0, 500));
    c.push_back(RET);
    const u32 pieces = static_cast<u32>(asFile(c).size()) / PIECE;
    for (u32 atOnce : {1u, 2u, 4u, 8u})
        for (u32 frames : {3u, 5u, 12u, 60u}) {
            file.reads = 0;
            CHECK(both(asFile(c), frames * PIECE, atOnce) == WELL);
            CHECK(file.reads <= pieces + 1);
            if (frames >= 12) CHECK(file.reads <= pieces / atOnce + 2);
        }
}
/* Read at random, program and data mixed: always the right bytes, and what
 * either stands on is never thrown out by the other. */
static void thePagesAreRight() {
    std::mt19937 any(7);
    for (u32 frames : {3u, 4u, 9u, 40u})
        for (u32 atOnce : {1u, 3u, 8u}) {
            file.bytes.assign(64 * PIECE, 0);
            for (uint8_t& b : file.bytes) b = static_cast<uint8_t>(any());
            file.settle();
            Pages p;
            CHECK(p.begin(64 * PIECE, file.sums.data(), frames * PIECE, atOnce, file, pc));
            const uint8_t* on[2] = {};
            u32 place[2] = {};
            for (int i = 0; i < 20000; ++i) {
                const bool data = any() & 1;
                const u32 at = static_cast<u32>(any() % (any() % 3 ? 6 * PIECE : 64 * PIECE));
                on[data] = p.piece(at, data);
                CHECK(on[data]);
                place[data] = at / PIECE * PIECE;
                for (int k = 0; k < 2; ++k)
                    if (on[k]) CHECK(!memcmp(on[k], &file.bytes[place[k]], PIECE));
                if (i % 50 == 0) {
                    uint8_t b[2000];
                    const u32 n = static_cast<u32>(any() % 2000), from = static_cast<u32>(any() % (64 * PIECE + 40));
                    const bool in = from + n <= 64 * PIECE;
                    CHECK(p.copy(from, b, n) == in && (!in || !n || !memcmp(b, &file.bytes[from], n)));
                    on[1] = nullptr;   // the copy moved on
                }
            }
            CHECK(!p.piece(64 * PIECE, false) && !p.piece(0xFFFFFFFF, true) && !p.copy(0xFFFFFFF0, on, 32) && !p.copy(4, on, 0xFFFFFFFF));
        }
    CHECK(pc.blocks == 0);
}
/* A loop is not thrown out by the data it reads: it was used last, though it
 * was fetched first. */
static void theLoopStays() {
    file.bytes.assign(40 * PIECE, 1);
    file.settle();
    Pages p;
    CHECK(p.begin(40 * PIECE, file.sums.data(), 8 * PIECE, 1, file, pc));
    u32 gone = 0;
    for (u32 turn = 0; turn < 100; ++turn) {
        CHECK(p.piece(0, false));
        for (u32 k = 0; k < 7; ++k) CHECK(p.piece((2 + (turn * 7 + k) % 38) * PIECE, true));
        CHECK(p.piece(PIECE, false));       // somewhere else, and back
        gone += !p.holds(0);
    }
    CHECK(gone == 0);
}
static void whatCannotBeOpened() {
    file.bytes.assign(8 * PIECE, 0);
    file.settle();
    Pages p;
    const u32* s = file.sums.data();
    CHECK(!p.begin(0, s, 8 * PIECE, 1, file, pc) && !p.begin(100, s, 8 * PIECE, 1, file, pc) && !p.begin(PROGRAM_MAX + PIECE, s, 8 * PIECE, 1, file, pc));
    CHECK(!p.begin(8 * PIECE, nullptr, 8 * PIECE, 1, file, pc) && !p.begin(8 * PIECE, s, 2 * PIECE, 1, file, pc));
    CHECK(!p.begin(8 * PIECE, s, 8 * PIECE, 0, file, pc) && !p.begin(8 * PIECE, s, 8 * PIECE, 9, file, pc));
    CHECK(!p.piece(0, false) && pc.blocks == 0 && p.bytes() == 0 && p.frames() == 0 && !p.holds(0));
    /* Memory that gives out at any block: nothing is kept. */
    for (long n = 0; n < 11; ++n) {
        pc.left = n;
        CHECK(!p.begin(8 * PIECE, s, 8 * PIECE, 2, file, pc) && pc.blocks == 0);
    }
    pc.left = 11;
    CHECK(p.begin(8 * PIECE, s, 800 * PIECE, 2, file, pc) && p.frames() == 8);
    CHECK(p.piece(0, false));
    pc.left = 1 << 30;
    p.end();
    CHECK(!p.piece(0, false) && pc.blocks == 0);
}

/* ---- what goes wrong is said --------------------------------------------------------------- */
static bool says(const std::vector<u32>& code, const char* words, Calls* calls = nullptr) {
    pc.each = 5000;   // or three seconds are a thousand million instructions
    const Ran r = run(asFile(code), 4 * PIECE, 1, calls);
    pc.each = 5;
    if (r.ok || !strstr(r.why, words)) std::printf("said: %s\n", r.ok ? "nothing" : r.why);
    return !r.ok && strstr(r.why, words);
}
static void whatGoesWrongIsSaid() {
    CHECK(says({0xFFFFFFFF}, "has not"));
    CHECK(says({0}, "read outside"));                 // a word of nothing reads from 0
    CHECK(says({0x00100073}, "has not"));             // ebreak
    for (u32 w : {R(0x2C, 1, 1, 0, 2, 0x53), R(0x60, 2, 1, 0, 10, 0x53), R(0x68, 2, 10, 0, 1, 0x53), R(0x68, 3, 10, 0, 1, 0x53),
                  R(0x70, 1, 1, 0, 10, 0x53), R(0x70, 1, 1, 1, 10, 0x53), R(0x78, 1, 10, 0, 1, 0x53), R(0x78, 0, 10, 1, 1, 0x53)})
        CHECK(says({w}, "has not"));                  // of sets beside rv32imf
    CHECK(says({0xC0001073}, "has not"));             // what a compiler puts where nobody may come
    CHECK(says({load(2, a0, sp, 0)}, "read outside"));
    CHECK(says({load(2, a0, sp, -3)}, "read outside"));
    CHECK(says({store(2, a0, sp, -3)}, "wrote outside"));
    CHECK(says({lui(a0, PROGRAM_AT), store(2, a0, a0, 0)}, "wrote outside"));
    CHECK(says({lui(a0, MEMORY_AT), jalr(0, a0, 0)}, "jumped out"));
    CHECK(says({jalr(0, 0, 0)}, "jumped out"));
    CHECK(says({lui(a0, PROGRAM_AT), jalr(0, a0, 34)}, "where no instruction"));
    CHECK(says({addi(a0, 0, -1), load(2, a0, a0, 0)}, "read outside"));   // round the top of everything
    CHECK(says({jal(0, 0)}, "three seconds"));
    CHECK(says({branch(0, 0, 0, 0)}, "three seconds"));
    pc.go = false;
    CHECK(says({jal(0, 0)}, "stopped"));
    pc.go = true;
}

/* Neither a slow card nor slow calls add up behind the clock's back. */
struct Slow : Calls {
    u32 calls = 0;
    int32_t call(uint32_t, const int32_t[7], Rv32&) override { ++calls; pc.now += 200000; return 0; }
};
static void theClockSeesAll() {
    std::vector<u32> c;
    for (int i = 0; i < 100; ++i) c.push_back(ECALL);
    c.push_back(jal(0, -400));
    Slow slow;
    CHECK(says(c, "three seconds", &slow) && slow.calls <= 16);
    /* A hundred reads a turn, each of another piece, at 40 ms the piece. */
    c.clear();
    set(c, a1, PROGRAM_AT);
    set(c, a2, PIECE);
    for (int i = 0; i < 110; ++i) { c.push_back(load(2, a0, a1, 0)); c.push_back(R(0, a2, a1, 0, a1)); }
    c.push_back(jal(0, -880));
    std::vector<uint8_t> f = asFile(c);
    f.resize(120 * PIECE);
    file.slow = 40000;
    file.reads = 0;
    const Ran r = run(f);
    CHECK(!r.ok && strstr(r.why, "three seconds") && file.reads < 80);
    /* The same of the program's own pieces: round and round through all. */
    c.assign(120 * PIECE / 4, addi(0, 0, 0));
    for (int i = 0; i < 120; ++i) c[static_cast<size_t>(i) * PIECE / 4] = i < 119 ? jal(0, PIECE) : jal(0, -119 * static_cast<i32>(PIECE));
    file.reads = 0;
    const Ran p = run(asFile(c));
    CHECK(!p.ok && strstr(p.why, "three seconds") && file.reads < 80);
    file.slow = 0;
}
/* Two seconds of work are let be. With the card out behind them, and two more
 * once it is back, they are still not three: the time begins again. */
struct Worker : Calls {
    bool out = false;
    int32_t call(uint32_t n, const int32_t[7], Rv32& game) override {
        if (n == 1) pc.now += 2000000;
        if (n == 2 && !out) { out = true; game.stop(Rv32::NOT_THERE); }
        return 0;
    }
};
static void theTimeBeginsAgain() {
    const std::vector<uint8_t> once = asFile({addi(a7, 0, 1), ECALL, RET});
    const std::vector<uint8_t> twice = asFile({addi(a7, 0, 1), ECALL, addi(a7, 0, 2), ECALL, addi(a7, 0, 1), ECALL, RET});
    Worker w;
    CHECK(run(once, 3 * PIECE, 1, &w).ok);
    file.every = 1000000;      // somebody puts the card back
    CHECK(run(twice, 3 * PIECE, 1, &w).ok && w.out);
    const Ran r = run(twice, 3 * PIECE, 1, &w);   // and with the card in all the time they are four
    CHECK(!r.ok && strstr(r.why, "three seconds"));
    file.every = 0;
}

static void damagedPieces() {
    const std::vector<uint8_t> f = asFile(withRegisters({addi(a0, 0, 5)}));
    file.damage = 1;                       // right the second time
    CHECK(run(f).ok);
    file.damage = 2;
    CHECK(strstr(run(f).why, "could not be read"));
    file.damage = 0;
    std::vector<u32> c;                    // the card goes in the middle
    for (int i = 0; i < 500; ++i) c.push_back(addi(a0, a0, 1));
    file.reads = 0;
    file.gone = 2;
    CHECK(strstr(run(asFile(c)).why, "could not be read"));
    file.gone = 0xFFFFFFFF;
    /* One ahead that comes wrong costs nothing but its own reading. */
    file.bytes.assign(4 * PIECE, 0);
    file.settle();
    file.sums[1] ^= 1;
    Pages p;
    CHECK(p.begin(4 * PIECE, file.sums.data(), 5 * PIECE, 2, file, pc));
    CHECK(p.piece(0, false) && !p.holds(PIECE) && !p.piece(PIECE, false) && p.piece(2 * PIECE, false) && p.holds(3 * PIECE));
    p.end();
    /* Nor does one ahead that cannot be read at all, whatever is asked for
     * with it: the game goes on until it needs that very piece. */
    for (u32 atOnce : {1u, 2u, 4u, 8u}) {
        file.bytes.assign(12 * PIECE, 7);
        file.settle();
        file.bad = 3;
        const u32 before = file.reads;
        CHECK(p.begin(12 * PIECE, file.sums.data(), 12 * PIECE, atOnce, file, pc));
        for (u32 k : {0u, 1u, 2u, 4u, 11u}) CHECK(p.piece(k * PIECE, false) && *p.piece(k * PIECE, false) == 7);
        CHECK(!p.piece(3 * PIECE, false) && !p.holds(3 * PIECE));
        file.bad = 0xFFFFFFFF;
        CHECK(p.piece(3 * PIECE, false));
        CHECK(p.counters().misses == file.reads - before);   // every time it was asked
        p.end();
    }
}

/* ---- the console is called ------------------------------------------------------------------ */
struct Ears : Calls {
    char text[300] = "";
    int32_t args[7] = {};
    u32 number = 0;
    const char* end = nullptr;
    int32_t call(uint32_t n, const int32_t a[7], Rv32& game) override {
        number = n;
        memcpy(args, a, sizeof(args));
        char scrap[8] = "";
        CHECK(game.read(static_cast<u32>(a[0]), text, 280));
        static char big[70000];
        CHECK(!game.read(static_cast<u32>(a[0]), big, 60000) && !game.read(0, scrap, 1) && !game.read(0xFFFFFFFF, scrap, 4));
        CHECK(!game.read(MEMORY_AT + 4095, scrap, 2) && game.read(MEMORY_AT + 4095, scrap, 1) && !game.read(MEMORY_AT + 4096, scrap, 1));
        CHECK(!game.write(static_cast<u32>(a[0]), text, 1) && !game.write(MEMORY_AT + 4095, scrap, 2) && !game.write(MEMORY_AT - 1, scrap, 1));
        CHECK(!game.write(MEMORY_AT + 8, scrap, 0xFFFFFFFF) && game.write(MEMORY_AT + 1000, "yes", 4));
        if (end) game.stop(end);
        return 77;
    }
};
static void theConsoleIsCalled() {
    std::vector<uint8_t> data(1400);
    for (size_t i = 0; i < data.size(); ++i) data[i] = static_cast<uint8_t>('a' + i % 26);
    std::vector<u32> c;
    set(c, a0, PROGRAM_AT + 1000);
    for (u32 i = 1; i < 7; ++i) c.push_back(addi(a0 + i, 0, static_cast<i32>(i * 11)));
    c.push_back(addi(a7, 0, 43));
    c.push_back(ECALL);
    c = withRegisters(c);
    const u32 skip = 1000 - static_cast<u32>(c.size() * 4);
    Ears ears;
    Ran r = run(asFile(c, data), 3 * PIECE, 1, &ears);
    CHECK(r.ok && ears.number == 43 && !memcmp(&r.memory[1000], "yes", 4));
    for (int i = 1; i < 7; ++i) CHECK(ears.args[i] == i * 11);
    for (u32 i = 0; i < 280; ++i) CHECK(ears.text[i] == static_cast<char>('a' + (i + skip) % 26));
    CHECK(r.memory[a0 * 4] == 77);
    ears.end = "The card is gone.";
    r = run(asFile(c, data), 3 * PIECE, 1, &ears);
    CHECK(!r.ok && !strcmp(r.why, "The card is gone.") && r.memory[a0 * 4] == 0);
}

/* The console reads as it is called, and throws out what the game read last:
 * the game must not go on reading where that lay. */
struct Reader : Calls {
    int32_t call(uint32_t, const int32_t[7], Rv32& game) override {
        char b[4];
        for (u32 at = 2 * PIECE; at < 20 * PIECE; at += PIECE) CHECK(game.read(PROGRAM_AT + at, b, 4));
        return 0;
    }
};
static void theConsoleReadsBetween() {
    std::vector<u32> c;
    set(c, 8, PROGRAM_AT + PIECE);
    for (int i = 0; i < 4; ++i) {
        c.push_back(load(2, 14, 8, 8));
        c.push_back(ECALL);
        c.push_back(load(2, 15 + static_cast<u32>(i), 8, 8));
    }
    std::vector<uint8_t> f = asFile(withRegisters(c));
    CHECK(f.size() == PIECE);
    f.resize(20 * PIECE);
    for (size_t i = PIECE; i < f.size(); ++i) f[i] = static_cast<uint8_t>(i / PIECE * 16 + i % 13);
    Reader reader;
    const Ran r = run(f, 3 * PIECE, 1, &reader);
    CHECK(r.ok);
    for (u32 i = 14; i < 19; ++i) CHECK(!memcmp(&r.memory[i * 4], &f[PIECE + 8], 4));
}

/* A call that found the card gone is made again, with the same numbers. */
struct Twice : Calls {
    int times = 0;
    int32_t call(uint32_t n, const int32_t a[7], Rv32& game) override {
        CHECK(n == 9 && a[0] == 5 && a[1] == 6);
        if (times++ < 2) game.stop(Rv32::NOT_THERE);
        return 40 + times;
    }
};
static void aCallThatFoundNoCard() {
    Twice twice;
    file.every = 1000000;
    const Ran r = run(asFile(withRegisters({addi(a0, 0, 5), addi(a1, 0, 6), addi(a7, 0, 9), ECALL, addi(a2, a0, 1)})), 3 * PIECE, 1, &twice);
    file.every = 0;
    CHECK(r.ok && twice.times == 3 && r.memory[a0 * 4] == 43 && r.memory[a2 * 4] == 44);
}

/* One that only reads, and does not look at what it is told: where the card
 * was out it is made again, and where it asked for what is not the game's it
 * is told so and the game goes on. */
struct Teller : Calls {
    int times = 0;
    u32 from = 0;
    bool had = false;
    uint8_t text[8] = {};
    int32_t call(uint32_t, const int32_t[7], Rv32& game) override {
        ++times;
        had = game.read(from, text, sizeof(text));
        return times;
    }
};
static void aReadThatFoundNoCard() {
    std::vector<uint8_t> f = asFile(withRegisters({ECALL}));
    f.resize(8 * PIECE, 0);
    for (size_t i = 0; i < 8; ++i) f[5 * PIECE - 4 + i] = static_cast<uint8_t>(60 + i);   // over an edge
    file.reads = 0;
    file.every = 2;
    Teller t;
    t.from = PROGRAM_AT + 5 * PIECE - 4;
    Ran r = run(f, 4 * PIECE, 1, &t);
    CHECK(r.ok && t.had && t.times == 3 && r.memory[a0 * 4] == 3);
    for (uint8_t i = 0; i < 8; ++i) CHECK(t.text[i] == 60 + i);
    file.every = 0;
    for (u32 beyond : {PROGRAM_AT + 8 * PIECE - 4, PROGRAM_AT + 8 * PIECE, 0u, 0xFFFFFFFCu, MEMORY_AT + 4092}) {
        Teller outside;
        outside.from = beyond;
        r = run(f, 4 * PIECE, 1, &outside);
        CHECK(r.ok && !outside.had && outside.times == 1);
    }
    /* Between two calls of the game it is the same, and nothing runs for it. */
    file.bytes = f;
    file.settle();
    Pages pages;
    std::vector<uint8_t> memory(4096);
    Teller idle;
    idle.from = MEMORY_AT;
    CHECK(pages.begin(8 * PIECE, file.sums.data(), 4 * PIECE, 1, file, pc));
    Rv32 game;
    game.begin(pages, memory.data(), 4096, idle, pc);
    for (int turn = 0; turn < 2; ++turn) {
        uint8_t b[4];
        file.gone = 0;
        CHECK(!game.read(PROGRAM_AT + (6 + static_cast<u32>(turn)) * PIECE, b, 4) && game.why() == Rv32::NOT_THERE);
        file.gone = 0xFFFFFFFF;
        const int before = idle.times;
        CHECK(game.goOn() && !game.why() && idle.times == before && game.run(PROGRAM_AT) && idle.times == before + 1);
    }
}

int main() {
    CHECK(sumOf("123456789", 9) == 0xCBF43926);   // the one everybody checks theirs with
    everyInstruction();
    madeUpPrograms();
    readsAcrossAnEdge();
    aLongProgramThroughASmallWindow();
    thePagesAreRight();
    theLoopStays();
    whatCannotBeOpened();
    whatGoesWrongIsSaid();
    theClockSeesAll();
    theTimeBeginsAgain();
    damagedPieces();
    theConsoleIsCalled();
    theConsoleReadsBetween();
    aCallThatFoundNoCard();
    aReadThatFoundNoCard();
    std::printf("vm_rv32: all good\n");
    return 0;
}
