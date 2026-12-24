// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// A browser page: the page sets Module.brainoEnv (BRAINO_PANEL and the like)
// before loading this script, and feeds the serial input itself through
// braino_web_input. See tools/game_maker/web/play.html.
Module.preRun = Module.preRun || [];
Module.preRun.push(function () {
  Object.assign(ENV, Module.brainoEnv || {});
  ENV.BRAINO_STDIN = '0';
});
