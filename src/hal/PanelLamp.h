// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether the light behind the screen is the console's own to set.
 *
 * A board, a handheld and a tablet are their own screen, and how bright it
 * looks is Braino's brightness. A television has a light and a brightness of
 * its own, which nothing sent over HDMI reaches: there Braino's setting can
 * only draw a darker picture. So a new console under a television starts at
 * the whole brightness, where every other one starts at medium
 * (hal/StartLevels.h).
 *
 * One implementation per platform: hal/PanelLampEsp32.cpp answers from the
 * board's profile; host/src/HostPanelLamp.cpp from the console's, where
 * `display = hdmi` is a television. */
namespace PanelLamp {

/* Constant for the run. */
bool ours();

}  // namespace PanelLamp
