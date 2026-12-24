// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HostLangUtf8.h"

#include <cstring>
#include <vector>

#include "ui/LangText.h"

namespace HostLangUtf8 {
namespace {

void put(std::string& out, uint32_t code) {
    if (code < 0x80) {
        out += static_cast<char>(code);
    } else if (code < 0x800) {
        out += static_cast<char>(0xC0 | code >> 6);
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else {
        out += static_cast<char>(0xE0 | code >> 12);
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    }
}

/* Compares word i's shapes with `run` from `at`, as far as the word goes:
 * <0 the word sorts first, 0 the run starts with it, >0 it sorts after. */
int compareWord(uint32_t i, const std::vector<uint16_t>& run, size_t at) {
    const uint32_t from = HOST_LANG_WORD_SHAPES_AT[i];
    const uint32_t to = HOST_LANG_WORD_SHAPES_AT[i + 1];
    for (uint32_t k = from; k < to; ++k) {
        const size_t r = at + (k - from);
        if (r >= run.size()) return 1;               // the word is longer than what is left
        if (HOST_LANG_WORD_SHAPES[k] != run[r]) return HOST_LANG_WORD_SHAPES[k] < run[r] ? -1 : 1;
    }
    return 0;
}

/* The longest word the run starts with at `at`: its index, or -1. The table
 * is sorted, so every word that is a prefix of the run sorts at or before
 * the run itself; walk back from there. */
long longestAt(const std::vector<uint16_t>& run, size_t at) {
    uint32_t lo = 0, hi = HOST_LANG_WORD_COUNT;
    while (lo < hi) {   // the first word that sorts after the run
        const uint32_t mid = lo + (hi - lo) / 2;
        const uint32_t from = HOST_LANG_WORD_SHAPES_AT[mid];
        const uint32_t to = HOST_LANG_WORD_SHAPES_AT[mid + 1];
        bool after = false, decided = false;
        for (uint32_t k = from; k < to && !decided; ++k) {
            const size_t r = at + (k - from);
            if (r >= run.size()) { after = true; decided = true; break; }
            if (HOST_LANG_WORD_SHAPES[k] != run[r]) {
                after = HOST_LANG_WORD_SHAPES[k] > run[r];
                decided = true;
            }
        }
        if (after) hi = mid; else lo = mid + 1;
    }
    long best = -1;
    uint32_t bestLen = 0;
    /* Prefixes of the run sort just before it, among words that share their
     * first shape; stop once the first shape differs. */
    for (uint32_t i = lo; i-- > 0;) {
        const uint32_t from = HOST_LANG_WORD_SHAPES_AT[i];
        if (HOST_LANG_WORD_SHAPES[from] != run[at]) break;
        if (compareWord(i, run, at) == 0) {
            const uint32_t len = HOST_LANG_WORD_SHAPES_AT[i + 1] - from;
            if (len > bestLen) { best = static_cast<long>(i); bestLen = len; }
        }
    }
    return best;
}

void flush(std::string& out, std::vector<uint16_t>& run) {
    size_t at = 0;
    while (at < run.size()) {
        const long w = longestAt(run, at);
        if (w < 0) {   // a shape no word starts with: nothing to say for it
            ++at;
            continue;
        }
        const uint32_t i = static_cast<uint32_t>(w);
        out.append(HOST_LANG_WORD_TEXT + HOST_LANG_WORD_TEXT_AT[i],
                   HOST_LANG_WORD_TEXT_AT[i + 1] - HOST_LANG_WORD_TEXT_AT[i]);
        at += HOST_LANG_WORD_SHAPES_AT[i + 1] - HOST_LANG_WORD_SHAPES_AT[i];
    }
    run.clear();
}

}  // namespace

std::string of(const char* text) {
    std::string out;
    if (text == nullptr) return out;
    if (LangText::plain(text)) return text;
    out.reserve(strlen(text) * 2);
    std::vector<uint16_t> run;
    const char* s = text;
    while (*s != '\0') {
        const uint16_t code = LangText::next(s);
        if (code >= LangText::PRIVATE && code < LangText::PRIVATE + LangText::PRIVATE_MAX) {
            run.push_back(static_cast<uint16_t>(code - LangText::PRIVATE));
            continue;
        }
        flush(out, run);
        if (code != 0) put(out, code);
    }
    flush(out, run);
    return out;
}

}   // namespace HostLangUtf8
