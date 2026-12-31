// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/Lang.h"

#include <string.h>

#include "ui/LangTable.h"
#include "ui/LangText.h"

namespace Lang {
namespace {

struct Names {
    const char* english;
    const char* own;
};

constexpr Names NAMES[COUNT] = {
    {"English", "English"},
    {"Spanish", "Espa\303\261ol"},
    {"French", "Fran\303\247ais"},
    {"Hindi", LANG_HINDI_NAME},
    {"Russian", "\320\240\321\203\321\201\321\201\320\272\320\270\320\271"},
    {"Portuguese", "Portugu\303\252s"},
};

Id s_current = Id::English;
const LangStrings* s_strings = nullptr;   // null in English

const Names& names(Id id) {
    return NAMES[id < Id::Count ? static_cast<uint8_t>(id) : 0];
}

/* FNV-1a, as tools/gen_lang.py computes it. A context is hashed in front of
 * its string with gettext's separator, so "a button" + "Set" and "Set" are
 * two strings. */
constexpr uint32_t HASH_START = 2166136261u;
uint32_t hashOn(uint32_t h, const char* s) {
    for (; *s != '\0'; ++s) {
        h = (h ^ static_cast<uint8_t>(*s)) * 16777619u;
    }
    return h;
}

/* The translation filed under `hash`, or null: not in the table, or in it as
 * the same words as the English. */
const char* find(uint32_t hash) {
    uint16_t lo = 0, hi = LANG_STRING_COUNT;
    while (lo < hi) {
        const uint16_t mid = static_cast<uint16_t>((lo + hi) / 2);
        if (LANG_HASHES[mid] < hash) lo = static_cast<uint16_t>(mid + 1);
        else hi = mid;
    }
    if (lo >= LANG_STRING_COUNT || LANG_HASHES[lo] != hash) return nullptr;
    const char* p = s_strings->pool + s_strings->blocks[lo / LANG_BLOCK];
    for (uint8_t skip = lo % LANG_BLOCK; skip > 0; --skip) p += strlen(p) + 1;
    return *p != '\0' ? p : nullptr;
}

}  // namespace

const char* englishName(Id id) { return names(id).english; }
const char* ownName(Id id) { return names(id).own; }

bool available(Id id) { return id < Id::Count; }

Id current() { return s_current; }
void setCurrent(Id id) {
    s_current = available(id) ? id : Id::English;
    s_strings = s_current == Id::English ? nullptr
                                         : &LANG_STRINGS[static_cast<uint8_t>(s_current) - 1];
    LangText::setPage(s_strings != nullptr ? s_strings->page : nullptr);
}

const char* tr(const char* english) {
    if (s_strings == nullptr || english == nullptr) return english;
    const char* found = find(hashOn(HASH_START, english));
    return found != nullptr ? found : english;
}

const char* trc(const char* context, const char* english) {
    if (s_strings == nullptr || english == nullptr) return english;
    const char* found = find(hashOn(hashOn(hashOn(HASH_START, context), "\004"), english));
    return found != nullptr ? found : english;
}

void nthWord(const char* list, uint8_t n, char* out, size_t size) {
    if (size == 0) return;
    for (; n > 0 && *list != '\0'; ++list) {
        if (*list == ' ') --n;
    }
    size_t length = 0;
    while (list[length] != '\0' && list[length] != ' ') ++length;
    if (length >= size) length = LangText::safeLength(list, size - 1);
    memcpy(out, list, length);
    out[length] = '\0';
}

bool tall() { return s_strings != nullptr && s_strings->tall; }

int16_t lineHeight(uint8_t font) {
    const uint8_t i = font == 1 ? 0 : (font == 2 ? 1 : 2);
    constexpr uint8_t CELL[LANG_FONTS] = {8, 16, 26};
    return static_cast<int16_t>(CELL[i] +
                                (tall() ? LANG_TALL_ABOVE[i] + LANG_TALL_BELOW[i] : 0));
}

int16_t above(uint8_t font) {
    const uint8_t i = font == 1 ? 0 : (font == 2 ? 1 : 2);
    return tall() ? LANG_TALL_ABOVE[i] : 0;
}

int16_t below(uint8_t font) {
    const uint8_t i = font == 1 ? 0 : (font == 2 ? 1 : 2);
    return tall() ? LANG_TALL_BELOW[i] : 0;
}

/* The generator files every title a second time under this context: its place
 * in three digits, then its letter. */
int16_t sortRank(const char* title, uint16_t& letter) {
    const char* filed = trc("sort", title);
    if (filed == title || filed == nullptr) return -1;
    int16_t rank = 0;
    for (uint8_t i = 0; i < 3; ++i) rank = static_cast<int16_t>(rank * 10 + (*filed++ - '0'));
    letter = LangText::next(filed);
    return rank;
}

}  // namespace Lang
