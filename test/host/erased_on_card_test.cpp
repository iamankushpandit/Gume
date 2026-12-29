// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a card keeps of a setting that was changed, a network that was
 * forgotten and a console that was reset: nothing. host/src/HostNvs.cpp,
 * HostDataFiles.cpp and HostErase.cpp themselves, in a folder made for each
 * case.
 *
 * A file that is renamed over or deleted leaves its bytes where they were:
 * only its name goes. So this holds on to every file it sees in the folder and
 * reads it once it has no name any more: zeros, and synced.
 *
 * And the power may go at any moment. fsync(), rename() and unlink() are this
 * file's too, so that before and after each it can look at what the next start
 * would find, in each of the ways a card may have it by then: the names as
 * they are or as the folder was last synced, the bytes as they are or as they
 * were last synced. It is the old file or the new one, whole, every time; and
 * an old one that is not overwritten yet has a name, for the next start to
 * find it by.
 *
 * Every case runs twice: on a file system that can exchange two names (ext4,
 * where every card image keeps its settings) and on one that cannot (exFAT).
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/shim -Ihost/src -Isrc -Iinclude test/host/erased_on_card_test.cpp host/src/HostNvs.cpp host/src/HostDataFiles.cpp host/src/HostErase.cpp -o erased_on_card_test && ./erased_on_card_test
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <Preferences.h>

#include "HostPlatform.h"
#include "HostSecret.h"
#include "hal/DataFiles.h"

/* ------------------------------------ what the rest of the host would answer */

namespace {
std::string data;   // the data folder

/* Sealing, as far as a reader of the card can tell. */
std::vector<uint8_t> turned(const std::vector<uint8_t>& in) {
    std::vector<uint8_t> out(in.rbegin(), in.rend());
    for (uint8_t& b : out) b ^= 0x5a;
    return out;
}
}   // namespace

const std::string& HostPlatform::dataDir() { return data; }
bool HostSecret::available() { return true; }
bool HostSecret::seal(const std::string&, const std::vector<uint8_t>& plain, std::vector<uint8_t>& out) {
    out = turned(plain);
    return true;
}
bool HostSecret::open(const std::string&, const std::vector<uint8_t>& sealed, std::vector<uint8_t>& out) {
    out = turned(sealed);
    return true;
}

namespace {

/* ------------------------------------------------------------- the card */

struct File {
    int fd = -1;          // held open, so that it can be read without a name
    std::string synced;   // what the card has of it for certain
    bool held = false;    // it had something in it once
};
using Names = std::map<std::string, ino_t>;   // "nvs.txt", "files/p1-math"

std::map<ino_t, File> files;    // every one ever seen, with a name or without
Names names, syncedNames;       // as they are, and as they are for certain
std::string watched;            // the file a start is to find whole
std::set<std::string> found;    // and what it would find, at each moment looked at
bool nameless = false;          // whether something was left without a name in between

bool exchanges = true;          // this file system can exchange two names
std::string refused;            // the path of what cannot be synced just now
bool foldersSync = true;        // it has a sync for a folder

std::string inside(int fd) {
    std::string all;
    char part[4096];
    for (ssize_t n; (n = ::pread(fd, part, sizeof(part), static_cast<off_t>(all.size()))) > 0;) {
        all.append(part, static_cast<size_t>(n));
    }
    return all;
}

constexpr const char* NO_FILE = "(no file)";
bool blank(const std::string& text) { return text.find_first_not_of('\0') == std::string::npos; }

void look() {
    names.clear();
    for (const std::string folder : {"", "files/"}) {
        DIR* d = ::opendir((data + "/" + folder).c_str());
        if (!d) continue;
        while (const dirent* e = ::readdir(d)) {
            const std::string path = data + "/" + folder + e->d_name;
            struct stat st;
            if (::stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
            names[folder + e->d_name] = st.st_ino;
            File& f = files[st.st_ino];
            if (f.fd < 0) f.fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
        }
        ::closedir(d);
    }
    for (auto& f : files) f.second.held = f.second.held || !blank(inside(f.second.fd));
}

/* Files without a name, and whether there is nothing left in any of them. */
bool blankWithoutName(int* heldOnce = nullptr) {
    std::set<ino_t> named;
    for (const auto& one : names) named.insert(one.second);
    bool blankAll = true;
    for (const auto& one : files) {
        if (named.count(one.first)) continue;
        if (heldOnce) *heldOnce += one.second.held;
        blankAll = blankAll && blank(inside(one.second.fd)) && blank(one.second.synced);
    }
    return blankAll;
}

void ifThePowerWentNow() {
    look();
    nameless = nameless || !blankWithoutName();
    for (const Names* which : {&names, &syncedNames}) {
        const auto it = which->find(watched);
        if (it == which->end()) {
            found.insert(NO_FILE);
        } else {
            const File& f = files.at(it->second);
            found.insert({inside(f.fd), f.synced});
        }
    }
}

int sync(int fd, long call) {
    ifThePowerWentNow();
    char link[64], path[512];
    std::snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
    const ssize_t n = ::readlink(link, path, sizeof(path) - 1);
    path[n > 0 ? n : 0] = '\0';
    if (refused == path) {
        errno = EIO;
        return -1;
    }
    const int rc = static_cast<int>(::syscall(call, fd));
    struct stat st;
    if (rc != 0 || ::fstat(fd, &st) != 0) return rc;
    if (S_ISDIR(st.st_mode)) {
        const bool inner = data != path;
        for (auto it = syncedNames.begin(); it != syncedNames.end();) {
            const bool here = (it->first.find('/') != std::string::npos) == inner;
            it = here ? syncedNames.erase(it) : std::next(it);
        }
        for (const auto& one : names) {
            if ((one.first.find('/') != std::string::npos) == inner) syncedNames.insert(one);
        }
    } else if (files.count(st.st_ino)) {
        files[st.st_ino].synced = inside(files[st.st_ino].fd);
    }
    ifThePowerWentNow();
    if (S_ISDIR(st.st_mode) && !foldersSync) {
        errno = EINVAL;
        return -1;
    }
    return rc;
}

}   // namespace

extern "C" int fsync(int fd) { return sync(fd, SYS_fsync); }
extern "C" int fdatasync(int fd) { return sync(fd, SYS_fdatasync); }

extern "C" int renameat2(int, const char* a, int, const char* b, unsigned flags) noexcept {
    if (flags && !exchanges) {
        errno = EINVAL;
        return -1;
    }
    ifThePowerWentNow();
    const int rc = static_cast<int>(::syscall(SYS_renameat2, AT_FDCWD, a, AT_FDCWD, b, flags));
    ifThePowerWentNow();
    return rc;
}
extern "C" int rename(const char* a, const char* b) noexcept { return ::renameat2(AT_FDCWD, a, AT_FDCWD, b, 0); }
extern "C" int unlink(const char* path) noexcept {
    ifThePowerWentNow();
    const int rc = static_cast<int>(::syscall(SYS_unlinkat, AT_FDCWD, path, 0));
    ifThePowerWentNow();
    return rc;
}

namespace {

/* ------------------------------------------------------- doing and looking */

const char* caseName = "";
int failures = 0;

void expect(bool ok, int line, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAILED line %d (%s, %s): %s\n", line, caseName,
                exchanges ? "names can be exchanged" : "names cannot be exchanged", what);
}
#define EXPECT(cond, what) expect((cond), __LINE__, what)

std::string get(const std::string& name) {
    const int fd = ::open((data + "/" + name).c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return NO_FILE;
    const std::string all = inside(fd);
    ::close(fd);
    return all;
}
bool there(const char* name) { return ::access((data + "/" + name).c_str(), F_OK) == 0; }
bool stored(const char* key) { return get("nvs.txt").find(std::string("\t") + key + "\t") != std::string::npos; }

/* A file as an earlier run left it: on the card, name and all. */
void left(const std::string& name, const std::string& text) {
    if (name.find('/') != std::string::npos) ::mkdir((data + "/files").c_str(), 0700);
    std::FILE* f = std::fopen((data + "/" + name).c_str(), "wb");
    std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
    look();
    syncedNames = names;
    for (auto& one : files) one.second.synced = inside(one.second.fd);
}

/* How many files that had something in them have no name any more; and there
 * is nothing left in one of them. */
int gone(int line) {
    look();
    int held = 0;
    expect(blankWithoutName(&held), line, "what a file without a name held is still on the card");
    return held;
}

enum class Rule : uint8_t {
    Whole,      // a start finds the old file or the new one, and nothing else is left of the old
    OrNone,     // or none, because it was to go: zeros are no practice record (Practice::valid())
    OldStays,   // the card could not take the change, so the old one is not to be touched
};

/* One change to one file, from the call to its return. */
template <class Work>
void change(int line, const std::string& file, Rule rule, Work work) {
    watched = file;
    found.clear();
    nameless = false;
    ifThePowerWentNow();
    const std::set<std::string> before = found;
    work();
    ifThePowerWentNow();
    const std::string after = get(file);
    for (const std::string& one : found) {
        const bool none = rule == Rule::OrNone && (blank(one) || one == NO_FILE);
        expect(before.count(one) || one == after || none, line,
               "a power cut on the way leaves neither the old file nor the new");
    }
    if (rule == Rule::OldStays) return;
    gone(line);
    /* Without the exchange an old file has no name for a moment. */
    expect(!nameless || !exchanges, line, "a power cut on the way leaves a copy that nothing finds again");
}
#define SETTINGS(...) change(__LINE__, "nvs.txt", Rule::Whole, [&] { __VA_ARGS__; })
#define PRACTICE(name, ...) change(__LINE__, "files/" name, Rule::Whole, [&] { __VA_ARGS__; })
#define PRACTICE_GOES(name, ...) change(__LINE__, "files/" name, Rule::OrNone, [&] { __VA_ARGS__; })

bool write(const char* name, const std::string& text) { return DataFiles::write(name, text.data(), text.size()); }

/* ------------------------------------------------------------- the cases */

/* A player, a saved game, a score and a network, as the firmware stores them.
 * The game makes the file longer than a block, and the network is at its end. */
void playedWith(Preferences& prefs) {
    const std::string game(3000, 'x');
    SETTINGS(prefs.begin("cydkids"));
    SETTINGS(prefs.putString("pname1", "Ann"));
    SETTINGS(prefs.putBytes("p1_game", game.data(), game.size()));
    SETTINGS(prefs.putUInt("p1_math", 12));
    SETTINGS(prefs.putString("wifiSsid", "home"));
    SETTINGS(prefs.putString("wifiPass", "correct horse"));
    SETTINGS(prefs.putUInt("p1_math", 15));
}

/* As Board::clearWifiCredentials() does it. */
void forgotten() {
    Preferences prefs;
    playedWith(prefs);
    EXPECT(stored("wifiSsid") && stored("wifiPass"), "the network is stored");
    SETTINGS(prefs.remove("wifiSsid"));
    SETTINGS(prefs.remove("wifiPass"));
    EXPECT(!stored("wifiSsid") && !stored("wifiPass"), "the network is not stored any more");
    EXPECT(stored("pname1") && stored("p1_math"), "and the player is");
    EXPECT(gone(__LINE__) == 7, "each copy on the way here was looked at");
}

/* As Board::factoryReset() does it. */
void reset() {
    Preferences prefs;
    playedWith(prefs);
    PRACTICE("p1-math", write("p1-math", "monday"));
    PRACTICE("p1-math", write("p1-math", "tuesday"));
    PRACTICE("p2-time", write("p2-time", "monday"));
    SETTINGS(prefs.remove("wifiSsid"));
    SETTINGS(prefs.remove("wifiPass"));
    PRACTICE_GOES("p1-math", DataFiles::removeAll());
    SETTINGS(prefs.clear());
    EXPECT(get("nvs.txt").empty(), "nothing is stored");
    look();
    EXPECT(names.size() == 1, "and there is no other file");
    EXPECT(gone(__LINE__) == 11, "each copy on the way here was looked at");
}

/* Settings from before the password was sealed: rewritten as they are read. */
void readableFromBefore() {
    left("nvs.txt", "cydkids\tpname1\t21\t416e6e00\ncydkids\twifiPass\t21\t686f72736500\n");
    Preferences prefs;
    SETTINGS(prefs.begin("cydkids"));
    EXPECT(prefs.getString("pname1") == "Ann" && prefs.getString("wifiPass") == "horse", "they are read");
    EXPECT(get("nvs.txt").find("686f727365") == std::string::npos && stored("wifiPass"), "and sealed");
    EXPECT(gone(__LINE__) == 1, "the readable copy was looked at");
}

/* The power went half way through a change: the next start clears up. */
void leftByAPowerCut() {
    left("nvs.txt", "cydkids\tpname1\t21\t416e6e00\n");
    left("nvs.txt.tmp", "cydkids\tpname1\t21\t42656e00\n");
    left("files/p1-math", "tuesday");
    left("files/p1-math.tmp", "monday");
    Preferences prefs;
    SETTINGS(prefs.begin("cydkids"));
    EXPECT(prefs.getString("pname1") == "Ann" && !there("nvs.txt.tmp"), "the settings are read, and the rest is gone");
    PRACTICE("p1-math", DataFiles::available());
    EXPECT(get("files/p1-math") == "tuesday" && !there("files/p1-math.tmp"), "and so with a practice file");
    EXPECT(gone(__LINE__) == 2, "both were looked at");
}

/* A card that is full: what was stored stays, the change that did not fit is
 * undone and said to be, and the next one that fits is stored without it. */
void cardIsFull() {
    Preferences prefs;
    SETTINGS(prefs.begin("cydkids"));
    SETTINGS(prefs.putString("pname1", "Ann"));
    refused = data + "/nvs.txt.tmp";
    SETTINGS(prefs.putUInt("p1_math", 12));
    EXPECT(stored("pname1") && !stored("p1_math") && !there("nvs.txt.tmp"), "the old settings stay");
    refused.clear();
    SETTINGS(prefs.putUInt("p1_time", 7));
    EXPECT(!stored("p1_math") && !prefs.isKey("p1_math") && stored("p1_time"), "the one that fits is stored, and the refused one is not");

    PRACTICE("p1-math", write("p1-math", "monday"));
    refused = data + "/files/p1-math.tmp";
    PRACTICE("p1-math", EXPECT(!write("p1-math", "tuesday"), "it says that it was not written"));
    EXPECT(get("files/p1-math") == "monday" && !there("files/p1-math.tmp"), "the old practice file stays");
}

/* A card that cannot say that the new name is out on it: the next start may
 * still find the old copy, so nothing touches it until the card can. */
void nameNotOut(const std::string& folder, const std::string& file, const std::function<void(int)>& put) {
    const std::string other = file + ".tmp";
    change(__LINE__, file, Rule::Whole, [&] { put(1); });
    refused = folder;
    change(__LINE__, file, Rule::OldStays, [&] { put(2); });
    if (!exchanges) return;   // it has no name here, so nothing finds it again
    const std::string old = get(other);
    change(__LINE__, file, Rule::OldStays, [&] { put(3); });
    EXPECT(!blank(old) && get(other) == old, "it keeps the other name for as long as that lasts");
    refused.clear();
    change(__LINE__, file, Rule::Whole, [&] { put(4); });
    EXPECT(!there(other.c_str()), "and is overwritten as soon as it can be");
}
void settingsNotOut() {
    Preferences prefs;
    playedWith(prefs);
    nameNotOut(data, "nvs.txt", [&](int n) { prefs.putUInt("p1_math", static_cast<uint32_t>(n)); });
}
void practiceNotOut() {
    nameNotOut(data + "/files", "files/p1-math", [](int n) { write("p1-math", std::to_string(n)); });
}

/* A network share: a name is out there as soon as it is given, and a folder
 * has no sync. Nothing waits for one. */
void noSyncForFolders() {
    foldersSync = false;
    Preferences prefs;
    playedWith(prefs);
    EXPECT(stored("p1_math") && stored("wifiPass"), "every change is stored");
    SETTINGS(prefs.remove("wifiPass"));
    EXPECT(!stored("wifiPass") && gone(__LINE__) == 6, "and none is left behind");
    PRACTICE("p1-math", write("p1-math", "monday"));
    PRACTICE("p1-math", write("p1-math", "tuesday"));
    EXPECT(get("files/p1-math") == "tuesday", "nor of a practice file");
    PRACTICE_GOES("p1-math", DataFiles::removeAll());
    EXPECT(!there("files/p1-math"), "which can be deleted");
}

void practiceFiles() {
    PRACTICE("p1-math", write("p1-math", "monday"));
    PRACTICE("p1-math", write("p1-math", "tuesday"));
    PRACTICE("p2-math", write("p2-math", "wednesday"));
    /* A player removed: the next one's files move down a slot. */
    PRACTICE_GOES("p1-math", DataFiles::rename("p2-math", "p1-math"));
    EXPECT(get("files/p1-math") == "wednesday" && !there("files/p2-math"), "moved over another player's");
    PRACTICE("p0-math", DataFiles::rename("p1-math", "p0-math"));
    EXPECT(get("files/p0-math") == "wednesday" && !there("files/p1-math"), "and where there was none");
    PRACTICE_GOES("p0-math", EXPECT(DataFiles::remove("p0-math"), "it is deleted"));
    EXPECT(!there("files/p0-math") && !DataFiles::remove("p0-math"), "once");
    EXPECT(gone(__LINE__) == 3, "each was looked at");
}

/* On a computer: a copy that somebody made of the file by a link, or a link
 * that they put in its place, is theirs, and so is what is in it. */
void links() {
    left("mine", "cydkids\tpname1\t21\t416e6e00\n");
    EXPECT(::symlink("mine", (data + "/nvs.txt").c_str()) == 0, "the settings are a link");
    Preferences prefs;
    const std::string before = get("mine");
    SETTINGS(prefs.begin("cydkids"));
    SETTINGS(prefs.putUInt("p1_math", 12));
    EXPECT(stored("pname1") && stored("p1_math") && get("mine") == before, "what it leads to is not touched");

    EXPECT(::link((data + "/nvs.txt").c_str(), (data + "/copy").c_str()) == 0, "a copy is made by a link");
    const std::string copied = get("copy");
    SETTINGS(prefs.putUInt("p1_math", 30));
    EXPECT(get("copy") == copied && get("nvs.txt") != copied, "it keeps what it had");
}

struct Case {
    const char* name;
    void (*run)();
};
const Case CASES[] = {
    {"a network forgotten", forgotten},
    {"the console reset", reset},
    {"a readable password from before", readableFromBefore},
    {"left by a power cut", leftByAPowerCut},
    {"the card is full", cardIsFull},
    {"the settings' new name is not out", settingsNotOut},
    {"a practice file's new name is not out", practiceNotOut},
    {"no sync for folders", noSyncForFolders},
    {"practice files", practiceFiles},
    {"links", links},
};

}   // namespace

int main() {
    namespace fs = std::filesystem;
    int failed = 0, ran = 0;
    for (const bool can : {true, false}) {
        for (const Case& c : CASES) {
            /* Each in a process and a folder of its own, as each start is. */
            std::string dir = (fs::temp_directory_path() / "braino-erased-XXXXXX").string();
            if (!::mkdtemp(&dir[0])) {
                std::printf("FAILED: no temporary folder\n");
                return 1;
            }
            std::fflush(stdout);
            const pid_t pid = ::fork();
            if (pid == 0) {
                data = dir;
                exchanges = can;
                caseName = c.name;
                c.run();
                std::fflush(stdout);
                ::_exit(failures ? 1 : 0);
            }
            int status = 0;
            const bool ok = pid > 0 && ::waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
            ++ran;
            failed += !ok;
            if (!ok) std::printf("FAILED: %s\n", c.name);
            std::error_code ignored;
            fs::remove_all(dir, ignored);
        }
    }
    std::printf("erased_on_card_test: %d of %d cases failed\n", failed, ran);
    return failed ? 1 : 0;
}
