// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* Relative, so the host test finds it with only -I src/games: header-only,
 * for Lang::Words. */
#include "../ui/Lang.h"

/* MicroPoly, as rules and nothing else.
 *
 * A property-trading board game on a small ring: buy streets, collect rent,
 * build houses, and keep enough money to pay your way. Every name, square and
 * card here is MicroPoly's own.
 *
 * Like LudoRules, this is pure C++ with no drawing, no touch, no clock and no
 * Arduino. Everything is a function of a flat State, a seed and the choices
 * players make, so a second console computes exactly the same game from
 * exactly the same inputs -- and test/host/micropoly_rules_test.cpp can play
 * thousands of games off the device.
 *
 * ------------------------------------------------------------------------
 * The dice and the Lucky cards are functions, not generators
 * ------------------------------------------------------------------------
 * Roll number k is dice(seed, k) and the Lucky deck's order comes from the
 * seed too. Nothing is drawn from a stream only one console can see, so a
 * console across the room only needs to be told what a player CHOSE -- roll,
 * buy, pass, build, pay the fine, end the turn -- and works out everything
 * that follows: where the token lands, what it costs, which card turns up.
 *
 * ------------------------------------------------------------------------
 * The rules, as played here
 * ------------------------------------------------------------------------
 *   - 24 squares. Corners: Start (collect PASS_START for passing or landing),
 *     Jail (just visiting), Rest (collect the pot) and Go to Jail.
 *   - Sixteen streets in eight colour pairs, two Lucky squares and two Toll
 *     squares. A Toll is paid into the pot; landing on Rest collects it.
 *   - Land on a street nobody owns: buy it at its price, or pass. Short of
 *     the price, a player may borrow on their streets first and then buy it,
 *     on the same turn. There is no auction -- a young player should not
 *     have to bid against a computer.
 *   - Land on somebody else's street: pay rent. Rent doubles when the owner
 *     has both streets of the colour; houses multiply it further.
 *   - Owning both streets of a colour lets you build, up to three houses and
 *     then a tower, evenly: neither street may get two ahead of the other.
 *   - Doubles roll again. A third double in a row goes straight to Jail.
 *   - In Jail: pay the fine before rolling, or roll for doubles. Doubles walk
 *     out (and do not roll again); a third miss pays the fine and walks out.
 *   - The bank lends on a street: mortgage it for half its price, and pay
 *     that back with ten percent on top (MORTGAGE_INTEREST) to lift the
 *     mortgage. A mortgaged street collects no rent, its colour cannot be
 *     built on, and a street with a house on its colour cannot be mortgaged.
 *   - Owe more than you have and the bank raises it for you: houses first, at
 *     half what they cost, then mortgages on your streets, cheapest first. If
 *     that is still not enough, you are out, and whatever money you had goes
 *     to whoever you owed.
 *   - The last player standing wins. A Short game also ends after
 *     SHORT_ROUNDS rounds, and the richest player -- money plus what their
 *     streets and houses cost -- wins it.
 */
namespace Mp {

constexpr uint8_t SQUARES = 24;
constexpr uint8_t MAX_PLAYERS = 4;
constexpr uint8_t GROUPS = 8;
constexpr uint8_t NOBODY = 0xFF;
constexpr uint8_t NO_SQUARE = 0xFF;

constexpr uint8_t START = 0;
constexpr uint8_t JAIL = 6;
constexpr uint8_t REST = 12;
constexpr uint8_t GO_TO_JAIL = 18;

constexpr int32_t START_CASH = 1000;
constexpr int32_t PASS_START = 100;
constexpr int32_t TOLL = 75;
constexpr int32_t FINE = 50;
/** Three houses, then a tower. */
constexpr uint8_t MAX_LEVEL = 4;
/* Rent as a multiple of a street's base rent (a tenth of its price), by the
 * number of houses; level 0 doubles for a full colour instead. Flattened in
 * 5.16.0 from {1, 5, 15, 40, 60}: a tower on Moon Plaza charged $1,320 and
 * three houses $880 against a $1,000 start, so one landing ended a player.
 * 3,000 simulated three-player games: 85% of outs were one debt worth most
 * of everything the player had, and the next player went out 11 rounds
 * after the first tower. With this curve it is 65% and 28 rounds. More
 * starting money was tried and made it worse: towers came sooner. */
constexpr uint8_t RENT_TIMES[MAX_LEVEL + 1] = {1, 4, 10, 20, 30};
constexpr uint8_t SHORT_ROUNDS = 15;
constexpr uint8_t LUCKY_CARDS = 16;
/** Percent on top of the loan, to lift a mortgage. */
constexpr int32_t MORTGAGE_INTEREST = 10;

enum class Kind : uint8_t { Start, Street, Lucky, Toll, Jail, Rest, GoToJail };

struct Square {
    Kind kind;
    uint8_t group;     // a street's colour, 0..7; 0xFF otherwise
    uint16_t price;    // a street's price, 0 otherwise
    const char* name;  // its full name, for the deed card
    const char* shortName;   // ten characters at most, for the panel
};

/* Whose names the streets carry. Only names change: every price, colour and
 * rule is the same in each, so two consoles with different names still play
 * one game. Each colour pair is two places that border each other. */
enum class Names : uint8_t {
    Classic = 0,   // Vepoly's own: Pebble Path to Moon Plaza
    UsEast,        // Eastern time
    UsCentral,     // Central time
    UsWest,        // Mountain, Pacific, Alaska and Hawaii time
    India,
};
constexpr uint8_t NAME_SETS = 5;
/** The set the streets are called by from now on. Display only. */
void useNames(Names names);
Names currentNames();
/* Which set suits a clock `standardMinutes` east of UTC -- its offset with
 * any summer hour taken off: the US's four zones and India's. Anything else,
 * including a clock never set (0), keeps Vepoly's own names. */
Names namesForOffset(int16_t standardMinutes);

/** The square at `index`, 0..23, counted the way tokens travel. */
const Square& square(uint8_t index);
/** What one house (or the tower) costs on a street of `group`. */
uint16_t houseCost(uint8_t group);
/** The other street of a street's colour. */
uint8_t partner(uint8_t street);

/* Where a turn is.
 *
 *   Roll    the player to move must roll -- or, in Jail, may pay the fine
 *   Buy     the roll landed on a street nobody owns and they can afford it
 *   After   the roll is resolved: build, then End -- or Roll again on doubles
 *   Over    the game is finished */
enum class Phase : uint8_t { Roll, Buy, After, Over };

/* One game. Flat, fixed-size and copyable: small enough to save to NVS as it
 * stands and for the computer to judge a choice on. */
struct State {
    int32_t cash[MAX_PLAYERS];
    uint8_t pos[MAX_PLAYERS];
    /* 0 when free; 1..3 while in Jail, counting the tries made so far + 1. */
    uint8_t jail[MAX_PLAYERS];
    uint8_t players;          // 2..4 seats, numbered from 0
    uint8_t alive;            // bit per seat still in the game
    uint8_t owner[SQUARES];   // NOBODY, or the seat that owns it
    uint8_t level[SQUARES];   // houses on a street, MAX_LEVEL for a tower
    uint8_t turn;
    Phase phase;
    uint8_t doubles;          // doubles in a row this turn
    bool again;               // After: the roll was doubles, roll again
    uint8_t dice[2];          // the last roll, 0 before the first
    uint16_t rolls;           // dice rolled so far: the index of the next roll
    uint8_t luckyDrawn;       // Lucky cards turned over so far
    int32_t pot;              // Tolls paid in, waiting on Rest
    uint16_t round;           // 1 and up
    uint8_t roundLimit;       // 0 for none
    uint8_t winner;           // NOBODY until over
    uint32_t mortgaged;       // bit per square: a street the bank holds a loan on
    uint8_t outRound[MAX_PLAYERS];   // the round a player went out in; 0 while in
    /* What a player who went out had when the debt arrived, before the bank
     * sold or lent anything: its cash, and its streets and houses at what
     * they cost less what was already borrowed on them (property()). */
    int32_t outCash[MAX_PLAYERS];
    int32_t outProperty[MAX_PLAYERS];
};

/* The choices a player makes. Everything else follows from the rules. The
 * numbers are what goes on the air in a game across consoles, so they never
 * change. */
enum class Act : uint8_t {
    None = 0,
    Roll = 1,
    PayFine = 2,
    Buy = 3,
    Pass = 4,
    Build = 5,    // `square` says where
    End = 6,
    /* Mortgage a street, and lift the mortgage. A game on one console only:
     * Net::decode() does not take them, so they never go on the air. */
    Mortgage = 7,
    Unmortgage = 8,
};

/* What a choice did, for the screen to animate and announce. */
struct Event {
    uint8_t player = NOBODY;
    uint8_t dice[2] = {0, 0};
    uint8_t from = NO_SQUARE;     // where the token set out
    uint8_t steps = 0;            // squares walked forward, for the hop
    uint8_t landed = NO_SQUARE;   // where the move ended
    bool passedStart = false;
    bool jailed = false;          // went to Jail this choice
    bool freed = false;           // walked out of Jail
    int8_t card = -1;             // the Lucky card turned over, or -1
    uint8_t paidTo = NOBODY;      // rent went to this seat
    int32_t paid = 0;             // money paid out this choice (rent, toll, fine, card)
    int32_t got = 0;              // money taken in this choice
    bool bought = false;
    bool built = false;
    bool sold = false;            // the bank sold or mortgaged something to cover a debt
    bool mortgaged = false;       // Mortgage: the street the loan is on is `landed`
    bool unmortgaged = false;     // Unmortgage: likewise
    uint8_t outPlayer = NOBODY;   // a seat that went out
    /* Why it went out, for the news: what it owed and to whom (NOBODY: the
     * bank or the pot), and how far short it still was after the bank had
     * sold every house and lent on every street it had. */
    int32_t outOwed = 0;
    uint8_t outOwedTo = NOBODY;
    int32_t outShort = 0;
    /* What it had when the debt arrived: State::outCash / outProperty. */
    int32_t outCash = 0;
    int32_t outProperty = 0;
    /* What the bank did to raise a debt this choice, and for whom. */
    uint8_t raisedFor = NOBODY;
    uint8_t housesSold = 0;
    uint8_t loansTaken = 0;
    int32_t raised = 0;
    bool over = false;
};

/* A fresh game for `players` seats (2..4). `first` moves first; `roundLimit`
 * is SHORT_ROUNDS or 0. */
void reset(State& s, uint8_t players, uint8_t first, uint8_t roundLimit);

/** Die k of the game seeded with `seed`: two of them per roll, 1..6 each. */
void dice(uint32_t seed, uint16_t roll, uint8_t out[2]);
/** The Lucky card turned over `draw`-th: 0..LUCKY_CARDS-1. */
uint8_t luckyCard(uint32_t seed, uint8_t draw);
/** The words on a Lucky card, through `tr` (the game passes Lang::tr): a
 *  card that names a street names it in the same words. The text lives
 *  until the next call. */
const char* luckyText(uint8_t card, Lang::Words tr = Lang::asIs);
uint32_t mix(uint32_t x);

/* May the player to move make this choice now? The one legality test the
 * buttons, the computer and every choice from the air go through. */
bool legal(const State& s, Act act, uint8_t square = NO_SQUARE);
/* Make it. False, and nothing changed, if it was not legal. */
bool apply(State& s, uint32_t seed, Act act, uint8_t square, Event& out);

/** Rent owed on landing on `street` as it stands; 0 when unowned. */
int32_t rent(const State& s, uint8_t street);
/** Does `player` own both streets of `group`? */
bool ownsGroup(const State& s, uint8_t player, uint8_t group);
/** Can the player to move build on `street` right now? */
bool canBuild(const State& s, uint8_t street);
inline bool isMortgaged(const State& s, uint8_t q) { return q < SQUARES && ((s.mortgaged >> q) & 1U); }
/** What the bank lends on a street, and what lifting the loan costs. */
int32_t mortgageValue(uint8_t street);
int32_t liftCost(uint8_t street);
/** Can the player to move mortgage `street` now, or lift its mortgage? */
bool canMortgage(const State& s, uint8_t street);
bool canUnmortgage(const State& s, uint8_t street);
/** What the bank would lend `player` on every street it could borrow on. */
int32_t loanRoom(const State& s, uint8_t player);
/** Money plus what streets and houses cost: who wins a Short game. */
int32_t worth(const State& s, uint8_t player);
/* A player's streets and houses at what they cost, less what is borrowed on
 * them: worth() without the cash. */
int32_t property(const State& s, uint8_t player);
inline bool isAlive(const State& s, uint8_t p) { return (s.alive >> p) & 1; }
uint8_t aliveCount(const State& s);

/* ---- the computer player ------------------------------------------------ */

/* The choice the player to move should make, by a few plain rules: pay out
 * of Jail when rich, buy what it can afford with something to spare, build
 * when it can, lift a mortgage when well off, then end. It never mortgages
 * for itself: the bank does that when it owes. Deterministic in (s, seed). */
Act botChoose(const State& s, uint32_t seed, uint8_t& square);

/* ---- two consoles ------------------------------------------------------
 *
 * In the nearby service's turn a choice is `from` = the Act's number (1..6)
 * and `to` = the square (or 0). Ply 0 with from 0 is a console's presence.
 * Neither can be the service's reserved 63-and-63. */
namespace Net {
inline bool decode(uint8_t from, uint8_t to, Act& act, uint8_t& square) {
    if (from < static_cast<uint8_t>(Act::Roll) || from > static_cast<uint8_t>(Act::End)) return false;
    act = static_cast<Act>(from);
    square = act == Act::Build ? to : NO_SQUARE;
    return act != Act::Build || to < SQUARES;
}
inline void encode(Act act, uint8_t square, uint8_t& from, uint8_t& to) {
    from = static_cast<uint8_t>(act);
    to = act == Act::Build ? square : 0;
}
/** Both consoles' seed: the session and both tags, in an order neither chose. */
uint32_t tableSeed(uint8_t session, const char* a, const char* b);
}   // namespace Net

}   // namespace Mp
