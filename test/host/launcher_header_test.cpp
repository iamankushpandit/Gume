/* SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
 *
 * Part of Braino! -- https://github.com/iamankushpandit/Gume
 * Free software under GPL-3.0-or-later. Reusing any part of this file, in
 * any work, must keep this notice, credit iamankushpandit as the
 * author, and stay under the same licence with corresponding source
 * offered. See LICENSE and NOTICE.md. */

/* The launcher's header, laid out by the firmware's own
 * src/ui/LauncherLayout.cpp for every console it runs on. The shape of the
 * header -- rows, columns, the gap, the line -- is HeaderLayout's and
 * header_layout_test.cpp holds it; this holds what LauncherLayout feeds it
 * from the console and what the runtime reads back.
 *
 * THE FIRST PROMISE (issue 151). While the console is on the air its ID is in
 * the header for every player, at every width, and covers nothing.
 *
 * THE SECOND (issue 160). The player's name stands in a button that opens the
 * player picker, and the box costs no name anything: every name of one to nine
 * letters, narrow and wide, is whole inside it, in the button's middle with
 * nothing beside it (issue 182).
 *
 * THE THIRD (issue 207). The brand is clear of everything, every sign the
 * console has is there and no other, the thin line is the left edge of the
 * signs' group, and a press inside a control goes to that control -- the
 * name, the padlock, the speaker, the phone, the rotation lock, the gear and
 * the search -- as the frame's touch the d-pad's selector leaves it.
 *
 * Every combination is tried: a panel from 240 to 640 wide, both ways up; the
 * administrator, who has the gear, and a player; with and without the beacon,
 * a battery, phones, a rotation lock, a card slot and the A to Z letters
 * (issue 207), and, built again by
 * launcher_header_silent_test.cpp, with no sound. One is left out, because
 * no console has it: a rotation lock, which only a tablet shows, on less
 * than the narrowest tablet's layout, 341x256 lying down and 256 wide upright.
 *
 * Built and run as test/host's others are, with the host's headers standing
 * in for Arduino's and its handheld board, which can have a battery:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -DGUME_CARD_GAMES=1 -DGUME_HOST_BATTERY=1 -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/launcher_header_test.cpp src/ui/LauncherLayout.cpp -o /tmp/launcher_header_test && /tmp/launcher_header_test
 */

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "AppVersion.h"
#include "hal/Board.h"
#include "hal/DevicePose.h"
#include "hal/PhoneLink.h"
#include "ui/HeaderSigns.h"
#include "ui/LauncherLayout.h"
#include "ui/LogoMask.h"
#include "wasm/WasmFiles.h"

/* ---- the console this header is on -------------------------------------- */

static struct Console {
    bool gear = false, battery = false, phone = false, rotate = false, cards = false, letters = true;
} console;

bool Ui::settingsShown() { return console.gear; }
int16_t Ui::logoWidth(Ui::Logo) { return LogoMask::WORD_WIDTH; }
static uint8_t themeRadius = 6;
uint8_t Ui::cornerRadius() { return themeRadius; }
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
    std::snprintf(text, sizeof(text), "%s %d%s%s%s%s%s%s", mode == Board::LayoutMode::Vertical ? "upright" : "lying",
                  w, console.gear ? " gear" : "", console.battery ? " battery" : "", console.phone ? " phone" : "",
                  console.rotate ? " rotate" : "", console.cards ? " cards" : "", console.letters ? "" : " no-letters");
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

/* The button round one name, as wide as `textW` at Text and `captionW` at
 * Caption: whole, in its middle, hugging it, and short of the line. */
static void button(Board::LayoutMode mode, int16_t w, int16_t textW, int16_t captionW) {
    const LauncherLayout::NameButton b = LauncherLayout::nameButton(mode, w, textW, captionW);
    const bool text = b.font == Ui::Type::Text;
    const int16_t nameW = text ? textW : captionW;
    CHECK(b.box.h == Ui::CONTROL_H, mode, w, "name %d/%d: a box %d high", textW, captionW, b.box.h);
    CHECK(b.textW >= nameW, mode, w, "name %d/%d cut to %d", textW, captionW, b.textW);
    CHECK(b.textX >= b.box.x + 2 && b.textX + nameW <= b.box.x + b.box.w - 1, mode, w,
          "name %d/%d at %d in %d+%d", textW, captionW, b.textX, b.box.x, b.box.w);
    const int left = b.textX - b.box.x, right = b.box.x + b.box.w - (b.textX + nameW);
    CHECK(b.box.w <= nameW + 2 * 5, mode, w, "name %d/%d in a box of %d", textW, captionW, b.box.w);
    CHECK(left == right, mode, w, "name %d/%d: %d before it, %d after", textW, captionW, left, right);
}

static void header(Board::LayoutMode mode, int16_t w, bool beacon) {
    namespace L = LauncherLayout;
    using namespace HeaderLayout;
    const bool upright = mode == Board::LayoutMode::Vertical;
    L::HeaderMeasures m;
    m.timeW = 39;
    m.batteryW = console.battery ? 28 : 0;
    m.nameTextW = 99;   // nine letters of the widest at Text
    m.nameCaptionW = static_cast<int16_t>(Board::PROFILE_NAME_MAX * LETTER);
    m.idW = beacon ? 31 : 0;
    L::setHeaderMeasures(m);
    const Layout& H = L::header(mode, w);

    /* The brand stands clear of all of it: the mark, and the copyright on the
     * mark's row upright, under the mark lying down. */
    const int16_t copyW = static_cast<int16_t>(7 + 3 + LETTER * (std::strlen(BRAINO_COPYRIGHT_SHORT) - std::strlen("(C) ")));
    const Rect copyright = upright ? Rect{static_cast<int16_t>(w - 8 - copyW), 13, copyW, 8} : Rect{10, 38, copyW, 8};
    const Rect mark{10, 3, LogoMask::WORD_WIDTH, LogoMask::WORD_HEIGHT};
    const auto rect = [](const Box& b) { return Rect{b.x, b.y, b.w, b.h}; };
    Named all[KINDS + 6];
    int n = 0;
    for (int s = 0; s < KINDS; ++s) all[n++] = {"a sign", rect(H.sign[s])};
    all[n++] = {"the time", rect(H.time)};
    all[n++] = {"the battery", rect(H.battery)};
    all[n++] = {"the name", rect(H.name)};
    all[n++] = {"the ID", rect(H.id)};
    for (int i = 0; i < n; ++i) {
        CHECK(apart(all[i].r, mark) && apart(all[i].r, copyright), mode, w, "%s on the brand", all[i].what);
    }
    /* Every sign there is at 320 leaves nine letters no room: the RG40XX V's
     * administrator, on the air, with the letters off. Such a name is cut, and
     * keeps five letters, so "Admin" is whole. */
    const bool everySign = !upright && w < 328 && beacon && console.gear && console.battery && console.phone &&
                           console.cards && !console.letters;
    if (everySign) CHECK(H.textW >= 5 * LETTER, mode, w, "a name cut to %d", H.textW);
    else CHECK(H.fits, mode, w, "no room for nine letters");
    CHECK(H.sign[Gear].empty() != console.gear, mode, w, "the gear");
    CHECK(H.sign[Speaker].empty() == !Board::hasSound(), mode, w, "the speaker");
    CHECK(H.sign[Phone].empty() != console.phone && H.sign[Rotate].empty() != console.rotate &&
              H.sign[Card].empty() != console.cards && H.sign[Bluetooth].empty() != beacon,
          mode, w, "the signs there");
    CHECK(H.battery.empty() != console.battery, mode, w, "the battery");
    CHECK(L::profileRect(mode, w).x == H.name.x, mode, w, "profileRect");
    CHECK(L::groupLeft(mode, w) == H.lineX, mode, w, "the notice's room ends at %d, the line at %d",
          L::groupLeft(mode, w), H.lineX);

    /* Every press inside a control goes to it, and inside the name to the name. */
    const struct { L::Press what; Rect r; } controls[] = {
        {L::Press::Lock, L::lockRect(mode, w)},       {L::Press::Speaker, L::speakerRect(mode, w)},
        {L::Press::Phone, L::phoneRect(mode, w)},     {L::Press::Rotate, L::rotateRect(mode, w)},
        {L::Press::Gear, L::gearRect(mode, w)},       {L::Press::Search, L::searchRect(mode, w)}};
    const Rect name = rect(H.name);
    for (int16_t y = 0; y < H.bottom; y = static_cast<int16_t>(y + 2)) {
        for (int16_t x = 0; x < w; x = static_cast<int16_t>(x + 2)) {
            const L::Press got = L::pressAt(mode, w, name, x, y);
            if (name.contains(x, y, 0)) CHECK(got == L::Press::Name, mode, w, "%d,%d on the name goes to %d", x, y, int(got));
            for (const auto& c : controls) {
                if (c.r.w > 0 && c.r.contains(x, y, 0)) {
                    CHECK(got == c.what, mode, w, "%d,%d is on control %d and goes to %d", x, y, int(c.what), int(got));
                }
            }
        }
    }

    if (beacon) return;
    for (int16_t letters = 1; letters <= Board::PROFILE_NAME_MAX; ++letters) {
        for (int16_t each = 3; each <= 11; each = static_cast<int16_t>(each + 4)) {
            button(mode, w, static_cast<int16_t>(letters * each), static_cast<int16_t>(letters * LETTER));
        }
    }
}

/* A console with keys presses by putting a touch of its own in the frame's
 * place (AppRuntimeSelector.cpp). A question asked of the touch before that is
 * asked of a finger that is not there, which is how the Attaky Core's selector
 * once could not press the padlock or the speaker. No build here has those keys, so
 * the order is read from the source. */
static void afterTheSelector() {
    std::ifstream file("src/engine/AppRuntime.cpp");
    std::stringstream all;
    all << file.rdbuf();
    std::string code = all.str();
    for (size_t at; (at = code.find("/*")) != std::string::npos;) {
        const size_t end = code.find("*/", at + 2);
        code.erase(at, end == std::string::npos ? std::string::npos : end + 2 - at);
    }
    const auto none = Board::LayoutMode::Horizontal;
    const size_t selector = code.find("selectorFrame(touch");
    const size_t screen = code.rfind("else if (activeGame_ != nullptr) {", selector);
    CHECK(selector != std::string::npos && screen != std::string::npos, none, 0, "the routing was not found");
    if (selector == std::string::npos || screen == std::string::npos) return;
    const size_t early = code.find("touch.", screen);
    CHECK(early != std::string::npos && early > selector, none, 0, "the touch is read before the selector: %.60s",
          code.substr(early, 60).c_str());
    const size_t asked = code.find("pressAt(");
    CHECK(asked != std::string::npos && asked > selector, none, 0, "the header's press is worked out too early");
}

/* The letters off (issue 207): the rail takes nothing, and the tiles reach the
 * panel's right edge with the gap they keep from its left one, wider than
 * beside the rail, on the same grid but where a rail held a column back. */
static void noRail(Board::LayoutMode mode, int16_t w, int16_t h) {
    namespace L = LauncherLayout;
    console.letters = true;
    const int16_t railW = L::railWidth(mode, w, h, 28);
    const Rect beside = L::tileRect(0, mode, w, h, railW);
    const L::Grid withRail = L::grid(mode, w, h);
    console.letters = false;
    CHECK(L::railWidth(mode, w, h, 28) == 0, mode, w, "a rail of %d with the letters off", L::railWidth(mode, w, h, 28));
    const L::Grid g = L::grid(mode, w, h);
    CHECK(g.cols >= withRail.cols && g.rows == g.cols * withRail.rows / withRail.cols, mode, w, "a %dx%d grid, %dx%d with the rail",
          g.cols, g.rows, withRail.cols, withRail.rows);
    const Rect last = L::tileRect(static_cast<uint8_t>(g.cols - 1), mode, w, h, 0);
    const int16_t right = static_cast<int16_t>(w - (last.x + last.w));
    CHECK(right >= L::TILE_GAP && right < L::TILE_GAP + g.cols + 1, mode, w, "the last column ends %d from the edge", right);
    if (g.cols == withRail.cols) {
        const Rect first = L::tileRect(0, mode, w, h, 0);
        CHECK(first.w > beside.w, mode, w, "tiles %d wide, %d beside the rail", first.w, beside.w);
    }
    console.letters = true;
}

int main() {
    afterTheSelector();
    LauncherLayout::setLettersShownQuery([]() { return console.letters; });
    for (int16_t w = 240; w <= 640; w = static_cast<int16_t>(w + 8)) {
        for (int16_t h = 240; h <= 640; h = static_cast<int16_t>(h + 8)) {
            noRail(w < h ? Board::LayoutMode::Vertical : Board::LayoutMode::Horizontal, w, h);
        }
    }
    /* The button's corners are the theme's, and never make it a pill. */
    for (const uint8_t radius : {0, 4, 6, 8, 10}) {
        themeRadius = radius;
        const int16_t r = LauncherLayout::nameRadius();
        CHECK(r == (radius < 6 ? radius : 6), Board::LayoutMode::Horizontal, 0, "a theme's %d gives %d", radius, r);
    }
    for (int bits = 0; bits < 64; ++bits) {
        console.letters = !(bits & 32);
        console.gear = bits & 1;
        console.battery = bits & 2;
        console.phone = bits & 4;
        console.rotate = bits & 8;
        console.cards = bits & 16;
        fitBattery(console.battery);
        CHECK(Board::batterySensed() == console.battery, Board::LayoutMode::Horizontal, 0, "the test's battery");
        static const int16_t WIDTHS[] = {240, 256, 288, 320, 341, 360, 384, 427, 480, 512, 560, 640};
        for (const int16_t w : WIDTHS) {
            for (const bool beacon : {false, true}) {
                if (w >= (console.rotate ? 256 : 240)) header(Board::LayoutMode::Vertical, w, beacon);
                /* Lying down at 320 a console has the phone or the rotation
                 * lock, never both: only a tablet has both. */
                if (w >= (console.rotate ? 341 : 320) && !(w < 341 && console.phone && console.rotate)) {
                    header(Board::LayoutMode::Horizontal, w, beacon);
                }
            }
        }
    }
    std::printf("%ld checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
