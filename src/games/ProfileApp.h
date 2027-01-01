// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "engine/Savers.h"
#include "games/PickerEdit.h"
#include "games/PlayerBubbles.h"
#include "hal/PlayerLook.h"
#include "ui/TypingPanel.h"
#include "ui/Ui.h"

class ProfileApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    /* Back from the saver, sleep or the lock screen, and on the way out: the
     * PIN given for editing is forgotten (PickerEdit, issue 188). */
    void resume(GameHost& host, uint32_t awayMs) override;
    void end(GameHost& host) override;
    /* Two-phase, but deliberately NOT a partial-repaint screen -- see the
     * note above renderStatic() in the .cpp, and its entry in
     * docs/RENDER_AUDIT.md. */
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;

    /* This screen draws no top bar -- it carries its own wordmark header --
     * but the picker shows the battery, on the row Done is on, the speaker
     * and the rotation lock, and each is repainted alone when it changes: a full repaint for a battery tick is the flash the
     * invalidation rule exists to stop. The other phases show none of them,
     * so nothing there changes. */
    bool renderChrome(GameHost& host) override;
    /* No clock on this screen, so the minute has nothing to change. Without
     * this the default would draw a top bar's clock it does not have. */
    bool renderClock(GameHost& host) override {
        (void)host;
        return true;
    }

    /* The picker carries its own padlock and speaker (LauncherLayout's
     * pickerLockRect/pickerSpeakerRect), and only while picking: the menu,
     * rename, games list and PIN pad have their own layouts, and the runtime
     * takes nothing on them. */
    bool headerControls(int16_t screenW, int16_t screenH, Rect& lock,
                        Rect& speaker) const override;
    /* A notice takes the title's place in every phase -- on the picker the
     * copyright's, or the mark's row -- and none of those holds a control. */
    bool noticeRect(GameHost& host, Rect& place) override;
    void drawNotice(GameHost& host) override { drawTitle(host); }
    void headerPhone(int16_t screenW, int16_t screenH, Rect& phone) const override;
    void headerRotate(int16_t screenW, int16_t screenH, Rect& rotate) const override;

    /* For the administrator's tour (engine/SetupTour.cpp), which shows this
     * screen and points at parts of it: the picker, or one player's games
     * list, painted on the panel by the code that draws the real one. It is
     * not the active screen then, and takes no press. */
    void drawAsPicture(GameHost& host, bool gamesList, uint8_t player);
    /* The player in place `i`, and the pencil beside them: what the tour
     * rings, in the picker `look` describes. */
    static Rect playerRect(uint8_t i, int16_t screenW, int16_t screenH, bool inUse,
                           const PlayerBubbles::Look& look);
    static Rect pencilRect(uint8_t i, int16_t screenW, int16_t screenH, bool inUse,
                           const PlayerBubbles::Look& look);
    /* How many places the picker sets out: the players, Guest, and -- `withAdd`,
     * the administrator's session -- Add Player while there is room for another. */
    static uint8_t placeCount(Board& board, bool withAdd);
    /* What the picker shows, measured: the places, the pencils, Done, and how
     * wide the names, the copyright and the battery are. Its layout follows
     * from it (PlayerBubbles::group()). */
    static PlayerBubbles::Look lookOf(GameHost& host, bool withAdd);
    static Rect gameCheckRect(uint8_t row, int16_t screenW);
    /* The pad for the administrator's PIN is up (BrainoApp::screenUp()). */
    bool asksPin() const { return phase_ == Phase::PinEntry; }
    /* The theme every page of this screen is drawn in: the console's, or the
     * one being picked for a player (PlayerLook::onPicker()). */
    uint8_t theme(Board& board) const;

private:
    enum class Phase : uint8_t { Pick, Menu, Rename, Games, PinEntry, Look, GuestNote, Give };

    /* What a successful PIN entry should do. Both routes into the admin
     * profile are gated: switching to it, and opening its Edit menu (which
     * leads to rename and to the per-profile game list). */
    enum class PinPurpose : uint8_t { Switch, OpenMenu, AddPlayer };

    /* Editing players is the administrator's alone (PickerEdit.h): whether
     * the pencils and Add Player are there, and whether a change may be made
     * now. Every door to a change asks editAllowed() itself. */
    bool editShown(Board& board) const;
    bool editAllowed(Board& board) const;
    bool editPhase() const;
    /* A pencil, or Add Player (profile 0xFF): the PIN first, once a visit. */
    void openEdit(Board& board, uint8_t profile);
    void startAddPlayer();
    bool mayRemove(Board& board) const;
    PickerEdit::Visit edit_;

    Rect pinKeyRect(uint8_t row, uint8_t col, int16_t screenW, int16_t screenH) const;
    Rect pinDeleteRect(int16_t screenW, int16_t screenH) const;
    Rect pinConfirmRect(int16_t screenW, int16_t screenH) const;
    Rect pinCancelRect(int16_t screenW, int16_t screenH) const;
    Rect renameCancelRect(int16_t screenW, int16_t screenH) const;
    Rect doneRect(int16_t screenW, int16_t screenH) const;
    /* A press on a bubble goes straight in, so nobody needs Done but the
     * administrator, whose own bubble asks for the PIN again. */
    static bool doneShown(Board& board);
    Rect noteOkRect(int16_t screenW, int16_t screenH) const;
    void drawBatterySlot(Ui::Renderer& tft, int16_t W, int16_t H, int8_t percent, int8_t charger);
    Rect keyRect(uint8_t row, uint8_t col, int16_t screenW, int16_t screenH) const;
    Rect menuActionRect(uint8_t i, int16_t screenW, int16_t screenH) const;
    Rect gamesBackRect(int16_t screenW) const;
    Rect gamesPrevRect(int16_t screenH) const;
    Rect gamesNextRect(int16_t screenW, int16_t screenH) const;
    uint8_t visibleGameRows(int16_t screenH) const;
    /* How many rows the games list of the player being edited has: the
     * games, and for anyone but the admin the system apps the admin can
     * tick for them too (playerChoosableAt()). The admin's own list is the
     * games alone -- the admin sees every system app regardless. */
    uint8_t listedApps(Board& board) const;
    uint8_t rowCount(Board& board) const;
    uint8_t profileForRow(Board& board, uint8_t row) const;
    void updatePick(GameHost& host, const TouchPoint& touch);
    void renderPick(GameHost& host);
    void drawPlayer(GameHost& host, uint8_t place, uint8_t profile, bool inUse);
    void drawAddPlayer(Ui::Renderer& tft, uint8_t place);
    /* What choosing Guest means, said once after each start and then never in
     * the way: a console goes to Guest by itself as well, and says nothing. */
    void renderGuestNote(GameHost& host);
    bool guestTold_ = false;
    uint8_t noteLines_ = 1;    // the lines the note about Guest last drew its sentence in

    /* Ticking a game for the player, and the question before one from a card
     * that Braino has not signed (ProfileGive.cpp). */
    void tickGame(GameHost& host, const AppDefinition& app, bool show);
    bool updateGive(GameHost& host, const TouchPoint& touch);
    void renderGive(GameHost& host);
    Rect giveRect(bool give, int16_t screenW, int16_t screenH) const;
    uint8_t tickedRow_ = 0;    // where the selector goes back to

    void beginPinEntry(uint8_t profile, PinPurpose purpose);
    void appendPinDigit(uint8_t digit);
    void deletePinDigit();
    /* Split by "does a digit change it?": the keys, heading and Back are
     * chrome and painted once by renderStatic(); the four dots are the only
     * thing a keypress touches. See the note in ProfileApp.cpp. */
    void renderPinPadChrome(GameHost& host);
    void renderPinDots(GameHost& host);
    void updatePinEntry(GameHost& host, const TouchPoint& touch);
    /* A physical keyboard's character, for the PIN pad and the name
     * field; both reach the same functions a touch does. */
    void typePinChar(GameHost& host, char typed);
    void confirmPin(GameHost& host);
    void typeRenameChar(GameHost& host, char typed);
    void applyRenameKey(GameHost& host, char ch);
    void updateRename(GameHost& host, const TouchPoint& touch);
    void renderRename(GameHost& host);

    /* A player's own theme and saver (ProfileLook.cpp). Only the
     * administrator opens it, and only for a player who can have one
     * (PlayerLook::hasOwn()): Guest and the administrator see the
     * console's. Each step is stored as it is made, and the theme being
     * picked is the one the screen is drawn in until Back. */
    bool lookOffered(Board& board) const;
    void openLook(GameHost& host);
    void updateLook(GameHost& host, const TouchPoint& touch);
    void renderLook(GameHost& host);
    Rect lookArrowRect(uint8_t row, bool next, int16_t screenW, int16_t screenH) const;
    Rect lookNameRect(uint8_t row, int16_t screenW, int16_t screenH) const;
    Rect lookPreviewRect(int16_t screenW, int16_t screenH) const;

    /* What stands at the top of each phase: its title, or a notice in its
     * place. Paints that and nothing else (ProfileDraw.cpp). */
    void drawTitle(GameHost& host);
    void drawTitleWords(GameHost& host);
    Rect noticePlace(int16_t screenW, int16_t screenH) const;
    /* The mark, centred at the top (PlayerBubbles::frame()). */
    static void drawMark(Ui::Renderer& tft, int16_t W, int16_t H);
    /* What the picker last laid out, which its presses are judged by. */
    PlayerBubbles::Look look_{};
    /* In the tour's picture there is no notice: it is on the tour's card. */
    bool picture_ = false;

    Phase phase_ = Phase::Pick;
    /* The phase a key's selector was last placed for, and whether the picker
     * starts on the pencil of the player just edited (issue 302). */
    Phase stopFor_ = Phase::Pick;
    bool backToPencil_ = false;
    void nameNextStop(int16_t W, int16_t H);
    /* What the picker last drew in its chrome, so renderChrome() repaints
     * only what changed. */
    int8_t shownPct_ = -2;
    int8_t shownCharger_ = -2;
    bool shownMuted_ = false;
    bool shownLocked_ = false;   // the rotation lock, where there is one
    uint8_t editing_ = 0;
    uint8_t menuFor_ = 0;
    uint8_t gameScroll_ = 0;
    uint16_t adminPinAttempt_ = 0;
    uint8_t adminPinDigitCount_ = 0;
    bool pinTyped_ = false;   // a digit since the pad came up, Deleted or not
    uint8_t profileToSwitchTo_ = 0;
    PinPurpose pinPurpose_ = PinPurpose::Switch;
    String draft_;
    /* The keypad's layer while naming: capitals for the first letter, small
     * letters after it, Shift to turn it over (Ui::Keypad::SHIFT). */
    bool keyLower_ = false;
    /* Whether this visit's text field leaves its on-screen keypad off,
     * because a keyboard is typing. See ui/TypingPanel.h. */
    Ui::KeypadChoice keypad_;
    /* The look being given, and the saver's preview under it. A frame in
     * which nothing else changed moves the preview alone (lookPreviewOnly_). */
    PlayerLook::Look lookDraft_;
    Savers::Preview lookPreview_;
    bool lookPreviewRunning_ = false;
    bool lookPreviewOnly_ = false;
};
