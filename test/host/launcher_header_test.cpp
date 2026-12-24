/* SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
 *
 * Part of Braino! -- https://github.com/iamankushpandit/Gume
 * Free software under GPL-3.0-or-later. Reusing any part of this file, in
 * any work, must keep this notice, credit iamankushpandit as the
 * author, and stay under the same licence with corresponding source
 * offered. See LICENSE and NOTICE.md. */

/* The launcher's header, laid out by the firmware's own
 * src/ui/LauncherLayout.cpp for every console it runs on.
 *
 * THE PROMISE (issue 151). While the console is on the air its tag -- the
 * Bluetooth sign and four characters -- is in the header for every player, at
 * every width, and covers nothing: not the copyright, not the hairline, not a
 * control. It used to share the name's room and was left out where there was
 * none, which on a 320x240 board was always.
 *
 * Every combination is tried: a panel from 320 to 640 wide lying down and from
 * 240 to 640 upright; the administrator, who has the gear, and a player; with
 * and without a battery, phones, a rotation lock and a card slot. One is left
 * out, because no console has it: a rotation lock, which only a tablet shows,
 * lying down on less than the 341 pixels of the narrowest tablet's layout.
 *
 * The tag's place must not even ask the beacon: this test has no BleBeacon to
 * link, so a header that moved when the beacon came on would not build here.
 *
 * Built and run as test/host's others are, with the host's headers standing
 * in for Arduino's and its handheld board, which can have a battery:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -DGUME_CARD_GAMES=1 -DGUME_HOST_BATTERY=1 -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/launcher_header_test.cpp src/ui/LauncherLayout.cpp -o /tmp/launcher_header_test && /tmp/launcher_header_test
 */

#include <cstdio>
#include <cstring>

#include "AppVersion.h"
#include "hal/Board.h"
#include "hal/DevicePose.h"
#include "hal/PhoneLink.h"
#include "ui/LauncherLayout.h"
#include "ui/LogoMask.h"
#include "wasm/SdMark.h"
#include "wasm/WasmFiles.h"

/* ---- the console this header is on -------------------------------------- */

static struct Console {
    bool gear = false, battery = false, phone = false, rotate = false, cards = false;
} console;

bool Ui::settingsShown() { return console.gear; }
int16_t Ui::logoWidth(Ui::Logo) { return LogoMask::WORD_WIDTH; }
bool PhoneLink::offered() { return console.phone; }
bool DevicePose::available() { return console.rotate; }
bool WasmFiles::takesCards() { return console.cards; }

/* Whether a battery was found is Board's own, set once as it starts. Naming a
 * private member is allowed in an explicit instantiation, so the test can say
 * it without Board having to offer a way to change it. */
template <std::atomic<bool>* Fitted>
struct Battery {
    friend void fitBattery(bool yes) { Fitted->store(yes); }
};
void fitBattery(bool yes);
template struct Battery<&Board::batteryFitted_>;

/* ---- the checks ---------------------------------------------------------- */

static long checks = 0;
static int failures = 0;

static const char* where(Board::LayoutMode mode, int w) {
    static char text[96];
    std::snprintf(text, sizeof(text), "%s %d%s%s%s%s%s", mode == Board::LayoutMode::Vertical ? "upright" : "lying",
                  w, console.gear ? " gear" : "", console.battery ? " battery" : "", console.phone ? " phone" : "",
                  console.rotate ? " rotate" : "", console.cards ? " cards" : "");
    return text;
}

#define CHECK(cond, mode, w, ...)                                                    \
    do {                                                                             \
        ++checks;                                                                    \
        if (!(cond) && ++failures <= 30) {                                           \
            std::printf("FAILED %s: %s: ", where(mode, w), #cond);                   \
            std::printf(__VA_ARGS__);                                                \
            std::printf("\n");                                                       \
        }                                                                            \
    } while (0)

struct Named {
    const char* what;
    Rect r;
};

static bool apart(const Rect& a, const Rect& b) {
    return a.w <= 0 || b.w <= 0 || a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y;
}

/* A letter of font 1 on a board is six pixels wide, whatever the letter. */
static constexpr int16_t LETTER = 6;

static void header(Board::LayoutMode mode, int16_t w) {
    namespace L = LauncherLayout;
    const bool upright = mode == Board::LayoutMode::Vertical;
    const int16_t top = L::statusTopCy(mode), low = L::statusBadgeCy(mode);
    const int16_t glyph = Ui::BADGE_H;
    const int16_t line = L::headerDividerX(mode, w);

    /* The copyright: its sign, a gap and the name, as Ui::drawCopyright(). On
     * the mark's row upright, under the mark lying down. */
    const int16_t copyW = static_cast<int16_t>(7 + 3 + LETTER * (std::strlen(BRAINO_COPYRIGHT_SHORT) - std::strlen("(C) ")));
    const Rect copyright = upright ? Rect{static_cast<int16_t>(w - 8 - copyW), 13, copyW, 8} : Rect{10, 38, copyW, 8};
    const Rect mark{10, 3, LogoMask::WORD_WIDTH, LogoMask::WORD_HEIGHT};
    const Rect tag{L::tagLeft(mode), static_cast<int16_t>(low - glyph / 2), L::TAG_W, glyph};
    const Rect name = L::profileRect(mode, w);
    const Rect battery = console.battery ? Rect{L::batteryLeft(mode, w), static_cast<int16_t>(low - 7), 36, 15} : Rect{};
    const Rect sd = console.cards ? Rect{L::sdLeft(mode, w), static_cast<int16_t>(L::statusSpikeCy(mode) - SdMark::H / 2),
                                         SdMark::W, SdMark::H}
                                  : Rect{};
    const Named all[] = {
        {"mark", mark},
        {"copyright", copyright},
        {"name", name},
        {"tag", tag},
        {"hairline", Rect{line, L::headerDividerTop(mode), 1,
                          static_cast<int16_t>(L::headerDividerBottom(mode) - L::headerDividerTop(mode))}},
        /* The clock at its widest, "12:59P". */
        {"clock", Rect{static_cast<int16_t>(L::clockRight(mode, w) - 50), static_cast<int16_t>(top - 8), 50, 16}},
        {"sync check", Rect{static_cast<int16_t>(L::syncCx(mode, w) - glyph / 2), static_cast<int16_t>(top - glyph / 2), glyph, glyph}},
        {"gear", console.gear ? L::gearRect(mode, w) : Rect{}},
        {"card", sd},
        {"padlock", L::lockRect(mode, w)},
        {"speaker", L::speakerRect(mode, w)},
        {"phone", L::phoneRect(mode, w)},
        {"rotation lock", L::rotateRect(mode, w)},
        {"Wi-Fi", Rect{static_cast<int16_t>(L::wifiCx(mode, w) - 8), static_cast<int16_t>(low - glyph / 2), 16, glyph}},
        {"battery", battery},
    };
    for (const Named& a : all) {
        CHECK(a.r.w <= 0 || (a.r.x >= 0 && a.r.x + a.r.w <= w && a.r.y >= 0 && a.r.y + a.r.h <= L::headerHeight(mode)),
              mode, w, "%s at %d..%d, %d..%d", a.what, a.r.x, a.r.x + a.r.w, a.r.y, a.r.y + a.r.h);
        for (const Named& b : all) {
            if (&a < &b) CHECK(apart(a.r, b.r), mode, w, "%s and %s", a.what, b.what);
        }
    }

    /* Left of the hairline is who and which, right of it what the header
     * reports; the tag keeps the name's distance from it. */
    CHECK(tag.x + tag.w <= line - 4, mode, w, "tag to %d, hairline at %d", tag.x + tag.w, line);
    CHECK(tag.x == name.x, mode, w, "tag at %d, name at %d", tag.x, name.x);
    CHECK(tag.x >= (upright ? 8 : copyright.x + copyright.w + 4), mode, w, "tag at %d", tag.x);

    /* A whole name, nine letters of font 1, on every ESP32 board: none has
     * the phone control or a rotation lock. */
    if (!console.phone && !console.rotate) {
        CHECK(name.w >= Board::PROFILE_NAME_MAX * LETTER, mode, w, "room for the name: %d", name.w);
    }
}

int main() {
    for (int bits = 0; bits < 32; ++bits) {
        console.gear = bits & 1;
        console.battery = bits & 2;
        console.phone = bits & 4;
        console.rotate = bits & 8;
        console.cards = bits & 16;
        fitBattery(console.battery);
        CHECK(Board::batterySensed() == console.battery, Board::LayoutMode::Horizontal, 0, "the test's battery");
        for (int16_t w = 240; w <= 640; ++w) {
            header(Board::LayoutMode::Vertical, w);
            if (w >= (console.rotate ? 341 : 320)) header(Board::LayoutMode::Horizontal, w);
        }
    }
    std::printf("%ld checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
