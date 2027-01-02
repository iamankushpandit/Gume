// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "engine/AppRegistry.h"
#include "engine/ConsoleText.h"
#include "engine/Savers.h"
#include "ui/Ui.h"
#if GUME_CARD_GAMES
#include "wasm/WasmShelf.h"
#endif

using namespace ConsoleText;

/* PLAYERS OVER THE CONSOLE: CREATE, READ, UPDATE, DELETE -- AND THEIR GAMES.
 *
 *   profiles                          ok count="3" active="1" admin="0" p0="..." ...
 *   profile-add "Sam"                 ok profile="3" existed="0"
 *   profile-rename <slot> "Sam"       ok profile="3" name="Sam"
 *   profile-remove <slot>             ok removed="3" count="3"
 *   games                             ok games="backgammon,calendar,..."
 *   games <slot>                      ok profile="1" hidden="chess,maze"
 *   game <slot|all> <game-id> on|off  ok game="chess" visible="0" profiles="3"
 *   level <game-id>[:<track>]         ok game="money" track="2" level="5" profile="1"
 *   level <game-id>[:<track>] <n>     ok game="money" track="2" level="5" profile="1"
 *                                        saved="1" applies="next start"
 *
 * All of it is behind the PIN (APP_CAP_PROFILES), including the reads:
 * `profiles` is the one command that prints player names, and a level is how
 * far one player has got, which is player data, so both are gated like a
 * change. A slot is the 0-based index `profiles` reports; Guest is not a slot
 * and cannot be renamed, removed or edited.
 *
 * `level` is about the ACTIVE player, the same one a game asks about, so it
 * needs no slot and works for Guest -- whose level then lives in memory only,
 * as everything of Guest's does, and the reply says saved="0". It says so too
 * where the storage did not take the change. The track hangs off the id with
 * a colon rather than being an argument of its own, because `level money 2`
 * would otherwise mean either "read track 2" or "set level 2", and a tool
 * should never have to guess which it sent.
 *
 * The same refusals the Profiles screen makes, plus two of its own:
 *   - the admin profile cannot be removed (ProfileApp never offers it);
 *   - the ACTIVE player cannot be removed. From the screen that cannot come
 *     up -- you are looking at the list, not playing -- but from a cable it
 *     would pull a profile out from under a running game. Switch first.
 *   - two players cannot share a name (case-insensitive), so the tool can
 *     look players up by name and re-running it is harmless.
 *   - a game from a card is given only as Profiles gives one: `err refused`
 *     for one the console refuses, or a new one while the administrator is not
 *     the player using it, and `err limit` where there is no room to keep its
 *     approval (WasmShelf::roomFor()). Nothing is ticked then.
 *
 * `game all ...` is the classroom case: one game on or off for every player
 * at once. Guest always sees every game -- that is Board's rule, not ours.
 *
 * After any change, refreshAfterProfileChange(): the Profiles screen caches
 * which slot a menu is open on, so if it is up it is started over rather
 * than repainted; anything else just repaints. `level` is the exception and
 * repaints nothing, because nothing on any screen shows a stored level. */
namespace {

bool parseSlot(const char* s, uint8_t count, uint8_t& out) {
    long v = 0;
    if (!parseRange(s, 0, static_cast<long>(count) - 1, v)) return false;
    out = static_cast<uint8_t>(v);
    return true;
}

constexpr size_t NAME_BUF = Board::PROFILE_NAME_MAX + 8;   // "Player N" fallback fits

/* The slot of the player called `name` (case-insensitive), skipping `except`;
 * 0xFF if nobody is. Compared in a stack buffer and never printed. */
uint8_t slotNamed(Board& board, const char* name, uint8_t except = 0xFF) {
    char stored[NAME_BUF];
    for (uint8_t i = 0; i < board.playerCount(); ++i) {
        if (i == except) continue;
        board.copyProfileName(i, stored, sizeof(stored));
        if (strcasecmp(stored, name) == 0) return i;
    }
    return 0xFF;
}

/* Every game, played here or not: a game this console does not play
 * (GameNeeds.h) still has a tile and a tick, from a cable as on the glass. */
const AppDefinition* playableById(const char* id) {
    for (uint8_t i = 0; i < playableAppCount(); ++i) {
        const AppDefinition& app = playableAppAt(i);
        if (strcmp(app.id(), id) == 0) return &app;
    }
#if GUME_CARD_GAMES
    /* And a game from the card that is in: it is given to a player by id,
     * like any other. */
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        if (strcmp(WasmShelf::at(i).id(), id) == 0) return &WasmShelf::at(i);
    }
#endif
    return nullptr;
}

}  // namespace

void BrainoApp::refreshAfterProfileChange() {
    if (activeGame_ == &games_.profile) {
        relaunchActiveGame();
    } else {
        repaintAfterConsoleChange();
    }
}

void BrainoApp::cmdProfiles(int, char**, Print& out) {
    const uint8_t n = board_.playerCount();
    const uint8_t active = board_.activeProfile();
    const uint8_t admin = board_.adminProfileIndex();
    // Casts matter: Print::print(uint8_t) would send the byte, not the number.
    out.printf("ok count=\"%u\" active=\"", (unsigned)n);
    if (active == Board::GUEST_INDEX) out.print("guest"); else out.print((unsigned)active);
    out.print("\" admin=\"");
    if (admin == Board::GUEST_INDEX) out.print("none"); else out.print((unsigned)admin);
    out.print('"');
    char name[NAME_BUF];
    for (uint8_t i = 0; i < n; ++i) {
        board_.copyProfileName(i, name, sizeof(name));
        // A stored name could predate the no-quote rule; never break the line.
        for (char* c = name; *c; ++c) if (*c == '"') *c = '\'';
        out.printf(" p%u=\"%s\"", (unsigned)i, name);
    }
    out.println();
}

void BrainoApp::cmdProfileAdd(int, char** argv, Print& out) {
    const char* name = argv[0];
    if (!printableName(name, Board::PROFILE_NAME_MAX)) {
        out.printf("err range name is 1-%u printable characters, no quotes\n",
                   (unsigned)Board::PROFILE_NAME_MAX);
        return;
    }
    // An existing name is not an error, so the tool can be re-run safely.
    const uint8_t existing = slotNamed(board_, name);
    if (existing != 0xFF) {
        out.printf("ok profile=\"%u\" existed=\"1\"\n", (unsigned)existing);
        return;
    }
    const uint8_t idx = board_.addPlayer(name);
    if (idx == 0xFF) {
        out.println(board_.playerCount() < Board::MAX_PLAYERS
                        ? "err limit not added: the storage did not take it"
                        : "err full no free profile slot");
        return;
    }
    refreshAfterProfileChange();
    out.printf("ok profile=\"%u\" existed=\"0\"\n", (unsigned)idx);
}

void BrainoApp::cmdProfileRename(int, char** argv, Print& out) {
    uint8_t slot = 0;
    if (!parseSlot(argv[0], board_.playerCount(), slot)) {
        out.println("err range no such slot -- profiles lists them");
        return;
    }
    const char* name = argv[1];
    if (!printableName(name, Board::PROFILE_NAME_MAX)) {
        out.printf("err range name is 1-%u printable characters, no quotes\n",
                   (unsigned)Board::PROFILE_NAME_MAX);
        return;
    }
    if (slotNamed(board_, name, slot) != 0xFF) {
        out.println("err exists another player already has that name");
        return;
    }
    if (!board_.setProfileName(slot, name)) {
        out.printf("err limit profile %u not renamed: the storage did not take it\n", (unsigned)slot);
        return;
    }
    refreshAfterProfileChange();
    out.printf("ok profile=\"%u\" name=\"%s\"\n", (unsigned)slot, name);
}

void BrainoApp::cmdProfileRemove(int, char** argv, Print& out) {
    uint8_t slot = 0;
    if (!parseSlot(argv[0], board_.playerCount(), slot)) {
        out.println("err range no such slot -- profiles lists them");
        return;
    }
    if (board_.isAdminProfile(slot)) {
        out.println("err refused the admin profile cannot be removed");
        return;
    }
    if (board_.activeProfile() == slot) {
        out.println("err refused that player is active -- switch profile first");
        return;
    }
    if (!board_.removePlayer(slot)) {
        out.printf("err limit profile %u not removed: the storage did not take it\n", (unsigned)slot);
        return;
    }
    refreshAfterProfileChange();
    out.printf("ok removed=\"%u\" count=\"%u\"\n", (unsigned)slot,
               (unsigned)board_.playerCount());
}

void BrainoApp::cmdGames(int argc, char** argv, Print& out) {
    /* Without a slot: every id, in launcher order -- what `game` and `level`
     * take, so a tool never has to carry its own copy of the catalogue. */
    if (argc == 0) {
        out.print("ok games=\"");
        for (uint8_t i = 0; i < playableAppCount(); ++i) {
            if (i > 0) out.print(',');
            out.print(playableAppAt(i).id());
        }
        out.println('"');
        return;
    }
    uint8_t slot = 0;
    if (!parseSlot(argv[0], board_.playerCount(), slot)) {
        out.println("err range no such slot -- profiles lists them");
        return;
    }
    out.printf("ok profile=\"%u\" hidden=\"", (unsigned)slot);
    bool first = true;
    for (uint8_t i = 0; i < playableAppCount(); ++i) {
        const AppDefinition& app = playableAppAt(i);
        if (!board_.gameVisibleFor(app.visibilityKey(), slot, app.defaultVisible())) {
            if (!first) out.print(',');
            out.print(app.id());
            first = false;
        }
    }
#if GUME_CARD_GAMES
    /* The card's games are the other way round: hidden until given. */
    out.print("\" given=\"");
    first = true;
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        const AppDefinition& app = WasmShelf::at(i);
        if (WasmShelf::nameTaken(app)) continue;   // the tick is another game's
        if (board_.gameVisibleFor(app.visibilityKey(), slot, false)) {
            if (!first) out.print(',');
            out.print(app.id());
            first = false;
        }
    }
    out.print("\" unsigned=\"");      // of those, the ones Braino has not signed
    first = true;
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        const AppDefinition& app = WasmShelf::at(i);
        if (WasmShelf::nameTaken(app) || WasmShelf::markOf(app) == CardSign::Mark::Braino) continue;
        if (!board_.gameVisibleFor(app.visibilityKey(), slot, false)) continue;
        if (!first) out.print(',');
        out.print(app.id());
        first = false;
    }
#endif
    out.println('"');
}

namespace {
bool saysUnsigned(const char* word) { return strcasecmp(word, "unsigned") == 0; }
}   // namespace

void BrainoApp::cmdGame(int argc, char** argv, Print& out) {
    const uint8_t n = board_.playerCount();
    const bool all = strcasecmp(argv[0], "all") == 0;
    uint8_t slot = 0;
    if (!all && !parseSlot(argv[0], n, slot)) {
        out.println("err range no such slot -- profiles lists them, or use all");
        return;
    }
    /* Progress and the other administrator's screens are nobody's to be given. */
    for (uint8_t i = PLAYABLE_APP_COUNT; i < APP_REGISTRY_COUNT; ++i) {
        if (!APP_REGISTRY[i].adminOnly() || strcmp(APP_REGISTRY[i].id(), argv[1]) != 0) continue;
        out.printf("err refused %s is only for the administrator\n", argv[1]);
        return;
    }
    const AppDefinition* app = playableById(argv[1]);
    if (!app) { out.println("err range unknown game id"); return; }
    bool on = false;
    /* The word that answers for a game Braino has not signed. */
    const bool answered = argc > 3 && saysUnsigned(argv[3]);
    if (!parseOnOff(argv[2], on) || (argc > 3 && !answered)) {
        out.println("err usage game <slot|all> <game-id> on|off [unsigned]");
        return;
    }
    const uint8_t from = all ? 0 : slot;
    const uint8_t to = all ? n : static_cast<uint8_t>(slot + 1);
#if GUME_CARD_GAMES
    bool gives = false;   // a game from a card, to somebody but the administrator
    if (WasmShelf::holds(*app)) {
        /* A game from the card is given only as the screens give one: not a
         * game the console refuses, whose file could be another by the time
         * it does not, and a new one only in the administrator's session,
         * which is when a file is approved. */
        settleCardGames();
        if (WasmShelf::nameTaken(*app) || (on && !WasmShelf::givable(*app))) {
            const char* why = app->refusal();
            out.printf("err refused %s: %s\n", app->id(), why != nullptr ? why : "its file could not be read");
            return;
        }
        if (on && WasmShelf::waiting(*app) && !board_.isAdminProfile(board_.activeProfile())) {
            out.printf("err refused %s is new here: sign in as the administrator on the console, then give it\n",
                       app->id());
            return;
        }
        /* A tick in the administrator's own list gives nothing. */
        for (uint8_t p = from; on && p < to; ++p) gives = gives || !board_.isAdminProfile(p);
        const CardGrant::Room room = WasmShelf::roomFor(*app);
        if (gives && room != CardGrant::Room::Yes) {
            out.printf("err limit %s not given: %s\n", app->id(), WasmShelf::whyNoRoom(room));
            return;
        }
        /* What a screen asks with two buttons is asked here with a word. */
        CardGrant::Told told;
        WasmShelf::askAbout(*app, told);
        told.answer(answered);
        if (gives && WasmShelf::giving(*app, told) != Giving::Yes) {
            out.printf("err unsigned %s is not signed by Braino. Give it only if you trust where it came from. It may "
                       "not run well on this console. You do this at your own risk: game %s %s on unsigned\n",
                       app->id(), argv[0], app->id());
            return;
        }
    }
#endif
    /* Every game can be hidden: visibility is keyed by the game's id, with
     * room for half as many games again. What can still refuse is a list full
     * of other games, or a storage that does not take the change, and either
     * is said rather than answered ok for a change that did not happen. */
    for (uint8_t p = from; p < to; ++p) {
        if (!board_.setGameVisibleFor(app->visibilityKey(), p, on)) {
            refreshAfterProfileChange();
            out.printf("err limit profile %u not changed: its list has no room, or the storage did not take it\n",
                       (unsigned)p);
            return;
        }
    }
    refreshAfterProfileChange();
#if GUME_CARD_GAMES
    if (gives) {
        /* Its file is approved now rather than in the next frame, so that the
         * answer is what became of it: the storage may not have taken that. */
        settleCardGames();
        if (WasmShelf::waiting(*app)) {
            out.printf("err limit %s not given: %s\n", app->id(), WasmShelf::whyNoRoom(CardGrant::Room::NoStorage));
            return;
        }
    }
#endif
    out.printf("ok game=\"%s\" visible=\"%d\" profiles=\"%u\"\n", app->id(), (int)on,
               (unsigned)(to - from));
}

/* `level math`, `level math 7`, `level money:2`, `level money:2 5`.
 *
 * It acts on the game named, never on whichever game is open, and it does not
 * reach into a game that is open: that game took its level when it began and
 * holds it on its own ladder, and a screen changed underneath by a cable is
 * the kind of surprise the console promises not to make. So the reply says
 * when the level will be met. applies="next start" when nothing holds the
 * game; applies="next visit" when it is on screen (or under the saver, sleep
 * or the lock screen), waiting behind the carry-on question, or kept for this
 * player to come back to -- that game goes on at the level it has, and may
 * store its own when it next moves a level, over this one. */
void BrainoApp::cmdLevel(int argc, char** argv, Print& out) {
    long track = 0;
    char* colon = strchr(argv[0], ':');
    if (colon != nullptr) {
        *colon = '\0';
        if (!parseRange(colon + 1, 0, COURSE_TRACKS - 1, track)) {
            out.printf("err range track is 0-%u\n", (unsigned)(COURSE_TRACKS - 1));
            return;
        }
    }
    const AppDefinition* app = playableById(argv[0]);
    if (!app) { out.println("err range unknown game id -- games lists them"); return; }

    char profile[8];
    const uint8_t active = board_.activeProfile();
    if (active == Board::GUEST_INDEX) {
        snprintf(profile, sizeof(profile), "guest");
    } else {
        snprintf(profile, sizeof(profile), "%u", (unsigned)active);
    }
    const uint8_t t = static_cast<uint8_t>(track);

    if (argc == 1) {
        out.printf("ok game=\"%s\" track=\"%u\" level=\"%u\" profile=\"%s\"\n", app->id(),
                   (unsigned)t, (unsigned)courseLevelOf(app->id(), t), profile);
        return;
    }

    long level = 0;
    if (!parseRange(argv[1], 1, COURSE_LEVEL_MAX, level)) {
        out.printf("err range level is 1-%u\n", (unsigned)COURSE_LEVEL_MAX);
        return;
    }
    if (!storeCourseLevel(app->id(), t, static_cast<uint8_t>(level))) {
        out.println("err full this player has a level kept in every slot");
        return;
    }
    const bool open = (activeApp_ != nullptr && strcmp(activeApp_->id(), app->id()) == 0) ||
                      keptHow(*app) != Game::Keep::No;
    out.printf("ok game=\"%s\" track=\"%u\" level=\"%u\" profile=\"%s\" saved=\"%d\" "
               "applies=\"%s\"\n",
               app->id(), (unsigned)t, (unsigned)level, profile, (int)courseKept_,
               open ? "next visit" : "next start");
}

/* `look 2`, `look 2 theme Dusk`, `look 2 saver flip`, `look 2 theme console`.
 *
 * A player's own theme and saver, as the administrator gives them in
 * Profiles; `console` takes one back to the console's (`get theme`,
 * `get saver_style`). Guest and the administrator have none and are refused,
 * as Profiles offers them none. If the player is the active one, their theme
 * goes on the panel now, unless the screen that asks who is playing is up:
 * that is in the console's. */
void BrainoApp::cmdLook(int argc, char** argv, Print& out) {
    uint8_t slot = 0;
    if (!parseSlot(argv[0], board_.playerCount(), slot)) {
        out.println("err range no such slot -- profiles lists them");
        return;
    }
    if (!PlayerLook::hasOwn(slot, Board::GUEST_INDEX, board_.adminProfileIndex())) {
        out.println("err refused the administrator sees the console's theme and saver");
        return;
    }
    PlayerLook::Look look = board_.playerLook(slot);
    if (argc == 2) { out.println("err usage look <slot> [theme|saver <name>|console]"); return; }
    if (argc == 3) {
        const bool console = strcasecmp(argv[2], "console") == 0;
        uint8_t found = PlayerLook::NONE;
        if (strcasecmp(argv[1], "theme") == 0) {
            for (uint8_t i = 0; !console && i < static_cast<uint8_t>(Board::ThemeMode::Count); ++i) {
                if (strcasecmp(argv[2], Ui::themeName(static_cast<Ui::Theme>(i))) == 0) found = i;
            }
            if (!console && found == PlayerLook::NONE) { out.println("err range unknown theme"); return; }
            look.theme = found;
        } else if (strcasecmp(argv[1], "saver") == 0) {
            for (uint8_t i = 0; !console && i < static_cast<uint8_t>(Savers::Style::Count); ++i) {
                if (strcasecmp(argv[2], Savers::key(static_cast<Savers::Style>(i))) == 0) found = i;
            }
            if (!console && found == PlayerLook::NONE) { out.println("err range unknown saver"); return; }
            look.saver = found;
        } else {
            out.println("err usage look <slot> [theme|saver <name>|console]");
            return;
        }
        board_.setPlayerLook(slot, look);
        if (applyPlayerLook() && activeGame_ != nullptr) activeGame_->requestRender();
    }
    out.printf("ok profile=\"%u\" theme=\"%s\" saver=\"%s\"\n", (unsigned)slot,
               look.theme == PlayerLook::NONE ? "console"
                   : Ui::themeName(static_cast<Ui::Theme>(look.theme)),
               look.saver == PlayerLook::NONE ? "console"
                   : Savers::key(static_cast<Savers::Style>(look.saver)));
}
