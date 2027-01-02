// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See WasmShelf.h. */

#if GUME_CARD_GAMES

#include "wasm/WasmShelf.h"

#include <Arduino.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal/Board.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"
#include "wasm/CardGame.h"
#include "wasm/CardGrant.h"
#include "wasm/WasmApp.h"

namespace {

Game& wasmInstance(GameInstances&) { return wasmApp(); }

constexpr uint8_t ORDER_MAX = APP_REGISTRY_COUNT + WasmShelf::MAX;

struct Shelf {
    AppMetadata meta[WasmShelf::MAX];
    AppDefinition def[WasmShelf::MAX];
    char title[WasmShelf::MAX][24];
    WasmFiles::Found file[WasmShelf::MAX];
    const AppDefinition* order[ORDER_MAX];
    bool clash[WasmShelf::MAX];
    /* CardGrant::settleShelf()'s answers for its file. */
    bool holds[WasmShelf::MAX];
    bool taken[WasmShelf::MAX];
    bool seenUngiven[WasmShelf::MAX];
    bool kept;         // and for the console: CardGrant::Settled
    uint8_t places;
    uint8_t count;
    uint8_t onCard;
};

/* On the heap, made once and kept for the life of the console: the boards'
 * static RAM has no room left for it (the link overflowed by its size), and
 * the heap gives it back to nobody, so it cannot fragment anything. The
 * first frame asks for it, after the first screen has opened, so what it
 * took is said not to be that screen's (Watchdog.h). */
Shelf* build() {
    const uint32_t before = ESP.getFreeHeap();
    Shelf* s = static_cast<Shelf*>(calloc(1, sizeof(Shelf)));
    const uint32_t after = ESP.getFreeHeap();
    if (before > after) Watchdog::heldOutsideScreens(static_cast<int32_t>(before - after));
    return s;
}

Shelf* made() {
    static Shelf* s = build();
    return s;
}

uint32_t seenChanges = 0;
uint32_t gen = 0;

/* "number_bugs" -> "Number bugs". */
void tidy(const char* name, char* out, size_t cap) {
    size_t n = 0;
    for (const char* p = name; *p && n + 1 < cap; ++p) {
        char c = (*p == '_' || *p == '-') ? ' ' : *p;
        if (n == 0) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
        out[n++] = c;
    }
    out[n] = 0;
}

/* Whether a card game would be taken for one of the console's own: by its
 * id, or by the key a player's list and a level are kept under. */
bool builtIn(const AppDefinition& card) {
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        if (strcmp(APP_REGISTRY[i].id(), card.id()) == 0) return true;
        if (APP_REGISTRY[i].visibilityKey().value == card.visibilityKey().value) return true;
    }
    return false;
}

/* The app's place in the shelf's array, listed just now or not; -1 for an
 * app that is no card game at all. An entry past `count` is one the shelf
 * held before a look that found fewer games: still a card game, and nobody's
 * to open but the administrator's (mayRun()).
 *
 * Asked of every app, the console's own included. Subtracting two pointers
 * is defined only inside one array, so `&app - s->def` for a game of the
 * registry let GCC hand back any number it liked -- once one that passed
 * the range check and crashed launch(). The addresses are compared as
 * numbers instead, which is defined whatever app is asked about. */
int placeOf(const AppDefinition& app) {
    Shelf* s = made();
    if (s == nullptr) return -1;
    const uintptr_t at = reinterpret_cast<uintptr_t>(&app);
    const uintptr_t first = reinterpret_cast<uintptr_t>(s->def);
    if (at < first) return -1;
    const uintptr_t off = at - first;
    if (off % sizeof(AppDefinition) != 0) return -1;
    const uintptr_t i = off / sizeof(AppDefinition);
    return i < WasmShelf::MAX ? static_cast<int>(i) : -1;
}

/* The same for a game the shelf holds now. */
int indexOf(const AppDefinition& app) {
    const int i = placeOf(app);
    return i < WasmShelf::count() ? i : -1;
}

}  // namespace

namespace WasmShelf {

bool sync() {
    const uint32_t now = WasmFiles::changes();
    Shelf* s = made();
    if (now == seenChanges || s == nullptr) return false;
    seenChanges = now;
    WasmFiles::Found found[MAX];
    const uint8_t n = WasmFiles::found(found, MAX);
    /* A game the shelf already held, with the same file, keeps the
     * runtime's answer for it; a new one, or a changed file, holds nothing
     * until the runtime has checked it. The runtime checks in the frame
     * that synced, but sync() may be called from elsewhere too (the PC
     * build's `@open`), and a game given and unchanged must not be refused
     * in between. */
    bool kept[MAX] = {};
    bool ungiven[MAX] = {};
    for (uint8_t i = 0; i < n; ++i) {
        for (uint8_t j = 0; j < s->count; ++j) {
            const WasmFiles::Found& was = s->file[j];
            if (strcmp(was.name, found[i].name) == 0 && was.hashed && found[i].hashed &&
                memcmp(was.hash, found[i].hash, sizeof(was.hash)) == 0) {
                kept[i] = s->holds[j];
                ungiven[i] = s->seenUngiven[j];
                break;
            }
        }
    }
    s->count = 0;
    s->onCard = 0;
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t k = s->count++;
        s->file[k] = found[i];
        if (found[i].title[0] != 0) {
            snprintf(s->title[k], sizeof(s->title[k]), "%s", found[i].title);
        } else {
            tidy(found[i].name, s->title[k], sizeof(s->title[k]));
        }
        /* A card game may not take the id of a game already here: its
         * level, its place in a player's list and its needs are all keyed
         * by id. */
        const bool card = found[i].place == 'S';
        if (card) ++s->onCard;
        const char* where = s->file[k].subtitle[0] != 0 ? s->file[k].subtitle
                            : card                      ? Lang::key("From the card.")
                                                        : Lang::key("Sent to this console.");
        s->meta[k] = AppMetadata{s->file[k].name, s->title[k], s->title[k], where, s->title[k], where,
                                 nullptr, LauncherIcon::Dice,
                                 0xFF,   // no launcher index: it is no game of the firmware's
                                 false,  // shown to nobody until the administrator says
                                 s->file[k].version};
        s->def[k] = AppDefinition{&s->meta[k], nullptr, nullptr, nullptr, false, false,
                                  LauncherIcon::Dice, APP_CAP_NONE, wasmInstance};
        s->clash[k] = builtIn(s->def[k]);
        s->holds[k] = kept[i];
        s->seenUngiven[k] = ungiven[i];
        s->taken[k] = false;
    }
    ++gen;
    return true;
}

uint32_t generation() { return gen; }
uint8_t count() { return made() ? made()->count : 0; }
const AppDefinition& at(uint8_t i) { return made()->def[i < made()->count ? i : 0]; }
uint8_t onCardCount() { return made() ? made()->onCard : 0; }
bool holds(const AppDefinition& app) { return indexOf(app) >= 0; }

const AppDefinition** orderBuffer(uint8_t cap) {
    Shelf* s = made();
    return (s != nullptr && cap <= ORDER_MAX) ? s->order : nullptr;
}

const char* fileOf(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 ? made()->file[i].name : "";
}

bool onCard(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 && made()->file[i].place == 'S';
}

uint8_t needsOf(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 ? made()->file[i].needs : 0;
}

const char* refusalOf(const AppDefinition& app, bool administrator) {
    const int i = indexOf(app);
    if (i < 0) return nullptr;
    if (made()->clash[i] || made()->taken[i]) return Lang::key("A game here already has its name");
    const CardGame::Verdict v = static_cast<CardGame::Verdict>(made()->file[i].verdict);
    if (v == CardGame::Verdict::BadSignature && !administrator) return CardSign::forPlayer();
    return v == CardGame::Verdict::Ok ? nullptr : CardGame::why(v);
}

bool nameTaken(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 && (made()->clash[i] || made()->taken[i]);
}

uint16_t memoryKbOf(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 ? made()->file[i].memoryKb : CardGame::MEMORY_DEFAULT_KB;
}

bool inFolder(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 && made()->file[i].folder;
}

bool runsWasm(const AppDefinition& app) {
    return placeOf(app) >= 0 || (app.metadata == nullptr && app.systemId != nullptr &&
                                 strcmp(app.systemId, "wasm") == 0);
}

const AppDefinition* forFile(const char* name) {
    Shelf* s = made();
    if (s == nullptr || name == nullptr || name[0] == 0) return nullptr;
    for (uint8_t i = 0; i < s->count; ++i) {
        if (strcmp(s->file[i].name, name) == 0) return &s->def[i];
    }
    return nullptr;
}

namespace {

CardGrant::Who whoIsPlaying(Board& board) {
    if (board.isAdminProfile(board.activeProfile())) return CardGrant::Who::Administrator;
    if (board.isGuest()) return CardGrant::Who::Guest;
    return CardGrant::Who::Player;
}

}  // namespace

bool givenTo(Board& board, const AppDefinition& entry) {
    const int i = indexOf(entry);
    const bool known = i >= 0;
    const CardGrant::Who who = whoIsPlaying(board);
    /* The tick is read only for a player who could have one, and counts
     * only while the file is the one the administrator gave. */
    const bool given = known && who == CardGrant::Who::Player && made()->holds[i] &&
                       board.gameVisible(entry.visibilityKey(), false);
    return CardGrant::mayPlay(who, known, given);
}

namespace {

/* What the board keeps, as CardGrant::readApprovals() asks for it. */
struct StoredApprovals {
    Board& board;
    bool has() const { return board.hasConsoleBlob(APPROVALS_KEY); }
    bool read(void* to, size_t bytes) const { return board.loadConsoleBlob(APPROVALS_KEY, to, bytes); }
};

}  // namespace

void loadApprovals(Board& board, CardGrant::Approvals& out) {
    StoredApprovals stored{board};
    CardGrant::readApprovals(stored, out);
}

bool storeApprovals(Board& board, const CardGrant::Approvals& approvals) {
    return board.saveConsoleBlob(APPROVALS_KEY, &approvals, sizeof(approvals));
}

namespace {

/* Its listing was taken and its file hashed. */
bool approvable(const Shelf& s, uint8_t i) {
    return s.file[i].hashed && !s.clash[i] &&
           s.file[i].verdict == static_cast<uint8_t>(CardGame::Verdict::Ok);
}

}  // namespace

uint8_t toSettle(CardGrant::Card* cards) {
    Shelf* s = made();
    if (s == nullptr) return 0;
    for (uint8_t i = 0; i < s->count; ++i) {
        cards[i] = CardGrant::Card{};
        cards[i].id = s->file[i].name;
        cards[i].hash = s->file[i].hashed ? s->file[i].hash : nullptr;
        cards[i].approvable = approvable(*s, i);
        cards[i].seenUngiven = s->seenUngiven[i];
    }
    return s->count;
}

Changed settled(const CardGrant::Card* cards, uint8_t n, const CardGrant::Settled& done) {
    Shelf* s = made();
    Changed changed = Changed::Nothing;
    if (s == nullptr) return changed;
    s->kept = done.kept;
    s->places = done.places;
    for (uint8_t i = 0; i < n && i < s->count; ++i) {
        if (s->taken[i] != cards[i].taken) changed = Changed::Rows;
        if (s->holds[i] != cards[i].holds && changed == Changed::Nothing) changed = Changed::Waiting;
        s->holds[i] = cards[i].holds;
        s->taken[i] = cards[i].taken;
        s->seenUngiven[i] = cards[i].seenUngiven;
    }
    return changed;
}

bool givable(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 && !made()->taken[i] && approvable(*made(), static_cast<uint8_t>(i));
}

uint8_t givableCount() {
    uint8_t n = 0;
    for (uint8_t i = 0; i < count(); ++i) {
        if (givable(at(i))) ++n;
    }
    return n;
}

const AppDefinition& givableAt(uint8_t i) {
    for (uint8_t k = 0; k < count(); ++k) {
        if (!givable(at(k))) continue;
        if (i == 0) return at(k);
        --i;
    }
    return at(0);
}

CardGrant::Room roomFor(const AppDefinition& app) {
    const int i = indexOf(app);
    return i < 0 ? CardGrant::Room::Yes : CardGrant::roomFor(made()->holds[i], made()->kept, made()->places);
}

CardSign::Mark markOf(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 ? static_cast<CardSign::Mark>(made()->file[i].mark) : CardSign::Mark::NotSigned;
}

namespace {

const uint8_t* hashAt(int i) {
    return i >= 0 && made()->file[i].hashed ? made()->file[i].hash : nullptr;
}

}  // namespace

Giving giving(const AppDefinition& app, const CardGrant::Told& told) {
    const int i = indexOf(app);
    if (i < 0) return Giving::Yes;
    return CardGrant::giving(roomFor(app), made()->holds[i], markOf(app) == CardSign::Mark::Braino,
                             told.yes(made()->file[i].name, hashAt(i)));
}

void askAbout(const AppDefinition& app, CardGrant::Told& told) {
    const int i = indexOf(app);
    told.ask(i >= 0 ? made()->file[i].name : nullptr, hashAt(i));
}

bool stillAbout(const AppDefinition& app, const CardGrant::Told& told) {
    const int i = indexOf(app);
    return i >= 0 && told.about(made()->file[i].name, hashAt(i));
}

const char* whyNoRoom(CardGrant::Room room) {
    static_assert(CardGrant::APPROVED_MAX == 32, "the words below say how many");
    return room == CardGrant::Room::Full ? "32 games from cards are given already; take one back first, with its card in"
                                         : "the console's storage has no room to keep its approval";
}

bool waiting(const AppDefinition& app) {
    const int i = indexOf(app);
    return i >= 0 && !made()->holds[i];
}

bool fileGiven(Board& board, const char* name, const uint8_t* hash) {
    if (whoIsPlaying(board) == CardGrant::Who::Administrator) return true;
    const AppDefinition* entry = forFile(name);
    if (entry == nullptr || hash == nullptr || !givenTo(board, *entry)) return false;
    const WasmFiles::Found& f = made()->file[indexOf(*entry)];
    return f.hashed && memcmp(f.hash, hash, sizeof(f.hash)) == 0;
}

bool mayRunFile(Board& board, const char* name) {
    const AppDefinition* entry = forFile(name);
    if (entry != nullptr) return givenTo(board, *entry);
    return CardGrant::mayPlay(whoIsPlaying(board), false, false);
}

bool mayRun(Board& board, const AppDefinition& app, const char* chosen) {
    if (!runsWasm(app)) return true;
    /* A place on the shelf: its own game, or none -- which givenTo() gives
     * to nobody but the administrator. */
    if (placeOf(app) >= 0) return givenTo(board, app);
    /* The console's own "wasm" entry: the game is the file chosen. */
    return mayRunFile(board, chosen);
}

}  // namespace WasmShelf

#endif  // GUME_CARD_GAMES
