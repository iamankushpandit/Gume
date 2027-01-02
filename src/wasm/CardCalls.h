// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#if GUME_CARD_GAMES

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* EVERY CALL A CARD GAME CAN MAKE, IN ONE TABLE.
 *
 * A card game has its own memory and its own folder on the card and nothing
 * else: whatever more it needs it asks for with one of these calls, and the
 * console does it and hands back the answer, never a place in the console's
 * memory, a file's path, a setting, a player's name, the network or the radio.
 *
 * A call's number is its place here and its place in wasm/braino.h, which
 * is the description a game is written against; tools/check_privacy.py
 * holds the two to each other, name by name and in order. So a new call goes
 * at the end of both, under a new API number, and none is moved or taken
 * away: a game already on somebody's card calls by number.
 *
 * What runs the game is not known to a call. It is handed the numbers the
 * game gave, and the game's memory as a Guest; a number that means a place
 * in the game is only ever used through that. The drawing calls are in
 * WasmDraw.cpp and the rest in WasmPlay.cpp.
 *
 * A row says what kind of call it is, and which of its numbers is a place in
 * the game, how much lies there and which way the bytes go. make() holds
 * every such place to the game's own before a line of the call runs, so a
 * call is checked because of how it is written down and not because whoever
 * wrote it thought of it. tools/check_card_door.py refuses a row that says
 * less, and docs/CARD-GAME-CALLS.md says each call in plain words. */
namespace CardCalls {

class Guest {
public:
    virtual ~Guest() = default;
    /* Whether all `n` bytes from `at` are the game's, its fixed data
     * included. It fetches nothing. */
    virtual bool holds(uint32_t at, uint32_t n) const = 0;
    /* `n` bytes of the game's, its fixed data included, which may have to be
     * fetched from the card. False if any of them is outside. */
    virtual bool read(uint32_t at, void* dst, uint32_t n) = 0;
    /* The same bytes in place, where the game may write; null for anything
     * else, its fixed data included. */
    virtual uint8_t* memory(uint32_t at, uint32_t n) = 0;

    bool write(uint32_t at, const void* src, uint32_t n);

    /* Ends the game: for numbers no game that works would give. A call
     * returns with this, and what it returns is then not looked at. */
    int32_t stop(const char* why) { why_ = why; return 0; }
    int32_t outside() { return stop("[trap] out of bounds memory access"); }
    const char* stopped() const { return why_; }   // null while all is well

private:
    const char* why_ = nullptr;
};

/* What a call is for. A call of no kind is refused by check_card_door.py. */
enum class Kind : uint8_t { Draw, Input, OwnFiles, Feedback, Nearby, AboutTheConsole, Bench };

/* `sig`: v or i for what it answers, then in brackets an i for each number.
 * A number that is a place in the game is written r (the console reads
 * there) or w (it writes there) in place of the i, and always with how much:
 *
 *   w12        12 bytes
 *   r12#<4096  12 bytes for each one the NEXT number counts, 4096 at most;
 *              that next number is the # and has no i of its own
 *   r2@        2 bytes for each pixel of the two numbers before it, across
 *              and down
 *
 * More than the most is for the call to answer; what is checked is what it
 * will look at. A w lies in the memory the game can change, and an r there
 * or among its fixed data, where it may be in two pieces of the file or in
 * none just now: a call reads it through Guest::read(), a little at a time,
 * and keeps none of it. */
struct Link {
    const char* name;
    const char* sig;
    int32_t (*fn)(Guest& g, const int32_t* a);
    Kind kind;
    int8_t no = 0;   // what a Nearby one answers a game that may not ask
};

constexpr int MOST_NUMBERS = 7;

/* Makes the call, once every place it was handed is the game's own. What it
 * answers means nothing when g.stopped(). `nearby`: the game's listing says
 * that it plays with consoles nearby. One that does not say so is told that
 * there is nobody, and sends nothing. */
int32_t make(const Link& call, Guest& g, const int32_t* a, bool nearby);

/* The call's shape with every number an i, which is all an interpreter
 * needs to know: "v(iiiii)". */
constexpr size_t PLAIN = MOST_NUMBERS + 4;
int plain(const Link& call, char (&out)[PLAIN]);   // and how many numbers

extern const Link CALLS[];
extern const size_t COUNT;

/* Whether wasm3's error says that a game.wasm asks for a call as it was in an
 * earlier Braino!: one taken out, or one that takes other numbers now. Its
 * listing has been read by then, so it is not one from a later. */
inline bool fromEarlier(const char* error) {
    return error && (!strcmp(error, "missing imported function") || !strcmp(error, "function signature mismatch"));
}

}  // namespace CardCalls

/* A call, as WasmDraw.cpp and WasmPlay.cpp write one: `a` is the numbers the
 * game gave. One that answers nothing answers 0. */
#define CARD_CALL(name) int32_t call_##name([[maybe_unused]] CardCalls::Guest& g, [[maybe_unused]] const int32_t* a)

namespace WasmRun {
int32_t call_screen_w(CardCalls::Guest& g, const int32_t* a);
int32_t call_screen_h(CardCalls::Guest& g, const int32_t* a);
int32_t call_millis(CardCalls::Guest& g, const int32_t* a);
int32_t call_fill_rect(CardCalls::Guest& g, const int32_t* a);
int32_t call_fill_rects(CardCalls::Guest& g, const int32_t* a);
int32_t call_button(CardCalls::Guest& g, const int32_t* a);
int32_t call_line(CardCalls::Guest& g, const int32_t* a);
int32_t call_fill_circle(CardCalls::Guest& g, const int32_t* a);
int32_t call_blit(CardCalls::Guest& g, const int32_t* a);
int32_t call_sprite(CardCalls::Guest& g, const int32_t* a);
int32_t call_text(CardCalls::Guest& g, const int32_t* a);
int32_t call_touch(CardCalls::Guest& g, const int32_t* a);
int32_t call_keys(CardCalls::Guest& g, const int32_t* a);
int32_t call_log(CardCalls::Guest& g, const int32_t* a);
int32_t call_mark(CardCalls::Guest& g, const int32_t* a);
int32_t call_file_read(CardCalls::Guest& g, const int32_t* a);
int32_t call_store_load(CardCalls::Guest& g, const int32_t* a);
int32_t call_store_save(CardCalls::Guest& g, const int32_t* a);
int32_t call_table_load(CardCalls::Guest& g, const int32_t* a);
int32_t call_table_save(CardCalls::Guest& g, const int32_t* a);
int32_t call_table_clear(CardCalls::Guest& g, const int32_t* a);
int32_t call_score_get(CardCalls::Guest& g, const int32_t* a);
int32_t call_score_best(CardCalls::Guest& g, const int32_t* a);
int32_t call_sound(CardCalls::Guest& g, const int32_t* a);
int32_t call_light(CardCalls::Guest& g, const int32_t* a);
int32_t call_random(CardCalls::Guest& g, const int32_t* a);
int32_t call_go_home(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_count(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_seat(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_label(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_seed(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_table(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_invite(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_invite_for_us(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_take_join(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_publish(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_end(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_stop(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_stop_later(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_turn_from(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_silent_ms(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_away_ms(CardCalls::Guest& g, const int32_t* a);
int32_t call_near_fresh_session(CardCalls::Guest& g, const int32_t* a);
int32_t call_picture(CardCalls::Guest& g, const int32_t* a);
int32_t call_fill_shapes(CardCalls::Guest& g, const int32_t* a);
}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
