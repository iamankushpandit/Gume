// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of who may play a game from a card (src/wasm/CardGrant.h):
// the administrator always, Guest never, any other player only a game the
// administrator gave them. And which folders a look at the card may open at
// all: every one while the administrator plays, otherwise only those whose
// game the administrator gave to some player and approved, by its whole name:
// a folder named to share a given game's 14-bit key is another game. And
// which file an approval covers: the id and the SHA-256 of game.wasm, a
// changed file being a new game, and approvals from before that keeping their
// players' games until the administrator's next look. And that no file is
// ever approved but the one the administrator ticked, with the power cut after
// every single write of giving and of taking back.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/card_grant_test.cpp -o /tmp/card_grant && /tmp/card_grant

#include <cctype>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "wasm/CardGrant.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using CardGrant::Act;
using CardGrant::Approvals;
using CardGrant::ApprovalsByKey;
using CardGrant::Card;
using CardGrant::Given;
using CardGrant::mayPlay;
using CardGrant::mayRead;
using CardGrant::Readable;
using CardGrant::Seal;
using CardGrant::Who;
using GameVisibility::keyOf;

/* A console as settleShelf() sees it: what is in its storage (two players'
 * lists and the approvals), what a power cut loses (what it saw on the shelf),
 * and a card. `writes` counts every write; past `stopAfter` the power is off
 * and nothing more is written. */
struct Console {
    GameVisibility::Table lists[2];
    Approvals approvals;
    bool stored = false;
    int writes = 0;
    int stopAfter = 1 << 30;
    bool failLists = false;         // the storage is full: a list's write does nothing

    struct File {
        std::string id;
        uint8_t hash[CardGrant::HASH_BYTES];
        bool approvable;
        bool seenUngiven;
        Card answer;
    };
    std::vector<File> shelf;

    bool on() { return ++writes <= stopAfter; }

    /* What settleShelf() asks of a console. */
    void given(Given& out) {
        const uint16_t own[] = {keyOf("math")};
        for (const auto& list : lists) out.giveFrom(list, own, 1);
    }
    void load(Approvals& out) {
        out = Approvals{};
        if (stored) out = approvals;
    }
    void takeBack(uint16_t key) {
        for (auto& list : lists) {
            if (list.shown(key, false) && !failLists && on()) list.set(key, false);
        }
    }
    void store(const Approvals& a) {
        if (on()) approvals = a, stored = true;
    }

    /* A look: the files on the card now. One the shelf already held, the
     * same file, keeps what was seen of it (WasmShelf::sync()). */
    void card(std::initializer_list<File> files) {
        std::vector<File> now(files);
        for (File& f : now) {
            f.seenUngiven = false;
            for (const File& was : shelf) {
                if (was.id == f.id && std::memcmp(was.hash, f.hash, sizeof(f.hash)) == 0) {
                    f.seenUngiven = was.seenUngiven;
                }
            }
        }
        shelf = now;
    }
    CardGrant::Settled settle(Who who) {
        std::vector<Card> cards(shelf.size());
        for (size_t i = 0; i < shelf.size(); ++i) {
            cards[i].id = shelf[i].id.c_str();
            cards[i].hash = shelf[i].hash;
            cards[i].approvable = shelf[i].approvable;
            cards[i].seenUngiven = shelf[i].seenUngiven;
        }
        Approvals working;
        const CardGrant::Settled done =
            CardGrant::settleShelf(who, cards.data(), static_cast<uint8_t>(cards.size()), working, *this);
        for (size_t i = 0; i < shelf.size(); ++i) {
            shelf[i].answer = cards[i];
            shelf[i].seenUngiven = cards[i].seenUngiven;
        }
        return done;
    }
    void tick(int player, const char* id, bool shown) {
        if (on()) lists[player].set(keyOf(id), shown);
    }
    bool ticked(const char* id) const {
        return lists[0].shown(keyOf(id), false) || lists[1].shown(keyOf(id), false);
    }
    const Card& answer(const char* id) const {
        for (const File& f : shelf) {
            if (f.id == id) return f.answer;
        }
        static const Card none;
        return none;
    }
    /* The power goes and comes back: only what was written is left. */
    void restart() {
        shelf.clear();
        writes = 0;
        stopAfter = 1 << 30;
        failLists = false;
    }
};

static Console::File file(const char* id, const uint8_t* hash, bool approvable = true) {
    Console::File f{id, {}, approvable, false, Card{}};
    std::memcpy(f.hash, hash, sizeof(f.hash));
    return f;
}

/* Everyday giving, with a second file and a second name to be wrong about. */
static void settlesTheShelf(const uint8_t* first, const uint8_t* second, const std::string& twin) {
    {
        Console c;
        c.card({file("tap_square", first), file("star_hop", second)});
        c.settle(Who::Administrator);
        CHECK(!c.answer("tap_square").holds);
        c.tick(0, "tap_square", true);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").act == Act::Pin && c.answer("tap_square").holds);
        CHECK(!c.answer("star_hop").holds);
        /* A second player is given the same file: nothing new to approve. */
        c.tick(1, "tap_square", true);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").act == Act::Nothing && c.answer("tap_square").holds);

        /* While a player plays, its file changes: not theirs, and nothing is
         * written. The administrator's next look takes it back from both. */
        c.card({file("tap_square", second)});
        const int before = c.writes;
        c.settle(Who::Player);
        CHECK(!c.answer("tap_square").holds && c.writes == before && c.ticked("tap_square"));
        CHECK(c.settle(Who::Administrator).tookBack);
        CHECK(c.answer("tap_square").seal == Seal::Changed);
        CHECK(!c.ticked("tap_square") && !c.answer("tap_square").holds);
        /* And given again it is approved with the file it has now, at the
         * first tick, with nothing in between: the runtime settles the shelf
         * only when something moved, so taking back has to leave the game as
         * one seen given to nobody. */
        c.tick(1, "tap_square", true);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").act == Act::Pin && c.ticked("tap_square"));
        c.settle(Who::Player);
        CHECK(c.answer("tap_square").holds);
        /* Unticked everywhere, and ticked again: as good as new. */
        c.tick(1, "tap_square", false);
        c.settle(Who::Administrator);
        CHECK(!c.answer("tap_square").holds);
        c.tick(0, "tap_square", true);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").holds);
    }
    {
        /* A game the console refuses, ticked by an older version or by hand:
         * taken back, so that its listing put right gives it to nobody. */
        Console c;
        c.stored = true;
        c.approvals.format = Approvals::FORMAT;
        c.tick(0, "tap_square", true);
        c.card({file("tap_square", first, false)});
        c.settle(Who::Administrator);
        CHECK(!c.ticked("tap_square"));
        c.card({file("tap_square", second)});
        c.settle(Who::Administrator);
        CHECK(!c.answer("tap_square").holds && !c.ticked("tap_square"));
    }
    {
        /* A folder named to share a given game's key, first on the card or
         * last, with the game beside it or alone: never its player's, never
         * in the game's place, and the game is not taken back. */
        for (int order = 0; order < 3; ++order) {
            Console c;
            c.card({file("tap_square", first)});
            c.settle(Who::Administrator);
            c.tick(0, "tap_square", true);
            c.settle(Who::Administrator);
            if (order == 0) c.card({file(twin.c_str(), second), file("tap_square", first)});
            if (order == 1) c.card({file("tap_square", first), file(twin.c_str(), second)});
            if (order == 2) c.card({file(twin.c_str(), second)});
            for (Who who : {Who::Player, Who::Administrator, Who::Guest, Who::Administrator}) {
                c.settle(who);
                CHECK(c.answer(twin.c_str()).taken && !c.answer(twin.c_str()).holds);
                CHECK(order == 2 || (c.answer("tap_square").holds && !c.answer("tap_square").taken));
                CHECK(c.ticked("tap_square"));
            }
        }
        /* An approval that kept no name is its file's, whichever comes first,
         * and takes the name in the administrator's session. */
        for (int order = 0; order < 2; ++order) {
            Console c;
            ApprovalsByKey was;
            was.format = ApprovalsByKey::FORMAT;
            was.entries[0].key = static_cast<uint16_t>(keyOf("tap_square") | ApprovalsByKey::PINNED);
            std::memcpy(was.entries[0].hash, first, CardGrant::HASH_BYTES);
            c.approvals.takeOver(was);
            c.stored = true;
            c.tick(0, "tap_square", true);
            if (order == 0) c.card({file(twin.c_str(), second), file("tap_square", first)});
            if (order == 1) c.card({file("tap_square", first), file(twin.c_str(), second)});
            for (Who who : {Who::Player, Who::Administrator, Who::Player}) {
                c.settle(who);
                CHECK(c.answer("tap_square").holds && c.answer(twin.c_str()).taken);
                CHECK(c.ticked("tap_square"));
            }
            CHECK(c.approvals.nameFor(keyOf("tap_square")) != nullptr);
        }
        /* With neither given, one of the two has the name and is the only one
         * that can be: the first that may be approved. */
        Console c;
        c.card({file(twin.c_str(), second, false), file("tap_square", first)});
        c.settle(Who::Administrator);
        CHECK(c.answer(twin.c_str()).taken && !c.answer("tap_square").taken);
        c.card({file(twin.c_str(), second), file("tap_square", first)});
        c.settle(Who::Administrator);
        CHECK(!c.answer(twin.c_str()).taken && c.answer("tap_square").taken);
        c.tick(0, twin.c_str(), true);
        c.settle(Who::Administrator);
        CHECK(c.answer(twin.c_str()).holds && !c.answer("tap_square").holds);
    }
    {
        /* No room for another approval: the tick is taken back and says why,
         * whichever player's list it is in, and no other game goes. */
        for (int player = 0; player < 2; ++player) {
            Console c;
            c.stored = true;
            c.approvals.format = Approvals::FORMAT;
            std::vector<std::string> given;
            for (int i = 0; i < Approvals::MAX; ++i) {
                given.push_back("game_" + std::to_string(i));
                CHECK(c.approvals.pin(given[i].c_str(), first));
                c.tick(i % 2, given[i].c_str(), true);
            }
            c.card({file("one_more", first)});
            c.settle(Who::Administrator);
            c.tick(player, "one_more", true);
            c.settle(Who::Administrator);
            CHECK(c.answer("one_more").noRoom && !c.answer("one_more").holds);
            CHECK(!c.ticked("one_more"));
            for (const std::string& id : given) {
                CHECK(c.ticked(id.c_str()) && c.approvals.seal(id.c_str(), first) == Seal::Same);
            }
            c.tick(0, "game_0", false);                // one taken back makes room
            c.settle(Who::Administrator);
            c.tick(player, "one_more", true);
            c.settle(Who::Administrator);
            CHECK(c.answer("one_more").holds && c.ticked("one_more"));
        }
    }
    {
        /* The storage is full and a list keeps its tick: the changed file is
         * still not approved, however often it is settled. */
        Console c;
        c.card({file("tap_square", first)});
        c.settle(Who::Administrator);
        c.tick(0, "tap_square", true);
        c.settle(Who::Administrator);
        c.card({file("tap_square", second)});
        c.failLists = true;
        for (int i = 0; i < 4; ++i) {
            c.settle(Who::Administrator);
            CHECK(!c.answer("tap_square").holds);
        }
    }
}

/* THE POWER CUT. A game is given to two players, its file changes, it is taken
 * back; the power goes after the n-th write, for every n, and the card is
 * swapped while it is off. Whatever was left half done, the file put in is
 * never approved, nor a player's, until the administrator ticks it again --
 * and then it is, at once. */
static void survivesAPowerCut(const uint8_t* first, const uint8_t* second) {
    uint8_t third[CardGrant::HASH_BYTES];
    std::memcpy(third, first, sizeof(third));
    third[0] ^= 0x80;
    int cuts = 0;
    for (int stop = 0; stop < 40; ++stop) {
        Console c;
        c.card({file("tap_square", first)});
        c.settle(Who::Administrator);             // stores an empty table: this console has approvals
        c.writes = 0;
        c.stopAfter = stop;
        c.tick(0, "tap_square", true);
        c.settle(Who::Administrator);
        c.tick(1, "tap_square", true);
        c.settle(Who::Administrator);
        c.card({file("tap_square", second)});
        c.settle(Who::Administrator);             // taken back from both
        c.tick(1, "tap_square", true);
        c.settle(Who::Administrator);             // and the new file given
        const bool cut = c.writes > stop;
        cuts += cut;

        c.restart();
        c.card({file("tap_square", third)});      // swapped while the power was off
        const Who sessions[] = {Who::Guest, Who::Player, Who::Administrator, Who::Player, Who::Administrator};
        for (Who who : sessions) {
            c.settle(who);
            CHECK(!c.answer("tap_square").holds);
            CHECK(c.approvals.seal("tap_square", third) != Seal::Same);
        }
        CHECK(!c.ticked("tap_square"));           // nothing half given is left behind
        c.tick(0, "tap_square", true);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").holds);      // one tick gives it
        CHECK(c.approvals.seal("tap_square", third) == Seal::Same);
        if (!cut) break;
    }
    CHECK(cuts >= 8);                             // every write above was cut after
}

int main() {
    /* The administrator: every game, listed or not, given or not. */
    CHECK(mayPlay(Who::Administrator, true, true));
    CHECK(mayPlay(Who::Administrator, true, false));
    CHECK(mayPlay(Who::Administrator, false, false));

    /* Guest is given nothing, so plays nothing -- not even a game whose
     * tick was somehow found set. */
    CHECK(!mayPlay(Who::Guest, true, true));
    CHECK(!mayPlay(Who::Guest, true, false));
    CHECK(!mayPlay(Who::Guest, false, false));

    /* Any other player: only what was given. */
    CHECK(mayPlay(Who::Player, true, true));
    CHECK(!mayPlay(Who::Player, true, false));
    /* A game the console never listed could not have been ticked. */
    CHECK(!mayPlay(Who::Player, false, true));
    CHECK(!mayPlay(Who::Player, false, false));

    /* It is constexpr: the rule can be checked where it is written. */
    static_assert(!mayPlay(Who::Guest, true, true), "Guest is given no card game");

    /* READING. The administrator's look reads every folder; anybody
     * else's only one given to some player. */
    CHECK(mayRead(Who::Administrator, false));
    CHECK(mayRead(Who::Administrator, true));
    CHECK(mayRead(Who::Player, true));
    CHECK(!mayRead(Who::Player, false));
    CHECK(mayRead(Who::Guest, true));
    CHECK(!mayRead(Who::Guest, false));
    static_assert(!mayRead(Who::Guest, false), "a game nobody was given is not read for Guest");

    /* THE FILE AN APPROVAL COVERS (issue 31). Two files' hashes: what the
     * administrator gave, and what was put in its place. */
    uint8_t first[CardGrant::HASH_BYTES];
    uint8_t second[CardGrant::HASH_BYTES];
    for (int i = 0; i < CardGrant::HASH_BYTES; ++i) {
        first[i] = static_cast<uint8_t>(i * 7 + 1);
        second[i] = first[i];
    }
    second[31] ^= 0x01;   // one bit of the file changed

    {
        /* Nothing worked out yet reads nothing: a look that runs before
         * the runtime has said who is playing opens no folder. */
        const Readable none;
        CHECK(!none.reads("tap_square"));
        CHECK(!none.reads(""));
        CHECK(!none.reads(nullptr));
    }
    {
        Readable admin;
        admin.begin(Who::Administrator, Approvals{});
        CHECK(admin.reads("tap_square"));
        CHECK(admin.reads("anything_new"));
    }
    {
        /* Built from two players' lists. Player 1 was given tap_square and
         * had a built-in game hidden and another shown; player 2 was given
         * star_hop and then had it taken back. */
        const uint16_t own[] = {keyOf("math"), keyOf("chess")};
        GameVisibility::Table one;
        one.set(keyOf("tap_square"), true);
        one.set(keyOf("math"), false);
        one.set(keyOf("chess"), true);
        GameVisibility::Table two;
        two.set(keyOf("star_hop"), true);
        two.set(keyOf("star_hop"), false);
        two.set(keyOf("tap_square"), true);

        Given given;
        given.giveFrom(one, own, 2);
        given.giveFrom(two, own, 2);
        CHECK(given.holds(keyOf("tap_square")));
        CHECK(!given.holds(keyOf("star_hop")));   // taken back: given to nobody now
        CHECK(given.count == 1);                  // tap_square once; the built-ins not at all
        CHECK(!given.full);
    }
    {
        /* More given than there is room for says so, and then nothing is
         * concluded from a game not being there: no approval is forgotten. */
        Given given;
        char id[16];
        for (int i = 0; i < Given::MAX + 4; ++i) {
            std::snprintf(id, sizeof(id), "game_%d", i);
            given.give(keyOf(id));
        }
        CHECK(given.full && given.count == Given::MAX);
        Approvals a;
        a.format = Approvals::FORMAT;
        CHECK(a.pin(id, first));                  // the last of them, not taken in
        CHECK(!a.keepOnly(given));
        CHECK(a.seal(id, first) == Seal::Same);
    }
    {
        /* Any look but the administrator's reads what is approved, by its
         * whole name, and the order it is kept in does not matter. */
        Approvals a, b;
        CHECK(a.pin("tap_square", first) && a.pin("star_hop", second));
        CHECK(b.pin("star_hop", first) && b.pin("tap_square", first));
        Readable r, g, admin;
        r.begin(Who::Player, a);
        g.begin(Who::Guest, b);
        admin.begin(Who::Administrator, a);
        CHECK(r.reads("tap_square") && r.reads("star_hop"));
        CHECK(!r.reads("new_game"));              // never approved: never opened
        CHECK(!r.reads("tap_squar") && !r.reads("tap_square2"));
        CHECK(g.same(r) && r.same(g));            // Guest's look is a player's look
        CHECK(!admin.same(r) && !r.same(admin));  // the administrator's is another
        Readable admin2;
        admin2.begin(Who::Administrator, b);
        CHECK(admin.same(admin2));
        CHECK(a.pin("ant_storm", first));
        Readable more;
        more.begin(Who::Player, a);
        CHECK(!more.same(r) && !r.same(more) && more.reads("ant_storm"));
        CHECK(a.forget(keyOf("tap_square")));
        more.begin(Who::Player, a);               // starts again for the next look
        CHECK(!more.reads("tap_square") && more.count == 2);
    }

    {
        /* Which file's state a player may have it in. */
        CHECK(CardGrant::holds(Seal::Same));
        CHECK(CardGrant::holds(Seal::Before));
        CHECK(!CardGrant::holds(Seal::None));
        CHECK(!CardGrant::holds(Seal::Changed));
        CHECK(!CardGrant::holds(Seal::Unknown));
        static_assert(!CardGrant::holds(Seal::Changed), "a changed file is no player's");
    }
    {
        /* A listing's sha256, as written: 64 lower-case hex digits. */
        char hex[2 * CardGrant::HASH_BYTES + 1];
        for (int i = 0; i < CardGrant::HASH_BYTES; ++i) std::snprintf(hex + 2 * i, 3, "%02x", first[i]);
        CHECK(CardGrant::sameHex(hex, first));
        CHECK(!CardGrant::sameHex(hex, second));
        char upper[sizeof(hex)];
        for (size_t i = 0; i < sizeof(hex); ++i) upper[i] = static_cast<char>(std::toupper(hex[i]));
        CHECK(!CardGrant::sameHex(upper, first));   // the listing's own rule: lower case
        char shorter[sizeof(hex)];
        std::memcpy(shorter, hex, sizeof(hex));
        shorter[62] = 0;
        CHECK(!CardGrant::sameHex(shorter, first));
        char longer[sizeof(hex) + 1];
        std::memcpy(longer, hex, sizeof(hex) - 1);
        longer[64] = '0';
        longer[65] = 0;
        CHECK(!CardGrant::sameHex(longer, first));
        CHECK(!CardGrant::sameHex(nullptr, first));
        CHECK(!CardGrant::sameHex(hex, nullptr));
    }
    {
        /* What becomes of a game on the loop. Only the administrator's
         * session writes; a game nobody was given is left alone. The third
         * argument is whether this file was seen here, given to nobody. */
        using CardGrant::settle;
        CHECK(settle(Who::Administrator, true, true, true, Seal::None) == Act::Pin);
        CHECK(settle(Who::Administrator, true, false, true, Seal::None) == Act::Revoke);
        CHECK(settle(Who::Administrator, true, true, true, Seal::Before) == Act::Pin);
        CHECK(settle(Who::Administrator, true, false, true, Seal::Before) == Act::Pin);
        CHECK(settle(Who::Administrator, true, true, true, Seal::Same) == Act::Nothing);
        /* Changed is taken back even with a refused listing: the approval
         * was for a file that is not there. */
        for (bool seen : {false, true}) {
            for (bool approvable : {false, true}) {
                CHECK(settle(Who::Administrator, true, seen, approvable, Seal::Changed) == Act::Revoke);
                CHECK(settle(Who::Administrator, false, seen, approvable, Seal::None) == Act::Nothing);
                CHECK(settle(Who::Administrator, false, seen, approvable, Seal::Changed) == Act::Nothing);
                CHECK(settle(Who::Administrator, true, seen, approvable, Seal::Unknown) == Act::Nothing);
                CHECK(settle(Who::Administrator, true, seen, approvable, Seal::Another) == Act::Nothing);
                for (Who who : {Who::Player, Who::Guest}) {
                    for (Seal seal : {Seal::None, Seal::Before, Seal::Same, Seal::Changed, Seal::Unknown,
                                      Seal::Another}) {
                        CHECK(settle(who, true, seen, approvable, seal) == Act::Nothing);
                    }
                }
            }
        }
        /* A refused listing (one whose own sha256 is not its file's) or an
         * unread file is never approved, and a tick for one does not wait
         * for the file to be another. */
        CHECK(settle(Who::Administrator, true, true, false, Seal::None) == Act::Revoke);
        CHECK(settle(Who::Administrator, true, true, false, Seal::Before) == Act::Nothing);
    }
    {
        /* Approve, play, change the file: the game is new again. */
        Approvals a;
        CHECK(a.seal("tap_square", first) == Seal::None);
        CHECK(a.pin("tap_square", first));
        CHECK(a.seal("tap_square", first) == Seal::Same);
        CHECK(a.seal("tap_square", second) == Seal::Changed);
        CHECK(a.seal("tap_square", nullptr) == Seal::Unknown);
        CHECK(a.seal("star_hop", first) == Seal::None);
        /* Taken back: forgotten, so it is exactly a game nobody was given. */
        CHECK(a.forget(keyOf("tap_square")));
        CHECK(!a.forget(keyOf("tap_square")));
        CHECK(a.seal("tap_square", second) == Seal::None);
        /* Given again: approved with the file it has now. */
        CHECK(a.pin("tap_square", second));
        CHECK(a.seal("tap_square", second) == Seal::Same);
        CHECK(a.seal("tap_square", first) == Seal::Changed);
        /* Pinning again replaces rather than adds. */
        CHECK(a.pin("tap_square", first));
        int held = 0;
        for (const Approvals::Entry& e : a.entries) held += e.key != 0;
        CHECK(held == 1);
        CHECK(!a.pin("", first) && !a.pin(nullptr, first));
        CHECK(!a.pin("star_hop", nullptr));
        CHECK(a.pin("fifteen_letters", first));           // an id's longest
        CHECK(!a.pin("sixteen_letters_", first));         // a bench's loose file: never kept
    }
    {
        /* Bounded: MAX approvals, the next refused, never one overwritten. */
        Approvals a;
        char id[16];
        for (int i = 0; i < Approvals::MAX; ++i) {
            std::snprintf(id, sizeof(id), "game_%d", i);
            CHECK(a.pin(id, first));
        }
        std::snprintf(id, sizeof(id), "game_%d", Approvals::MAX);
        CHECK(!a.pin(id, first));
        CHECK(a.seal(id, first) == Seal::None);
        CHECK(a.seal("game_0", first) == Seal::Same);
    }
    {
        /* Given to nobody any more: forgotten, so given again later takes
         * the file it has then, and the table holds only given games. */
        Given given;
        given.give(keyOf("tap_square"));
        Approvals a;
        CHECK(a.pin("tap_square", first) && a.pin("star_hop", first));
        CHECK(a.keepOnly(given));
        CHECK(a.has(keyOf("tap_square")) && !a.has(keyOf("star_hop")));
        CHECK(!a.keepOnly(given));   // nothing more to forget
    }

    /* TWO NAMES WITH ONE KEY. A second name that keyOf() cannot tell from
     * the first, as a folder could be given on purpose. */
    std::string twin;
    for (int i = 0; twin.empty(); ++i) {
        const std::string t = "twin" + std::to_string(i);
        if (keyOf(t.c_str()) == keyOf("tap_square")) twin = t;
    }
    {
        Approvals a;
        CHECK(a.pin("tap_square", first));
        CHECK(a.seal(twin.c_str(), first) == Seal::Another);    // even with the very same file
        CHECK(a.seal(twin.c_str(), second) == Seal::Another);
        CHECK(!CardGrant::holds(a.seal(twin.c_str(), first)));
        CHECK(!a.pin(twin.c_str(), first));                     // never in another's place
        CHECK(a.seal("tap_square", first) == Seal::Same);
        Readable r;
        r.begin(Who::Player, a);
        CHECK(r.reads("tap_square") && !r.reads(twin.c_str()));
    }

    /* UPGRADING. */
    {
        /* Approvals from before the file was covered stay their players'
         * until the administrator's next look takes the file's hash, once. */
        Given given;
        given.give(keyOf("tap_square"));
        given.give(keyOf("star_hop"));
        Approvals a;
        CHECK(a.format == 0);
        CHECK(a.upgrade(given));
        CHECK(a.format == Approvals::FORMAT);
        CHECK(!a.upgrade(given));   // once
        CHECK(a.seal("tap_square", first) == Seal::Before);
        CHECK(a.seal("tap_square", nullptr) == Seal::Before);
        CHECK(CardGrant::holds(a.seal("star_hop", second)));   // no player loses it
        Readable r;
        r.begin(Who::Player, a);
        CHECK(r.reads("tap_square") && r.reads("star_hop") && !r.reads("new_game"));
        CHECK(a.pin("tap_square", first));                     // the administrator's next look
        CHECK(a.seal("tap_square", first) == Seal::Same);
        CHECK(a.seal("tap_square", second) == Seal::Changed);  // from now on, a change is new
        CHECK(a.seal("star_hop", second) == Seal::Before);     // not looked at yet

        /* A console that already stores approvals is not upgraded: a tick
         * with no approval there is not one from before. */
        Approvals stored;
        stored.format = Approvals::FORMAT;
        CHECK(!stored.upgrade(given));
        CHECK(stored.seal("tap_square", first) == Seal::None);
    }
    {
        /* Stored by key alone: each keeps its file's hash, so a file changed
         * since is still a changed file, and takes its name when that file
         * is seen. */
        ApprovalsByKey was;
        was.format = ApprovalsByKey::FORMAT;
        was.entries[0].key = static_cast<uint16_t>(keyOf("tap_square") | ApprovalsByKey::PINNED);
        std::memcpy(was.entries[0].hash, first, sizeof(first));
        was.entries[3].key = keyOf("star_hop");                // kept with no hash
        Approvals a;
        a.takeOver(was);
        CHECK(a.format == Approvals::FORMAT);
        CHECK(a.seal("tap_square", first) == Seal::Same);
        CHECK(a.seal("tap_square", second) == Seal::Changed);
        CHECK(a.seal("star_hop", first) == Seal::Before);
        CHECK(a.seal("ant_storm", first) == Seal::None);
        CHECK(a.nameFor(keyOf("tap_square")) == nullptr);
        CHECK(a.name("tap_square") && !a.name("tap_square"));
        CHECK(a.seal(twin.c_str(), first) == Seal::Another);
        Approvals untouched;
        untouched.takeOver(ApprovalsByKey{});                  // nothing was stored
        CHECK(untouched.format == 0);
        static_assert(sizeof(Approvals) == 2 + Approvals::MAX * 50, "blob size");
        static_assert(sizeof(ApprovalsByKey) == 2 + 32 * 34, "the older blob's size");
        static_assert(sizeof(Approvals) != sizeof(ApprovalsByKey), "told apart by their size");
    }

    settlesTheShelf(first, second, twin);
    survivesAPowerCut(first, second);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
