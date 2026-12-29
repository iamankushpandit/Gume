// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of src/engine/SetupFlow.h: the first-time setup's questions.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/setup_flow_test.cpp -o setup_flow_test && ./setup_flow_test
//
// Next and Back walk the same steps in opposite directions; a step that has
// nothing to ask on this console is never landed on; a power cut resumes at
// the step it happened on; a console that already had players is offered the
// tour and never asked; and the stored numbers do not move. A console
// whose screen cannot turn -- the Raspberry Pi on a television -- is never
// asked which way up it is, and the tour speaks of games from a card only on
// a console that takes them -- not the Meta Portal+, whose image has card
// games and whose profile takes none. Naming the consoles in the room is
// asked only once Nearby play is on. A step that has to be answered -- the
// administrator's PIN, and no other -- offers no Skip, and a step that can be
// passed by does (the owner's rule of 23 December 2026); a page to read and
// the tour ask nothing and have none. Next is a button of its own beside it
// (the owner's decision of 24 December): it keeps what a step shows, and
// waits, dimmed, on the two steps that show nothing until a network is set up
// or a console named.

#include "engine/SetupFlow.h"

#include <cstdio>
#include <initializer_list>

using namespace SetupFlow;

static int failures = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            ++failures;                                          \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);     \
            std::printf(__VA_ARGS__);                            \
            std::printf("\n");                                   \
        }                                                        \
    } while (0)

static int num(Step s) { return static_cast<int>(s); }

static Facts factsFrom(int bits) {
    Facts f;
    f.languages = (bits & 1) != 0;
    f.network = (bits & 2) != 0;
    f.sound = (bits & 4) != 0;
    f.turns = (bits & 8) != 0;
    f.cards = (bits & 16) != 0;
    f.nearby = (bits & 32) != 0;
    f.pins = (bits & 64) != 0;
    f.groupGames = (bits & 128) != 0;
    return f;
}

constexpr int FACT_BITS = 256;

/* The consoles there are, as their facts come out (SetupScreen::facts():
 * whether the image has card games, then WasmFiles::takesCards()): an ESP32
 * board with a card slot takes card games and turns (one with none is the
 * portal's case, no cards); the Raspberry Pi takes card games and
 * stands under a television; the PC build takes none and turns; the Meta
 * Portal+ has card games in its image and a profile saying `cards = none`. */
static Facts board() {
    Facts f;
    f.turns = true;
    f.cards = cardsTaken(true, true);
    return f;
}
static Facts television() {
    Facts f;
    f.turns = false;
    f.cards = cardsTaken(true, true);
    f.groupGames = true;
    return f;
}
static Facts computer() {
    Facts f;
    f.turns = true;
    f.cards = cardsTaken(false, true);
    return f;
}
static Facts portal() {
    Facts f;
    f.turns = true;
    f.cards = cardsTaken(true, false);
    return f;
}

static void testWalk() {
    for (int bits = 0; bits < FACT_BITS; ++bits) {
        const Facts f = factsFrom(bits);
        const uint8_t total = count(f);
        CHECK(total == STEP_COUNT - 6 + (f.languages ? 1 : 0) + (f.network ? 1 : 0) + (f.sound ? 1 : 0) +
                           (f.turns ? 1 : 0) + (f.nearby ? 1 : 0) + (f.pins ? 1 : 0),
              "facts %d ask %u steps", bits, total);
        Step s = first(f);
        CHECK(s == (f.languages ? Step::Language : Step::Welcome), "facts %d begin at %d", bits, num(s));
        uint8_t walked = 1;
        while (s != Step::Finish && walked <= STEP_COUNT) {
            CHECK(asked(s, f), "facts %d landed on step %d, which is not asked", bits, num(s));
            CHECK(position(s, f) == walked, "facts %d: step %d is number %u, walked %u", bits, num(s),
                  position(s, f), walked);
            const Step after = next(s, f);
            CHECK(after != s, "facts %d: next stands still at %d", bits, num(s));
            CHECK(back(after, f) == s, "facts %d: back from %d is %d, not %d", bits, num(after),
                  num(back(after, f)), num(s));
            s = after;
            ++walked;
        }
        CHECK(s == Step::Finish, "facts %d never finish", bits);
        CHECK(walked == total, "facts %d: walked %u of %u", bits, walked, total);
        CHECK(next(Step::Finish, f) == Step::Finish, "there is something after Finish");
        CHECK(back(first(f), f) == first(f), "there is something before the first step");
    }
}

/* A network set up at the Wi-Fi step adds the time zone after it, and taking
 * one away does not leave anybody standing on a step that is gone. */
static void testNetworkArrives() {
    Facts f;
    CHECK(next(Step::Wifi, f) == Step::Look, "no network and no sound: after Wi-Fi comes the look");
    f.network = true;
    CHECK(next(Step::Wifi, f) == Step::TimeZone, "a network: after Wi-Fi comes the time zone");
    f.network = false;
    CHECK(back(Step::TimeZone, f) == Step::Wifi, "back from a zone no longer asked");
    CHECK(next(Step::TimeZone, f) == Step::Look, "on from a zone no longer asked");
}

/* A screen that cannot turn is not asked about: Welcome leads straight to the
 * administrator's name, and back from the name is Welcome. */
static void testTelevision() {
    const Facts tv = television();
    CHECK(!asked(Step::Orientation, tv), "a television is asked which way up it is");
    CHECK(next(Step::Welcome, tv) == Step::AdminName, "on a television Welcome leads to %d",
          num(next(Step::Welcome, tv)));
    CHECK(back(Step::AdminName, tv) == Step::Welcome, "on a television back from the name is %d",
          num(back(Step::AdminName, tv)));
    CHECK(count(tv) + 1 == count(board()), "a television is asked one question fewer than a board");
    /* A first run cut at the question on a console that is now under a
     * television carries on at the next one asked. */
    CHECK(resumeAt(static_cast<uint8_t>(Step::Orientation), tv) == Step::AdminName,
          "resumed at %d", num(resumeAt(static_cast<uint8_t>(Step::Orientation), tv)));
    const Facts held = board();
    CHECK(asked(Step::Orientation, held), "a board is not asked which way up it is");
    CHECK(next(Step::Welcome, held) == Step::Orientation, "on a board Welcome leads to %d",
          num(next(Step::Welcome, held)));
    CHECK(asked(Step::Orientation, computer()), "the PC build is not asked which way up it is");
}

/* Nearby play switched on at its step brings the naming after it; switched
 * off, or off after a power cut, the naming is passed by. */
static void testNearbyNames() {
    Facts f;
    CHECK(!asked(Step::NearbyNames, f), "naming asked with Nearby play off");
    CHECK(next(Step::Nearby, f) == Step::Privacy, "Nearby off: after Nearby comes %d",
          num(next(Step::Nearby, f)));
    const uint8_t without = count(f);
    f.nearby = true;
    CHECK(asked(Step::NearbyNames, f), "naming not asked with Nearby play on");
    CHECK(next(Step::Nearby, f) == Step::NearbyNames, "Nearby on: after Nearby comes %d",
          num(next(Step::Nearby, f)));
    CHECK(next(Step::NearbyNames, f) == Step::Privacy, "after naming comes %d",
          num(next(Step::NearbyNames, f)));
    CHECK(back(Step::Privacy, f) == Step::NearbyNames, "back from privacy is %d",
          num(back(Step::Privacy, f)));
    CHECK(back(Step::NearbyNames, f) == Step::Nearby, "back from naming is %d",
          num(back(Step::NearbyNames, f)));
    CHECK(count(f) == without + 1, "Nearby on adds one step, not %d", count(f) - without);
    CHECK(position(Step::NearbyNames, f) == position(Step::Nearby, f) + 1,
          "naming is not the step after Nearby");
    /* A power cut on the naming: back to it while Nearby play is on, and on
     * to privacy if it was switched off since (from the serial console). */
    const uint8_t stored = static_cast<uint8_t>(Step::NearbyNames);
    CHECK(isStep(stored), "the naming's number is not a step");
    CHECK(resumeAt(stored, f) == Step::NearbyNames, "resumed at %d", num(resumeAt(stored, f)));
    f.nearby = false;
    CHECK(resumeAt(stored, f) == Step::Privacy, "Nearby off since: resumed at %d",
          num(resumeAt(stored, f)));
    CHECK(back(Step::NearbyNames, f) == Step::Nearby, "back from a naming no longer asked");
}

/* Keeping the tablet on Braino is asked only where the platform can pin
 * (Android), after the naming and before privacy, and can be passed by. */
static void testKiosk() {
    Facts f;
    CHECK(!asked(Step::Kiosk, f), "a console that cannot pin is asked to");
    CHECK(next(Step::Nearby, f) == Step::Privacy, "cannot pin: after Nearby comes %d",
          num(next(Step::Nearby, f)));
    const uint8_t without = count(f);
    f.pins = true;
    CHECK(asked(Step::Kiosk, f), "a tablet that can pin is not asked");
    CHECK(next(Step::Nearby, f) == Step::Kiosk, "can pin: after Nearby comes %d",
          num(next(Step::Nearby, f)));
    CHECK(next(Step::Kiosk, f) == Step::Privacy, "after keeping comes %d",
          num(next(Step::Kiosk, f)));
    CHECK(back(Step::Privacy, f) == Step::Kiosk, "back from privacy is %d",
          num(back(Step::Privacy, f)));
    CHECK(count(f) == without + 1, "pinning adds one step, not %d", count(f) - without);
    f.nearby = true;
    CHECK(next(Step::NearbyNames, f) == Step::Kiosk, "after naming comes %d",
          num(next(Step::NearbyNames, f)));
    CHECK(offersSkip(Step::Kiosk), "the question has to be answered");
    const uint8_t stored = static_cast<uint8_t>(Step::Kiosk);
    CHECK(isStep(stored), "the step's number is not a step");
    CHECK(resumeAt(stored, f) == Step::Kiosk, "resumed at %d", num(resumeAt(stored, f)));
    f.pins = false;
    CHECK(resumeAt(stored, f) == Step::Privacy, "cannot pin: resumed at %d",
          num(resumeAt(stored, f)));
}

/* Skip and Next, step by step. Every step has a decision here, and a step
 * added to the setup fails this test until it is given one. */
struct StepDecision {
    Step step;
    Answer answer;
    const char* why;
};
static const StepDecision DECISIONS[] = {
    {Step::Language,    Answer::Shown,   "the language shown is kept"},
    {Step::Welcome,     Answer::Nothing, "a page to read: Start goes on and stores nothing"},
    {Step::Orientation, Answer::Shown,   "the layout is kept"},
    {Step::AdminName,   Answer::Shown,   "the administrator stays Admin"},
    {Step::AdminPin,    Answer::Required, "0000 is kept only by saying so: Keep 0000?"},
    {Step::Wifi,        Answer::Network, "chosen on Wi-Fi's own screen"},
    {Step::TimeZone,    Answer::Shown,   "the zone stays Automatic"},
    {Step::Sound,       Answer::Shown,   "the sound is kept"},
    {Step::Look,        Answer::Shown,   "the light, theme and saver are kept"},
    {Step::Players,     Answer::Shown,   "the administrator and Guest"},
    {Step::Games,       Answer::Shown,   "each game's default"},
    {Step::Nearby,      Answer::Shown,   "Nearby play stays off"},
    {Step::NearbyNames, Answer::Named,   "named on Nearby's own screen"},
    {Step::Kiosk,       Answer::Shown,   "the tablet stays Android's"},
    {Step::Privacy,     Answer::Nothing, "a page to read: Next goes on and stores nothing"},
    {Step::Tour,        Answer::Nothing, "it has End tour"},
    {Step::Finish,      Answer::Nothing, "the last page"},
};
static_assert(sizeof(DECISIONS) / sizeof(DECISIONS[0]) == STEP_COUNT, "a step with no decision");

static void testSkipAndNext() {
    for (uint8_t i = 0; i < STEP_COUNT; ++i) {
        const Step s = ORDER[i];
        const StepDecision* d = nullptr;
        for (const StepDecision& each : DECISIONS) {
            if (each.step == s) d = &each;
        }
        CHECK(d != nullptr, "step %d has no decision", num(s));
        if (d == nullptr) continue;
        CHECK(answeredBy(s) == d->answer, "step %d (%s): answered by %d", num(s), d->why,
              static_cast<int>(answeredBy(s)));
        /* The owner's rule: Skip exactly where something is asked that does
         * not have to be answered. */
        const bool must = d->answer == Answer::Required;
        const bool offers = d->answer != Answer::Nothing && !must;
        CHECK(mustAnswer(s) == must, "step %d (%s): %s", num(s), d->why,
              must ? "can be passed by unanswered" : "has to be answered");
        CHECK(offersSkip(s) == offers, "step %d (%s): Skip %s", num(s), d->why,
              offers ? "missing" : "offered");
        /* Next waits only for what is given on another screen; on every other
         * step the console has an answer already and Next keeps it. */
        const bool waits = d->answer == Answer::Network || d->answer == Answer::Named;
        CHECK(nextWaits(s) == waits, "step %d (%s): Next %s", num(s), d->why,
              waits ? "does not wait" : "waits");
        /* Nobody is ever held on a step: where Next waits there is a Skip. */
        CHECK(!nextWaits(s) || offersSkip(s), "step %d (%s): no way on", num(s), d->why);
    }
    /* A console always ends with an administrator who chose about the PIN:
     * on a first run, again, and on every console. Nothing else has to be
     * answered, so a second step like it is a decision for the owner. */
    CHECK(!offersSkip(Step::AdminPin), "the PIN step can be skipped");
    uint8_t required = 0;
    for (const Step s : ORDER) required = static_cast<uint8_t>(required + (mustAnswer(s) ? 1 : 0));
    CHECK(required == 1, "%u steps have to be answered", required);
    /* The questions every console is asked, and a television's, can each
     * be skipped: only the PIN and the pages are not. */
    for (const Facts& f : {board(), television(), computer()}) {
        uint8_t skippable = 0;
        for (uint8_t i = 0; i < STEP_COUNT; ++i) {
            if (asked(ORDER[i], f) && offersSkip(ORDER[i])) ++skippable;
        }
        const uint8_t pages = 5;    // Welcome, the PIN, Privacy, the tour, Finish
        CHECK(skippable == count(f) - pages, "%u of %u steps offer Skip", skippable, count(f));
    }
}

/* The tour's pages: the first is first, Next and Back walk the same pages
 * in opposite directions, and the page about cards is there exactly where a
 * card can bring games. */
static void testTour() {
    for (int bits = 0; bits < FACT_BITS; ++bits) {
        const Facts f = factsFrom(bits);
        const uint8_t total = tourCount(f);
        CHECK(total == TOUR_PAGE_COUNT - (f.cards ? 0 : 1) - (f.groupGames ? 0 : 1), "facts %d show %u tour pages", bits, total);
        TourPage p = tourFirst(f);
        CHECK(p == TourPage::Tiles, "facts %d: the tour begins at %d", bits, static_cast<int>(p));
        CHECK(tourBack(p, f) == p, "facts %d: there is a page before the first", bits);
        uint8_t walked = 1;
        bool sawCards = false;
        while (tourNext(p, f) != p && walked <= TOUR_PAGE_COUNT) {
            const TourPage after = tourNext(p, f);
            CHECK(shown(after, f), "facts %d: landed on page %d, which is not shown", bits,
                  static_cast<int>(after));
            CHECK(tourBack(after, f) == p, "facts %d: back from %d is not %d", bits,
                  static_cast<int>(after), static_cast<int>(p));
            if (after == TourPage::Cards) sawCards = true;
            p = after;
            ++walked;
        }
        CHECK(p == TourPage::Apps, "facts %d: the tour ends at %d", bits, static_cast<int>(p));
        CHECK(walked == total, "facts %d: walked %u of %u pages", bits, walked, total);
        CHECK(sawCards == f.cards, "facts %d: the card page is %s", bits, sawCards ? "shown" : "missing");
    }
    /* Per console. */
    CHECK(shown(TourPage::Cards, board()), "a board takes card games: the tour says so");
    CHECK(shown(TourPage::Cards, television()), "the Raspberry Pi takes card games: the tour says so");
    CHECK(!shown(TourPage::Cards, computer()), "the PC build takes none: the tour says nothing of them");
    CHECK(!shown(TourPage::Cards, portal()),
          "the Portal+ takes no cards though its image has card games: no card page");
    CHECK(tourNext(TourPage::Games, portal()) == TourPage::Apps, "on the Portal+, the apps after the games");
    CHECK(tourCount(portal()) == TOUR_PAGE_COUNT - 2, "the Portal+ shows every page but the card's and the group games'");
    CHECK(tourNext(TourPage::Tiles, television()) == TourPage::Group, "the Raspberry Pi: the group games after the tiles");
    CHECK(!shown(TourPage::Group, board()), "a board has no group games: no page about them");
    /* The letters switched off (issue 207): their page goes, the rest stay. */
    {
        Facts off = board();
        off.noLetters = true;
        CHECK(!shown(TourPage::Pages, off), "letters off: no page about them");
        CHECK(shown(TourPage::Pages, board()), "letters on, as a console starts: their page");
        CHECK(tourNext(TourPage::Tiles, off) == TourPage::Name, "letters off: the name after the tiles");
        CHECK(tourBack(TourPage::Name, off) == TourPage::Tiles, "letters off: back from the name is the tiles");
        CHECK(tourCount(off) == tourCount(board()) - 1, "letters off: one page fewer");
    }
    /* Both halves, every way: the page needs the image's card games AND a
     * console that takes a card. */
    CHECK(cardsTaken(true, true), "card games in the image, a console that takes cards: the page");
    CHECK(!cardsTaken(true, false), "a console that takes no cards: no page");
    CHECK(!cardsTaken(false, true), "no card games in the image: no page");
    CHECK(!cardsTaken(false, false), "neither: no page");
    CHECK(tourNext(TourPage::Games, board()) == TourPage::Cards, "after a player's games, the card");
    CHECK(tourNext(TourPage::Games, computer()) == TourPage::Apps, "with no card page, the apps");
    CHECK(tourBack(TourPage::Apps, computer()) == TourPage::Games, "back past a missing card page");
}

static void testBoot() {
    CHECK(atBoot(STAGE_NONE, false) == AtBoot::Run, "a new console is set up");
    CHECK(atBoot(STAGE_NONE, true) == AtBoot::Offer, "a console with players is not asked");
    CHECK(atBoot(STAGE_OFFER, true) == AtBoot::Offer, "an offer not yet seen stands");
    CHECK(atBoot(STAGE_DONE, true) == AtBoot::Nothing, "done is done");
    CHECK(atBoot(STAGE_DONE, false) == AtBoot::Nothing, "done is done with no players too");
    for (int stage = 1; stage < STAGE_OFFER; ++stage) {
        CHECK(atBoot(static_cast<uint8_t>(stage), true) == AtBoot::Run, "stage %d was not finished", stage);
    }
}

static void testResume() {
    for (int bits = 0; bits < FACT_BITS; ++bits) {
        const Facts f = factsFrom(bits);
        for (uint8_t i = 0; i < STEP_COUNT; ++i) {
            const Step at = resumeAt(static_cast<uint8_t>(ORDER[i]), f);
            CHECK(asked(at, f), "facts %d resume at %d, which is not asked", bits, num(at));
            if (asked(ORDER[i], f)) {
                CHECK(at == ORDER[i], "facts %d: cut at %d, resumed at %d", bits, num(ORDER[i]), num(at));
            } else {
                CHECK(position(at, f) >= position(ORDER[i], f), "resumed before the step it was at");
            }
        }
        CHECK(resumeAt(STAGE_NONE, f) == first(f), "nothing stored begins at the beginning");
        CHECK(resumeAt(200, f) == first(f), "a step this firmware does not know begins again");
    }
    CHECK(!asksPinToCarryOn(0), "0000 is nobody's choice yet");
    CHECK(asksPinToCarryOn(1), "0001 is a PIN");
    CHECK(asksPinToCarryOn(9999), "9999 is a PIN");
    CHECK(asksPinToSetUpAgain(), "Set up again opens with no PIN (issue 188)");
}

static void testRemove() {
    CHECK(mayRemovePlayer(Mode::First, false), "a player added by mistake can go");
    CHECK(!mayRemovePlayer(Mode::First, true), "never the administrator");
    CHECK(!mayRemovePlayer(Mode::Again, false), "setting up again removes nobody");
    CHECK(!mayRemovePlayer(Mode::Again, true), "never the administrator, again");
    CHECK(!mayRemovePlayer(Mode::Tour, false), "the tour changes nothing");
}

/* The numbers are in storage on consoles part way through. */
static_assert(static_cast<uint8_t>(Step::Language) == 1, "stored");
static_assert(static_cast<uint8_t>(Step::Welcome) == 2, "stored");
static_assert(static_cast<uint8_t>(Step::Orientation) == 3, "stored");
static_assert(static_cast<uint8_t>(Step::AdminName) == 4, "stored");
static_assert(static_cast<uint8_t>(Step::AdminPin) == 5, "stored");
static_assert(static_cast<uint8_t>(Step::Wifi) == 6, "stored");
static_assert(static_cast<uint8_t>(Step::TimeZone) == 7, "stored");
static_assert(static_cast<uint8_t>(Step::Sound) == 8, "stored");
static_assert(static_cast<uint8_t>(Step::Look) == 9, "stored");
static_assert(static_cast<uint8_t>(Step::Players) == 10, "stored");
static_assert(static_cast<uint8_t>(Step::Games) == 11, "stored");
static_assert(static_cast<uint8_t>(Step::Nearby) == 12, "stored");
static_assert(static_cast<uint8_t>(Step::Privacy) == 13, "stored");
static_assert(static_cast<uint8_t>(Step::Tour) == 14, "stored");
static_assert(static_cast<uint8_t>(Step::Finish) == 15, "stored");
static_assert(static_cast<uint8_t>(Step::NearbyNames) == 16, "stored");
static_assert(static_cast<uint8_t>(Step::Kiosk) == 17, "stored");

int main() {
    testWalk();
    testNetworkArrives();
    testTelevision();
    testNearbyNames();
    testKiosk();
    testSkipAndNext();
    testTour();
    testBoot();
    testResume();
    testRemove();
    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("setup flow: all passed\n");
    return 0;
}
