// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/Lang.h"

namespace Lang {
namespace {

struct Names {
    const char* english;
    const char* own;
};

constexpr Names NAMES[COUNT] = {
    {"English", "English"},
    {"Spanish", "Espa\xC3\xB1ol"},
    {"French", "Fran\xC3\xA7" "ais"},
    {"Hindi", "\xE0\xA4\xB9\xE0\xA4\xBF\xE0\xA4\xA8\xE0\xA5\x8D\xE0\xA4\xA6\xE0\xA5\x80"},
    {"Russian", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9"},
};

Id s_current = Id::English;

const Names& names(Id id) {
    return NAMES[id < Id::Count ? static_cast<uint8_t>(id) : 0];
}

}  // namespace

const char* englishName(Id id) { return names(id).english; }
const char* ownName(Id id) { return names(id).own; }

/* English is the source. No other language's strings are in the image yet. */
bool available(Id id) { return id == Id::English; }

Id current() { return s_current; }
void setCurrent(Id id) { s_current = available(id) ? id : Id::English; }

const char* tr(const char* english) { return english; }

}  // namespace Lang
