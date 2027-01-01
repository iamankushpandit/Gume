// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Who may play a game from a card, and which of a card's games the console
 * may even read: the rules, pure, so a host test can hold them
 * (test/host/card_grant_test.cpp).
 *
 * The owner's rule (2026-12-21): a card's games are the administrator's
 * until the administrator gives one to a player, in that player's games
 * list; Guest is given none. Every way a card game is reached asks this --
 * its tile (AppDefinition::visible()), opening it (WasmShelf::mayRun(), from
 * BrainoApp::launch() and openApp()), and, by its file's name, the serial
 * console and the game that is already open (WasmShelf::mayRunFile(), from
 * cmdWasm() and openCardGameRefused()) -- so no door can answer
 * differently. Before any of that, mayRead() and Readable decide which
 * folders a look at the card opens at all. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "engine/Giving.h"
#include "hal/GameVisibility.h"
#include "wasm/CardGame.h"

namespace CardGrant {

enum class Who : unsigned char { Administrator, Player, Guest };

/* `known`: the game is one the console has found and listed (its shelf
 * entry); a game it has not listed was given to nobody, because there was
 * nothing to tick. `given`: the administrator ticked it in this player's
 * games list. The administrator may play anything, a game sent over the
 * cable and not yet listed included. */
constexpr bool mayPlay(Who who, bool known, bool given) {
    return who == Who::Administrator || (who == Who::Player && known && given);
}

/* Whether a look at the card may open anything in a game's folder (the
 * owner's decision, 2026-12-22, "Admin only finds new"). Only the
 * administrator's session looks for new games: while anybody else is the
 * active player, a folder is read only if the administrator has already
 * given its game to some player, and any other folder is passed over by its
 * name -- its listing, its code and its saves are never opened, so nothing
 * on a card nobody approved is parsed, measured or run. Guest reads what a
 * player reads: the look is the same, and mayPlay() still gives Guest none
 * of it. `givenToSomeone`: the game was given to at least one player, and an
 * approval is kept for it. */
constexpr bool mayRead(Who who, bool givenToSomeone) {
    return who == Who::Administrator || givenToSomeone;
}

/* A GAME'S NAME. A player's list holds 14 bits of it (GameVisibility::keyOf())
 * and two names can share those, by chance or because somebody named a folder
 * to. So what is kept about a game from a card keeps the whole name beside
 * the key, and a name that only shares the key is another game. A name longer
 * than an id may be is a bench's loose file, and is never kept. */
constexpr uint8_t ID_BYTES = CardGame::ID_MAX + 1;

inline bool sameId(const char* a, const char* b) {
    for (uint8_t i = 0; i < ID_BYTES; ++i) {
        if (a[i] != b[i]) return false;
        if (a[i] == 0) return true;
    }
    return false;   // neither ended within an id's length
}

inline bool copyId(const char* from, char (&to)[ID_BYTES]) {
    uint8_t n = 0;
    while (n < ID_BYTES && from != nullptr && from[n] != 0) ++n;
    if (n == 0 || n >= ID_BYTES) return false;
    for (uint8_t i = 0; i < ID_BYTES; ++i) to[i] = i < n ? from[i] : 0;
    return true;
}

/* WHAT THE PLAYERS' LISTS SAY: the key of every card game the administrator
 * has ticked for some player. It says which games are given and nothing of
 * which file: that is an approval's (Approvals, below). */
constexpr uint8_t APPROVED_MAX = 32;   // the most games that can be given: Approvals, below

struct Given {
    /* Room for a card's worth more than can be approved, so that a tick too
     * many is seen, and taken back, rather than left standing. With more
     * than this the rest are not taken in: `full` says so, and nothing is
     * then concluded from a game not being here. */
    static constexpr uint8_t MAX = APPROVED_MAX + 8;

    bool full = false;
    uint8_t count = 0;
    uint16_t keys[MAX] = {};

    bool holds(uint16_t key) const {
        key &= GameVisibility::ID_MASK;
        for (uint8_t i = 0; i < count; ++i) {
            if (keys[i] == key) return true;
        }
        return false;
    }

    /* A game given to some player. False when there was no room. */
    bool give(uint16_t key) {
        key &= GameVisibility::ID_MASK;
        if (key == 0 || holds(key)) return true;
        if (count >= MAX) {
            full = true;
            return false;
        }
        keys[count++] = key;
        return true;
    }

    /* Every game one player's list shows, except the console's own: their
     * keys (`own`, `ownCount`) are shown and hidden in the same list, and a
     * card game may not take one anyway (WasmShelf refuses the clash). */
    void giveFrom(const GameVisibility::Table& list, const uint16_t* own, uint8_t ownCount) {
        for (uint8_t i = 0; i < GameVisibility::SLOTS; ++i) {
            const uint16_t e = list.entries[i];
            if (e == 0 || (e & GameVisibility::SHOWN_BIT) == 0) continue;
            const uint16_t key = static_cast<uint16_t>(e & GameVisibility::ID_MASK);
            bool builtIn = false;
            for (uint8_t k = 0; k < ownCount && !builtIn; ++k) {
                builtIn = (own[k] & GameVisibility::ID_MASK) == key;
            }
            if (!builtIn) give(key);
        }
    }
};

/* THE FILE AN APPROVAL COVERS (the owner's decision, 2026-12-22). An
 * approval is the game's id AND the SHA-256 of the game.wasm the
 * administrator gave: a card can be taken out and its file swapped for
 * another under the same name, and the id alone would hand the new file to
 * every player the old one was given to. So when the file changes the game
 * is new again -- taken back from every player, and waiting for the
 * administrator like any game nobody was given.
 *
 * A FILE IS APPROVED ONLY BY THE ADMINISTRATOR'S OWN TICK, SEEN AS IT IS
 * MADE. The tick and the approval are two writes, and the power can go
 * between them, so a tick is never by itself a reason to approve whatever
 * file is on the card: the console must have had this very file on its shelf
 * and given to nobody (`seenUngiven`, kept in RAM), and then find it given.
 * A tick found any other way -- after a power cut, on a card changed since,
 * for a game the console refused then -- is taken back, and the administrator
 * gives the game again.
 *
 * Where each piece happens:
 *  - discovery works out the hash of every game.wasm it reads
 *    (WasmFiles::describe()), and a listing that carries a `sha256` that
 *    does not match its file is refused there (Verdict::WrongFile), so it
 *    can never be approved;
 *  - on the loop, settleShelf() checks every game on the shelf whenever the
 *    shelf, the lists or who is playing moved. In the administrator's session
 *    a game just given takes its file's hash (Act::Pin), and one whose file
 *    no longer matches, or that is given with no approval, is taken back
 *    (Act::Revoke) -- settle();
 *  - in anybody else's session no game is approved or taken back: one whose
 *    file does not match is simply not theirs (holds());
 *  - the file is checked again as it is loaded (WasmApp::load()), since a
 *    card can be swapped between a look and a tap.
 *
 * Bounded: one approval per game given to some player, at most MAX, kept
 * as one console blob (Board::saveConsoleBlob()) -- the administrator's,
 * not a player's, so a change of player or Guest leaves it alone. One more
 * than that, or one the storage has no room for, is refused before it is
 * ticked (roomFor()). */
constexpr uint8_t HASH_BYTES = 32;

/* THE FILE THE ADMINISTRATOR IS BEING ASKED ABOUT, and their yes. The card
 * can be changed while the question is up, and the shelf puts another game in
 * the same place, so the question and its answer are kept with the game's
 * name and its file's SHA-256: a yes is good for that file and no other, and
 * for one tick. RAM alone; the approval is what is stored. */
class Told {
  public:
    void ask(const char* id, const uint8_t* hash) {
        *this = Told();
        if (hash == nullptr || !copyId(id, id_)) return;
        memcpy(hash_, hash, HASH_BYTES);
        asked_ = true;
    }
    void answer(bool yes) {
        if (yes && asked_) yes_ = true;
        else *this = Told();
    }
    const char* id() const { return asked_ ? id_ : ""; }
    bool about(const char* id, const uint8_t* hash) const {
        return asked_ && id != nullptr && hash != nullptr && sameId(id, id_) && memcmp(hash, hash_, HASH_BYTES) == 0;
    }
    bool yes(const char* id, const uint8_t* hash) const { return yes_ && about(id, hash); }

  private:
    bool asked_ = false, yes_ = false;
    char id_[ID_BYTES] = {};
    uint8_t hash_[HASH_BYTES] = {};
};

enum class Seal : uint8_t {
    None,       // no approval is kept for it
    Before,     // approved before approvals covered the file: see Approvals::upgrade()
    Same,       // the file is the one the administrator gave
    Changed,    // the file is not the one the administrator gave: the game is new again
    Unknown,    // approved, but this file's hash could not be worked out: not trusted
    Another,    // the approval kept under its key is for a game of another name
};

/* Whether a player given the game may have it, for its file in this
 * state. Guest is given nothing in any case (mayPlay()). */
constexpr bool holds(Seal s) { return s == Seal::Same || s == Seal::Before; }

enum class Act : uint8_t { Nothing, Pin, Revoke };

/* What becomes of one game on the card, on the loop. Only the
 * administrator's session changes anything. `given`: ticked in some player's
 * games list. `seenUngiven`: this very file was on the shelf, given to
 * nobody, when the shelf was last settled, so the tick is the
 * administrator's, for this file. `approvable`: its listing was taken
 * (CardGame::Verdict::Ok, which means a listing's own sha256 matched the
 * file) and its file's hash was worked out. A changed file is taken back even
 * when its new listing is refused: the approval was for a file that is not
 * there any more. */
constexpr Act settle(Who who, bool given, bool seenUngiven, bool approvable, Seal seal) {
    if (who != Who::Administrator || !given) return Act::Nothing;
    if (seal == Seal::Changed) return Act::Revoke;
    if (seal == Seal::None) return approvable && seenUngiven ? Act::Pin : Act::Revoke;
    if (seal == Seal::Before && approvable) return Act::Pin;
    return Act::Nothing;
}

/* WHETHER ANOTHER GAME CAN BE GIVEN: asked by everything that ticks one,
 * before it does (WasmShelf::roomFor()), because a tick whose approval cannot
 * be kept is only taken back a moment later. `approved`: its file is approved
 * already, so a tick for another player needs no approval of its own. `kept`
 * and `places` are the last settling's (Settled). */
enum class Room : uint8_t { Yes, Full, NoStorage };
constexpr Room roomFor(bool approved, bool kept, uint8_t places) {
    return approved ? Room::Yes : !kept ? Room::NoStorage : places == 0 ? Room::Full : Room::Yes;
}

/* WHETHER A TICK GIVES THE GAME NOW, OR THE ADMINISTRATOR IS ASKED FIRST
 * (CardSign.h). Every door that ticks a game from a card asks this one: both
 * games lists through GameHost::mayGive(), and the serial console's `game`.
 *
 * The approval is what remembers the answer: a file approved already, before
 * this question existed included, is given to another player without it. A
 * changed file is not approved, and nor is one taken back from every player
 * (Approvals::keepOnly()), so both ask again. `told`: the administrator has just said yes to this file (Told). */
constexpr Giving giving(Room room, bool approved, bool isSigned, bool told) {
    return room != Room::Yes ? Giving::No : approved || isSigned || told ? Giving::Yes : Giving::Ask;
}

/* Whether 64 lower-case hex digits (a listing's sha256) name `hash`. */
inline bool sameHex(const char* hex, const uint8_t* hash) {
    if (hex == nullptr || hash == nullptr) return false;
    for (uint8_t i = 0; i < HASH_BYTES; ++i) {
        uint8_t byte = 0;
        for (uint8_t k = 0; k < 2; ++k) {
            const char c = hex[2 * i + k];
            uint8_t v;
            if (c >= '0' && c <= '9') v = static_cast<uint8_t>(c - '0');
            else if (c >= 'a' && c <= 'f') v = static_cast<uint8_t>(c - 'a' + 10);
            else return false;
            byte = static_cast<uint8_t>(byte << 4 | v);
        }
        if (byte != hash[i]) return false;
    }
    return hex[2 * HASH_BYTES] == 0;
}

/* The approvals as they were stored until 23 December 2026 (format 1): a game
 * known by its key alone. No release stored them; the consoles they were
 * tried on did, and keep what they gave (Approvals::takeOver()). */
struct ApprovalsByKey {
    static constexpr uint8_t FORMAT = 1;
    static constexpr uint16_t PINNED = 0x4000U;   // beside the key: `hash` is the file's
    struct Entry {
        uint16_t key;
        uint8_t hash[HASH_BYTES];
    };
    uint8_t format = 0;
    uint8_t spare = 0;
    Entry entries[APPROVED_MAX] = {};
};

struct Approvals {
    static constexpr uint8_t MAX = APPROVED_MAX;
    static constexpr uint8_t FORMAT = 2;

    struct Entry {
        uint16_t key;                 // 0: empty
        char id[ID_BYTES];            // empty: approved before the name was kept, so by its key alone
        uint8_t hash[HASH_BYTES];     // all zero: approved before the file was covered
    };

    uint8_t format = 0;    // 0: never stored on this console
    uint8_t spare = 0;
    Entry entries[MAX] = {};

    /* As on a console that never stored one. Emptied where it stands, so
     * that no second table is needed, on the loop's stack, to copy it from. */
    void clear() {
        format = 0;
        spare = 0;
        for (uint8_t i = 0; i < MAX; ++i) entries[i] = Entry{};
    }

    /* How many more games can be approved. */
    uint8_t places() const {
        uint8_t n = 0;
        for (uint8_t i = 0; i < MAX; ++i) {
            if (entries[i].key == 0) ++n;
        }
        return n;
    }

    int indexOf(uint16_t key) const {
        key &= GameVisibility::ID_MASK;
        if (key == 0) return -1;
        for (uint8_t i = 0; i < MAX; ++i) {
            if (entries[i].key == key) return i;
        }
        return -1;
    }

    bool has(uint16_t key) const { return indexOf(key) >= 0; }

    /* The name of the game approved under this key, or nullptr: none is, or
     * its name was not kept. */
    const char* nameFor(uint16_t key) const {
        const int i = indexOf(key);
        return i >= 0 && entries[i].id[0] != 0 ? entries[i].id : nullptr;
    }

    /* The file `hash` (nullptr: its hash could not be worked out) against
     * the approval kept for the game called `id`. */
    Seal seal(const char* id, const uint8_t* hash) const {
        const int i = indexOf(GameVisibility::keyOf(id));
        if (i < 0) return Seal::None;
        const Entry& e = entries[i];
        if (e.id[0] != 0 && !sameId(e.id, id)) return Seal::Another;
        if (!covered(e)) return Seal::Before;
        if (hash == nullptr) return Seal::Unknown;
        for (uint8_t k = 0; k < HASH_BYTES; ++k) {
            if (e.hash[k] != hash[k]) return Seal::Changed;
        }
        return Seal::Same;
    }

    /* The game is approved with this file. False when it cannot be kept: no
     * room, a name longer than an id's, or its key kept for another game. */
    bool pin(const char* id, const uint8_t* hash) {
        Entry e{};
        if (hash == nullptr || !copyId(id, e.id)) return false;
        e.key = GameVisibility::keyOf(id);
        for (uint8_t k = 0; k < HASH_BYTES; ++k) e.hash[k] = hash[k];
        int i = indexOf(e.key);
        if (i >= 0 && entries[i].id[0] != 0 && !sameId(entries[i].id, id)) return false;
        if (i < 0) i = freeSlot();
        if (i < 0) return false;
        entries[i] = e;
        return true;
    }

    /* An approval whose name was not kept takes it, once its file has been
     * seen again (Seal::Same). True when there was one to name. */
    bool name(const char* id) {
        const int i = indexOf(GameVisibility::keyOf(id));
        return i >= 0 && entries[i].id[0] == 0 && copyId(id, entries[i].id);
    }

    /* True if there was an approval to forget. */
    bool forget(uint16_t key) {
        const int i = indexOf(key);
        if (i < 0) return false;
        entries[i] = Entry{};
        return true;
    }

    /* Every approval of a game given to nobody any more is forgotten, so the
     * table holds no more than the games players were given, and a game
     * given again later takes the file it has then. True if any was. */
    bool keepOnly(const Given& given) {
        if (given.full) return false;   // more given than were taken in: nothing follows
        bool any = false;
        for (uint8_t i = 0; i < MAX; ++i) {
            if (entries[i].key != 0 && !given.holds(entries[i].key)) {
                entries[i] = Entry{};
                any = true;
            }
        }
        return any;
    }

    /* UPGRADING. A console whose players were given card games before
     * approvals covered the file has nothing stored (format 0). Those
     * approvals are kept, with no name and no hash: every game given then
     * stays its players' (Seal::Before) until the administrator's next look
     * reads its file, which takes that file's hash once (settle(): Act::Pin)
     * -- from then on a changed file is a new game. True when there was
     * anything to do, and the table is to be stored: they count as old only
     * once it is (settleShelf()). */
    bool upgrade(const Given& given) {
        if (format != 0) return false;
        format = FORMAT;
        for (uint8_t i = 0; i < given.count; ++i) {
            if (has(given.keys[i])) continue;
            const int slot = freeSlot();
            if (slot < 0) break;
            entries[slot].key = given.keys[i];
        }
        return true;
    }

    /* And one that stored them by key alone keeps each with its file's hash;
     * the name joins it when that file is next seen. The older table has been
     * read into the front of this one, so that no second one is needed, and is
     * spread out where it lies: from the last entry, because an entry is
     * longer now and would cover the ones after it before they are read. False
     * when it is not one. */
    bool takeOver() {
        if (format != ApprovalsByKey::FORMAT) return false;
        const uint8_t* stored = reinterpret_cast<const uint8_t*>(this) + offsetof(ApprovalsByKey, entries);
        for (uint8_t i = MAX; i-- > 0;) {
            ApprovalsByKey::Entry was;
            memcpy(&was, stored + i * sizeof(was), sizeof(was));
            Entry now{};
            now.key = static_cast<uint16_t>(was.key & GameVisibility::ID_MASK);
            if ((was.key & ApprovalsByKey::PINNED) != 0) memcpy(now.hash, was.hash, HASH_BYTES);
            entries[i] = now;
        }
        format = FORMAT;
        spare = 0;
        return true;
    }

private:
    static bool covered(const Entry& e) {
        for (uint8_t k = 0; k < HASH_BYTES; ++k) {
            if (e.hash[k] != 0) return true;
        }
        return false;
    }

    int freeSlot() const {
        for (uint8_t i = 0; i < MAX; ++i) {
            if (entries[i].key == 0) return i;
        }
        return -1;
    }
};

static_assert(sizeof(Approvals) == 2 + Approvals::MAX * (2 + ID_BYTES + HASH_BYTES),
              "the stored blob is exactly its entries: no padding to drift between builds");
static_assert(sizeof(ApprovalsByKey) == 2 + APPROVED_MAX * (2 + HASH_BYTES),
              "the older blob is read back at the size it was stored");
static_assert((ApprovalsByKey::PINNED & (GameVisibility::ID_MASK | GameVisibility::SHOWN_BIT)) == 0,
              "the older blob's bit is not part of a key");
static_assert(offsetof(ApprovalsByKey, entries) == offsetof(Approvals, entries) &&
                  sizeof(ApprovalsByKey::Entry) <= sizeof(Approvals::Entry),
              "takeOver() spreads the older entries out where they lie");

/* The approvals, read back, into a table that may hold what was read last
 * time. `stored` answers has(), whether anything is kept, and read(to, bytes),
 * true when what is kept is exactly that long and was read. Only a console
 * that never kept any is one from before approvals (format 0). A table that is
 * there and cannot be read is lost: nothing is approved, and what the players
 * had is to be given again. */
template <class Stored>
void readApprovals(Stored& stored, Approvals& out) {
    out.clear();
    if (!stored.has()) return;
    if (stored.read(&out, sizeof(Approvals)) && out.format == Approvals::FORMAT) return;
    if (stored.read(&out, sizeof(ApprovalsByKey)) && out.takeOver()) return;
    out.clear();
    out.format = Approvals::FORMAT;
}

/* What the next look at the card may read: the runtime works it out on the
 * loop, from who is playing and the approvals kept, and hands it to
 * discovery (WasmFiles::readOnly()), which asks reads() of each folder's
 * name before it opens anything in it. Fixed size: nothing allocates.
 *
 * While anybody but the administrator plays, only a game with an approval is
 * read, and by its whole name, so a folder named to share a given game's key
 * is passed over like any other nobody approved. Once a folder has been read
 * its file is checked against the hash kept for it. */
struct Readable {
    static constexpr uint8_t MAX = Approvals::MAX;

    struct Folder {
        uint16_t key;
        char id[ID_BYTES];    // empty: its approval kept no name yet, so any with the key
    };

    bool administrator = false;
    uint8_t count = 0;
    Folder folders[MAX] = {};

    /* For whoever is playing. Nothing worked out yet reads nothing. */
    void begin(Who who, const Approvals& approvals) {
        administrator = who == Who::Administrator;
        count = 0;
        for (uint8_t i = 0; i < MAX; ++i) {
            folders[i] = Folder{};
            const Approvals::Entry& e = approvals.entries[i];
            if (administrator || e.key == 0) continue;
            Folder& f = folders[count++];
            f = Folder{};
            f.key = e.key;
            copyId(e.id, f.id);
        }
    }

    /* Whether the look may open anything in the folder called `id`. */
    bool reads(const char* id) const {
        return mayRead(administrator ? Who::Administrator : Who::Player, approved(id));
    }

    /* Whether a look with `other` would read the same folders: the order
     * they are held in does not matter. */
    bool same(const Readable& other) const {
        if (administrator != other.administrator) return false;
        if (administrator) return true;
        if (count != other.count) return false;
        for (uint8_t i = 0; i < count; ++i) {
            bool found = false;
            for (uint8_t k = 0; k < count && !found; ++k) {
                found = folders[i].key == other.folders[k].key && sameId(folders[i].id, other.folders[k].id);
            }
            if (!found) return false;
        }
        return true;
    }

private:
    bool approved(const char* id) const {
        if (id == nullptr || id[0] == 0) return false;
        const uint16_t key = GameVisibility::keyOf(id);
        for (uint8_t i = 0; i < count; ++i) {
            if (folders[i].key == key && (folders[i].id[0] == 0 || sameId(folders[i].id, id))) return true;
        }
        return false;
    }
};

/* SETTLING THE SHELF: every game discovery found, against the players' lists
 * and the approvals. One game, as the runtime hands it in and gets it back. */
struct Card {
    const char* id = "";
    const uint8_t* hash = nullptr;   // its file's; nullptr: it could not be worked out
    bool approvable = false;
    bool seenUngiven = false;        // handed in as it was left last time for this same file
    bool taken = false;              // its key is another game's: it is refused, and nobody's
    bool holds = false;              // a player given it may have it
    bool noRoom = false;             // it was given, and the table had no place for its approval
    bool notKept = false;            // it was given, and the storage did not take its approval
    Seal seal = Seal::None;          // how its file stood before anything was done
    Act act = Act::Nothing;          // what was done
};

/* Whether the key of the i-th game is another's. The game an approval names
 * has it; with an approval that kept no name, the one whose file it is; and
 * otherwise the first on the shelf that may be approved, or else the first. */
inline bool keyTaken(const Card* cards, uint8_t count, uint8_t i, const Approvals& approvals) {
    const uint16_t key = GameVisibility::keyOf(cards[i].id);
    if (const char* named = approvals.nameFor(key)) return !sameId(named, cards[i].id);
    const auto claim = [&approvals](const Card& c) {
        return approvals.seal(c.id, c.hash) == Seal::Same ? 2 : c.approvable ? 1 : 0;
    };
    uint8_t owner = i;
    for (uint8_t k = 0; k < count; ++k) {
        if (GameVisibility::keyOf(cards[k].id) != key) continue;
        const int mine = claim(cards[k]), best = claim(cards[owner]);
        if (mine > best || (mine == best && k < owner)) owner = k;
    }
    return owner != i;
}

struct Settled {
    uint8_t upgraded = 0;     // approvals kept from before they covered the file
    bool tookBack = false;    // some game was taken out of the players' lists
    bool kept = false;        // the console's storage holds a table of approvals
    uint8_t places = 0;       // how many more games can be approved
};

/* `console` reads and writes: given(Given&) reads the players' lists,
 * load(Approvals&) and store(const Approvals&) the approvals, takeBack(key)
 * takes a game out of every player's list. store() answers whether the
 * storage took the table.
 *
 * A POWER CUT BETWEEN TWO WRITES. A tick is written by the screen or the
 * command that makes it, and its approval after it, here; a game is taken back
 * by clearing every player's tick and then storing the approvals. So what a
 * cut leaves half done is a tick with no approval or with one for another
 * file, or an approval with no tick. None of them approves a file: the ticks
 * are taken back at the administrator's next look, the approval forgotten.
 * The host test cuts the power after every single write.
 *
 * A STORAGE THAT DOES NOT TAKE THE TABLE, because it is full. A console with
 * no table stored takes its ticks for ones from before approvals, whatever
 * the file is now, so it may do that only once a table is really there. Until
 * then no game is approved, none is any player's, the administrator's look
 * takes every tick back, and no new tick is made (roomFor()), so that a tick
 * found with no table is always an old one. And where an older table stays
 * because a newer was not taken, a game approved only in the newer is taken
 * back at once: the older is what the next start will read. */
template <class Console>
Settled settleShelf(Who who, Card* cards, uint8_t count, Approvals& approvals, Console& console) {
    Settled done;
    Given given;
    console.given(given);
    console.load(approvals);
    done.kept = true;
    if (approvals.upgrade(given)) {
        done.kept = console.store(approvals);
        if (done.kept) done.upgraded = given.count;
        else approvals.clear();
    }
    bool store = approvals.keepOnly(given);   // given to nobody now: forgotten

    for (uint8_t i = 0; i < count; ++i) {
        Card& c = cards[i];
        c.noRoom = false;
        c.taken = keyTaken(cards, count, i, approvals);
        c.seal = c.taken ? Seal::Another : approvals.seal(c.id, c.hash);
        c.act = settle(who, given.holds(GameVisibility::keyOf(c.id)), c.seenUngiven, c.approvable, c.seal);
        if (c.act == Act::Pin) {
            if (done.kept && approvals.pin(c.id, c.hash)) {
                store = true;
            } else {
                c.act = Act::Revoke;
                c.noRoom = done.kept;
            }
        } else if (who == Who::Administrator && c.seal == Seal::Same && approvals.name(c.id)) {
            store = true;
        }
        c.notKept = c.act == Act::Revoke && !done.kept;
    }

    const auto takeBack = [&console, &done](const Card& c) {
        console.takeBack(GameVisibility::keyOf(c.id));
        done.tookBack = true;
    };
    for (uint8_t i = 0; i < count; ++i) {
        if (cards[i].act != Act::Revoke) continue;
        takeBack(cards[i]);
        if (approvals.forget(GameVisibility::keyOf(cards[i].id))) store = true;
    }
    const bool lost = store && !console.store(approvals);
    if (lost) {                // what is stored is still the table from before
        for (uint8_t i = 0; i < count; ++i) {
            if (cards[i].act != Act::Pin) continue;
            cards[i].act = Act::Revoke;
            cards[i].notKept = true;
            takeBack(cards[i]);
        }
        console.load(approvals);
    }
    if (done.tookBack) {       // as the lists say now, not as they were meant to
        given = Given{};
        console.given(given);
    }
    if (lost) approvals.keepOnly(given);   // for the answers below: what no tick stands for opens nothing
    for (uint8_t i = 0; i < count; ++i) {
        Card& c = cards[i];
        c.holds = c.act != Act::Revoke && !c.taken && CardGrant::holds(approvals.seal(c.id, c.hash));
        c.seenUngiven = c.approvable && !c.taken && !given.full && !given.holds(GameVisibility::keyOf(c.id));
    }
    done.places = approvals.places();
    return done;
}

}  // namespace CardGrant
