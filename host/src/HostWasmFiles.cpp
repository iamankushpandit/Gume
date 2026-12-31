// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* WasmFiles on the Linux platform and Android -- SPIKE: the apps folders
 * are HostCardFolders' (HostCardFolders.h): $BRAINO_APPS or apps/ in the
 * host's data directory on Linux (a PC's folder, a handheld's card), and
 * apps/ at the top of each removable volume on Android. Compiled to nothing
 * unless the build has card games (GUME_CARD_GAMES: -DBRAINO_CARD_GAMES=ON
 * on Linux, always on Android). See src/wasm/WasmFiles.h. */

#if GUME_CARD_GAMES

#include "wasm/WasmFiles.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>

#include <Arduino.h>
#include <mbedtls/sha256.h>

#include <algorithm>
#include <vector>
#include "HostCardFolders.h"
#include "HostConsole.h"
#include "wasm/CardBench.h"
#include "wasm/CardFiles.h"
#include "wasm/CardGame.h"
#include "wasm/CardSaves.h"

namespace {

/* The folders that stand for the cards (HostCardFolders.h): on Linux
 * $BRAINO_APPS, several with ':' between them -- one a slot, on a handheld
 * with two -- or <data dir>/apps, fixed for the run; on Android one for
 * each removable volume mounted now, which may be none. The first that
 * holds a game is where that game is. Asked again whenever the platform
 * says they changed; the loop is the only caller. */
const std::vector<std::string>& folders() {
    static std::vector<std::string> dirs;
    static uint32_t seen = 0;
    static bool read = false;
    const uint32_t now = HostCardFolders::generation();
    if (!read || now != seen) {
        HostCardFolders::current(dirs);
        seen = now;
        read = true;
    }
    return dirs;
}

/* No folder at all: a console whose platform found no card. */
const std::string& none() {
    static const std::string empty;
    return empty;
}

bool isFile(const std::string& path, uint32_t* size = nullptr);

/* The code in a game's folder: its game.rv, or the game.wasm of one made
 * before there were any. Empty when there is neither. */
bool pieces(const std::string& code) { return code.size() > 3 && code.compare(code.size() - 3, 3, ".rv") == 0; }
std::string codeIn(const std::string& folder, uint32_t* size = nullptr) {
    for (const char* file : {"/game.rv", "/game.wasm"})
        if (isFile(folder + file, size)) return folder + file;
    return std::string();
}

/* The game opening() named, until it closes, and the folder its code
 * was in then. Its files stay there: if that card goes, the game has nowhere
 * to save rather than a same-named game on another card (WasmFiles.h). */
std::string pinnedName;
std::string pinnedDir;

/* The folder `name` is in -- as a game's folder, or on a bench a bare
 * file (CardBench.h) -- or the first, which is where a new file is
 * written. */
const std::string& folderOf(const char* name) {
    if (!pinnedName.empty() && pinnedName == name) return pinnedDir;
    for (const std::string& dir : folders()) {
        if (!codeIn(dir + "/" + name).empty() ||
            (CardBench::lists(false) && isFile(dir + "/" + name + ".wasm")))
            return dir;
    }
    return folders().empty() ? none() : folders().front();
}

/* The first folder: what the log names, and where `wasm-put` writes. Empty
 * when there is none. */
const std::string& folder() { return folders().empty() ? none() : folders().front(); }

/* A file of <name>'s, or empty when there is no folder to put it in. */
std::string pathOf(const char* name, const char* ext) {
    const std::string& dir = folderOf(name);
    return dir.empty() ? std::string() : dir + "/" + name + ext;
}

bool isFile(const std::string& path, uint32_t* size) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return false;
    /* Over 4 GB is said as the most there is, never as what is left of it:
     * every caller has a limit far under that. */
    if (size) *size = static_cast<uint64_t>(st.st_size) > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(st.st_size);
    return true;
}

/* The game's code: its folder's game.wasm, or on a bench the bare
 * <name>.wasm. */
std::string codeOf(const char* name) {
    if (folderOf(name).empty()) return std::string();
    const std::string inFolder = codeIn(folderOf(name) + "/" + name);
    if (!inFolder.empty()) return inFolder;
    return CardBench::lists(false) ? pathOf(name, ".wasm") : std::string();
}

/* The game being visited by forEach(), or empty for a bare file, and the
 * folder it is in: its listing is read from there, whatever is pinned. And
 * the path of its code, a bare file's included, for its hash. */
std::string visiting;
std::string visitingDir;
std::string visitingCode;

}  // namespace

/* Copied, because the folders may be read again before the caller is done
 * with the text. */
const char* WasmFiles::where() {
    static std::string said;
    said = !takesCards() || folder().empty() ? std::string("nowhere")
                                             : HostCardFolders::spoken(folder());
    return said.c_str();
}
const char* WasmFiles::lastReadFrom() {
    static std::string said;
    said = HostCardFolders::spoken(pinnedName.empty() ? folder() : pinnedDir);
    return said.c_str();
}

void WasmFiles::opening(const char* name) {
    pinnedName.clear();   // so folderOf() looks afresh
    if (name == nullptr || *name == '\0') return;
    pinnedDir = folderOf(name);
    pinnedName = name;
}

/* Asked of the platform afresh each time (HostCardFolders::cardIn()): it is
 * a few stat()s, and the mark must not outlive the card. */
int8_t WasmFiles::cardState() { return takesCards() && HostCardFolders::cardIn() ? 1 : 0; }
char WasmFiles::listingPlace() { return 'S'; }

/* A console whose profile says `cards = none` -- the Meta Portal+, which the
 * owner keeps to the games built in -- takes no game from outside. */
bool WasmFiles::takesCards() { return HostConsole::detect().cards != HostConsole::Cards::None; }

bool WasmFiles::available() {
    if (!takesCards()) return false;
    for (const std::string& dir : folders()) {
        struct stat st;
        if (stat(dir.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) return true;
    }
    return false;
}

namespace {

/* Which folders a look may open (WasmFiles::readOnly(), CardGrant.h).
 * Only the loop looks on this platform, so one copy does. Nothing said yet
 * reads nothing. */
CardGrant::Readable wanted;
uint32_t wantedGen = 0;
uint8_t passedOverNow = 0;
uint8_t passedOverLast = 0;

void forEachIn(const std::string& dir, std::vector<std::string>& seen,
               void (*visit)(const char*, uint32_t, void*), void* ctx) {
    DIR* d = opendir(dir.c_str());
    if (!d) return;
    while (struct dirent* e = readdir(d)) {
        const size_t n = strlen(e->d_name);
        if (CardGame::validId(e->d_name) && !wanted.reads(e->d_name)) {
            /* Given to nobody and the administrator is not playing: passed
             * over by its name, before anything in it is looked at. */
            ++passedOverNow;
            continue;
        }
        if (CardGame::validId(e->d_name)) {
            uint32_t bytes = 0;
            const std::string code = codeIn(dir + "/" + std::string(e->d_name), &bytes);
            if (!code.empty()) {
                /* A name two cards both have is the first card's. */
                if (std::find(seen.begin(), seen.end(), e->d_name) != seen.end()) continue;
                seen.push_back(e->d_name);
                visiting = e->d_name;
                visitingDir = dir;
                visitingCode = code;
                visit(e->d_name, bytes, ctx);
                visiting.clear();
                visitingCode.clear();
                continue;
            }
        }
        /* A bare file: a bench's alone (CardBench.h). */
        if (!CardBench::lists(false)) continue;
        if (n <= 5 || n >= 40 || strcmp(e->d_name + n - 5, ".wasm") != 0) continue;
        struct stat st;
        if (stat((dir + "/" + std::string(e->d_name)).c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
        char base[40];
        memcpy(base, e->d_name, n - 5);
        base[n - 5] = 0;
        if (!wanted.reads(base)) {
            ++passedOverNow;   // the same rule, by the same name
            continue;
        }
        if (std::find(seen.begin(), seen.end(), base) != seen.end()) continue;
        seen.push_back(base);
        visitingCode = dir + "/" + std::string(e->d_name);
        visit(base, static_cast<uint32_t>(st.st_size), ctx);
        visitingCode.clear();
    }
    closedir(d);
}

}  // namespace

void WasmFiles::forEach(void (*visit)(const char*, uint32_t, void*), void* ctx) {
    if (!takesCards()) return;
    std::vector<std::string> seen;
    passedOverNow = 0;
    for (const std::string& dir : folders()) forEachIn(dir, seen, visit, ctx);
    passedOverLast = passedOverNow;
}

uint32_t WasmFiles::readOnly(const CardGrant::Readable& readable) {
    if (wantedGen != 0 && wanted.same(readable)) return 0;
    wanted = readable;
    return ++wantedGen;
}

bool WasmFiles::stillThere(const char* name) {
    const std::string code = codeOf(name);
    return !code.empty() && isFile(code);
}

bool WasmFiles::hasFolder(const char* name) {
    return CardGame::validId(name) && !folderOf(name).empty() &&
           !codeIn(folderOf(name) + "/" + name).empty();
}

namespace {
int32_t listingIn(const std::string& dir, const char* name, char* dst, uint32_t cap) {
    if (dir.empty() || !CardGame::validId(name) || codeIn(dir + "/" + name).empty()) return -1;
    FILE* f = fopen((dir + "/" + name + "/game.txt").c_str(), "rb");
    if (!f) return 0;   // a folder with no listing: parse() refuses it for having no format
    const size_t got = fread(dst, 1, cap, f);
    fclose(f);
    return static_cast<int32_t>(got);
}
}   // namespace

int32_t WasmFiles::listingOf(const char* name, char* dst, uint32_t cap) {
    return listingIn(folderOf(name), name, dst, cap);
}

int32_t WasmFiles::listingRead(char* dst, uint32_t cap) {
    return visiting.empty() ? -1 : listingIn(visitingDir, visiting.c_str(), dst, cap);
}

namespace {

/* The hashes the last looks worked out, each with what says its file has
 * not been touched since: the same inode, size, modification and change
 * time. The change time is the kernel's -- no copy, touch or archive can set
 * it -- so a file swapped or rewritten in place is hashed again. A look
 * here runs on the loop every two seconds, and hashing every game each time
 * would cost a frame on the Pi Zero 2 W. */
/* Held as struct stat holds them: on 32-bit Android its st_ino and st_size
 * are 64 bits while ino_t and off_t are 32, and the narrowing would not
 * compile. */
using StatIno = decltype(static_cast<struct stat*>(nullptr)->st_ino);
using StatSize = decltype(static_cast<struct stat*>(nullptr)->st_size);
struct KeptHash {
    std::string path;
    StatIno ino;
    StatSize size;
    struct timespec mtime;
    struct timespec ctime;
    uint8_t hash[CardGrant::HASH_BYTES];
};
std::vector<KeptHash> keptHashes;

bool sameTime(const struct timespec& a, const struct timespec& b) {
    return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec;
}

}   // namespace

bool WasmFiles::codeHash(uint8_t (&out)[CardGrant::HASH_BYTES]) {
    if (visitingCode.empty()) return false;
    const off_t most = pieces(visitingCode) ? WasmFiles::PIECES_MAX : CODE_MAX;
    struct stat st;
    if (stat(visitingCode.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        st.st_size > most) {
        return false;
    }
    for (const KeptHash& k : keptHashes) {
        if (k.path == visitingCode && k.ino == st.st_ino && k.size == st.st_size &&
            sameTime(k.mtime, st.st_mtim) && sameTime(k.ctime, st.st_ctim)) {
            memcpy(out, k.hash, sizeof(out));
            return true;
        }
    }
    FILE* f = fopen(visitingCode.c_str(), "rb");
    if (!f) return false;
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    bool ok = mbedtls_sha256_starts_ret(&c, 0) == 0;
    uint8_t buf[4096];
    off_t total = 0;
    while (ok) {
        const size_t got = fread(buf, 1, sizeof(buf), f);
        if (got == 0) break;
        total += static_cast<off_t>(got);
        ok = total <= most && mbedtls_sha256_update_ret(&c, buf, got) == 0;
    }
    ok = ok && !ferror(f) && total == st.st_size && mbedtls_sha256_finish_ret(&c, out) == 0;
    mbedtls_sha256_free(&c);
    fclose(f);
    if (!ok) return false;
    keptHashes.erase(std::remove_if(keptHashes.begin(), keptHashes.end(),
                                    [](const KeptHash& k) { return k.path == visitingCode; }),
                     keptHashes.end());
    /* Bounded: the games a look lists, twice over for a card changing. */
    if (keptHashes.size() >= 2u * WasmFiles::MAX_FOUND) keptHashes.erase(keptHashes.begin());
    KeptHash k{visitingCode, st.st_ino, st.st_size, st.st_mtim, st.st_ctim, {}};
    memcpy(k.hash, out, sizeof(k.hash));
    keptHashes.push_back(k);
    return true;
}

namespace {
/* saves/ files are named by the console (CardGame::saveName()), but both
 * names are checked again here: nothing a game says may leave its folder. */
bool plainName(const char* s) {
    if (s == nullptr || s[0] == '\0' || s[0] == '.') return false;
    for (; *s; ++s) {
        const char c = *s;
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '.'))
            return false;
    }
    return true;
}

/* Where <name> keeps its saves: <savesRoot>/<name>/saves, on the card its
 * code is on (HostCardFolders::savesRoot()) -- beside the code on Linux, in
 * Braino's own folder on the same volume on Android. Empty when that card
 * has nowhere Braino may write, or is gone: then the game saves nothing,
 * and nothing it stores ever lands on the console. */
std::string savesOf(const char* name) {
    const std::string& dir = folderOf(name);
    if (dir.empty()) return std::string();
    const std::string root = HostCardFolders::savesRoot(dir);
    return root.empty() ? std::string() : root + "/" + name + "/saves";
}

/* What was last made, renamed or removed in `folder`, out to the card. */
void syncFolder(const std::string& folder) {
    const int fd = ::open(folder.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) return;
    ::fsync(fd);
    ::close(fd);
}

/* `path` holds exactly these bytes already. */
bool holds(const std::string& path, const uint8_t* data, uint32_t len) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || st.st_size != static_cast<off_t>(len)) return false;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> there(len);
    const bool same = fread(there.data(), 1, len, f) == len && std::equal(there.begin(), there.end(), data);
    fclose(f);
    return same;
}

/* `path` and every folder above it that is missing, below `from`, which
 * must exist: Android's Android/data/<package> is there, its
 * apps/<id>/saves not yet. Each one made is written out in the folder that
 * holds it, or a first save would be on the card in a folder that is not. */
bool madeFrom(const std::string& from, const std::string& path) {
    struct stat top;
    if (from.empty() || path.compare(0, from.size(), from) != 0 || stat(from.c_str(), &top) != 0 ||
        !S_ISDIR(top.st_mode))
        return false;
    size_t at = from.size();
    while (at < path.size()) {
        at = path.find('/', at + 1);
        if (at == std::string::npos) at = path.size();
        const std::string part = path.substr(0, at);
        struct stat st;
        if (stat(part.c_str(), &st) == 0) {
            if (!S_ISDIR(st.st_mode)) return false;
        } else if (mkdir(part.c_str(), 0755) != 0) {
            return false;
        } else {
            syncFolder(part.substr(0, part.rfind('/')));
        }
    }
    return true;
}
}   // namespace

namespace {
/* The game's data file <n>, or empty: beside its code, wherever that is. */
std::string dataOf(const char* name, uint8_t n) {
    char file[12];
    const std::string& dir = folderOf(name);
    if (dir.empty() || !CardFiles::nameOf(n, file)) return std::string();
    if (WasmFiles::hasFolder(name)) return dir + "/" + name + "/" + static_cast<const char*>(file);
    return CardBench::lists(false) ? dir + "/" + name + "data" + std::to_string(n) + ".wasm" : std::string();
}
}  // namespace

bool WasmFiles::dataHash(const char* name, uint8_t n, uint32_t most, uint8_t (&out)[CardGrant::HASH_BYTES],
                         uint32_t& bytes) {
    const std::string path = dataOf(name, n);
    if (path.empty() || !isFile(path, &bytes) || bytes > most) return false;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> all(bytes);
    const bool whole = fread(all.data(), 1, bytes, f) == bytes;
    fclose(f);
    return whole && mbedtls_sha256(all.data(), all.size(), out, 0) == 0;
}

int32_t WasmFiles::dataRead(const char* name, uint8_t n, uint32_t at, uint8_t* dst, uint32_t len) {
    const std::string path = dataOf(name, n);
    FILE* f = path.empty() ? nullptr : fopen(path.c_str(), "rb");
    if (!f) return -1;
    size_t got = 0;
    const bool ok = fseek(f, static_cast<long>(at), SEEK_SET) == 0 &&
                    ((got = fread(dst, 1, len, f)) == len || !ferror(f));
    fclose(f);
    return ok ? static_cast<int32_t>(got) : -1;
}

int32_t WasmFiles::saveRead(const char* name, const char* file, uint8_t* dst, uint32_t cap) {
    if (!CardGame::validId(name) || !plainName(file)) return CardSaves::NOT_READ;
    const std::string saves = savesOf(name);
    if (saves.empty()) return CardSaves::NOT_READ;
    FILE* f = fopen((saves + "/" + file).c_str(), "rb");
    if (!f) return errno == ENOENT ? CardSaves::NOT_THERE : CardSaves::NOT_READ;
    const size_t got = fread(dst, 1, cap, f);
    const bool ok = got == cap || !ferror(f);
    fclose(f);
    return ok ? static_cast<int32_t>(got) : CardSaves::NOT_READ;
}

bool WasmFiles::saveWrite(const char* name, const char* file, const uint8_t* data, uint32_t len) {
    if (!CardGame::validId(name) || !plainName(file) || folderOf(name).empty()) return false;
    const std::string dir = folderOf(name) + "/" + name;
    if (codeIn(dir).empty()) return false;      // only a game in a folder keeps files
    /* The folder above the saves root must be there already -- the card's
     * top, or the Android/data/<package> Android made -- so a card gone
     * from under its mount point is never written to as a fresh folder. */
    std::string root = HostCardFolders::savesRoot(folderOf(name));
    if (root.empty()) return false;
    /* A folder named with no '/' (BRAINO_APPS=apps on a PC) is in the one
     * the program was started from. */
    if (root.find('/') == std::string::npos) root = "./" + root;
    const std::string saves = root + "/" + name + "/saves";
    const size_t cut = root.rfind('/');
    if (!madeFrom(cut == 0 ? std::string("/") : root.substr(0, cut), saves)) return false;
    /* Written beside and renamed over, so a card pulled halfway leaves the
     * old file whole -- and out on the card, not in the kernel's memory,
     * before this returns: the new file first, or the rename could reach the
     * card ahead of what is in it; the file again once it is renamed; then
     * the folder, which is where the rename is. The second is for FAT32:
     * the kernel's rename there makes an entry with no size and no start,
     * or keeps the replaced file's, and puts the right ones in only when
     * the file is next written out, which syncing the folder does not do. A
     * card comes out, and a Pi loses its power, with no warning; `flush` on
     * a FAT32 mount covers what is written before a file is closed only,
     * and exFAT has no such option. */
    const std::string path = saves + "/" + file;
#if GUME_HOST_TEST_HOOKS
    /* BRAINO_SLOW_CARD_MS (a BRAINO_TEST_HOOKS build only): every save takes
     * that much longer, as on a worn card (wasm/sandbox/wake.py). */
    const char* slow = getenv("BRAINO_SLOW_CARD_MS");
    if (slow) usleep(static_cast<useconds_t>(atoi(slow)) * 1000u);
#endif
    /* A game may store its state every frame. Each write waits for the card,
     * and only so much waiting is not charged to the game (WasmGuard.h,
     * CARD_WAIT_MS), so the same bytes again are not written again. */
    static std::string unsure;   // renamed, and the card then refused it
    if (path != unsure && holds(path, data, len)) return true;
    const std::string part = path + ".part";
    FILE* f = fopen(part.c_str(), "wb");
    if (!f) return false;
    const bool ok = fwrite(data, 1, len, f) == len && fflush(f) == 0 && ::fsync(fileno(f)) == 0;
    if (!ok || rename(part.c_str(), path.c_str()) != 0) {
        fclose(f);
        ::remove(part.c_str());
        return false;
    }
    const bool out = ::fsync(fileno(f)) == 0;
    fclose(f);
    syncFolder(saves);
    unsure = out ? std::string() : path;
    return out;
}

bool WasmFiles::inPieces(const char* name) { return pieces(codeOf(name)); }

bool WasmFiles::pieceRead(const char* name, uint32_t at, uint8_t* dst, uint32_t bytes) {
    const std::string code = codeOf(name);
    const int fd = pieces(code) ? ::open(code.c_str(), O_RDONLY | O_CLOEXEC) : -1;
    if (fd < 0) return false;
    uint32_t got = 0;
    while (got < bytes) {
        const ssize_t n = ::pread(fd, dst + got, bytes - got, static_cast<off_t>(at) + got);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        got += static_cast<uint32_t>(n);
    }
    ::close(fd);
    return got == bytes;
}

int32_t WasmFiles::size(const char* name) {
    uint32_t bytes = 0;
    const std::string code = codeOf(name);
    if (code.empty() || !isFile(code, &bytes)) return -1;
    return static_cast<int32_t>(bytes);
}

int32_t WasmFiles::read(const char* name, uint8_t* dst, uint32_t cap) {
    const std::string code = codeOf(name);
    FILE* f = code.empty() ? nullptr : fopen(code.c_str(), "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    int32_t got = -1;
    if (size >= 0 && static_cast<uint32_t>(size) <= cap &&
        fread(dst, 1, static_cast<size_t>(size), f) == static_cast<size_t>(size))
        got = static_cast<int32_t>(size);
    fclose(f);
    return got;
}

bool WasmFiles::writeChunk(const char* name, uint32_t offset, const uint8_t* data, size_t len) {
    if (!CardBench::takesPut()) return false;   // a bare file no product would run
    const std::string path = pathOf(name, ".wasm");
    if (path.empty()) return false;
    FILE* f = fopen(path.c_str(), offset == 0 ? "wb" : "ab");
    if (!f) return false;
    const bool ok = ftell(f) == static_cast<long>(offset) && fwrite(data, 1, len, f) == len;
    fclose(f);
    return ok;
}

bool WasmFiles::appendLog(const char* name, const char* text, size_t len) {
    if (!CardBench::keepsLog()) return false;   // a product writes no log (WasmLog.h)
    const std::string path = pathOf(name, ".log");
    FILE* f = path.empty() ? nullptr : fopen(path.c_str(), "ab");
    if (!f) return false;
    const bool ok = fwrite(text, 1, len, f) == len;
    fclose(f);
    return ok;
}

bool WasmFiles::readLog(const char* name, void (*line)(const char*, void*), void* ctx) {
    const std::string path = pathOf(name, ".log");
    FILE* f = path.empty() ? nullptr : fopen(path.c_str(), "rb");
    if (!f) return false;
    char buf[256];
    while (fgets(buf, sizeof(buf), f)) {
        const size_t n = strlen(buf);
        if (n && buf[n - 1] == '\n') buf[n - 1] = 0;
        line(buf, ctx);
    }
    fclose(f);
    return true;
}

bool WasmFiles::removeLog(const char* name) {
    const std::string path = pathOf(name, ".log");
    return !path.empty() && ::remove(path.c_str()) == 0;
}

/* DISCOVERY on the Linux platform and Android: the apps folder stands in
 * for the card, and listing it takes microseconds, so it is looked at from
 * the loop, at most every two seconds, while watched. A file copied into the
 * folder arrives on the launcher the way a card's apps do on a board, and on
 * Android so does a card put in: its volume's folder joins the list. */
namespace {

bool watching = false;
uint32_t changeCount = 0;
uint32_t lastLookMs = 0;
bool looked = false;
uint32_t lookedGen = 0;      // the wantedGen the last look was made for
uint8_t loggedPassedOver = 0xFF;
int8_t lookedCard = 0;       // cardState() at the last look
WasmFiles::Found published[WasmFiles::MAX_FOUND];
uint8_t publishedCount = 0;

struct Gather {
    WasmFiles::Found list[WasmFiles::MAX_FOUND];
    uint8_t count = 0;
};

void gather(const char* name, uint32_t bytes, void* ctx) {
    Gather& g = *static_cast<Gather*>(ctx);
    if (g.count >= WasmFiles::MAX_FOUND || strlen(name) >= sizeof(g.list[0].name)) return;
    WasmFiles::describe(g.list[g.count++], name, bytes);
}

void look() {
    const uint32_t now = millis();
    /* Who is playing changed what may be read -- the administrator came,
     * or went: looked at again at once, even on a console that otherwise
     * reads its card once, as it starts (the Pi). */
    const bool readerChanged = looked && wantedGen != lookedGen;
    /* A console that reads its card once, as it starts, has looked. */
    if (looked && !readerChanged && HostConsole::detect().cards == HostConsole::Cards::Start) return;
    if (!watching || (looked && !readerChanged && now - lastLookMs < 2000)) return;
    lastLookMs = now;
    lookedGen = wantedGen;
    Gather g;
    WasmFiles::forEach(gather, &g);
    bool same = looked && g.count == publishedCount;
    for (uint8_t i = 0; same && i < g.count; ++i) {
        same = memcmp(&g.list[i], &published[i], sizeof(WasmFiles::Found)) == 0;
    }
    /* A card with no games on it changes no list, only the launcher's card
     * mark, which is drawn again when this count moves. */
    const int8_t card = WasmFiles::cardState();
    const bool cardMoved = looked && card != lookedCard;
    lookedCard = card;
    looked = true;
    if (!same || passedOverLast != loggedPassedOver) {
        loggedPassedOver = passedOverLast;
        Serial.printf("[wasm] discovery: %u app(s), %u passed over (given to nobody)\n",
                      static_cast<unsigned>(g.count), static_cast<unsigned>(passedOverLast));
    }
    if (same && !cardMoved) return;
    memcpy(published, g.list, sizeof(published));
    publishedCount = g.count;
    ++changeCount;
}

}  // namespace

void WasmFiles::watch(bool on) { watching = on; }
bool WasmFiles::looking() { return false; }   // looked for on the loop, in changes()
uint32_t WasmFiles::listedFor() { return lookedGen; }
bool WasmFiles::reading() { return false; }

uint32_t WasmFiles::changes() {
    look();
    return changeCount;
}

uint8_t WasmFiles::found(Found* out, uint8_t cap) {
    const uint8_t n = publishedCount < cap ? publishedCount : cap;
    memcpy(out, published, n * sizeof(Found));
    return n;
}

#endif  // GUME_CARD_GAMES
