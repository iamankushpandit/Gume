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
 *   1..16      the first run is under way, at that step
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
    /* Nearby play was switched on: name the consoles in the room now, or
     * skip. It comes after Nearby in ORDER and takes the next number free,
     * because the numbers before it are stored on consoles part way through. */
    NearbyNames = 16,
    /* Keep this tablet on Braino: Android's screen pinning (hal/ScreenPin.h).
     * Asked only where the platform can pin, so on Android alone; it comes
     * after the consoles nearby and takes the next number free. */
    Kiosk = 17,
};

/* The order they are asked in, which is not a fact about their numbers. */
constexpr Step ORDER[] = {
    Step::Language, Step::Welcome,  Step::Orientation, Step::AdminName,   Step::AdminPin,
    Step::Wifi,     Step::TimeZone, Step::Sound,       Step::Look,        Step::Players,
    Step::Games,    Step::Nearby,   Step::NearbyNames, Step::Kiosk,       Step::Privacy,
    Step::Tour,     Step::Finish,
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

/* What decides whether a step is asked, or a page of the tour shown, at all. */
struct Facts {
    bool languages = false;   // more than one language in this image
    bool network = false;     // a Wi-Fi network is set up, or being joined: the clock has a zone to be in
    bool sound = false;       // there is something to make a sound with
    /* The screen can be turned (hal/ScreenTurns.h). A television cannot, so
     * the console under one is not asked which way up it is, and nothing is
     * stored for that question: the layout stays at its landscape default. */
    bool turns = false;
    /* This console takes games from a card: the tour has a page about them.
     * Nothing is asked about it. Two facts make it, see cardsTaken(). */
    bool cards = false;
    /* The launcher's A to Z letters are switched off (issue 207): the tour's
     * page about them is not shown. Named for the exception so that a Facts
     * left at its defaults has the letters, as a console does. */
    bool noLetters = false;
    /* The launcher has the group games' tile (engine/GroupGames.h): a console
     * with HDMI. The tour has a page about it. */
    bool groupGames = false;
    /* Nearby play is on: the beacon and the sharing, both stored. It is the
     * answer to the Nearby step, so the step after it comes and goes with
     * that answer, as the time zone does with the network, and a power cut
     * on it resumes there only while Nearby play is still on. */
    bool nearby = false;
    /* The platform can keep the screen on Braino (ScreenPin::available()):
     * Android, and nowhere else. The question is asked only there. */
    bool pins = false;
};

/* Facts::cards from its two halves: the image carries card games at all
 * (GUME_CARD_GAMES), and this console takes a card (WasmFiles::takesCards(),
 * false where its profile says `cards = none`, the Meta Portal+). The
 * launcher's card mark and the Expansions tile ask the same two, so the tour
 * never speaks of a card the launcher has no place for. */
constexpr bool cardsTaken(bool imageHasCardGames, bool consoleTakesCards) {
    return imageHasCardGames && consoleTakesCards;
}

constexpr bool asked(Step step, const Facts& facts) {
    return step == Step::Language      ? facts.languages
           : step == Step::Orientation ? facts.turns
           : step == Step::TimeZone    ? facts.network
           : step == Step::Sound       ? facts.sound
           : step == Step::NearbyNames ? facts.nearby
           : step == Step::Kiosk       ? facts.pins
                                       : true;
}

/* THE FOUR BUTTONS UNDER A STEP.
 *
 * Back, Leave setup, Skip and Next. Each is always the same word in the same
 * place and does one thing, by the owner's decision of 24 December 2026:
 *
 *   Back         the step before
 *   Leave setup  ends the whole setup, once it has been asked whether that
 *                is meant
 *   Skip         passes this step and stores nothing for it
 *   Next         goes on with what the step shows
 *
 * Skip and Next were one button until then, which read Skip while the step
 * had no answer, and somebody who had looked at a step and wanted the way on
 * found only a way to pass it by. Every choice is stored as it is made, so
 * neither has anything to store, and Skip takes nothing back. Nor does it
 * change the sound or the brightness: a new console has been at the medium
 * both sliders show since it started (hal/StartLevels.h).
 *
 * A step says here only what counts as its answer. Which buttons it has, and
 * whether Next can be pressed, follow from that, and no screen decides either
 * for itself: a step that has to be answered shows no Skip and a step that
 * can be passed by shows one (the owner's rule of 23 December 2026), and Next
 * is dimmed where a step shows nothing yet to go on with.
 *
 *   Nothing   the step asks nothing, so there is nothing to skip
 *   Required  the step has to be answered: no Skip, and Next without an
 *             answer asks instead of going on
 *   Shown     what the step shows is an answer from the start, in force
 *             already: a language, a position, a name, a zone, a level, a
 *             theme, the players, their games, Off or On. Next keeps it.
 *   Network   a Wi-Fi network is set up. It is chosen on Wi-Fi's own
 *             screen, so the answer is what was stored there, or is about to
 *             be: one still being joined counts until it is given up on. So
 *             does being connected with none set up here, as a computer or a
 *             tablet can be through its own system. Its clock is the
 *             system's too, zone and all, so the time zone is not asked
 *             (Facts::network). Next waits for it.
 *   Named     a console heard here has a name given here, on Nearby's own
 *             screen. Walking out of range does not take it back. Next
 *             waits for it. */
enum class Answer : uint8_t { Nothing, Required, Shown, Network, Named };

constexpr Answer answeredBy(Step step) {
    switch (step) {
        /* Pages to read, with nothing asked: Next goes on and stores
         * nothing, so a Skip beside it would be the same press under a
         * second name. Welcome's Start and Finish's Finish are those. */
        case Step::Welcome:
        case Step::Privacy:
        case Step::Finish:
            return Answer::Nothing;
        /* The tour has its own way past it, End tour, on every page. */
        case Step::Tour:
            return Answer::Nothing;
        /* The one step that has to be answered, by the owner's decision of
         * 23 December 2026. The administrator's PIN is what keeps a young
         * player out of the settings and the players' games, and 0000 is the
         * same on every new console, so it is answered by choosing a PIN or
         * by saying in words that 0000 is meant: Next with 0000 asks "Keep
         * 0000?", and there is no Skip that would say it in one press. A
         * console that has a PIN of its own, in Set up again, has its answer
         * and goes on. */
        case Step::AdminPin:
            return Answer::Required;
        /* Every question a new console has an answer to already, which the
         * step shows: the language, the layout, the administrator's name
         * ("Admin"), the zone (Automatic), the sound, the screen, the
         * players (the administrator and Guest), their games (each game's
         * default), Nearby play (off) and the tablet kept on Braino (no). */
        case Step::Language:
        case Step::Orientation:
        case Step::AdminName:
        case Step::TimeZone:
        case Step::Sound:
        case Step::Look:
        case Step::Players:
        case Step::Games:
        case Step::Nearby:
        case Step::Kiosk:
            return Answer::Shown;
        case Step::Wifi:
            return Answer::Network;
        case Step::NearbyNames:
            return Answer::Named;
    }
    return Answer::Nothing;
}

constexpr bool mustAnswer(Step step) { return answeredBy(step) == Answer::Required; }
constexpr bool offersSkip(Step step) {
    return answeredBy(step) != Answer::Nothing && !mustAnswer(step);
}
/* A step with nothing to go on with until its answer is there: Next is dimmed
 * and does nothing, and Skip is the way past it. */
constexpr bool nextWaits(Step step) {
    return answeredBy(step) == Answer::Network || answeredBy(step) == Answer::Named;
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

/* THE TOUR's pages, in the order they are shown. Unlike a step, a page is
 * never stored -- a power cut in the tour comes back to the tour's first
 * page -- so a page may go in anywhere and the numbers may move. Each page
 * draws a real screen and rings the control it is about (SetupTour.cpp). */
enum class TourPage : uint8_t {
    Tiles,     // a game's tile
    Group,     // the group games' tile
    Pages,     // Prev, Next and the letters
    Name,      // who is playing
    Lock,      // the padlock, and the speaker beside it
    Gear,      // Settings
    Game,      // Home, in a game's top bar
    Picker,    // the player picker
    Edit,      // a player's Edit
    Games,     // a player's list of games
    Cards,     // Expansions, and what a card's games look like in the launcher
    Apps,      // the apps that are not games
};
constexpr uint8_t TOUR_PAGE_COUNT = static_cast<uint8_t>(TourPage::Apps) + 1;

/* Games from a card are spoken of only where a card can bring any. */
constexpr bool shown(TourPage page, const Facts& facts) {
    return page == TourPage::Cards ? facts.cards
         : page == TourPage::Group ? facts.groupGames
         : page == TourPage::Pages ? !facts.noLetters
                                   : true;
}

/** The tour's first page, the one after and the one before: the first page
 *  is before itself and the last after itself, as with the steps. */
constexpr TourPage tourFirst(const Facts& facts) {
    for (uint8_t i = 0; i < TOUR_PAGE_COUNT; ++i) {
        if (shown(static_cast<TourPage>(i), facts)) return static_cast<TourPage>(i);
    }
    return TourPage::Apps;
}
constexpr TourPage tourNext(TourPage page, const Facts& facts) {
    for (uint8_t i = static_cast<uint8_t>(static_cast<uint8_t>(page) + 1); i < TOUR_PAGE_COUNT; ++i) {
        if (shown(static_cast<TourPage>(i), facts)) return static_cast<TourPage>(i);
    }
    return page;
}
constexpr TourPage tourBack(TourPage page, const Facts& facts) {
    for (uint8_t i = static_cast<uint8_t>(page); i > 0; --i) {
        if (shown(static_cast<TourPage>(i - 1), facts)) return static_cast<TourPage>(i - 1);
    }
    return page;
}
constexpr uint8_t tourCount(const Facts& facts) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < TOUR_PAGE_COUNT; ++i) {
        if (shown(static_cast<TourPage>(i), facts)) ++n;
    }
    return n;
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

/* Setting up again always asks, 0000 as well: it is opened from Settings by
 * whoever holds a console the administrator left there, and its steps change
 * the players, their games and the PIN (issue 188's second door). */
constexpr bool asksPinToSetUpAgain() { return true; }

/* Setting up again deletes nobody, and the administrator's own profile is
 * never removed. */
constexpr bool mayRemovePlayer(Mode mode, bool isAdministrator) {
    return mode == Mode::First && !isAdministrator;
}

}   // namespace SetupFlow
