// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* WasmFiles on the ESP32 boards: /apps on the SD card when there is one in
 * the slot, and otherwise /apps on the data partition (LittleFS, the one
 * hal/DataFiles mounts). Which one is in use is where(), and `wasm-put`
 * writes an app into the data partition.
 *
 * The card is never kept mounted. A mounted card costs heap from the mount
 * to the unmount -- about 26 KB with the core's five open-file slots, which
 * left 20.6 KB free where the data partition alone left 46.5, too little to
 * load even the stress app (measured, docs/WASM_SPIKE.md). So every look at
 * the card is Board::sdHold() and Board::sdLetGo() round one operation, and
 * the log goes to the data partition. That is also what finds a card put in
 * or taken out with no reboot: each look mounts afresh.
 *
 * The slot is the board profile's. A product whose profile has none takes no
 * card games: takesCards() is false and nothing is looked for. A bench has
 * the data partition as well. */

#if GUME_CARD_GAMES

#include "wasm/WasmFiles.h"

#include <FS.h>
#include <LittleFS.h>
#include <SD.h>
#include <stdio.h>
#include <string.h>

#include "hal/DataFiles.h"
#include "wasm/CardBench.h"
#include "wasm/CardFiles.h"
#include "wasm/CardGame.h"
#include "wasm/CardSaves.h"
#include "wasm/SignCheck.h"

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <stdlib.h>

#include <errno.h>
#include <esp_heap_caps.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <mbedtls/sha256.h>

#include "hal/Board.h"
#include "hal/Watchdog.h"
#include "wasm/CardLook.h"
#include "wasm/WasmBudget.h"
#include "wasm/WasmMemory.h"

namespace {

/* Every look at a file system goes through this one lock: the discovery
 * task and the loop both read the card and the data partition. Recursive,
 * because the public calls nest (read() looks at both). */
SemaphoreHandle_t fsLock() {
    static SemaphoreHandle_t lock = xSemaphoreCreateRecursiveMutex();
    return lock;
}

struct Hold {
    Hold() { xSemaphoreTakeRecursive(fsLock(), portMAX_DELAY); }
    ~Hold() { xSemaphoreGiveRecursive(fsLock()); }
};

bool cardSeen = false;   // what the last look at the slot found

/* Which folders a look may open (CardGrant.h, WasmFiles::readOnly()).
 * `wanted` is the runtime's, written on the loop; `using_` is the copy the
 * look in progress asks, taken under the fs lock at the start of
 * forEach(), so a change halfway through a look waits for the next one.
 * Nothing said yet reads nothing. */
portMUX_TYPE wantedMux = portMUX_INITIALIZER_UNLOCKED;
CardGrant::Readable wanted;
volatile uint32_t wantedGen = 0;
CardGrant::Readable using_;
uint8_t passedOverNow = 0;   // in the look in progress
volatile uint8_t passedOverLast = 0;

/* Mounts the card for one operation; false if there is none. */
bool holdCard() {
    static int8_t reported = -1;   // what the log last said: -1 nothing yet, 2 a card and no FAT
    const uint32_t t0 = millis();
    const uint32_t free0 = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    cardSeen = Board::sdHold();
    const uint32_t free1 = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    /* Said when the answer changes, not at every look: discovery looks at
     * an empty slot every ten seconds. */
    const int8_t state = cardSeen ? 1 : Board::sdUnreadable() ? 2 : 0;
    if (reported != state) {
        reported = state;
        Serial.printf("[wasm] SD: %s in %lu ms, type=%d size=%lluMB, holds %u B\n",
                      state == 1 ? "mounted" : state == 2 ? "a card with no FAT32 on it" : "no card",
                      static_cast<unsigned long>(millis() - t0),
                      static_cast<int>(SD.cardType()),
                      cardSeen ? static_cast<unsigned long long>(SD.cardSize() >> 20) : 0ULL,
                      static_cast<unsigned>(free0 > free1 ? free0 - free1 : 0));   // WasmBudget::CARD
    }
    return cardSeen;
}

void letGo(fs::FS* fs) {
    if (fs == &SD) Board::sdLetGo();
}

/* The card for the apps if one mounts, else the data partition. */
fs::FS* store() {
    if (holdCard()) return &SD;
    if (DataFiles::available()) return &LittleFS;   // mounts it on first use
    return nullptr;
}

/* A bench's logs stay on the data partition: holding the card for a run
 * costs the heap the run needs. A product writes none (WasmLog.h). */
fs::FS* logStore() { return DataFiles::available() ? &LittleFS : nullptr; }

bool cardUp() { return cardSeen; }

const char* pathOf(const char* name, const char* ext, char (&buf)[64]) {
    snprintf(buf, sizeof(buf), "/apps/%s%s", name, ext);
    return buf;
}

}  // namespace

const char* WasmFiles::where() {
    if (cardUp()) return "SD:/apps";
    return DataFiles::available() ? "flash:/apps" : "nowhere";
}

bool WasmFiles::available() {
    Hold hold;
    fs::FS* fs = store();
    if (!fs) return false;
    if (fs != &SD && !fs->exists("/apps")) fs->mkdir("/apps");   // the partition's is ours to make
    File dir = fs->open("/apps");
    const bool ok = dir && dir.isDirectory();
    if (dir) dir.close();
    letGo(fs);
    return ok;
}

namespace {

const char* readFrom = "nowhere";
char listing = 0;
/* The game forEach() is visiting, the file system it is on, and whether it
 * is a folder (with a listing) or a bench's bare <name>.wasm. */
fs::FS* visitingFs = nullptr;
char visiting[40] = "";
bool visitingFolder = false;

/* Everything a game's files are read and written with, by full path: open()
 * and not the core's File, whose buffer is 4 KB more of the heap a running
 * game has little of, and which is made with an allocation that throws. */
constexpr size_t PATH_MOST = 112;
constexpr char FLASH_ROOT[] = "/braino";   // DataFilesEsp32.cpp mounts it there

const char* rootOf(fs::FS* fs) { return fs == &SD ? Board::SD_ROOT : FLASH_ROOT; }

bool there(const char* path, uint32_t* bytes = nullptr) {
    struct stat st;
    if (::stat(path, &st) != 0 || !S_ISREG(st.st_mode)) return false;
    if (bytes) *bytes = static_cast<uint32_t>(st.st_size);
    return true;
}

struct OpenFile {
    int fd;
    OpenFile(const char* path, int how) : fd(::open(path, how, 0666)) {}
    ~OpenFile() { shut(); }
    bool shut() {
        const bool ok = fd < 0 || ::close(fd) == 0;
        fd = -1;
        return ok;
    }
    OpenFile(const OpenFile&) = delete;
    OpenFile& operator=(const OpenFile&) = delete;

    /* `len` bytes, fewer where the file ends, -1 if it cannot be read. */
    int32_t read(uint8_t* dst, uint32_t len) {
        uint32_t got = 0;
        while (got < len) {
            const ssize_t n = ::read(fd, dst + got, len - got);
            if (n < 0) return -1;
            if (n == 0) break;
            got += static_cast<uint32_t>(n);
        }
        return static_cast<int32_t>(got);
    }
};

/* Where the game's code is on one file system: its folder's game.wasm if
 * there is one, else -- on a bench only (CardBench.h) -- the bare
 * <name>.wasm. */
bool codeAt(fs::FS* fs, const char* name, char (&path)[PATH_MOST], uint32_t& bytes) {
    if (CardGame::validId(name)) {
        snprintf(path, sizeof(path), "%s/apps/%s/game.wasm", rootOf(fs), name);
        if (there(path, &bytes)) return true;
    }
    if (!CardBench::lists(false)) return false;
    snprintf(path, sizeof(path), "%s/apps/%s.wasm", rootOf(fs), name);
    return there(path, &bytes);
}

void listIn(fs::FS* fs, void (*visit)(const char*, uint32_t, void*), void* ctx) {
    File dir = fs->open("/apps");
    if (!dir) {
        letGo(fs);
        return;
    }
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        const char* name = f.name();
        const char* slash = strrchr(name, '/');
        if (slash) name = slash + 1;
        const size_t n = strlen(name);
        if (f.isDirectory() && CardGame::validId(name) && !using_.reads(name)) {
            /* Given to nobody and the administrator is not playing: passed
             * over by its name, before anything in it is opened. */
            ++passedOverNow;
        } else if (f.isDirectory() && CardGame::validId(name)) {
            char path[64];
            snprintf(path, sizeof(path), "/apps/%s/game.wasm", name);
            File code = fs->open(path, FILE_READ);
            if (code) {
                const uint32_t bytes = static_cast<uint32_t>(code.size());
                code.close();
                visitingFs = fs;
                snprintf(visiting, sizeof(visiting), "%s", name);
                visitingFolder = true;
                visit(name, bytes, ctx);
                visitingFs = nullptr;
                visiting[0] = 0;
                visitingFolder = false;
            }
        } else if (CardBench::lists(false) && !f.isDirectory() && n > 5 && n < 40 &&
                   strcmp(name + n - 5, ".wasm") == 0) {
            /* A bare file: a bench's alone (CardBench.h). The same rule,
             * by the same name. */
            char base[40];
            memcpy(base, name, n - 5);
            base[n - 5] = 0;
            if (using_.reads(base)) {
                const uint32_t bytes = static_cast<uint32_t>(f.size());
                /* Closed before it is read again whole, for its hash: the
                 * core has few open-file slots. */
                f.close();
                visitingFs = fs;
                snprintf(visiting, sizeof(visiting), "%s", base);
                visit(base, bytes, ctx);
                visitingFs = nullptr;
                visiting[0] = 0;
                continue;
            } else {
                ++passedOverNow;
            }
        }
        f.close();
    }
    dir.close();
    letGo(fs);
}

}  // namespace

/* The card's apps, then the data partition's: an app sent over the cable is
 * there even while a card is in the slot. A name in both is visited twice;
 * the card's copy is the one read(). */
void WasmFiles::forEach(void (*visit)(const char*, uint32_t, void*), void* ctx) {
    Hold hold;
    portENTER_CRITICAL(&wantedMux);
    using_ = wanted;
    portEXIT_CRITICAL(&wantedMux);
    passedOverNow = 0;
    fs::FS* fs = store();
    if (!fs) return;
    listing = fs == &LittleFS ? 'F' : 'S';
    listIn(fs, visit, ctx);
    fs::FS* data = logStore();
    listing = 'F';
    if (data && data != fs) listIn(data, visit, ctx);
    listing = 0;
    passedOverLast = passedOverNow;
}

uint32_t WasmFiles::readOnly(const CardGrant::Readable& readable) {
    uint32_t said = 0;
    portENTER_CRITICAL(&wantedMux);
    if (wantedGen == 0 || !wanted.same(readable)) {
        wanted = readable;
        wantedGen = wantedGen + 1;
        said = wantedGen;
    }
    portEXIT_CRITICAL(&wantedMux);
    return said;
}

char WasmFiles::listingPlace() { return listing; }

int32_t WasmFiles::listingRead(char* dst, uint32_t cap) {
    if (visitingFs == nullptr || visiting[0] == 0 || !visitingFolder) return -1;
    char path[64];
    snprintf(path, sizeof(path), "/apps/%s/game.txt", visiting);
    File f = visitingFs->open(path, FILE_READ);
    if (!f) return 0;   // a folder with no listing: parse() refuses it
    const size_t got = f.read(reinterpret_cast<uint8_t*>(dst), cap);
    f.close();
    return static_cast<int32_t>(got);
}

/* On the look's own task, a card's game only when a card has arrived (the
 * look lists a card once, not every ten seconds): a piece at a time, in the
 * caller's own buffer, because that task has little stack. */
namespace {
bool hashFile(OpenFile& f, uint32_t size, uint8_t* buf, uint32_t piece, uint8_t (&out)[CardGrant::HASH_BYTES]) {
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    bool ok = mbedtls_sha256_starts_ret(&c, 0) == 0;
    for (uint32_t at = 0; ok && at < size;) {
        const uint32_t want = size - at < piece ? size - at : piece;
        ok = f.read(buf, want) == static_cast<int32_t>(want) && mbedtls_sha256_update_ret(&c, buf, want) == 0;
        at += want;
    }
    ok = ok && mbedtls_sha256_finish_ret(&c, out) == 0;
    mbedtls_sha256_free(&c);
    return ok;
}
}   // namespace

bool WasmFiles::codeHash(uint8_t (&out)[CardGrant::HASH_BYTES]) {
    if (visitingFs == nullptr || visiting[0] == 0) return false;
    char path[PATH_MOST];
    uint32_t size = 0;
    if (!codeAt(visitingFs, visiting, path, size) || size == 0 || size > CODE_MAX) return false;
    OpenFile f(path, O_RDONLY);
    uint8_t buf[256];
    return f.fd >= 0 && hashFile(f, size, buf, sizeof(buf), out);
}

CardSign::Held WasmFiles::signatureHolds(const uint8_t (&hash)[32], const uint8_t (&point)[65],
                                         const uint8_t (&signature)[64]) {
    return SignCheck::holds(hash, point, signature);
}

namespace {
/* Both names are checked here as well as where they are made: nothing a
 * game says may leave its own folder. */
bool plainName(const char* s) {
    if (s == nullptr || s[0] == 0 || s[0] == '.') return false;
    for (; *s; ++s) {
        const char c = *s;
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '.'))
            return false;
    }
    return true;
}

/* The file system that holds <name>'s folder, or null. Leaves it held. */
fs::FS* folderOf(const char* name) {
    char path[PATH_MOST];
    fs::FS* fs = store();
    snprintf(path, sizeof(path), "%s/apps/%s/game.wasm", rootOf(fs), name);
    if (fs && there(path)) return fs;
    if (fs) letGo(fs);
    fs::FS* data = logStore();
    snprintf(path, sizeof(path), "%s/apps/%s/game.wasm", FLASH_ROOT, name);
    if (data && data != fs && there(path)) return data;
    return nullptr;
}

/* Said once for each game opened: that a file of its own was not touched for
 * want of memory. */
bool saidNoRoom = false;

/* Asked before a game's data file or save is touched, never after: the card
 * is mounted for it, and with too little left that takes what the radio needs
 * (WasmBudget::cardFits()). The same without a card slot, so that a bench
 * answers as a board does. */
bool roomToOpen(const char* name, uint32_t keep) {
    const uint32_t free = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    const uint32_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
    if (WasmMemory::cardFits(keep)) return true;
    if (!saidNoRoom) {
        saidNoRoom = true;
        Serial.printf("[wasm] a file of '%s' was not opened: free %u, largest block %u, wants %u and %u\n", name,
                      static_cast<unsigned>(free), static_cast<unsigned>(largest),
                      static_cast<unsigned>(WasmBudget::CARD + keep), static_cast<unsigned>(WasmBudget::CARD_BLOCK));
    }
    return false;
}
}   // namespace

/* What stillThere() last said on the log about the open game: -1 nothing. */
static int8_t askSaid = -1;

/* Nothing to pin on a board: its one card is the only removable place, and
 * the data partition holds only what `wasm-put` sent a bench. */
void WasmFiles::opening(const char*) {
    askSaid = -1;
    saidNoRoom = false;
}

bool WasmFiles::stillThere(const char* name) {
    /* Asking means mounting the card, and a mount needs heap the running
     * game may be using. With too little to mount, a failed mount would read
     * as a card taken out, so the question is not asked then. */
    constexpr size_t MOUNT_NEEDS = 24 * 1024;
    const size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
    const bool room = largest >= MOUNT_NEEDS;
    /* Said once for each game opened, and again when the answer changes, so
     * a board shows which games are not asked after and by how much
     * (docs/WASM_SPIKE.md). */
    if (askSaid != static_cast<int8_t>(room)) {
        askSaid = static_cast<int8_t>(room);
        Serial.printf("[wasm] card %s while '%s' is open: largest free block %u, a look wants %u\n",
                      room ? "asked after" : "not asked after", name, static_cast<unsigned>(largest),
                      static_cast<unsigned>(MOUNT_NEEDS));
    }
    if (!room) return true;
    return size(name) > 0;
}

bool WasmFiles::hasFolder(const char* name) {
    if (!CardGame::validId(name)) return false;
    Hold hold;
    fs::FS* fs = folderOf(name);
    if (fs) letGo(fs);
    return fs != nullptr;
}

int32_t WasmFiles::listingOf(const char* name, char* dst, uint32_t cap) {
    if (!CardGame::validId(name)) return -1;
    Hold hold;
    fs::FS* fs = folderOf(name);
    if (!fs) return -1;
    char path[64];
    snprintf(path, sizeof(path), "/apps/%s/game.txt", name);
    File f = fs->open(path, FILE_READ);
    int32_t got = 0;
    if (f) {
        got = static_cast<int32_t>(f.read(reinterpret_cast<uint8_t*>(dst), cap));
        f.close();
    }
    letGo(fs);
    return got;
}

namespace {
/* Where the game's data file <n> is, and its size. Leaves `fs` held when it
 * is there. */
bool dataAt(const char* name, uint8_t n, fs::FS*& fs, char (&path)[PATH_MOST], uint32_t& bytes) {
    char file[12];
    if (!CardFiles::nameOf(n, file)) return false;
    fs = CardGame::validId(name) ? folderOf(name) : nullptr;
    if (fs) {
        snprintf(path, sizeof(path), "%s/apps/%s/%s", rootOf(fs), name, file);
    } else {
        if (!CardBench::lists(false) || (fs = logStore()) == nullptr) return false;
        snprintf(path, sizeof(path), "%s/apps/%sdata%u.wasm", FLASH_ROOT, name, static_cast<unsigned>(n));
    }
    if (there(path, &bytes)) return true;
    letGo(fs);
    return false;
}
}   // namespace

bool WasmFiles::dataHash(const char* name, uint8_t n, uint32_t most, uint8_t (&out)[CardGrant::HASH_BYTES],
                         uint32_t& bytes) {
    if (!roomToOpen(name, WasmBudget::KEEP_LOADING)) return false;
    Hold hold;
    fs::FS* fs = nullptr;
    char path[PATH_MOST];
    if (!dataAt(name, n, fs, path, bytes)) return false;
    bool ok = false;
    if (bytes <= most) {
        OpenFile f(path, O_RDONLY);
        uint8_t buf[1024];   // two of the card's sectors at once, on the loop's stack
        ok = f.fd >= 0 && hashFile(f, bytes, buf, sizeof(buf), out);
    }
    letGo(fs);
    return ok;
}

int32_t WasmFiles::dataRead(const char* name, uint8_t n, uint32_t at, uint8_t* dst, uint32_t len) {
    if (!roomToOpen(name, WasmBudget::KEEP_FREE)) return -1;
    Hold hold;
    fs::FS* fs = nullptr;
    char path[PATH_MOST];
    uint32_t size = 0;
    if (!dataAt(name, n, fs, path, size)) return -1;
    int32_t got = 0;
    if (at < size) {
        const uint32_t want = size - at < len ? size - at : len;
        OpenFile f(path, O_RDONLY);
        got = f.fd >= 0 && ::lseek(f.fd, static_cast<off_t>(at), SEEK_SET) == static_cast<off_t>(at) &&
                      f.read(dst, want) == static_cast<int32_t>(want)
                  ? static_cast<int32_t>(want)
                  : -1;
    }
    letGo(fs);
    return got;
}

int32_t WasmFiles::saveRead(const char* name, const char* file, uint8_t* dst, uint32_t cap, uint32_t from) {
    if (!CardGame::validId(name) || !plainName(file) || !roomToOpen(name, WasmBudget::KEEP_FREE)) {
        return CardSaves::NOT_READ;
    }
    Hold hold;
    fs::FS* fs = folderOf(name);
    if (!fs) return CardSaves::NOT_READ;
    char path[PATH_MOST];
    snprintf(path, sizeof(path), "%s/apps/%s/saves/%s", rootOf(fs), name, file);
    int32_t got = CardSaves::NOT_READ;
    {
        errno = 0;
        OpenFile f(path, O_RDONLY);
        if (f.fd >= 0) {
            got = ::lseek(f.fd, static_cast<off_t>(from), SEEK_SET) < 0 ? -1 : f.read(dst, cap);
            if (got < 0) got = CardSaves::NOT_READ;
        } else if (errno == ENOENT) {
            got = CardSaves::NOT_THERE;
        }
    }
    letGo(fs);
    return got;
}

bool WasmFiles::saveWrite(const char* name, const char* file, const uint8_t* data, uint32_t len,
                          const uint8_t* head, uint32_t headLen) {
    if (!CardGame::validId(name) || !plainName(file) || !roomToOpen(name, WasmBudget::KEEP_FREE)) return false;
    Hold hold;
    fs::FS* fs = folderOf(name);
    if (!fs) return false;
    char path[PATH_MOST], part[PATH_MOST + 8];
    snprintf(path, sizeof(path), "%s/apps/%s/saves", rootOf(fs), name);
    ::mkdir(path, 0777);   // there already but the first time
    /* Written beside and renamed over, so a card pulled halfway leaves the
     * old file whole. */
    snprintf(path, sizeof(path), "%s/apps/%s/saves/%s", rootOf(fs), name, file);
    snprintf(part, sizeof(part), "%s.part", path);
    bool ok = false;
    {
        OpenFile f(part, O_WRONLY | O_CREAT | O_TRUNC);
        ok = f.fd >= 0 && (headLen == 0 || ::write(f.fd, head, headLen) == static_cast<ssize_t>(headLen)) &&
             ::write(f.fd, data, len) == static_cast<ssize_t>(len);
        ok = f.shut() && ok;   // the last of it is written as it is closed
    }
    if (ok) {
        if (there(path)) ::unlink(path);
        ok = ::rename(part, path) == 0;
    }
    if (!ok) ::unlink(part);
    letGo(fs);
    return ok;
}

const char* WasmFiles::lastReadFrom() { return readFrom; }

/* A slot in the board's profile, or a bench that takes a game over the
 * cable. The slot's own module may be off the board (the Attaky Core): it can
 * be put on, so the answer is still yes. */
bool WasmFiles::takesCards() { return CardBench::takesCards(BOARD.hasSdSlot()); }

int8_t WasmFiles::cardState() {
    static bool looked = false;
    if (!looked) {
        Hold hold;
        looked = true;
        fs::FS* fs = store();
        if (fs) letGo(fs);
    }
    return cardUp() ? 1 : 0;
}

namespace {

/* One file's size, or -1, from one file system. */
int32_t sizeIn(fs::FS* fs, const char* name) {
    char path[PATH_MOST];
    uint32_t bytes = 0;
    const int32_t n = codeAt(fs, name, path, bytes) ? static_cast<int32_t>(bytes) : -1;
    letGo(fs);
    return n;
}

int32_t readIn(fs::FS* fs, const char* name, uint8_t* dst, uint32_t cap) {
    char path[PATH_MOST];
    uint32_t size = 0;
    int32_t got = -1;
    if (codeAt(fs, name, path, size) && size > 0 && size <= cap) {
        OpenFile f(path, O_RDONLY);
        if (f.fd >= 0 && f.read(dst, size) == static_cast<int32_t>(size)) got = static_cast<int32_t>(size);
    }
    letGo(fs);
    return got;
}

}  // namespace

/* The card's copy first; the data partition's when the card has none -- an
 * app sent over the cable is written there (writeChunk()). */
int32_t WasmFiles::size(const char* name) {
    Hold hold;
    fs::FS* fs = store();
    if (!fs) return -1;
    int32_t n = sizeIn(fs, name);
    fs::FS* data = logStore();
    if (n <= 0 && data && data != fs) n = sizeIn(data, name);
    return n;
}

int32_t WasmFiles::read(const char* name, uint8_t* dst, uint32_t cap) {
    Hold hold;
    fs::FS* fs = store();
    if (!fs) return -1;
    int32_t got = readIn(fs, name, dst, cap);
    readFrom = fs == &LittleFS ? "flash:/apps" : "SD:/apps";
    fs::FS* data = logStore();
    if (got <= 0 && data && data != fs) {
        got = readIn(data, name, dst, cap);
        readFrom = "flash:/apps";
    }
    return got;
}

/* Over the cable, into the data partition: with the card mounted the heap
 * has about 20 KB left, and opening a file on it to write failed there. */
bool WasmFiles::writeChunk(const char* name, uint32_t offset, const uint8_t* data, size_t len) {
    if (!CardBench::takesPut()) return false;   // a bare file no product would run
    Hold hold;
    fs::FS* fs = logStore();
    if (!fs) return false;
    char path[64];
    pathOf(name, ".wasm", path);
    if (offset == 0) fs->remove(path);
    File f = fs->open(path, FILE_APPEND);
    bool ok = false;
    size_t had = 0, wrote = 0;
    if (f) {
        had = f.size();
        wrote = had == offset ? f.write(data, len) : 0;
        ok = had == offset && wrote == len;
        f.close();
    }
    if (!ok) {
        Serial.printf("[wasm] put %s at %lu: open=%d size=%u wrote=%u of %u, heap=%u\n", path,
                      static_cast<unsigned long>(offset), f ? 1 : 0, static_cast<unsigned>(had),
                      static_cast<unsigned>(wrote), static_cast<unsigned>(len),
                      static_cast<unsigned>(ESP.getFreeHeap()));
    }
    letGo(fs);
    return ok;
}

bool WasmFiles::appendLog(const char* name, const char* text, size_t len) {
    if (!CardBench::keepsLog()) return false;
    Hold hold;
    fs::FS* fs = logStore();
    if (!fs) return false;
    char path[64];
    File f = fs->open(pathOf(name, ".log", path), FILE_APPEND);
    if (!f) return false;
    const bool ok = f.write(reinterpret_cast<const uint8_t*>(text), len) == len;
    f.close();
    return ok;
}

bool WasmFiles::readLog(const char* name, void (*line)(const char*, void*), void* ctx) {
    Hold hold;
    fs::FS* fs = logStore();
    if (!fs) return false;
    char path[64];
    File f = fs->open(pathOf(name, ".log", path), FILE_READ);
    if (!f) return false;
    char buf[200];
    size_t n = 0;
    while (f.available()) {
        const int c = f.read();
        if (c < 0) break;
        if (c == '\n' || n == sizeof(buf) - 1) {
            buf[n] = 0;
            line(buf, ctx);
            n = 0;
            if (c == '\n') continue;
        }
        buf[n++] = static_cast<char>(c);
    }
    if (n) {
        buf[n] = 0;
        line(buf, ctx);
    }
    f.close();
    return true;
}

bool WasmFiles::removeLog(const char* name) {
    Hold hold;
    fs::FS* fs = logStore();
    if (!fs) return false;
    char path[64];
    return fs->remove(pathOf(name, ".log", path));
}

/* DISCOVERY -------------------------------------------------------------- */

namespace {

/* A card is looked for every ten seconds (the owner's decision,
 * 2026-12-21): often enough that a card put in is found while the player is
 * still looking at the launcher, seldom enough to cost nothing. */
constexpr uint32_t LOOK_EVERY_MS = 10000;

volatile bool watching = false;
/* The task runs only while watched. When the watching stops it leaves its
 * loop and suspends, and the loop's next watch() deletes it, which is what
 * gives its 6 KB stack back: that is heap, and an app being loaded needs
 * every byte of it -- kept alive, it cost the stress app its compile on the
 * 4-inch board. So watch() is called every frame, not only on a change. */
volatile TaskHandle_t looker = nullptr;
/* The task has left its loop and waits, suspended, for watch() to end it. */
volatile bool lookerDone = false;
/* What making the task took from the heap, told to the screen comparison
 * (Watchdog::heldOutsideScreens()) and given back when the loop ends it:
 * the task is made while the launcher is up and still alive when the
 * launcher is left, which is not the launcher keeping anything. */
uint32_t lookerBytes = 0;
CardLook::Seen lastLook;   // what the last listing was made for
/* The wantedGen the last listing was made for. Written with the list when
 * the list changed, so a reader that sees it has the list too. */
volatile uint32_t lookedGen = 0;
volatile bool readingNow = false;
volatile uint32_t changeCount = 0;
portMUX_TYPE listMux = portMUX_INITIALIZER_UNLOCKED;
/* On the heap, once, when the watching starts: static RAM on these boards
 * has no room left (the link fails by the size of this list). Lives as long
 * as the console. */
WasmFiles::Found* published = nullptr;
uint8_t publishedCount = 0;

struct Gather {
    WasmFiles::Found list[WasmFiles::MAX_FOUND];
    uint8_t count = 0;
};

void gather(const char* name, uint32_t bytes, void* ctx) {
    Gather& g = *static_cast<Gather*>(ctx);
    for (uint8_t i = 0; i < g.count; ++i) {
        if (strcmp(g.list[i].name, name) == 0) return;   // the card's copy is the one read
    }
    if (g.count >= WasmFiles::MAX_FOUND || strlen(name) >= sizeof(g.list[0].name)) return;
    WasmFiles::describe(g.list[g.count++], name, bytes);
}

bool sameAs(const Gather& g) {
    if (g.count != publishedCount) return false;
    for (uint8_t i = 0; i < g.count; ++i) {
        if (memcmp(&g.list[i], &published[i], sizeof(WasmFiles::Found)) != 0) return false;
    }
    return true;
}

/* The mounted card's print (CardLook.h), of the games this look may open:
 * one given to nobody, while the administrator is not playing, is passed
 * over by its name here as it is in listIn(), and the administrator coming
 * lists the card whatever its print. Called under the fs lock, with using_
 * set. */
uint32_t printOfCard() {
    /* Asked first: the core logs an error for opening what is not there,
     * which for a card with no apps folder would be a line every look. */
    const auto openIf = [](const char* path) { return SD.exists(path) ? SD.open(path, FILE_READ) : File(); };
    CardLook::Print print;
    File dir = openIf("/apps");
    if (!dir) return print.value();
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        const char* name = f.name();
        const char* slash = strrchr(name, '/');
        if (slash) name = slash + 1;
        if (!f.isDirectory()) {
            if (CardBench::lists(false)) {
                print.game(name);
                print.file(static_cast<uint32_t>(f.size()), static_cast<uint32_t>(f.getLastWrite()));
            }
        } else if (CardGame::validId(name) && using_.reads(name)) {
            print.game(name);
            char path[64];
            snprintf(path, sizeof(path), "/apps/%s/game.wasm", name);
            File code = openIf(path);
            if (code) {
                print.file(static_cast<uint32_t>(code.size()), static_cast<uint32_t>(code.getLastWrite()));
                code.close();
            }
            snprintf(path, sizeof(path), "/apps/%s/game.txt", name);
            File text = openIf(path);
            if (text) {
                print.file(static_cast<uint32_t>(text.size()), static_cast<uint32_t>(text.getLastWrite()));
                uint8_t buf[128];
                /* A longer listing is refused, so no more of it counts. */
                for (size_t at = 0; at < CardGame::LISTING_MAX;) {
                    const size_t got = text.read(buf, sizeof(buf));
                    if (got == 0) break;
                    print.text(buf, got);
                    at += got;
                }
                text.close();
            }
        }
        f.close();
    }
    dir.close();
    return print.value();
}

/* Looks at the slot every LOOK_EVERY_MS while watched. A card's apps are
 * listed only when what the look found changed (CardLook::listAgain()), so a
 * card left in is mounted once a look, for as long as its print takes, and
 * given back. */
void lookTask(void*) {
    while (watching) {
        /* The mount holds heap, and so does the 0.7 s a mount takes to fail
         * on an empty slot; the loop can leave the launcher in the middle
         * of either. Said before the first byte is taken and until the last
         * is back, so the launcher is not logged as keeping it. */
        Watchdog::borrowedOutsideScreens(true);
        {
            Hold hold;
            CardLook::Seen now;
            now.looked = true;
            /* Who is playing changes what may be read -- the administrator
             * came, or went: the card is listed afresh, as for another
             * card. */
            portENTER_CRITICAL(&wantedMux);
            const uint32_t gen = wantedGen;
            using_ = wanted;
            portEXIT_CRITICAL(&wantedMux);
            now.readers = gen;
            now.card = holdCard();
            if (now.card) {
                now.print = printOfCard();
                letGo(&SD);
            }
            const bool card = now.card, first = !lastLook.looked;
            if (CardLook::listAgain(lastLook, now)) {
                if (CardLook::arrived(lastLook, now)) readingNow = true;
                /* Static: one look runs at a time, and with a listing's text
                 * beside it this is too much for the task's stack. */
                static Gather g;
                g.count = 0;
                WasmFiles::forEach(gather, &g);
                /* The card's print once more: a listing cut short is not
                 * kept as the card's (CardLook::readWhole()). */
                const bool listed = cardUp();
                CardLook::Seen after;
                if (now.card && listed && holdCard()) {
                    after.card = true;
                    after.print = printOfCard();
                    letGo(&SD);
                }
                now.whole = CardLook::readWhole(now, listed, after);
                /* The list and the change it was made for move together:
                 * the loop, which can preempt this task, never sees one
                 * without the other. */
                if (first || !sameAs(g)) {
                    portENTER_CRITICAL(&listMux);
                    memcpy(published, g.list, sizeof(g.list));
                    publishedCount = g.count;
                    ++changeCount;
                    lookedGen = gen;
                    portEXIT_CRITICAL(&listMux);
                    Serial.printf("[wasm] discovery: card %s, %u app(s), %u passed over (given to nobody)\n",
                                  card ? "in" : "out", static_cast<unsigned>(g.count),
                                  static_cast<unsigned>(passedOverLast));
                }
                lastLook = now;
                lookedGen = gen;   // unchanged list: nothing to move with it
                readingNow = false;
            }
        }
        Watchdog::borrowedOutsideScreens(false);
        for (uint32_t waited = 0; watching && waited < LOOK_EVERY_MS && wantedGen == lookedGen; waited += 250) {
            vTaskDelay(pdMS_TO_TICKS(250));
        }
    }
    /* Done, and the loop ends it (watch()). A task that deleted itself was
     * freed later, by the idle task, at a moment nobody could name, so
     * nothing could say when its 6 KB came back; deleted by the loop while
     * suspended here, on the loop's core, it is freed in that call. */
    lookerDone = true;
    vTaskSuspend(nullptr);
}

}  // namespace

/* What free heap fell by between two readings, never negative: another task
 * may give something back in between. */
static uint32_t tookSince(uint32_t before) {
    const uint32_t after = ESP.getFreeHeap();
    return before > after ? before - after : 0;
}

bool WasmFiles::unreadable() { return Board::sdUnreadable(); }

void WasmFiles::watch(bool on) {
    if (!takesCards()) return;   // no slot: no task, no list, nothing to find
    watching = on;
    if (looker != nullptr && lookerDone) {
        /* Suspended, and on this core, so not running: freed here. */
        vTaskDelete(looker);
        looker = nullptr;
        lookerDone = false;
        Watchdog::heldOutsideScreens(-static_cast<int32_t>(lookerBytes));
        lookerBytes = 0;
    }
    if (!on || looker != nullptr) return;
    if (published == nullptr) {
        /* Once for the console's life, with the lock fsLock() makes the
         * first time it is asked: not the screen that happened to be up. */
        const uint32_t before = ESP.getFreeHeap();
        fsLock();
        published = static_cast<WasmFiles::Found*>(calloc(WasmFiles::MAX_FOUND, sizeof(WasmFiles::Found)));
        Watchdog::heldOutsideScreens(static_cast<int32_t>(tookSince(before)));
        if (published == nullptr) return;
    }
    /* Below the loop's priority, on its core: a look waits for a frame to
     * end, never the other way round, and the task cannot run between the
     * two readings of the heap. */
    TaskHandle_t made = nullptr;
    const uint32_t before = ESP.getFreeHeap();
    if (xTaskCreatePinnedToCore(lookTask, "braino-cards", 6144, nullptr, 0, &made, xPortGetCoreID()) == pdPASS) {
        lookerBytes = tookSince(before);
        Watchdog::heldOutsideScreens(static_cast<int32_t>(lookerBytes));
        looker = made;
    }
}

void WasmFiles::stopWatching(uint32_t most) {
    const uint32_t from = millis();
    watch(false);
    while (looker != nullptr && millis() - from < most) {
        vTaskDelay(pdMS_TO_TICKS(10));
        watch(false);   // frees the task once it is done
    }
}

bool WasmFiles::looking() { return looker != nullptr; }
uint32_t WasmFiles::listedFor() { return lookedGen; }
bool WasmFiles::reading() { return readingNow; }
uint32_t WasmFiles::changes() { return changeCount; }

uint8_t WasmFiles::found(Found* out, uint8_t cap) {
    if (published == nullptr) return 0;
    portENTER_CRITICAL(&listMux);
    const uint8_t n = publishedCount < cap ? publishedCount : cap;
    memcpy(out, published, n * sizeof(Found));
    portEXIT_CRITICAL(&listMux);
    return n;
}

#endif  // GUME_CARD_GAMES
