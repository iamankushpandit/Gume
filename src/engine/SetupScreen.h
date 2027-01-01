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

#include "engine/Game.h"
#include "engine/SetupFlow.h"
#include "hal/Board.h"
#include "hal/HearNearby.h"
#include "hal/LevelSlide.h"
#include "ui/Ui.h"

class LauncherApp;
class ProfileApp;

/* The first-time setup and the administrator's tour, as one screen.
 *
 * SetupFlow.h says which question comes next; this asks it. Everything that
 * can be pressed on a question is a Cell: cell(i) says where it is and what
 * it looks like, press(i) says what it does, and both the drawing and the hit
 * test walk the same cells, so a control cannot be drawn in one place and
 * pressed in another. Each choice goes through the same Board call the
 * Settings, Wi-Fi and Profiles screens use and is in force at once, which is
 * why a step passed by has stored nothing and why setting up again has nothing
 * to undo. The sound and the brightness a new console shows were stored as it
 * started, before the first question (hal/StartLevels.h).
 *
 * Six files: SetupScreen.cpp (moving between steps, input), SetupDraw.cpp
 * (the frame and the drawing), SetupSteps.cpp (the steps that are a choice or
 * a page to read, and naming the consoles nearby, which opens Nearby's own
 * screen as the Wi-Fi step opens Wi-Fi's), SetupEntry.cpp (the name and the PIN), SetupPlayers.cpp
 * (the players and their games) and SetupTour.cpp (the tour). What opens and
 * closes it is AppRuntimeSetup.cpp. */
class SetupScreen : public Game {
public:
    /* What the runtime is asked to do; see BrainoApp::settleSetup(). */
    /* Return: Set up again closed at its PIN, back to Settings, where it came from. */
    enum class Want : uint8_t { None, Wifi, Nearby, Leave, Return };

    /* The two screens the tour shows. Once, at boot. */
    void setPictures(LauncherApp* launcher, ProfileApp* profiles) {
        launcher_ = launcher;
        profiles_ = profiles;
    }
    /* A new run, or a first run carried on from its stored step. */
    void start(SetupFlow::Mode mode, Board& board);
    /* start() found a PIN that has to be given before anything else. */
    bool asksPin() const { return pane_ == Pane::Gate; }
    SetupFlow::Mode mode() const { return mode_; }
    Want take();
    /* Back, from the footer or from the key that means Home. */
    void goBack(GameHost& host);
    /* This console takes games from a card, so the tour speaks of them:
     * SetupFlow::Facts::cards. */
    static bool takesCards();
    /* The players' games are being given, so a card is looked for, as on the
     * launcher (BrainoApp::tickWasmShelf()): a new console has had no
     * launcher yet. On the list itself a row is a game's file about to be
     * approved, so there a card's games may arrive and never change. */
    bool givesGames() const {
        return onStep(Step::Games) || pane_ == Pane::PlayerGames || listsGames();
    }
    bool listsGames() const { return pane_ == Pane::GameList || pane_ == Pane::Give; }

    const char* title() const override { return "Setup"; }
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;
    bool renderChrome(GameHost& host) override;
    bool renderClock(GameHost&) override { return true; }   // it shows no clock
    Keep keepsGame() const override { return Keep::No; }
    void headerPhone(int16_t screenW, int16_t screenH, Rect& phone) const override;
    void headerRotate(int16_t screenW, int16_t screenH, Rect& rotate) const override;
    bool headerControls(int16_t screenW, int16_t screenH, Rect& lock,
                        Rect& speaker) const override;
    bool noticeRect(GameHost& host, Rect& place) override;
    void drawNotice(GameHost& host) override;

private:
    using Step = SetupFlow::Step;

    /* A step, or something opened from one. */
    enum class Pane : uint8_t {
        Step,
        Leave,        // leave the whole setup? (Skip, on a step, is not this)
        Name,         // the keyboard, for nameFor_
        Pin,          // four digits
        PinAgain,     // the same four
        KeepPin,      // 0000, on purpose
        Player,       // one player: rename, remove
        Remove,       // are you sure
        PlayerGames,  // one player: games by subject
        GameList,     // one player: game by game
        Give,         // a game from a card that Braino has not signed: give it?
        Gate,         // the PIN, to carry on a first run
    };

    enum class Style : uint8_t {
        Empty,     // a place in a list with nothing in it: cleared
        Plain,     // a button
        Chosen,    // the choice in force
        Stop,      // a button that takes something away
        Off,       // a button that does nothing just now
        Field,     // words on the ground, and what they are about: nothing to press
        Row,       // a name on the left, a fact on the right
        Tick,      // a box, ticked or not
        Toggle,    // a name over a fact, green when all of it is on
    };
    struct Cell {
        Rect r{};
        Style style = Style::Plain;
        uint8_t on = 0;        // Tick: 0 or 1. Toggle: 0 none, 1 some, 2 all
        char text[48] = {};      // a letter may take two bytes
        char side[32] = {};
    };
    struct Words {
        char headline[96] = {};
        const char* text[3] = {};       // a paragraph each
    };
    static constexpr uint8_t NO_PLAYER = 0xFF;

    /* ---- SetupScreen.cpp ---- */
    SetupFlow::Facts facts(Board& board) const;
    /* The step is up, with nothing on it answered yet. */
    void reach(Board& board, Step step);
    void go(GameHost& host, Step step);
    void goNext(GameHost& host);
    void show(Pane pane);
    bool onStep(Step step) const { return pane_ == Pane::Step && step_ == step; }
    bool onPlayers() const;        // the players and games steps, and what they open
    bool onPad() const;            // a pane with the number pad
    /* The step's question has its answer (SetupFlow::answeredBy()): what a
     * step shows is one from the start, and a network, a name for a console
     * and a PIN are not. */
    bool answered(Board& board) const;
    /* Next can be pressed: it is dimmed while it waits for something. */
    bool nextGoesOn(Board& board) const {
        return !SetupFlow::nextWaits(step_) || answered(board);
    }
    /* Skip: on to the next step, storing nothing. */
    void skip(GameHost& host);
    /* What the header has a control for as well: the speaker on the sound
     * step, the rotation lock on the one about which way up. The runtime
     * takes those presses, so a change made there is seen here. */
    void watchHeader(GameHost& host);
    void words(GameHost& host, Words& out);
    bool cell(GameHost& host, uint8_t i, Cell& out);
    void press(GameHost& host, uint8_t i);
    bool pressCell(GameHost& host, int16_t x, int16_t y, int16_t slop);
    bool pressFooter(GameHost& host, int16_t x, int16_t y, int16_t slop);
    void pressLeave(GameHost& host);
    void turnPage(GameHost& host, bool on, uint8_t count, uint8_t perPage);

    /* ---- SetupDraw.cpp ----
     * Where things go, against the panel as it is now. Cells are counted up
     * from the footer, so whatever is left over is the words'. */
    /* The footer's four places, the same on every step and on whatever a step
     * opened (SetupFooter.h), and the size all four are written at. A button
     * that is not there leaves its place empty. */
    struct Footer {
        Rect back, leave, skip, next;
        uint8_t font = 2;
    };
    Footer footer(GameHost& host) const;
    static Rect gridRect(int16_t w, int16_t h, uint8_t rows, uint8_t row, uint8_t cols,
                         uint8_t col);
    static uint8_t listCols(int16_t w);
    static uint8_t listRows(int16_t h, bool pager);
    static Rect listRect(int16_t w, uint8_t i, uint8_t cols);
    static Rect bodyRect(int16_t w, int16_t h);
    void drawTitle(GameHost& host);
    void drawTourWords(GameHost& host);
    Rect tourNotice_{};   // a notice's place on the page of the tour that is up
    /* The bottom of a paged list: 0 back a page, 1 which page, 2 on a page. */
    bool pagerCell(int16_t w, int16_t h, uint8_t which, uint8_t count, uint8_t perPage, Cell& out);
    bool hasBack(Board& board) const;
    bool hasLeave() const;
    /* What two of them say, translated: Leave setup, or Close where this is
     * not a first run; and Next, or Start and Finish on the first page and
     * the last. */
    const char* leaveWords() const;
    const char* nextWords() const;
    const char* heading() const;          // the header strip's words
    void drawHeader(GameHost& host);
    void drawProgress(GameHost& host);
    void drawFooter(GameHost& host);
    void drawWords(GameHost& host);
    void drawCell(Ui::Renderer& tft, const Cell& c);
    /* Where a person goes next on what is up (Ui::setNextStop(), issue 157):
     * Next where it can be pressed, else what lights it; the pad's first
     * digit and then its OK; the safe answer to a question. Said after every
     * paint, as the footer says its Next for the page key. */
    void nameNextStop(GameHost& host);

    /* ---- SetupSteps.cpp ---- */
    void stepWords(GameHost& host, Words& out);
    bool stepCell(GameHost& host, uint8_t i, Cell& out);
    void stepPress(GameHost& host, uint8_t i);
    bool sliderRect(GameHost& host, Rect& out) const;
    /* One step of the minus or the plus (`up`) beside the sound's or the
     * brightness's bar: applied now, stored once the presses stop (issue
     * 185, Board::stepVolume()). `held` is a step a held button made. */
    void stepSlider(GameHost& host, bool up, bool held);
    /* The minus or the plus held down steps again on its own until the
     * finger lifts or leaves it. False when no level button is held. */
    bool holdSlider(GameHost& host, const TouchPoint& touch);
    void drawSlider(GameHost& host);
    void chooseOrientation(GameHost& host, uint8_t position);
    void chooseTheme(GameHost& host, bool on);
    uint8_t headerSetting(Board& board) const;
    void watchWifi(GameHost& host);
    void watchPeers(GameHost& host);
    void watchHearing(Board& board);

    /* ---- SetupEntry.cpp ---- */
    void openName(GameHost& host, uint8_t player);
    void openPin(Pane pane);
    void fail(GameHost& host, const char* why);
    void entryWords(GameHost& host, Words& out);
    bool entryCell(GameHost& host, uint8_t i, Cell& out);
    void entryPress(GameHost& host, uint8_t i);
    /* The pad's key to go to: its first digit, and OK once four are in. */
    uint8_t padNextKey() const;
    static constexpr uint8_t NO_KEY = 0xFF;   // padNextKey(): name none
    bool padTyped_ = false;   // a key pressed since the pad opened
    void typeDigit(GameHost& host, int8_t digit);
    void enterPin(GameHost& host);
    void drawPinDots(GameHost& host);
    void typeName(GameHost& host, char key);
    void commitName(GameHost& host);
    void drawName(GameHost& host, bool keys);
    void readKeyboard(GameHost& host);

    /* ---- SetupPlayers.cpp ---- */
    void playerWords(GameHost& host, Words& out);
    bool playerCell(GameHost& host, uint8_t i, Cell& out);
    void playerPress(GameHost& host, uint8_t i);
    void tickGame(GameHost& host, const AppDefinition& app, bool give);
    void backToList();

    /* ---- SetupTour.cpp ---- */
    // The tour's pages are SetupFlow::TourPage; tourPage_ is the one up.
    bool onPicture() const;               // a tour page that shows a real screen
    Rect tourTarget(GameHost& host) const;
    Rect tourCard(GameHost& host) const;
    Rect tourButton(GameHost& host, uint8_t which) const;   // 0 Back, 1 End tour, 2 Next
    void updateTour(GameHost& host, const TouchPoint& touch);
    void drawTour(GameHost& host);
    void drawTourApps(GameHost& host);

    LauncherApp* launcher_ = nullptr;
    ProfileApp* profiles_ = nullptr;

    SetupFlow::Mode mode_ = SetupFlow::Mode::First;
    Step step_ = Step::Welcome;
    Pane pane_ = Pane::Step;
    Want want_ = Want::None;
    uint8_t page_ = 0;              // of the list that is up
    SetupFlow::TourPage tourPage_ = SetupFlow::TourPage::Tiles;
    uint8_t player_ = 0;            // whose pane is up
    uint8_t ticked_ = 0xFF;         // the list's cell the selector goes back to
    uint8_t tickedPage_ = 0;
    uint8_t nameFor_ = NO_PLAYER;   // NO_PLAYER: somebody new
    /* The cell of the minus or the plus held down, NO_CELL for none. */
    static constexpr uint8_t NO_CELL = 0xFF;
    uint8_t heldCell_ = NO_CELL;
    LevelSlide::Repeat repeat_;
    uint8_t shownWifi_ = 0;
    uint32_t wifiLookMs_ = 0;
    /* Naming the consoles nearby: how many are heard, how many of those have
     * a name here, and whether one with a name has been seen on this visit
     * to the step -- the step's answer, which a console walking out of range
     * does not take back. Nothing of it is stored. */
    uint8_t shownPeers_ = 0;
    HearNearby::Can shownHear_ = HearNearby::Can::Hear;
    uint8_t shownNamed_ = 0;
    bool namedSeen_ = false;
    uint32_t peerLookMs_ = 0;
    uint8_t shownSetting_ = 0;      // headerSetting(), as the step's cells show it
    bool progressChanged_ = false;  // a step came or went: the bar's pieces
    bool footerChanged_ = false;    // Next dimmed, or can be pressed now

    char draft_[Board::PROFILE_NAME_MAX + 1] = {};
    bool lower_ = false;
    bool keysChanged_ = false;      // Shift turned the keyboard over
    const char* note_ = nullptr;    // what was wrong with the last try
    bool headerChanged_ = false;
    uint16_t pin_ = 0;
    uint16_t pinFirst_ = 0;
    uint8_t digits_ = 0;
};
