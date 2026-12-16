// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The first-time setup, as questions in an order: which comes next, which is
 * not asked on this console, where a power cut left off, and what a console
 * does about it when it starts.
 *
 * Pure C++ with no Arduino, so test/host/setup_flow_test.cpp checks it on a
 * PC. The screen is SetupScreen; what starts it and what it leaves behind is
 * AppRuntimeSetup.cpp.
 *
 * ONE BYTE IS STORED (Board::setupStage()), for the console and not for a
 * player:
 *
 *   0          nothing recorded: a console that has never been set up, or one
 *              that had players before this firmware knew about setting up
 *   1..15      the first run is under way, at that step
 *   OFFER      it had players already: offer its administrator the tour, once
 *   DONE       finished, skipped, or not wanted
 *
 * A factory reset clears all storage and so brings the first run back. The
 * numbers are stored, so a step keeps its number: a new step takes a new one
 * and goes into ORDER wherever it belongs. */

#include <stdint.h>

namespace SetupFlow {

enum class Step : uint8_t {
    Language = 1,
    Welcome = 2,
    Orientation = 3,
    AdminName = 4,
    AdminPin = 5,
    Wifi = 6,
    TimeZone = 7,
    Sound = 8,
    Look = 9,
    Players = 10,
    Games = 11,
    Nearby = 12,
    Privacy = 13,
    Tour = 14,
    Finish = 15,
};

/* The order they are asked in, which is not a fact about their numbers. */
constexpr Step ORDER[] = {
    Step::Language, Step::Welcome,  Step::Orientation, Step::AdminName, Step::AdminPin,
    Step::Wifi,     Step::TimeZone, Step::Sound,       Step::Look,      Step::Players,
    Step::Games,    Step::Nearby,   Step::Privacy,     Step::Tour,      Step::Finish,
};
constexpr uint8_t STEP_COUNT = sizeof(ORDER) / sizeof(ORDER[0]);

constexpr uint8_t STAGE_NONE = 0;
constexpr uint8_t STAGE_OFFER = 254;
constexpr uint8_t STAGE_DONE = 255;

/* Why the screen is up.
 *
 *   First   the one time, on a new console: its step is stored
 *   Again   the administrator asked for it in Settings: nothing is stored,
 *           every choice is already in force as it is made, and nobody is
 *           removed
 *   Tour    the tour by itself */
enum class Mode : uint8_t { First, Again, Tour };

/* What decides whether a step is asked at all. */
struct Facts {
    bool languages = false;   // more than one language in this image
    bool network = false;     // a Wi-Fi network is set up: the clock has a zone to be in
    bool sound = false;       // there is something to make a sound with
};

constexpr bool asked(Step step, const Facts& facts) {
    return step == Step::Language   ? facts.languages
           : step == Step::TimeZone ? facts.network
           : step == Step::Sound    ? facts.sound
                                    : true;
}

constexpr uint8_t indexOf(Step step) {
    for (uint8_t i = 0; i < STEP_COUNT; ++i) {
        if (ORDER[i] == step) return i;
    }
    return 0;
}

/** The first step this console is asked. */
constexpr Step first(const Facts& facts) {
    for (uint8_t i = 0; i < STEP_COUNT; ++i) {
        if (asked(ORDER[i], facts)) return ORDER[i];
    }
    return Step::Finish;
}

/** The step after this one; Finish is after itself. */
constexpr Step next(Step step, const Facts& facts) {
    for (uint8_t i = static_cast<uint8_t>(indexOf(step) + 1); i < STEP_COUNT; ++i) {
        if (asked(ORDER[i], facts)) return ORDER[i];
    }
    return Step::Finish;
}

/** The step before this one; the first step is before itself. */
constexpr Step back(Step step, const Facts& facts) {
    for (uint8_t i = indexOf(step); i > 0; --i) {
        if (asked(ORDER[i - 1], facts)) return ORDER[i - 1];
    }
    return step;
}

/** How many steps this console is asked, and which of them this is (from 1). */
constexpr uint8_t count(const Facts& facts) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < STEP_COUNT; ++i) {
        if (asked(ORDER[i], facts)) ++n;
    }
    return n;
}
constexpr uint8_t position(Step step, const Facts& facts) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < STEP_COUNT; ++i) {
        if (asked(ORDER[i], facts)) ++n;
        if (ORDER[i] == step) break;
    }
    return n;
}

/** Whether a stored byte names a step this firmware knows. */
constexpr bool isStep(uint8_t stage) {
    for (uint8_t i = 0; i < STEP_COUNT; ++i) {
        if (static_cast<uint8_t>(ORDER[i]) == stage) return true;
    }
    return false;
}

/* What a console does about setting up when it starts. */
enum class AtBoot : uint8_t { Nothing, Run, Offer };

/* `hadPlayers` is asked before the first boot makes its own Admin profile.
 * A console with players and nothing recorded has been in use: it is never
 * taken through the questions, only offered the tour. A number this firmware
 * does not know is a step of a newer one, which was not finished. */
constexpr AtBoot atBoot(uint8_t stage, bool hadPlayers) {
    return stage == STAGE_DONE    ? AtBoot::Nothing
           : stage == STAGE_OFFER ? AtBoot::Offer
           : stage == STAGE_NONE  ? (hadPlayers ? AtBoot::Offer : AtBoot::Run)
                                  : AtBoot::Run;
}

/** Where the first run starts or carries on, from what was stored. */
constexpr Step resumeAt(uint8_t stage, const Facts& facts) {
    if (!isStep(stage)) return first(facts);
    const Step step = static_cast<Step>(stage);
    return asked(step, facts) ? step : next(step, facts);
}

/* The first run asks for no PIN because none has been chosen. Once one has,
 * whoever carries on after a power cut or an idle screen shows they know it:
 * the steps can change the PIN, the players and the network. */
constexpr bool asksPinToCarryOn(uint16_t adminPin) { return adminPin != 0; }

/* Setting up again deletes nobody, and the administrator's own profile is
 * never removed. */
constexpr bool mayRemovePlayer(Mode mode, bool isAdministrator) {
    return mode == Mode::First && !isAdministrator;
}

}   // namespace SetupFlow
