// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* How to start the group games, for a room nobody has joined yet: what the
 * tile opens (issue 326). A code to scan, the three steps, each ticked as it
 * happens, and the eight games underneath. HostParty.cpp shows it and goes on
 * to the games by itself once somebody has joined. */

#include "HostPartyGame.h"
#include "HostQr.h"

#include <string>
#include <vector>

namespace HostParty {

/* What the phone link knows of the way in. */
struct Door {
    bool looking = false;            // for a network, so there is no code yet
    unsigned phones = 0;             // with the page open, joined or not
    std::string first;               // "Join this phone to <network>.", when the code is no use before that
    std::vector<std::string> how;    // under the first step: the address, or the network and its password
    bool operator==(const Door& o) const { return looking == o.looking && phones == o.phones && first == o.first && how == o.how; }
};

/* `card` is told where each game's card is, for the selector. */
void paintJoin(HostStage::Canvas& canvas, float x, float y, float w, float h, const Door& door, bool joined,
               const HostQr::Code& qr, Game* const* games, int count, void (*card)(float, float, float, float, int));

}   // namespace HostParty
