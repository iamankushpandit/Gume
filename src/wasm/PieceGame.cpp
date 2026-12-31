// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES && GUME_GAME_PIECES

#include "wasm/PieceGame.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <mbedtls/sha256.h>
#include <stdio.h>
#include <string.h>

#include "hal/Watchdog.h"
#include "vm/GameFile.h"
#include "vm/Rv32.h"
#include "vm/Window.h"
#include "wasm/CardCalls.h"
#include "wasm/CardGame.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmGuard.h"
#include "wasm/WasmRun.h"
#include "wasm/WasmStack.h"

namespace PieceGame {

const char* const NO_ROOM = Vm::noRoom();
const char* const TOO_LONG = Vm::Rv32::TOO_LONG;
const char* const NOT_THERE = Vm::Rv32::NOT_THERE;

namespace {

WasmGuard::WaitedClock clock_;   // the call's that is running

struct Lent : Vm::Env {
    void* take(size_t bytes) override { return WasmRun::takeMemory(bytes); }
    void give(void* p) override { WasmRun::giveMemory(p); }
    uint32_t micros() override { return clock_.at(::micros()); }
    /* A call is three seconds and the waiting it may do five, inside the
     * console's own twelve, so there is nothing to feed. */
    bool keepGoing() override { return true; }
} lent;

struct OnCard : Vm::PieceSource {
    char name[32] = "";
    bool read(uint32_t at, uint8_t* dst, uint32_t bytes) override { return WasmFiles::pieceRead(name, at, dst, bytes); }
} card;

struct Sha : Vm::Hasher {
    mbedtls_sha256_context c;
    bool ok;
    Sha() { mbedtls_sha256_init(&c); ok = mbedtls_sha256_starts_ret(&c, 0) == 0; }
    ~Sha() { mbedtls_sha256_free(&c); }
    void more(const uint8_t* bytes, uint32_t n) override { ok = ok && mbedtls_sha256_update_ret(&c, bytes, n) == 0; }
};

/* The game's memory, as the console's calls are given it. */
class InPieces : public CardCalls::Guest {
public:
    InPieces(Vm::Rv32& cpu, uint8_t* mem, uint32_t size) : cpu_(cpu), mem_(mem), size_(size) {}
    uint8_t* memory(uint32_t at, uint32_t n) override {
        const uint32_t in = at - Vm::MEMORY_AT;
        return in <= size_ && n <= size_ - in ? mem_ + in : nullptr;
    }
    bool read(uint32_t at, void* dst, uint32_t n) override { return cpu_.read(at, dst, n); }

private:
    Vm::Rv32& cpu_;
    uint8_t* mem_;
    uint32_t size_;
};

Vm::GameFile file;
Vm::Pages pages;
Vm::Rv32 cpu;
uint8_t* memory = nullptr;

struct Console : Vm::Calls {
    int32_t call(uint32_t number, const int32_t args[7], Vm::Rv32& game) override {
        if (number >= CardCalls::COUNT) {
            game.stop("it asked for something this Braino has not");
            return 0;
        }
        InPieces guest(game, memory, file.room().memory);
        const int32_t said = CardCalls::CALLS[number].fn(guest, args);
        if (guest.stopped()) game.stop(guest.stopped());
        return said;
    }
} console;

const char* words(Vm::GameFile::Is is) {
    using Is = Vm::GameFile::Is;
    switch (is) {
        case Is::Good: return nullptr;
        case Is::NotAGame: return "its file is not a game";
        case Is::Newer: return CardGame::why(CardGame::Verdict::NewerApi);
        case Is::Damaged: return "its file is damaged";
        case Is::Unread: return "could not read the file";
        case Is::NoMemory: return NO_ROOM;
        case Is::Stopped: break;
    }
    return "it was stopped";
}

uint32_t callAt = 0;
int32_t callNumber = 0;

/* Through WasmStack::run() like a call of any card game, though it has taken
 * no stack for one: that is where a platform's last resort against a call
 * that never ends begins and is called off (HostWasmStack.cpp). */
const char* run(uint32_t at, int32_t number) {
    callAt = at;
    callNumber = number;
    clock_.begin();
    WasmStack::run([] { cpu.run(callAt, callNumber); });
    clock_.begin();
    return cpu.why();
}

}  // namespace

const char* open(const char* name, uint8_t (&hash)[CardGrant::HASH_BYTES]) {
    close();
    snprintf(card.name, sizeof(card.name), "%s", name);
    const int32_t size = WasmFiles::size(name);
    if (size <= 0 || static_cast<uint32_t>(size) > WasmFiles::PIECES_MAX) return "its file is not a game";
    static_assert(WasmFiles::PIECES_MAX == Vm::GameFile::FILE_MAX, "what is hashed is what is played");
    const uint32_t t0 = millis();
    Sha sha;
    Vm::GameFile::Is is;
    {
        Watchdog::Pause slow;   // four megabytes from a slow card
        is = file.open(card, static_cast<uint32_t>(size), CardGame::API, lent, &sha);
    }
    if (is != Vm::GameFile::Is::Good) return words(is);
    if (!sha.ok || mbedtls_sha256_finish_ret(&sha.c, hash) != 0) {
        close();
        return "could not check the file";
    }
    WasmRun::logLine("game.rv: %ld B, %u of program, %u pictures, read and checked in %lu ms", static_cast<long>(size),
                     static_cast<unsigned>(file.head().program), static_cast<unsigned>(file.head().count),
                     static_cast<unsigned long>(millis() - t0));
    return nullptr;
}

const char* start() {
    const Vm::Room room = file.room();
    const uint32_t free = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    uint32_t window = Vm::windowFor(free, heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), room);
    memory = window ? static_cast<uint8_t*>(lent.take(room.memory)) : nullptr;
    constexpr uint32_t AT_ONCE = 4;
    while (memory && window && !pages.begin(room.program, file.sums(), window, AT_ONCE, card, lent)) window = Vm::windowAfter(window);
    if (!memory || !window) {
        WasmRun::logLine("no room: %u B of memory and %u of program, %u free", static_cast<unsigned>(room.memory),
                         static_cast<unsigned>(room.program), static_cast<unsigned>(free));
        return NO_ROOM;
    }
    if (!file.firstValues(memory)) return "could not read the file";
    cpu.begin(pages, memory, room.memory, console, lent);
    WasmRun::logLine("window %u B in %u pieces, memory %u B, %u free before", static_cast<unsigned>(window),
                     static_cast<unsigned>(pages.frames()), static_cast<unsigned>(room.memory), static_cast<unsigned>(free));
    return nullptr;
}

const char* init() { return file.head().init ? run(file.head().init, 0) : nullptr; }
const char* frame(int32_t now) { return run(file.head().frame, now); }
const char* redraw() { return run(file.head().redraw, 0); }
bool hasRedraw() { return file.head().redraw != 0; }

bool isOpen() { return file.isOpen(); }

void close() {
    if (!isOpen()) return;
    if (pages.bytes()) {
        const Vm::Pages::Counters& c = pages.counters();
        WasmRun::logLine("window: %lu reads for %lu pieces, %lu right the second time, %lu never",
                         static_cast<unsigned long>(c.misses), static_cast<unsigned long>(c.pieces),
                         static_cast<unsigned long>(c.again), static_cast<unsigned long>(c.failed));
    }
    pages.end();
    if (memory) lent.give(memory);
    memory = nullptr;
    file.close();
}

Vm::Album* album() { return isOpen() ? &file : nullptr; }

void waited(uint32_t us) { clock_.waited(us); }

}  // namespace PieceGame

#endif  // GUME_CARD_GAMES && GUME_GAME_PIECES
