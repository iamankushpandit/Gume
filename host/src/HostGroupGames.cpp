// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Linux and Android builds' answer to src/engine/GroupGames.h: a tile
 * wherever phones are offered, which is where there is an HDMI socket. */

#include "HostParty.h"
#include "HostPhones.h"
#include "engine/AppRegistry.h"
#include "engine/GroupGames.h"
#include "ui/Lang.h"

const AppDefinition* GroupGames::tile() {
    static const AppDefinition TILE{nullptr, "groupgames", Lang::key("Group games"), Lang::key("Play with phones."),
                                    true, true, LauncherIcon::GroupGames, APP_CAP_NONE, nullptr};
    return HostPhones::enabled() ? &TILE : nullptr;
}

bool GroupGames::holds(const char* query) { return HostParty::called(query); }

void GroupGames::open() { HostPhones::openGroupGames(); }
