// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* snprintf() and vsnprintf() for the Android build, so a translated format
 * comes out on Android 7 as it does everywhere else.
 *
 * A translated format holds bytes that are not UTF-8 (src/ui/LangText.h),
 * and Android 7's C library reads a format with mbrtowc(): at the first such
 * byte it returns -1 and writes nothing. On the Galaxy Tab A every "Level %u"
 * in Hindi was empty, and Math's header showed "Best --" alone -- the one
 * line whose words came in as an argument (issue 158). The firmware is
 * right to pass a translated format; this is the C library's to answer, so
 * it is answered here, under src/, which does not change.
 *
 * CMakeLists.txt links the four names the compiler may call -- snprintf and
 * vsnprintf, and the _chk forms FORTIFY turns them into -- to these
 * (-Wl,--wrap=...). An ASCII format goes straight to the library, untouched;
 * one with any other byte is read by ByteFormat::format(), which gives each
 * conversion to the library on its own. See ByteFormat.h. */

#include <cstdarg>
#include <cstdlib>
#include <cstdio>

#include "ByteFormat.h"

extern "C" {

int __real_snprintf(char*, size_t, const char*, ...);
int __real_vsnprintf(char*, size_t, const char*, va_list);
int __real___snprintf_chk(char*, size_t, int, size_t, const char*, ...);
int __real___vsnprintf_chk(char*, size_t, int, size_t, const char*, va_list);

int __wrap_vsnprintf(char* dst, size_t size, const char* fmt, va_list ap) {
    if (!fmt || !ByteFormat::needed(fmt)) return __real_vsnprintf(dst, size, fmt, ap);
    va_list mine;
    va_copy(mine, ap);
    const int n = ByteFormat::format(dst, size, fmt, mine, __real_snprintf);
    va_end(mine);
    return n;
}

int __wrap_snprintf(char* dst, size_t size, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = __wrap_vsnprintf(dst, size, fmt, ap);
    va_end(ap);
    return n;
}

/* FORTIFY's forms: the same, after the check they exist for -- a size
 * larger than the buffer the compiler saw is a bug the library stops. */
int __wrap___vsnprintf_chk(char* dst, size_t size, int flags, size_t dstLen, const char* fmt,
                           va_list ap) {
    if (!fmt || !ByteFormat::needed(fmt)) return __real___vsnprintf_chk(dst, size, flags, dstLen, fmt, ap);
    if (size > dstLen) abort();
    return __wrap_vsnprintf(dst, size, fmt, ap);
}

int __wrap___snprintf_chk(char* dst, size_t size, int flags, size_t dstLen, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = __wrap___vsnprintf_chk(dst, size, flags, dstLen, fmt, ap);
    va_end(ap);
    return n;
}

}   // extern "C"
