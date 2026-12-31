// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The sets of sounds (src/hal/SoundSets.h): the console's own as it always
 * was, and the ones Linux and Android carry beside it held to it, word by
 * word.
 *
 *   g++ -std=c++17 -O2 -Wall -DGUME_SOUND_SETS=1 -DGUME_BOARD_HEADER='"boards/host.h"' -DBOARD_NAME='"Host-SDL"' -Ihost -Ihost/shim -Ihost/sound -Iinclude -Isrc -Isrc/hal test/host/sound_sets_test.cpp src/hal/AudioSynth.cpp src/hal/BoardAudio.cpp src/hal/BoardAudioCues.cpp host/src/HostSoundSets.cpp host/sound/SoundStubs.cpp -o sound_sets_test && ./sound_sets_test
 *
 * Every sound is asked for as a screen asks for it, Board::playSound(), and
 * the samples are the firmware's own. With --print it writes the table of
 * the default set's prints below, for the day that set is changed on
 * purpose.
 *
 * THE DEFAULT SET'S PRINT. A checksum of the samples would fail on a
 * compiler or a maths library that rounds one of them the other way, so each
 * sound is multiplied by two fixed runs of random signs and summed: a pitch
 * moved by one hertz or a length by a millisecond changes both, and a
 * rounding changes neither by more than the tolerance. The table was made on
 * 29 December 2026 from the code as it was before there were sets, whose
 * samples these are bit for bit. */

#include "SoundMeasure.h"
#include "hal/SoundSets.h"

#include <cstdio>

using namespace SoundMeasure;

static int failures = 0;
#define CHECK(cond, ...)                                    \
    do {                                                    \
        if (!(cond)) {                                      \
            std::printf("FAILED line %d: ", __LINE__);      \
            std::printf(__VA_ARGS__);                       \
            std::printf("\n");                              \
            ++failures;                                     \
        }                                                   \
    } while (0)

struct SoundPrint {
    long samples;
    double a, b;
};

static SoundPrint printOf(const std::vector<int16_t>& s) {
    SoundPrint p{static_cast<long>(s.size()), 0, 0};
    uint32_t lfsr = 0x1D872B41u;
    for (const int16_t v : s) {
        lfsr ^= lfsr << 13;
        lfsr ^= lfsr >> 17;
        lfsr ^= lfsr << 5;
        p.a += (lfsr & 0x100u) ? v : -v;
        p.b += (lfsr & 0x10000u) ? v : -v;
    }
    return p;
}

static const SoundPrint DEFAULT_SET[VOCABULARY_SIZE] = {
    {4830, -439343, -113419},   // Tap
    {18156, -288017, 768909},   // Select
    {19621, -398397, 4711},   // Correct
    {18286, -781531, -934077},   // Wrong
    {18015, 469894, -791542},   // Reveal
    {12720, -884661, 589243},   // Coin
    {32095, 565043, 199745},   // LevelUp
    {34109, 5120, 1779604},   // Victory
    {11593, -3226208, 6574},   // GameOver
    {32864, -1024663, -1101683},   // HighScore
    {4905, -105005, 574215},   // Countdown
    {3875, 1483430, -771088},   // Whoosh
    {4898, -196696, 625782},   // Pop
    {2469, -107360, -38272},   // Step
    {31627, -598645, -1599393},   // YourTurn
    {13669, -975621, -102711},   // Pad1
    {13682, -291107, 425103},   // Pad2
    {13638, -483198, 125190},   // Pad3
    {13683, -1026520, -271854},   // Pad4
    {11965, -13488, 418508},   // NoteC4
    {11961, -280349, -2713},   // NoteCs4
    {11980, 949177, 1139909},   // NoteD4
    {11974, 386049, -1587631},   // NoteDs4
    {11904, -1117894, -1565356},   // NoteE4
    {11974, 1432732, -492206},   // NoteF4
    {11981, -471475, 850353},   // NoteFs4
    {11972, -598144, 43772},   // NoteG4
    {11981, -397109, 1766617},   // NoteGs4
    {11977, 842621, 1228457},   // NoteA4
    {11978, -75338, -298724},   // NoteAs4
    {11904, 2614942, 2057816},   // NoteB4
    {11963, 447621, -178633},   // NoteC5
    {0, 0, 0},   // NoteHold
    {31425, 521616, 47746},   // Bell
    {39600, -3729902, -8033900},   // Boot
};

/* Where a script starts and where it ends up, by its notes. */
static int firstHz(const SoundSets::Script& s) { return s.segments[0].a; }
static int lastHz(const SoundSets::Script& s) {
    int hz = 0;
    for (int i = 0; i < s.count; ++i) {
        if (s.segments[i].wave == Wave::Note) hz = s.segments[i].b;
    }
    return hz;
}

/* Which way it goes, as an ear has it: from the middle of its first note to the
 * middle of its last, or along the glide where it has one note. A drum's every
 * note drops as its skin settles, and a run of them can still climb. */
static int climb(const SoundSets::Script& s) {
    int first = 0, last = 0, notes = 0, slide = 0;
    for (int i = 0; i < s.count; ++i) {
        const Segment& g = s.segments[i];
        if (g.wave != Wave::Note) continue;
        last = g.a + g.b;
        slide = g.b - g.a;
        if (notes++ == 0) first = last;
    }
    return notes == 1 ? slide : last - first;
}

static void checkDefault(Board& board) {
    CHECK(board.soundSet() == SoundSets::DEFAULT_SET, "a new console does not play its own set");
    for (size_t i = 0; i < VOCABULARY_SIZE; ++i) {
        const std::vector<int16_t> s = renderOne(board, VOCABULARY[i].cue);
        const SoundPrint p = printOf(s);
        double energy = 0;
        for (const int16_t v : s) energy += static_cast<double>(v) * v;
        /* A sum of random signs is about the root of the energy; a hundredth
         * of that is far over any rounding and far under any change. */
        const double slack = 1.0 + 0.01 * std::sqrt(energy);
        const SoundPrint& want = DEFAULT_SET[i];
        CHECK(p.samples == want.samples && std::fabs(p.a - want.a) < slack &&
                  std::fabs(p.b - want.b) < slack,
              "the default set's %s is not as it was", VOCABULARY[i].name);
        CHECK(SoundSets::script(SoundSets::DEFAULT_SET, VOCABULARY[i].cue).segments == nullptr,
              "%s: the default set is BoardAudioCues.cpp's and has no script here",
              VOCABULARY[i].name);
    }
}

static void checkScript(const char* set, const Word& w, const SoundSets::Script& s) {
    CHECK(s.segments != nullptr && s.count > 0 && s.count <= MAX_SEGMENTS, "%s has no %s", set,
          w.name);
    if (s.segments == nullptr) return;
    CHECK(s.segments[0].wave == Wave::Note,
          "%s %s does not begin with a note, so asked for again it would not be struck", set, w.name);
    for (int i = 0; i < s.count; ++i) {
        const Segment& g = s.segments[i];
        if (g.wave != Wave::Note) continue;
        CHECK(SoundSets::timbre(g.c) != nullptr, "%s %s: note %d has no timbre", set, w.name, i);
        CHECK(g.a <= 1568 && g.b <= 1568, "%s %s: note %d is shrill", set, w.name, i);
    }
    switch (w.cue) {
        case Sound::Select: case Sound::Correct: case Sound::Reveal: case Sound::Coin:
        case Sound::LevelUp: case Sound::Victory: case Sound::HighScore: case Sound::Pop:
            CHECK(climb(s) > 0, "%s %s does not rise", set, w.name);
            break;
        case Sound::Wrong: case Sound::GameOver: case Sound::Whoosh:
            CHECK(climb(s) < 0, "%s %s does not fall", set, w.name);
            break;
        case Sound::YourTurn:
            CHECK(climb(s) == 0, "%s %s leans one way", set, w.name);
            break;
        default:
            break;
    }
    /* Cinnamon and the piano are played by pitch: a set changes only what
     * they are played on. */
    static const int PADS[] = {392, 523, 659, 784};
    static const int KEYS_HZ[] = {262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494, 523};
    int pitch = 0;
    if (w.cue >= Sound::Pad1 && w.cue <= Sound::Pad4) {
        pitch = PADS[static_cast<int>(w.cue) - static_cast<int>(Sound::Pad1)];
    } else if (w.cue >= Sound::NoteC4 && w.cue <= Sound::NoteC5) {
        pitch = KEYS_HZ[static_cast<int>(w.cue) - static_cast<int>(Sound::NoteC4)];
        CHECK(s.segments[0].ms == SOUND_NOTE_MS, "%s %s is held for %d ms", set, w.name,
              s.segments[0].ms);
    }
    if (pitch != 0) {
        CHECK(s.count == 1 && firstHz(s) == pitch && lastHz(s) == pitch, "%s %s is not at %d Hz",
              set, w.name, pitch);
    }
}

static void checkSet(Board& board, uint8_t set) {
    const char* name = SoundSets::name(set);
    std::printf("%-12s %8s %8s %8s %8s\n", name, "heard", "/default", "loud", "peak");
    for (const Word& w : VOCABULARY) {
        const SoundSets::Script script = SoundSets::script(set, w.cue);
        if (w.cue == Sound::Boot || w.cue == Sound::NoteHold) {
            CHECK(script.segments == nullptr, "%s has a %s of its own", name, w.name);
            continue;
        }
        checkScript(name, w, script);
        board.setSoundSet(SoundSets::DEFAULT_SET);
        const std::vector<int16_t> own = renderOne(board, w.cue);
        board.setSoundSet(set);
        const std::vector<int16_t> theirs = renderOne(board, w.cue);
        const Measure was = measure(own);
        const Measure is = measure(theirs);
        CHECK(own != theirs, "%s %s is the default's", name, w.name);
        const double length = is.audibleMs / was.audibleMs;
        const double louder = is.loudness - was.loudness;
        std::printf("%-12s %8.0f %8.2f %+8.1f %8.1f\n", w.name, is.audibleMs, length, louder,
                    is.peakDb);
        CHECK(length > 0.70 && length < 1.40, "%s %s is heard %.2f times as long as the default's",
              name, w.name, length);
        CHECK(louder > -4.0 && louder < 1.5, "%s %s is %+.1f dB beside the default's", name, w.name,
              louder);
        CHECK(is.clipped == 0 && is.peakDb < -0.3, "%s %s peaks at %.1f dB, %d samples clipped", name,
              w.name, is.peakDb, is.clipped);
        CHECK(is.lastSample <= 328, "%s %s ends on a step of %d", name, w.name, is.lastSample);
    }
}

/* What a player goes by with eyes shut: a right answer ends well above where a
 * wrong one does. And no set may pass for another. */
static void checkApart(Board& board) {
    std::vector<std::vector<int16_t>> right, tap;
    for (uint8_t set = 0; set < SoundSets::count(); ++set) {
        board.setSoundSet(set);
        right.push_back(renderOne(board, Sound::Correct));
        tap.push_back(renderOne(board, Sound::Tap));
        CHECK(renderOne(board, Sound::Wrong) != right.back(), "%s: right is wrong", SoundSets::name(set));
        if (set == SoundSets::DEFAULT_SET) continue;
        CHECK(lastHz(SoundSets::script(set, Sound::Correct)) >=
                  2 * lastHz(SoundSets::script(set, Sound::Wrong)),
              "%s: right ends less than an octave above wrong", SoundSets::name(set));
        for (uint8_t other = 0; other < set; ++other) {
            CHECK(right[other] != right[set] && tap[other] != tap[set], "%s sounds like %s",
                  SoundSets::name(set), SoundSets::name(other));
            CHECK(std::strcmp(SoundSets::name(other), SoundSets::name(set)) != 0, "two sets are called %s",
                  SoundSets::name(set));
        }
    }
}

/* "As the theme": every theme has a set, the console plays that one, and a
 * number stored for a set that has gone is the default's. */
extern uint8_t soundStubTheme;
static void checkThemes(Board& board) {
    const uint8_t follow = SoundSets::asTheTheme();
    CHECK(follow >= SoundSets::count(), "As the theme is one of the sets");
    std::vector<int> used(SoundSets::count(), 0);
    for (uint8_t t = 0; t < static_cast<uint8_t>(Board::ThemeMode::Count); ++t) {
        soundStubTheme = t;
        const uint8_t fit = SoundSets::forTheme(t);
        CHECK(fit < SoundSets::count(), "theme %d plays a set that is not there", t);
        if (fit >= SoundSets::count()) continue;
        ++used[fit];
        board.setSoundSet(follow);
        CHECK(board.soundSet() == follow && board.soundSetPlaying() == fit, "theme %d plays another set", t);
        const std::vector<int16_t> followed = renderOne(board, Sound::Correct);
        board.setSoundSet(fit);
        CHECK(board.soundSetPlaying() == fit && renderOne(board, Sound::Correct) == followed,
              "theme %d does not sound like %s", t, SoundSets::name(fit));
    }
    soundStubTheme = 0;
    for (uint8_t set = 0; set < SoundSets::count(); ++set) {
        CHECK(used[set] > 0, "no theme plays %s", SoundSets::name(set));
    }
    for (uint8_t choice = 0; choice <= follow; ++choice) {
        CHECK(SoundSets::fromStored(SoundSets::stored(choice)) == choice, "%s is stored as something else",
              SoundSets::name(choice));
    }
    CHECK(SoundSets::fromStored(200) == SoundSets::DEFAULT_SET, "a set that has gone is not the default");
}

int main(int argc, char** argv) {
    static Board board;
    codecUp = true;
    if (argc > 1 && std::strcmp(argv[1], "--print") == 0) {
        for (const Word& w : VOCABULARY) {
            const SoundPrint p = printOf(renderOne(board, w.cue));
            std::printf("    {%ld, %.0f, %.0f},   // %s\n", p.samples, p.a, p.b, w.name);
        }
        return 0;
    }

    checkDefault(board);
    CHECK(SoundSets::count() >= 3, "fewer than two sets beside the default");
    for (uint8_t set = 1; set < SoundSets::count(); ++set) checkSet(board, set);
    checkApart(board);
    checkThemes(board);

    /* The spoken phrase is every set's, and a set nobody has is refused. */
    board.setSoundSet(1);
    const std::vector<int16_t> spoken = renderOne(board, Sound::Boot);
    board.setSoundSet(static_cast<uint8_t>(SoundSets::asTheTheme() + 1));
    CHECK(board.soundSet() == 1, "a set that is not there was taken");
    board.setSoundSet(SoundSets::DEFAULT_SET);
    CHECK(measure(spoken).audibleMs > 2000, "the spoken phrase is gone from a set");
    CHECK(SoundSets::timbre(0) == nullptr && SoundSets::timbre(TIMBRE_COUNT - 1) == nullptr &&
              SoundSets::timbre(0xFFFF) == nullptr,
          "a set answers for a timbre of the console's own");

    std::printf(failures == 0 ? "ok\n" : "%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
