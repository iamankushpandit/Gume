// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SetupScreen.h"

#include "engine/GroupGames.h"
#include "hal/BleBeacon.h"
#include "hal/ScreenPin.h"
#include "hal/ScreenTurns.h"
#include "ui/Keypad.h"
#include "ui/Lang.h"
#include "ui/Stops.h"
#include "wasm/WasmFiles.h"

using Lang::tr;

/* Moving between the steps, and what a press does. The frame and the drawing
 * are SetupDraw.cpp; what each step offers is in the file named for it. */

bool SetupScreen::takesCards() {
#if GUME_CARD_GAMES
    return SetupFlow::cardsTaken(true, WasmFiles::takesCards());
#else
    return false;
#endif
}

SetupFlow::Facts SetupScreen::facts(Board& board) const {
    SetupFlow::Facts f;
    uint8_t languages = 0;
    for (uint8_t i = 0; i < Lang::COUNT; ++i) {
        if (Lang::available(static_cast<Lang::Id>(i))) ++languages;
    }
    f.languages = languages > 1;
    f.network = board.wifiChosen();
    f.sound = Board::hasSound();
    f.turns = ScreenTurns::possible();
    /* Both switches, as the Nearby step sets them, and as watchPeers() reads
     * them: the radio takes the stored one at boot, so a power cut on the
     * naming finds the same answer it was asked under. */
    f.nearby = BleBeacon::enabled() && board.nearbyEnabled();
    f.cards = takesCards();
    f.noLetters = !board.lettersShown();
    f.groupGames = GroupGames::tile() != nullptr;
    /* Not asked of a tablet whose device owner Braino is: that one is kept
     * on Braino whatever is answered, and only Settings gives it back. */
    f.pins = ScreenPin::available() && !ScreenPin::owned();
    return f;
}

void SetupScreen::start(SetupFlow::Mode mode, Board& board) {
    mode_ = mode;
    tourPage_ = SetupFlow::tourFirst(facts(board));
    want_ = Want::None;
    show(Pane::Step);
    switch (mode) {
        case SetupFlow::Mode::First: {
            const uint8_t stage = board.setupStage();
            reach(board, SetupFlow::resumeAt(stage, facts(board)));
            /* Stored at once: from here on this console has an Admin profile,
             * and without a step beside it the next start would take it for
             * one that was set up long ago. */
            board.setSetupStage(static_cast<uint8_t>(step_));
            if (SetupFlow::asksPinToCarryOn(board.adminPin())) openPin(Pane::Gate);
            return;
        }
        case SetupFlow::Mode::Again:
            reach(board, SetupFlow::first(facts(board)));
            /* Its steps rename, add and remove players, give them games and
             * change the PIN, so it asks for the PIN as it opens, 0000 too:
             * the administrator left in Settings is no evidence of who holds
             * the console now. */
            if (SetupFlow::asksPinToSetUpAgain()) openPin(Pane::Gate);
            return;
        case SetupFlow::Mode::Tour:
            reach(board, Step::Tour);
            return;
    }
}

/* Entered from the runtime: the first step, or the same step again on the way
 * back from the Wi-Fi or the Nearby screen. */
void SetupScreen::begin(GameHost& host) {
    want_ = Want::None;
    heldCell_ = NO_CELL;
    repeat_.release();
    peerLookMs_ = 0;
    if (onStep(Step::NearbyNames)) watchPeers(host);   // what Nearby named, at once
    markFullDirty();
}

SetupScreen::Want SetupScreen::take() {
    const Want w = want_;
    want_ = Want::None;
    return w;
}

void SetupScreen::show(Pane pane) {
    pane_ = pane;
    page_ = 0;
    heldCell_ = NO_CELL;
    repeat_.release();
    note_ = nullptr;
    Ui::clearOverlayStops();
    /* What the footer says of its Next, which it says again as it is drawn. */
    Ui::clearBoardStops();
    Ui::setPageOn(Rect{});
    Ui::setNextStop(Rect{});     // named again as the pane is drawn, so a new one is gone to
    markFullDirty();
}

/* However a step is reached: by going on or back, or because the setup was
 * opened at it. This screen outlives every visit, so what was seen on the
 * last one is forgotten here and nowhere else. */
void SetupScreen::reach(Board& board, Step step) {
    step_ = step;
    namedSeen_ = false;
    peerLookMs_ = 0;
    shownSetting_ = headerSetting(board);
}

/* The step is stored as it is reached, so a power cut comes back to it. */
void SetupScreen::go(GameHost& host, Step step) {
    reach(host.board(), step);
    tourPage_ = SetupFlow::tourFirst(facts(host.board()));
    if (mode_ == SetupFlow::Mode::First) {
        host.board().setSetupStage(static_cast<uint8_t>(step));
    }
    show(Pane::Step);
    if (step == Step::NearbyNames) watchPeers(host);   // counted before it is drawn
}

void SetupScreen::goNext(GameHost& host) {
    Board& board = host.board();
    if (step_ == Step::Finish) {
        want_ = Want::Leave;
        return;
    }
    /* A step that has to be answered is not passed by. There is one, the
     * PIN, and what it asks is whether 0000 is meant. */
    if (pane_ == Pane::Step && SetupFlow::mustAnswer(step_) && !answered(board)) {
        show(Pane::KeepPin);
        return;
    }
    if (!nextGoesOn(board)) return;     // dimmed: there is nothing yet to go on with
    if (step_ == Step::Tour && SetupFlow::tourNext(tourPage_, facts(board)) != tourPage_) {
        tourPage_ = SetupFlow::tourNext(tourPage_, facts(board));
        markFullDirty();
        return;
    }
    if (mode_ == SetupFlow::Mode::Tour) {
        want_ = Want::Leave;
        return;
    }
    go(host, SetupFlow::next(step_, facts(board)));
}

/* It takes nothing back either: a choice made on the step before Skip was
 * pressed was stored as it was made, and is in force. */
void SetupScreen::skip(GameHost& host) {
    go(host, SetupFlow::next(step_, facts(host.board())));
}

void SetupScreen::goBack(GameHost& host) {
    switch (pane_) {
        case Pane::Gate:
            if (mode_ == SetupFlow::Mode::Again) want_ = Want::Return;
            return;
        case Pane::Leave:
        case Pane::Pin:
        case Pane::KeepPin:
        case Pane::Player:
        case Pane::PlayerGames:
            show(Pane::Step);
            return;
        case Pane::PinAgain:
            openPin(Pane::Pin);
            return;
        case Pane::Name:
            show(step_ == Step::Players && nameFor_ != NO_PLAYER ? Pane::Player : Pane::Step);
            return;
        case Pane::Remove:
            show(Pane::Player);
            return;
        case Pane::GameList:
            show(Pane::PlayerGames);
            return;
        case Pane::Give:
            host.answerGive(false);
            backToList();
            return;
        case Pane::Step:
            break;
    }
    if (step_ == Step::Tour && SetupFlow::tourBack(tourPage_, facts(host.board())) != tourPage_) {
        tourPage_ = SetupFlow::tourBack(tourPage_, facts(host.board()));
        markFullDirty();
        return;
    }
    if (mode_ == SetupFlow::Mode::Tour) return;
    const Step before = SetupFlow::back(step_, facts(host.board()));
    if (before != step_) go(host, before);
}

/* The way out of the whole setup. Only a first run is asked whether it means
 * it: there is nothing else to lose by leaving. */
void SetupScreen::pressLeave(GameHost& host) {
    if (pane_ == Pane::Gate && mode_ == SetupFlow::Mode::Again) {
        want_ = Want::Return;            // nothing was changed: back where it came from
    } else if (onStep(Step::Tour) && mode_ != SetupFlow::Mode::Tour) {
        go(host, Step::Finish);
    } else if (pane_ == Pane::Step && mode_ == SetupFlow::Mode::First) {
        show(Pane::Leave);
    } else {
        want_ = Want::Leave;
    }
}

/* ---- what is up --------------------------------------------------------- */

bool SetupScreen::onPlayers() const {
    return pane_ == Pane::Player || pane_ == Pane::Remove || pane_ == Pane::PlayerGames ||
           listsGames() || onStep(Step::Players) || onStep(Step::Games);
}

bool SetupScreen::onPad() const {
    return pane_ == Pane::Pin || pane_ == Pane::PinAgain || pane_ == Pane::Gate;
}

/* What counts as each step's answer is SetupFlow::answeredBy(); this reads it. */
bool SetupScreen::answered(Board& board) const {
    switch (SetupFlow::answeredBy(step_)) {
        case SetupFlow::Answer::Network:  return board.wifiChosen() || Ui::wifiUp();
        case SetupFlow::Answer::Named:    return namedSeen_;
        case SetupFlow::Answer::Required: return board.adminPin() != 0;   // the PIN, the one such step
        case SetupFlow::Answer::Shown:
        case SetupFlow::Answer::Nothing:  break;
    }
    return true;
}

void SetupScreen::watchHeader(GameHost& host) {
    if (pane_ != Pane::Step) return;
    const uint8_t now = headerSetting(host.board());
    if (now == shownSetting_) return;
    shownSetting_ = now;
    markDirty();
}

void SetupScreen::words(GameHost& host, Words& out) {
    if (pane_ == Pane::Leave) {
        snprintf(out.headline, sizeof(out.headline), "%s", tr("Leave setup?"));
        out.text[0] = host.board().adminPin() == 0
            ? tr("The console works as it is. The administrator's PIN stays 0000, the same as every new console's. Set up again is in Settings, on the Admin tab.")
            : tr("The console works as it is. Set up again is in Settings, on the Admin tab.");
    } else if (onPlayers()) {
        playerWords(host, out);
    } else if (pane_ == Pane::Step) {
        stepWords(host, out);
    } else {
        entryWords(host, out);
    }
}

bool SetupScreen::cell(GameHost& host, uint8_t i, Cell& out) {
    out = Cell{};
    if (pane_ == Pane::Leave) {
        if (i > 1) return false;
        out.r = gridRect(static_cast<int16_t>(host.display().width()),
                         static_cast<int16_t>(host.display().height()), 1, 0, 2, i);
        out.style = i == 0 ? Style::Plain : Style::Chosen;
        snprintf(out.text, sizeof(out.text), "%s", i == 0 ? tr("Leave setup") : tr("Carry on"));
        return true;
    }
    if (onPlayers()) return playerCell(host, i, out);
    return pane_ == Pane::Step ? stepCell(host, i, out) : entryCell(host, i, out);
}

void SetupScreen::press(GameHost& host, uint8_t i) {
    if (pane_ == Pane::Leave) {
        if (i == 0) {
            want_ = Want::Leave;
        } else {
            show(Pane::Step);
        }
    } else if (onPlayers()) {
        playerPress(host, i);
    } else if (pane_ == Pane::Step) {
        stepPress(host, i);
    } else {
        entryPress(host, i);
    }
}

void SetupScreen::turnPage(GameHost& host, bool on, uint8_t count, uint8_t perPage) {
    const uint8_t pages = static_cast<uint8_t>((count + perPage - 1) / perPage);
    if (on ? page_ + 1 >= pages : page_ == 0) return;
    page_ = static_cast<uint8_t>(on ? page_ + 1 : page_ - 1);
    host.playSound(Sound::Tap);
    markDirty();        // every place in the list draws itself, empty or not
}

/* ---- every frame -------------------------------------------------------- */

bool SetupScreen::pressCell(GameHost& host, int16_t x, int16_t y, int16_t slop) {
    Cell c;
    for (uint8_t i = 0; cell(host, i, c); ++i) {
        if (c.style != Style::Field && c.style != Style::Empty && c.style != Style::Off &&
            c.r.contains(x, y, slop)) {
            press(host, i);
            return true;
        }
    }
    return false;
}

/* The way out last: of two buttons a press is as near to, it is the one that
 * ends more. */
bool SetupScreen::pressFooter(GameHost& host, int16_t x, int16_t y, int16_t slop) {
    const Footer f = footer(host);
    if (hasBack(host.board()) && f.back.contains(x, y, slop)) {
        host.playSound(Sound::Tap);
        goBack(host);
        return true;
    }
    if (pane_ == Pane::Step && f.next.contains(x, y, slop)) {
        if (nextGoesOn(host.board())) {
            host.playSound(Sound::Tap);
            goNext(host);
            return true;
        }
        /* Dimmed: a press on it does nothing, and is not Skip's for being
         * near it. One in the gap between them is. */
        if (slop == 0) return true;
    }
    if (pane_ == Pane::Step && SetupFlow::offersSkip(step_) && f.skip.contains(x, y, slop)) {
        host.playSound(Sound::Tap);
        skip(host);
        return true;
    }
    if (hasLeave() && f.leave.contains(x, y, slop)) {
        host.playSound(Sound::Tap);
        pressLeave(host);
        return true;
    }
    return false;
}

void SetupScreen::update(GameHost& host, const TouchPoint& touch) {
    readKeyboard(host);
    watchHeader(host);
    if (onStep(Step::Wifi)) watchWifi(host);
    if (onStep(Step::Nearby) || onStep(Step::NearbyNames)) watchHearing(host.board());
    if (onStep(Step::NearbyNames)) {
        watchPeers(host);
        if (step_ != Step::NearbyNames) return;     // gone on: a press was for what was there
    }
    /* The card the question is about was changed: there is nothing to give. */
    if (pane_ == Pane::Give && host.askedToGive() == nullptr) {
        backToList();
        return;
    }
    if (holdSlider(host, touch)) return;
    if (!touch.justPressed) return;
    if (onStep(Step::Tour)) {
        updateTour(host, touch);
        return;
    }
    /* What a press is in comes before what it is near: the rows of a list are
     * closer together than the slop round them, the last one is as close to
     * the footer, and on a panel 240 wide so are the footer's own buttons. */
    if (pressCell(host, touch.x, touch.y, 0)) return;
    /* The bar between the minus and the plus shows the level and takes no
     * touch, nor lends one to the buttons beside it (issue 185). */
    Rect slider;
    if (sliderRect(host, slider) && slider.contains(touch.x, touch.y, 0)) return;
    if (pane_ == Pane::Name) {
        const int16_t w = static_cast<int16_t>(host.display().width());
        const int16_t h = static_cast<int16_t>(host.display().height());
        if (footer(host).back.contains(touch.x, touch.y, 0)) {
            goBack(host);
            return;
        }
        const char key = Ui::Keypad::hit(touch.x, touch.y, w, h, Ui::Keypad::FOOTER_BUTTON, lower_);
        if (key != 0) {
            typeName(host, key);
            return;
        }
    }
    if (pressFooter(host, touch.x, touch.y, 0)) return;
    if (pressFooter(host, touch.x, touch.y, TOUCH_HIT_SLOP)) return;
    (void)pressCell(host, touch.x, touch.y, TOUCH_HIT_SLOP);
}

void SetupScreen::renderStatic(GameHost& host) {
    Ui::clear(host.display());
    headerChanged_ = false;
    keysChanged_ = false;
    progressChanged_ = false;
    footerChanged_ = false;
    if (onStep(Step::Tour)) {
        drawTour(host);
        nameNextStop(host);
        return;
    }
    drawHeader(host);
    drawProgress(host);
    drawFooter(host);
    if (pane_ == Pane::Name) {
        drawName(host, true);
    } else {
        drawWords(host);
    }
    nameNextStop(host);
}

void SetupScreen::renderDynamic(GameHost& host) {
    if (onStep(Step::Tour)) return;     // a page is drawn once, whole
    if (headerChanged_) {
        headerChanged_ = false;
        drawHeader(host);
    }
    if (progressChanged_) {
        progressChanged_ = false;
        drawProgress(host);
    }
    if (footerChanged_) {
        footerChanged_ = false;
        drawFooter(host);
    }
    if (pane_ == Pane::Name) {
        drawName(host, keysChanged_);
        keysChanged_ = false;
        return;
    }
    Cell c;
    for (uint8_t i = 0; cell(host, i, c); ++i) drawCell(host.display(), c);
    drawSlider(host);
    if (onPad()) drawPinDots(host);
    nameNextStop(host);
}

/* The strip alone: the speaker's and the rotation lock's glyphs change by
 * themselves. On a step that asks about the same setting, watchHeader() has
 * the cells follow. */
bool SetupScreen::renderChrome(GameHost& host) {
    if (onStep(Step::Tour)) return true;
    drawHeader(host);
    return true;
}
