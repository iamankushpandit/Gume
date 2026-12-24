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
 * Stands in for map-n-flag, which CMake fetches and a host test does not
 * have: no flags and no maps, so Quiz time offers its text quizzes alone.
 */
#include <cstdint>

struct mnf_img_t {
    uint16_t w, h;
};
inline const mnf_img_t* mnf_flag(const char*) { return nullptr; }
inline const mnf_img_t* mnf_state_flag(const char*) { return nullptr; }
inline const mnf_img_t* mnf_state_map(const char*) { return nullptr; }
inline uint32_t mnf_pixel_argb(const mnf_img_t*, uint16_t, uint16_t) { return 0; }
