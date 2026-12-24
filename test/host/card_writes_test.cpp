// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a card game stores, from the call to the card: host/src/HostWasmFiles.cpp
 * itself, on folders made for the test, and the card mark's answer from
 * host/src/HostCardFolders.cpp.
 *
 *   - a save is out on the card before the call returns: the new file is
 *     synced before it is renamed over the old one, and again after, which
 *     is when FAT32 gets its size and start, and then the folder (issue 81:
 *     a card comes out, and a Pi loses its power, unannounced);
 *   - a save that cannot be written out leaves the old one and no .part file;
 *   - a platform whose saves are apart from the games (Android: Braino's own
 *     folder on the same card) has them written and read back there, and
 *     nothing beside the code; one with nowhere to save writes nothing;
 *   - with one game in two folders, an open game keeps to the folder it was
 *     opened from, and a closed one is read from where it is now;
 *   - a folder named without a '/' keeps saves;
 *   - the card mark is whole only while a card is mounted, and the launcher is
 *     told when that changes even if the card brought no game.
 *
 * The platform behind it is this file: which folders there are, where they
 * save, which console it is. fsync() and rename() are this file's too, so it
 * can say in what order they were asked for.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -DGUME_CARD_GAMES=1 -Ihost/shim -Ihost/src -Isrc -Iinclude test/host/card_writes_test.cpp host/src/HostWasmFiles.cpp host/src/HostSha256.cpp -o card_writes_test && ./card_writes_test
 */

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <Arduino.h>

#include "HostCardFolders.h"
#include "HostConsole.h"
#include "HostPlatform.h"
#include "wasm/WasmFiles.h"

namespace {

int checks = 0;
int failures = 0;

void check(bool ok, const char* what, int line) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAILED line %d: %s\n", line, what);
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

/* What was asked of the kernel, in order. */
std::vector<std::string> asked;
bool refuseSync = false;
std::string refuseOnly;   // or only this file's

HostConsole::Profile profile;
HostConsole::Source from = HostConsole::Source::Matched;
std::string data;
uint32_t clockMs = 0;

/* saves/ of a folder of games: beside them unless said here. */
bool apart = false;
std::map<std::string, std::string> savesIn;

}   // namespace

extern "C" int fsync(int fd) {
    char link[64], path[512];
    std::snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
    const ssize_t n = readlink(link, path, sizeof(path) - 1);
    path[n > 0 ? n : 0] = '\0';
    asked.push_back("sync " + std::string(path));
    if (refuseSync || (!refuseOnly.empty() && refuseOnly == path)) {
        errno = EIO;
        return -1;
    }
    return static_cast<int>(syscall(SYS_fsync, fd));
}

extern "C" int rename(const char* a, const char* b) noexcept {
    asked.push_back("rename " + std::string(b));
    return static_cast<int>(syscall(SYS_renameat2, AT_FDCWD, a, AT_FDCWD, b, 0));
}

/* ---- the platform -------------------------------------------------------- */

HardwareSerial Serial;
size_t HardwareSerial::write(uint8_t) { return 1; }
size_t HardwareSerial::write(const uint8_t*, size_t n) { return n; }
void HardwareSerial::flush() {}
size_t Print::write(const uint8_t*, size_t n) { return n; }
size_t Print::printf(const char*, ...) { return 0; }
uint32_t millis() { return clockMs; }

const HostConsole::Profile& HostConsole::detect() { return profile; }
HostConsole::Source HostConsole::source() { return from; }
const std::string& HostPlatform::dataDir() { return data; }

void WasmFiles::describe(Found& f, const char* name, uint32_t bytes) {
    std::memset(&f, 0, sizeof(f));
    std::snprintf(f.name, sizeof(f.name), "%s", name);
    f.bytes = bytes;
}

/* Linux's HostCardFolders, whole, but for savesRoot(): its own answer is
 * asked for under another name, and this one stands in for a platform whose
 * saves are apart, as Android's build takes Android's. */
#define savesRoot linuxSavesRoot
#include "HostCardFolders.cpp"
#undef savesRoot

namespace HostCardFolders {
std::string savesRoot(const std::string& folder) {
    if (!apart) return linuxSavesRoot(folder);
    const auto it = savesIn.find(folder);
    return it == savesIn.end() ? std::string() : it->second;
}
}   // namespace HostCardFolders

namespace {

std::string work;

void put(const std::string& path, const std::string& text) {
    for (size_t at = path.find('/', 1); at != std::string::npos; at = path.find('/', at + 1))
        mkdir(path.substr(0, at).c_str(), 0755);
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) std::exit(2);
    std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
}

std::string get(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return "(none)";
    char buf[256];
    const size_t n = std::fread(buf, 1, sizeof(buf), f);
    std::fclose(f);
    return std::string(buf, n);
}

bool there(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool save(const char* game, const std::string& text) {
    return WasmFiles::saveWrite(game, "d-1-s", reinterpret_cast<const uint8_t*>(text.data()),
                                static_cast<uint32_t>(text.size()));
}

std::string load(const char* game) {
    uint8_t buf[64];
    const int32_t n = WasmFiles::saveRead(game, "d-1-s", buf, sizeof(buf));
    return n < 0 ? "(none)" : std::string(reinterpret_cast<char*>(buf), static_cast<size_t>(n));
}

/* Where `what` is in `asked`, or -1. */
int at(const std::string& what) {
    for (size_t i = 0; i < asked.size(); ++i) {
        if (asked[i] == what) return static_cast<int>(i);
    }
    return -1;
}

void savedToTheCard(const std::string& one) {
    const std::string game = one + "/duel", saves = game + "/saves", file = saves + "/d-1-s";
    asked.clear();
    CHECK(save("duel", "first"));
    CHECK(get(file) == "first");
    CHECK(!there(file + ".part"));
    /* The new file, the rename, the file under its own name, the folder. */
    CHECK(at("sync " + file + ".part") >= 0);
    CHECK(at("sync " + file + ".part") < at("rename " + file));
    CHECK(at("rename " + file) >= 0);
    CHECK(at("rename " + file) < at("sync " + file));
    CHECK(at("sync " + file) < at("sync " + saves));
    /* saves/ itself was made for it, in the game's folder. */
    CHECK(at("sync " + game) >= 0);
    asked.clear();
    CHECK(save("duel", "second"));
    CHECK(load("duel") == "second");
    CHECK(asked.size() == 4);
    /* The same again, as a game that stores every frame asks: kept, and the
     * card is not made to wait. As long but different is written. */
    asked.clear();
    CHECK(save("duel", "second"));
    CHECK(asked.empty());
    CHECK(save("duel", "secone"));
    CHECK(asked.size() == 4);
    CHECK(save("duel", "second"));

    /* A card that will not take it: said, and the old save is whole. */
    asked.clear();
    refuseSync = true;
    CHECK(!save("duel", "third"));
    refuseSync = false;
    CHECK(at("rename " + file) < 0);
    CHECK(get(file) == "second");
    CHECK(!there(file + ".part"));

    /* Refused only after the rename: said, and the same bytes asked for
     * again are written, not taken as kept. */
    refuseOnly = file;
    CHECK(!save("duel", "fourth"));
    refuseOnly.clear();
    asked.clear();
    CHECK(save("duel", "fourth"));
    CHECK(asked.size() == 4);
    CHECK(save("duel", "second"));

    /* Only a game in a folder, and only a plain name. */
    CHECK(!save("nobody", "x"));
    const uint8_t x = 'x';
    CHECK(!WasmFiles::saveWrite("duel", "../out", &x, 1));
}

void savedApart(const std::string& one, const std::string& two) {
    /* As Android has it: the card's top is not Braino's to write, its own
     * folder on the same card is. */
    const std::string own = work + "/cardone/Android/data/pkg";
    apart = true;
    savesIn.clear();
    savesIn[one] = own + "/apps";
    /* Android made no folder yet: nothing is made in its place. */
    CHECK(!save("keeper", "early"));
    CHECK(!there(own));
    put(own + "/files", "");
    CHECK(save("keeper", "apart"));
    CHECK(get(own + "/apps/keeper/saves/d-1-s") == "apart");
    CHECK(load("keeper") == "apart");
    CHECK(!there(one + "/keeper/saves"));
    /* What another console left beside the code is not this one's. */
    put(one + "/keeper/saves/d-1-s", "beside");
    CHECK(load("keeper") == "apart");
    /* A card with nowhere to write: nothing kept, and nothing on another. */
    CHECK(!save("only", "x"));
    CHECK(load("only") == "(none)");
    CHECK(!there(two + "/only/saves"));
    apart = false;
}

void twoCards(const std::string& one, const std::string& two) {
    put(two + "/duel/game.wasm", "code");
    put(two + "/duel/saves/d-1-s", "two's");
    WasmFiles::opening("duel");
    CHECK(load("duel") == "second");
    /* Its card is pulled mid-game. */
    CHECK(std::rename((work + "/cardone").c_str(), (work + "/pulled").c_str()) == 0);
    CHECK(!WasmFiles::stillThere("duel"));
    CHECK(!save("duel", "late"));
    CHECK(load("duel") == "(none)");
    CHECK(get(two + "/duel/saves/d-1-s") == "two's");
    CHECK(!there(one));
    /* Closed: the launcher offers the other card's now, and so does Scores. */
    WasmFiles::opening(nullptr);
    CHECK(WasmFiles::stillThere("duel"));
    CHECK(load("duel") == "two's");
    CHECK(std::rename((work + "/pulled").c_str(), (work + "/cardone").c_str()) == 0);
    CHECK(load("duel") == "second");
}

void bySlashlessName() {
    /* The list is read once a run, so this is a run of its own (main()). */
    CHECK(save("duel", "near"));
    CHECK(get("apps/duel/saves/d-1-s") == "near");
    CHECK(load("duel") == "near");
}

void theMark() {
    /* A console's slot: whole only while something is mounted there. /proc
     * is a mount every Linux has and /nowhere is none; the folder beside the
     * console's own data is on the card it started from, not in the slot. */
    from = HostConsole::Source::Matched;
    setenv("BRAINO_APPS", ("/nowhere/apps:" + work + "/data/apps").c_str(), 1);
    CHECK(WasmFiles::cardState() == 0);
    WasmFiles::watch(true);
    const uint32_t before = WasmFiles::changes();
    clockMs += 5000;
    CHECK(WasmFiles::changes() == before);
    /* An empty slot's folder is no card. */
    mkdir((work + "/slot").c_str(), 0755);
    setenv("BRAINO_APPS", (work + "/slot/apps").c_str(), 1);
    CHECK(WasmFiles::cardState() == 0);
    /* One goes in, with no game on it: the launcher is told once. */
    setenv("BRAINO_APPS", ("/proc/apps:" + work + "/data/apps").c_str(), 1);
    CHECK(WasmFiles::cardState() == 1);
    clockMs += 5000;
    CHECK(WasmFiles::changes() == before + 1);
    clockMs += 5000;
    CHECK(WasmFiles::changes() == before + 1);
    /* The console's own data on a mount of its own is still not a card. */
    data = "/proc";
    CHECK(WasmFiles::cardState() == 0);
    data = work + "/data";
    /* And out. */
    setenv("BRAINO_APPS", ("/nowhere/apps:" + work + "/data/apps").c_str(), 1);
    clockMs += 5000;
    CHECK(WasmFiles::changes() == before + 2);
    /* A computer has no slot: its folder stands for the card. */
    from = HostConsole::Source::Computer;
    CHECK(WasmFiles::cardState() == 1);
    /* A console that takes no cards has none. */
    profile.cards = HostConsole::Cards::None;
    CHECK(WasmFiles::cardState() == 0);
    profile.cards = HostConsole::Cards::Watch;
}

}   // namespace

int main(int argc, char**) {
    if (argc == 2) {   // the second run, inside the first one's folder
        setenv("BRAINO_APPS", "apps", 1);
        bySlashlessName();
        if (failures) std::printf("card_writes_test, BRAINO_APPS=apps: %d failed\n", failures);
        return failures == 0 ? 0 : 1;
    }
    char made[] = "/tmp/braino-card-writes-XXXXXX";
    if (!mkdtemp(made)) return 2;
    work = made;
    data = work + "/data";
    const std::string one = work + "/cardone/apps", two = work + "/cardtwo/apps";
    put(one + "/duel/game.wasm", "code");
    put(one + "/keeper/game.wasm", "code");
    put(two + "/only/game.wasm", "code");
    put(work + "/apps/duel/game.wasm", "code");
    mkdir(data.c_str(), 0755);
    setenv("BRAINO_APPS", (one + ":" + two).c_str(), 1);

    savedToTheCard(one);
    savedApart(one, two);
    twoCards(one, two);
    theMark();

    char self[512];
    const ssize_t n = readlink("/proc/self/exe", self, sizeof(self) - 1);
    self[n > 0 ? n : 0] = '\0';
    CHECK(std::system(("cd '" + work + "' && '" + std::string(self) + "' slashless").c_str()) == 0);
    if (std::system(("rm -rf '" + work + "'").c_str()) != 0) std::printf("left %s\n", work.c_str());
    std::printf("card_writes_test: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
