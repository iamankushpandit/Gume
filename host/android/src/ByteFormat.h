// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

/* snprintf() for a format that is not UTF-8, a conversion at a time.
 *
 * A translated format holds the screens' private bytes (src/ui/LangText.h):
 * 80..BF alone, F8..FF before one -- bytes UTF-8 never begins a character
 * with, which is the point of them. Android 7's C library reads a format
 * with mbrtowc() (OpenBSD's vfprintf, android-7.1.2_r1), so at the first
 * such byte snprintf() gives up: it returns -1 and leaves an empty string.
 * Every "Level %u" in Hindi came out as nothing on the Galaxy Tab A (issue
 * 158), while "Best --", put in through "%s", stood: an ARGUMENT is copied
 * byte for byte. Today's bionic reads a format byte by byte, as glibc and
 * newlib do, so only older devices lose the words.
 *
 * format() walks the format itself, copies the text between conversions
 * unchanged, and hands each conversion -- ASCII by construction -- with its
 * one argument to the C library's own snprintf(), passed in as `one`. So the
 * numbers are formatted exactly as before; only the reading of the format
 * changed. It returns what snprintf() returns: the length the whole would
 * have, whether or not it fitted, and the output is always terminated.
 *
 * It knows what the translations use, and C's full set besides: flags,
 * width and precision (and `*` for either), hh h l ll j z t L, and
 * d i u o x X c s p f F e E g G a A %. %n is never honoured. A conversion it
 * cannot read is copied as it stands, as glibc prints one. Positional
 * arguments (%1$s) are not read; no translation uses them, and
 * tools/check_lang.py holds every translation to the English's
 * placeholders in order.
 *
 * Pure: test/host/byte_format_test.cpp, against glibc's snprintf over every
 * format in every language's tables. host/android/src/HostFormatAndroid.cpp
 * is the one caller. */
namespace ByteFormat {

/** Whether any byte of `fmt` is outside ASCII: only then is format() needed. */
inline bool needed(const char* fmt) {
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(fmt); *p; ++p)
        if (*p >= 0x80) return true;
    return false;
}

using One = int (*)(char*, size_t, const char*, ...);

namespace detail {

struct Out {
    char* buf;
    size_t size;
    size_t len = 0;   // what the whole would be
    void put(const char* s, size_t n) {
        if (len + 1 < size) {
            const size_t room = size - 1 - len;
            const size_t k = n < room ? n : room;
            for (size_t i = 0; i < k; ++i) buf[len + i] = s[i];
        }
        len += n;
    }
    char* at() { return len + 1 < size ? buf + len : nullptr; }
    size_t room() const { return len + 1 < size ? size - len : 0; }
};

inline bool isFlag(char c) { return c == '-' || c == '+' || c == ' ' || c == '#' || c == '0' || c == '\''; }
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }

}  // namespace detail

/** As vsnprintf(out, size, fmt, ap), reading the format a byte at a time. */
inline int format(char* out, size_t size, const char* fmt, va_list ap, One one) {
    detail::Out o{out, size};
    char scratch[512];
    const char* p = fmt;
    while (*p) {
        const char* run = p;
        while (*p && *p != '%') ++p;
        if (p > run) o.put(run, static_cast<size_t>(p - run));
        if (!*p) break;

        /* A conversion: % flags width .precision length letter. */
        const char* start = p++;
        char spec[32];
        size_t n = 0;
        spec[n++] = '%';
        bool starW = false, starP = false;
        while (detail::isFlag(*p) && n < 20) spec[n++] = *p++;
        if (*p == '*') { starW = true; spec[n++] = *p++; }
        else while (detail::isDigit(*p) && n < 20) spec[n++] = *p++;
        if (*p == '.') {
            spec[n++] = *p++;
            if (*p == '*') { starP = true; spec[n++] = *p++; }
            else while (detail::isDigit(*p) && n < 24) spec[n++] = *p++;
        }
        /* The length: hh h l ll j z t L. */
        int longs = 0;
        char size_mod = 0;
        while ((*p == 'h' || *p == 'l' || *p == 'j' || *p == 'z' || *p == 't' || *p == 'L') && n < 28) {
            if (*p == 'l') ++longs;
            else if (*p != 'h') size_mod = *p;   // hh and h: the argument is an int anyway
            spec[n++] = *p++;
        }
        const char c = *p;
        if (c == '\0') {   // a % at the very end: printed as it stands
            o.put(start, static_cast<size_t>(p - start));
            break;
        }
        ++p;
        spec[n++] = c;
        spec[n] = '\0';

        int w = 0, pr = 0;
        if (starW) w = va_arg(ap, int);
        if (starP) pr = va_arg(ap, int);
        /* Each conversion is written into place when it fits, and into
         * scratch otherwise, only to learn its length -- what snprintf()
         * answers when the output is short. */
        char* dst = o.at();
        size_t room = o.room();
        if (!dst) { dst = scratch; room = sizeof(scratch); }
#define BF_ONE(...)                                                                 \
    do {                                                                            \
        int r;                                                                      \
        if (starW && starP) r = one(dst, room, spec, w, pr, __VA_ARGS__);           \
        else if (starW) r = one(dst, room, spec, w, __VA_ARGS__);                   \
        else if (starP) r = one(dst, room, spec, pr, __VA_ARGS__);                  \
        else r = one(dst, room, spec, __VA_ARGS__);                                 \
        if (r > 0) o.len += static_cast<size_t>(r);                                 \
    } while (0)

        switch (c) {
        case '%':
            o.put("%", 1);
            break;
        case 'd': case 'i':
            if (size_mod == 'j') BF_ONE(va_arg(ap, intmax_t));
            else if (size_mod == 'z' || size_mod == 't') BF_ONE(va_arg(ap, ptrdiff_t));
            else if (longs >= 2) BF_ONE(va_arg(ap, long long));
            else if (longs == 1) BF_ONE(va_arg(ap, long));
            else BF_ONE(va_arg(ap, int));
            break;
        case 'u': case 'o': case 'x': case 'X':
            if (size_mod == 'j') BF_ONE(va_arg(ap, uintmax_t));
            else if (size_mod == 'z' || size_mod == 't') BF_ONE(va_arg(ap, size_t));
            else if (longs >= 2) BF_ONE(va_arg(ap, unsigned long long));
            else if (longs == 1) BF_ONE(va_arg(ap, unsigned long));
            else BF_ONE(va_arg(ap, unsigned));
            break;
        case 'c':
            BF_ONE(va_arg(ap, int));
            break;
        case 's': {
            const char* s = va_arg(ap, const char*);
            if (!starW && !starP && n == 2) {   // plain %s: copied, as the library would
                if (!s) s = "(null)";
                size_t k = 0;
                while (s[k]) ++k;
                o.put(s, k);
            } else {
                BF_ONE(s);
            }
            break;
        }
        case 'p':
            BF_ONE(va_arg(ap, void*));
            break;
        case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
            if (size_mod == 'L') BF_ONE(va_arg(ap, long double));
            else BF_ONE(va_arg(ap, double));
            break;
        case 'n':
            (void)va_arg(ap, void*);   // never written through
            break;
        default:   // not a conversion: the text, as glibc prints it
            o.put(start, static_cast<size_t>(p - start));
            break;
        }
#undef BF_ONE
    }
    if (size > 0) out[o.len < size ? o.len : size - 1] = '\0';
    return static_cast<int>(o.len);
}

}  // namespace ByteFormat
