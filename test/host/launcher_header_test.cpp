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
 * THE FIRST PROMISE (issue 151). While the console is on the air its tag -- the
 * Bluetooth sign and four characters -- is in the header for every player, at
 * every width, and covers nothing: not the copyright, not the name, not a
 * control.
 *
 * THE SECOND (issue 160). The player's name stands in a button that opens the
 * player picker, and the box costs no name anything: every name of one to nine
 * letters, narrow and wide, is whole inside it. The name stands in the button's middle with
 * nothing beside it (issue 182), and the button hugs it and covers nothing
 * either.
 *
 * THE THIRD (issue 186). What the console says is one row and what is pressed
 * is the other, both end at the same edge with even gaps, whatever is missing
 * leaves no hole, and the name has half its own height of air beside it. A
 * press goes to the control it is nearest, so the gear's edge never mutes --
 * and it is the frame's touch as the d-pad's selector leaves it: the runtime
 * must not read the touch before selectorFrame() has had it.
 *
 * Every combination is tried: a panel from 320 to 640 wide lying down and from
 * 240 to 640 upright; the administrator, who has the gear, and a player; with
 * and without a battery, phones, a rotation lock and a card slot, and, built
 * again by launcher_header_silent_test.cpp, with no sound. One is left
 * out, because no console has it: a rotation lock, which only a tablet shows,
 * on less than the narrowest tablet's layout, 341x256.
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
    bool gear = false, battery = false, phone = false, rotate = false, cards = false;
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

/* The button round one name, as wide as `textW` at Text and `captionW` at
 * Caption, in the room there is for it. */
static void button(Board::LayoutMode mode, int16_t w, int16_t textW, int16_t captionW) {
    const Rect room = LauncherLayout::profileRect(mode, w);
    const LauncherLayout::NameButton b = LauncherLayout::nameButton(mode, w, textW, captionW);
    const bool text = b.font == Ui::Type::Text;
    const int16_t nameW = text ? textW : captionW;

    CHECK(b.box.x == room.x && b.box.y == room.y && b.box.h == Ui::CONTROL_H && b.box.w <= room.w, mode, w,
          "name %d/%d: box %d+%d in %d+%d", textW, captionW, b.box.x, b.box.w, room.x, room.w);

    /* Text wherever it fits with the narrowest frame. */
    const int16_t most = static_cast<int16_t>(room.w - 3);
    if (textW <= most) CHECK(text, mode, w, "name %d/%d is smaller than it need be", textW, captionW);

    /* Whole: one column of air on its left, inside the outline, and the
     * outline alone on its right, because its last column is blank. */
    CHECK(b.textW >= nameW, mode, w, "name %d/%d cut to %d", textW, captionW, b.textW);
    CHECK(b.textX >= b.box.x + 2 && b.textX + nameW <= b.box.x + b.box.w - 1, mode, w,
          "name %d/%d at %d in %d+%d", textW, captionW, b.textX, b.box.x, b.box.w);
    /* It hugs the name, with nothing else in it (issue 182), and the name is
     * in its middle: as much at one end as at the other, but for the one
     * column the narrowest frame leaves out where the room ends. */
    const int left = b.textX - b.box.x, right = b.box.x + b.box.w - (b.textX + nameW);
    CHECK(b.box.w <= nameW + 2 * 5, mode, w, "name %d/%d in a box of %d", textW, captionW, b.box.w);
    CHECK(left == right || (b.box.w == room.w && left == 2 && right == 1), mode, w, "name %d/%d: %d before it, %d after",
          textW, captionW, left, right);
}

/* One control or sign after another, from the right edge, and the gap before
 * each: what is not there is passed over. */
static void evenly(Board::LayoutMode mode, int16_t w, const char* row, const Named* r, int n, int least) {
    int gap = 0, left = w - 8;
    bool first = true;
    for (int i = 0; i < n; ++i) {
        if (r[i].r.w <= 0) continue;
        const int here = left - (r[i].r.x + r[i].r.w);
        if (first) {
            CHECK(here == 0, mode, w, "the %s row ends %d short of the edge, at %s", row, here, r[i].what);
        } else if (gap == 0) {
            gap = here;
            CHECK(gap >= least, mode, w, "a gap of %d before %s", gap, r[i].what);
        } else {
            CHECK(here == gap, mode, w, "a gap of %d before %s, %d elsewhere", here, r[i].what, gap);
        }
        first = false;
        left = r[i].r.x;
    }
}

/* Every point of the header and the slop round it: the nearest control has it. */
static void presses(Board::LayoutMode mode, int16_t w, const Rect& name) {
    namespace L = LauncherLayout;
    const struct {
        L::Press what;
        Rect r;
    } all[] = {{L::Press::Name, name}, {L::Press::Lock, L::lockRect(mode, w)},
               {L::Press::Speaker, Board::hasSound() ? L::speakerRect(mode, w) : Rect{}}, {L::Press::Phone, L::phoneRect(mode, w)},
               {L::Press::Rotate, L::rotateRect(mode, w)},
               {L::Press::Gear, console.gear ? L::gearRect(mode, w) : Rect{}}};
    for (int16_t y = 0; y < L::headerHeight(mode); y = static_cast<int16_t>(y + 3)) {
        for (int16_t x = 0; x < w; ++x) {
            const L::Press got = L::pressAt(mode, w, name, x, y);
            bool near = false;
            for (const auto& c : all) {
                if (c.r.w <= 0) continue;
                if (c.r.contains(x, y, 0)) CHECK(got == c.what, mode, w, "%d,%d is on control %d and goes to %d", x, y, int(c.what), int(got));
                if (c.r.contains(x, y, TOUCH_HIT_SLOP)) near = true;
            }
            CHECK((got != L::Press::None) == near, mode, w, "%d,%d goes to %d", x, y, int(got));
        }
    }
    /* Between two neighbours, a column nearer one is that one's. */
    int at = 5;
    while (all[at].r.w <= 0) --at;
    const auto& last = all[at];
    CHECK(L::pressAt(mode, w, name, static_cast<int16_t>(last.r.x - 1), static_cast<int16_t>(last.r.y + 9)) == last.what,
          mode, w, "beside the last control");
}

static void header(Board::LayoutMode mode, int16_t w) {
    namespace L = LauncherLayout;
    const bool upright = mode == Board::LayoutMode::Vertical;
    const int16_t top = L::tellCy(mode), low = L::pressCy(mode);
    const int16_t glyph = Ui::SIGN_H;

    /* The copyright: its sign, a gap and the name, as Ui::drawCopyright(). On
     * the mark's row upright, under the mark lying down. */
    const int16_t copyW = static_cast<int16_t>(7 + 3 + LETTER * (std::strlen(BRAINO_COPYRIGHT_SHORT) - std::strlen("(C) ")));
    const Rect copyright = upright ? Rect{static_cast<int16_t>(w - 8 - copyW), 13, copyW, 8} : Rect{10, 38, copyW, 8};
    const Rect mark{10, 3, LogoMask::WORD_WIDTH, LogoMask::WORD_HEIGHT};
    const auto sign = [&](int16_t x, int16_t cy, int16_t width) {
        return Rect{x, static_cast<int16_t>(cy - glyph / 2), width, glyph};
    };
    const Rect tag = sign(L::tagLeft(mode, w), top, L::TAG_W);
    const Rect name = L::profileRect(mode, w);
    const Rect battery = console.battery ? sign(L::batteryLeft(mode, w), top, L::BATTERY_SLOT) : Rect{};
    const Rect sd = console.cards ? sign(L::sdLeft(mode, w), L::sdCy(mode, w), Ui::SD_W) : Rect{};
    const Rect sync = sign(static_cast<int16_t>(L::syncCx(mode, w) - glyph / 2), top, glyph);
    /* The clock at its widest, "12:59P", and its check: one thing. */
    const Rect clock{static_cast<int16_t>(L::clockRight(mode, w) - 50), static_cast<int16_t>(top - 8), 50, 16};
    const Rect clockAndCheck{clock.x, clock.y, static_cast<int16_t>(sync.x + sync.w - clock.x), 16};
    const Rect wifi = sign(static_cast<int16_t>(L::wifiCx(mode, w) - 8), top, 16);
    const Rect gear = console.gear ? L::gearRect(mode, w) : Rect{};
    const Rect speaker = Board::hasSound() ? L::speakerRect(mode, w) : Rect{};
    const Named all[] = {
        {"mark", mark},
        {"copyright", copyright},
        {"name", name},
        {"tag", tag},
        {"clock", clock},
        {"sync check", sync},
        {"gear", gear},
        {"card", sd},
        {"padlock", L::lockRect(mode, w)},
        {"speaker", speaker},
        {"phone", L::phoneRect(mode, w)},
        {"rotation lock", L::rotateRect(mode, w)},
        {"Wi-Fi", wifi},
        {"battery", battery},
    };
    for (const Named& a : all) {
        CHECK(a.r.w <= 0 || (a.r.x >= 0 && a.r.x + a.r.w <= w && a.r.y >= 0 && a.r.y + a.r.h <= L::headerHeight(mode)),
              mode, w, "%s at %d..%d, %d..%d", a.what, a.r.x, a.r.x + a.r.w, a.r.y, a.r.y + a.r.h);
        for (const Named& b : all) {
            if (&a < &b) CHECK(apart(a.r, b.r), mode, w, "%s and %s", a.what, b.what);
        }
    }

    /* The two rows. The card's sign tells, and belongs in the top row. The one
     * exception is a 2.8-inch panel lying down with a battery: the sign would
     * push the tag into the mark, so there, and nowhere else, it stands in the
     * lower row, left of the padlock and out of the controls' way. */
    const bool cardBelow = console.cards && L::sdCy(mode, w) == low;
    CHECK(!cardBelow || (!upright && w < 341 && console.battery), mode, w, "the card is among the controls");
    const int tagWithCard = tag.x - (cardBelow ? Ui::SD_W + 6 : 0);
    CHECK(cardBelow == (console.cards && !upright && tagWithCard < mark.x + mark.w + name.h / 2), mode, w,
          "the card in the %s row, the tag at %d with it in the top one", cardBelow ? "lower" : "top", tagWithCard);
    const Named tells[] = {{"clock", clockAndCheck}, {"battery", battery}, {"Wi-Fi", wifi},
                           {"card", cardBelow ? Rect{} : sd}, {"tag", tag}};
    const Named pressed[] = {{"gear", gear}, {"rotation lock", L::rotateRect(mode, w)}, {"phone", L::phoneRect(mode, w)},
                             {"speaker", speaker}, {"padlock", L::lockRect(mode, w)},
                             {"card", cardBelow ? sd : Rect{}}};
    evenly(mode, w, "top", tells, 5, 6);
    evenly(mode, w, "lower", pressed, 6, 6);
    int left = w;
    for (const Named& n : tells) if (n.r.w > 0 && n.r.x < left) left = n.r.x;
    for (const Named& n : pressed) if (n.r.w > 0 && n.r.x < left) left = n.r.x;
    CHECK(L::groupLeft(mode, w) == left, mode, w, "the group begins at %d, said to at %d", left, L::groupLeft(mode, w));

    /* Air round the name: half its height beside it, more than that where it
     * stands by itself, and then as much above it as below. */
    const bool alone = name.y + name.h / 2 != low;
    const int beside = alone ? left : (cardBelow ? sd.x : L::lockRect(mode, w).x);
    CHECK(beside - (name.x + name.w) >= name.h / 2, mode, w, "name to %d, then %d", name.x + name.w, beside);
    /* One rule for where it starts, however wide the panel. */
    CHECK(name.x == (upright ? 8 : mark.x + mark.w + 14), mode, w, "name at %d", name.x);
    if (alone) CHECK(name.y + name.h / 2 == (top + low) / 2, mode, w, "name at %d", name.y);
    CHECK(alone || w < (upright ? 341 : 480), mode, w, "the name is among the controls");

    if (w % 7 == 0) presses(mode, w, name);

    /* The longest name whole, nine letters of font 1 and their frame, on
     * every console there is. */
    CHECK(name.w >= Board::PROFILE_NAME_MAX * LETTER + 3, mode, w, "room for the name: %d", name.w);

    /* A letter at Text is 3 pixels wide (an l) to 11 (a W). */
    for (int16_t letters = 1; letters <= Board::PROFILE_NAME_MAX; ++letters) {
        for (int16_t each = 3; each <= 11; ++each) {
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

int main() {
    afterTheSelector();
    /* The button's corners are the theme's, and never make it a pill. */
    for (const uint8_t radius : {0, 4, 6, 8, 10}) {
        themeRadius = radius;
        const int16_t r = LauncherLayout::nameRadius();
        CHECK(r == (radius < 6 ? radius : 6), Board::LayoutMode::Horizontal, 0, "a theme's %d gives %d", radius, r);
    }
    for (int bits = 0; bits < 32; ++bits) {
        console.gear = bits & 1;
        console.battery = bits & 2;
        console.phone = bits & 4;
        console.rotate = bits & 8;
        console.cards = bits & 16;
        fitBattery(console.battery);
        CHECK(Board::batterySensed() == console.battery, Board::LayoutMode::Horizontal, 0, "the test's battery");
        for (int16_t w = 240; w <= 640; ++w) {
            if (w >= (console.rotate ? 256 : 240)) header(Board::LayoutMode::Vertical, w);
            if (w >= (console.rotate ? 341 : 320)) header(Board::LayoutMode::Horizontal, w);
        }
    }
    std::printf("%ld checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
