// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>
/* For the GUME_HAS_* macros that decide which of GameHost's virtuals exist.
 * Every file that sees GameHost has to see the same answer, or two
 * translation units disagree about its vtable -- so the macros come from the
 * one header that defines them, never from whatever happened to be included
 * first. BoardConfig.h is the board profile and its checks; no driver. */
#include "BoardConfig.h"
#include "engine/AppCapabilities.h"
#include "engine/Giving.h"
#include "engine/PlayRecord.h"
#include "engine/PracticeLog.h"
#include "hal/Sound.h"
#include "hal/TouchTypes.h"
#include "ui/Renderer.h"

struct AppDefinition;
class Board;
class ContentLoader;
struct Rect;

/* One seat at a two-player game on another console.
 *
 * Everything an app is allowed to know about a peer: the hardware id it
 * already broadcasts about itself, and whether it is currently offering or
 * playing a game. No name, no profile, no label -- a game does not need them
 * and cannot be trusted with them. */
/* One console in the room, as a two-player game sees it.
 *
 * `deviceId` is the four hex characters the peer advertises and is what the
 * rest of this API matches on. `name` is the owner's OWN label for that
 * console if they have given it one, resolved locally and never transmitted --
 * see Board::peerName(). Show `name` when it is set and `deviceId` when it is
 * not; a game should not have to know that distinction exists beyond this
 * line. */
struct NearbySeat {
    char deviceId[5] = {0};
    char name[11] = {0};        // local label, empty when unnamed
    bool inviting = false;      // offering us a game right now
    /* The offer is for the app that is open on THIS console. An invitation
     * names its game, and a lobby must not offer to accept one for another --
     * a Sea Battle invitation answered from the Chess lobby is two consoles
     * playing different games at each other. Only meaningful with `inviting`. */
    bool forThisGame = false;
    uint8_t session = 0;
    /* Which side we take if we accept. The console that offers the game flips
     * for it rather than keeping the advantage of moving first, and the answer
     * travels with the invitation so there is nothing to negotiate. Every
     * two-player game needs this and none of them should be inventing it. */
    bool weMoveFirst = false;
    /* Milliseconds since this console was last heard. A lobby can grey a row
     * that is on its way out of range; mid-game, use nearbyPeerSilentMs(). */
    uint32_t silentMs = 0;
    /* That console has a move on the air: it is in a game with somebody, of
     * some kind -- a move does not say which game it belongs to. A lobby
     * shows it, so a player can see why that console is not answering. */
    bool inGame = false;
    /* Who with, when the other console of that game is in the room as well
     * (the one saying moves in the same session). Empty when it is not, and
     * `partnerName` is the owner's label for it, like `name`. */
    char partner[5] = {0};
    char partnerName[11] = {0};
    /* The game it is in is one THIS console has a move on the air for: a
     * game of ours, in this app or another, left in the middle. */
    bool withUs = false;
    /* That console is asking SOMEBODY ELSE to play the app open here: it is
     * in its lobby, waiting on an answer. `partner` is who it asked and
     * `session` the number it offered. A two-player lobby shows it as busy; a
     * game with a table to sit at can let this console ask for a seat. */
    bool asking = false;
    /* It has the app that is open here open too: the game byte it
     * advertises is this one's. Read off the air like the rest; a lobby can
     * offer a game to the consoles that would understand it and to no other. */
    bool sameApp = false;
};

/* The opponent's latest move, as heard on the air. `ack` is the highest ply of
 * OURS they have applied, which is how a sender knows to stop worrying about
 * a move that may have been missed. */
struct NearbyTurn {
    uint8_t session = 0;
    uint8_t ply = 0;
    uint8_t from = 0;
    uint8_t to = 0;
    uint8_t ack = 0;
    /* They stopped the game. Every two-player game needs a way to say "I
     * cannot finish this", and every one of them would otherwise invent its
     * own reserved value -- so the service owns the encoding and reports it as
     * a flag. A game must treat this as the end of the session and must not
     * read `from`/`to` when it is set. */
    bool ended = false;
};

namespace Quiz { struct Source; }

class AppContext {
public:
    virtual ~AppContext() = default;
    virtual Ui::Renderer& display() = 0;
    virtual ContentLoader& content() = 0;
    virtual uint32_t getScore(const char* key, uint32_t fallback = 0) = 0;
    virtual void setScore(const char* key, uint32_t value) = 0;
    virtual bool saveBestScore(const char* key, uint32_t value, bool lowerIsBetter) = 0;
    virtual void loadBlob(const char* key, void* dst, size_t len) = 0;
    virtual void saveBlob(const char* key, const void* src, size_t len) = 0;
    virtual void beepOk() = 0;
    virtual void beepError() = 0;
    /* The rest of the console's sound vocabulary -- hal/Sound.h says what
     * each cue means, and a game should pick the one that matches what just
     * happened rather than the one that sounds nicest. Silent on a board with
     * no codec, so nothing may depend on it having been heard. */
    virtual void playSound(Sound cue) = 0;
    /* True at or below the board's own low-battery threshold
     * (Board::BATTERY_LOW_PERCENT); false on a board with no battery sense.
     * A nearby lobby says so before a game starts: a console whose battery
     * dies mid-game cannot tell anyone, so this is the one moment it can be
     * anticipated rather than discovered. Reads a published snapshot, not the
     * ADC, so it is safe from a render path. */
    virtual bool batteryLow() = 0;
    virtual void pulseRgb(uint8_t r, uint8_t g, uint8_t b, uint16_t ms) = 0;
    virtual void drawTopBar(const char* title) = 0;
    /* The top bar's clock alone, over the old time; false when only the
     * whole bar will do (Ui::drawTopBarClock()). */
    virtual bool drawTopBarClock() = 0;
    virtual void goHome() = 0;
    virtual void relaunchActiveGame() = 0;

    /* THE PLAYER'S PLACE IN THIS GAME'S COURSE.
     *
     * A level, 1 and up, kept for each player and each game. It is all a
     * game needs kept to start a player where they left off rather than at
     * 3 + 4 every visit; engine/Course.h has the ladder that moves it and
     * the deck that deals a level's questions. 0 means never set.
     *
     * `track`, 0..3, is for a game that teaches more than one thing and
     * keeps a level for each. Cheap to read: the runtime holds the active
     * player's levels in memory. Written to storage only when the level
     * changes. For Guest nothing is stored, as with everything of Guest's,
     * and the level lasts until another player takes the console. */
    virtual uint8_t courseLevel(uint8_t track = 0) = 0;
    /* The same for any game by its id: Mix Bag asks each quiz's question at
     * the level reached in that quiz. Read only -- a level is moved by its
     * own game and nobody else. */
    virtual uint8_t courseLevelOf(const char* gameId, uint8_t track) = 0;
    /* Playable game `index` as a source of questions (QuizProviders.h);
     * false past the last. */
    virtual bool quizAt(uint8_t index, Quiz::Source& out) = 0;
    virtual void setCourseLevel(uint8_t level, uint8_t track = 0) = 0;

    /* THE OTHER PLAYERS ON THIS CONSOLE, for a game that ranks a player's
     * run against theirs. Read only, and local: the same records the Scores
     * screen already shows everyone, read from this device's own storage.
     * Nothing here leaves the console.
     *
     * `slot` is 0..consolePlayerCount()-1. Guest stores nothing, so it is
     * never a slot; consolePlayerActive() is 0xFF while Guest plays. Each
     * score is a storage lookup: read them when a screen opens or a run ends,
     * never per frame. */
    virtual uint8_t consolePlayerCount() = 0;
    virtual uint8_t consolePlayerActive() = 0;
    virtual void consolePlayerName(uint8_t slot, char* out, size_t cap) = 0;
    virtual bool consolePlayerScore(uint8_t slot, const char* key, uint32_t& out) = 0;
    /* ---- practice ------------------------------------------------------
     *
     * The other way to play a game with levels: pick any level and do it
     * again, as often as it takes (engine/PracticeLog.h). The game marks a
     * practice visit with practiceBegin() and practiceEnd(), and reports each
     * answer; the runtime keeps the active player's record for that game --
     * which file, which day or session, writing it to storage now and then --
     * and the game never learns who the player is. Guest practises like
     * anyone else and keeps nothing, as with everything of Guest's.
     *
     * practiceSummary() is every day kept for one level of the active game,
     * for a level picker to show how that level has gone. */
    virtual void practiceBegin(uint8_t levelCount) = 0;
    virtual void practiceAnswer(uint8_t level, bool right, uint32_t ms) = 0;
    virtual void practiceEnd() = 0;
    virtual Practice::Summary practiceSummary(uint8_t level) = 0;
    /* And day by day, oldest first: one level's, or every level's together
     * for 0. Returns how many days it wrote. */
    virtual uint8_t practiceDays(uint8_t level, uint16_t keys[Practice::DAYS],
                                 Practice::Summary sums[Practice::DAYS]) = 0;

    /* ---- two-player games on nearby consoles ---------------------------
     *
     * Deliberately MOVE-shaped and not byte-shaped. An app can say "I played
     * from square X to square Y"; it cannot say "put these bytes on the air".
     * That is the whole reason this sits in AppContext at all rather than
     * handing a game the radio: the sandbox is what would make a third-party
     * app safe to run one day, and it survives only if every hole in it is
     * this narrow. Nothing here can transmit a name, a profile or a score.
     *
     * All of it is inert unless the owner has switched on both the beacon and
     * Nearby play. A game must therefore treat every call as best-effort and
     * never require one to have succeeded.
     *
     * THIS IS A SERVICE, NOT A CHESS FEATURE. Everything here is stated in
     * the terms every two-player game shares: who is in the room, who offered
     * whom a game, which of the two moves first, one numbered move at a time,
     * and either side ending it. Nothing here knows what a move means, and the
     * two places a game would otherwise have to invent something -- deciding
     * sides, and saying "I give up" -- are both answered here so that the next
     * game does not answer them differently. If a future game needs something
     * this cannot express, widen it here rather than reaching past it. */
    virtual uint8_t nearbySeatCount() = 0;
    virtual bool nearbySeatAt(uint8_t index, NearbySeat& out) = 0;
    /* Offer a game to one peer. False if the radio is off or the id is bad.
     * `weMoveFirst` is set on success and is decided HERE, by a coin flip, so
     * that the console doing the asking does not also get first move -- and so
     * that no game has to remember to be fair on its own. */
    virtual bool nearbyInvite(const char* deviceId, uint8_t session,
                              bool& weMoveFirst) = 0;
    /** An invitation aimed at THIS device, if one is on the air. */
    virtual bool nearbyInviteForUs(NearbySeat& out) = 0;
    /* The player pressed an invitation's notice and answered Join: the seat
     * to accept, once, for the game that invitation named. A lobby takes it
     * exactly as it takes a press on its own Accept, wherever the game
     * opened -- the player came here to play that console, not to find it in
     * a list. False when there is none, or it is no longer on the air. */
    virtual bool nearbyTakeJoin(NearbySeat& out) = 0;
    /* Publish our latest move and keep it on the air until it is replaced.
     * Cheap to call every frame: unchanged values do not touch the radio. */
    virtual void nearbyPublish(uint8_t session, uint8_t ply, uint8_t from,
                               uint8_t to, uint8_t ack) = 0;
    /* Tell the other seat we are stopping. Arrives as NearbyTurn::ended, and
     * like a move it stays on the air until something replaces it, so it
     * cannot be the one message that goes missing. */
    virtual void nearbyEnd(uint8_t session, uint8_t ply, uint8_t ack) = 0;
    /** Stop advertising a game. */
    virtual void nearbyStop() = 0;
    /* For a game that is OVER and is being left: its last move or its ending
     * stays on the air for a minute, so the other console can still hear it,
     * and is then taken down. Until it is, this console looks busy and shares
     * no score. A game still in play does not call this: its move stays. */
    virtual void nearbyStopLater() = 0;
    /* A game played across consoles belongs to the CONSOLE, not to the player
     * who happened to be holding it: the other console is playing this one,
     * whoever picks it up. So its state is kept here, apart from the players'
     * own saves -- it survives a change of player, is kept for Guest, whose
     * own saves are dropped, and never overwrites anybody's game against the
     * computer. Same rules as loadBlob()/saveBlob(): a fixed-size blob, and a
     * blob of another size is refused. Clear it when that game is finished
     * with. Nothing here is transmitted. */
    virtual void loadConsoleBlob(const char* key, void* dst, size_t len) = 0;
    virtual void saveConsoleBlob(const char* key, const void* src, size_t len) = 0;
    virtual void clearConsoleBlob(const char* key) = 0;
    /** The named peer's latest move in `session`, if it has one on the air. */
    virtual bool nearbyTurnFrom(const char* deviceId, uint8_t session,
                                NearbyTurn& out) = 0;
    /* Milliseconds since the named console was last heard, or
     * NearbyPlay::PEER_SILENT_UNKNOWN once it has been out of earshot long
     * enough to be forgotten. A game mid-session should pause past
     * NearbyPlay::PEER_QUIET_MS and say so -- a flat battery cannot send
     * anything, so this silence is the only notice anyone gets. Cheap enough
     * to ask every frame. */
    virtual uint32_t nearbyPeerSilentMs(const char* deviceId) = 0;
    /* Milliseconds the named console, though still heard, has said no move in
     * the game this console is in. Past NearbyPlay::PEER_AWAY_MS it has left
     * the game -- lost it, or started another -- which a console that only
     * left the screen has not. 0 when it cannot be judged. */
    virtual uint32_t nearbyPeerAwayMs(const char* deviceId) = 0;
    /* This console's own tag, as its peers see it -- the four hex digits it
     * already advertises about itself -- or "" while sessions are not allowed.
     * A game with more than two seats needs it to put every console, itself
     * included, in the same order on every console. It is the same identifier
     * every peer already has, so handing it to an app reveals nothing new. */
    virtual const char* nearbySelfId() = 0;
    /* The session number for a game about to be offered. Never one this
     * console still holds a turn for, so an old game's last move or ending
     * cannot be read as the new game's. */
    /* `lowBits`, when `lowBitCount` is not 0, are fixed as the number's low
     * bits: a game whose two consoles must agree a setting before the first
     * move (Go's rules and board size) states it there, and the console that
     * accepts reads it back out of NearbySeat::session. At most four. */
    virtual uint8_t nearbyFreshSession(uint8_t lowBits = 0, uint8_t lowBitCount = 0) = 0;
};

class GameHost : public AppContext {
public:
    virtual ~GameHost() = default;
    // Reserved for system screens that genuinely need full device authority.
    virtual Board& board() = 0;
    virtual bool hasCapability(uint32_t capability) const = 0;
    virtual bool requireCapability(uint32_t capability, const char* action) = 0;
    virtual uint8_t launcherEntryCount() = 0;
    virtual uint8_t launcherPageSize() = 0;
    virtual const AppDefinition& launcherEntry(uint8_t filteredIndex) = 0;
    virtual void openApp(const AppDefinition& app) = 0;
    virtual void openSettings() = 0;
    /** The launcher's search (engine/SearchScreen.h), from the magnifier on
     *  its A-Z rail. */
    virtual void openSearch() = 0;
    /** The Compatibility screen for `app` (engine/CompatibilityScreen.h),
     *  asked for by the screen that is up, which its OK comes back to. A
     *  game that does play here is shown too: what it needs, and Yes to
     *  each. */
    virtual void showCompatibilityFrom(const AppDefinition& app) = 0;
    /* Whether the administrator can give `app` to a player just now, asked by
     * a screen before it ticks it in that player's games list. Only a game
     * from a card can have no room (CardGrant::roomFor()): its tick would be
     * taken back a moment later, and the runtime has said why in a notice.
     * The administrator's own list has no game from a card in it, on either
     * screen, so nothing is refused there.
     *
     * Ask: Braino has not signed it. The screen shows UnsignedCard, and the
     * press on it goes to answerGive(); after a yes, mayGive() is asked again
     * and says Yes, once. */
    virtual Giving mayGive(const AppDefinition& app) {
        (void)app;
        return Giving::Yes;
    }
    /* The game that question is about, while its file is still the one asked
     * about; nullptr when there is none, or the card was changed meanwhile. */
    virtual const AppDefinition* askedToGive() { return nullptr; }
    virtual void answerGive(bool yes) { (void)yes; }
    /* The notice a screen with a place of its own for one is to draw there
     * (Game::noticeRect()), or nullptr. On any other screen the runtime puts
     * it in the top bar, and this is nullptr. */
    virtual const char* headerNotice() = 0;
    virtual void openWifi() = 0;
    virtual void openNearby() = 0;
    virtual void openProfiles() = 0;
    /* The administrator's setup again, or only its tour
     * (engine/SetupScreen.h). Both end on the player picker. */
    virtual void openSetup(bool tourOnly) = 0;
    /* Tell the runtime the layout or the flip was just changed, so the screen
     * that is up turns now. A screen never sets a rotation itself: which one
     * it gets is the runtime's decision, made in one place. */
    virtual void applyOrientation() = 0;
    /* The active player's practice record for any game, for the Scores app.
     * False, and `out` empty, when there is none (or the player is Guest). */
    virtual bool practiceLogOf(const char* gameId, uint8_t levelCount, Practice::Log& out) = 0;
    /* Any player's record of ordinary play in one subject
     * (GameSubjects::Subject), brought up to today, for the Progress app.
     * False, and an empty record, unless the administrator is the player
     * using the console. A file read: once a visit, never per frame. */
    virtual bool playRecordOf(uint8_t player, uint8_t subject, PlayRecord::File& out) = 0;
    /** Today, as that record writes a day (Practice::dateKey); 0 with no date. */
    virtual uint16_t today() = 0;
#if GUME_HAS_KEYBOARD
    /* This frame's character from an attached keyboard, or 0: printable
     * ASCII, '\b' for Delete, '\n' for Enter (hal/modules/KeyboardModule.cpp).
     * Valid only during update(), like the touch. A screen with a text field
     * takes it as a second way to press the keys it already draws, and must
     * handle it apart from the touch: on a frame with a typed character the
     * touch's coordinates are the LAST touch's, and testing them would press
     * again whatever was tapped last. Only on a board with GUME_HAS_KEYBOARD;
     * screens read it through hostTypedChar() below, which is 0 elsewhere. */
    virtual char typedChar() = 0;
#endif
};

/* The two above, for a screen to call on every board. Where the board has no
 * keys or no keyboard they are constants, so the screen's key path folds away
 * at compile time and that image carries none of it -- the screen needs no
 * #if of its own. */
inline char hostTypedChar(GameHost& host) {
#if GUME_HAS_KEYBOARD
    return host.typedChar();
#else
    (void)host;
    return 0;
#endif
}

class Game {
public:
    virtual ~Game() = default;
    virtual const char* title() const = 0;
    virtual void begin(GameHost& host) = 0;
    virtual void update(GameHost& host, const TouchPoint& touch) = 0;
    /* TWO-PHASE RENDER. Override these two rather than render().
     *
     * renderStatic()  runs ONLY when needsFullRender(). Background, chrome,
     *                 grid lines, fixed labels -- anything that does not change
     *                 while the screen is up. Ui::clear() belongs here and
     *                 ONLY here.
     * renderDynamic() runs on EVERY repaint. It must not clear the screen, and
     *                 it is responsible for erasing its own previous output --
     *                 there is no framebuffer, so nothing else will.
     *
     * A full 320x240 repaint is ~150KB over SPI and about 30ms of blanking,
     * against a 20ms frame budget; on the 480x320 board it is twice that, so
     * three frame budgets to change one tile. The two-level dirty flags have
     * always said which was needed and were ignored, because a single render()
     * that opens with Ui::clear() throws the distinction away one line later.
     * Splitting the method is what makes the model structural instead of
     * advisory -- there are two functions, so a caller has to choose.
     *
     * The default render() below dispatches, so a screen that has not been
     * converted yet keeps its own render() override and behaves exactly as it
     * did. Conversion is per screen and both forms coexist. */
    /* A SCREEN TRANSITION IS ALWAYS A FULL REPAINT, AND THAT IS NOT
     * NEGOTIABLE. Every screen is a static instance reused for the life of the
     * device, so it arrives carrying the flags its LAST visit left -- and the
     * last thing that visit did was clearDirty(). The runtime therefore calls
     * requestRender() on every entry path (launch, goHome, relaunch); a
     * screen's begin() must never be relied on to do it.
     *
     * Getting this wrong does not look like a missing optimisation. It looks
     * like a screen with no top bar and the previous screen showing through
     * it, because renderStatic() is where both Ui::clear() and the chrome
     * live. Partial repaint is an optimisation WITHIN a screen's lifetime.
     * Entering one is not the place to be greedy: a stable picture is worth
     * more than the frame it costs. */
    virtual void renderStatic(GameHost& host) { (void)host; }
    virtual void renderDynamic(GameHost& host) { (void)host; }

    virtual void render(GameHost& host) {
        if (needsFullRender()) {
            renderStatic(host);
        }
        renderDynamic(host);
    }

    /* Called exactly once when the screen is left, before the next screen's
     * begin(). Default does nothing, which is correct for the games -- they
     * hold only their own member state and it is reset by begin().
     *
     * Override it if a screen acquires anything that outlives a frame: a
     * cached buffer, a sampling cadence, a radio or file handle. Nothing here
     * runs off a task or timer today, so nothing keeps burning cycles after
     * you leave it; this hook exists so that stays true as screens grow. */
    virtual void end(GameHost& host) { (void)host; }

#if GUME_HAS_NAV_KEYS
    /* The d-pad's selector is leaving `box`: put back what its ring covered.
     * The default false leaves that to the selector, which paints the
     * control's own fill and outline back -- right for every button. A screen
     * whose stops are parts of a picture (a board's squares) answers here,
     * because a picture's edge is not one colour. */
    virtual bool repaintUnderRing(GameHost& host, const Rect& box) {
        (void)host;
        (void)box;
        return false;
    }
#endif

    /* LEAVING A GAME DOES NOT LOSE IT.
     *
     * Home is one press, on a key that sits beside the one that answers, and
     * players press it by mistake. Every screen is a static instance, so the
     * game they left is still in memory -- it was begin(), run again on the
     * way back in, that threw it away. So the runtime remembers that a game
     * was left with something in it, and the next time the same player opens
     * it, the game comes back: resume() is called INSTEAD of begin(). Kept
     * until another game is opened or the console is switched off, and never
     * across a change of player.
     *
     * keepsGame() is asked as the screen is left, before end(): does this
     * game, as it stands, hold something a player would want back, and how
     * should it come back? The runtime already requires a press since
     * begin(), so a game opened and left untouched is never kept.
     *
     *   Ask      the default. A game with a round, a score or a puzzle in
     *            it: the runtime asks "Carry on? / New game" first, because
     *            leaving and coming back used to be how a player started
     *            again, and for most games it is the only way there is.
     *   Quietly  straight back to where it was, no question. For a screen
     *            with a place rather than a game -- which letter is being
     *            traced, where a table was scrolled to -- and for a game
     *            that has its own way of ending one (End game, Reset).
     *   No       coming back would be coming back to nothing: a result
     *            screen, a menu, a tool with no game in it. begin() as ever.
     *
     * resume() is called when the game comes back without begin(): from the
     * card or quietly, and also after the screen saver, sleep and the lock
     * screen, where the game stayed up but was not being updated. `awayMs`
     * is how long. A game with a deadline or a stopwatch moves it on by that
     * much (movedOn() below), so the time away does not count against the
     * player; anything end() gave back is taken again here. The runtime asks
     * for a full repaint afterwards, so nothing needs drawing. */
    enum class Keep : uint8_t { No, Ask, Quietly };
    virtual Keep keepsGame() const { return Keep::Ask; }
    virtual void resume(GameHost& host, uint32_t awayMs) {
        (void)host;
        (void)awayMs;
    }

    /* Whether this game has a portrait layout as well as its landscape one.
     *
     * A playable game is authored against a fixed canvas that ScaledRenderer
     * fits to any panel. One that says yes here is authored against two:
     * GAME_CANVAS_WIDTH x GAME_CANVAS_HEIGHT in landscape, and the same turned
     * a quarter -- GAME_CANVAS_HEIGHT x GAME_CANVAS_WIDTH -- in portrait. With
     * the owner's layout (or the device's pose, with Auto) in portrait, the
     * runtime turns the panel and hands it the portrait canvas; otherwise it
     * is landscape, as every game always was.
     *
     * Such a game lays out against display().width() / height() at the time
     * it draws or hit-tests -- never GAME_CANVAS_* -- because the canvas can
     * turn between two frames of the same round when the device is pivoted:
     * render() is then asked for a full repaint with the round's state as it
     * was. Nothing about the round may be decided by which way it is up. */
    virtual bool playsInPortrait() const { return false; }

    bool needsRender() const {
        return dirty_;
    }

    void clearDirty() {
        dirty_ = false;
        fullRedraw_ = false;
    }

    void requestRender() {
        dirty_ = true;
        fullRedraw_ = true;   // coming back from elsewhere: repaint everything
    }

    /* Repaint the header strip alone, leaving the screen under it untouched.
     *
     * The battery badge, the clock and a notice in the bar change on their
     * own schedule rather than the screen's, and the runtime used to
     * answer that with requestRender() -- a full 320x240 wipe, ~150KB over SPI
     * and roughly 30ms of visible blanking, for a change confined to the top
     * 30 pixels. The strip is an eighth of the panel, so this costs about 4ms
     * and fits inside the frame budget where a full repaint is 150% of it.
     *
     * It mattered most for the battery: one percent is about 2mV on the LiPo
     * plateau, under two ADC counts, so the reading crosses a boundary every
     * couple of seconds -- and with the BLE beacon advertising, its supply
     * ripple made that constant. The whole screen flashed each time.
     *
     * The default is the standard top bar, which is what every screen that has
     * one draws, always with title(). A screen carrying its own header --
     * LauncherApp, ProfileApp -- overrides this. Returning false means "I
     * cannot repaint my chrome in isolation"; the runtime falls back to a full
     * repaint, so a screen that is unsure should say so rather than guess. */
    virtual bool renderChrome(GameHost& host) {
        host.drawTopBar(title());
        return true;
    }

    /* The minute changed: the clock alone, if this screen can. The time is
     * drawn over the old one with its background filled, so nothing is
     * cleared and nothing else on the header is touched -- the rule is to
     * repaint only what changed, and once a minute that is a few digits.
     * False means "only my chrome will do" (the time changed width, which
     * moves what sits beside it) and the runtime falls back to
     * renderChrome(). The default is the top bar's clock; a screen with its
     * own header overrides it, and one with no clock returns true. */
    virtual bool renderClock(GameHost& host) {
        return host.drawTopBarClock();
    }

    /* Where this screen's padlock and speaker are, if it draws its own header
     * rather than the top bar. The runtime takes Lock and Mute taps there,
     * above update(), as it does on the top bar.
     *
     * False, the default, means the top bar's. A screen that returns true
     * draws the two glyphs itself at the rects it gives, and an empty rect
     * (w == 0) means it shows neither just now -- so nothing is taken there.
     * Without this the runtime took taps at the top bar's slots on a screen
     * with no top bar: on the player picker that was the middle of the
     * Braino! mark, an invisible Lock button with no visible one anywhere. */
    virtual bool headerControls(int16_t screenW, int16_t screenH, Rect& lock,
                                Rect& speaker) const {
        (void)screenW;
        (void)screenH;
        (void)lock;
        (void)speaker;
        return false;
    }

    /* The phone control of a screen that answers headerControls(): where it
     * draws one, or `phone` left empty where it does not (hal/PhoneLink.h). */
    virtual void headerPhone(int16_t screenW, int16_t screenH, Rect& phone) const {
        (void)screenW;
        (void)screenH;
        (void)phone;
    }

    /* The rotation lock of a screen that answers headerControls(), likewise:
     * where it draws one, or `rotate` left empty (hal/DevicePose.h). */
    virtual void headerRotate(int16_t screenW, int16_t screenH, Rect& rotate) const {
        (void)screenW;
        (void)screenH;
        (void)rotate;
    }

    /* WHERE A NOTICE GOES on a screen that draws no top bar: somewhere with
     * nothing to press (ui/NoticePlace.h). False, the default, for a screen
     * with a top bar, whose title gives its place to it. A new screen with no
     * top bar answers this, or its notice is a strip along the bottom of the
     * panel, over whatever is there. */
    virtual bool noticeRect(GameHost& host, Rect& place) {
        (void)host;
        (void)place;
        return false;
    }
    /* Paint that place and nothing else: GameHost::headerNotice(), or what is
     * there without one. The runtime calls it as a notice comes, changes or
     * goes; a repaint of the screen or its chrome draws the same. */
    virtual void drawNotice(GameHost& host) { (void)host; }

protected:
    /* Two levels of invalidation.
     *
     * Every game used to clear the whole 320x240 screen on any change. At
     * 40MHz SPI that is ~150KB pushed and roughly 30ms of visible wipe before
     * anything is drawn again, which is what made the UI flicker -- and in
     * Cinnamon's case flash hard enough to be a photosensitivity concern.
     *
     * markDirty()     content changed; repaint the moving parts only.
     * markFullDirty() layout/structure changed; repaint the background too.
     *
     * A render() should paint its static chrome under `if (needsFullRender())`
     * and its dynamic parts unconditionally. */
    void markDirty() {
        dirty_ = true;
    }

    void markFullDirty() {
        dirty_ = true;
        fullRedraw_ = true;
    }

    bool needsFullRender() const {
        return fullRedraw_;
    }

    /* A millis() stamp, moved on by time the game was not running. 0 is left
     * alone: it is what a stamp that was never set holds. */
    static void movedOn(uint32_t& stampMs, uint32_t awayMs) {
        if (stampMs != 0) {
            stampMs += awayMs;
        }
    }

private:
    bool dirty_ = true;
    bool fullRedraw_ = true;   // first paint is always a full one
};

class AppGame : public Game {
public:
    virtual void begin(AppContext& host) = 0;
    virtual void update(AppContext& host, const TouchPoint& touch) = 0;
    /* The AppContext half of the two-phase render -- see Game. A catalog game
     * overrides these two; the render() below dispatches. */
    virtual void renderStatic(AppContext& host) { (void)host; }
    virtual void renderDynamic(AppContext& host) { (void)host; }

    virtual void render(AppContext& host) {
        if (needsFullRender()) {
            renderStatic(host);
        }
        renderDynamic(host);
    }
    virtual void end(AppContext& host) { (void)host; }
#if GUME_HAS_NAV_KEYS
    virtual bool repaintUnderRing(AppContext& host, const Rect& box) {
        (void)host;
        (void)box;
        return false;
    }
    bool repaintUnderRing(GameHost& host, const Rect& box) final {
        return repaintUnderRing(static_cast<AppContext&>(host), box);
    }
#endif

    /* The AppContext half of Game::resume() -- see there. */
    virtual void resume(AppContext& host, uint32_t awayMs) {
        (void)host;
        (void)awayMs;
    }

    void begin(GameHost& host) final {
        begin(static_cast<AppContext&>(host));
    }

    void update(GameHost& host, const TouchPoint& touch) final {
        update(static_cast<AppContext&>(host), touch);
    }

    void render(GameHost& host) final {
        render(static_cast<AppContext&>(host));
    }

    void end(GameHost& host) final {
        end(static_cast<AppContext&>(host));
    }

    void resume(GameHost& host, uint32_t awayMs) final {
        resume(static_cast<AppContext&>(host), awayMs);
    }
};
