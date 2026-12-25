// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Which games this image carries the code of.
 *
 * Every image lists every game: the listings are in src/catalog/ and belong
 * to no game. An image may leave a game's CODE out (the owner's decision,
 * 2026-12-21: each game a library a build can do without), and such a game
 * is still on the launcher, dimmed, and opens the Compatibility screen.
 *
 * The build says which, once: GUME_GAMES_OUT, a string of game ids with
 * commas between them ("flags,chess"), empty in every image today.
 * tools/game_libs.py works out which files that leaves out of the build, and
 * tools/games_out.py (PlatformIO) and host/CMakeLists.txt pass both.
 *
 * No game's own file reads this. The registry does, in one place. */
#ifndef GUME_GAMES_OUT
#define GUME_GAMES_OUT ""
#endif

namespace GameBuild {

/* Whether `id` is one of the items of `list`, items parted by commas. */
constexpr bool listed(const char* list, const char* id) {
    const char* at = list;
    while (*at != '\0') {
        const char* a = at;
        const char* b = id;
        while (*a != '\0' && *a != ',' && *b != '\0' && *a == *b) {
            ++a;
            ++b;
        }
        if ((*a == '\0' || *a == ',') && *b == '\0') return true;
        while (*at != '\0' && *at != ',') ++at;
        if (*at == ',') ++at;
    }
    return false;
}

/** Whether this image carries the game's code. */
constexpr bool has(const char* id) { return !listed(GUME_GAMES_OUT, id); }

static_assert(listed("flags,chess", "chess") && listed("flags,chess", "flags"), "a listed id is found");
static_assert(!listed("flags,chess", "ches") && !listed("flags,chess", "chesss") &&
              !listed("flags,chess", "lags") && !listed("", "chess") && !listed("chess", ""),
              "only a whole id is found");

}   // namespace GameBuild
