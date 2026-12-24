// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The television's typeface for a host test: host/fonts/FreeSans-Braino.ttf
 * itself, which the PC build is given by host/cmake/EmbedFont.cmake. Read as
 * the test is assembled, from the repository's root, where
 * tools/run_host_tests.py builds every test.
 */
__asm__(".section .rodata\n"
        ".balign 16\n"
        ".global BRAINO_FONT_TTF\n"
        "BRAINO_FONT_TTF:\n"
        ".incbin \"host/fonts/FreeSans-Braino.ttf\"\n"
        ".byte 0\n"
        ".previous\n");
extern "C" const unsigned char BRAINO_FONT_TTF[];
