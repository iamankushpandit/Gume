// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The sets of sounds the Linux and Android builds carry beside the
 * console's own (src/hal/SoundSets.h). No board compiles this file.
 *
 * They are scripts and timbres for the firmware's own synthesiser, so there
 * is no recording here either, and nothing in src/ makes a sound differently
 * for them. The rules in BoardAudioCues.cpp hold in every set:
 *
 *   - A word keeps its meaning and its shape. Rising is good, falling is not,
 *     and what a player hears hundreds of times is short.
 *   - A sound is about as long, and about as loud to the ear, as the
 *     default's. test/host/sound_sets_test.cpp measures both, so a change
 *     here is tuned against it rather than by guess.
 *   - Every script is made of notes, never the held waves, so a sound asked
 *     for again is struck again; air may sit under one.
 *   - Cinnamon's four pads and the piano's keys keep the default's pitches:
 *     they are the game, and only what plays them changes.
 *   - Nothing is shrill. No fundamental is above 1568 Hz.
 *
 * Each set is a file in soundsets/, with what it is meant to be at its top.
 * SETS below is the whole list: a set is taken out by taking out its line
 * there, and nothing else has to change. */

#include "hal/SoundSets.h"

#include "hal/Board.h"

#include "HostSoundSetWords.h"
#include "soundsets/Arcade.h"
#include "soundsets/Bells.h"
#include "soundsets/Bubbles.h"
#include "soundsets/Drums.h"
#include "soundsets/Space.h"
#include "soundsets/Strings.h"
#include "soundsets/Wooden.h"

namespace {
using namespace HostSoundSets;

template <size_t N>
constexpr SoundSets::Script of(const Segment (&segments)[N]) {
    return SoundSets::Script{segments, static_cast<uint8_t>(N)};
}

/* No default case, so a Sound added to the vocabulary is a build warning here
 * as well, and the test then fails on a set that has no version of it. */
#define BRAINO_SOUND_SET(SET)                                                           \
    [[maybe_unused]] SoundSets::Script play##SET(Sound cue) {                            \
        switch (cue) {                                                                  \
            case Sound::Tap:       return of(SET::CUE_TAP);                             \
            case Sound::Select:    return of(SET::CUE_SELECT);                          \
            case Sound::Correct:   return of(SET::CUE_CORRECT);                         \
            case Sound::Wrong:     return of(SET::CUE_WRONG);                           \
            case Sound::Reveal:    return of(SET::CUE_REVEAL);                          \
            case Sound::Coin:      return of(SET::CUE_COIN);                            \
            case Sound::LevelUp:   return of(SET::CUE_LEVEL_UP);                        \
            case Sound::Victory:   return of(SET::CUE_VICTORY);                         \
            case Sound::GameOver:  return of(SET::CUE_GAME_OVER);                       \
            case Sound::HighScore: return of(SET::CUE_HIGH_SCORE);                      \
            case Sound::Countdown: return of(SET::CUE_COUNTDOWN);                       \
            case Sound::Whoosh:    return of(SET::CUE_WHOOSH);                          \
            case Sound::Pop:       return of(SET::CUE_POP);                             \
            case Sound::Step:      return of(SET::CUE_STEP);                            \
            case Sound::YourTurn:  return of(SET::CUE_YOUR_TURN);                       \
            case Sound::Pad1:      return of(SET::CUE_PAD_1);                           \
            case Sound::Pad2:      return of(SET::CUE_PAD_2);                           \
            case Sound::Pad3:      return of(SET::CUE_PAD_3);                           \
            case Sound::Pad4:      return of(SET::CUE_PAD_4);                           \
            case Sound::Bell:      return of(SET::CUE_BELL);                            \
            case Sound::NoteC4:  case Sound::NoteCs4: case Sound::NoteD4:               \
            case Sound::NoteDs4: case Sound::NoteE4:  case Sound::NoteF4:               \
            case Sound::NoteFs4: case Sound::NoteG4:  case Sound::NoteGs4:              \
            case Sound::NoteA4:  case Sound::NoteAs4: case Sound::NoteB4:               \
            case Sound::NoteC5:                                                         \
                return SoundSets::Script{                                               \
                    &SET::KEYBOARD.key[static_cast<uint8_t>(cue) -                      \
                                  static_cast<uint8_t>(Sound::NoteC4)], 1};             \
            case Sound::NoteHold:  /* the held key is whichever set struck it */        \
            case Sound::Boot:      /* the spoken phrase is every set's */               \
                break;                                                                  \
        }                                                                               \
        return SoundSets::Script{nullptr, 0};                                           \
    }

BRAINO_SOUND_SET(Wooden)
BRAINO_SOUND_SET(Arcade)
BRAINO_SOUND_SET(Bells)
BRAINO_SOUND_SET(Bubbles)
BRAINO_SOUND_SET(Strings)
BRAINO_SOUND_SET(Space)
BRAINO_SOUND_SET(Drums)
#undef BRAINO_SOUND_SET
SoundSets::Script playDefault(Sound) { return SoundSets::Script{nullptr, 0}; }

struct Set {
    uint8_t id;            // what is stored, and whose timbres are whose: never given again
    const char* name;
    SoundSets::Script (*script)(Sound);
    const audio::TimbreSpec* timbres;
    uint8_t timbreCount;
};
#define BRAINO_SET(id, NAME, SET)                                                        \
    {id, HostSoundSetWords::NAME, play##SET, SET::TIMBRES, SET::END - SET::BASE}
const Set SETS[] = {
    {SoundSets::DEFAULT_SET, HostSoundSetWords::SMOOTH, playDefault, nullptr, 0},
    BRAINO_SET(1, WOODEN, Wooden),
    BRAINO_SET(2, ARCADE, Arcade),
    BRAINO_SET(3, BELLS, Bells),
    BRAINO_SET(4, BUBBLES, Bubbles),
    BRAINO_SET(5, STRINGS, Strings),
    BRAINO_SET(6, SPACE, Space),
    BRAINO_SET(7, DRUMS, Drums),
};
#undef BRAINO_SET
constexpr uint8_t SET_COUNT = sizeof(SETS) / sizeof(SETS[0]);
constexpr uint8_t AS_THE_THEME = 255;   // stored for it, and nobody's id

/* The set each theme plays under "As the theme", by the set's id. By what a
 * theme is a picture of: water, glass and ice, wood and leaves, night and
 * space, sweets and flowers. The plain ones keep the default. High contrast
 * and Colour-safe are for players who lean on their ears more, and get the
 * set in which right and wrong measure furthest apart. A set that is taken
 * out of SETS leaves its themes the default. */
struct Fit {
    Board::ThemeMode theme;
    uint8_t set;
};
using Theme = Board::ThemeMode;
constexpr uint8_t SMOOTH = 0, WOODEN = 1, ARCADE = 2, BELLS = 3, BUBBLES = 4, STRINGS = 5, SPACE = 6,
                  DRUMS = 7;
constexpr Fit FITS[] = {
    {Theme::Dark, SMOOTH},      {Theme::Light, SMOOTH},      {Theme::Classic, SMOOTH},
    {Theme::Silver, SMOOTH},    {Theme::Paper, WOODEN},      {Theme::Forest, WOODEN},
    {Theme::Mocha, WOODEN},     {Theme::Pocket, ARCADE},     {Theme::HighContrast, ARCADE},
    {Theme::ColourSafe, ARCADE}, {Theme::Arctic, BELLS},     {Theme::Rose, BELLS},
    {Theme::Plum, BELLS},       {Theme::Ocean, BUBBLES},     {Theme::Coast, BUBBLES},
    {Theme::Candy, BUBBLES},    {Theme::Mint, STRINGS},      {Theme::Sand, STRINGS},
    {Theme::Sunset, STRINGS},   {Theme::Midnight, SPACE},    {Theme::Dusk, SPACE},
    {Theme::Aurora, SPACE},     {Theme::Neon, SPACE},        {Theme::Slate, DRUMS},
    {Theme::Ember, DRUMS},
};
constexpr bool everyThemeOnce() {
    for (uint8_t t = 0; t < static_cast<uint8_t>(Theme::Count); ++t) {
        int found = 0;
        for (const Fit& f : FITS) found += static_cast<uint8_t>(f.theme) == t;
        if (found != 1) return false;
    }
    return true;
}
static_assert(everyThemeOnce(), "a theme with no set of sounds, or with two");

}  // namespace

namespace SoundSets {

uint8_t count() { return SET_COUNT; }

uint8_t asTheTheme() { return SET_COUNT; }

uint8_t stored(uint8_t choice) { return choice < SET_COUNT ? SETS[choice].id : AS_THE_THEME; }

uint8_t fromStored(uint8_t number) {
    if (number == AS_THE_THEME) return asTheTheme();
    for (uint8_t i = 0; i < SET_COUNT; ++i) {
        if (SETS[i].id == number) return i;
    }
    return DEFAULT_SET;
}

uint8_t forTheme(uint8_t theme) {
    for (const Fit& f : FITS) {
        if (static_cast<uint8_t>(f.theme) == theme) return fromStored(f.set);
    }
    return DEFAULT_SET;
}

const char* name(uint8_t choice) {
    return choice < SET_COUNT ? SETS[choice].name : HostSoundSetWords::AS_THE_THEME;
}

const char* controlText() { return HostSoundSetWords::CONTROL; }

Script script(uint8_t set, Sound cue) {
    return SETS[set < SET_COUNT ? set : DEFAULT_SET].script(cue);
}

const audio::TimbreSpec* timbre(uint16_t number) {
    if (number < audio::TIMBRE_COUNT) return nullptr;
    const uint16_t past = number - audio::TIMBRE_COUNT;
    for (const Set& s : SETS) {
        if (s.id == past / TIMBRES_EACH && past % TIMBRES_EACH < s.timbreCount) {
            return &s.timbres[past % TIMBRES_EACH];
        }
    }
    return nullptr;
}

}  // namespace SoundSets
