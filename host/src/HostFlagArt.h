// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>

/* The flags and the state outlines at the size a large screen can show
 * (HostFlagArt.cpp), made from the drawings map-n-flag's small ones were made
 * from: tools/gen_sharp_art.py writes both. The solo games reach them through
 * PanelArt::drawImage() (HostPictureArt.cpp), the group games' quiz directly.
 *
 * The flags are one file the build embeds, host/art/flags.bin, every number
 * in it little-endian:
 *   "BFLG", u32 the file's size, u16 flags, u16 width, u16 height,
 *   u16 length of a line of text, that text (where the drawings came from);
 *   then 12 bytes a flag: u8 kind, 2 letters, u8 colours less one,
 *   u32 where it starts, u32 how long its pixels are packed;
 *   then each flag: its colours, R G B A, and its pixels, a byte each, as a
 *   raw DEFLATE stream (HostInflate.h). */
namespace HostFlagArt {

enum Kind : uint8_t { COUNTRY_FLAG = 0, STATE_FLAG = 1, STATE_MAP = 2 };

/* Whether there is one, and the largest it is inside `boxW` x `boxH` pixels
 * with its shape kept. `code` is map-n-flag's two letters. */
bool fit(Kind kind, const char* code, int boxW, int boxH, int& w, int& h);

/* Draws it `w` x `h`: `row` is called for each row from the top with `w`
 * colours, 0xRRGGBB. What is not flag or state is `ground`; a state is
 * `ink`. False, with nothing drawn, if there is none. The last flag unpacked
 * is kept, so drawing the same one again does not unpack it again. */
bool draw(Kind kind, const char* code, int w, int h, uint32_t ground, uint32_t ink,
          const std::function<void(int y, const uint32_t* colours)>& row);

}   // namespace HostFlagArt

/* The embedded file (HostFlagFile.cpp). */
extern "C" const uint8_t BRAINO_FLAGS_FILE[];
