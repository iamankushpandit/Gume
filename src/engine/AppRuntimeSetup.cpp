// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "engine/NearbyPlay.h"
#include "games/SettingsApp.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"

/* The runtime's half of the first-time setup and the administrator's tour:
 * when it opens, what it may open in turn, and how it ends. What is asked and
 * in which order is engine/SetupFlow.h; the screens are engine/Setup*.cpp.
 *
 * IT RUNS AS THE ADMINISTRATOR, because it does what only the administrator
 * may: it opens the Wi-Fi screen through the ordinary launch(), and Nearby,
 * whose Name chips are the administrator's alone; and the tour
 * shows the launcher with the gear in it. Nothing else about being the
 * administrator is relaxed for it. Going idle ends the session as it does
 * anywhere, and every way out of the setup goes through closeSetup(), which
 * leaves Guest holding the console at the player picker. */

namespace {
/* Long enough to be read after a look at the launcher. */
constexpr uint32_t TOUR_NOTICE_MS = 15000;
}   // namespace

/* What boot opens: the setup on a console nobody has set up, at the step it
 * had reached; otherwise the player picker. */
void BrainoApp::firstScreen(bool hadPlayers) {
    setup_.setPictures(&launcher_, &games_.profile);
    switch (SetupFlow::atBoot(board_.setupStage(), hadPlayers)) {
        case SetupFlow::AtBoot::Run:
            startSetup(SetupFlow::Mode::First);
            return;
        case SetupFlow::AtBoot::Offer:
            board_.setSetupStage(SetupFlow::STAGE_OFFER);
            break;
        case SetupFlow::AtBoot::Nothing:
            break;
    }
    openProfiles();
}

void BrainoApp::openSetup(bool tourOnly) {
    /* Who is asking, not which screen: Settings' Admin tab and the notice on
     * the launcher both lead here, and both only for the administrator. */
    if (!board_.isAdminProfile(board_.activeProfile())) {
        board_.beepError();
        return;
    }
    startSetup(tourOnly ? SetupFlow::Mode::Tour : SetupFlow::Mode::Again);
}

void BrainoApp::startSetup(SetupFlow::Mode mode) {
    if (tourOffered_) dismissNotice(millis());   // taken up, or not wanted now
    setupOpen_ = true;
    setup_.start(mode, board_);
    /* A first run whose PIN has been chosen already -- the power went half
     * way, or the console was put down -- asks for it before anything else,
     * and nobody is the administrator until it is given. */
    board_.setActiveProfile(mode == SetupFlow::Mode::First && setup_.asksPin()
                                ? Board::GUEST_INDEX
                                : board_.adminProfileIndex());
    /* Set up again's PIN is asked of the administrator still in use, so that
     * closing it goes back to Settings as it was; nothing passes it unasked. */
    showSetup();
}

/* The setup on the panel, at the step it is on: from the start, and again on
 * the way back from the Wi-Fi or the Nearby screen. */
void BrainoApp::showSetup() {
    if (deferMove(DeferredMove::Setup, nullptr)) return;
    leaveActiveGame();
    NearbyPlay::setActiveApp(board_, nullptr);
    Watchdog::setContext("Setup");
    activeGame_ = &setup_;
    activeApp_ = nullptr;
    view_ = View::Game;
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    activeGame_->begin(*this);
    pressedInGame_ = false;
    activeGame_->requestRender();
    beginScreenPaint();
    activeGame_->render(*this);
    activeGame_->clearDirty();
}

/* Read after every update() of the setup, as the splash and the question in
 * front of a kept game are. */
void BrainoApp::settleSetup() {
    if (setupPutAway()) {
        closeSetup();
        return;
    }
    if (activeGame_ != &setup_) return;
    switch (setup_.take()) {
        case SetupScreen::Want::None:
            return;
        case SetupScreen::Want::Wifi:
            openWifi();
            return;
        case SetupScreen::Want::Nearby:
            /* Nearby's own screen, its Name chips and keyboard: the setup
             * has no second way of naming a console. Home comes back. */
            launch(appById("nearby"));
            return;
        case SetupScreen::Want::Leave:
            closeSetup();
            return;
        case SetupScreen::Want::Return:
            setupOpen_ = false;
            SettingsApp::openOnAdminTab();   // where Set up again was pressed
            launch(appById("settings"));
            return;
    }
}

/* `set setup done` on the serial console stores that a first run is over;
 * the screen it is on finds out here. */
bool BrainoApp::setupPutAway() {
    return setupOpen_ && setup_.mode() == SetupFlow::Mode::First &&
           board_.setupStage() == SetupFlow::STAGE_DONE;
}

/* The one way out, whatever it was: finished, skipped, closed half way or put
 * away from the serial console. */
void BrainoApp::closeSetup() {
    setupOpen_ = false;
    board_.setSetupStage(SetupFlow::STAGE_DONE);
    board_.setActiveProfile(Board::GUEST_INDEX);
    openProfiles();
}

/* Home while the setup is open. On a step it is one step back, so the BOOT
 * key and a gamepad's B do what Back does; on the Wi-Fi or the Nearby screen
 * it is the way back to the setup. True when it has been dealt with. */
bool BrainoApp::setupTakesHome() {
    if (!setupOpen_) return false;
    if (activeGame_ == &setup_) {
        setup_.goBack(*this);
        settleSetup();
    } else {
        showSetup();
    }
    return true;
}

/* Back from the saver, sleep or the lock screen. Idle ends an
 * administrator's session, and the setup is one: a first run carries on at
 * its step, behind the PIN if there is one, and anything else is over. */
void BrainoApp::resumeSetupAfterIdle(bool sessionEnded) {
    if (setupPutAway()) {
        closeSetup();
    } else if (setup_.mode() == SetupFlow::Mode::First) {
        startSetup(SetupFlow::Mode::First);
    } else if (sessionEnded) {
        closeSetup();
    } else {
        showSetup();
    }
}

/* A console that was already set up before there was a setup is offered the
 * tour, once, the first time the administrator reaches the launcher. It is
 * also in Settings for good, so a notice nobody pressed has lost nothing. */
void BrainoApp::offerTour() {
    if (board_.setupStage() != SetupFlow::STAGE_OFFER ||
        !board_.isAdminProfile(board_.activeProfile())) {
        return;
    }
    board_.setSetupStage(SetupFlow::STAGE_DONE);
    showBenchNotice(Lang::tr("Press here for a tour."), TOUR_NOTICE_MS);
    tourOffered_ = true;
}
