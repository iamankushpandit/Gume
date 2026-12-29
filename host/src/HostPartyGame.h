// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * One of party mode's own games, as HostParty.cpp drives it.
 *
 * A party game is played on the television with phones as the controllers.
 * The controller around it (HostParty.cpp) does everything they have in
 * common -- choosing a game, the lobby, who leads, the join code, the
 * buttons, the running scores and the final table -- and a game does only
 * its own rounds. Adding a game is one more of these and one line in
 * HostParty.cpp's list; nothing else changes, the phone page included,
 * which draws a game's controls from the fields the game sends.
 *
 * Rules every game keeps:
 *  - **The console's clock decides.** Timers run on Ctx::now, never on a
 *    phone's clock, and a message is applied when it arrives.
 *  - **A phone that drops keeps its seat** (engine/PartyRoom.h), so a game
 *    asks the room who is connected each round rather than remembering a
 *    list, and a player who joins late plays from the next round.
 *  - **Words are the console's language.** Every word a game shows or
 *    sends goes through Lang::tr() as it is composed, never stored
 *    translated: title() and howTo() return the English, marked with
 *    Lang::key() so the tools find it, and the controller translates them;
 *    status(), phone(), choosing(), choices() and notes compose with
 *    Lang::tr() and fmt(). jsonText() turns what is sent into UTF-8. A word
 *    a player types or is checked against stays English (englishWords()).
 *  - **Text from a phone is shown as text.** The page puts it in with
 *    textContent; the television draws it in FreeSans. It is cut to
 *    printable ASCII before a game sees it.
 */

#include "HostStage.h"
#include "engine/PartyRoom.h"

#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace HostParty {

struct Ctx {
    Party::Room& room;
    uint32_t now;
    std::mt19937& rng;
    int* points;                  // this game's running totals, a seat each
    void (*sendTo)(int seat, const std::string& json);
    bool repaint = false;         // the television's picture changed
    bool tell = false;            // what the phones show changed
    bool small = false;           // only paintDelta() has something to draw

    void changed() { repaint = tell = true; }
    /* A word to one phone alone: "Too close to the real answer", "Close!". */
    void note(int seat, const std::string& text);
    bool connected(int seat) const { return room.valid(seat) && room.player(seat).connected; }
    const char* name(int seat) const { return room.valid(seat) ? room.player(seat).name : ""; }
};

class Game {
public:
    virtual ~Game() = default;
    virtual const char* id() const = 0;
    virtual const char* title() const = 0;
    virtual const char* howTo() const = 0;   // a sentence or two, for the lobby
    /* The game's words -- what is drawn, guessed, typed or bluffed -- are
     * English whatever the console's language, because a phone types them
     * and they are checked against English lists. The lobby says so. */
    virtual bool englishWords() const { return false; }
    /* Players connected before Start does anything. */
    virtual int minPlayers() const { return 1; }

    /* A choice to make before the game starts -- which quiz, how hard. While
     * choosing() is not empty the lobby asks it of the leader, offering
     * choices(), and Start waits. Most games have none. */
    virtual std::string choosing() const { return std::string(); }
    virtual std::vector<std::string> choices() const { return {}; }
    virtual void choose(int i) { (void)i; }
    /* One choice back. False when there is none to take back, which is the
     * list of games. */
    virtual bool unchoose() { return false; }
    /* The game was picked from the list again: every choice afresh. */
    virtual void resetChoices() {}

    /* A new game: scores are zero, rounds begin. */
    virtual void start(Ctx& ctx) = 0;
    /* "g <verb> <arg>" from a seated phone. */
    virtual void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) = 0;
    virtual void tick(Ctx& ctx) = 0;
    virtual bool over() const = 0;
    /* The leader asked to move on (the Next button). */
    virtual void skip(Ctx& ctx) { (void)ctx; }
    virtual bool canSkip() const { return true; }
    /* It was ended in the middle: points earned and not yet given. */
    virtual void ended(Ctx& ctx) { (void)ctx; }

    /* One line under the title: the round, and the seconds left. */
    virtual std::string status(const Ctx& ctx) const = 0;
    /* This seat's controls, as JSON fields appended after a comma: the page
     * reads "phase" and whatever that phase needs. */
    virtual void phone(const Ctx& ctx, int seat, std::string& json) const = 0;
    /* The television, between the bands: x, y, w, h in logical pixels. */
    virtual void paint(const Ctx& ctx, HostStage::Canvas& c, float x, float y, float w, float h) = 0;
    /* Something small changed (a stroke): draw just that, or say no and the
     * whole picture is drawn again. */
    virtual bool paintDelta(const Ctx& ctx, HostStage::Canvas& c) {
        (void)ctx;
        (void)c;
        return false;
    }
};

Game& mapGame();
Game& drawGame();
Game& bluffGame();
Game& spellGame();
Game& raceGame();
Game& moreGame();
Game& namesGame();
Game& quizGame();

/* The world map as SVG, for the phones (served as /map.svg). */
std::string mapSvg();

/* JSON helpers the games share. jsonText() quotes text in the firmware's
 * encoding (Lang::tr()) as UTF-8. */
std::string jsonText(const std::string& s);
/* printf into a string: fmt(Lang::tr("Round %d of %d"), round, rounds). */
std::string fmt(const char* format, ...) __attribute__((format(printf, 1, 2)));
/* Printable ASCII only, spaces squeezed, at most `max` characters. */
std::string cleanText(const std::string& s, size_t max);
/* Whole seconds left until `until`, never below 0. */
int secondsLeft(uint32_t now, uint32_t until);

}   // namespace HostParty
