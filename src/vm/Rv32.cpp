// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "vm/Rv32.h"

#include <cmath>
#include <cstring>

/* What makes it quick on a small chip:
 *   - from one instruction straight to the next one's code (labels as
 *     values), by a table over bits 2-6 and 12-14: 256 places;
 *   - a branch inside the piece only moves a pointer: no address is made and
 *     nothing is looked up;
 *   - the piece of fixed data read last is remembered here, so a table is
 *     read without a call.
 *
 * Built for speed although the rest of the firmware is built for size: this
 * one loop is where a card game spends its time. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O2")
#endif

namespace Vm {

namespace {

typedef uint32_t __attribute__((may_alias)) Word;

constexpr uint32_t LEAVE = 0x0FFFFFF0;   // where the game's function returns to
constexpr uint32_t NOWHERE = 1;          // no piece begins there
constexpr const char* NO_START = "it jumped to where no instruction starts";

/* The one "no number" there is, whatever this chip makes of it. */
inline float one(float v) { return v == v ? v : __builtin_nanf(""); }

__attribute__((noinline)) int32_t whole(float v) {   // the nearest there is, never undefined
    if (!(v < 2147483648.0f)) return 0x7FFFFFFF;     // too large, or no number
    if (v < -2147483648.0f) return static_cast<int32_t>(0x80000000u);
    return static_cast<int32_t>(v);
}
__attribute__((noinline)) uint32_t wholeUp(float v) {
    if (!(v < 4294967296.0f)) return 0xFFFFFFFFu;
    return v < 0 ? 0u : static_cast<uint32_t>(v);
}

}  // namespace

const char Rv32::TOO_LONG[] = "one call of it took longer than three seconds";
const char Rv32::NOT_THERE[] = "a piece of it could not be read from the card";

void Rv32::begin(Pages& pages, uint8_t* memory, uint32_t memoryBytes, Calls& calls, Env& env) {
    pages_ = &pages;
    memory_ = memory;
    memoryBytes_ = memoryBytes;
    calls_ = &calls;
    env_ = &env;
    why_ = nullptr;
    where_ = LEAVE;   // nothing to go on with yet
}

bool Rv32::run(uint32_t at, int32_t number) {
    if (why_) return false;
    memset(x_, 0, sizeof(x_));
    memset(f_, 0, sizeof(f_));
    x_[1] = LEAVE;
    x_[2] = (MEMORY_AT + memoryBytes_) & ~15u;
    x_[10] = static_cast<uint32_t>(number);
    began_ = env_->micros();
    go(at);
    return !why_;
}

bool Rv32::goOn() {
    if (why_ != NOT_THERE) return false;
    why_ = nullptr;
    began_ = env_->micros();
    go(where_);
    return !why_;
}

bool Rv32::read(uint32_t at, void* dst, uint32_t n) {
    const uint32_t in = at - MEMORY_AT;
    if (in < memoryBytes_) {
        if (n > memoryBytes_ - in) return false;
        memcpy(dst, memory_ + in, n);
        return true;
    }
    const uint32_t c = at - PROGRAM_AT;
    if (!pages_ || c >= pages_->bytes() || n > pages_->bytes() - c) return false;
    if (pages_->copy(c, dst, n)) return true;
    stop(NOT_THERE);
    return false;
}

bool Rv32::write(uint32_t at, const void* src, uint32_t n) {
    const uint32_t in = at - MEMORY_AT;
    if (in >= memoryBytes_ || n > memoryBytes_ - in) return false;
    memcpy(memory_ + in, src, n);
    return true;
}

__attribute__((noinline)) bool Rv32::late() {
    if (!env_->keepGoing()) why_ = "it was stopped";
    else if (env_->micros() - began_ > LONGEST_US) why_ = TOO_LONG;
    return why_ != nullptr;
}

/* A read of fixed data that is not in the piece read last, or crosses its
 * edge. Not inlined, so that the loop keeps its registers. */
__attribute__((noinline)) bool Rv32::far(uint32_t c, uint32_t n, uint32_t& v, uint32_t& base, const uint8_t*& bytes) {
    const uint32_t misses = pages_->counters().misses, in = c % PIECE;
    v = 0;
    if (c >= pages_->bytes() || pages_->bytes() - c < n) {
        why_ = "it read outside its program and its memory";
        return false;
    }
    bool have = true;
    if (in + n > PIECE) {
        base = NOWHERE;
        have = pages_->copy(c, &v, n);
    } else if (const uint8_t* p = pages_->piece(c, true)) {
        base = c - in;
        bytes = p;
        memcpy(&v, p + in, n);
    } else {
        have = false;
    }
    if (!have) {
        why_ = NOT_THERE;
        return false;
    }
    return pages_->counters().misses == misses || !late();
}

void Rv32::go(uint32_t pc) {
#define RV_4(l) l, l, l, l
#define RV_8(l) RV_4(l), RV_4(l)
    /* By bits 12-14, then 2-6: eight rows of what an instruction is. */
#define RV_ROW(load, flw, imm, store, fsw, op, branch, jalr)                                                         \
    load, flw, &&none, &&fence, imm, &&auipc, &&none, &&none, store, fsw, &&none, &&none, op, &&lui, &&none, &&none, \
    &&fmadd, &&fmsub, &&fnmsub, &&fnmadd, &&fop, &&none, &&none, &&none, branch, jalr, &&none, &&jal, &&ecall, &&none, &&none, &&none
    static const void* const TABLE[256] = {
        RV_ROW(&&lb, &&none, &&addi, &&sb, &&none, &&op0, &&beq, &&jalr),
        RV_ROW(&&lh, &&none, &&slli, &&sh, &&none, &&op1, &&bne, &&none),
        RV_ROW(&&lw, &&flw, &&slti, &&sw, &&fsw, &&op2, &&none, &&none),
        RV_ROW(&&none, &&none, &&sltiu, &&none, &&none, &&op3, &&none, &&none),
        RV_ROW(&&lbu, &&none, &&xori, &&none, &&none, &&op4, &&blt, &&none),
        RV_ROW(&&lhu, &&none, &&srli, &&none, &&none, &&op5, &&bge, &&none),
        RV_ROW(&&none, &&none, &&ori, &&none, &&none, &&op6, &&bltu, &&none),
        RV_ROW(&&none, &&none, &&andi, &&none, &&none, &&op7, &&bgeu, &&none),
    };
#undef RV_ROW
#undef RV_4
#undef RV_8
    uint32_t* const x = x_;
    float* const f = f_;
    uint8_t* const memory = memory_;
    Pages& pages = *pages_;
    const uint32_t memoryBytes = memoryBytes_;
    constexpr uint32_t MASK = PIECE - 1, HERE = PIECE / 4;
    const Word* first = nullptr;       // the piece the program is in
    const Word* ip = nullptr;          // the next instruction
    const Word* end = nullptr;
    uint32_t base = NOWHERE, dataBase = NOWHERE, w = 0, v = 0, turns = 4096;
    const uint8_t* data = nullptr;

#define RD x[(w >> 7) & 31]
#define A x[(w >> 15) & 31]
#define B x[(w >> 20) & 31]
#define FD f[(w >> 7) & 31]
#define FA f[(w >> 15) & 31]
#define FB f[(w >> 20) & 31]
#define FC f[w >> 27]
#define IMM static_cast<uint32_t>(static_cast<int32_t>(w) >> 20)
#define S(value) static_cast<int32_t>(value)
#define SIGN(bit) (S(w) >> 31 & -(1 << (bit)))
#define PC (base + static_cast<uint32_t>(ip - first) * 4 - 4)
#define BAD(text) do { why_ = text; pc = PC; goto done; } while (0)
#define NEXT                                              \
    do {                                                  \
        x[0] = 0;                                         \
        if (ip == end) goto over;                         \
        w = *ip++;                                        \
        goto *TABLE[((w >> 2) & 31) | ((w >> 7) & 0xE0)]; \
    } while (0)
#define SET(value) do { RD = (value); NEXT; } while (0)
#define BRANCH(is)                                                                                     \
do {                                                                                                   \
    if (is) {                                                                                          \
        const int32_t by = SIGN(12) | S((w << 4) & 0x800) | S((w >> 20) & 0x7E0) | S((w >> 7) & 0x1E); \
        if (by & 3) BAD(NO_START);                                                                     \
        const uint32_t to = static_cast<uint32_t>(ip - first) - 1 + static_cast<uint32_t>(by >> 2);    \
        if (to < HERE && --turns) { ip = first + to; NEXT; }                                           \
        pc = base + to * 4;                                                                            \
        goto jump;                                                                                     \
    }                                                                                                  \
    NEXT;                                                                                              \
} while (0)

jump:
    if (turns == 0 || --turns == 0) {
        turns = 4096;
        if (late()) goto done;
    }
    if (pc & 3) { why_ = NO_START; goto done; }
    if ((pc & ~MASK) != base) {
        if (pc == LEAVE) goto done;
        const uint32_t in = pc - PROGRAM_AT;
        if (in >= pages.bytes()) { why_ = "it jumped out of its program"; goto done; }
        const uint32_t misses = pages.counters().misses;
        const uint8_t* p = pages.piece(in, false);
        if (!p) { why_ = NOT_THERE; goto done; }
        if (pages.counters().misses != misses && late()) goto done;
        first = reinterpret_cast<const Word*>(p);
        base = pc & ~MASK;
        end = first + HERE;
    }
    ip = first + (pc & MASK) / 4;
    NEXT;
over:                       // past the piece's last instruction
    pc = base + PIECE;
    goto jump;

lui: SET(w & 0xFFFFF000u);
auipc: SET(PC + (w & 0xFFFFF000u));
fence: NEXT;
addi: SET(A + IMM);
slti: SET(S(A) < S(IMM));
sltiu: SET(A < IMM);
xori: SET(A ^ IMM);
ori: SET(A | IMM);
andi: SET(A & IMM);
slli: if (w >> 25) goto none; SET(A << ((w >> 20) & 31));
srli:
    if ((w >> 25) & 0x5F) goto none;
    if (w >> 30) SET(static_cast<uint32_t>(S(A) >> ((w >> 20) & 31)));
    SET(A >> ((w >> 20) & 31));
#define PLAIN if ((w >> 25) != 0) { if ((w >> 25) != 1) goto none; goto muldiv; }
op0:
    if ((w >> 25) == 0) SET(A + B);
    if ((w >> 25) == 1) SET(A * B);
    if ((w >> 25) == 32) SET(A - B);
    goto none;
op1: PLAIN SET(A << (B & 31));
op2: PLAIN SET(S(A) < S(B));
op3: PLAIN SET(A < B);
op4: PLAIN SET(A ^ B);
op5:
    if ((w >> 25) == 32) SET(static_cast<uint32_t>(S(A) >> (B & 31)));
    PLAIN SET(A >> (B & 31));
op6: PLAIN SET(A | B);
op7: PLAIN SET(A & B);
#undef PLAIN
muldiv: {
    const uint32_t a = A, b = B;
    switch ((w >> 12) & 7) {
        case 1: SET(static_cast<uint32_t>(static_cast<int64_t>(S(a)) * S(b) >> 32));
        case 2: SET(static_cast<uint32_t>(static_cast<int64_t>(S(a)) * static_cast<int64_t>(static_cast<uint64_t>(b)) >> 32));
        case 3: SET(static_cast<uint32_t>(static_cast<uint64_t>(a) * b >> 32));
        case 4: SET(!b ? 0xFFFFFFFFu : a == 0x80000000u && b == 0xFFFFFFFFu ? a : static_cast<uint32_t>(S(a) / S(b)));
        case 5: SET(!b ? 0xFFFFFFFFu : a / b);
        case 6: SET(!b ? a : a == 0x80000000u && b == 0xFFFFFFFFu ? 0 : static_cast<uint32_t>(S(a) % S(b)));
        default: SET(!b ? a : a % b);
    }
}

/* Reads. `at` in the game's memory first; then the piece of fixed data
 * read last; then far(). */
#define LOAD(n, near, get)                                                                     \
do {                                                                                           \
    const uint32_t at = A + IMM, in = at - MEMORY_AT;                                          \
    if (in < memoryBytes && memoryBytes - in >= (n)) { const uint8_t* p = memory + in; near; } \
    const uint32_t c = at - PROGRAM_AT;                                                        \
    if ((c & ~MASK) == dataBase && (c & MASK) + (n) <= PIECE) {                                \
        const uint8_t* p = data + (c & MASK);                                                  \
        near;                                                                                  \
    }                                                                                          \
    if (!far(c, n, v, dataBase, data)) { pc = PC; goto done; }                                 \
    get;                                                                                       \
} while (0)
#define WORD(p) (reinterpret_cast<uintptr_t>(p) & 3 ? (memcpy(&v, p, 4), v) : *reinterpret_cast<const Word*>(p))
#define HALF(p) (p[0] | static_cast<uint32_t>(p[1]) << 8)
lb: LOAD(1, SET(static_cast<uint32_t>(static_cast<int8_t>(*p))), SET(static_cast<uint32_t>(static_cast<int8_t>(v))));
lbu: LOAD(1, SET(*p), SET(v));
lh: LOAD(2, SET(static_cast<uint32_t>(static_cast<int16_t>(HALF(p)))), SET(static_cast<uint32_t>(static_cast<int16_t>(v))));
lhu: LOAD(2, SET(HALF(p)), SET(v));
lw: LOAD(4, SET(WORD(p)), SET(v));
flw: LOAD(4, { v = WORD(p); memcpy(&FD, &v, 4); NEXT; }, { memcpy(&FD, &v, 4); NEXT; });
#undef LOAD

#define STORE(n, put)                                                                                   \
do {                                                                                                    \
    const uint32_t in = A + ((static_cast<uint32_t>(S(w) >> 20) & ~31u) | ((w >> 7) & 31)) - MEMORY_AT; \
    if (in >= memoryBytes || memoryBytes - in < (n)) BAD("it wrote outside its memory");                \
    uint8_t* const p = memory + in;                                                                     \
    put;                                                                                                \
    NEXT;                                                                                               \
} while (0)
sb: STORE(1, *p = static_cast<uint8_t>(B));
sh: STORE(2, { p[0] = static_cast<uint8_t>(B); p[1] = static_cast<uint8_t>(B >> 8); });
sw: STORE(4, { if (in & 3) memcpy(p, &B, 4); else *reinterpret_cast<Word*>(p) = B; });
fsw: STORE(4, memcpy(p, &FB, 4));
#undef STORE

beq: BRANCH(A == B);
bne: BRANCH(A != B);
blt: BRANCH(S(A) < S(B));
bge: BRANCH(S(A) >= S(B));
bltu: BRANCH(A < B);
bgeu: BRANCH(A >= B);
jal: {
    const int32_t by = SIGN(20) | S(w & 0xFF000) | S((w >> 9) & 0x800) | S((w >> 20) & 0x7FE);
    if (by & 3) BAD(NO_START);
    const uint32_t to = static_cast<uint32_t>(ip - first) - 1 + static_cast<uint32_t>(by >> 2);
    RD = base + static_cast<uint32_t>(ip - first) * 4;
    if (to < HERE && --turns) { ip = first + to; NEXT; }
    pc = base + to * 4;
    goto jump;
}
jalr: {
    const uint32_t to = (A + IMM) & ~1u;
    RD = base + static_cast<uint32_t>(ip - first) * 4;
    pc = to;
    goto jump;
}
ecall: {
    if (w != 0x73) goto none;   // ebreak, and the control registers
    int32_t args[7];
    memcpy(args, x + 10, sizeof(args));
    const int32_t said = calls_->call(x[17], args, *this);
    if (why_ == NOT_THERE) { pc = PC; goto done; }   // to be asked again, with what it was given
    x[10] = static_cast<uint32_t>(said);
    pc = base + static_cast<uint32_t>(ip - first) * 4;
    if (why_ || late()) goto done;
    dataBase = NOWHERE;   // the console may have read some; the program's own piece stays
    NEXT;
}

#define FUSED(a, b, c) do { if (w & 0x06000000) goto none; FD = one(__builtin_fmaf(a, b, c)); NEXT; } while (0)
fmadd: FUSED(FA, FB, FC);
fmsub: FUSED(FA, FB, -FC);
fnmsub: FUSED(-FA, FB, FC);
fnmadd: FUSED(-FA, FB, -FC);
#undef FUSED
fop: {
    const uint32_t kind = (w >> 12) & 7;
    switch (w >> 25) {
        case 0x00: FD = one(FA + FB); NEXT;
        case 0x04: FD = one(FA - FB); NEXT;
        case 0x08: FD = one(FA * FB); NEXT;
        case 0x0C: FD = one(FA / FB); NEXT;
        case 0x2C: if ((w >> 20) & 31) goto none; FD = one(__builtin_sqrtf(FA)); NEXT;
        case 0x10: {
            uint32_t a, b;
            memcpy(&a, &FA, 4);
            memcpy(&b, &FB, 4);
            if (kind > 2) goto none;
            a = (a & 0x7FFFFFFF) | ((kind == 0 ? b : kind == 1 ? ~b : a ^ b) & 0x80000000u);
            memcpy(&FD, &a, 4);
            NEXT;
        }
        case 0x14: {
            const float a = FA, b = FB;
            if (kind > 1) goto none;
            FD = a != a && b != b ? one(a) : a != a ? b : b != b ? a : kind == 0 ? (a < b || (a == b && std::signbit(a)) ? a : b)
                                                   : (a > b || (a == b && !std::signbit(a)) ? a : b);
            NEXT;
        }
        case 0x50:
            if (kind == 0) SET(FA <= FB);
            if (kind == 1) SET(FA < FB);
            if (kind == 2) SET(FA == FB);
            goto none;
        case 0x60: {
            float a = FA;
            if ((w >> 21) & 15) goto none;   // to 64 bits
            if (kind == 2) a = std::floor(a);
            else if (kind == 3) a = std::ceil(a);
            else if (kind == 4) a = std::round(a);
            else if (kind == 5 || kind == 6) goto none;
            else if (kind != 1) a = std::nearbyint(a);
            SET(((w >> 20) & 31) == 0 ? static_cast<uint32_t>(whole(a)) : wholeUp(a));
        }
        case 0x68: if ((w >> 21) & 15) goto none; FD = ((w >> 20) & 31) == 0 ? static_cast<float>(S(A)) : static_cast<float>(A); NEXT;
        case 0x70: {
            uint32_t a;
            memcpy(&a, &FA, 4);
            if (kind > 1 || ((w >> 20) & 31)) goto none;
            if (kind == 0) SET(a);
            const uint32_t e = (a >> 23) & 255, m = a & 0x7FFFFF, neg = a >> 31;
            SET(e == 255 ? (m ? (m >> 22 ? 512u : 256u) : neg ? 1u : 128u)
                : e      ? (neg ? 2u : 64u)
                : m      ? (neg ? 4u : 32u)
                         : (neg ? 8u : 16u));
        }
        case 0x78: if (kind || ((w >> 20) & 31)) goto none; { const uint32_t a = A; memcpy(&FD, &a, 4); NEXT; }
        default: goto none;
    }
}
none: BAD("it holds an instruction this console has not");
done:
    where_ = pc;
#undef RD
#undef A
#undef B
#undef FD
#undef FA
#undef FB
#undef FC
#undef IMM
#undef S
#undef SIGN
#undef PC
#undef BAD
#undef NEXT
#undef SET
#undef BRANCH
#undef WORD
#undef HALF
}

}  // namespace Vm
