// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Included before every file of the web build (host/web/CMakeLists.txt).
 * Emscripten's C library defines PAGE_SIZE in <limits.h> for GNU builds,
 * which glibc does not, and src/ui/LangText.h has a constant of that name.
 * limits.h is include-guarded, so including it here and taking the macro
 * away leaves the name to the firmware. host/ adapts to src/. */
#pragma once
#include <limits.h>
#undef PAGE_SIZE
