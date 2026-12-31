/*
   SPDX-License-Identifier: GPL-3.0-or-later
   SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>

   Part of Braino! -- https://github.com/iamankushpandit/Gume
   Free software under GPL-3.0-or-later. Reusing any part of this file, in
   any work, must keep this notice, credit iamankushpandit as the
   author, and stay under the same licence with corresponding source
   offered. See LICENSE and NOTICE.md.
*/

/* Where the parts of a game in pieces lie (tools/pack_rv.py): what is only
 * read at the place it has in the file, 512 bytes after its start, and what
 * changes in memory. src/vm/Vm.h has the same two addresses. */
ENTRY(frame)
SECTIONS {
  . = 0x10000200;
  .text : { *(.text .text.*) }
  .rodata : ALIGN(16) { *(.rodata .rodata.* .srodata .srodata.*) }
  .init_array : ALIGN(4) {
    __init_array_start = .;
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) .init_array))
    __init_array_end = .;
  }
  . = 0x20000000;
  .data : { *(.data .data.* .sdata .sdata.*) }
  .bss : { *(.bss .bss.* .sbss .sbss.* COMMON) }
  /DISCARD/ : { *(.comment .riscv.attributes .note.* .eh_frame .eh_frame_hdr .debug*) }
}
