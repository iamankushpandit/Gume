// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the host asks the firmware's runtime about the screen that is up
 * (BrainoApp::screenUp(), src/engine/ScreenKind.h). A file of its own so
 * that what asks need not include the runtime. */
namespace HostRuntime {

/* A game is being played: one of the catalogue's, or one from a card. */
bool gameUp();

/* The screen asks for the administrator's PIN. */
bool pinPadUp();

}   // namespace HostRuntime
