// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Playing a cue on a PC and measuring what came out, for host/sound/'s
 * programs and test/host/sound_sets_test.cpp. The samples are the firmware's
 * own, pulled through audio::generateBlock() after a Board::playSound(). */

#include "hal/BoardAudioInternal.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace SoundMeasure {
using namespace audio;

struct Word {
    const char* name;
    Sound cue;
};

/* The whole vocabulary, in the enum's order, so that a Sound added without a
 * line here fails to compile rather than going unheard. */
constexpr Word VOCABULARY[] = {
    {"Tap", Sound::Tap},             {"Select", Sound::Select},
    {"Correct", Sound::Correct},     {"Wrong", Sound::Wrong},
    {"Reveal", Sound::Reveal},       {"Coin", Sound::Coin},
    {"LevelUp", Sound::LevelUp},     {"Victory", Sound::Victory},
    {"GameOver", Sound::GameOver},   {"HighScore", Sound::HighScore},
    {"Countdown", Sound::Countdown}, {"Whoosh", Sound::Whoosh},
    {"Pop", Sound::Pop},             {"Step", Sound::Step},
    {"YourTurn", Sound::YourTurn},   {"Pad1", Sound::Pad1},
    {"Pad2", Sound::Pad2},           {"Pad3", Sound::Pad3},
    {"Pad4", Sound::Pad4},           {"NoteC4", Sound::NoteC4},
    {"NoteCs4", Sound::NoteCs4},     {"NoteD4", Sound::NoteD4},
    {"NoteDs4", Sound::NoteDs4},     {"NoteE4", Sound::NoteE4},
    {"NoteF4", Sound::NoteF4},       {"NoteFs4", Sound::NoteFs4},
    {"NoteG4", Sound::NoteG4},       {"NoteGs4", Sound::NoteGs4},
    {"NoteA4", Sound::NoteA4},       {"NoteAs4", Sound::NoteAs4},
    {"NoteB4", Sound::NoteB4},       {"NoteC5", Sound::NoteC5},
    {"NoteHold", Sound::NoteHold},   {"Bell", Sound::Bell},
    {"Boot", Sound::Boot},
};
constexpr size_t VOCABULARY_SIZE = sizeof(VOCABULARY) / sizeof(VOCABULARY[0]);

constexpr bool inEnumOrder() {
    for (size_t i = 0; i < VOCABULARY_SIZE; ++i) {
        if (static_cast<size_t>(VOCABULARY[i].cue) != i) return false;
    }
    return true;
}
static_assert(VOCABULARY_SIZE == static_cast<size_t>(Sound::Boot) + 1,
              "a Sound is missing from VOCABULARY");
static_assert(inEnumOrder(), "VOCABULARY is not in the enum's order");

struct Event {
    uint32_t atMs;   // from the start of the render
    Sound cue;
};

/* Pull one block the way the task does, decoded to what reaches the speaker.
 * Returns the number of frames; zero once the script is spent. */
inline size_t pullBlock(std::vector<int16_t>& out) {
    uint8_t block[BLOCK_FRAMES * 2 * sizeof(int16_t)];
    const size_t bytes = generateBlock(block, BLOCK_FRAMES);
    const size_t frames = bytes / (2 * sizeof(int16_t));
    for (size_t n = 0; n < frames; ++n) {
#if GUME_HAS_AUDIO_DAC
        /* Offset binary, of which the DAC takes the high byte: 0x80 is
         * silence, and the speaker hears 256 levels. */
        uint16_t word;
        std::memcpy(&word, block + n * 4, sizeof(word));
        out.push_back(static_cast<int16_t>((static_cast<int>(word >> 8) - 128) * 256));
#else
        int16_t sample;
        std::memcpy(&sample, block + n * 4, sizeof(sample));
        out.push_back(sample);
#endif
    }
    return frames;
}

/* A timeline of arms, as a board meets them. The braino-audio task keeps the
 * DMA full, so what is being generated runs up to DMA_BUF_COUNT x DMA_BUF_LEN
 * frames ahead of what is being heard -- 96 ms on the codec, 64 ms on the DAC
 * -- and a cue a game arms lands that far behind whatever is already queued.
 * A held piano key is where that decides what is heard, so it is modelled
 * rather than assumed away: `atMs` is the loop's clock, the output is the
 * speaker's, and an idle DMA plays silence. `armedAt`, if given, collects
 * where in the output each arm took effect. */
inline std::vector<int16_t> render(Board& board, const Event* events, size_t count, uint32_t minMs,
                            std::vector<size_t>* armedAt = nullptr) {
    std::vector<int16_t> out;
    const size_t lead = static_cast<size_t>(DMA_BUF_COUNT) * DMA_BUF_LEN;
    size_t next = 0;
    for (uint32_t ms = 0;; ++ms) {
        const size_t heard = static_cast<size_t>(ms) * AUDIO_RATE / 1000;
        if (out.size() < heard) out.resize(heard, 0);   // nothing queued: silence
        while (next < count && events[next].atMs <= ms) {
            if (armedAt != nullptr) armedAt->push_back(out.size());
            board.playSound(events[next++].cue);
        }
        while (out.size() < heard + lead && pullBlock(out) > 0) {
        }
        if (!playing && next >= count && ms >= minMs) break;
    }
    return out;
}

inline std::vector<int16_t> renderOne(Board& board, Sound cue) {
    const Event one[] = {{0, cue}};
    return render(board, one, 1, 0);
}

/* ------------------------------------------------------------ measuring */

struct Measure {
    double ms = 0;          // to the last sample that is not silence
    double audibleMs = 0;   // to the last sample within 40 dB of the peak
    double peakDb = -200;   // dBFS
    double rmsDb = -200;    // dBFS, over the sounding part
    double loudness = -200; // dBFS as an ear weighs it: see loudestMoment()
    int clipped = 0;        // samples at the synthesiser's ceiling
    int lastSample = 0;     // the size of the step the sound ends on
};

inline double dbfs(double v) { return v > 0 ? 20.0 * std::log10(v / 32768.0) : -200.0; }

/* How loud a sound is to somebody hearing it, which its peak does not say: a
 * square and a sine of one peak are far apart, and so are a low note and a
 * high one. This is a sound level meter's answer, in dB below full scale:
 * weighted by frequency as A is -- its four low corners, which are the ones a
 * cue has anything near -- averaged over the 125 ms a meter calls Fast, and
 * the loudest moment of the sound taken. Two sounds with one answer here are
 * about as loud as each other. */
inline double loudestMoment(const std::vector<int16_t>& s) {
    constexpr double CORNERS[] = {20.6, 20.6, 107.7, 737.9};
    constexpr double AT_1KHZ = 1.2588;   // so that 1 kHz is left as it is
    double k[4], x1[4] = {}, y1[4] = {};
    for (int i = 0; i < 4; ++i) {
        const double w = std::tan(3.14159265358979 * CORNERS[i] / AUDIO_RATE);
        k[i] = (1.0 - w) / (1.0 + w);
    }
    const double settle = 1.0 - std::exp(-1.0 / (0.125 * AUDIO_RATE));
    double level = 0, loudest = 0;
    for (const int16_t sample : s) {
        double v = sample;
        for (int i = 0; i < 4; ++i) {
            const double y = k[i] * y1[i] + (1.0 + k[i]) / 2.0 * (v - x1[i]);
            x1[i] = v;
            y1[i] = y;
            v = y;
        }
        v *= AT_1KHZ;
        level += settle * (v * v - level);
        if (level > loudest) loudest = level;
    }
    return dbfs(std::sqrt(loudest));
}

inline Measure measure(const std::vector<int16_t>& s) {
    Measure m;
    size_t last = 0;
    int peak = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        const int v = std::abs(static_cast<int>(s[i]));
        if (v > 0) last = i + 1;
        if (v > peak) peak = v;
    }
    double energy = 0;
    for (size_t i = 0; i < last; ++i) {
        energy += static_cast<double>(s[i]) * s[i];
#if GUME_HAS_AUDIO_DAC
        if (std::abs(static_cast<int>(s[i])) >= 127 * 256) ++m.clipped;
#else
        if (std::abs(static_cast<int>(s[i])) >= 32000) ++m.clipped;
#endif
    }
    m.ms = 1000.0 * last / AUDIO_RATE;
    /* A struck note never quite stops, so how long it is heard for is where it
     * falls 40 dB below its own peak: past that it is under anything else in
     * the room, and on the DAC boards under half their resolution. */
    size_t audible = 0;
    for (size_t i = 0; i < last; ++i) {
        if (std::abs(static_cast<int>(s[i])) * 100 >= peak) audible = i + 1;
    }
    m.audibleMs = 1000.0 * audible / AUDIO_RATE;
    m.peakDb = dbfs(peak);
    m.rmsDb = last ? dbfs(std::sqrt(energy / last)) : -200.0;
    m.loudness = loudestMoment(s);
    m.lastSample = last ? std::abs(static_cast<int>(s[last - 1])) : 0;
    return m;
}

}  // namespace SoundMeasure
