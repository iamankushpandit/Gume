// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a compiler calls by itself when it makes RISC-V: copying and clearing,
 * and dividing 64-bit numbers. Linked into every game in pieces
 * (tools/pack_rv.py); a game that has its own keeps its own. */
#include <stddef.h>
#include <stdint.h>

#define OURS __attribute__((weak))

OURS void* memcpy(void* to, const void* from, size_t n) {
    uint8_t* d = to;
    const uint8_t* s = from;
    if ((((uintptr_t)d | (uintptr_t)s) & 3) == 0) {
        for (; n >= 4; n -= 4, d += 4, s += 4) *(uint32_t*)d = *(const uint32_t*)s;
    }
    while (n--) *d++ = *s++;
    return to;
}

OURS void* memset(void* to, int value, size_t n) {
    uint8_t* d = to;
    for (; n && ((uintptr_t)d & 3); --n) *d++ = (uint8_t)value;
    const uint32_t four = (uint8_t)value * 0x01010101u;
    for (; n >= 4; n -= 4, d += 4) *(uint32_t*)d = four;
    while (n--) *d++ = (uint8_t)value;
    return to;
}

OURS void* memmove(void* to, const void* from, size_t n) {
    uint8_t* d = to;
    const uint8_t* s = from;
    if (d <= s || d >= s + n) return memcpy(to, from, n);
    while (n--) d[n] = s[n];
    return to;
}

OURS int memcmp(const void* a, const void* b, size_t n) {
    const uint8_t *x = a, *y = b;
    for (; n; --n, ++x, ++y) if (*x != *y) return *x - *y;
    return 0;
}

static uint64_t divide(uint64_t a, uint64_t b, uint64_t* left) {
    uint64_t q = 0, r = 0;
    for (int i = 63; i >= 0; --i) {
        const uint64_t over = r >> 63;
        r = r << 1 | (a >> i & 1);
        if (over || r >= b) {
            r -= b;
            q |= 1ull << i;
        }
    }
    *left = r;
    return q;
}

OURS uint64_t __udivdi3(uint64_t a, uint64_t b) { uint64_t r; return divide(a, b, &r); }
OURS uint64_t __umoddi3(uint64_t a, uint64_t b) { uint64_t r; divide(a, b, &r); return r; }
OURS int64_t __divdi3(int64_t a, int64_t b) {
    uint64_t r;
    const uint64_t q = divide(a < 0 ? 0 - (uint64_t)a : (uint64_t)a, b < 0 ? 0 - (uint64_t)b : (uint64_t)b, &r);
    return (int64_t)((a < 0) != (b < 0) ? 0 - q : q);
}
OURS int64_t __moddi3(int64_t a, int64_t b) {
    uint64_t r;
    divide(a < 0 ? 0 - (uint64_t)a : (uint64_t)a, b < 0 ? 0 - (uint64_t)b : (uint64_t)b, &r);
    return (int64_t)(a < 0 ? 0 - r : r);
}
