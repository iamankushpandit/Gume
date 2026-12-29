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
 * numbers. Beside it goes how long it really is, which what the file says of
 * itself is held to. The build says where the file is (cmake/BrainoSources.cmake) and
 * builds this again when it changes; a host test, run from the repository's
 * root, does without. */
#ifndef BRAINO_FLAGS_BIN
#define BRAINO_FLAGS_BIN "host/art/flags.bin"
#endif

#ifdef __wasm__
__asm__(".section .rodata.brainoFlagsFile,\"\",@\n"
        ".globl brainoFlagsFile\n"
        ".type brainoFlagsFile,@object\n"
        ".p2align 2\n"
        "brainoFlagsFile:\n"
        ".incbin \"" BRAINO_FLAGS_BIN "\"\n"
        ".Lbraino_flags_end:\n"
        ".size brainoFlagsFile, .Lbraino_flags_end-brainoFlagsFile\n"
        ".section .rodata.brainoFlagsSize,\"\",@\n"
        ".globl brainoFlagsSize\n"
        ".type brainoFlagsSize,@object\n"
        ".p2align 2\n"
        "brainoFlagsSize:\n"
        ".int32 .Lbraino_flags_end-brainoFlagsFile\n"
        ".size brainoFlagsSize, 4\n");
#else
__asm__(".pushsection .rodata.brainoFlagsFile,\"a\",%progbits\n"
        ".globl brainoFlagsFile\n"
        ".hidden brainoFlagsFile\n"
        ".type brainoFlagsFile,%object\n"
        ".p2align 2\n"
        "brainoFlagsFile:\n"
        ".incbin \"" BRAINO_FLAGS_BIN "\"\n"
        ".Lbraino_flags_end:\n"
        ".size brainoFlagsFile, .-brainoFlagsFile\n"
        ".globl brainoFlagsSize\n"
        ".hidden brainoFlagsSize\n"
        ".type brainoFlagsSize,%object\n"
        ".p2align 2\n"
        "brainoFlagsSize:\n"
        ".4byte .Lbraino_flags_end-brainoFlagsFile\n"
        ".size brainoFlagsSize, 4\n"
        ".popsection\n");
#endif
