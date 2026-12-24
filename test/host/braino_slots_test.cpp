// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.


/* The RG40XX V's second card slot: braino-slots, the image's own script, run
 * with stand-in cards (issue 81).
 *
 * The script reads the slot in /sys/block and mounts with `mount`. Here
 * /sys/block and /dev are folders of this test's (the BRAINO_SLOT_*
 * variables), and mount, umount, mountpoint, sync, blkid and sleep are small
 * scripts put first on PATH: a "card" is a file holding the name of its file
 * system, a mount is a file saying what is mounted, and sleep holds the
 * script until the test asks for its next look -- so each look is one step,
 * and nothing waits on a clock or needs root. What it does not test is the
 * kernel: real FAT32 and exFAT mounts, and a real slot, are by hand
 * (docs/TESTS.md).
 *
 * The console's S30slots hands none of those variables on, whatever it was
 * handed itself: init's environment has every unknown word of the kernel's
 * command line in it, and that is on a partition any computer can write
 * (issue 69).
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra test/host/braino_slots_test.cpp -o braino_slots_test && ./braino_slots_test
 */

#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

const char* SCRIPT = "host/rg40xxv/board/overlay/usr/bin/braino-slots";
const char* STARTER = "host/rg40xxv/board/overlay/etc/init.d/S30slots";

int checks = 0;
int failures = 0;
std::string work;
pid_t watcher = 0;
int asks = 0;

std::string get(const std::string& path) {
    std::string out;
    if (FILE* f = std::fopen(path.c_str(), "rb")) {
        char buf[4096];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
        std::fclose(f);
    }
    return out;
}

void check(bool ok, const char* what, int line) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAILED line %d: %s\n  calls:\n%s  boot.log:\n%s", line, what,
                    get(work + "/calls").c_str(), get(work + "/boot.log").c_str());
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

void put(const std::string& path, const std::string& text, mode_t mode = 0644) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        std::perror(path.c_str());
        std::exit(2);
    }
    std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
    chmod(path.c_str(), mode);
}

void sh(const std::string& command) {
    if (std::system(("cd '" + work + "' && " + command).c_str()) != 0) {
        std::printf("could not: %s\n", command.c_str());
        std::exit(2);
    }
}

int count(const std::string& text, const std::string& what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1)) ++n;
    return n;
}

int calls(const std::string& what) { return count(get(work + "/calls"), what); }
int logged(const std::string& what) { return count(get(work + "/boot.log"), what); }

/* "vfat mmcblk1p1", or nothing. */
std::string mounted() { return get(work + "/mounted"); }

/* A disk as the kernel shows it: its number, and the address of the card in
 * it. Its partition is another step, as it is in the kernel. */
void disk(const char* name, const char* address, int seq, const char* size = "1000") {
    const std::string n = name;
    sh("mkdir -p sys/" + n + " 'hw/mmc1:" + address + "' && ln -sfn '../../hw/mmc1:" + address + "' sys/" + n +
       "/device && echo " + size + " >sys/" + n + "/size && echo " + std::to_string(seq) + " >sys/" + n +
       "/diskseq && echo table >dev/" + n);
}
void partition(const char* name, const char* fs) {
    const std::string n = name;
    sh("mkdir -p sys/" + n + "/" + n + "p1 && echo " + fs + " >dev/" + n + "p1");
}
void card(const char* name, const char* address, int seq, const char* fs) {
    disk(name, address, seq);
    partition(name, fs);
}
void pull(const char* name) {
    const std::string n = name;
    sh("rm -rf sys/" + n + " dev/" + n + " dev/" + n + "p1");
}

std::string line(const std::string& arg) {
    return "PATH='" + work + "/bin':\"$PATH\" T='" + work + "' BRAINO_SLOT_SYS='" + work +
           "/sys' BRAINO_SLOT_DEV='" + work + "/dev' BRAINO_SLOT_DIR='" + work + "/slot2' BRAINO_SLOT_LOG='" +
           work + "/boot.log' exec sh '" + work + "/braino-slots' " + arg;
}

void run(const char* arg) {
    if (std::system(line(arg).c_str()) != 0) CHECK(!"braino-slots ended with an error");
}

/* Until the watcher has made `asks` looks and is asleep again. */
void wait() {
    for (int i = 0; i < 1500; ++i) {
        if (count(get(work + "/looks"), "look") >= asks) return;
        usleep(20000);
    }
    CHECK(!"the watcher made no look in 30 seconds");
}

void start() {
    asks = 1;
    put(work + "/looks", "");
    put(work + "/go", "1");
    std::fflush(stdout);
    watcher = fork();
    if (watcher == 0) {
        execl("/bin/sh", "sh", "-c", line("").c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }
    wait();
}

/* One more look, and no other until the next. */
void look() {
    ++asks;
    put(work + "/go.new", std::to_string(asks));
    std::rename((work + "/go.new").c_str(), (work + "/go").c_str());
    wait();
}

void stop() {
    kill(watcher, SIGTERM);
    int status = 0;
    waitpid(watcher, &status, 0);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    put(work + "/go", "1000000");   // lets the last stand-in sleep end
}

/* S30slots, started as init would with those words on the command line, and a
 * stand-in for braino-slots that writes down how it was called. */
void handsNothingOn() {
    std::string script = get(STARTER);
    CHECK(!script.empty());
    for (size_t at; (at = script.find('\r')) != std::string::npos;) script.erase(at, 1);
    const auto swap = [&script](const std::string& from, const std::string& to) {
        int n = 0;
        for (size_t at = 0; (at = script.find(from, at)) != std::string::npos; at += to.size()) {
            script.replace(at, from.size(), to);
            ++n;
        }
        return n;
    };
    CHECK(swap("/usr/bin/braino-slots", work + "/starter-slots") >= 3);
    CHECK(swap("/run/braino-slots.pid", work + "/starter.pid") == 1);
    put(work + "/S30slots", script);
    put(work + "/starter-slots",
        "#!/bin/sh\necho \"called${1:+ }$1\" >>'" + work + "/starter-calls'\n"
        "env | grep '^BRAINO_' >>'" + work + "/starter-env'\nexit 0\n", 0755);
    const std::string handed = "BRAINO_SLOT_DIR=/data BRAINO_SLOT_DEV=/tmp BRAINO_SLOT_SYS=/tmp BRAINO_SLOT_LOG=/tmp/x "
                               "BRAINO_WALK_LOG=1 KEPT=1 sh ./S30slots ";
    sh(handed + "start");
    for (int i = 0; i < 500 && count(get(work + "/starter-calls"), "called") < 2; ++i) usleep(20000);
    sh(handed + "stop");
    const std::string called = get(work + "/starter-calls");
    CHECK(count(called, "called") == 3);
    CHECK(count(called, "called once") == 1);
    CHECK(count(called, "called stop") == 1);
    CHECK(get(work + "/starter-env").empty());
}

void atBoot() {
    run("once");
    CHECK(mounted().empty());
    card("mmcblk1", "aaaa", 2, "vfat");
    run("once");
    CHECK(mounted() == "vfat mmcblk1p1\n");
    /* Written as it is closed, and read and written. */
    CHECK(calls("mount -t vfat -o rw,noatime,flush,utf8 ") == 1);
    run("stop");
    CHECK(mounted().empty());
    pull("mmcblk1");
}

void inAndOut() {
    start();
    CHECK(mounted().empty());
    card("mmcblk1", "aaaa", 3, "exfat");
    look();
    CHECK(mounted() == "exfat mmcblk1p1\n");
    const int before = calls("mount -t");
    look();
    look();
    CHECK(calls("mount -t") == before);
    pull("mmcblk1");
    look();
    CHECK(mounted().empty());
    CHECK(logged("card taken out") == 1);
    /* A card with no partition table. */
    disk("mmcblk1", "bbbb", 4);
    put(work + "/dev/mmcblk1", "vfat\n");
    look();
    CHECK(mounted() == "vfat mmcblk1\n");
    pull("mmcblk1");
    look();
}

/* Out and in again between two looks: the kernel's name for the disk moves
 * on, because the old one is still mounted, and the card gives itself the
 * address it had. The mount over the card that is gone must go. */
void putBackQuickly() {
    card("mmcblk1", "aaaa", 5, "vfat");
    look();
    CHECK(mounted() == "vfat mmcblk1p1\n");
    pull("mmcblk1");
    card("mmcblk2", "aaaa", 6, "vfat");
    look();
    CHECK(mounted() == "vfat mmcblk2p1\n");
    /* Even under the name it had. */
    const int before = calls("mount -t vfat");
    pull("mmcblk2");
    card("mmcblk2", "aaaa", 7, "vfat");
    look();
    CHECK(mounted() == "vfat mmcblk2p1\n");
    CHECK(calls("mount -t vfat") == before + 1);
    pull("mmcblk2");
    look();
    CHECK(mounted().empty());
}

/* The kernel shows a disk before it has read its partitions. */
void lookedAtTooSoon() {
    disk("mmcblk1", "cccc", 8);
    look();
    CHECK(mounted().empty());
    CHECK(logged("not FAT32 or exFAT") == 0);
    partition("mmcblk1", "vfat");
    look();
    CHECK(mounted() == "vfat mmcblk1p1\n");
    pull("mmcblk1");
    look();
}

void cannotRead() {
    card("mmcblk1", "dddd", 9, "ext4");
    look();
    look();
    look();
    CHECK(mounted().empty());
    CHECK(logged("not FAT32 or exFAT: not read") == 1);
    /* Said once, and left alone from then on. */
    const int before = calls("mount -t");
    look();
    look();
    CHECK(calls("mount -t") == before);
    CHECK(logged("not FAT32 or exFAT: not read") == 1);
    pull("mmcblk1");
    look();
    card("mmcblk1", "dddd", 10, "vfat");
    look();
    CHECK(mounted() == "vfat mmcblk1p1\n");
    pull("mmcblk1");
    look();
}

/* Never the card the console started from, nor a slot with nothing in it. */
void notASlotCard() {
    disk("mmcblk1", "eeee", 11, "0");
    disk("mmcblk0boot0", "0001", 12);
    look();
    CHECK(mounted().empty());
    CHECK(calls("mmcblk0") == 0);
    sh("rm -rf sys/mmcblk1 sys/mmcblk0boot0 dev/mmcblk1 dev/mmcblk0boot0");
}

void leftClean() {
    /* A file still open on the card: let go of as soon as it is closed. */
    card("mmcblk1", "ffff", 13, "vfat");
    look();
    put(work + "/busy", "");
    pull("mmcblk1");
    look();
    CHECK(mounted().empty());
    CHECK(calls("umount -l ") == 1);
    unlink((work + "/busy").c_str());
    /* Shut down with a card in. */
    card("mmcblk1", "aaaa", 14, "vfat");
    look();
    CHECK(!mounted().empty());
    const int before = calls("sync");
    stop();
    CHECK(mounted().empty());
    CHECK(calls("sync") == before + 1);
}

}   // namespace

int main(int argc, char** argv) {
    char made[] = "/tmp/braino-slots-XXXXXX";
    if (!mkdtemp(made)) return 2;
    work = made;
    /* The script as the image carries it, whatever ends its lines here. */
    std::string script = get(argc > 1 ? argv[1] : SCRIPT);
    if (script.empty()) {
        std::printf("braino_slots_test: run it from the repository's top folder\n");
        return 2;
    }
    for (size_t at; (at = script.find('\r')) != std::string::npos;) script.erase(at, 1);
    put(work + "/braino-slots", script);
    sh("mkdir -p bin sys/mmcblk0/mmcblk0p1 dev hw && echo 1000 >sys/mmcblk0/size && : >calls && : >boot.log");

    /* mount -t <type> -o <options> <device> <folder> */
    put(work + "/bin/mount",
        "#!/bin/sh\necho \"mount $*\" >>\"$T/calls\"\n"
        "[ \"$(head -n 1 \"$5\")\" = \"$2\" ] || exit 32\necho \"$2 ${5##*/}\" >\"$T/mounted\"\n", 0755);
    put(work + "/bin/umount",
        "#!/bin/sh\necho \"umount $*\" >>\"$T/calls\"\n[ -s \"$T/mounted\" ] || exit 32\n"
        "[ \"$1\" = -l ] || [ ! -e \"$T/busy\" ] || exit 32\nrm -f \"$T/mounted\"\n", 0755);
    put(work + "/bin/mountpoint", "#!/bin/sh\n[ -s \"$T/mounted\" ]\n", 0755);
    put(work + "/bin/sync", "#!/bin/sh\necho sync >>\"$T/calls\"\n", 0755);
    put(work + "/bin/blkid", "#!/bin/sh\nexit 0\n", 0755);
    put(work + "/bin/sleep",
        "#!/bin/sh\necho look >>\"$T/looks\"\nn=$(grep -c look \"$T/looks\")\n"
        "while [ -d \"$T\" ] && [ \"$(cat \"$T/go\")\" -le \"$n\" ]; do /bin/sleep 0.02; done\n", 0755);

    handsNothingOn();
    atBoot();
    inAndOut();
    putBackQuickly();
    lookedAtTooSoon();
    cannotRead();
    notASlotCard();
    leftClean();
    /* A log that is pasted into a public issue: nothing in it names a card. */
    for (const char* address : {"aaaa", "bbbb", "cccc", "dddd", "ffff", "mmc1:"}) CHECK(logged(address) == 0);

    usleep(200000);
    if (std::system(("rm -rf '" + work + "'").c_str()) != 0) std::printf("left %s\n", work.c_str());
    std::printf("braino_slots_test: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
