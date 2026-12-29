// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include "AudioSynth.h"
#include "Sound.h"

/* The sets of sounds a console can choose between, beside its own.
 *
 * Set 0 is the smooth set in BoardAudioCues.cpp: every console has it, it is
 * what a new console plays, and nothing here can change a sample of it. The
 * others are scripts of the same kind for the same words -- `Correct` means
 * the same in every set -- played by the same synthesiser on timbres of
 * their own.
 *
 * They are carried only where memory is no issue (the owner's decision of 29
 * December 2026): the Linux and Android builds, which define GUME_SOUND_SETS
 * in host/cmake/BrainoSources.cmake and compile host/src/HostSoundSets.cpp.
 * An ESP32 board's flash is nearly full, so there the answers below are
 * constants, every caller's branch folds away, and the image is as it was:
 * no set, no timbre, no word for a set, no control and no console row. It is
 * a feature an image carries or does not, as GUME_CARD_GAMES is, rather than
 * a function a board answers, because a function call is bytes. */
#ifndef GUME_SOUND_SETS
#define GUME_SOUND_SETS 0
#endif

namespace SoundSets {

/** The set every console has. */
constexpr uint8_t DEFAULT_SET = 0;

/** One sound of a set. No segments: the set leaves this one to the default,
 *  as every set does with the spoken phrase and with a held piano key. */
struct Script {
    const audio::Segment* segments;
    uint8_t count;
};

#if GUME_SOUND_SETS

constexpr bool offered() { return true; }

/** How many there are, the default included. A set is its place in the list,
 *  0 to count() - 1. */
uint8_t count();

/** One more thing a console may be told to play, after the last set: whichever
 *  set fits the theme that is on. Chosen, never given: a new console and an
 *  updated one play the default. */
uint8_t asTheTheme();

/** The set that fits a theme (Board::ThemeMode). */
uint8_t forTheme(uint8_t theme);

/** The name in English, for Lang::tr(), of a set or of asTheTheme(); also what
 *  the serial console calls it. */
const char* name(uint8_t choice);

/** What is stored for a choice, and which choice a stored number is. The
 *  numbers never move, so taking a set out of the list leaves every other
 *  console's choice as it was; one that had chosen it plays the default. */
uint8_t stored(uint8_t choice);
uint8_t fromStored(uint8_t number);

/** The words on Settings' control, in English: "Sound set: %s". */
const char* controlText();

/** What `set` plays for `cue`. */
Script script(uint8_t set, Sound cue);

/** The timbres the sets add, numbered on from audio::TIMBRE_COUNT. Null for
 *  a number that is nobody's. */
const audio::TimbreSpec* timbre(uint16_t number);

#else

constexpr bool offered() { return false; }
constexpr const audio::TimbreSpec* timbre(uint16_t) { return nullptr; }

#endif

}  // namespace SoundSets
