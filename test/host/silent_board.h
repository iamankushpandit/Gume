// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The host's board with no way to make a sound, for a header without its
 * speaker (launcher_header_silent_test.cpp). */

#include "boards/host.h"

#undef GUME_HAS_AUDIO_CODEC
#define GUME_HAS_AUDIO_CODEC 0
