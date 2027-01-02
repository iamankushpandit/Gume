// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The serial console's `wasm` command -- SPIKE (GUME_CARD_GAMES only).
 *
 *   wasm               the games in the apps folder, with their sizes: each in
 *                      a folder with its game.txt, and on a bench
 *                      (wasm/CardBench.h) a bare <name>.wasm too. While
 *                      anybody but the administrator plays, only the games
 *                      given to a player: the rest are not read
 *                      (CardGrant::mayRead())
 *   wasm <name> [KB]   open <name>.wasm as a screen (src/wasm/WasmApp.h),
 *                      with a native stack of KB rather than the usual. A game
 *                      this console does not play opens the page that says
 *                      why instead, as its dimmed tile does. A console asleep
 *                      or showing the saver is woken first, as by a touch;
 *                      where that brings the lock screen, or it was up, no
 *                      game is opened and the answer is `err lockscreen`
 *   wasm stop          go Home, which unloads it and logs what it gave back.
 *                      Behind a dark panel, the saver or the lock screen the
 *                      game is ended there, and nothing lights
 *   wasm log <name>    print <name>.log, the measurements, over serial --
 *                      a bench's: a product keeps no log (wasm/WasmLog.h)
 *   wasm clear <name>  delete <name>.log
 *   wasm-put <name> <offset> <hex>
 *                      write bytes of <name>.wasm, for a bench with no card:
 *                      tools/wasm_bench.py sends a file this way (a command
 *                      of its own: the console takes four words at most).
 *                      A product answers `err bench`: the bare file it would
 *                      write is one no product lists or runs.
 *
 * Only the bare list is open, like `identify`. Everything else needs the
 * admin PIN (APP_CAP_CARD_GAMES, gated in AppRuntimeConsole.cpp): `wasm-put`
 * and `clear` write the console's storage, and `wasm <name>` opens a game
 * for whoever is playing -- so it opens only what the launcher would give
 * that player, and asks before it changes anything: a refusal leaves the
 * screen that is up, and the game open on it, exactly as they were. */

#if GUME_CARD_GAMES

#include <stdlib.h>
#include <string.h>

#include "engine/AppRuntime.h"
#include "engine/AppRegistry.h"
#include "engine/NearbyPlay.h"
#include "wasm/CardBench.h"
#include "wasm/ExpansionsApp.h"
#include "wasm/WasmApp.h"
#include "wasm/WasmFiles.h"
#include "ui/Lang.h"
#include "ui/Stops.h"
#include "wasm/WasmShelf.h"

namespace {

Game& wasmInstance(GameInstances&) { return wasmApp(); }

/* An app opened from the card has no tile, so its definition is made here,
 * shaped like a system app's: no metadata, always visible, no score. */
const AppDefinition WASM_APP{nullptr, "wasm", "Wasm", "An app from the card.",
                             true, false, LauncherIcon::About, APP_CAP_NONE, &wasmInstance};

struct ListCtx {
    Print* out;
    uint8_t count;
    bool unlocked;
};

void listOne(const char* name, uint32_t bytes, void* ctx) {
    ListCtx& c = *static_cast<ListCtx*>(ctx);
    /* The folder is listed for anybody. Who signed a game is the
     * administrator's to know (CardSign.h), so that is said only after the
     * PIN, and of a game on the shelf, which has been read. */
    const char* mark = "";
    for (uint8_t i = 0; c.unlocked && i < WasmShelf::count(); ++i) {
        const AppDefinition& app = WasmShelf::at(i);
        if (strcmp(WasmShelf::fileOf(app), name) != 0) continue;
        mark = WasmShelf::markOf(app) == CardSign::Mark::Braino ? " signed=\"1\"" : " signed=\"0\"";
    }
    c.out->printf("ok app=\"%s\" bytes=\"%lu\"%s\n", name, static_cast<unsigned long>(bytes), mark);
    ++c.count;
}

void printLine(const char* text, void* ctx) {
    Print& out = *static_cast<Print*>(ctx);
    out.print("log ");
    out.println(text);
}

bool plainName(const char* s) {
    const size_t n = strlen(s);
    if (n == 0 || n > 24) return false;
    for (size_t i = 0; i < n; ++i) {
        const char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
            return false;
    }
    return true;
}

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void putChunk(const char* name, const char* offsetText, const char* hex, Print& out) {
    if (!plainName(name)) {
        out.println("err name letters, digits, - and _ only");
        return;
    }
    char* end = nullptr;
    const unsigned long offset = strtoul(offsetText, &end, 10);
    const size_t digits = strlen(hex);
    uint8_t bytes[64];
    if (!end || *end || digits == 0 || digits % 2 || digits / 2 > sizeof(bytes)) {
        out.println("err put offset in decimal, then 2 to 128 hex digits");
        return;
    }
    for (size_t i = 0; i < digits / 2; ++i) {
        const int hi = hexDigit(hex[2 * i]), lo = hexDigit(hex[2 * i + 1]);
        if (hi < 0 || lo < 0) {
            out.println("err put not hex");
            return;
        }
        bytes[i] = static_cast<uint8_t>(hi << 4 | lo);
    }
    if (!WasmFiles::writeChunk(name, offset, bytes, digits / 2)) {
        out.printf("err put could not write at %lu (is that the end of the file?)\n", offset);
        return;
    }
    out.printf("ok put=\"%s\" size=\"%lu\"\n", name, offset + digits / 2);
}

}  // namespace

void BrainoApp::cmdWasm(int argc, char** argv, Print& out) {
    if (!WasmFiles::available()) {
        out.printf("err nofolder no apps folder at %s\n", WasmFiles::where());
        return;
    }
    if (argc == 0) {
        ListCtx ctx{&out, 0, cableUnlocked()};
        WasmFiles::forEach(listOne, &ctx);
        out.printf("ok apps=\"%u\" where=\"%s\"\n", ctx.count, WasmFiles::where());
        return;
    }
    if (argc == 2 && (strcmp(argv[0], "log") == 0 || strcmp(argv[0], "clear") == 0)) {
        if (!plainName(argv[1])) {
            out.println("err name letters, digits, - and _ only");
            return;
        }
        if (argv[0][0] == 'l') {
            if (!WasmFiles::readLog(argv[1], printLine, &out)) {
                out.printf("err nolog no %s.log\n", argv[1]);
                return;
            }
            out.printf("ok log=\"%s\"\n", argv[1]);
        } else {
            out.printf("ok cleared=\"%s\"\n", WasmFiles::removeLog(argv[1]) ? "yes" : "no");
        }
        return;
    }
    if (argc == 1 && strcmp(argv[0], "stop") == 0) {
        if (view_ == View::Game) {
            goHome();
        } else {
            endCoveredCardGame();
        }
        out.println("ok stopped=\"yes\"");
        return;
    }
    /* `wasm <name> <KB>` offers the interpreter a native stack of that size
     * rather than the usual (WasmDepth.h): a measurement, for an app whose
     * compiled code needs the heap the stack would take. */
    unsigned long stackKb = 0;
    if (argc == 2) {
        char* end = nullptr;
        stackKb = strtoul(argv[1], &end, 10);
        if (!end || *end || stackKb < 4 || stackKb > 16) stackKb = 0, argc = 0;
    }
    if ((argc != 1 && argc != 2) || !plainName(argv[0])) {
        out.println("err usage wasm [<name> [<stack KB, 4-16>] | stop | log <name> | clear <name>]");
        return;
    }
    const char* name = argv[0];
    /* Whether the player using the console may play it is asked as for a
     * tile: the PIN says who typed the command, not who is holding the
     * console. And it is asked first, by name, with nothing touched: choosing
     * a game is already a change, to one waiting behind its splash, and so is
     * waking the console. */
    if (!WasmShelf::mayRunFile(board_, name)) {
        out.printf("err hidden %s was not opened for the player using the console\n", name);
        return;
    }
    /* A game this console does not play, or whose listing it refused, is
     * never entered: the page that says why, as from its dimmed tile. */
    const AppDefinition* entry = WasmShelf::forFile(name);
    if (entry != nullptr && !entry->playableHere()) {
        if (wakeForCommand()) launch(*entry);
        out.printf("err dimmed %s is not played on this console\n", name);
        return;
    }
    if (!wakeForCommand()) {
        out.printf("err lockscreen %s was not opened: hold the lock screen's button, then send this again\n", name);
        return;
    }
    wasmApp().choose(name, static_cast<uint32_t>(stackKb) * 1024);
    launch(WASM_APP);
    /* The reply is read off what is open now, never off what was asked. */
    if (activeGame_ != &wasmApp() || strcmp(wasmApp().openName(), name) != 0) {
        out.printf("err hidden %s was not opened for the player using the console\n", name);
        return;
    }
    if (!wasmApp().running()) {
        out.printf("err failed %s did not start: %s\n", name, wasmApp().error());
        return;
    }
    out.printf("ok running=\"%s\"\n", name);
}

/* `wasm stop` where Home would be a way round the lock screen, or would
 * light a console that is asleep. The card game that was open under it ends,
 * with everything it does when it is left -- its saves, its memory, the
 * Wi-Fi station -- and the panel, the saver or the lock screen stays as it
 * is. The way back then finds no screen to come back to and goes Home
 * (resumeUnderlyingScreen()).
 *
 * Only a card game, its splash or the page that says why it is not played
 * here. Any other screen is left alone: going idle has already ended an
 * administrator's session, so a round of theirs left here would be kept as
 * Guest's to carry on with. */
void BrainoApp::endCoveredCardGame() {
    if (activeApp_ == nullptr || !WasmShelf::runsWasm(*activeApp_)) return;
    leaveActiveGame();
    NearbyPlay::setActiveApp(board_, nullptr);
    /* Leaving a screen lets the selector go anywhere; the lock screen still
     * has its one button. */
    if (view_ == View::Locked) Ui::setLockStops(lockButtonRect());
}

void BrainoApp::tickCardGameAsleep(uint32_t nowMs) {
    if (nowMs - asleepSinceMs_ < WasmApp::CLOSES_AFTER_ASLEEP_MS) return;
    if (activeGame_ == &wasmApp()) {
        Serial.printf("[wasm] '%s' closes: asleep for %lu minutes\n", wasmApp().openName(),
                      static_cast<unsigned long>(WasmApp::CLOSES_AFTER_ASLEEP_MS / 60000UL));
    }
    endCoveredCardGame();      // none left to end, from the next poll on
}

void BrainoApp::cmdWasmPut(int argc, char** argv, Print& out) {
    (void)argc;
    if (!CardBench::takesPut()) {
        out.println("err bench only a bench image takes a game over the cable");
        return;
    }
    if (!WasmFiles::available()) {
        out.printf("err nofolder no apps folder at %s\n", WasmFiles::where());
        return;
    }
    putChunk(argv[0], argv[1], argv[2], out);
}

/* THE DAILY UPDATE CHECK, beside games from a card (hal/UpdateGate.h). A
 * game from a card holds the heap a TLS handshake needs while it is open --
 * the screen saver, sleep and the lock screen over it included, since it is
 * still the active game -- so the check waits until it is left. On the
 * launcher the card watcher's task holds a stack and mounts the card every
 * ten seconds; when the check is due it asks for the watcher to stop
 * (tickWasmShelf() reads the answer), and runs once the task has ended. */
void BrainoApp::tickCardsUpdateCheck() {
    updateWantsCardsQuiet_ =
        board_.tickUpdateCheck(activeGame_ == &wasmApp(), WasmFiles::looking());
}

namespace {

/* What CardGrant::settleShelf() reads and writes: the players' lists and the
 * approvals, each through the board. */
struct ConsoleLists {
    Board& board;

    /* Every card game shown in some player's games list: the games the
     * administrator gave. The console's own games are in the same lists and
     * are left out. Reads each player's list once. */
    void given(CardGrant::Given& out) {
        uint16_t own[APP_REGISTRY_COUNT];
        for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) own[i] = APP_REGISTRY[i].visibilityKey().value;
        const uint8_t n = board.playerCount();
        for (uint8_t p = 0; p < n; ++p) {
            if (board.isAdminProfile(p)) continue;   // the administrator gives; is given nothing
            out.giveFrom(board.visibilityOf(p), own, APP_REGISTRY_COUNT);
        }
    }

    /* Taken out of every player's list, so the administrator gives it
     * afresh, which approves the file it has now. */
    void takeBack(uint16_t key) {
        const GameVisibility::Key game(key);
        const uint8_t n = board.playerCount();
        for (uint8_t p = 0; p < n; ++p) {
            if (board.gameVisibleFor(game, p, false)) board.setGameVisibleFor(game, p, false);
        }
    }

    void load(CardGrant::Approvals& out) { WasmShelf::loadApprovals(board, out); }
    bool store(const CardGrant::Approvals& approvals) { return WasmShelf::storeApprovals(board, approvals); }
};

/* What settling did to one game, on the log. */
void sayWhatBecameOf(const CardGrant::Card& card) {
    if (card.act == CardGrant::Act::Pin) {
        Serial.printf("[wasm] card: '%s' approved with its file, sha256 %02x%02x%02x%02x...\n", card.id,
                      card.hash[0], card.hash[1], card.hash[2], card.hash[3]);
    } else if (card.act == CardGrant::Act::Revoke) {
        const char* why = card.noRoom                             ? "was given, but there is no room to keep its approval"
                          : card.notKept                          ? "was given, but the storage did not keep its approval"
                          : card.seal == CardGrant::Seal::Changed ? "is not the file that was given"
                                                                  : "was given with no approval kept";
        Serial.printf("[wasm] card: '%s' %s: taken back from every player, and waiting for the administrator\n",
                      card.id, why);
    }
}

/* The number of the last change of who reads (WasmFiles::readOnly()), until
 * the look made for it is done: tickWasmShelf(). */
uint32_t quietFor = 0;

/* Which folders the next look may open, from the approvals just settled.
 * Never inlined: its table is half a kilobyte, which the loop's stack would
 * otherwise hold all the while the games are settled. */
__attribute__((noinline)) void sayWhichFoldersMayBeRead(CardGrant::Who who, const CardGrant::Approvals& approvals) {
    CardGrant::Readable readable;
    readable.begin(who, approvals);
    const uint32_t change = WasmFiles::readOnly(readable);
    if (change == 0) return;   // the same folders as before: a player for a player
    quietFor = change;
    if (readable.administrator) {
        Serial.println("[wasm] card: the administrator plays; every game on it may be read");
    } else {
        Serial.printf("[wasm] card: %u game(s) given to players may be read; the rest are passed over\n",
                      static_cast<unsigned>(readable.count));
    }
}

/* WHO FINDS NEW GAMES, AND WHICH FILE AN APPROVAL COVERS (the owner's
 * decisions, 2026-12-22). Only the administrator's session finds new
 * games: discovery is told which folders it may open (CardGrant::Readable)
 * -- every one while the administrator plays, and otherwise only those
 * whose game the administrator gave to some player and approved -- and
 * passes any other over by its name. And an approval covers the game's
 * file (CardGrant::Approvals): each game on the shelf is checked against
 * the approval kept for it, and in the administrator's session one just
 * given is approved with its file, and one whose file changed, or that was
 * given with no approval, is taken back (CardGrant::settleShelf(), which
 * owns the order of the writes). Worked out again only when its inputs move:
 * who is playing, who the administrator is, a player removed, any player's
 * games list written (from a screen or the serial console), or the shelf.
 * All are RAM reads; working it out reads each player's list and the
 * approvals once. Answers what a screen that is up may now show wrong, and in
 * `whose` and `room` which game just given was taken back for want of room,
 * and of which kind. Never inlined, so that its tables are off the loop's
 * stack before anything is said on the screen. */
__attribute__((noinline)) WasmShelf::Changed sayWhatTheCardMayGiveUp(Board& board, const AppDefinition*& whose,
                                                                     CardGrant::Room& room) {
    static bool said = false;
    static uint8_t active = 0, admin = 0, players = 0, lists = 0;
    static uint32_t shelf = 0;
    const uint8_t a = board.activeProfile(), ad = board.adminProfileIndex();
    const uint8_t pe = board.playersEpoch(), ve = board.visibilityEpoch();
    const uint32_t sg = WasmShelf::generation();
    if (said && a == active && ad == admin && pe == players && ve == lists && sg == shelf) {
        return WasmShelf::Changed::Nothing;
    }
    said = true;
    active = a;
    admin = ad;
    players = pe;
    shelf = sg;

    const CardGrant::Who who = board.isAdminProfile(a) ? CardGrant::Who::Administrator
                               : board.isGuest()       ? CardGrant::Who::Guest
                                                       : CardGrant::Who::Player;
    CardGrant::Card cards[WasmShelf::MAX];
    const uint8_t n = WasmShelf::toSettle(cards);
    /* Static: its 1.6 KB would be a fifth of the loop's stack, with the
     * storage's own calls on top of it. CardGrant::readApprovals() clears
     * what the last settling left in it. */
    static CardGrant::Approvals approvals;
    ConsoleLists console{board};
    const CardGrant::Settled done = CardGrant::settleShelf(who, cards, n, approvals, console);
    /* Read after its own writes, so that a write that failed is not tried
     * again every frame. */
    lists = board.visibilityEpoch();
    /* UPGRADING: a console whose players were given card games before an
     * approval covered the file keeps every one of those approvals, with
     * no hash, so no player loses a game on the update; the
     * administrator's next look at each game takes its file's hash once
     * (CardGrant::Approvals::upgrade()). */
    if (done.upgraded > 0) {
        Serial.printf("[wasm] card: %u game(s) given before approvals covered the file; "
                      "each takes its file's hash at the administrator's next look\n",
                      static_cast<unsigned>(done.upgraded));
    }
    if (!done.kept) {
        Serial.println("[wasm] card: the storage does not take the approvals; until it does, "
                       "no player has a game from a card");
    }
    for (uint8_t i = 0; i < n; ++i) {
        sayWhatBecameOf(cards[i]);
        if (!cards[i].noRoom && !cards[i].notKept) continue;
        whose = WasmShelf::forFile(cards[i].id);
        room = cards[i].notKept ? CardGrant::Room::NoStorage : CardGrant::Room::Full;
    }
    sayWhichFoldersMayBeRead(who, approvals);
    const WasmShelf::Changed changed = WasmShelf::settled(cards, n, done);
    return done.tookBack ? WasmShelf::Changed::Rows : changed;
}

}  // namespace

/* The card games settled, if anything that settles them moved, and the screen
 * that is up painted again if it shows what changed: a tick taken back, or,
 * on Expansions, a game that waits no longer. Not for a tick just made: the
 * list it was made in has drawn it. A game taken back for want of room is
 * said in a notice too, or the tick would only be seen to go. Every frame from
 * tickWasmShelf(), and from the console's `game`, before it ticks one -- the
 * shelf may have been filled since the last frame, and a tick approves only a
 * file that was here before it -- and after, for what became of it. */
void BrainoApp::settleCardGames() {
    const AppDefinition* whose = nullptr;
    CardGrant::Room room = CardGrant::Room::Yes;
    const WasmShelf::Changed changed = sayWhatTheCardMayGiveUp(board_, whose, room);
    if ((changed == WasmShelf::Changed::Rows && activeGame_ != &wasmApp()) ||
        (changed == WasmShelf::Changed::Waiting && activeGame_ == &expansionsApp())) {
        repaintAfterConsoleChange();
    }
    if (whose != nullptr) sayNoRoom(*whose, room);
}

Giving BrainoApp::mayGive(const AppDefinition& app) {
    const Giving answer = WasmShelf::giving(app, told_);
    if (answer != Giving::No) {
        if (answer == Giving::Ask) WasmShelf::askAbout(app, told_);
        else told_ = CardGrant::Told();      // a yes is good for one tick
        return answer;
    }
    const CardGrant::Room room = WasmShelf::roomFor(app);
    Serial.printf("[wasm] card: '%s' not given: %s\n", app.id(), WasmShelf::whyNoRoom(room));
    sayNoRoom(app, room);
    return answer;
}

const AppDefinition* BrainoApp::askedToGive() {
    const AppDefinition* app = WasmShelf::forFile(told_.id());
    return app != nullptr && WasmShelf::stillAbout(*app, told_) ? app : nullptr;
}

/* "Games from a card: Max 32", or "Not kept: Tap Square. Storage". Made of
 * words the screens have already in every language, with the reason last,
 * because a notice is cut at its end where it has little room. */
void BrainoApp::sayNoRoom(const AppDefinition& app, CardGrant::Room room) {
    char words[sizeof(benchNotice_)];
    if (room == CardGrant::Room::Full) {
        char most[24];
        snprintf(most, sizeof(most), Lang::tr("Max %u"), static_cast<unsigned>(CardGrant::APPROVED_MAX));
        snprintf(words, sizeof(words), "%s: %s", Lang::tr("Games from a card"), most);
    } else {
        snprintf(words, sizeof(words), "%s: %s. %s", Lang::tr("Not kept"), Lang::tr(app.title()),
                 Lang::tr("Storage"));
    }
    constexpr uint32_t NO_ROOM_MS = 5000;
    showBenchNotice(words, NO_ROOM_MS);
}

/* DISCOVERY. The card is watched while the launcher is up and nothing is
 * loaded -- a mounted card holds heap an app needs, and the launcher is where
 * the apps are shown -- and while the administrator gives players their
 * games in the setup, which on a new console is before any launcher. What it
 * finds comes onto the launcher here: the
 * shelf takes the new list, the launcher is repainted with the apps in their
 * places, and a notice says what happened. A card arriving says "Reading the
 * card" first and what it found a moment later, so the player sees the
 * console noticed before the tiles move; nothing waits for the card, which
 * is read on a task of its own (WasmFilesEsp32.cpp). */
void BrainoApp::tickWasmShelf(uint32_t nowMs) {
    constexpr uint32_t READING_MIN_MS = 1200;
    constexpr uint32_t RESULT_MS = 5000;
    constexpr uint32_t CARD_ASK_MS = 10000;
    /* Before the watching: a look must never run for whoever played
     * before. */
    settleCardGames();
    const bool setupGives = view_ == View::Game && activeGame_ == &setup_ && setup_.givesGames() &&
                            board_.isAdminProfile(board_.activeProfile());
    WasmFiles::watch(((view_ == View::Game && activeGame_ == &launcher_) || setupGives) &&
                     !updateWantsCardsQuiet_);

    /* A game that took longer than one call may -- loading, init() or a
     * frame() -- or went deeper than its stack was stopped where it stood
     * (WasmGuard.h, LIMIT_MS; WasmDepth.h), and one that needs more memory
     * than is free was not started (WasmBudget.h). It is over: the console goes
     * home and says why, as for a card taken out, and stays up. */
    if (view_ == View::Game && activeGame_ == &wasmApp()) {
        const WasmApp::Stopped stopped = wasmApp().takeStopped();
        if (stopped != WasmApp::Stopped::No) {
            const bool late = stopped == WasmApp::Stopped::TooLong;
            Serial.printf("[wasm] '%s' %s: ended, going home\n", wasmApp().openName(),
                          late                                    ? "stopped answering"
                          : stopped == WasmApp::Stopped::TooDeep ? "went too deep"
                                                                 : "is too big");
            goHome();
            showBenchNotice(late ? Lang::tr("The game stopped answering.")
                                 : Lang::tr("The game is too big for this console."),
                            RESULT_MS);
            return;
        }
    }

    /* A card taken out while its game is open: the game is over, the
     * console goes home and says why (the owner's decision, 2026-12-21).
     * There is no card-detect pin, so it is asked on the cadence a card is
     * looked for. What the game had already stored is on the card. */
    static uint32_t askedMs = 0;
    if (view_ == View::Game && activeGame_ == &wasmApp() && nowMs - askedMs >= CARD_ASK_MS) {
        askedMs = nowMs;
        /* Every door into a card game asks who is playing; this catches a
         * player's games list changed under a game already open (the
         * console's `game <slot> <id> off`, a player removed). Both
         * questions are about the game that is open, by its own name: its
         * place in the list, and the game last chosen, may be another's. */
        if (openCardGameRefused()) {
            goHome();
            return;
        }
        if (wasmApp().running() && !WasmFiles::stillThere(wasmApp().openName())) {
            Serial.printf("[wasm] '%s' is gone: its card was taken out\n", wasmApp().openName());
            wasmApp().cardTaken();
            goHome();
            showBenchNotice(Lang::tr("The card was taken out."), RESULT_MS);
            return;
        }
    }

    /* The setup's players and their sets of games hold no place in the
     * shelf, so there it is taken as it is found. The list one by one holds
     * a row a game, and a tick approves that game's file: it takes a card's
     * games while it has none, which only adds rows at its end, and never
     * others in their place. Nothing is said: the rows are the news. */
    if (setupGives && (!setup_.listsGames() || WasmShelf::count() == 0) && WasmShelf::sync()) {
        settleCardGames();
        shelfFirst_ = false;
        shelfOnCard_ = WasmShelf::onCardCount();
        Serial.printf("[wasm] shelf: %u app(s), %u on the card, for the setup\n",
                      static_cast<unsigned>(WasmShelf::count()), static_cast<unsigned>(shelfOnCard_));
        if (setup_.listsGames()) setup_.requestRender();
    }

    /* What a card brought is the administrator's news, on the launcher:
     * nobody else has a tile for a game from a card until it is given to
     * them, so a notice counting games they cannot see would only be a
     * puzzle. Once the launcher is left, or somebody else plays, nothing
     * half said is kept: neither that a card is being read nor what it
     * held. */
    const bool onLauncher = activeGame_ == &launcher_;
    const bool tell = onLauncher && board_.isAdminProfile(board_.activeProfile());
    if (!tell) {
        if (shelfReadingMs_ != 0) {
            shelfReadingMs_ = 0;
            showBenchNotice("", 0);
        }
        shelfResult_[0] = 0;
    }

    /* A card Braino cannot read is told to whoever is at the launcher, once
     * for each time one is put in: it names no game, and looked like an empty
     * slot before. */
    static bool toldUnreadable = false;
    if (!WasmFiles::unreadable()) {
        toldUnreadable = false;
    } else if (onLauncher && !toldUnreadable) {
        toldUnreadable = true;
        showBenchNotice(Lang::tr("Card not readable: it must be FAT32."), RESULT_MS);
    }

    /* Else the list is taken only while the launcher is the screen that is up, or
     * Expansions, which is that list and looks up every place in it afresh.
     * It is rewritten in place, and the other screens that show it -- search,
     * a player's games list, Scores, a card game behind its splash -- hold
     * places in it from one frame to the next, so a look that ends after the
     * launcher was left waits for one of the two. */
    if (!onLauncher && activeGame_ != &expansionsApp()) return;

    if (tell && WasmFiles::reading() && shelfReadingMs_ == 0 && !shelfFirst_) {
        shelfReadingMs_ = nowMs | 1;
        showBenchNotice(Lang::tr("Reading the card..."), 10000);
    }
    /* A change of who reads lists the card again, and what that brings is
     * no news -- the administrator finds the games on the launcher and in
     * Expansions, as with a card read while somebody else played -- so the
     * listing made for it is taken quietly, like the first. Asked after
     * sync(): on Linux the look runs inside it. */
    const bool synced = WasmShelf::sync();
    /* What the shelf just took is checked against the approvals before
     * anything draws it: until then a game of its holds nothing. */
    if (synced) settleCardGames();
    const bool quietLook = quietFor != 0 && WasmFiles::listedFor() >= quietFor;
    if (quietLook) quietFor = 0;   // that look is done, whether or not it changed the list
    if (synced) {
        const uint8_t onCard = WasmShelf::onCardCount();
        if (!shelfFirst_ && !quietLook && tell) {
            if (onCard > 0 && onCard != shelfOnCard_) {
                snprintf(shelfResult_, sizeof(shelfResult_), onCard == 1 ? Lang::tr("1 game from the card.") : Lang::tr("%u games from the card."),
                         static_cast<unsigned>(onCard));
            } else if (onCard == 0 && shelfOnCard_ > 0) {
                snprintf(shelfResult_, sizeof(shelfResult_), "%s", Lang::tr("The card was taken out."));
            }
            if (shelfResult_[0] && onCard > 0 && shelfReadingMs_ == 0) {
                shelfReadingMs_ = nowMs | 1;
                showBenchNotice(Lang::tr("Reading the card..."), 10000);
            }
        }
        Serial.printf("[wasm] shelf: %u app(s), %u on the card\n", static_cast<unsigned>(WasmShelf::count()),
                      static_cast<unsigned>(onCard));
        shelfFirst_ = false;
        shelfOnCard_ = onCard;
        launcher_.requestRender();
    }
    if (shelfResult_[0] && (shelfReadingMs_ == 0 || nowMs - shelfReadingMs_ >= READING_MIN_MS)) {
        showBenchNotice(shelfResult_, RESULT_MS);
        shelfResult_[0] = 0;
        shelfReadingMs_ = 0;
    } else if (shelfReadingMs_ != 0 && !shelfResult_[0] && !WasmFiles::reading() &&
               nowMs - shelfReadingMs_ >= READING_MIN_MS) {
        /* A card that held no apps. */
        showBenchNotice(Lang::tr("No games on the card."), RESULT_MS);
        shelfReadingMs_ = 0;
    }
}

#endif  // GUME_CARD_GAMES
