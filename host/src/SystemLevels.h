// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>

/* How Braino's volume slider becomes a platform's own volume, and back,
 * where it has one: a stream index, Android's media volume 0..maxIndex.
 * Pure; test/host/system_levels_test.cpp holds both ways, round trips
 * included (issue 155).
 *
 * The volume slider runs 0..top, where top is the board's ceiling
 * (AUDIO_VOLUME_MAX), and that whole travel is the stream's whole range. A
 * level read back from the system is a percentage on the same 0..top. */
namespace SystemLevels {

/* The stream index for a slider percentage, nearest, clamped to 0..maxIndex. */
inline int volumeIndex(int percent, int top, int maxIndex) {
    if (top <= 0 || maxIndex <= 0) return 0;
    if (percent < 0) percent = 0;
    if (percent > top) percent = top;
    const int i = (percent * maxIndex + top / 2) / top;
    return i > maxIndex ? maxIndex : i;
}

/* The slider percentage for a stream index, nearest, clamped to 0..top. */
inline int volumePercent(int index, int top, int maxIndex) {
    if (maxIndex <= 0) return top;
    if (index < 0) index = 0;
    if (index > maxIndex) index = maxIndex;
    return (index * top + maxIndex / 2) / maxIndex;
}

}  // namespace SystemLevels
