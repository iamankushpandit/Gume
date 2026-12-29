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
// players' games until the administrator's next look. A storage too full to
// take the approvals approves nothing, and one more game than they have places
// for is refused before it is ticked. And that no file is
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
using CardGrant::Room;
using CardGrant::roomFor;
using CardGrant::Seal;
using CardGrant::Who;
using GameVisibility::keyOf;

/* A console as settleShelf() sees it: what is in its storage (two players'
 * lists, and the approvals as the bytes they are), what a power cut loses
 * (what it saw on the shelf, what the last settling said), and a card.
 * `writes` counts every write; past `stopAfter` the power is off and nothing
 * more is written. */
struct Console {
    GameVisibility::Table lists[2];
    std::vector<uint8_t> blob;      // the approvals; empty: none were ever stored
    CardGrant::Settled last;
    int writes = 0;
    int stopAfter = 1 << 30;
    bool failLists = false;         // the storage is full: a list's write does nothing
    bool failTable = false;         // the storage is full: the approvals are not taken
    int refuseTables = 0;           // and this many of the next ones are not, whatever comes after

    struct File {
        std::string id;
        uint8_t hash[CardGrant::HASH_BYTES];
        bool approvable;
        bool seenUngiven;
        Card answer;
    };
    std::vector<File> shelf;
    Approvals working;              // one for good, so it holds what the last settling left

    bool on() { return ++writes <= stopAfter; }

    /* What readApprovals() asks of a storage. */
    bool has() const { return !blob.empty(); }
    bool read(void* to, size_t bytes) const {
        if (blob.size() != bytes) return false;
        std::memcpy(to, blob.data(), bytes);
        return true;
    }
    /* Put into it as they are, and what is in it now. */
    template <class Table>
    void keep(const Table& table) {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&table);
        blob.assign(bytes, bytes + sizeof(table));
    }
    Approvals kept() const {
        Approvals a;
        CardGrant::readApprovals(*this, a);
        return a;
    }

    /* What settleShelf() asks of a console. */
    void given(Given& out) {
        const uint16_t own[] = {keyOf("math")};
        for (const auto& list : lists) out.giveFrom(list, own, 1);
    }
    void load(Approvals& out) { CardGrant::readApprovals(*this, out); }
    void takeBack(uint16_t key) {
        for (auto& list : lists) {
            if (list.shown(key, false) && !failLists && on()) list.set(key, false);
        }
    }
    bool store(const Approvals& a) {
        if (refuseTables > 0) {
            --refuseTables;
            return false;
        }
        if (failTable || !on()) return false;
        keep(a);
        return true;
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
        const CardGrant::Settled done =
            CardGrant::settleShelf(who, cards.data(), static_cast<uint8_t>(cards.size()), working, *this);
        for (size_t i = 0; i < shelf.size(); ++i) {
            shelf[i].answer = cards[i];
            shelf[i].seenUngiven = cards[i].seenUngiven;
        }
        /* Whatever was written or was not: every approval handed back, which
         * is what a player's look goes by (Readable), is stored as it is and
         * stands for a game somebody is given. */
        const Approvals there = kept();
        Given ticks;
        given(ticks);
        for (const Approvals::Entry& e : working.entries) {
            if (e.key == 0) continue;
            const int i = there.indexOf(e.key);
            CHECK(i >= 0 && std::memcmp(&there.entries[i], &e, sizeof(e)) == 0);
            CHECK(ticks.full || ticks.holds(e.key));
        }
        last = done;
        return done;
    }
    void tick(int player, const char* id, bool shown) {
        if (!failLists && on()) lists[player].set(keyOf(id), shown);
    }
    /* The administrator gives it, as the screens and the cable do: a tick
     * only where there is room for its approval, and settled at once. */
    Room give(int player, const char* id) {
        const Room room = roomFor(answer(id).holds, last.kept, last.places);
        if (room != Room::Yes) return room;
        tick(player, id, true);
        settle(Who::Administrator);
        return room;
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
        last = CardGrant::Settled{};
        working = Approvals{};
        writes = 0;
        stopAfter = 1 << 30;
        failLists = false;
        failTable = false;
    }
};

/* What a console keeps that has approvals and has given nothing. */
static Approvals noneGiven() {
    Approvals a;
    a.format = Approvals::FORMAT;
    return a;
}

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
        c.keep(noneGiven());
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
            c.keep(was);
            c.tick(0, "tap_square", true);
            if (order == 0) c.card({file(twin.c_str(), second), file("tap_square", first)});
            if (order == 1) c.card({file("tap_square", first), file(twin.c_str(), second)});
            for (Who who : {Who::Player, Who::Administrator, Who::Player}) {
                c.settle(who);
                CHECK(c.answer("tap_square").holds && c.answer(twin.c_str()).taken);
                CHECK(c.ticked("tap_square"));
            }
            CHECK(c.kept().nameFor(keyOf("tap_square")) != nullptr);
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
        /* No room for another approval: it is refused before it is ticked,
         * for whichever player. One approved already can be given to the other
         * player as well, for it needs no place. */
        for (int player = 0; player < 2; ++player) {
            Console c;
            Approvals full = noneGiven();
            std::vector<std::string> given;
            for (int i = 0; i < Approvals::MAX; ++i) {
                given.push_back("game_" + std::to_string(i));
                CHECK(full.pin(given[i].c_str(), first));
                c.tick(i % 2, given[i].c_str(), true);
            }
            c.keep(full);
            c.card({file("one_more", first), file("game_1", first)});
            c.settle(Who::Administrator);
            CHECK(c.last.kept && c.last.places == 0);
            CHECK(c.give(player, "one_more") == Room::Full && !c.ticked("one_more"));
            CHECK(c.give(0, "game_1") == Room::Yes && c.answer("game_1").holds);
            CHECK(c.lists[0].shown(keyOf("game_1"), false));
            /* Ticked in some other way, it is taken back and says why, and no
             * other game goes. */
            c.tick(player, "one_more", true);
            c.settle(Who::Administrator);
            CHECK(c.answer("one_more").noRoom && !c.answer("one_more").holds);
            CHECK(!c.ticked("one_more"));
            for (const std::string& id : given) {
                CHECK(c.ticked(id.c_str()) && c.kept().seal(id.c_str(), first) == Seal::Same);
            }
            c.tick(0, "game_0", false);                // one taken back makes room
            c.settle(Who::Administrator);
            CHECK(c.last.places == 1);
            CHECK(c.give(player, "one_more") == Room::Yes);
            CHECK(c.answer("one_more").holds && c.ticked("one_more"));
            CHECK(c.last.places == 0);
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

/* THE STORAGE IS FULL, and does not take the approvals. */
static void survivesAFullStorage(const uint8_t* first, const uint8_t* second) {
    for (bool failLists : {false, true}) {
        /* None were ever stored, so a tick looks like one from before
         * approvals. It is not taken for one: whatever file is there, it is no
         * player's and is not approved, and no more is ticked -- also where
         * the tick cannot be taken back either. */
        Console c;
        c.tick(0, "tap_square", true);
        c.failTable = true;
        c.failLists = failLists;
        for (const uint8_t* hash : {first, second, first}) {
            c.card({file("tap_square", hash)});
            for (Who who : {Who::Player, Who::Guest, Who::Administrator, Who::Player}) {
                const bool given = c.ticked("tap_square");
                c.settle(who);
                CHECK(!c.answer("tap_square").holds && c.answer("tap_square").act != Act::Pin);
                CHECK(c.answer("tap_square").notKept == (given && who == Who::Administrator));
                CHECK(!c.last.kept && c.last.upgraded == 0 && !c.has());
            }
            CHECK(c.ticked("tap_square") == failLists);
            CHECK(c.give(1, "tap_square") == Room::NoStorage);
            CHECK(!c.lists[1].shown(keyOf("tap_square"), false));
        }
        if (failLists) continue;
        /* Ticked in some other way all the same, it is taken back, and what
         * it says is that the storage did not take it. */
        c.tick(0, "tap_square", true);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").notKept && !c.answer("tap_square").noRoom);
        CHECK(!c.answer("tap_square").holds && !c.ticked("tap_square"));
        /* With room again it is given like any other, with the file it has. */
        c.failTable = false;
        c.settle(Who::Administrator);
        CHECK(c.last.kept && !c.answer("tap_square").holds);
        CHECK(c.give(0, "tap_square") == Room::Yes && c.answer("tap_square").holds);
        c.card({file("tap_square", second)});
        c.settle(Who::Player);
        CHECK(!c.answer("tap_square").holds);
    }
    {
        /* A storage that refuses the first table of a settling and takes the
         * next one. Nothing is approved in that settling: a table stored after
         * the refusal would not say what the approvals are, and the game would
         * be given now and gone at the next look. */
        Console c;
        c.card({file("tap_square", first)});
        c.failTable = true;
        c.settle(Who::Administrator);
        c.tick(0, "tap_square", true);
        c.failTable = false;
        c.refuseTables = 1;
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").notKept && !c.answer("tap_square").holds);
        CHECK(!c.ticked("tap_square") && !c.has());
    }
    {
        /* A console that really is from before approvals, with no room for
         * them: its players have their games again once there is. */
        Console c;
        c.tick(0, "tap_square", true);
        c.card({file("tap_square", first)});
        c.failTable = true;
        c.settle(Who::Player);
        CHECK(!c.answer("tap_square").holds && c.ticked("tap_square"));
        c.failTable = false;
        c.settle(Who::Player);
        CHECK(c.last.kept && c.last.upgraded == 1 && c.last.places == Approvals::MAX - 1);
        CHECK(c.answer("tap_square").seal == Seal::Before && c.answer("tap_square").holds);
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").act == Act::Pin && c.answer("tap_square").holds);
        c.card({file("tap_square", second)});
        c.settle(Who::Player);
        CHECK(!c.answer("tap_square").holds);
    }
    for (bool failLists : {false, true}) {
        /* And one whose file's hash cannot be stored at the administrator's
         * look: not theirs any more, or it would be with any file for good. */
        Console c;
        c.tick(0, "tap_square", true);
        c.card({file("tap_square", first)});
        c.settle(Who::Player);
        CHECK(c.answer("tap_square").holds);
        c.failTable = true;
        c.failLists = failLists;
        c.settle(Who::Administrator);
        CHECK(c.answer("tap_square").notKept && !c.answer("tap_square").holds);
        CHECK(c.ticked("tap_square") == failLists);
        CHECK(c.last.places == (failLists ? Approvals::MAX - 1 : Approvals::MAX));
    }
    {
        /* The storage fills up later, with a table in it: a game just given is
         * taken back at once and says so, and is not approved when there is
         * room again, until it is given again. One given before stays its
         * player's, and what is stored is what was. */
        Console c;
        c.card({file("star_hop", first), file("tap_square", first)});
        c.settle(Who::Administrator);
        CHECK(c.give(0, "star_hop") == Room::Yes && c.answer("star_hop").holds);
        const std::vector<uint8_t> before = c.blob;
        c.failTable = true;
        CHECK(c.give(1, "tap_square") == Room::Yes);       // only the write can tell
        CHECK(c.answer("tap_square").notKept && !c.answer("tap_square").noRoom);
        CHECK(!c.answer("tap_square").holds && !c.ticked("tap_square"));
        CHECK(c.last.kept && c.last.tookBack && c.last.places == Approvals::MAX - 1);
        CHECK(c.blob == before);
        for (Who who : {Who::Player, Who::Administrator, Who::Guest}) {
            c.settle(who);
            CHECK(c.answer("star_hop").holds && c.ticked("star_hop"));
            CHECK(!c.answer("tap_square").holds);
        }
        c.failTable = false;
        c.settle(Who::Administrator);
        CHECK(!c.answer("tap_square").holds);
        CHECK(c.give(1, "tap_square") == Room::Yes);
        CHECK(c.answer("tap_square").holds && !c.answer("tap_square").notKept);
    }
    {
        /* The same, and the tick cannot be taken out of the list either: it
         * stays one with no approval, never this file's nor the next one's. */
        Console c;
        c.card({file("tap_square", first)});
        c.settle(Who::Administrator);
        c.tick(0, "tap_square", true);
        c.failTable = c.failLists = true;
        for (const uint8_t* hash : {first, first, second}) {
            c.card({file("tap_square", hash)});
            for (Who who : {Who::Administrator, Who::Player}) {
                c.settle(who);
                CHECK(!c.answer("tap_square").holds && c.ticked("tap_square"));
            }
        }
        c.failTable = c.failLists = false;
        c.settle(Who::Administrator);
        CHECK(!c.answer("tap_square").holds && !c.ticked("tap_square"));
    }
    {
        /* Something is stored that is no table of approvals: they are lost,
         * which is not the same as never kept. The ticks are nobody's, and
         * taken back to be given again. */
        Approvals strange = noneGiven();
        strange.format = 9;
        ApprovalsByKey older;
        older.format = 9;
        Console consoles[4];
        consoles[0].keep(strange);                                  // the right length
        consoles[1].keep(older);                                    // the older one's
        consoles[2].blob.assign(sizeof(Approvals), 0);              // nothing but noughts
        consoles[3].blob.assign(100, Approvals::FORMAT);            // cut short
        for (Console& c : consoles) {
            c.tick(0, "tap_square", true);
            c.card({file("tap_square", first)});
            c.settle(Who::Player);
            CHECK(!c.answer("tap_square").holds && c.last.kept && c.last.upgraded == 0);
            c.settle(Who::Administrator);
            CHECK(!c.answer("tap_square").holds && !c.ticked("tap_square"));
            CHECK(c.give(0, "tap_square") == Room::Yes && c.answer("tap_square").holds);
            CHECK(c.kept().seal("tap_square", first) == Seal::Same);
        }
    }
}

/* THE POWER CUT. A game is given to two players, its file changes, it is taken
 * back; the power goes after the n-th write, for every n, and the card is
 * swapped while it is off. Whatever was left half done, the file put in is
 * never approved, nor a player's, until the administrator ticks it again --
 * and then it is, at once. `fromNothing`: the first write of all, the table a
 * new console stores, is one of those the power goes after. */
static void survivesAPowerCut(const uint8_t* first, const uint8_t* second, bool fromNothing) {
    uint8_t third[CardGrant::HASH_BYTES];
    std::memcpy(third, first, sizeof(third));
    third[0] ^= 0x80;
    int cuts = 0;
    for (int stop = 0; stop < 40; ++stop) {
        Console c;
        if (fromNothing) c.stopAfter = stop;
        c.card({file("tap_square", first)});
        c.settle(Who::Administrator);             // stores an empty table: this console has approvals
        if (!fromNothing) c.writes = 0;
        c.stopAfter = stop;
        c.give(0, "tap_square");
        c.give(1, "tap_square");
        c.card({file("tap_square", second)});
        c.settle(Who::Administrator);             // taken back from both
        c.give(1, "tap_square");                  // and the new file given
        const bool cut = c.writes > stop;
        cuts += cut;

        c.restart();
        c.card({file("tap_square", third)});      // swapped while the power was off
        const Who sessions[] = {Who::Guest, Who::Player, Who::Administrator, Who::Player, Who::Administrator};
        for (Who who : sessions) {
            c.settle(who);
            CHECK(!c.answer("tap_square").holds);
            CHECK(c.kept().seal("tap_square", third) != Seal::Same);
        }
        CHECK(!c.ticked("tap_square"));           // nothing half given is left behind
        CHECK(c.give(0, "tap_square") == Room::Yes);
        CHECK(c.answer("tap_square").holds);      // one tick gives it
        CHECK(c.kept().seal("tap_square", third) == Seal::Same);
        if (!cut) break;
    }
    CHECK(cuts >= (fromNothing ? 9 : 8));         // every write above was cut after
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
        /* Read into a table that is not empty: whatever is stored now, nothing
         * is left in it of what it held. */
        Approvals strange = noneGiven();
        strange.format = 9;
        ApprovalsByKey older;
        older.format = ApprovalsByKey::FORMAT;
        older.entries[0].key = keyOf("star_hop");
        Console stored[4];
        stored[1].keep(noneGiven());
        stored[2].keep(strange);
        stored[3].keep(older);
        for (const Console& c : stored) {
            Approvals used = noneGiven();
            for (int i = 0; i < Approvals::MAX; ++i) CHECK(used.pin(("was_" + std::to_string(i)).c_str(), first));
            CardGrant::readApprovals(c, used);
            CHECK(used.format == (c.has() ? Approvals::FORMAT : 0));
            CHECK(used.places() == Approvals::MAX - (&c == &stored[3] ? 1 : 0));
            CHECK(used.has(keyOf("star_hop")) == (&c == &stored[3]));
        }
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
        CHECK(a.places() == 0 && Approvals{}.places() == Approvals::MAX);
        /* Asked before one is ticked. An approved one needs no place of its
         * own; a console that keeps no table has none, whatever is free. */
        static_assert(roomFor(false, true, 1) == Room::Yes, "a place is free");
        static_assert(roomFor(false, true, 0) == Room::Full, "none is");
        static_assert(roomFor(false, false, Approvals::MAX) == Room::NoStorage, "no table is kept");
        static_assert(roomFor(true, true, 0) == Room::Yes, "it has its place");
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
        Console c;
        c.keep(was);
        Approvals a = c.kept();
        CHECK(a.format == Approvals::FORMAT);
        CHECK(a.seal("tap_square", first) == Seal::Same);
        CHECK(a.seal("tap_square", second) == Seal::Changed);
        CHECK(a.seal("star_hop", first) == Seal::Before);
        CHECK(a.seal("ant_storm", first) == Seal::None);
        CHECK(a.nameFor(keyOf("tap_square")) == nullptr);
        CHECK(a.name("tap_square") && !a.name("tap_square"));
        CHECK(a.seal(twin.c_str(), first) == Seal::Another);
        Approvals untouched;
        CHECK(!untouched.takeOver() && untouched.format == 0);  // nothing was stored

        /* A full one is spread out in the bytes it was read into: every entry
         * arrives, none written over before it was read. */
        for (int i = 0; i < Approvals::MAX; ++i) {
            const uint16_t key = keyOf(("game_" + std::to_string(i)).c_str());
            was.entries[i].key = static_cast<uint16_t>(i % 3 == 0 ? key : key | ApprovalsByKey::PINNED);
            for (int k = 0; k < CardGrant::HASH_BYTES; ++k) {
                was.entries[i].hash[k] = static_cast<uint8_t>(i * 5 + k * 3 + 1);
            }
        }
        c.keep(was);
        a = c.kept();
        CHECK(a.format == Approvals::FORMAT && a.places() == 0);
        for (int i = 0; i < Approvals::MAX; ++i) {
            Approvals::Entry plain{};
            plain.key = static_cast<uint16_t>(was.entries[i].key & GameVisibility::ID_MASK);
            if (i % 3 != 0) std::memcpy(plain.hash, was.entries[i].hash, sizeof(plain.hash));
            CHECK(std::memcmp(&a.entries[i], &plain, sizeof(plain)) == 0);
        }
        static_assert(sizeof(Approvals) == 2 + Approvals::MAX * 50, "blob size");
        static_assert(sizeof(ApprovalsByKey) == 2 + 32 * 34, "the older blob's size");
        static_assert(sizeof(Approvals) != sizeof(ApprovalsByKey), "told apart by their size");
    }

    settlesTheShelf(first, second, twin);
    survivesAFullStorage(first, second);
    survivesAPowerCut(first, second, false);
    survivesAPowerCut(first, second, true);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
