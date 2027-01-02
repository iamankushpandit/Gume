// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "wasm/CardGrant.h"
#include "wasm/CardSign.h"

/* WebAssembly apps as files -- the SPIKE's one platform interface.
 *
 * Apps live in one folder, "apps": on an ESP32 board the SD card's /apps,
 * or the data partition's when there is no card (`wasm-put` writes one over
 * the cable, on a bench); on the Linux platform the host's data directory's apps/ (or
 * $BRAINO_APPS). Each app is a folder, apps/<id>/ (CardGame.h); a bare
 * <name>.wasm is a bench's alone (CardBench.h). On a bench, its performance
 * log is <name>.log, which `wasm log` on the serial console reads out; a
 * product image keeps no log. The log is
 * beside the app, except on the 4-inch board's spike build, which mounts the
 * card only while it reads an app and keeps the log on the data partition
 * (WasmFilesEsp32.cpp says why).
 *
 * One implementation per platform: WasmFilesEsp32.cpp (SD) and
 * host/src/HostWasmFiles.cpp. Like the rest of src/wasm/, compiled only into
 * an image built with GUME_CARD_GAMES. */
namespace WasmFiles {

/* Where the apps folder is, for the log: "SD:/apps", a host path. */
const char* where();

/* False when there is no folder to look in (no card). */
bool available();

/* Calls `visit` with each <name>.wasm (name without the extension) and its
 * size in bytes. */
void forEach(void (*visit)(const char* name, uint32_t bytes, void* ctx), void* ctx);
/* Where the last read() found its file. */
const char* lastReadFrom();
/* Whether a card was in the slot the last time one was looked for: 1 yes,
 * 0 no. The first call looks (about 0.7 s with the slot empty), so the
 * launcher's first paint pays it once; later ones report the last look --
 * at every Apps screen and every app loaded. There is no card-detect pin.
 * On Linux and Android it is asked of the mounts each time
 * (HostCardFolders::cardIn()); the console's own card is not one of these. */
int8_t cardState();
/* False on a console that takes no games from outside at all: on Linux and
 * Android one whose profile says so (the Meta Portal+), on an ESP32 board one
 * whose profile has no card slot (none of them today), unless it is a bench,
 * which takes a game over the cable (CardBench.h). Then nothing is looked
 * for, the launcher draws no card mark and Expansions has no tile. Never
 * changes while the console is on. A RAM read: asked as tiles are drawn. */
bool takesCards();
/* Inside a forEach() visit: 'S' if the app is on the card, 'F' if in flash. */
char listingPlace();
/* Inside a forEach() visit: the game.txt of the folder being visited, read
 * into dst; its length, or -1 for a bare <name>.wasm or a folder with none.
 * A file longer than cap is cut at cap, which CardGame::parse() refuses. */
int32_t listingRead(char* dst, uint32_t cap);
/* Inside a forEach() visit: the SHA-256 of the game's code -- its folder's
 * game.wasm, or a bench's bare <name>.wasm -- read a piece at a time, never
 * held whole. False if it could not be read to the end, or is longer than
 * CODE_MAX, which no console would load. A platform that looks often may
 * keep the answer for a file it can tell nobody has touched since: Linux
 * looks every two seconds on the loop, and keeps it while the file's inode,
 * size and change time are the same -- a change time no copy can set. */
constexpr uint32_t CODE_MAX = 64 * 1024;
bool codeHash(uint8_t (&out)[CardGrant::HASH_BYTES]);

/* Whether <name>'s code can still be read: false once its card is out.
 * Asked every few seconds while a game from the card is open. A platform
 * that cannot look without disturbing the game answers true. */
bool stillThere(const char* name);
/* The game about to be played: from here until opening(nullptr), said as
 * it closes, or another is opened, its listing, code and saves are where
 * its code is now. With two cards that both hold <name>, a card taken out
 * leaves the game with nowhere to save and stillThere() false -- never the
 * other card's copy, so what a game stores leaves with the card it came on.
 * Called once per start, before anything else about the game is read. With
 * no game open a name is the first folder's that holds it now, which is the
 * copy the launcher offers and so the one Scores must read. */
void opening(const char* name);
/* Whether <name> is a folder with a game.wasm in it, and so has a listing
 * and saves of its own. */
bool hasFolder(const char* name);
/* The game.txt of <name>'s folder, outside a visit: its length, 0 if the
 * folder has none, -1 if there is no such folder. */
int32_t listingOf(const char* name, char* dst, uint32_t cap);

/* The game's data file <n> (CardFiles.h), beside its code; on a bench, a bare
 * <name>.wasm's is <name>data<n>.wasm, which `wasm-put` can write. Its
 * SHA-256, worked out a piece at a time, and its size: false if it is not
 * there, or is longer than `most`. */
bool dataHash(const char* name, uint8_t n, uint32_t most, uint8_t (&out)[CardGrant::HASH_BYTES], uint32_t& bytes);
/* `len` bytes of it from `at`, fewer where it ends; -1 if it cannot be read
 * now. On a board that means the card is mounted for this piece, so a game
 * that leaves too little memory for a mount and the radio
 * (WasmBudget::cardFits()) gets -1 and the card is not touched. The saves
 * below ask the same. */
int32_t dataRead(const char* name, uint8_t n, uint32_t at, uint8_t* dst, uint32_t len);

/* A game's own files, in its folder's saves/: what it stores goes with the
 * card and never onto the console. `file` is CardGame::saveName()'s. Read:
 * the bytes read, or CardSaves::NOT_THERE, or NOT_READ where one may be there
 * and could not be read now, which must not be taken for the first. Only a
 * game in a folder has them. Where on the card is the platform's: apps/<id>/saves/ beside the code everywhere but
 * Android, which lets an app write a removable volume only inside its own
 * Android/data/<package>/, so there it is that folder's apps/<id>/saves/
 * on the same card (host/src/HostCardFolders.h, savesRoot()). A card with
 * nowhere to write keeps no saves; the game still plays. */
int32_t saveRead(const char* name, const char* file, uint8_t* dst, uint32_t cap, uint32_t from = 0);
/* `head`: what the console writes in front (CardSeats.h). */
bool saveWrite(const char* name, const char* file, const uint8_t* data, uint32_t len,
               const uint8_t* head = nullptr, uint32_t headLen = 0);

/* DISCOVERY: the apps found, kept current in the background.
 *
 * A card has no detect pin on these boards, so the slot is looked at on a
 * cadence -- off the loop, because an empty slot takes about 0.7 s to say
 * so -- and only while watch(true): the runtime says so while the launcher
 * is up and no app is loaded, since a mounted card holds heap an app needs,
 * and while the setup gives players their games.
 * Each time what is found changes (a card in, a card out, another card, a
 * game copied over another; CardLook.h says how a board tells) changes()
 * moves on, and found() copies the list. reading() is true from
 * the moment a card is seen arriving until its apps are listed. */
struct Found {
    char name[24];     // the game's id: its folder, or <name>.wasm without the extension
    uint32_t bytes;
    char place;        // 'S' the card, 'F' flash
    /* From the folder's game.txt (CardGame.h). A bare <name>.wasm, which is
     * what `wasm-put` sends a bench, has no listing: folder is false, the
     * title is empty and it needs nothing. Only a bench lists one. */
    bool folder;
    uint8_t verdict;   // CardGame::Verdict; anything but Ok is not to be run
    uint8_t needs;     // PlayAbilities' bits
    uint8_t betterWith;
    uint8_t version;   // the listing's own version; 0 when it states none
    uint8_t mark;      // CardSign::Mark: who signed it
    uint16_t memoryKb;
    char title[24];
    char subtitle[40];
    /* The SHA-256 of its code, worked out as it was read (codeRead()), so
     * that an approval can be checked against it (CardGrant::Approvals).
     * `hashed` is false when the file could not be read whole. */
    bool hashed;
    uint8_t hash[CardGrant::HASH_BYTES];
};
constexpr uint8_t MAX_FOUND = 8;
/* Which folders a look may open: CardGrant::Readable, worked out by the
 * runtime on the loop from who is playing and every player's games list.
 * While anybody but the administrator plays, a folder whose game was given
 * to nobody is passed over by its name -- forEach() visits it not, and
 * neither its listing, its code nor its saves are opened -- so the
 * administrator's session is the only one that finds new games. Said again
 * whenever it changes; a change makes the next look list the card afresh
 * (on the Pi too, which otherwise reads its cards once, at start). Until it
 * is first said, a look reads nothing.
 * Answers the number of this change, or 0 when it changed nothing. */
uint32_t readOnly(const CardGrant::Readable& readable);
/* The number readOnly() gave the change the last finished look was made
 * for: once it reaches a change's, found() is what that reader may see. */
uint32_t listedFor();
/* Inside a forEach() visit: fills `f` for the app being visited, reading
 * and judging its listing. Shared by every platform's discovery. */
void describe(Found& f, const char* name, uint32_t bytes);
/* Who signed a listing that CardGame::parse() took. `said` is room for
 * CardSign::PREFIX and then the very text that was parsed. Asked as a folder
 * is looked at and again as its game is opened, because a card can be
 * changed in between. Shared by every platform. */
CardSign::Mark signedBy(const char* name, const CardGame::Listing& listing, char* said);
/* SignCheck::holds(), by the platform's own way to it: a board asks it, since
 * it looks at a card once; Linux and Android look every two seconds on the
 * loop, and keep the answer (host/src/HostSignature.cpp). */
CardSign::Held signatureHolds(const uint8_t (&hash)[32], const uint8_t (&point)[65], const uint8_t (&signature)[64]);
void watch(bool on);
/* The watching over and its task's memory given back before this returns: a
 * quarter of a second as a rule, `most` at the longest, when a look at the
 * card is under way. For a game that is about to take its memory: the task
 * lies in the middle of the largest free piece. */
void stopWatching(uint32_t most = 600);
/* True while the watcher's task is alive. It ends at its next pause after
 * watch(false) -- within a quarter of a second, or once a look in progress
 * is done -- and gives its stack back. Where there is no such task (Linux
 * looks on the loop) it is always false. */
bool looking();
/* A card is in and has no file system this console can read (CardProbe.h).
 * False where an operating system mounts the cards: it says nothing of one it
 * could not. */
bool unreadable();
bool reading();
uint32_t changes();
uint8_t found(Found* out, uint8_t cap);

/* The size of <name>.wasm in bytes, or -1 if there is none. */
int32_t size(const char* name);

/* Reads <name>.wasm whole into dst; its size, or -1 if missing or larger
 * than cap. */
int32_t read(const char* name, uint8_t* dst, uint32_t cap);

/* Writes `len` bytes of <name>.wasm at `offset`, which must be the file's
 * size so far; offset 0 starts the file again. The serial console's
 * `wasm-put`, on a bench only (CardBench.h). */
bool writeChunk(const char* name, uint32_t offset, const uint8_t* data, size_t len);

/* Appends text to <name>.log. */
bool appendLog(const char* name, const char* text, size_t len);

/* Prints <name>.log to `out` one line at a time through `line`; false if
 * there is none. */
bool readLog(const char* name, void (*line)(const char* text, void* ctx), void* ctx);

bool removeLog(const char* name);

}  // namespace WasmFiles
