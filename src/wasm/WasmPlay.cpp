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
 * light, randomness, and nearby play -- offered to an app loaded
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
 *   - No name reaches an app: no player's, no peer's label, and not the
 *     characters a console is known by on the air. A console nearby is a seat
 *     (CardSeats.h); the console draws what it is called. The one channel an
 *     app has to the air is a move, and twelve free bits a move are enough to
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

#include "hal/Sound.h"
#include "wasm/CardCalls.h"
#include "wasm/CardDoor.h"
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
constexpr int32_t TABLE_SLOT = BLOB_SLOTS;     // for CardSaves::Slots, after a game's own

/* A host function's work, run on the console's stack (WasmStack::onConsole)
 * with its arguments here, because flash and the radio can want more stack
 * than the interpreter leaves. One call at a time: the interpreter waits. */
struct Pending {
    char file[40];
    void* ptr;
    int32_t a, b, c, d, e;
    int32_t result;
    CardDoor::Seat seat;
    CardDoor::Turn turn;
} p;

/* The place a game lends is the call's alone: forgotten as it returns. */
struct Lent {
    explicit Lent(void* place) { p.ptr = place; }
    ~Lent() { p.ptr = nullptr; }
    Lent(const Lent&) = delete;
};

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

/* Which console the saved game is with, from in front of it. */
int32_t fromFile(uint8_t* to, uint32_t most, uint32_t from) { return WasmFiles::saveRead(appName, p.file, to, most, from); }
void headFromCard() { run.slots.loaded(TABLE_SLOT, run.seats.look(fromFile)); }

/* Reads p.file, slot p.b, into p.ptr, p.a bytes, zeroes after what was there. */
void cardLoad() {
    uint8_t* const to = static_cast<uint8_t*>(p.ptr);
    const uint32_t most = static_cast<uint32_t>(p.a);
    const int32_t got = p.b == TABLE_SLOT ? run.seats.load(to, most, fromFile) : fromFile(to, most, 0);
    run.slots.loaded(static_cast<uint8_t>(p.b), got);
    const int32_t have = got > 0 ? got : 0;
    if (have < p.a) memset(static_cast<uint8_t*>(p.ptr) + have, 0, static_cast<size_t>(p.a - have));
}

/* Not over a file that is there and could not be read: the game was told it
 * is empty, so what it saves knows nothing of what is in it. */
bool putOnCard(const uint8_t* head, uint32_t headLen) {
    return run.slots.mayWrite(static_cast<uint8_t>(p.b)) &&
           WasmFiles::saveWrite(appName, p.file, static_cast<const uint8_t*>(p.ptr), static_cast<uint32_t>(p.a), head, headLen);
}

void cardSave() {
    if (p.b == TABLE_SLOT) run.seats.save(p.c, putOnCard);
    else putOnCard(nullptr, 0);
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

/* An app's view of a seat: wasm/braino.h's braino_seat, 8 bytes. */
struct GuestSeat {
    uint32_t silentMs;
    uint8_t seat, session, flags, pad;
};
static_assert(sizeof(GuestSeat) == 8, "braino_seat is 8 bytes in wasm/braino.h");

struct GuestTurn {
    uint8_t session, ply, from, to, ack, ended, pad[2];
};
static_assert(sizeof(GuestTurn) == 8, "braino_turn is 8 bytes in wasm/braino.h");

void toGuest(Guest& game, const CardDoor::Seat& s, int32_t seat, uint32_t out) {
    /* An invitation to this game, shown: its number may be used by it. One to
     * another game is shown as well, and its number is not. */
    if ((s.flags & 3) == 3) run.seats.shown(seat, s.session);
    const bool crossed = (s.flags & 3) == 3 && run.seats.giveWay(seat, CardDoor::selfId());
    const GuestSeat g = {s.silentMs, static_cast<uint8_t>(seat), s.session,
                         static_cast<uint8_t>(s.flags | (crossed ? 128 : 0)), 0};
    game.write(out, &g, sizeof(g));
}

void toGuest(Guest& game, const CardDoor::Turn& t, uint32_t out) {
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

/* Looks round the room, gives each console in it its seat, and answers how
 * many there are; p.seat is the one in seat p.a, if p.result. */
void lookRound() {
    const uint8_t n = CardDoor::seatCount();
    const int32_t wanted = p.a;
    CardDoor::Seat s;
    p.result = 0;
    p.b = 0;
    run.seats.look();
    for (uint8_t pass = 0; pass < 2; ++pass) {
        for (uint8_t i = 0; i < n; ++i) {
            if (!CardDoor::seatAt(i, s)) continue;
            const int8_t had = run.seats.hear(s.id);
            const int8_t seat = pass == 0 ? had : run.seats.sit(s.id);
            if (seat < 0 || pass == 0) continue;
            ++p.b;
            if (seat == wanted) {
                p.seat = s;
                p.result = 1;
            }
        }
    }
}

/* One seat the service names, for the game. */
int32_t seated(Guest& g, uint32_t out) {
    const int8_t seat = p.result ? run.seats.sit(p.seat.id, true) : CardSeats::NOBODY;
    if (seat < 0) return 0;
    toGuest(g, p.seat, seat, out);
    return 1;
}

/* A move, an ending or an invitation that is to go out. The same one again is
 * nothing new on the air. */
bool mayGoOut(bool again) { return again || run.used.take(CardBudget::Move, millis()); }

void offTheAir() {
    run.air = Air::Nothing;
    run.seats.asked(CardSeats::NOBODY);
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
    const Lent lent(g.memory(dst, static_cast<uint32_t>(len)));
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
    const Lent lent(g.memory(dst, static_cast<uint32_t>(len)));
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
    const Lent lent(copy);
    p.a = len;
    cardWork([] { cardSave(); });
    return 0;
}

int32_t saveKept(Guest& g, char what, int32_t slot, uint32_t src, int32_t len) {
    if (len <= 0 || len > BLOB_MAX) return 0;
    p.b = slot;
    if (!cardFile(what)) return 0;
    uint8_t* const at = g.memory(src, static_cast<uint32_t>(len));
    if (!at) return saveCopied(g, src, len);
    const Lent lent(at);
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

/* The table's slot: a game across consoles belongs to the console, not
 * the player (CLAUDE.md, "A game across consoles belongs to the console"),
 * and is the one thing kept for Guest. One slot an app. */
CARD_CALL(table_load) {
    return loadKept(g, 'c', TABLE_SLOT, static_cast<uint32_t>(a[0]), a[1]);
}

/* With the seat of the console it is played against, which is written in
 * front of it: nobody's for a seat that is empty. */
CARD_CALL(table_save) {
    p.c = a[0];
    return saveKept(g, 'c', TABLE_SLOT, static_cast<uint32_t>(a[1]), a[2]);
}

CARD_CALL(table_clear) {
    /* An empty file is a cleared one: cardLoad() reads it as zeroes. */
    static const uint8_t none = 0;
    const Lent lent(const_cast<uint8_t*>(&none));
    p.a = 0;
    p.b = TABLE_SLOT;
    if (cardFile('c')) cardWork([] { if (putOnCard(nullptr, 0)) run.seats.forget(); });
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

/* ---- sound, light, chance --------------------------------------------- */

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
    if (!run.used.take(CardBudget::Cue, millis())) return 0;
    WasmStack::onConsole([] { CardDoor::sound(static_cast<uint8_t>(p.a)); });
    return 0;
}

CARD_CALL(light) {
    int32_t rgb = a[0];
    int32_t ms = a[1];
    /* A pulse, never a strobe a game holds on: two seconds at most. */
    if (ms <= 0 || !run.used.take(CardBudget::Light, millis())) return 0;
    p.a = rgb;
    p.b = ms > 2000 ? 2000 : ms;
    WasmStack::onConsole([] {
        CardDoor::light(static_cast<uint8_t>(p.a >> 16), static_cast<uint8_t>(p.a >> 8), static_cast<uint8_t>(p.a),
                        static_cast<uint16_t>(p.b));
    });
    return 0;
}

CARD_CALL(random) {
    int32_t below = a[0];
    return below > 0 ? static_cast<int32_t>(::random(below)) : 0;
}

/* ---- nearby play: the nearby service, by seat -------------------
 *
 * None is reached by a game whose listing does not say that it plays with
 * consoles nearby (CardCalls::make()). */

CARD_CALL(near_count) {
    p.a = CardSeats::NOBODY;
    WasmStack::onConsole([] { lookRound(); });
    return p.b;
}

/* 1 while the console in that seat is heard. */
CARD_CALL(near_seat) {
    if (a[0] < 0 || a[0] >= CardSeats::SEATS) return 0;
    p.a = a[0];
    WasmStack::onConsole([] { lookRound(); });
    if (p.result) toGuest(g, p.seat, a[0], static_cast<uint32_t>(a[1]));
    return p.result;
}

/* Writes what the console in a seat is called, near or not. */
CARD_CALL(near_label) {
    const char* id = run.seats.idOf(a[0]);
    if (id) write(CardDoor::nameOf(id), a[1], a[2], a[3], a[4], a[5]);
    return 0;
}

CARD_CALL(near_seed) {
    if (a[1] < 0 || a[1] > 63) return 0;
    return static_cast<int32_t>(CardSeats::seed(static_cast<uint8_t>(a[1]), run.seats.idOf(a[0]), CardDoor::selfId()));
}

/* The seat its saved game is with. */
CARD_CALL(near_table) { return run.seats.partner(); }

/* Returns -1 when the invitation could not go out, else 1 when this console
 * moves first -- the service tosses the coin, not the app. */
CARD_CALL(near_invite) {
    if (!run.seats.idOf(a[0]) || a[1] < 0 || a[1] > 63 || !mayGoOut(false)) return -1;
    p.a = a[0];
    p.b = a[1];
    WasmStack::onConsole([] {
        bool first = false;
        p.result = CardDoor::invite(run.seats.idOf(p.a), static_cast<uint8_t>(p.b), first) ? (first ? 1 : 0) : -1;
    });
    if (p.result >= 0) {
        offTheAir();
        run.air = Air::Invitation;
        run.seats.hold(a[0], a[1]);
        run.seats.asked(a[0]);
        run.seats.playing(a[0]);
    }
    return p.result;
}

CARD_CALL(near_invite_for_us) {
    WasmStack::onConsole([] { p.result = CardDoor::inviteForUs(p.seat) ? 1 : 0; });
    return seated(g, static_cast<uint32_t>(a[0]));
}

CARD_CALL(near_take_join) {
    WasmStack::onConsole([] { p.result = CardDoor::takeJoin(p.seat) ? 1 : 0; });
    return seated(g, static_cast<uint32_t>(a[0]));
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
    if (!run.seats.holdsNumber(session)) return 0;
    const uint32_t move = static_cast<uint32_t>(session | ply << 6 | from << 13 | to << 19) | static_cast<uint32_t>(ack) << 25;
    if (!mayGoOut(run.air == Air::Move && run.said == move)) return 0;
    p.a = session; p.b = ply; p.c = from; p.d = to; p.e = ack;
    WasmStack::onConsole([] {
        p.result = CardDoor::publish({static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b), static_cast<uint8_t>(p.c),
                                      static_cast<uint8_t>(p.d), static_cast<uint8_t>(p.e), false}) ? 1 : 0;
    });
    if (!p.result) return 0;      // Nearby or the beacon is off
    offTheAir();
    run.said = move;
    run.air = Air::Move;
    return 1;
}

CARD_CALL(near_end) {
    int32_t session = a[0];
    int32_t ply = a[1];
    int32_t ack = a[2];
    if (session < 0 || session > 63 || ply < 0 || ply > 127 || ack < 0 || ack > 127) {
        return g.stop("an ending out of range");
    }
    if (!run.seats.holdsNumber(session)) return 0;
    if (!mayGoOut(false)) return 0;
    p.a = session; p.b = ply; p.c = ack;
    WasmStack::onConsole([] {
        p.result = CardDoor::endTurn(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b), static_cast<uint8_t>(p.c)) ? 1 : 0;
    });
    if (!p.result) return 0;
    offTheAir();
    run.air = Air::Ending;
    return 1;
}

CARD_CALL(near_stop) {
    WasmStack::onConsole([] { CardDoor::stop(); });
    offTheAir();
    return 0;
}

CARD_CALL(near_stop_later) {
    WasmStack::onConsole([] { CardDoor::stopLater(); });
    offTheAir();
    return 0;
}

/* What another game's number was used for is not this game's to hear: the
 * service finds a move by console and number alone (CardSeats.h). */
CARD_CALL(near_turn_from) {
    if (!run.seats.holds(a[0], a[1])) return 0;
    run.seats.playing(a[0]);
    p.a = a[0];
    p.b = a[1];
    WasmStack::onConsole([] {
        p.result = CardDoor::turnFrom(run.seats.idOf(p.a), static_cast<uint8_t>(p.b), p.turn) ? 1 : 0;
    });
    if (p.result) toGuest(g, p.turn, static_cast<uint32_t>(a[2]));
    return p.result;
}

CARD_CALL(near_silent_ms) {
    p.a = a[0];
    if (!run.seats.idOf(a[0])) return -1;
    WasmStack::onConsole([] { p.result = static_cast<int32_t>(CardDoor::silentMs(run.seats.idOf(p.a))); });
    return p.result;
}

CARD_CALL(near_away_ms) {
    p.a = a[0];
    if (!run.seats.idOf(a[0])) return -1;
    WasmStack::onConsole([] { p.result = static_cast<int32_t>(CardDoor::awayMs(run.seats.idOf(p.a))); });
    return p.result;
}

CARD_CALL(near_fresh_session) {
    int32_t lowBits = a[0];
    int32_t lowBitCount = a[1];
    if (lowBitCount < 0 || lowBitCount > 5) return 0;
    p.a = lowBits;
    p.b = lowBitCount;
    WasmStack::onConsole([] {
        p.result = CardDoor::freshSession(static_cast<uint8_t>(p.a), static_cast<uint8_t>(p.b));
    });
    run.seats.drew(p.result);
    return p.result;
}

CARD_CALL(go_home) {
    /* Asked of the runtime between frames, never inside one: going home ends
     * this screen, which unloads the very runtime the call is in. */
    run.homePending = true;
    return 0;
}

void readBest() {
    if (cardFile('s')) bestFromCard();
}

void closeCalls() {
    if (run.air == Air::Ending) CardDoor::stopLater();       // it is still to be heard
    else if (run.air != Air::Nothing) CardDoor::stop();
    run.air = Air::Nothing;
    p = Pending();
}

void readTable() {
    if (run.cardKept && cardFile('c')) headFromCard();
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
