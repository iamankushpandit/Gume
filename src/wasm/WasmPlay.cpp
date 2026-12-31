// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The other half of what a card game may call: what the console's own games are
 * given through AppContext besides drawing -- storage, scores, sound, the
 * light, randomness, the battery, and nearby play -- offered to an app loaded
 * from the card in the same shapes. wasm/braino.h declares it as an app sees
 * it; docs/WASM_SPIKE.md says which game uses what and what an app may not.
 *
 * The rules are the host's, not the app's: an app from a card is code nobody
 * here has read, so everything a reviewed game is trusted to leave alone is
 * left out of reach rather than asked of it.
 *   - Storage is files in the game's own folder's saves/, named by the
 *     console for the player and the console (CardGame::saveName()), so
 *     Guest's writes are dropped and another app's or another player's data
 *     cannot be named. Nothing a card game keeps is ever written to the
 *     console's own storage (NVS): it came with its data and leaves with it.
 *     A game that is not in a folder -- a bare file, which only a bench runs
 *     (CardBench.h) -- keeps nothing at all.
 *   - No name reaches an app: no player's, and no peer's label. NearbySeat
 *     carries the owner's labels for consoles; a seat here carries the tag
 *     the console already broadcasts and nothing else. The one channel an app
 *     has to the air is a move, and twelve free bits a move are enough to
 *     spell a label out over a game -- so it is never given one to spell.
 *   - What goes on the air goes through NearbyPlay, as every game's moves do:
 *     move-shaped, range-checked here, refused when the beacon or Nearby is
 *     off. A field out of range traps rather than being masked, because a
 *     masked value is a move the app did not mean.
 *   - Sound is the console's vocabulary through playSound(), so Mute holds;
 *     the find bell and the boot phrase are not an app's to play.
 */

#if GUME_CARD_GAMES

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "engine/Game.h"
#include "hal/Sound.h"
#include "wasm/CardCalls.h"
#include "wasm/CardFiles.h"
#include "wasm/CardGame.h"
#include "wasm/CardSaves.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmRun.h"
#include "wasm/WasmStack.h"

/* The guest's header, read here only for the sound numbers it gives games. */
#include "../../wasm/braino.h"

namespace WasmRun {

using CardCalls::Guest;

uint16_t appKeyOf(const char* name) {
    uint32_t h = 2166136261u;
    for (const char* p = name; *p; ++p) {
        h ^= static_cast<uint8_t>(*p);
        h *= 16777619u;
    }
    return static_cast<uint16_t>(h ^ (h >> 16));
}

uint8_t gameIndexOf(const char* name) {
    return static_cast<uint8_t>(0xC0 + appKeyOf(name) % 63);
}

namespace {

/* The most an app may keep in one slot: a game's saved board is the
 * largest thing any built-in game keeps (Mirabble's, a few hundred bytes),
 * and a cap stops an app filling the card it came on. */
constexpr int32_t BLOB_MAX = 512;
constexpr int32_t BLOB_SLOTS = 4;
constexpr int32_t CONSOLE_SLOT = BLOB_SLOTS;   // for CardSaves::Slots, after a game's own

/* A host function's work, run on the console's stack (WasmStack::onConsole)
 * with its arguments here, because flash and the radio can want more stack
 * than the interpreter leaves. One call at a time: the interpreter waits. */
struct Pending {
    char file[40];
    void* ptr;
    int32_t a, b, c, d, e;
    int32_t result;
    NearbySeat seat;
    NearbyTurn turn;
    char id[5];
} p;

/* For a game in a folder, the file one of its kept things is in, in that
 * folder's saves/ (CardGame::saveName()). False when it has none: the app
 * is a bare file, which keeps nothing, or the player is Guest, who keeps
 * nothing but the state of a game across consoles ('c'), as with a built-in
 * game. False means nothing is read and nothing is written, anywhere. */
bool cardFile(char what) {
    if (!run.cardKept) return false;
    if (run.guest && what != 'c') return false;
    return CardGame::saveName(p.file, sizeof(p.file), run.device, run.player, what);
}

/* Reads p.file, slot p.b, into p.ptr, p.a bytes, zeroes after what was there. */
void cardLoad() {
    const int32_t got = WasmFiles::saveRead(appName, p.file, static_cast<uint8_t*>(p.ptr), static_cast<uint32_t>(p.a));
    run.slots.loaded(static_cast<uint8_t>(p.b), got);
    const int32_t have = got > 0 ? got : 0;
    if (have < p.a) memset(static_cast<uint8_t*>(p.ptr) + have, 0, static_cast<size_t>(p.a - have));
}

/* Not over a file that is there and could not be read: the game was told it
 * is empty, so what it saves knows nothing of what is in it. */
void cardSave() {
    if (!run.slots.mayWrite(static_cast<uint8_t>(p.b))) return;
    WasmFiles::saveWrite(appName, p.file, static_cast<const uint8_t*>(p.ptr), static_cast<uint32_t>(p.a));
}

void bestFromCard() {
    uint8_t raw[CardSaves::SCORE_BYTES] = {0, 0, 0, 0};
    run.best.read(WasmFiles::saveRead(appName, p.file, raw, sizeof(raw)), raw);
}

void bestToCard() {
    uint8_t raw[CardSaves::SCORE_BYTES];
    run.best.bytes(raw);
    if (WasmFiles::saveWrite(appName, p.file, raw, sizeof(raw))) run.best.held = false;
}

/* An app's view of a seat: wasm/braino.h's braino_seat, 16 bytes. */
struct GuestSeat {
    char id[4];
    char partner[4];
    uint32_t silentMs;
    uint8_t session;
    uint8_t flags;
    uint8_t pad[2];
};
static_assert(sizeof(GuestSeat) == 16, "braino_seat is 16 bytes in wasm/braino.h");

struct GuestTurn {
    uint8_t session, ply, from, to, ack, ended, pad[2];
};
static_assert(sizeof(GuestTurn) == 8, "braino_turn is 8 bytes in wasm/braino.h");

void toGuest(Guest& game, const NearbySeat& s, uint32_t out) {
    GuestSeat g;
    memcpy(g.id, s.deviceId, 4);
    memcpy(g.partner, s.partner, 4);
    g.silentMs = s.silentMs;
    g.session = s.session;
    g.flags = (s.inviting ? 1 : 0) | (s.forThisGame ? 2 : 0) | (s.weMoveFirst ? 4 : 0) |
              (s.inGame ? 8 : 0) | (s.withUs ? 16 : 0) | (s.asking ? 32 : 0) |
              (s.sameApp ? 64 : 0);
    g.pad[0] = g.pad[1] = 0;
    game.write(out, &g, sizeof(g));
}

void toGuest(Guest& game, const NearbyTurn& t, uint32_t out) {
    GuestTurn g;
    g.session = t.session;
    g.ply = t.ply;
    g.from = t.ended ? 0 : t.from;
    g.to = t.ended ? 0 : t.to;
    g.ack = t.ack;
    g.ended = t.ended ? 1 : 0;
    g.pad[0] = g.pad[1] = 0;
    game.write(out, &g, sizeof(g));
}

/* A four-character tag from the game, as the console's calls take it: four
 * hex digits and a NUL. Anything else is no tag at all. */
bool tagFrom(Guest& g, uint32_t at, char (&out)[5]) {
    char s[4];
    if (!g.read(at, s, sizeof(s))) {
        g.outside();
        return false;
    }
    for (int i = 0; i < 4; ++i) {
        const char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) return false;
        out[i] = c;
    }
    out[4] = 0;
    return true;
}

}  // namespace

/* ---- the game's data files --------------------------------------------- */

CARD_CALL(file_read) {
    int32_t file = a[0];
    int32_t at = a[1];
    const uint32_t dst = static_cast<uint32_t>(a[2]);
    int32_t len = a[3];
    if (run.files == 0 && !run.saidNoFiles) {
        run.saidNoFiles = true;
        logLine("file_read: this game.wasm names no data files (tools/game_maker/card.py files)");
    }
    if (file < 1 || file > run.files || at < 0 || len <= 0 || len > CardFiles::PIECE_MAX) return -1;
    p.ptr = g.memory(dst, static_cast<uint32_t>(len));
    if (!p.ptr) return g.outside();
    p.a = file;
    p.b = at;
    p.c = len;
    cardWork([] {
        p.result = WasmFiles::dataRead(appName, static_cast<uint8_t>(p.a), static_cast<uint32_t>(p.b),
                                       static_cast<uint8_t*>(p.ptr), static_cast<uint32_t>(p.c));
    });
    return p.result;
}

/* ---- storage --------------------------------------------------------- */

namespace {

/* Reads the kept thing `what` into the game, or nothing but zeroes. */
int32_t loadKept(Guest& g, char what, int32_t slot, uint32_t dst, int32_t len) {
    if (len <= 0 || len > BLOB_MAX) return 0;
    p.ptr = g.memory(dst, static_cast<uint32_t>(len));
    if (!p.ptr) return g.outside();
    p.a = len;
    p.b = slot;
    if (cardFile(what)) cardWork([] { cardLoad(); });
    else memset(p.ptr, 0, static_cast<size_t>(len));
    return len;
}

/* What is saved from a game's fixed data has to be brought together first.
 * Apart, so that only this pays for the room. */
__attribute__((noinline)) int32_t saveCopied(Guest& g, uint32_t src, int32_t len) {
    uint8_t copy[BLOB_MAX];
    if (!g.read(src, copy, static_cast<uint32_t>(len))) return g.outside();
    p.ptr = copy;
    p.a = len;
    cardWork([] { cardSave(); });
    return 0;
}

int32_t saveKept(Guest& g, char what, int32_t slot, uint32_t src, int32_t len) {
    if (len <= 0 || len > BLOB_MAX) return 0;
    p.b = slot;
    if (!cardFile(what)) return 0;
    p.ptr = g.memory(src, static_cast<uint32_t>(len));
    if (!p.ptr) return saveCopied(g, src, len);
    p.a = len;
    cardWork([] { cardSave(); });
    return 0;
}

}  // namespace

CARD_CALL(store_load) {
    if (a[0] < 0 || a[0] >= BLOB_SLOTS) return 0;
    return loadKept(g, static_cast<char>('0' + a[0]), a[0], static_cast<uint32_t>(a[1]), a[2]);
}

CARD_CALL(store_save) {
    if (a[0] < 0 || a[0] >= BLOB_SLOTS) return 0;
    return saveKept(g, static_cast<char>('0' + a[0]), a[0], static_cast<uint32_t>(a[1]), a[2]);
}

/* The console's slot: a game across consoles belongs to the console, not
 * the player (CLAUDE.md, "A game across consoles belongs to the console"),
 * and is the one thing kept for Guest. One slot an app. */
CARD_CALL(console_load) {
    return loadKept(g, 'c', CONSOLE_SLOT, static_cast<uint32_t>(a[0]), a[1]);
}

CARD_CALL(console_save) {
    return saveKept(g, 'c', CONSOLE_SLOT, static_cast<uint32_t>(a[0]), a[1]);
}

CARD_CALL(console_clear) {
    /* An empty file is a cleared one: cardLoad() reads it as zeroes. */
    static const uint8_t none = 0;
    p.ptr = const_cast<uint8_t*>(&none);
    p.a = 0;
    p.b = CONSOLE_SLOT;
    if (cardFile('c')) cardWork([] { cardSave(); });
    return 0;
}

/* One best score an app, the player's own, like a game's AppScoreInfo. The
 * console holds it while the game is open (CardSaves.h), so it is kept where
 * the game leaves no room to open the card too. */
CARD_CALL(score_get) {
    p.result = 0;
    if (cardFile('s')) {
        if (!run.best.known) cardWork([] { bestFromCard(); });
        p.result = static_cast<int32_t>(run.best.value);
    }
    return p.result;
}

CARD_CALL(score_best) {
    int32_t value = a[0];
    int32_t lowerIsBetter = a[1];
    if (value < 0) return 0;
    p.result = 0;
    if (cardFile('s')) {
        if (!run.best.known) cardWork([] { bestFromCard(); });
        if (run.best.offer(static_cast<uint32_t>(value), lowerIsBetter != 0)) {
            p.result = 1;
            cardWork([] { bestToCard(); });
        }
    }
    return p.result;
}

/* ---- sound, light, chance, battery ------------------------------------ */

/* A game sends a cue as a number, and wasm/braino.h names the numbers. They
 * are Sound's order, so a cue added to hal/Sound.h anywhere but at the end
 * would have every card game already written play the wrong sound, with
 * nothing to say so. These hold the names to the vocabulary instead. */
static_assert(BRAINO_TAP == static_cast<int>(Sound::Tap), "braino.h: BRAINO_TAP is not Sound::Tap");
static_assert(BRAINO_SELECT == static_cast<int>(Sound::Select), "braino.h: BRAINO_SELECT is not Sound::Select");
static_assert(BRAINO_CORRECT == static_cast<int>(Sound::Correct), "braino.h: BRAINO_CORRECT is not Sound::Correct");
static_assert(BRAINO_WRONG == static_cast<int>(Sound::Wrong), "braino.h: BRAINO_WRONG is not Sound::Wrong");
static_assert(BRAINO_COIN == static_cast<int>(Sound::Coin), "braino.h: BRAINO_COIN is not Sound::Coin");
static_assert(BRAINO_LEVEL_UP == static_cast<int>(Sound::LevelUp), "braino.h: BRAINO_LEVEL_UP is not Sound::LevelUp");
static_assert(BRAINO_VICTORY == static_cast<int>(Sound::Victory), "braino.h: BRAINO_VICTORY is not Sound::Victory");
static_assert(BRAINO_GAME_OVER == static_cast<int>(Sound::GameOver), "braino.h: BRAINO_GAME_OVER is not Sound::GameOver");
static_assert(BRAINO_YOUR_TURN == static_cast<int>(Sound::YourTurn), "braino.h: BRAINO_YOUR_TURN is not Sound::YourTurn");

CARD_CALL(sound) {
    int32_t cue = a[0];
    /* Everything up to the held note; not the find bell, which means "this
     * console is being looked for", and not the boot phrase. */
    if (cue < 0 || cue > static_cast<int32_t>(Sound::NoteHold)) return 0;
    p.a = cue;
    WasmStack::onConsole([] { run.host->playSound(static_cast<Sound>(p.a)); });
    return 0;
}

CARD_CALL(light) {
    int32_t rgb = a[0];
    int32_t ms = a[1];
    /* A pulse, never a strobe a game holds on: two seconds at most. */
    if (ms <= 0) return 0;
    p.a = rgb;
    p.b = ms > 2000 ? 2000 : ms;
    WasmStack::onConsole([] {
        run.host->pulseRgb(static_cast<uint8_t>(p.a >> 16), static_cast<uint8_t>(p.a >> 8),
                           static_cast<uint8_t>(p.a), static_cast<uint16_t>(p.b));
    });
    return 0;
}

CARD_CALL(random) {
    int32_t below = a[0];
    return below > 0 ? static_cast<int32_t>(::random(below)) : 0;
}

CARD_CALL(battery_low) {
    return run.host->batteryLow() ? 1 : 0;
}

/* ---- nearby play: AppContext's nearby calls, one for one -------------- */

CARD_CALL(near_count) {
    return static_cast<int32_t>(run.host->nearbySeatCount());
}

CARD_CALL(near_seat) {
    int32_t index = a[0];
    const uint32_t out = static_cast<uint32_t>(a[1]);
    if (!g.memory(out, sizeof(GuestSeat))) return g.outside();
    if (index < 0 || index > 255) return 0;
    p.a = index;
    WasmStack::onConsole([] { p.result = run.host->nearbySeatAt(static_cast<uint8_t>(p.a), p.seat) ? 1 : 0; });
    if (p.result) toGuest(g, p.seat, out);
    return p.result;
}

/* Returns -1 when the invitation could not go out, else 1 when this console
 * moves first -- the service tosses the coin, not the app. */
CARD_CALL(near_invite) {
    const uint32_t tag = static_cast<uint32_t>(a[0]);
    int32_t session = a[1];
    if (!tagFrom(g, tag, p.id) || session < 0 || session > 63) return -1;
    p.a = session;
    WasmStack::onConsole([] {
        bool first = false;
        p.result = run.host->nearbyInvite(p.id, static_cast<uint8_t>(p.a), first) ? (first ? 1 : 0) : -1;
    });
    return p.result;
}

CARD_CALL(near_invite_for_us) {
    const uint32_t out = static_cast<uint32_t>(a[0]);
    if (!g.memory(out, sizeof(GuestSeat))) return g.outside();
    WasmStack::onConsole([] { p.result = run.host->nearbyInviteForUs(p.seat) ? 1 : 0; });
    if (p.result) toGuest(g, p.seat, out);
    return p.result;
}

CARD_CALL(near_take_join) {
    const uint32_t out = static_cast<uint32_t>(a[0]);
    if (!g.memory(out, sizeof(GuestSeat))) return g.outside();
    WasmStack::onConsole([] { p.result = run.host->nearbyTakeJoin(p.seat) ? 1 : 0; });
    if (p.result) toGuest(g, p.seat, out);
    return p.result;
}

/* The packed move's widths (docs/BLE_BEACON_SPEC.md): session 6 bits, ply
 * 7, from 6, to 6, ack 7. 63 to 63 is the service's "I am stopping", which an
 * app says with near_end(), never by a move; 0 to 0 is the presence every
 * game answers an invitation with, and is allowed. */
CARD_CALL(near_publish) {
    int32_t session = a[0];
    int32_t ply = a[1];
    int32_t from = a[2];
    int32_t to = a[3];
    int32_t ack = a[4];
    if (session < 0 || session > 63 || ply < 0 || ply > 127 || from < 0 || from > 63 || to < 0 ||
        to > 63 || ack < 0 || ack > 127 || (from == 63 && to == 63)) {
        return g.stop("a move out of range");
    }
    p.a = session; p.b = ply; p.c = from; p.d = to; p.e = ack;
    WasmStack::onConsole([] {
        run.host->nearbyPublish(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b),
                                static_cast<uint8_t>(p.c), static_cast<uint8_t>(p.d),
                                static_cast<uint8_t>(p.e));
    });
    return 0;
}

CARD_CALL(near_end) {
    int32_t session = a[0];
    int32_t ply = a[1];
    int32_t ack = a[2];
    if (session < 0 || session > 63 || ply < 0 || ply > 127 || ack < 0 || ack > 127) {
        return g.stop("an ending out of range");
    }
    p.a = session; p.b = ply; p.c = ack;
    WasmStack::onConsole([] {
        run.host->nearbyEnd(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b), static_cast<uint8_t>(p.c));
    });
    return 0;
}

CARD_CALL(near_stop) {
    WasmStack::onConsole([] { run.host->nearbyStop(); });
    return 0;
}

CARD_CALL(near_stop_later) {
    WasmStack::onConsole([] { run.host->nearbyStopLater(); });
    return 0;
}

CARD_CALL(near_turn_from) {
    const uint32_t tag = static_cast<uint32_t>(a[0]);
    int32_t session = a[1];
    const uint32_t out = static_cast<uint32_t>(a[2]);
    if (!g.memory(out, sizeof(GuestTurn))) return g.outside();
    if (!tagFrom(g, tag, p.id) || session < 0 || session > 63) return 0;
    p.a = session;
    WasmStack::onConsole([] { p.result = run.host->nearbyTurnFrom(p.id, static_cast<uint8_t>(p.a), p.turn) ? 1 : 0; });
    if (p.result) toGuest(g, p.turn, out);
    return p.result;
}

CARD_CALL(near_silent_ms) {
    const uint32_t tag = static_cast<uint32_t>(a[0]);
    if (!tagFrom(g, tag, p.id)) return -1;
    WasmStack::onConsole([] { p.result = static_cast<int32_t>(run.host->nearbyPeerSilentMs(p.id)); });
    return p.result;
}

CARD_CALL(near_away_ms) {
    const uint32_t tag = static_cast<uint32_t>(a[0]);
    if (!tagFrom(g, tag, p.id)) return -1;
    WasmStack::onConsole([] { p.result = static_cast<int32_t>(run.host->nearbyPeerAwayMs(p.id)); });
    return p.result;
}

/* This console's own tag, which every console in range already hears. */
CARD_CALL(near_self) {
    const uint32_t out = static_cast<uint32_t>(a[0]);
    const char* self = run.host->nearbySelfId();
    if (!self || !self[0]) return 0;
    if (!g.write(out, self, 4)) return g.outside();
    return 1;
}

CARD_CALL(near_fresh_session) {
    int32_t lowBits = a[0];
    int32_t lowBitCount = a[1];
    if (lowBitCount < 0 || lowBitCount > 5) return 0;
    p.a = lowBits;
    p.b = lowBitCount;
    WasmStack::onConsole([] {
        p.result = run.host->nearbyFreshSession(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b));
    });
    return p.result;
}

CARD_CALL(go_home) {
    /* Asked of the runtime between frames, never inside one: going home ends
     * this screen, which unloads the very runtime the call is in. */
    run.homePending = true;
    return 0;
}

void readBest() {
    run.slots = CardSaves::Slots();
    run.best = CardSaves::Best();
    if (cardFile('s')) bestFromCard();
}

void writeBest() {
    if (!run.best.held) return;
    /* Asked of the card again first: it may be another card by now. */
    if (cardFile('s')) {
        uint8_t raw[CardSaves::SCORE_BYTES] = {0, 0, 0, 0};
        const int32_t got = WasmFiles::saveRead(appName, p.file, raw, sizeof(raw));
        if (run.best.stillBest(got, raw)) bestToCard();
        logLine("best score, held while the game was open: %s", run.best.held ? "not written" : "written");
    }
    run.best.held = false;
}

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
