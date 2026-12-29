// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What the sets of sounds in this folder are written with: the shorthands of
 * BoardAudioCues.cpp, the piano's octave, and where each set's timbres are
 * numbered from. host/src/HostSoundSets.cpp has the rules and the list. */

#include "hal/SoundSets.h"

namespace HostSoundSets {
using audio::Segment;
using audio::TimbreSpec;
using audio::Wave;

/* A timbre's number says whose it is, so a set brings its own and takes them
 * with it. `id` is the set's, in HostSoundSets.cpp's list. */
constexpr uint16_t TIMBRES_EACH = 16;
constexpr uint16_t timbresOf(uint8_t id) { return audio::TIMBRE_COUNT + id * TIMBRES_EACH; }

constexpr Segment note(uint16_t hz, uint16_t ms, uint8_t amp, uint16_t timbre) {
    return Segment{hz, hz, timbre, ms, amp, Wave::Note};
}
constexpr Segment glide(uint16_t from, uint16_t to, uint16_t ms, uint8_t amp, uint16_t timbre) {
    return Segment{from, to, timbre, ms, amp, Wave::Note};
}
constexpr Segment air(uint16_t centreHz, uint16_t bandwidthHz, uint16_t ms, uint8_t amp) {
    return Segment{centreHz, bandwidthHz, 0, ms, amp, Wave::Noise};
}

/* The piano: one octave from C4, the default's own pitches; a set changes what
 * the keys are played on. */
constexpr uint8_t KEY_COUNT = SOUND_NOTE_COUNT;
constexpr uint16_t KEY_HZ[KEY_COUNT] = {
    262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494, 523,
};
struct Keys {
    Segment key[KEY_COUNT];
};
constexpr Keys keysOn(uint16_t timbre, uint8_t amp) {
    Keys keys{};
    for (uint8_t i = 0; i < KEY_COUNT; ++i) keys.key[i] = note(KEY_HZ[i], SOUND_NOTE_MS, amp, timbre);
    return keys;
}

}  // namespace HostSoundSets
