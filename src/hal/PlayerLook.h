// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.
#pragma once

/* A player's own theme and screen saver, given by the administrator.
 *
 * One number per player in NVS, "p<N>_look": the theme in the low byte and
 * the saver in the high one, each stored plus one so that 0 is "the
 * console's own" (Board::themeMode(), Board::saverStyle()). A player with no
 * key has neither, so the key costs an NVS entry only once something has
 * been given; it is a "p<N>_" key, so removing a player clears it and moves
 * the later players' with them like the rest of their data.
 *
 * Guest and the administrator have no look of their own: they see the
 * console's, which the administrator sets in Settings and in the setup. So
 * does whoever is choosing a player (onPicker()).
 *
 * Pure: no Arduino, no Board. Board does not know how many themes or savers
 * there are, so a value too big for the caller's count reads as unset.
 * Tested by test/host/player_look_test.cpp. */

#include <stdint.h>

namespace PlayerLook {

/* No theme or saver of the player's own: the console's is used. */
constexpr uint8_t NONE = 0xFF;

struct Look {
    uint8_t theme = NONE;
    uint8_t saver = NONE;
};

inline uint16_t pack(Look l) {
    const uint16_t t = (l.theme == NONE) ? 0 : static_cast<uint16_t>(l.theme + 1);
    const uint16_t s = (l.saver == NONE) ? 0 : static_cast<uint16_t>(l.saver + 1);
    return static_cast<uint16_t>(t | (s << 8));
}

inline Look unpack(uint16_t v) {
    Look l;
    const uint8_t t = static_cast<uint8_t>(v & 0xFF);
    const uint8_t s = static_cast<uint8_t>(v >> 8);
    l.theme = t == 0 ? NONE : static_cast<uint8_t>(t - 1);
    l.saver = s == 0 ? NONE : static_cast<uint8_t>(s - 1);
    return l;
}

/* What is used: the player's own if it is one of `count`, else the
 * console's. */
inline uint8_t effective(uint8_t own, uint8_t console, uint8_t count) {
    return (own != NONE && own < count) ? own : console;
}

/* What the screen that asks who is playing (Profiles) is drawn in: the
 * console's. It is nobody's own. The last player is still the active one
 * until somebody is chosen, so theirs is not even asked for. While the
 * administrator is `giving` a player a look it is the one being picked, so
 * that they see what the player will see. */
inline uint8_t onPicker(bool giving, uint8_t picked, uint8_t console, uint8_t count) {
    return giving ? effective(picked, console, count) : console;
}

/* The next choice in the order the Profiles screen offers them: the
 * console's (NONE), then 0 .. count-1, round. A stored value past the end
 * counts as NONE. */
inline uint8_t step(uint8_t current, uint8_t count, bool back) {
    if (count == 0) return NONE;
    if (current != NONE && current >= count) current = NONE;
    if (!back) {
        if (current == NONE) return 0;
        return current + 1 < count ? static_cast<uint8_t>(current + 1) : NONE;
    }
    if (current == NONE) return static_cast<uint8_t>(count - 1);
    return current == 0 ? NONE : static_cast<uint8_t>(current - 1);
}

/* Whether a profile carries a look of its own at all. */
inline bool hasOwn(uint8_t profile, uint8_t guestIndex, uint8_t adminIndex) {
    return profile != guestIndex && profile != adminIndex;
}

}  // namespace PlayerLook
