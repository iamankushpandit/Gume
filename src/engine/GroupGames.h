// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

struct AppDefinition;

/* The group games' tile, first on the launcher where a console has them
 * (issue 326): those with an HDMI socket, whose phones are the controllers.
 *
 * It is not in APP_REGISTRY, because it is no screen of the firmware's and
 * a board cannot have it: GroupGamesEsp32.cpp says there is none. A board's
 * image has its icon, and the tour's sentence about it with its translations,
 * which are the setup's; the title, the subtitle and the join screen are the
 * host's alone, words included (GAME_FILE in tools/lang_catalog.py).
 * host/src/HostGroupGames.cpp has it wherever PhoneLink::offered(). The
 * launcher puts it before the games (appVisibleAt()), for every player and
 * for Guest, and BrainoApp::openApp() opens it. */
namespace GroupGames {

/** The tile, or nullptr. Constant for the run. */
const AppDefinition* tile();

/** Whether one of the group games is called what was typed in the search:
 *  "pin" finds this tile, because Pin drop is in it. */
bool holds(const char* query);

/** The tile was pressed. The launcher stays the screen underneath. */
void open();

}   // namespace GroupGames
