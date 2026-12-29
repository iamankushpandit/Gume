// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the console keeps on Linux and Android, when its card takes it and when
 * it does not: host/src/HostNvs.cpp itself, over folders made for the test.
 *
 *   - a change the card took is what the next start reads;
 *   - one it did not take -- the folder cannot be written, the file cannot be
 *     replaced, the card is full -- is answered as a failed write, through
 *     nvs_* and through Preferences, and undone: a value set, a new one, one
 *     erased and all of them erased read as they were, then and at the next
 *     start (issue 77: a game from a card is a player's only once its approval
 *     is kept, and every write was answered as kept);
 *   - nothing half written is left beside the file, and once the card takes
 *     changes again the next one is kept, with nothing of the refused ones;
 *   - a card that is full for one line and has room for the next leaves no
 *     file with a value cut out of its middle;
 *   - a file holding a secret anyone can read is zeroed once the sealed copy
 *     has taken its place, and not before: a card that takes no new file still
 *     has the old one, whole.
 *
 * The store is read once a run, so a start of the console is a process of its
 * own here. The platform behind it is this file: which folder, and a seal that
 * only turns the bits round.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Ihost/shim -Ihost/src test/host/nvs_writes_test.cpp host/src/HostNvs.cpp host/src/HostErase.cpp -o nvs_writes_test && ./nvs_writes_test
 */

#include <fcntl.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include <Preferences.h>
#include <nvs.h>

#include "HostPlatform.h"
#include "HostSecret.h"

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

/* For what the test itself needs of the computer. */
void must(bool done) {
    if (done) return;
    std::perror("nvs_writes_test: its own folder");
    std::exit(2);
}

std::string work;                      // of the whole test
std::string data;                      // the console's own folder in it
bool haveKey = true;                   // to seal with
std::function<void()> whileSealing;    // called in the middle of a file being written
bool namesStay = false;                // the card changes no file's name

}   // namespace

/* Instead of the C library's two, both of which HostErase::replace() tries. */
extern "C" int renameat2(int fromDir, const char* from, int toDir, const char* to, unsigned int flags) noexcept {
    if (namesStay) {
        errno = EIO;
        return -1;
    }
    return static_cast<int>(::syscall(SYS_renameat2, fromDir, from, toDir, to, flags));
}
extern "C" int rename(const char* from, const char* to) noexcept {
    return ::renameat2(AT_FDCWD, from, AT_FDCWD, to, 0);
}

/* ---- the platform -------------------------------------------------------- */

const std::string& HostPlatform::dataDir() { return data; }

bool HostSecret::available() { return haveKey; }

bool HostSecret::seal(const std::string&, const std::vector<uint8_t>& plain, std::vector<uint8_t>& out) {
    if (whileSealing) whileSealing();
    out = plain;
    for (uint8_t& b : out) b = static_cast<uint8_t>(~b);
    return haveKey;
}

bool HostSecret::open(const std::string& name, const std::vector<uint8_t>& sealed, std::vector<uint8_t>& out) {
    return seal(name, sealed, out);
}

namespace {

/* ---- the card ------------------------------------------------------------ */

std::string file() { return data + "/nvs.txt"; }
std::string half() { return file() + ".tmp"; }   // the next one, before it takes the file's place

bool there(const std::string& path) {
    struct stat st;
    return ::stat(path.c_str(), &st) == 0;
}

std::string contents(int fd) {
    std::string out;
    char piece[512];
    for (ssize_t n; (n = ::pread(fd, piece, sizeof(piece), static_cast<off_t>(out.size()))) > 0;) {
        out.append(piece, static_cast<size_t>(n));
    }
    return out;
}

std::string contents(const std::string& path) {
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) return std::string();
    const std::string out = contents(fd);
    ::close(fd);
    return out;
}

void freshCard(const std::string& name) {
    data = work + "/" + name;
    must(::mkdir(data.c_str(), 0700) == 0);
}

/* A file may be this long and no longer, as on a card with that much room. */
void roomFor(rlim_t bytes) {
    std::fflush(stdout);   // which may be a file as well
    struct rlimit most;
    must(::getrlimit(RLIMIT_FSIZE, &most) == 0);
    most.rlim_cur = std::min(bytes, most.rlim_max);
    must(::setrlimit(RLIMIT_FSIZE, &most) == 0);
}

/* The ways a card does not take a change, and takes them again. */
struct Refusal {
    const char* name;
    bool stopsRoot;
    void (*begins)();
    void (*ends)();
};

const Refusal REFUSALS[] = {
    {"no new file", true,
     [] { must(::mkdir(half().c_str(), 0700) == 0); },
     [] { must(::rmdir(half().c_str()) == 0); }},
    {"the old file stays", true,
     [] { namesStay = true; },
     [] { namesStay = false; }},
    {"a full card", true,
     [] { roomFor(10); },
     [] { roomFor(RLIM_INFINITY); }},
    {"a folder that cannot be written", false,
     [] { must(::chmod(data.c_str(), 0500) == 0); },
     [] { must(::chmod(data.c_str(), 0700) == 0); }},
};

/* ---- the console --------------------------------------------------------- */

/* One start of it, to its end. */
void start(const std::function<void(Preferences&)>& run) {
    int said[2];
    must(::pipe(said) == 0);
    std::fflush(stdout);
    const pid_t child = ::fork();
    must(child >= 0);
    if (child == 0) {
        checks = failures = 0;
        Preferences prefs;
        CHECK(prefs.begin("cydkids"));
        run(prefs);
        std::fflush(stdout);
        const int counts[2] = {checks, failures};
        ::_exit(::write(said[1], counts, sizeof(counts)) == static_cast<ssize_t>(sizeof(counts)) ? 0 : 1);
    }
    ::close(said[1]);
    int counts[2] = {0, 0};
    const bool told = ::read(said[0], counts, sizeof(counts)) == static_cast<ssize_t>(sizeof(counts));
    ::close(said[0]);
    int status = 0;
    ::waitpid(child, &status, 0);
    checks += counts[0];
    failures += counts[1];
    CHECK(told && WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

/* As long as the card games' approvals, the largest thing the firmware keeps
 * but for the log of its requests. */
std::vector<uint8_t> table(uint8_t first) {
    std::vector<uint8_t> out(1602);
    for (size_t i = 0; i < out.size(); ++i) out[i] = static_cast<uint8_t>(first + i * 7);
    return out;
}

bool holds(Preferences& p, const char* key, const std::vector<uint8_t>& what) {
    std::vector<uint8_t> got(what.size());
    return p.getBytesLength(key) == what.size() && p.getBytes(key, got.data(), got.size()) == what.size() &&
           got == what;
}

void keepAFew(Preferences& p) {
    CHECK(p.putUShort("level", 7) == 2);
    CHECK(p.putString("name", "Dark") == 4);
    CHECK(p.putBytes("cardok", table(1).data(), table(1).size()) == table(1).size());
    Preferences beside;                      // so that a file with all of these erased is still not empty
    CHECK(beside.begin("beside") && beside.putUChar("kept", 1) == 1);
}

void asItWas(Preferences& p) {
    CHECK(p.getUShort("level", 0) == 7);
    CHECK(p.getString("name") == "Dark");
    CHECK(holds(p, "cardok", table(1)));
    CHECK(!p.isKey("another"));
}

/* ---- what is held to ------------------------------------------------------ */

void refused(const Refusal& card) {
    std::printf("-- %s\n", card.name);
    freshCard(card.name);
    start(keepAFew);
    const std::string stored = contents(file());
    CHECK(!stored.empty());

    start([&](Preferences& p) {
        asItWas(p);
        card.begins();
        CHECK(p.putUShort("level", 8) == 0);
        CHECK(p.putString("name", "Ocean") == 0);
        CHECK(p.putBytes("cardok", table(2).data(), table(2).size()) == 0);
        CHECK(p.putUShort("another", 1) == 0);
        CHECK(!p.remove("level"));
        CHECK(!p.clear());
        nvs_handle_t h = 0;
        CHECK(nvs_open("cydkids", NVS_READWRITE, &h) == ESP_OK);
        CHECK(nvs_set_u16(h, "level", 9) != ESP_OK);
        CHECK(nvs_set_u16(h, "another", 9) != ESP_OK);
        CHECK(nvs_erase_key(h, "level") != ESP_OK);
        CHECK(nvs_erase_key(h, "another") == ESP_ERR_NVS_NOT_FOUND);
        CHECK(nvs_erase_all(h) != ESP_OK);
        asItWas(p);
        card.ends();
        CHECK(contents(file()) == stored);
        CHECK(!there(half()));
        asItWas(p);
    });
    start(asItWas);

    /* And in the run that saw it refuse, once it takes changes again. */
    start([&](Preferences& p) {
        card.begins();
        CHECK(p.putUShort("level", 8) == 0);
        CHECK(!p.remove("cardok"));
        card.ends();
        CHECK(p.putString("name", "Ocean") == 5);
        CHECK(p.getUShort("level", 0) == 7);
    });
    start([](Preferences& p) {
        CHECK(p.getUShort("level", 0) == 7);
        CHECK(p.getString("name") == "Ocean");
        CHECK(holds(p, "cardok", table(1)));
        CHECK(p.remove("cardok"));
        CHECK(p.putUShort("level", 8) == 2);
    });
    start([](Preferences& p) {
        CHECK(p.getUShort("level", 0) == 8);
        CHECK(!p.isKey("cardok"));
        CHECK(p.clear());
    });
    start([](Preferences& p) {
        CHECK(!p.isKey("level") && !p.isKey("name"));
        Preferences beside;
        CHECK(beside.begin("beside") && beside.getUChar("kept", 0) == 1);
    });
}

/* A new console, on a card that has never taken anything. */
void neverTaken() {
    std::printf("-- a new console on a card that takes nothing\n");
    freshCard("never");
    must(::mkdir(half().c_str(), 0700) == 0);
    start([](Preferences& p) {
        CHECK(p.putUShort("level", 7) == 0);
        CHECK(!p.isKey("level"));
        CHECK(p.getUShort("level", 3) == 3);
    });
    CHECK(!there(file()));
}

/* The first value is longer than the C library's buffer, so it is on its way
 * out before the next, which is sealed, and by then the card has room again. */
void fullForAMoment() {
    std::printf("-- a card that is full for a moment\n");
    freshCard("moment");
    const std::vector<uint8_t> large(6000, 0x5a);
    const auto asKept = [&](Preferences& p) {
        CHECK(holds(p, "a", large));
        CHECK(p.isKey("admin_pin"));
        CHECK(p.getUShort("level", 0) == 7);
    };
    start([&](Preferences& p) {
        CHECK(p.putBytes("a", large.data(), large.size()) == large.size());
        CHECK(p.putUShort("admin_pin", 0) == 2);
        CHECK(p.putUShort("level", 7) == 2);
    });
    start([&](Preferences& p) {
        whileSealing = [] { roomFor(RLIM_INFINITY); };
        roomFor(1000);
        CHECK(p.putUShort("level", 8) == 0);
        whileSealing = nullptr;
        roomFor(RLIM_INFINITY);
        asKept(p);
    });
    start(asKept);
}

/* Stored by a run that had no key: the PIN is where anybody can read it. The
 * file is handed back open, to be looked at once its name is another's. */
int storedReadable() {
    haveKey = false;
    start([](Preferences& p) {
        CHECK(p.putUShort("admin_pin", 0) == 2);
        CHECK(p.putUShort("level", 7) == 2);
    });
    haveKey = true;
    CHECK(contents(file()).find("\tadmin_pin\t02\t") != std::string::npos);
    const int fd = ::open(file().c_str(), O_RDONLY);
    must(fd >= 0);
    return fd;
}

void aReadableSecret() {
    std::printf("-- a secret stored readable\n");
    const auto stillThere = [](Preferences& p) {
        CHECK(p.isKey("admin_pin") && p.getUShort("admin_pin", 1) == 0);
        CHECK(p.getUShort("level", 0) == 7);
    };
    const auto sealed = [] { return contents(file()).find("\tadmin_pin\tse\t") != std::string::npos; };

    freshCard("readable");
    int old = storedReadable();
    std::string stored = contents(old);
    start(stillThere);
    CHECK(sealed());
    CHECK(contents(old) == std::string(stored.size(), '\0'));
    ::close(old);
    start(stillThere);

    freshCard("readable, and no new file");
    old = storedReadable();
    stored = contents(old);
    must(::mkdir(half().c_str(), 0700) == 0);
    start(stillThere);
    CHECK(contents(file()) == stored);
    start([&](Preferences& p) {              // sealed by the first change that is taken
        stillThere(p);
        must(::rmdir(half().c_str()) == 0);
        CHECK(p.putUShort("another", 1) == 2);
    });
    CHECK(sealed());
    CHECK(contents(old) == std::string(stored.size(), '\0'));
    ::close(old);
    start(stillThere);
}

}   // namespace

int main() {
    ::signal(SIGXFSZ, SIG_IGN);              // a file past its limit is an error here, not the end
    /* In memory where there is some: every change is synced, and a disk that
     * is busy makes this test minutes long. */
    work = std::string(::access("/dev/shm", W_OK) == 0 ? "/dev/shm" : "/tmp") + "/nvs_writes_XXXXXX";
    must(::mkdtemp(&work[0]) != nullptr);

    for (const Refusal& card : REFUSALS) {
        if (!card.stopsRoot && ::geteuid() == 0) {
            std::printf("-- %s: not tried, root writes anywhere\n", card.name);
        } else {
            refused(card);
        }
    }
    neverTaken();
    fullForAMoment();
    aReadableSecret();

    if (std::system(("rm -rf '" + work + "'").c_str()) != 0) std::printf("(%s is left)\n", work.c_str());
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
