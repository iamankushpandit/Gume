// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether the launcher sizes its writing for the way up the panel is now,
 * or for both ways at once.
 *
 * Everywhere but Android the answer is both: the titles and subtitles are
 * one size whichever way up the console is held, measured against the tiles
 * of both orientations, so a console turned in the hand does not look like
 * two products. On a tablet the narrow portrait tiles then held the wide
 * landscape ones to the smallest writing, small beside an icon in a tile
 * that had room for far more -- and the owner asked for the landscape
 * launcher there to be sized to its own tiles.
 *
 * One implementation per platform: hal/LauncherTextEsp32.cpp and
 * host/src/HostLauncherText.cpp answer both (the desktop's can be told
 * otherwise, to preview a tablet: BRAINO_LAUNCHER_TEXT=orientation);
 * host/android/src/HostLauncherTextAndroid.cpp answers the way up now. */
namespace LauncherText {

/* True: size the writing for the orientation up now alone. Constant for the
 * run. */
bool perOrientation();

}  // namespace LauncherText
