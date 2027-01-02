// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host build's entry point: bring up the window, then run the firmware's
 * own setup() and loop() from src/main.cpp, exactly as the Arduino core does
 * on a board.
 *
 * The loop paces itself with delay() -- see BrainoApp::loop() -- and delay()
 * is where the window is serviced, so the only work here is servicing it once
 * more after each frame in case a frame finished without sleeping at all. */

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <mbedtls/sha256.h>
#include "wasm/SignCheck.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#if GUME_HOST_TEST_HOOKS
#include <chrono>
#include <thread>
#endif

#include "HostClock.h"
#include "HostCommands.h"
#include "HostFit.h"
#include "HostInput.h"
#include "HostMain.h"
#include "HostPlatform.h"
#include "HostScreenPower.h"
#include "HostSplash.h"

void setup();
void loop();

#include "engine/AppRegistry.h"
#include "engine/AppRuntime.h"
#if GUME_CARD_GAMES
#include "wasm/WasmFiles.h"
#include "wasm/WasmShelf.h"
#endif

extern BrainoApp app;   // src/main.cpp

namespace {

/* SHA-256("abc"), FIPS 180-4's own example. The device id is only as
 * irreversible as this hash is correct, so it is checked rather than
 * trusted. */
bool sha256SelfTest() {
    static const unsigned char expected[32] = {
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40, 0xde, 0x5d, 0xae,
        0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61,
        0xf2, 0x00, 0x15, 0xad};
    unsigned char out[32];
    mbedtls_sha256(reinterpret_cast<const unsigned char*>("abc"), 3, out, 0);
    return std::memcmp(out, expected, sizeof(out)) == 0;
}

#if GUME_CARD_GAMES
/* The library that checks a card game's signature, tried on RFC 6979's own
 * example (A.2.5, "sample") and on that with one bit changed: a card image
 * has Buildroot's copy, Android its own, and each says here that it works.
 * tools/driver_pi.py and the other platforms' runs look for the line. */
void signaturesSelfTest() {
    static const char* const point =
        "04" "60fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6"
        "7903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299";
    static const char* const signature =
        "efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716"
        "f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8";
    uint8_t key[65], signedBy[64], hash[32];
    bool works = CardSign::unhex(point, 130, key, 65) && CardSign::unhex(signature, 128, signedBy, 64);
    mbedtls_sha256(reinterpret_cast<const unsigned char*>("sample"), 6, hash, 0);
    works = works && SignCheck::holds(hash, key, signedBy) == CardSign::Held::Yes;
    hash[31] ^= 1;
    works = works && SignCheck::holds(hash, key, signedBy) == CardSign::Held::No;
    std::printf("[host] signatures: %s\n", works ? "the check works" : "THE CHECK DOES NOT WORK");
}
#endif

/* "@open <id>" (HostCommands.h): open the app as its tile would, between
 * two of the runtime's frames. openApp() is the launcher's own way in --
 * splash, then begin() -- so nothing about the game is skipped. A game from
 * a card is found on the shelf the launcher reads it from. The answer says
 * what the tile did: "ok", or "dimmed" for a game this console does not
 * play, which opens the Compatibility screen instead. */
const AppDefinition* appCalled(const char* id) {
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        if (std::strcmp(APP_REGISTRY[i].id(), id) == 0) return &APP_REGISTRY[i];
    }
#if GUME_CARD_GAMES
    /* The apps folder is looked at while the launcher is up; a driver may ask
     * from any screen, so it is looked at now. The runtime says again next
     * frame whether it is to be watched. */
    WasmFiles::watch(true);
    WasmShelf::sync();
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        if (std::strcmp(WasmShelf::at(i).id(), id) == 0) return &WasmShelf::at(i);
    }
#endif
    return nullptr;
}

void openRequested() {
    char line[96];
    while (HostCommands::takeBetweenFrames(line, sizeof(line))) {
        if (std::strncmp(line, "later ", 6) == 0) {
            HostClock::later(static_cast<uint32_t>(std::strtoul(line + 6, nullptr, 10)));
            std::printf("[host] @later %s\n", line + 6);
            continue;
        }
        const char* id = line + 5;   // past "open "
        const AppDefinition* found = appCalled(id);
        const char* said = "unknown";
        if (found != nullptr) {
            said = found->playableHere() ? "ok" : "dimmed";
            app.openApp(*found);
            if (HostFit::on) HostFit::opened();
        }
        std::printf("[host] @open %s %s\n", id, said);
    }
}

}   // namespace

int hostMain(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    if (!sha256SelfTest()) {
        std::fprintf(stderr, "[host] SHA-256 self-test failed\n");
        return 1;
    }
#if GUME_CARD_GAMES
    signaturesSelfTest();
#endif
    /* braino --splash <file.bmp> [width height [progress [glow]]]: write the
     * boot splash and exit, without opening a window. A handheld's packaging
     * calls this; progress is 0..1, or negative (the default) for no bar, and
     * glow scales the halo (1.0, the static logo's, by default). */
    if (argc >= 3 && std::strcmp(argv[1], "--splash") == 0) {
        const int w = argc >= 5 ? std::atoi(argv[3]) : 640;
        const int h = argc >= 5 ? std::atoi(argv[4]) : 480;
        const float progress = argc >= 6 ? static_cast<float>(std::atof(argv[5])) : -1.0f;
        const float glow = argc >= 7 ? static_cast<float>(std::atof(argv[6])) : 1.0f;
        if (!HostSplash::writeBmp(argv[2], w, h, progress, glow)) {
            std::fprintf(stderr, "[host] could not write %s\n", argv[2]);
            return 1;
        }
        std::printf("[host] splash %dx%d -> %s\n", w, h, argv[2]);
        return 0;
    }
    if (!HostPlatform::begin(argc, argv)) return 1;
    std::printf("[host] data in %s\n", HostPlatform::dataDir().c_str());
    HostScreenPower::begin();

    HostSplash::runBootPhase();
    setup();
#if GUME_HOST_TEST_HOOKS
    /* BRAINO_SLOW_FRAME_MS (a BRAINO_TEST_HOOKS build only): every frame that
     * much slower, after the host has looked at the keys and before the
     * firmware reads the touch. */
    const char* slow = std::getenv("BRAINO_SLOW_FRAME_MS");
    const long slowMs = slow ? std::strtol(slow, nullptr, 10) : 0;
    if (slowMs > 0) std::printf("[host] test hook: every frame %ld ms slower\n", slowMs);
#endif
    while (HostPlatform::service()) {
        /* One frame of the firmware's: what the host presses for it is held
         * in frames, so a slow one cannot go past a press (HostFrameTaps.h). */
        HostInput::frameBegins(millis());
#if GUME_HOST_TEST_HOOKS
        if (slowMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(slowMs));
#endif
        loop();
        if (HostFit::on) HostFit::frameOver();
        if (HostCommands::enabled()) openRequested();
    }
    hostExit(0);
}

/* A NativeActivity has no main(): android_main() calls hostMain() (see
 * HostMain.h). Everywhere else the program starts here. */
#if !defined(__ANDROID__)
int main(int argc, char** argv) { return hostMain(argc, argv); }
#endif

void hostExit(int code) {
    /* Takes the beacon off the air and joins the HCI reader. A reader still
     * running when statics are destroyed aborts the program. */
    NimBLEDevice::deinit();
    /* A level stepped by its minus or plus and not stored yet is stored as
     * it stands: the one setting that waits (Board::settleLevels()). */
    app.board().settleLevels();
    HostScreenPower::restore();
    HostPlatform::shutdown();
    std::fflush(stdout);   // not every stream: the console thread holds stdin
    /* Not std::exit(): the firmware's tasks run on threads nobody joins, and
     * destroying the screens and the board under them aborts the program.
     * Settings are on the card the moment they change, and a stepped level
     * was settled above, so nothing is owed. */
    std::_Exit(code);
}
