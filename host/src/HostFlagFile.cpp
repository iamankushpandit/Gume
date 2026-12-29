// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* host/art/flags.bin, inside the program: the assembler copies the file in,
 * so nothing has to be found on a card and no compiler reads a megabyte of
 * numbers. The build says where the file is (cmake/BrainoSources.cmake) and
 * builds this again when it changes; a host test, run from the repository's
 * root, does without. */
#ifndef BRAINO_FLAGS_BIN
#define BRAINO_FLAGS_BIN "host/art/flags.bin"
#endif

#ifdef __wasm__
__asm__(".section .rodata.BRAINO_FLAGS_FILE,\"\",@\n"
        ".globl BRAINO_FLAGS_FILE\n"
        ".type BRAINO_FLAGS_FILE,@object\n"
        ".p2align 2\n"
        "BRAINO_FLAGS_FILE:\n"
        ".incbin \"" BRAINO_FLAGS_BIN "\"\n"
        ".Lbraino_flags_end:\n"
        ".size BRAINO_FLAGS_FILE, .Lbraino_flags_end-BRAINO_FLAGS_FILE\n");
#else
__asm__(".pushsection .rodata.BRAINO_FLAGS_FILE,\"a\",%progbits\n"
        ".globl BRAINO_FLAGS_FILE\n"
        ".hidden BRAINO_FLAGS_FILE\n"
        ".type BRAINO_FLAGS_FILE,%object\n"
        ".p2align 2\n"
        "BRAINO_FLAGS_FILE:\n"
        ".incbin \"" BRAINO_FLAGS_BIN "\"\n"
        ".size BRAINO_FLAGS_FILE, .-BRAINO_FLAGS_FILE\n"
        ".popsection\n");
#endif
