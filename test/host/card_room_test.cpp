// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// A card game's calls, all of them, built against stand-ins for the console.
//
// That this links is the first thing it holds: a call reaches the panel, the
// game's own folder and src/wasm/CardDoor.h, and a call that needed anything
// else of the console -- a player's scores, a setting, the storage -- would
// not build here.
//
// Then, with a room of consoles nearby: no byte of what one is known by is
// ever in the game's memory; a game saved with one of them is carried on with
// the same one, heard or not; two that ask each other at once are told apart
// by exactly one "give way"; and whatever way a game leaves, its turn or its
// invitation comes off the air and the next game finds the room as new.
//
//   g++ -std=c++17 -O1 -Wall -Wextra -fsanitize=address,undefined -Isrc -Iinclude -Ihost -Ihost/shim -DGUME_BOARD_HEADER='"boards/host.h"' -DGUME_CARD_GAMES=1 test/host/card_room_test.cpp src/wasm/CardCalls.cpp src/wasm/WasmPlay.cpp src/wasm/WasmDraw.cpp -o /tmp/card_room && /tmp/card_room

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "ui/Lang.h"
#include "ui/Renderer.h"
#include "ui/Ui.h"
#include "wasm/CardCalls.h"
#include "wasm/CardDoor.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmRun.h"
#include "wasm/WasmStack.h"

static int checks = 0, failures = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; std::printf("FAILED line %d: %s\n", __LINE__, #cond); } } while (0)

/* ---- the console, as far as a call can see it -------------------------- */

static uint32_t clockMs = 1000;
uint32_t millis() { return clockMs; }
uint32_t micros() { return clockMs * 1000; }
long random(long below) { return below - 1; }

/* Everything that was written on the panel. */
static std::string drawn;
struct Panel : Ui::Renderer {
    int16_t width() override { return 320; }
    int16_t height() override { return 240; }
    void fillScreen(uint16_t) override {}
    void fillRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastHLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastVLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawPixel(int32_t, int32_t, uint16_t) override {}
    void drawCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void fillCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void setTextDatum(uint8_t) override {}
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    int16_t drawString(const char* text, int32_t, int32_t, uint8_t) override { drawn += text; return 8; }
    int16_t textWidth(const char* text, uint8_t) override { return static_cast<int16_t>(8 * strlen(text)); }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}
} panel;

uint16_t Ui::muted() { return 1; }
uint16_t Ui::panel() { return 2; }
uint16_t Ui::text() { return 3; }
uint8_t Ui::wrapLines(Ui::Renderer&, const char*, int16_t, uint8_t, char (*)[52], uint8_t) { return 0; }
const char* Lang::tr(const char* english) { return english; }
decltype(Lang::above(uint8_t{})) Lang::above(uint8_t) { return 0; }
decltype(Lang::lineHeight(uint8_t{})) Lang::lineHeight(uint8_t) { return 16; }

/* The card: the files in the one game's saves/. */
static std::map<std::string, std::vector<uint8_t>> card;
static enum { Takes, Refuses, TakesAndSaysNo } cardDoes = Takes;
int32_t WasmFiles::saveRead(const char*, const char* file, uint8_t* out, uint32_t cap, uint32_t from) {
    const auto it = card.find(file);
    if (it == card.end() || it->second.size() <= from) return 0;
    const uint32_t n = std::min<uint32_t>(cap, static_cast<uint32_t>(it->second.size()) - from);
    memcpy(out, it->second.data() + from, n);
    return static_cast<int32_t>(n);
}
bool WasmFiles::saveWrite(const char*, const char* file, const uint8_t* data, uint32_t len, const uint8_t* head, uint32_t headLen) {
    if (cardDoes == Refuses) return false;
    std::vector<uint8_t>& f = card[file];
    f.assign(head, head + headLen);
    f.insert(f.end(), data, data + len);
    return cardDoes == Takes;
}
int32_t WasmFiles::dataRead(const char*, uint8_t, uint32_t, uint8_t*, uint32_t) { return -1; }

void WasmStack::onConsole(void (*fn)()) { fn(); }

namespace WasmRun {
Container run;
const char* appName = "game";
void logLine(const char*, ...) {}
void cardWork(void (*fn)()) { fn(); }
}   // namespace WasmRun
using WasmRun::run;

/* The room: who is heard, and what this console has on the air. */
static std::string self;
static std::vector<CardDoor::Seat> room;
enum class Up { Nothing, Invitation, Move, Ending, EndingForAWhile };
static Up air = Up::Nothing;
static std::string asked;

namespace CardDoor {
void sound(uint8_t) {}
static std::vector<uint32_t> lit;
void light(uint8_t, uint8_t, uint8_t, uint16_t) { lit.push_back(clockMs); }
uint8_t seatCount() { return static_cast<uint8_t>(room.size()); }
bool seatAt(uint8_t i, Seat& out) {
    if (i >= room.size()) return false;
    out = room[i];
    return true;
}
bool invite(const char* id, uint8_t, bool& first) {
    asked = id;
    air = Up::Invitation;
    first = true;
    return true;
}
static bool firstAsking(Seat& out) {
    for (const Seat& s : room) {
        if (s.flags & 1) { out = s; return true; }
    }
    return false;
}
bool inviteForUs(Seat& out) { return firstAsking(out); }
bool takeJoin(Seat& out) { return firstAsking(out); }
static bool radio = true;      // Nearby and the beacon are on
static int sent = 0;
bool publish(const Turn&) { if (radio) { air = Up::Move; ++sent; } return radio; }
bool endTurn(uint8_t, uint8_t, uint8_t) { if (radio) air = Up::Ending; return radio; }
void stop() { air = Up::Nothing; }
void stopLater() { air = Up::EndingForAWhile; }
/* What each console has up: by who it is and a number, as the service has it. */
static std::map<std::pair<std::string, int>, Turn> said;
bool turnFrom(const char* id, uint8_t session, Turn& out) {
    const auto it = said.find({id, session});
    if (it == said.end()) return false;
    out = it->second;
    return true;
}
uint32_t silentMs(const char*) { return 7; }
uint32_t awayMs(const char*) { return 8; }
uint8_t freshSession(uint8_t, uint8_t) { return 9; }
const char* selfId() { return self.c_str(); }
const char* nameOf(const char* id) { return id; }
}   // namespace CardDoor

static CardDoor::Seat heard(const char* id, uint8_t flags = 0) {
    CardDoor::Seat s = {};
    memcpy(s.id, id, 4);
    s.silentMs = 100;
    s.session = 5;
    s.flags = flags;
    return s;
}

/* ---- a game ------------------------------------------------------------ */

struct Game : CardCalls::Guest {
    std::vector<uint8_t> mem = std::vector<uint8_t>(8192);
    bool holds(uint32_t at, uint32_t n) const override { return at <= mem.size() && n <= mem.size() - at; }
    uint8_t* memory(uint32_t at, uint32_t n) override { return holds(at, n) ? &mem[at] : nullptr; }
    bool read(uint32_t at, void* dst, uint32_t n) override {
        if (!holds(at, n)) return false;
        memcpy(dst, &mem[at], n);
        return true;
    }
    int32_t call(const char* name, std::vector<int32_t> a = {}) {
        a.resize(CardCalls::MOST_NUMBERS);
        for (size_t i = 0; i < CardCalls::COUNT; ++i) {
            if (strcmp(CardCalls::CALLS[i].name, name) == 0) return CardCalls::make(CardCalls::CALLS[i], *this, a.data(), run.nearby);
        }
        CHECK(!"a call of that name");
        return 0;
    }
    bool knows(const std::string& id) const {
        for (size_t i = 0; i + 2 <= mem.size(); ++i) {
            if (memcmp(&mem[i], id.data(), 2) == 0 || memcmp(&mem[i], id.data() + 2, 2) == 0) return true;
        }
        return false;
    }
};

/* As WasmApp opens and closes one. */
static void open(bool nearby = true) {
    clockMs += 100000;
    run.opened = run.ok = run.cardKept = true;
    run.nearby = nearby;
    run.player = 7;
    snprintf(run.device, sizeof(run.device), "R28T-00000000");
    run.gfx = &panel;
    run.aw = 320;
    run.ah = 210;
    run.openedMs = millis();
    WasmRun::readBest();
    WasmRun::readTable();
}
static void close() {
    WasmRun::closeCalls();
    WasmRun::writeBest();
    run = WasmRun::Container();
}

/* What "nobody" looks like to the game that opens next. */
static void asNew() {
    CHECK(!run.opened && !run.nearby && !run.homePending && run.player == 0 && run.device[0] == 0);
    CHECK(!run.touch.down && run.keys == 0 && run.air == WasmRun::Air::Nothing && run.gfx == nullptr);
    for (int s = 0; s < CardSeats::SEATS; ++s) CHECK(run.seats.idOf(s) == nullptr);
}

static const std::vector<std::string> PEERS = {"A7F3", "0B9E", "E4D8"};

static void everyCallAndNoCharacters() {
    self = "C1C6";
    room = {heard("A7F3"), heard("0B9E", 3), heard("E4D8", 8)};
    open();
    Game g;
    /* Every call there is, with places that are the game's and numbers a game
     * might give, looked at after each. */
    for (size_t i = 0; i < CardCalls::COUNT; ++i) {
        const CardCalls::Link& l = CardCalls::CALLS[i];
        for (int32_t seat = 0; seat < 4; ++seat) {
            int32_t a[CardCalls::MOST_NUMBERS] = {seat, 16, 16, 16, 2, 3, -1};
            CardCalls::make(l, g, a, run.nearby);
            clockMs += 400;
            for (const std::string& id : PEERS) {
                if (g.knows(id)) { CHECK(!"no characters in the game's memory"); std::printf("  after %s\n", l.name); return; }
            }
            CHECK(!g.knows(self));
        }
    }
    CHECK(!g.stopped());
    /* It can still show which is which: the console writes it. */
    drawn.clear();
    g.call("near_label", {1, 10, 10, 2, 0xFFFF, -1});
    CHECK(drawn == "0B9E");
    close();
    asNew();
}

static void carriedOnWithTheSame() {
    card.clear();
    room = {heard("A7F3"), heard("0B9E"), heard("E4D8")};
    open();
    Game g;
    CHECK(g.call("near_count") == 3 && g.call("near_table") == -1);
    memcpy(&g.mem[100], "the board", 9);
    g.call("table_save", {1, 100, 9});
    close();

    /* Another console is there first, and the one it was with is not. */
    room = {heard("F00D"), heard("E4D8")};
    open();
    Game h;
    const int32_t with = h.call("near_table");
    CHECK(with >= 0 && h.call("near_seat", {with, 200}) == 0);
    CHECK(h.call("near_count") == 2 && h.call("near_table") == with);
    CHECK(h.call("table_load", {300, 20}) == 20);
    CHECK(memcmp(&h.mem[300], "the board\0\0\0\0\0\0\0\0\0\0\0", 20) == 0);
    for (const char* id : {"0B9E", "F00D", "E4D8"}) CHECK(!h.knows(id));
    drawn.clear();
    h.call("near_label", {with, 0, 0, 2, 1, -1});
    CHECK(drawn == "0B9E");
    /* It comes back, to the same seat. */
    room.push_back(heard("0B9E"));
    CHECK(h.call("near_count") == 3 && h.call("near_seat", {with, 200}) == 1 && h.mem[204] == with);
    h.call("table_clear");
    close();
    open();
    CHECK(Game().call("near_table") == -1);
    close();
}

/* Two consoles each with an invitation up to the other. */
static void oneGivesWay() {
    int told = 0;
    const char* two[] = {"1A2B", "9C9C"};
    for (int i = 0; i < 2; ++i) {
        self = two[i];
        room = {heard(two[1 - i], 3)};
        open();
        Game g;
        g.call("near_count");
        g.call("near_seat", {0, 64});
        CHECK((g.mem[70] & 128) == 0);           // nobody has crossed anybody yet
        CHECK(g.call("near_invite", {0, 5}) >= 0);
        g.call("near_seat", {0, 64});
        if (g.mem[70] & 128) ++told;
        g.call("near_stop");
        g.call("near_seat", {0, 64});
        CHECK((g.mem[70] & 128) == 0);
        close();
    }
    CHECK(told == 1);
}

static void nothingLeftOnTheAir() {
    self = "C1C6";
    room = {heard("A7F3")};
    struct Case { const char* call; std::vector<int32_t> a; Up during, after; };
    const Case cases[] = {
        {"near_count", {}, Up::Nothing, Up::Nothing},
        {"near_invite", {0, 5}, Up::Invitation, Up::Nothing},
        {"near_publish", {9, 1, 2, 3, 0}, Up::Move, Up::Nothing},
        {"near_end", {9, 2, 1}, Up::Ending, Up::EndingForAWhile},
    };
    for (const Case& c : cases) {
        air = Up::Nothing;
        open();
        Game g;
        g.call("near_count");
        g.call("near_fresh_session");
        g.call(c.call, c.a);
        CHECK(air == c.during);
        close();
        CHECK(air == c.after);
        asNew();
    }
    /* What the game itself said to leave for a while is left for a while. */
    open();
    Game g;
    g.call("near_count");
    g.call("near_fresh_session");
    g.call("near_publish", {9, 1, 2, 3, 0});
    g.call("near_stop_later");
    close();
    CHECK(air == Up::EndingForAWhile);

    /* One that did not say it plays with consoles nearby sends nothing. */
    air = Up::Nothing;
    open(false);
    CHECK(g.call("near_invite", {0, 5}) == -1 && g.call("near_publish", {5, 1, 2, 3, 0}) == 0 && g.call("near_count") == 0);
    CHECK(air == Up::Nothing);
    close();
}

/* What counts against a game's moves, and what it is told. */
static void whatGoesOut() {
    self = "C1C6";
    room = {heard("A7F3")};
    open();
    Game g;
    g.call("near_count");
    g.call("near_fresh_session");
    CardDoor::sent = 0;
    /* The same move again, every frame for a minute, is one move. */
    for (int i = 0; i < 1000; ++i) CHECK(g.call("near_publish", {9, 0, 2, 3, 0}) == 1);
    for (int i = 1; i < 120; ++i) CHECK(g.call("near_publish", {9, i, 2, 3, 0}) == 1);
    const int sent = CardDoor::sent;
    CHECK(g.call("near_publish", {9, 120, 2, 3, 0}) == 0 && g.call("near_end", {9, 120, 0}) == 0 && g.call("near_invite", {0, 9}) < 0);
    CHECK(CardDoor::sent == sent && air == Up::Move);
    CHECK(g.call("near_publish", {9, 119, 2, 3, 0}) == 1);       // what is up stays up
    clockMs += 61000;
    CHECK(g.call("near_publish", {9, 120, 2, 3, 0}) == 1);
    close();

    /* With Nearby or the beacon off nothing is sent, and it is told so. */
    air = Up::Nothing;
    open();
    g.call("near_count");
    g.call("near_fresh_session");
    CardDoor::radio = false;
    CHECK(g.call("near_publish", {9, 1, 2, 3, 0}) == 0 && g.call("near_publish", {9, 1, 2, 3, 0}) == 0);
    CHECK(g.call("near_end", {9, 1, 0}) == 0 && run.air == WasmRun::Air::Nothing);
    CardDoor::radio = true;
    CHECK(g.call("near_publish", {9, 1, 2, 3, 0}) == 1);
    close();
    air = Up::Nothing;
}

/* A table saved on a card that refuses, whoever it was with before and
 * after: the game gets its own bytes and not a character of a console. */
static void refusedByTheCard() {
    self = "C1C6";
    room = {heard("BEEF"), heard("A7F3")};
    for (int before : {-1, 0, 1}) {
        for (int after : {-1, 0, 1}) {
            for (auto how : {Refuses, TakesAndSaysNo}) {
                card.clear();
                open();
                Game g;
                g.call("near_count");
                memcpy(&g.mem[100], "FIRST GAMEOTHER GAME", 20);
                g.call("table_save", {before, 100, 10});
                cardDoes = how;
                g.call("table_save", {after, 110, 10});
                g.call("table_load", {300, 20});
                CHECK(!memcmp(&g.mem[300], how == Refuses ? "FIRST GAME\0\0\0\0\0\0\0\0\0\0" : "OTHER GAME\0\0\0\0\0\0\0\0\0\0", 20));
                CHECK(g.call("near_table") == (how == Refuses ? before : after));
                /* Nor is it rid of one it could not clear. */
                if (how == Refuses) {
                    g.call("table_clear");
                    CHECK(g.call("near_table") == before);
                    g.call("table_load", {300, 20});
                    CHECK(!memcmp(&g.mem[300], "FIRST GAME", 10));
                }
                for (const char* id : {"BEEF", "A7F3"}) CHECK(!g.knows(id));
                close();
                cardDoes = Takes;
            }
        }
    }
    card.clear();
}

/* Its clock starts as it opens, and its light is never a strobe. */
static void clockAndLight() {
    open();
    Game g;
    CHECK(g.call("millis") == 0);
    clockMs += 1234;
    CHECK(g.call("millis") == 1234);
    CardDoor::lit.clear();
    for (int i = 0; i < 3000; ++i) {
        g.call("light", {0xFF0000, 50});
        ++clockMs;
    }
    CHECK(CardDoor::lit.size() >= 8);
    for (size_t i = 1; i < CardDoor::lit.size(); ++i) CHECK(CardDoor::lit[i] - CardDoor::lit[i - 1] >= 334);
    close();
    open();
    CHECK(g.call("millis") == 0);
    close();
}

/* Two consoles ask each other in the same moment, and the game played is the
 * one this console asked for: saved, closed and opened again it is carried on
 * under that number, and not under the one it was shown. Then the same with
 * this console giving way. */
static void crossedAndSaved() {
    const uint32_t out = 64;
    for (const bool ours : {true, false}) {
        self = ours ? "1A2B" : "9C9C";
        const char* them = ours ? "9C9C" : "1A2B";
        card.clear();
        CardDoor::said.clear();
        room = {heard(them)};
        open();
        Game g;
        g.call("near_count");
        CHECK(g.call("near_invite", {0, 30}) >= 0);
        /* Theirs is up too, and the game looks round while it waits. */
        room = {heard(them, 3)};
        for (int look = 0; look < 20; ++look) {
            CHECK(g.call("near_turn_from", {0, 30, out}) == 0);
            CHECK(g.call("near_seat", {0, 200}) == 1 && g.mem[205] == 5);
            CHECK(((g.mem[206] & 128) == 0) == ours);
        }
        const int number = ours ? 30 : 5;
        CardDoor::said[{them, number}] = {static_cast<uint8_t>(number), 0, 0, 0, 0, false};
        if (ours) CHECK(g.call("near_turn_from", {0, number, out}) == 1);
        else g.call("near_stop");
        CHECK(g.call("near_publish", {number, 0, 0, 0, 0}) == 1);
        memcpy(&g.mem[100], "the board", 9);
        g.call("table_save", {0, 100, 9});
        /* Invited by it again and again while they play, each time anew. */
        for (int n = 40; n < 60; ++n) {
            room[0].session = static_cast<uint8_t>(n);
            g.call("near_seat", {0, 200});
            clockMs += 1000;
        }
        CHECK(g.call("near_turn_from", {0, number, out}) == 1 && g.call("near_publish", {number, 1, 2, 3, 0}) == 1);
        g.call("near_seat", {0, 200});
        g.call("table_save", {0, 100, 9});
        close();

        room = {heard(them)};
        CardDoor::said[{them, number}] = {static_cast<uint8_t>(number), 2, 8, 9, 1, false};
        open();
        Game h;
        const int32_t with = h.call("near_table");
        CHECK(with >= 0 && h.call("table_load", {300, 20}) == 20 && !memcmp(&h.mem[300], "the board", 9));
        CHECK(h.call("near_turn_from", {with, number, out}) == 1 && h.mem[out + 1] == 2);
        CHECK(h.call("near_publish", {number, 3, 1, 2, 2}) == 1 && h.call("near_end", {number, 4, 2}) == 1);
        CHECK(h.call("near_turn_from", {with, 59, out}) == 0);
        close();
    }
    card.clear();
}

/* A game hears what was said in its own games and no other's. */
static void itsOwnGamesOnly() {
    self = "C1C6";
    card.clear();
    CardDoor::said.clear();
    room = {heard("A7F3"), heard("0B9E")};
    using CardDoor::said;
    const uint32_t out = 64;

    /* One game plays console A7F3 under 30, saves and is closed. */
    open();
    Game a;
    a.call("near_count");
    CHECK(a.call("near_invite", {0, 30}) >= 0);
    said[{"A7F3", 30}] = {30, 3, 4, 5, 2, false};
    said[{"0B9E", 30}] = {30, 1, 1, 1, 1, false};
    CHECK(a.call("near_turn_from", {0, 30, out}) == 1 && a.mem[out + 1] == 3);
    CHECK(a.call("near_turn_from", {1, 30, out}) == 0);          // not with another console
    CHECK(a.call("near_publish", {30, 4, 1, 2, 3}) == 1);
    a.call("table_save", {0, 100, 9});
    const auto kept = card;
    close();

    /* Another is opened, and that console still has its move up. */
    card.clear();
    open();
    Game b;
    b.call("near_count");
    for (int n = 0; n < 64; ++n) {
        for (int seat = 0; seat < 8; ++seat) CHECK(b.call("near_turn_from", {seat, n, out}) == 0);
        air = Up::Nothing;
        CHECK(b.call("near_publish", {n, 4, 1, 2, 3}) == 0 && b.call("near_end", {n, 4, 3}) == 0 && air == Up::Nothing);
    }
    CHECK(b.call("near_fresh_session") == 9 && b.call("near_invite", {0, 9}) >= 0);
    CHECK(b.call("near_turn_from", {0, 9, out}) == 0);
    said[{"A7F3", 9}] = {9, 1, 6, 7, 0, false};
    CHECK(b.call("near_turn_from", {0, 9, out}) == 1 && b.mem[out + 2] == 6);
    CHECK(b.call("near_turn_from", {0, 30, out}) == 0 && b.call("near_end", {30, 4, 3}) == 0);
    close();

    /* The first again: the goodbye said meanwhile arrives. */
    said[{"A7F3", 30}] = {30, 5, 63, 63, 4, true};
    card = kept;
    open();
    Game c;
    const int32_t with = c.call("near_table");
    CHECK(c.call("near_turn_from", {with, 30, out}) == 1 && c.mem[out + 5] == 1);
    CHECK(c.call("near_turn_from", {with, 9, out}) == 0);
    close();

    /* Asked by another console: shown in its seat, or by either question. */
    room = {heard("0B9E", 3)};
    for (const char* how : {"near_seat", "near_invite_for_us", "near_take_join"}) {
        card.clear();
        said[{"0B9E", 5}] = {5, 0, 0, 0, 0, false};
        open();
        Game d;
        d.call("near_count");
        CHECK(d.call("near_turn_from", {0, 5, out}) == 0);
        if (!strcmp(how, "near_seat")) d.call(how, {0, 200});
        else d.call(how, {200});
        CHECK(d.call("near_turn_from", {0, 5, out}) == 1 && d.call("near_publish", {5, 0, 0, 0, 0}) == 1);
        close();
    }
    /* An invitation to another game is not this one's. */
    room = {heard("0B9E", 1)};
    open();
    Game e;
    e.call("near_count");
    for (const char* how : {"near_seat", "near_invite_for_us"}) {
        if (!strcmp(how, "near_seat")) e.call(how, {0, 200});
        else e.call(how, {200});
        CHECK(e.call("near_turn_from", {0, 5, out}) == 0 && e.call("near_publish", {5, 0, 0, 0, 0}) == 0);
    }
    close();
    said.clear();
    card.clear();
}

int main() {
    whatGoesOut();
    refusedByTheCard();
    clockAndLight();
    itsOwnGamesOnly();
    crossedAndSaved();
    everyCallAndNoCharacters();
    carriedOnWithTheSame();
    oneGivesWay();
    nothingLeftOnTheAir();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
