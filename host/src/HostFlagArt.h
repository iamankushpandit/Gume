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
 * `ink`. False, with nothing drawn, if there is none. The last picture drawn
 * is kept (KEPT at the most), because a screen draws its flag again with
 * every answer: only a new one is unpacked and worked out. For the thread
 * that draws, and no other. */
bool draw(Kind kind, const char* code, int w, int h, uint32_t ground, uint32_t ink,
          const std::function<void(int y, const uint32_t* colours)>& row);

/* Whether map-n-flag's flag of `code` is one that is flown no more, so that
 * this one is drawn at every size: Minnesota and Utah changed theirs in 2024
 * (issue 434). Take a state out when map-n-flag has its new flag;
 * sharp_art_test says when. */
bool newer(Kind kind, const char* code);

constexpr int KEPT = 1920 * 1080;   // pixels, four bytes each

/* One flag in such a file. */
struct Flag {
    const uint8_t* colours = nullptr;   // R, G, B, A each
    uint32_t count = 0;
    const uint8_t* packed = nullptr;
    uint32_t size = 0;
    int w = 0, h = 0;
};

/* The flag of `code` in the `size` bytes at `file`. False if it is not there,
 * or if the file is damaged so that it would be read from outside those bytes
 * or be no picture. */
bool find(const uint8_t* file, size_t size, Kind kind, const char* code, Flag& out);

}   // namespace HostFlagArt

/* The embedded file, and how long it is (HostFlagFile.cpp). */
extern "C" const uint8_t brainoFlagsFile[];
extern "C" const uint32_t brainoFlagsSize;
