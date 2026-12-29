// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once
#include <stdint.h>
#include <string.h>

#include "ui/Lang.h"

/* The ready-made names a console nearby can be given with one press (issue
 * 283), and how any name of one is shown.
 *
 * READY is the one list: change a line here and in lang/, and nothing else.
 * What is stored is the English word, at most Board::PEER_NAME_MAX letters,
 * and it is translated as it is drawn, so a name chosen in one language is
 * read in the next. A name somebody typed is drawn as they typed it. None of
 * it is ever on the air. */
namespace PeerNames {

constexpr const char* READY[] = {
    Lang::key("Fox"),     Lang::key("Owl"),     Lang::key("Bear"),
    Lang::key("Panda"),   Lang::key("Tiger"),   Lang::key("Otter"),
    Lang::key("Robin"),   Lang::key("Whale"),   Lang::key("Zebra"),
    Lang::key("Kitchen"), Lang::key("Bedroom"), Lang::key("School"),
};
constexpr uint8_t COUNT = sizeof(READY) / sizeof(READY[0]);

/** Which of READY a stored name is, or -1. */
inline int8_t indexOf(const char* name) {
    for (uint8_t i = 0; name != nullptr && i < COUNT; ++i) {
        if (strcmp(name, READY[i]) == 0) return static_cast<int8_t>(i);
    }
    return -1;
}

/** A stored name as it is drawn, now. */
inline const char* shown(const char* name) {
    return indexOf(name) >= 0 ? Lang::tr(name) : name;
}

/** What a console is called: its name as drawn, or its tag with none. */
inline const char* of(const char* name, const char* tag) {
    return name != nullptr && name[0] != '\0' ? shown(name) : tag;
}

}   // namespace PeerNames
