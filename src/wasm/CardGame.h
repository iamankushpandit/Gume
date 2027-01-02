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
 * A game from a card: what its folder holds and what its listing says.
 *
 * Every console lays a card out the same way (the owner's decision,
 * 2026-12-21):
 *
 *   apps/<id>/game.txt    the listing, below
 *   apps/<id>/game.wasm   the game
 *   apps/<id>/saves/      what the game stores: scores and progress, one
 *                         file a console and player (CardGame::saveName()).
 *                         A game comes with its data and leaves with it:
 *                         nothing of a card game is kept on the console.
 *
 * The listing is the card game's AppMetadata and its GameNeeds in one text
 * file, `key = value` a line, `#` a comment:
 *
 *   format = 1                  this file's format; a newer one is refused
 *   api = 1                     the host API the game was built against
 *   id = flags                  [a-z0-9], 1..15; the folder must be named it
 *   title = Flags
 *   subtitle = Flags of the world.
 *   blurb = Name the country from its flag.
 *   version = 2                 the game's own version, 1..255, shown on its
 *                               opening card; none: none is shown
 *   needs = colour              what it cannot be played without
 *   better-with = nearby        what it is played without
 *   memory = 64                 KB of memory it asks for; the console's cap
 *                               still applies
 *   sha256 = <64 hex digits>    of game.wasm; checked before it is run
 *   publisher = braino-<n>      which of Braino's keys signed it (CardKeys.h)
 *   signature = 1 <128 hex>     the LAST line: a signature of kind 1 over
 *                               every byte before this line (CardSign.h)
 *
 * `needs` and `better-with` take the words a console profile's `plays`
 * takes (host/consoles/) and three more: drawing dragging quick-taps typing
 * colour fast-screen nearby. A need this console has no word for is a need
 * it cannot meet, so the listing is refused; an unknown better-with is
 * passed over.
 *
 * What is signed is the listing's own bytes, exactly as they lie on the card,
 * and its sha256 line ties the game's file to them. So the signature is
 * judged from the very text parsed here, read once: parse() notes where the
 * signature line begins and how often each of the three lines stands, and
 * CardSign::judge() says what it is worth.
 *
 * Pure: no Arduino, no allocation. test/host/card_game_test.cpp.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "hal/PlayAbilities.h"
#include "ui/Lang.h"

namespace CardGame {

constexpr uint8_t FORMAT = 1;
/* 2 added file_read() (5.17). A listing says the lowest number its game needs,
 * so one that does not call it still says 1 and plays on 5.16. 3 added
 * picture() and fill_shapes(); 4 gave consoles nearby their seats and named
 * the table_ calls. */
constexpr uint8_t API = 4;
constexpr size_t ID_MAX = 15;
constexpr size_t LISTING_MAX = 1024;    // a game.txt longer than this is refused unread
constexpr uint16_t MEMORY_DEFAULT_KB = 48;

struct Listing {
    uint8_t format = 0;
    uint8_t api = 0;
    char id[ID_MAX + 1] = "";
    char title[24] = "";
    char subtitle[40] = "";
    char blurb[56] = "";
    uint8_t needs = 0;          // PlayAbilities' bits
    uint8_t betterWith = 0;
    uint16_t memoryKb = MEMORY_DEFAULT_KB;
    uint8_t version = 0;        // 0: the listing states none
    char sha256[65] = "";       // lower-case hex, or empty: no check asked for
    char publisher[33] = "";
    /* The signature line, for CardSign::judge() and nobody else. */
    uint8_t publishers = 0, hashes = 0, signatures = 0;    // how many such lines
    bool signatureLast = false;     // nothing stands after it but one line end
    uint16_t signedBytes = 0;       // what stands before its line: what was signed
    uint16_t signatureAt = 0, signatureLen = 0;            // its value, in the text
};

/* Its listing says that it plays with consoles nearby: only then are the
 * nearby calls made for it (CardCalls::make()). */
inline bool playsNearby(const Listing& l) { return ((l.needs | l.betterWith) & PlayAbilities::NEARBY) != 0; }

enum class Verdict : uint8_t {
    Ok,
    TooLong,        // the file is over LISTING_MAX
    NoFormat,       // no `format` line
    NewerFormat,    // written for a later console
    NewerApi,       // built against a host API this console does not have
    BadId,          // missing, too long, or not [a-z0-9]
    WrongFolder,    // the folder is not named after the id
    NoTitle,
    UnknownNeed,    // `needs` names something this console has no word for
    BadHash,        // `sha256` is not 64 hex digits
    BadLine,        // a line that is neither blank, a comment nor key = value
    WrongFile,      // `sha256` is not game.wasm's: judged by discovery, which reads the file
    BadSignature,   // says one of Braino's keys signed it, and that does not hold: CardSign::refuses()
};

/* English; a screen draws it through Lang::tr(). */
constexpr const char* why(Verdict v) {
    switch (v) {
        case Verdict::Ok: return "";
        case Verdict::TooLong: return Lang::key("Its listing is too long");
        case Verdict::NoFormat: return Lang::key("Its listing does not say its format");
        case Verdict::NewerFormat: return Lang::key("It was made for a newer Braino!");
        case Verdict::NewerApi: return Lang::key("It was made for a newer Braino!");
        case Verdict::BadId: return Lang::key("Its listing has no proper name");
        case Verdict::WrongFolder: return Lang::key("Its folder has the wrong name");
        case Verdict::NoTitle: return Lang::key("Its listing has no title");
        case Verdict::UnknownNeed: return Lang::key("It needs something this console does not know");
        case Verdict::BadHash: return Lang::key("Its listing is damaged");
        case Verdict::BadLine: return Lang::key("Its listing is damaged");
        case Verdict::WrongFile: return Lang::key("Its file is not the one its listing names");
        case Verdict::BadSignature: return Lang::key("Changed after it was signed. Copy it again.");
    }
    return "";
}

namespace detail {

constexpr bool blank(char c) { return c == ' ' || c == '\t' || c == '\r'; }

inline bool same(const char* a, size_t n, const char* word) {
    return strlen(word) == n && memcmp(a, word, n) == 0;
}

/* Copies [from, from+n) into dst, cut to fit; false if it had to cut. */
inline bool take(char* dst, size_t cap, const char* from, size_t n) {
    const bool fits = n < cap;
    const size_t copy = fits ? n : cap - 1;
    memcpy(dst, from, copy);
    dst[copy] = '\0';
    return fits;
}

inline bool number(const char* from, size_t n, uint32_t& out) {
    if (n == 0 || n > 6) return false;
    uint32_t v = 0;
    for (size_t i = 0; i < n; ++i) {
        if (from[i] < '0' || from[i] > '9') return false;
        v = v * 10 + static_cast<uint32_t>(from[i] - '0');
    }
    out = v;
    return true;
}

/* One word of `needs` / `better-with`; 0 if this console has no such word. */
inline uint8_t ability(const char* w, size_t n) {
    if (same(w, n, "drawing")) return PlayAbilities::DRAWING;
    if (same(w, n, "dragging")) return PlayAbilities::DRAGGING;
    if (same(w, n, "quick-taps")) return PlayAbilities::QUICK_TAPS;
    if (same(w, n, "typing")) return PlayAbilities::TYPING;
    if (same(w, n, "colour")) return PlayAbilities::COLOUR;
    if (same(w, n, "fast-screen")) return PlayAbilities::FAST_SCREEN;
    if (same(w, n, "nearby")) return PlayAbilities::NEARBY;
    return 0;
}

/* The words of a value as bits; false if one is unknown and `strict`. */
inline bool abilities(const char* v, size_t n, bool strict, uint8_t& out) {
    out = 0;
    size_t i = 0;
    while (i < n) {
        while (i < n && blank(v[i])) ++i;
        size_t start = i;
        while (i < n && !blank(v[i])) ++i;
        if (i == start) break;
        const uint8_t bit = ability(v + start, i - start);
        if (bit == 0 && strict) return false;
        out |= bit;
    }
    return true;
}

constexpr bool idChar(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }

}   // namespace detail

/* Whether `id` may name a card game and its folder. */
inline bool validId(const char* id) {
    if (id == nullptr || id[0] == '\0') return false;
    size_t n = 0;
    for (; id[n] != '\0'; ++n) {
        if (n >= ID_MAX || !detail::idChar(id[n])) return false;
    }
    return true;
}

/* Reads a game.txt of `len` bytes found in the folder named `folder`. On
 * anything but Ok, `out` is not to be used. */
inline Verdict parse(const char* text, size_t len, const char* folder, Listing& out) {
    using namespace detail;
    out = Listing();
    if (len > LISTING_MAX) return Verdict::TooLong;
    bool sawFormat = false;
    size_t at = 0;
    while (at < len) {
        size_t end = at;
        while (end < len && text[end] != '\n') ++end;
        const size_t line = at;
        size_t a = at, b = end;
        at = end + 1;
        while (a < b && blank(text[a])) ++a;
        while (b > a && blank(text[b - 1])) --b;
        if (a == b || text[a] == '#') continue;
        size_t eq = a;
        while (eq < b && text[eq] != '=') ++eq;
        if (eq == b) return Verdict::BadLine;
        size_t ke = eq;
        while (ke > a && blank(text[ke - 1])) --ke;
        size_t vs = eq + 1;
        while (vs < b && blank(text[vs])) ++vs;
        const char* key = text + a;
        const size_t kn = ke - a;
        const char* val = text + vs;
        const size_t vn = b - vs;
        uint32_t num = 0;
        if (same(key, kn, "format")) {
            if (!number(val, vn, num) || num == 0) return Verdict::NoFormat;
            if (num > FORMAT) return Verdict::NewerFormat;
            out.format = static_cast<uint8_t>(num);
            sawFormat = true;
        } else if (same(key, kn, "api")) {
            if (!number(val, vn, num)) return Verdict::BadLine;
            if (num > API) return Verdict::NewerApi;
            out.api = static_cast<uint8_t>(num);
        } else if (same(key, kn, "id")) {
            if (!take(out.id, sizeof(out.id), val, vn)) return Verdict::BadId;
        } else if (same(key, kn, "title")) {
            take(out.title, sizeof(out.title), val, vn);
        } else if (same(key, kn, "subtitle")) {
            take(out.subtitle, sizeof(out.subtitle), val, vn);
        } else if (same(key, kn, "blurb")) {
            take(out.blurb, sizeof(out.blurb), val, vn);
        } else if (same(key, kn, "needs")) {
            if (!abilities(val, vn, true, out.needs)) return Verdict::UnknownNeed;
        } else if (same(key, kn, "better-with")) {
            abilities(val, vn, false, out.betterWith);
        } else if (same(key, kn, "memory")) {
            if (!number(val, vn, num) || num == 0 || num > 0xFFFF) return Verdict::BadLine;
            out.memoryKb = static_cast<uint16_t>(num);
        } else if (same(key, kn, "version")) {
            if (!number(val, vn, num) || num == 0 || num > 0xFF) return Verdict::BadLine;
            out.version = static_cast<uint8_t>(num);
        } else if (same(key, kn, "sha256")) {
            if (vn != 64) return Verdict::BadHash;
            for (size_t i = 0; i < vn; ++i) {
                const char c = val[i];
                if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return Verdict::BadHash;
            }
            take(out.sha256, sizeof(out.sha256), val, vn);
            if (out.hashes < 0xFF) ++out.hashes;
        } else if (same(key, kn, "publisher")) {
            take(out.publisher, sizeof(out.publisher), val, vn);
            if (out.publishers < 0xFF) ++out.publishers;
        } else if (same(key, kn, "signature")) {
            if (out.signatures < 0xFF) ++out.signatures;
            out.signedBytes = static_cast<uint16_t>(line);
            out.signatureAt = static_cast<uint16_t>(vs);
            out.signatureLen = static_cast<uint16_t>(vn);
            out.signatureLast = end + 1 >= len;
        }
        /* A key this console does not know is a later format's, and is
         * passed over: `format` is what refuses a file it cannot read. */
    }
    if (!sawFormat) return Verdict::NoFormat;
    if (!validId(out.id)) return Verdict::BadId;
    if (folder != nullptr && strcmp(folder, out.id) != 0) return Verdict::WrongFolder;
    if (out.title[0] == '\0') return Verdict::NoTitle;
    /* What a game is better with never includes what it needs. */
    out.betterWith = static_cast<uint8_t>(out.betterWith & ~out.needs);
    return Verdict::Ok;
}

/* A file in a game's saves/ folder. A player's: "<device>-<player><what>.sav",
 * where `player` is four hex digits and `what` says which of the things a
 * game keeps it is ('0'..'3' a slot of its own, 's' its best score). The
 * console's, for a game across consoles, which belongs to the console and
 * not a player: `what` 'c', "<device>-c.sav", and `player` is not used.
 *
 * `device` is Board::deviceId() -- generated, never a MAC -- and `player`
 * Board::playerCardId(): a number the console drew for that player, kept
 * with the player's other keys, so it moves with them when a player before
 * them is removed and is gone when they are. It is not the slot, which is
 * handed to the next player, and it is never a name: no name is ever
 * written to a card (the owner's rule). 0 is no player. False if it does
 * not fit `cap`. */
inline bool saveName(char* out, size_t cap, const char* device, uint16_t player, char what) {
    if (out == nullptr || device == nullptr || device[0] == '\0') return false;
    const bool known = (what >= '0' && what <= '9') || (what >= 'a' && what <= 'z');
    if (!known) return false;
    if (what != 'c' && player == 0) return false;
    const size_t n = strlen(device);
    if (n + 11 > cap) return false;      // "-PPPPw.sav" and the terminator
    for (size_t i = 0; i < n; ++i) {
        const char c = device[i];
        const bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-';
        if (!ok) return false;
    }
    memcpy(out, device, n);
    size_t at = n;
    out[at++] = '-';
    if (what != 'c') {
        static const char DIGITS[] = "0123456789abcdef";
        for (int shift = 12; shift >= 0; shift -= 4) out[at++] = DIGITS[(player >> shift) & 0xF];
    }
    out[at++] = what;
    memcpy(out + at, ".sav", 5);
    return true;
}

}   // namespace CardGame
