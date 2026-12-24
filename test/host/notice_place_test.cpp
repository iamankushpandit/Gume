// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// A notice covers nothing that can be pressed, on the screens that have no top
// bar to put it in: on every panel, both ways up, whatever the header holds.
//
//   g++ -std=c++17 -O2 -Wall -Wextra "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/notice_place_test.cpp src/ui/LauncherLayout.cpp -o notice_place_test && ./notice_place_test

#include <cstdio>

#include "games/PlayerBubbles.h"
#include "hal/BleBeacon.h"
#include "hal/DevicePose.h"
#include "hal/PhoneLink.h"
#include "ui/LetterRail.h"
#include "ui/NoticePlace.h"

/* What the layout asks the console, answered every way there is. */
namespace {
bool beacon, phones, pose, gear;
BleBeacon::Advertisement tag;
constexpr int16_t MARK_W = 103;        // the wordmark
constexpr int16_t COPYRIGHT_W = 95;    // the sign and the holder's name in font 1
}   // namespace

bool BleBeacon::active() { return beacon; }
const BleBeacon::Advertisement& BleBeacon::configured() { return tag; }
bool PhoneLink::offered() { return phones; }
bool DevicePose::available() { return pose; }
bool Ui::settingsShown() { return gear; }
int16_t Ui::logoWidth(Ui::Logo) { return MARK_W; }

namespace {

int failures = 0;
int looked = 0;
int narrowest = 1000;

struct Panel {
    int16_t w, h;
};
/* Every size a launcher is laid out at: the boards, the RG40XX V and the
 * Raspberry Pi, the Galaxy Tab A and the Portal+, and 512x384 beside them. */
constexpr Panel PANELS[] = {{320, 240}, {480, 320}, {341, 256}, {426, 240}, {360, 240},
                            {384, 240}, {400, 240}, {480, 270}, {640, 360}, {640, 480}, {512, 384}};

bool meet(const Rect& a, const Rect& b) {
    return a.w > 0 && b.w > 0 && a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h &&
           b.y < a.y + a.h;
}

void clear(const char* what, const Rect& notice, const Rect& control, int16_t w, int16_t h) {
    ++looked;
    if (!meet(notice, control)) return;
    if (++failures <= 20) {
        std::printf("FAIL %dx%d: a notice at %d,%d %dx%d is over %s at %d,%d %dx%d\n", w, h,
                    notice.x, notice.y, notice.w, notice.h, what, control.x, control.y, control.w,
                    control.h);
    }
}

void onPanel(const char* where, const Rect& r, int16_t w, int16_t h) {
    ++looked;
    if (r.x >= 0 && r.y >= 0 && r.x + r.w <= w && r.y + r.h <= h && r.w >= NoticePlace::MIN_W) {
        if (r.w < narrowest) narrowest = r.w;
        return;
    }
    if (++failures <= 20) {
        std::printf("FAIL %dx%d: %s has %d,%d %dx%d for a notice\n", w, h, where, r.x, r.y, r.w,
                    r.h);
    }
}

void launcher(Board::LayoutMode mode, int16_t w, int16_t h) {
    using namespace LauncherLayout;
    const Rect none{0, 0, 0, 0};
    const bool tall = mode == Board::LayoutMode::Vertical;
    /* A name of any length, down to none, and the console's ID beside or above
     * it while the beacon is on. */
    for (int16_t nameW = 0; nameW <= 99; nameW = static_cast<int16_t>(nameW + 6)) {
        HeaderMeasures m;
        m.timeW = 39;
        m.batteryW = phones ? 0 : 28;
        m.nameTextW = nameW;
        m.nameCaptionW = static_cast<int16_t>(nameW * 6 / 11);
        m.idW = beacon ? 32 : 0;
        setHeaderMeasures(m);
        const HeaderLayout::Layout& head = header(mode, w);
        const Rect name{head.name.x, head.name.y, head.name.w, head.name.h};
        const Rect id{head.id.x, head.id.y, head.id.w, head.id.h};
        const int16_t nameEnd = static_cast<int16_t>(name.x + name.w);
        const int16_t copyEnd = 10 + COPYRIGHT_W;
        const Rect r = NoticePlace::launcher(tall, w, h, NoticePlace::leftPartEnd(mode, w, nameEnd, copyEnd),
                                             10 + MARK_W, groupLeft(mode, w),
                                             headerHeight(mode)).r;
        onPanel("the launcher", r, w, h);
        clear("Prev", r, pagerPrevRect(w, h), w, h);
        clear("Next", r, pagerNextRect(w, h), w, h);
        clear("the padlock", r, lockRect(mode, w), w, h);
        clear("the speaker", r, speakerRect(mode, w), w, h);
        clear("the phone", r, phoneRect(mode, w), w, h);
        clear("the rotation lock", r, rotateRect(mode, w), w, h);
        clear("the gear", r, gear ? gearRect(mode, w) : none, w, h);
        clear("the player's name", r, name, w, h);
        clear("the console's ID", r, id, w, h);
        for (uint8_t letters = 0; letters <= 27; letters = static_cast<uint8_t>(letters + 9)) {
            const int16_t rail = railWidth(mode, w, h, letters);
            clear("the letters", r, railArea(mode, w, h, rail), w, h);
            for (uint8_t i = 0; i < pageSize(mode, w, h); ++i) {
                clear("a tile", r, tileRect(i, mode, w, h, rail), w, h);
            }
        }
    }
}

void picker(int16_t w, int16_t h) {
    using namespace LauncherLayout;
    const PlayerBubbles::Box b = PlayerBubbles::noticeBox(w, h, pickerLockRect(w, h).x);
    const Rect r{b.x, b.y, b.w, b.h};
    onPanel("the player picker", r, w, h);
    clear("the picker's padlock", r, pickerLockRect(w, h), w, h);
    clear("the picker's speaker", r, pickerSpeakerRect(w, h), w, h);
    clear("the picker's phone", r, pickerPhoneRect(w, h), w, h);
    clear("the picker's rotation lock", r, pickerRotateRect(w, h), w, h);
    PlayerBubbles::Look look;      // the administrator's: every place, a pencil beside each
    look.pencils = look.done = true;
    look.widest = 60;
    for (uint8_t i = 0; i < PlayerBubbles::PLACES; ++i) {
        const PlayerBubbles::Place p = PlayerBubbles::place(i, w, h, look, true);
        const PlayerBubbles::Box c = p.cell;
        clear("a player", r, Rect{c.x, c.y, c.w, c.h}, w, h);
        clear("a pencil", r, Rect{static_cast<int16_t>(p.px - p.pr), static_cast<int16_t>(p.py - p.pr),
                                  static_cast<int16_t>(2 * p.pr + 1), static_cast<int16_t>(2 * p.pr + 1)}, w, h);
    }
    /* The note about Guest's scores has the picker's header, and its place. */
    for (uint8_t lines = 1; lines <= 3; ++lines) {
        const PlayerBubbles::Box ok = PlayerBubbles::noteOk(w, h, pickerSignsWidth(w), lines);
        clear("the OK of Guest's note", r, Rect{ok.x, ok.y, ok.w, ok.h}, w, h);
        ++looked;      // and on the panel, with air under it
        if (!(ok.y >= 0 && ok.y + ok.h <= h - 8 && ok.x >= 0 && ok.x + ok.w <= w) && ++failures <= 20) {
            std::printf("FAIL %dx%d: the OK of Guest's note at %d,%d in %u lines\n", w, h, ok.x, ok.y, lines);
        }
    }
}

/* The pages Profiles opens from the picker. */
void playerPages(int16_t w, int16_t h) {
    using namespace NoticePlace;
    const Rect menu = playerMenu(w), page = playerPage(w), pin = pinPage(w), name = playerName(w);
    onPanel("a player's menu", menu, w, h);
    clear("the menu's first buttons", menu, Rect{0, menuTop(h > w), w, h}, w, h);
    onPanel("a player's page", page, w, h);
    clear("the page's Back", page, playerBack(w), w, h);
    onPanel("the PIN pad", pin, w, h);
    clear("the pad's Back", pin, pinBack(), w, h);
    onPanel("a player's name", name, w, h);
    clear("the name being typed", name, Rect{0, NAME_FIELD_Y, w, h}, w, h);
}

void setup(int16_t w, int16_t h) {
    using namespace LauncherLayout;
    const Rect lock = setupLockRect(w);
    const Rect r = NoticePlace::setupTitle(lock.x);
    onPanel("the setup", r, w, h);
    clear("the setup's padlock", r, lock, w, h);
    clear("the setup's speaker", r, setupSpeakerRect(w), w, h);
    clear("the setup's phone", r, setupPhoneRect(w), w, h);
    clear("the setup's rotation lock", r, setupRotateRect(w), w, h);
}

}   // namespace

int main() {
    std::snprintf(tag.deviceId, sizeof(tag.deviceId), "0BE1");
    for (int has = 0; has < 16; ++has) {
        beacon = has & 1;
        phones = has & 2;
        pose = has & 4;
        gear = has & 8;
        for (const Panel& p : PANELS) {
            launcher(Board::LayoutMode::Horizontal, p.w, p.h);
            launcher(Board::LayoutMode::Vertical, p.h, p.w);
            picker(p.w, p.h);
            picker(p.h, p.w);
            playerPages(p.w, p.h);
            playerPages(p.h, p.w);
            setup(p.w, p.h);
            setup(p.h, p.w);
        }
    }
    std::printf("notice place: %d looks, narrowest place %d, %d failures\n", looked, narrowest,
                failures);
    return failures == 0 ? 0 : 1;
}
