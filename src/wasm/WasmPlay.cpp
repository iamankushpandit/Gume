// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The other half of the spike's host API: what the console's own games are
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
 *
 * SPIKE (GUME_CARD_GAMES only). */

#if GUME_CARD_GAMES

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "wasm3.h"

#include "engine/Game.h"
#include "hal/Sound.h"
#include "wasm/CardFiles.h"
#include "wasm/CardGame.h"
#include "wasm/CardSaves.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmRun.h"
#include "wasm/WasmStack.h"

/* The guest's header, read here only for the sound numbers it gives games. */
#include "../../wasm/braino.h"

namespace WasmRun {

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

void toGuest(const NearbySeat& s, GuestSeat& g) {
    memcpy(g.id, s.deviceId, 4);
    memcpy(g.partner, s.partner, 4);
    g.silentMs = s.silentMs;
    g.session = s.session;
    g.flags = (s.inviting ? 1 : 0) | (s.forThisGame ? 2 : 0) | (s.weMoveFirst ? 4 : 0) |
              (s.inGame ? 8 : 0) | (s.withUs ? 16 : 0) | (s.asking ? 32 : 0) |
              (s.sameApp ? 64 : 0);
    g.pad[0] = g.pad[1] = 0;
}

void toGuest(const NearbyTurn& t, GuestTurn& g) {
    g.session = t.session;
    g.ply = t.ply;
    g.from = t.ended ? 0 : t.from;
    g.to = t.ended ? 0 : t.to;
    g.ack = t.ack;
    g.ended = t.ended ? 1 : 0;
    g.pad[0] = g.pad[1] = 0;
}

/* A four-character tag from the app's memory, as the console's calls take
 * it: four hex digits and a NUL. Anything else is no tag at all. */
bool tagFrom(const char* s, char (&out)[5]) {
    for (int i = 0; i < 4; ++i) {
        const char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) return false;
        out[i] = c;
    }
    out[4] = 0;
    return true;
}

/* ---- the game's data files --------------------------------------------- */

m3ApiRawFunction(h_file_read) {
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, file);
    m3ApiGetArg(int32_t, at);
    m3ApiGetArgMem(void*, dst);
    m3ApiGetArg(int32_t, len);
    if (run.files == 0 && !run.saidNoFiles) {
        run.saidNoFiles = true;
        logLine("file_read: this game.wasm names no data files (tools/game_maker/card.py files)");
    }
    if (file < 1 || file > run.files || at < 0 || len <= 0 || len > CardFiles::PIECE_MAX) m3ApiReturn(-1);
    m3ApiCheckMem(dst, static_cast<uint32_t>(len));
    p.ptr = dst;
    p.a = file;
    p.b = at;
    p.c = len;
    cardWork([] {
        p.result = WasmFiles::dataRead(appName, static_cast<uint8_t>(p.a), static_cast<uint32_t>(p.b),
                                       static_cast<uint8_t*>(p.ptr), static_cast<uint32_t>(p.c));
    });
    m3ApiReturn(p.result);
}

/* ---- storage --------------------------------------------------------- */

m3ApiRawFunction(h_store_load) {
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, slot);
    m3ApiGetArgMem(void*, dst);
    m3ApiGetArg(int32_t, len);
    if (slot < 0 || slot >= BLOB_SLOTS || len <= 0 || len > BLOB_MAX) m3ApiReturn(0);
    m3ApiCheckMem(dst, static_cast<uint32_t>(len));
    p.ptr = dst;
    p.a = len;
    p.b = slot;
    if (cardFile(static_cast<char>('0' + slot))) {
        cardWork([] { cardLoad(); });
    } else {
        memset(dst, 0, static_cast<size_t>(len));
    }
    m3ApiReturn(len);
}

m3ApiRawFunction(h_store_save) {
    m3ApiGetArg(int32_t, slot);
    m3ApiGetArgMem(const void*, src);
    m3ApiGetArg(int32_t, len);
    if (slot < 0 || slot >= BLOB_SLOTS || len <= 0 || len > BLOB_MAX) m3ApiSuccess();
    m3ApiCheckMem(src, static_cast<uint32_t>(len));
    p.ptr = const_cast<void*>(src);
    p.a = len;
    p.b = slot;
    if (cardFile(static_cast<char>('0' + slot))) cardWork([] { cardSave(); });
    m3ApiSuccess();
}

/* The console's slot: a game across consoles belongs to the console, not
 * the player (CLAUDE.md, "A game across consoles belongs to the console"),
 * and is the one thing kept for Guest. One slot an app. */
m3ApiRawFunction(h_console_load) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(void*, dst);
    m3ApiGetArg(int32_t, len);
    if (len <= 0 || len > BLOB_MAX) m3ApiReturn(0);
    m3ApiCheckMem(dst, static_cast<uint32_t>(len));
    p.ptr = dst;
    p.a = len;
    p.b = CONSOLE_SLOT;
    if (cardFile('c')) {
        cardWork([] { cardLoad(); });
    } else {
        memset(dst, 0, static_cast<size_t>(len));
    }
    m3ApiReturn(len);
}

m3ApiRawFunction(h_console_save) {
    m3ApiGetArgMem(const void*, src);
    m3ApiGetArg(int32_t, len);
    if (len <= 0 || len > BLOB_MAX) m3ApiSuccess();
    m3ApiCheckMem(src, static_cast<uint32_t>(len));
    p.ptr = const_cast<void*>(src);
    p.a = len;
    p.b = CONSOLE_SLOT;
    if (cardFile('c')) cardWork([] { cardSave(); });
    m3ApiSuccess();
}

m3ApiRawFunction(h_console_clear) {
    /* An empty file is a cleared one: cardLoad() reads it as zeroes. */
    static const uint8_t none = 0;
    p.ptr = const_cast<uint8_t*>(&none);
    p.a = 0;
    p.b = CONSOLE_SLOT;
    if (cardFile('c')) cardWork([] { cardSave(); });
    m3ApiSuccess();
}

/* One best score an app, the player's own, like a game's AppScoreInfo. The
 * console holds it while the game is open (CardSaves.h), so it is kept where
 * the game leaves no room to open the card too. */
m3ApiRawFunction(h_score_get) {
    m3ApiReturnType(int32_t);
    p.result = 0;
    if (cardFile('s')) {
        if (!run.best.known) cardWork([] { bestFromCard(); });
        p.result = static_cast<int32_t>(run.best.value);
    }
    m3ApiReturn(p.result);
}

m3ApiRawFunction(h_score_best) {
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, value);
    m3ApiGetArg(int32_t, lowerIsBetter);
    if (value < 0) m3ApiReturn(0);
    p.result = 0;
    if (cardFile('s')) {
        if (!run.best.known) cardWork([] { bestFromCard(); });
        if (run.best.offer(static_cast<uint32_t>(value), lowerIsBetter != 0)) {
            p.result = 1;
            cardWork([] { bestToCard(); });
        }
    }
    m3ApiReturn(p.result);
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

m3ApiRawFunction(h_sound) {
    m3ApiGetArg(int32_t, cue);
    /* Everything up to the held note; not the find bell, which means "this
     * console is being looked for", and not the boot phrase. */
    if (cue < 0 || cue > static_cast<int32_t>(Sound::NoteHold)) m3ApiSuccess();
    p.a = cue;
    WasmStack::onConsole([] { run.host->playSound(static_cast<Sound>(p.a)); });
    m3ApiSuccess();
}

m3ApiRawFunction(h_light) {
    m3ApiGetArg(int32_t, rgb);
    m3ApiGetArg(int32_t, ms);
    /* A pulse, never a strobe a game holds on: two seconds at most. */
    if (ms <= 0) m3ApiSuccess();
    p.a = rgb;
    p.b = ms > 2000 ? 2000 : ms;
    WasmStack::onConsole([] {
        run.host->pulseRgb(static_cast<uint8_t>(p.a >> 16), static_cast<uint8_t>(p.a >> 8),
                           static_cast<uint8_t>(p.a), static_cast<uint16_t>(p.b));
    });
    m3ApiSuccess();
}

m3ApiRawFunction(h_random) {
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, below);
    m3ApiReturn(below > 0 ? static_cast<int32_t>(random(below)) : 0);
}

m3ApiRawFunction(h_battery_low) {
    m3ApiReturnType(int32_t);
    m3ApiReturn(run.host->batteryLow() ? 1 : 0);
}

/* ---- nearby play: AppContext's nearby calls, one for one -------------- */

m3ApiRawFunction(h_near_count) {
    m3ApiReturnType(int32_t);
    m3ApiReturn(static_cast<int32_t>(run.host->nearbySeatCount()));
}

m3ApiRawFunction(h_near_seat) {
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, index);
    m3ApiGetArgMem(GuestSeat*, out);
    m3ApiCheckMem(out, sizeof(GuestSeat));
    if (index < 0 || index > 255) m3ApiReturn(0);
    p.a = index;
    WasmStack::onConsole([] { p.result = run.host->nearbySeatAt(static_cast<uint8_t>(p.a), p.seat) ? 1 : 0; });
    if (p.result) toGuest(p.seat, *out);
    m3ApiReturn(p.result);
}

/* Returns -1 when the invitation could not go out, else 1 when this console
 * moves first -- the service tosses the coin, not the app. */
m3ApiRawFunction(h_near_invite) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(const char*, tag);
    m3ApiGetArg(int32_t, session);
    m3ApiCheckMem(tag, 4);
    if (!tagFrom(tag, p.id) || session < 0 || session > 63) m3ApiReturn(-1);
    p.a = session;
    WasmStack::onConsole([] {
        bool first = false;
        p.result = run.host->nearbyInvite(p.id, static_cast<uint8_t>(p.a), first) ? (first ? 1 : 0) : -1;
    });
    m3ApiReturn(p.result);
}

m3ApiRawFunction(h_near_invite_for_us) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(GuestSeat*, out);
    m3ApiCheckMem(out, sizeof(GuestSeat));
    WasmStack::onConsole([] { p.result = run.host->nearbyInviteForUs(p.seat) ? 1 : 0; });
    if (p.result) toGuest(p.seat, *out);
    m3ApiReturn(p.result);
}

m3ApiRawFunction(h_near_take_join) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(GuestSeat*, out);
    m3ApiCheckMem(out, sizeof(GuestSeat));
    WasmStack::onConsole([] { p.result = run.host->nearbyTakeJoin(p.seat) ? 1 : 0; });
    if (p.result) toGuest(p.seat, *out);
    m3ApiReturn(p.result);
}

/* The packed move's widths (docs/BLE_BEACON_SPEC.md): session 6 bits, ply
 * 7, from 6, to 6, ack 7. 63 to 63 is the service's "I am stopping", which an
 * app says with near_end(), never by a move; 0 to 0 is the presence every
 * game answers an invitation with, and is allowed. */
m3ApiRawFunction(h_near_publish) {
    m3ApiGetArg(int32_t, session);
    m3ApiGetArg(int32_t, ply);
    m3ApiGetArg(int32_t, from);
    m3ApiGetArg(int32_t, to);
    m3ApiGetArg(int32_t, ack);
    if (session < 0 || session > 63 || ply < 0 || ply > 127 || from < 0 || from > 63 || to < 0 ||
        to > 63 || ack < 0 || ack > 127 || (from == 63 && to == 63)) {
        m3ApiTrap("a move out of range");
    }
    p.a = session; p.b = ply; p.c = from; p.d = to; p.e = ack;
    WasmStack::onConsole([] {
        run.host->nearbyPublish(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b),
                                static_cast<uint8_t>(p.c), static_cast<uint8_t>(p.d),
                                static_cast<uint8_t>(p.e));
    });
    m3ApiSuccess();
}

m3ApiRawFunction(h_near_end) {
    m3ApiGetArg(int32_t, session);
    m3ApiGetArg(int32_t, ply);
    m3ApiGetArg(int32_t, ack);
    if (session < 0 || session > 63 || ply < 0 || ply > 127 || ack < 0 || ack > 127) {
        m3ApiTrap("an ending out of range");
    }
    p.a = session; p.b = ply; p.c = ack;
    WasmStack::onConsole([] {
        run.host->nearbyEnd(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b), static_cast<uint8_t>(p.c));
    });
    m3ApiSuccess();
}

m3ApiRawFunction(h_near_stop) {
    WasmStack::onConsole([] { run.host->nearbyStop(); });
    m3ApiSuccess();
}

m3ApiRawFunction(h_near_stop_later) {
    WasmStack::onConsole([] { run.host->nearbyStopLater(); });
    m3ApiSuccess();
}

m3ApiRawFunction(h_near_turn_from) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(const char*, tag);
    m3ApiGetArg(int32_t, session);
    m3ApiGetArgMem(GuestTurn*, out);
    m3ApiCheckMem(tag, 4);
    m3ApiCheckMem(out, sizeof(GuestTurn));
    if (!tagFrom(tag, p.id) || session < 0 || session > 63) m3ApiReturn(0);
    p.a = session;
    WasmStack::onConsole([] { p.result = run.host->nearbyTurnFrom(p.id, static_cast<uint8_t>(p.a), p.turn) ? 1 : 0; });
    if (p.result) toGuest(p.turn, *out);
    m3ApiReturn(p.result);
}

m3ApiRawFunction(h_near_silent_ms) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(const char*, tag);
    m3ApiCheckMem(tag, 4);
    if (!tagFrom(tag, p.id)) m3ApiReturn(-1);
    WasmStack::onConsole([] { p.result = static_cast<int32_t>(run.host->nearbyPeerSilentMs(p.id)); });
    m3ApiReturn(p.result);
}

m3ApiRawFunction(h_near_away_ms) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(const char*, tag);
    m3ApiCheckMem(tag, 4);
    if (!tagFrom(tag, p.id)) m3ApiReturn(-1);
    WasmStack::onConsole([] { p.result = static_cast<int32_t>(run.host->nearbyPeerAwayMs(p.id)); });
    m3ApiReturn(p.result);
}

/* This console's own tag, which every console in range already hears. */
m3ApiRawFunction(h_near_self) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(char*, out);
    m3ApiCheckMem(out, 4);
    const char* self = run.host->nearbySelfId();
    if (!self || !self[0]) m3ApiReturn(0);
    memcpy(out, self, 4);
    m3ApiReturn(1);
}

m3ApiRawFunction(h_near_fresh_session) {
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, lowBits);
    m3ApiGetArg(int32_t, lowBitCount);
    if (lowBitCount < 0 || lowBitCount > 5) m3ApiReturn(0);
    p.a = lowBits;
    p.b = lowBitCount;
    WasmStack::onConsole([] {
        p.result = run.host->nearbyFreshSession(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b));
    });
    m3ApiReturn(p.result);
}

m3ApiRawFunction(h_go_home) {
    /* Asked of the runtime between frames, never inside one: going home ends
     * this screen, which unloads the very runtime the call is in. */
    run.homePending = true;
    m3ApiSuccess();
}

}  // namespace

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

const Link PLAY_LINKS[] = {
    {"file_read", "i(iiii)", &h_file_read},
    {"store_load", "i(iii)", &h_store_load},
    {"store_save", "v(iii)", &h_store_save},
    {"console_load", "i(ii)", &h_console_load},
    {"console_save", "v(ii)", &h_console_save},
    {"console_clear", "v()", &h_console_clear},
    {"score_get", "i()", &h_score_get},
    {"score_best", "i(ii)", &h_score_best},
    {"sound", "v(i)", &h_sound},
    {"light", "v(ii)", &h_light},
    {"random", "i(i)", &h_random},
    {"battery_low", "i()", &h_battery_low},
    {"near_count", "i()", &h_near_count},
    {"near_seat", "i(ii)", &h_near_seat},
    {"near_invite", "i(ii)", &h_near_invite},
    {"near_invite_for_us", "i(i)", &h_near_invite_for_us},
    {"near_take_join", "i(i)", &h_near_take_join},
    {"near_publish", "v(iiiii)", &h_near_publish},
    {"near_end", "v(iii)", &h_near_end},
    {"near_stop", "v()", &h_near_stop},
    {"near_stop_later", "v()", &h_near_stop_later},
    {"near_turn_from", "i(iii)", &h_near_turn_from},
    {"near_silent_ms", "i(i)", &h_near_silent_ms},
    {"near_away_ms", "i(i)", &h_near_away_ms},
    {"near_self", "i(i)", &h_near_self},
    {"near_fresh_session", "i(ii)", &h_near_fresh_session},
    {"go_home", "v()", &h_go_home},
};
const size_t PLAY_LINK_COUNT = sizeof(PLAY_LINKS) / sizeof(PLAY_LINKS[0]);

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
