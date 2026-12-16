// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/LangText.h"

#include <string.h>

#include "ui/LangTable.h"

namespace LangText {
namespace {

const uint16_t* s_page = nullptr;

bool continues(char c) { return (static_cast<uint8_t>(c) & 0xC0) == 0x80; }

/* Which neighbour a shape is drawn with. A Hindi vowel sign hangs on the
 * letter before it, except the short i, which is drawn before its letter and
 * so leans on the one after. Cutting on either side of the wrong one leaves
 * half a letter. */
uint8_t glueOf(uint16_t code) {
    if (code < PRIVATE || code >= PRIVATE + LANG_PRIVATE_COUNT) return 0;
    return LANG_PRIVATE_GLUE[code - PRIVATE];
}

}  // namespace

void setPage(const uint16_t* page) { s_page = page; }

uint16_t next(const char*& s) {
    const uint8_t c = static_cast<uint8_t>(*s);
    if (c == 0) return 0;
    ++s;
    if (c < 0x80) return c;
    if (c < 0xC0) return s_page == nullptr ? 0 : s_page[c & 0x3F];
    if (c >= 0xF8) {
        if (!continues(*s)) return 0;
        return static_cast<uint16_t>(PRIVATE + ((c - 0xF8) << 6 | (static_cast<uint8_t>(*s++) & 0x3F)));
    }
    /* A lead byte with too few after it is a character cut short: take what
     * is there with it, or its tail would read as one-byte codes. */
    const uint8_t more = c < 0xE0 ? 1 : (c < 0xF0 ? 2 : 3);
    uint32_t code = c & (0x3F >> more);
    for (uint8_t i = 0; i < more; ++i) {
        if (!continues(*s)) return 0;
        code = code << 6 | (static_cast<uint8_t>(*s++) & 0x3F);
    }
    return code > 0xFFFF ? 0 : static_cast<uint16_t>(code);
}

bool plain(const char* s) {
    for (; *s != '\0'; ++s) {
        if (static_cast<uint8_t>(*s) >= 0x80) return false;
    }
    return true;
}

size_t safeLength(const char* s, size_t maxBytes) {
    const char* p = s;
    size_t safe = 0;
    uint8_t before = 0;   // the glue of the last character read
    while (*p != '\0') {
        const size_t at = static_cast<size_t>(p - s);
        if (at > maxBytes) return safe;
        const uint8_t glue = glueOf(next(p));
        if (!(glue & LANG_GLUE_BEFORE) && !(before & LANG_GLUE_AFTER)) safe = at;
        before = glue;
    }
    const size_t whole = static_cast<size_t>(p - s);
    return whole <= maxBytes ? whole : safe;
}

void copy(char* dst, size_t size, const char* src) {
    if (size == 0) return;
    const size_t n = safeLength(src, size - 1);
    memcpy(dst, src, n);
    dst[n] = '\0';
}

void encode(uint16_t code, char out[4]) {
    uint8_t n = 0;
    auto put = [&](uint32_t b) { out[n++] = static_cast<char>(b); };
    if (code >= PRIVATE && code < PRIVATE + PRIVATE_MAX) {
        put(0xF8 | (code - PRIVATE) >> 6);
        put(0x80 | ((code - PRIVATE) & 0x3F));
    } else if (code < 0x80) {
        put(code);
    } else if (code < 0x800) {
        put(0xC0 | code >> 6);
        put(0x80 | (code & 0x3F));
    } else {
        put(0xE0 | code >> 12);
        put(0x80 | (code >> 6 & 0x3F));
        put(0x80 | (code & 0x3F));
    }
    out[n] = '\0';
}

}  // namespace LangText
