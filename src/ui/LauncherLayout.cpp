// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/LauncherLayout.h"

#include "BoardConfig.h"
#include "games/PlayerBubbles.h"
#include "hal/Board.h"
#include "hal/DevicePose.h"
#include "hal/PhoneLink.h"
#include "ui/LetterRail.h"
#if GUME_CARD_GAMES
#include "ui/HeaderSigns.h"
#include "wasm/WasmFiles.h"
#endif

namespace {

constexpr int16_t LAUNCHER_HEADER_H_TALL = 78;
constexpr int16_t LAUNCHER_HEADER_H_WIDE = 48;
constexpr int16_t FOOTER_H = 32;              // the pager row
/* Three portrait columns where each tile is at least this wide: the 4-inch
 * board (320 wide) and the Android frames (360 and 384) get 3x3, a 240px
 * panel 2x2. A title at font 2 fits it whole. */
constexpr int16_t MIN_DENSE_TILE_W = 85;

}

namespace LauncherLayout {

Rect topBarSettingsRect(int16_t screenW) {
    /* Ui::CONTROL_H, like the padlock and the speaker. It was 26x24 -- the
     * one oversized glyph on a bar of 18px ones -- and the eight pixels that
     * gave back are most of what the speaker cost. */
    return Rect{static_cast<int16_t>(screenW - 8 - Ui::CONTROL_H),
                static_cast<int16_t>((TOP_BAR_HEIGHT - Ui::CONTROL_H) / 2),
                Ui::CONTROL_H, Ui::CONTROL_H};
}

/* Mute sits immediately right of the padlock, at the same size. Both are
 * derived from topBarLockRect so the three cannot drift apart, and the
 * title's left edge is derived from THIS rather than from the padlock. */
Rect topBarSpeakerRect(int16_t screenW) {
    const Rect lock = topBarLockRect(screenW);
    return Rect{static_cast<int16_t>(lock.x + lock.w + 6), lock.y,
                Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect topBarPhoneRect(int16_t screenW) {
    if (!PhoneLink::offered()) return Rect{0, 0, 0, 0};
    const Rect speaker = topBarSpeakerRect(screenW);
    return Rect{static_cast<int16_t>(speaker.x + speaker.w + 6), speaker.y,
                Ui::CONTROL_H, Ui::CONTROL_H};
}

/* The rotation lock: the last of the controls, after the phone where there is
 * one, and only on a device whose pose turns the screen. */
Rect topBarRotateRect(int16_t screenW) {
    if (!DevicePose::available()) return Rect{0, 0, 0, 0};
    const Rect phone = topBarPhoneRect(screenW);
    const Rect last = phone.w > 0 ? phone : topBarSpeakerRect(screenW);
    return Rect{static_cast<int16_t>(last.x + last.w + 6), last.y, Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect topBarHomeRect() {
    return Rect{0, 0, 32, TOP_BAR_HEIGHT};
}

Rect topBarLockRect(int16_t screenW) {
    /* Sized like a status badge rather than like the gear: it belongs to the
     * same family as the battery and Wi-Fi glyphs, and a gear-sized padlock
     * read as a control twice as important as anything else on the bar.
     *
     * At 320px it starts at 40, where home's 8px of touch slop ends, so the
     * two overlap in slop only and never in painted pixels. That was as far
     * apart as they could be on a bar with no spare room -- and it is too
     * close: Home and Lock do opposite things, and reaching for Home is the
     * commonest thing anyone does up here. Landing on the padlock instead
     * blanks the screen and demands a hold to get back, which is a harsh
     * price for a few pixels of aim.
     *
     * A wider panel has room the 320px bar never did, so spend some of it on
     * separating them. The offset is a quarter of the extra width, capped, so
     * 320px is unchanged and 480px opens a clear gap between Home's slop and
     * the padlock's. */
    const int16_t extra = static_cast<int16_t>((screenW - GAME_CANVAS_WIDTH) / 4);
    const int16_t offset = extra < 0 ? 0 : (extra > 30 ? 30 : extra);
    return Rect{static_cast<int16_t>(40 + offset), 6, 18, 18};
}

/* Derived from the padlock rather than stated, so the title cannot creep back
 * over it when the lock moves. At 320px this is 40 + 18 + 4 = 62, which is
 * exactly where the title has always started. */
int16_t topBarTitleLeft(int16_t screenW) {
    const Rect rotate = topBarRotateRect(screenW);
    const Rect phone = topBarPhoneRect(screenW);
    const Rect last = rotate.w > 0 ? rotate : phone.w > 0 ? phone : topBarSpeakerRect(screenW);
    return static_cast<int16_t>(last.x + last.w + 4);
}

/* THE LAUNCHER'S HEADER -- see LauncherLayout.h for what stands where. The
 * mark and the copyright are fixed; the rest is packed here from the right
 * edge out of only what is there, so the drawing and every press read the same
 * numbers. */
namespace {
constexpr int16_t EDGE = 8;                   // in from the right edge, like the gear everywhere
constexpr int16_t WIFI_HALF = 8;              // the fan is 17px across
constexpr int16_t SYNC_HALF = Ui::SIGN_H / 2;
/* The clock grows leftwards from clockRight(); its place is as wide as the
 * widest time font 2 draws ("12:59P"), so a minute moves nothing. */
constexpr int16_t CLOCK_RESERVE = 50;
constexpr int16_t WIDE_TELL_CY = 13;
constexpr int16_t WIDE_PRESS_CY = 35;
constexpr int16_t TALL_TELL_CY = 42;          // under the rule at 30
constexpr int16_t TALL_PRESS_CY = 63;
/* Beside the name's button: half its own height at the least, and more where
 * it stands by itself. */
constexpr int16_t NAME_AIR = Ui::CONTROL_H / 2;
constexpr int16_t NAME_AIR_ALONE = 14;
/* What a name has to have to stand by itself, and what the gaps between the
 * controls leave it before they are any wider than they must be: nine letters
 * of Caption and their frame are 57. */
constexpr int16_t NAME_ROOM = 80;

bool tallMode(Board::LayoutMode mode) { return mode == Board::LayoutMode::Vertical; }

int16_t brandRight() { return static_cast<int16_t>(10 + Ui::logoWidth(Ui::Logo::Word)); }
/* Where the name starts, on every panel: at the edge held upright, and lying
 * down one fixed gap after the mark, however much room there is beyond it. */
constexpr int16_t NAME_AFTER_MARK = 14;
int16_t nameLeft(Board::LayoutMode mode) {
    return tallMode(mode) ? EDGE : static_cast<int16_t>(brandRight() + NAME_AFTER_MARK);
}

/* ---- the row that tells ---- */

bool cardShown() {
#if GUME_CARD_GAMES
    return WasmFiles::takesCards();
#else
    return false;
#endif
}

constexpr int16_t CARD_W = 11;                // Ui::SD_W, which a build without cards has not
#if GUME_CARD_GAMES
static_assert(CARD_W == Ui::SD_W, "the card's place is as wide as its sign");
#endif

int16_t clockEnd(int16_t screenW) {
    return static_cast<int16_t>(screenW - EDGE - Ui::SIGN_H - 5);
}
int16_t batterySlot(int16_t screenW, int16_t gap) {
    return static_cast<int16_t>(clockEnd(screenW) - CLOCK_RESERVE - gap - BATTERY_SLOT);
}
int16_t wifiLeft(int16_t screenW, int16_t gap) {
    const int16_t right = Board::batterySensed()
        ? batterySlot(screenW, gap)
        : static_cast<int16_t>(clockEnd(screenW) - CLOCK_RESERVE);
    return static_cast<int16_t>(right - gap - 2 * WIFI_HALF);
}
int16_t tellLeft(int16_t screenW, int16_t gap, bool card) {
    return static_cast<int16_t>(wifiLeft(screenW, gap) - (card ? gap + CARD_W : 0) - gap - TAG_W);
}

constexpr int16_t TELL_GAP = 6;
constexpr int16_t TELL_GAP_WIDE = 8;

/* Has the name a place of its own? Asked of the row that tells, which reaches
 * further left than the controls do at their widest, and which is the same for
 * every player: the name does not change place with the player. */
bool nameAlone(Board::LayoutMode mode, int16_t screenW) {
    return tellLeft(screenW, TELL_GAP_WIDE, cardShown()) - NAME_AIR_ALONE - nameLeft(mode) >= NAME_ROOM;
}
int16_t tellGap(Board::LayoutMode mode, int16_t screenW) {
    return nameAlone(mode, screenW) ? TELL_GAP_WIDE : TELL_GAP;
}
/* No room for the card's sign in its own row beside the mark? */
bool cardBelow(Board::LayoutMode mode, int16_t screenW) {
    return cardShown() && !tallMode(mode) &&
           tellLeft(screenW, tellGap(mode, screenW), true) < brandRight() + NAME_AIR;
}

/* ---- the row that is pressed ---- */

uint8_t controlCount() {
    return static_cast<uint8_t>(1 + (Board::hasSound() ? 1 : 0) + (PhoneLink::offered() ? 1 : 0) +
                                (DevicePose::available() ? 1 : 0) + (Ui::settingsShown() ? 1 : 0));
}
int16_t pressLeft(Board::LayoutMode mode, int16_t screenW, int16_t gap) {
    const uint8_t n = controlCount();
    const int16_t lock = static_cast<int16_t>(screenW - EDGE - n * Ui::CONTROL_H - (n - 1) * gap);
    return cardBelow(mode, screenW) ? static_cast<int16_t>(lock - gap - CARD_W) : lock;
}
/* One gap for the whole row, the widest that leaves the name its room. */
int16_t pressGap(Board::LayoutMode mode, int16_t screenW) {
    constexpr int16_t WIDE = 14, LEAST = 6;
    if (nameAlone(mode, screenW)) return WIDE;
    const int16_t from = nameLeft(mode);
    for (int16_t gap = WIDE; gap > LEAST; gap = static_cast<int16_t>(gap - 4)) {
        if (pressLeft(mode, screenW, gap) - NAME_AIR - from >= NAME_ROOM) return gap;
    }
    return LEAST;
}
/* A control's slot, `fromRight` places in from the edge. */
Rect control(Board::LayoutMode mode, int16_t screenW, uint8_t fromRight) {
    const int16_t step = static_cast<int16_t>(Ui::CONTROL_H + pressGap(mode, screenW));
    return Rect{static_cast<int16_t>(screenW - EDGE - Ui::CONTROL_H - fromRight * step),
                static_cast<int16_t>(pressCy(mode) - Ui::CONTROL_H / 2), Ui::CONTROL_H, Ui::CONTROL_H};
}
uint8_t gearPlaces() { return Ui::settingsShown() ? 1 : 0; }
uint8_t rotatePlaces() { return static_cast<uint8_t>(gearPlaces() + (DevicePose::available() ? 1 : 0)); }
uint8_t phonePlaces() { return static_cast<uint8_t>(rotatePlaces() + (PhoneLink::offered() ? 1 : 0)); }
}   // namespace

int16_t tellCy(Board::LayoutMode mode) { return tallMode(mode) ? TALL_TELL_CY : WIDE_TELL_CY; }
int16_t pressCy(Board::LayoutMode mode) { return tallMode(mode) ? TALL_PRESS_CY : WIDE_PRESS_CY; }

int16_t syncCx(Board::LayoutMode, int16_t screenW) {
    return static_cast<int16_t>(screenW - EDGE - 1 - SYNC_HALF);
}
int16_t clockRight(Board::LayoutMode, int16_t screenW) { return clockEnd(screenW); }
int16_t batteryLeft(Board::LayoutMode mode, int16_t screenW) {
    return batterySlot(screenW, tellGap(mode, screenW));
}
int16_t wifiCx(Board::LayoutMode mode, int16_t screenW) {
    return static_cast<int16_t>(wifiLeft(screenW, tellGap(mode, screenW)) + WIFI_HALF);
}
int16_t tagLeft(Board::LayoutMode mode, int16_t screenW) {
    return tellLeft(screenW, tellGap(mode, screenW), cardShown() && !cardBelow(mode, screenW));
}

Rect gearRect(Board::LayoutMode mode, int16_t screenW) { return control(mode, screenW, 0); }

Rect rotateRect(Board::LayoutMode mode, int16_t screenW) {
    return DevicePose::available() ? control(mode, screenW, gearPlaces()) : Rect{0, 0, 0, 0};
}
Rect phoneRect(Board::LayoutMode mode, int16_t screenW) {
    return PhoneLink::offered() ? control(mode, screenW, rotatePlaces()) : Rect{0, 0, 0, 0};
}
Rect speakerRect(Board::LayoutMode mode, int16_t screenW) {
    return control(mode, screenW, phonePlaces());
}
Rect lockRect(Board::LayoutMode mode, int16_t screenW) {
    return control(mode, screenW, static_cast<uint8_t>(phonePlaces() + (Board::hasSound() ? 1 : 0)));
}

Press pressAt(Board::LayoutMode mode, int16_t screenW, const Rect& name, int16_t x, int16_t y) {
    const Rect none{0, 0, 0, 0};
    const struct {
        Press what;
        Rect r;
    } all[] = {{Press::Name, name},
               {Press::Lock, lockRect(mode, screenW)},
               {Press::Speaker, Board::hasSound() ? speakerRect(mode, screenW) : none},
               {Press::Phone, phoneRect(mode, screenW)},
               {Press::Rotate, rotateRect(mode, screenW)},
               {Press::Gear, Ui::settingsShown() ? gearRect(mode, screenW) : none}};
    Press best = Press::None;
    int32_t nearest = 0;
    for (const auto& c : all) {
        if (c.r.w <= 0 || !c.r.contains(x, y, TOUCH_HIT_SLOP)) continue;
        const int32_t dx = x < c.r.x ? c.r.x - x : x >= c.r.x + c.r.w ? x - (c.r.x + c.r.w - 1) : 0;
        const int32_t dy = y < c.r.y ? c.r.y - y : y >= c.r.y + c.r.h ? y - (c.r.y + c.r.h - 1) : 0;
        const int32_t away = dx * dx + dy * dy;
        if (best == Press::None || away < nearest) {
            best = c.what;
            nearest = away;
        }
    }
    return best;
}

#if GUME_CARD_GAMES
int16_t sdLeft(Board::LayoutMode mode, int16_t screenW) {
    if (cardBelow(mode, screenW)) return pressLeft(mode, screenW, pressGap(mode, screenW));
    const int16_t gap = tellGap(mode, screenW);
    return static_cast<int16_t>(wifiLeft(screenW, gap) - gap - CARD_W);
}

int16_t sdCy(Board::LayoutMode mode, int16_t screenW) {
    return cardBelow(mode, screenW) ? pressCy(mode) : tellCy(mode);
}
#endif

int16_t groupLeft(Board::LayoutMode mode, int16_t screenW) {
    const int16_t tells = tagLeft(mode, screenW);
    const int16_t pressed = pressLeft(mode, screenW, pressGap(mode, screenW));
    return tells < pressed ? tells : pressed;
}

/* Speaker against the right edge, 8px in like the gear everywhere else, and
 * the padlock 4px before it. Vertically on the prompt row (32..48 at font 2):
 * the header above holds the mark and the copyright and has no room for two
 * more glyphs at 240px, and the bubbles begin under it, at
 * PlayerBubbles::GRID_TOP. The heading is on the left, cut short of the
 * padlock. */
Rect pagerPrevRect(int16_t screenW, int16_t screenH) {
    (void)screenW;
    return Rect{8, static_cast<int16_t>(screenH - 28), 74, 24};
}

Rect pagerNextRect(int16_t screenW, int16_t screenH) {
    return Rect{static_cast<int16_t>(screenW - 82), static_cast<int16_t>(screenH - 28), 74, 24};
}

/* The picker's signs: in the top right corner, beside the mark on a small
 * board and above its line on a larger one (PlayerBubbles::frame()). */
int16_t pickerRowY(int16_t screenW, int16_t screenH) {
    return PlayerBubbles::frame(screenW, screenH, pickerSignsWidth(screenW)).signsY;
}

int16_t pickerSignsWidth(int16_t /*screenW*/) {
    /* The padlock and the speaker, the phone and the rotation lock where
     * there are those, 4 apart: the rects below. */
    const int16_t n = static_cast<int16_t>(2 + (PhoneLink::offered() ? 1 : 0) +
                                           (DevicePose::available() ? 1 : 0));
    return static_cast<int16_t>(n * Ui::CONTROL_H + (n - 1) * 4);
}

Rect pickerRotateRect(int16_t screenW, int16_t screenH) {
    if (!DevicePose::available()) return Rect{0, 0, 0, 0};
    return Rect{static_cast<int16_t>(screenW - 8 - Ui::CONTROL_H), pickerRowY(screenW, screenH),
                Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect pickerPhoneRect(int16_t screenW, int16_t screenH) {
    if (!PhoneLink::offered()) return Rect{0, 0, 0, 0};
    const int16_t right = DevicePose::available()
        ? static_cast<int16_t>(pickerRotateRect(screenW, screenH).x - 4)
        : static_cast<int16_t>(screenW - 8);
    return Rect{static_cast<int16_t>(right - Ui::CONTROL_H), pickerRowY(screenW, screenH),
                Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect pickerSpeakerRect(int16_t screenW, int16_t screenH) {
    const int16_t right = PhoneLink::offered()
        ? static_cast<int16_t>(pickerPhoneRect(screenW, screenH).x - 4)
        : DevicePose::available() ? static_cast<int16_t>(pickerRotateRect(screenW, screenH).x - 4)
                                  : static_cast<int16_t>(screenW - 8);
    return Rect{static_cast<int16_t>(right - Ui::CONTROL_H), pickerRowY(screenW, screenH),
                Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect pickerLockRect(int16_t screenW, int16_t screenH) {
    const Rect speaker = pickerSpeakerRect(screenW, screenH);
    return Rect{static_cast<int16_t>(speaker.x - 4 - Ui::CONTROL_H), speaker.y, Ui::CONTROL_H,
                Ui::CONTROL_H};
}

Rect setupRotateRect(int16_t screenW) {
    if (!DevicePose::available()) return Rect{0, 0, 0, 0};
    return Rect{static_cast<int16_t>(screenW - 8 - Ui::CONTROL_H), 6, Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect setupPhoneRect(int16_t screenW) {
    if (!PhoneLink::offered()) return Rect{0, 0, 0, 0};
    const int16_t right = DevicePose::available()
        ? static_cast<int16_t>(setupRotateRect(screenW).x - 8)
        : static_cast<int16_t>(screenW - 8);
    return Rect{static_cast<int16_t>(right - Ui::CONTROL_H), 6, Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect setupSpeakerRect(int16_t screenW) {
    const int16_t right = PhoneLink::offered()
        ? static_cast<int16_t>(setupPhoneRect(screenW).x - 8)
        : DevicePose::available() ? static_cast<int16_t>(setupRotateRect(screenW).x - 8)
                                  : static_cast<int16_t>(screenW - 8);
    return Rect{static_cast<int16_t>(right - Ui::CONTROL_H), 6, Ui::CONTROL_H, Ui::CONTROL_H};
}

Rect setupLockRect(int16_t screenW) {
    const Rect speaker = setupSpeakerRect(screenW);
    return Rect{static_cast<int16_t>(speaker.x - 8 - Ui::CONTROL_H), speaker.y, Ui::CONTROL_H,
                Ui::CONTROL_H};
}

int16_t headerHeight(Board::LayoutMode mode) {
    return mode == Board::LayoutMode::Vertical ? LAUNCHER_HEADER_H_TALL
                                               : LAUNCHER_HEADER_H_WIDE;
}

/* The room for the player's name, which is drawn as a button in it: by itself,
 * half way between the two rows and up to the console's group, or in the lower
 * row, up to its first control. */
Rect profileRect(Board::LayoutMode mode, int16_t screenW) {
    const bool alone = nameAlone(mode, screenW);
    const int16_t x = nameLeft(mode);
    const int16_t right = alone
        ? static_cast<int16_t>(groupLeft(mode, screenW) - NAME_AIR_ALONE)
        : static_cast<int16_t>(pressLeft(mode, screenW, pressGap(mode, screenW)) - NAME_AIR);
    const int16_t cy = alone ? static_cast<int16_t>((tellCy(mode) + pressCy(mode)) / 2) : pressCy(mode);
    return Rect{x, static_cast<int16_t>(cy - Ui::CONTROL_H / 2), static_cast<int16_t>(right - x), Ui::CONTROL_H};
}

NameButton nameButton(Board::LayoutMode mode, int16_t screenW, int16_t textW, int16_t captionW) {
    constexpr int16_t AIR = 5;     // the outline and four columns, either side of the name
    constexpr int16_t TIGHT = 2;   // the outline and one: what is left where there is no room
    /* A letter's cell ends in a blank column, so at the very least the right
     * side does with the outline alone. */
    constexpr int16_t LEAST = TIGHT + 1;
    const Rect room = profileRect(mode, screenW);
    const bool textFits = textW + LEAST <= room.w;
    const int16_t nameW = textFits ? textW : captionW;
    const int16_t pad = nameW + 2 * AIR <= room.w ? AIR : TIGHT;

    NameButton b{room, textFits ? Ui::Type::Text : Ui::Type::Caption,
                 static_cast<int16_t>(room.x + pad), static_cast<int16_t>(room.w - LEAST)};
    const int16_t wanted = static_cast<int16_t>(nameW + 2 * pad);
    if (wanted < room.w) b.box.w = wanted;
    return b;
}

Rect tileRect(uint8_t slot, Board::LayoutMode mode, int16_t screenW, int16_t screenH,
              int16_t railW) {
    /* Divide what is actually there rather than stepping by a fixed pitch. The
     * old form -- 10 + col * 155, 145 wide -- was a correct description of a
     * 320px panel and a wrong one of anything else: on 480px it drew the same
     * 300px of tiles and left 170px empty on the right, next to a header that
     * had already adapted. The launcher is the first thing anyone sees, so it
     * was also the most obvious way for a bigger board to look broken.
     *
     * Bigger tiles are the point on a larger panel, not a side effect: this
     * board exists to give players who need one a plainer, easier screen, and
     * a target that grows with the glass is easier to hit as well as to read. */
    constexpr int16_t GAP = TILE_GAP;

    const bool tall = mode == Board::LayoutMode::Vertical;
    const int16_t headerH = tall ? LAUNCHER_HEADER_H_TALL : LAUNCHER_HEADER_H_WIDE;
    const Grid g = grid(mode, screenW, screenH);

    // One more gap than there are tiles, in each direction.
    /* A rail takes its width and a gap of its own from the grid. */
    const int16_t railTake = static_cast<int16_t>(railW > 0 ? railW + GAP / 2 : 0);
    const int16_t tileW = static_cast<int16_t>((screenW - railTake - GAP * (g.cols + 1)) / g.cols);
    const int16_t tileH = static_cast<int16_t>(
        (screenH - headerH - FOOTER_H - GAP * (g.rows + 1)) / g.rows);

    const uint8_t col = slot % g.cols;
    const uint8_t row = slot / g.cols;
    return Rect{static_cast<int16_t>(GAP + col * (tileW + GAP)),
                static_cast<int16_t>(headerH + GAP + row * (tileH + GAP)),
                tileW, tileH};
}

namespace {
constexpr Grid GRID_WIDE{2, 3};
}  // namespace

/* Landscape is 2x3 on every panel. Portrait is square: 3x3 where three
 * columns still carry a title of the launcher's smallest size whole
 * (MIN_DENSE_TILE_W) -- the 4-inch board, and the Portal+ and the Galaxy
 * Tab A, which the Android build lays out 360 and 384 wide for it
 * (host/android/src/AndroidWindowFit.h) -- and 2x2 on a 240px panel. */
Grid grid(Board::LayoutMode mode, int16_t screenW, int16_t screenH) {
    (void)screenH;
    if (mode != Board::LayoutMode::Vertical) {
        return GRID_WIDE;
    }
    const int16_t usableW = static_cast<int16_t>(screenW - railCellW(screenW, screenH) - TILE_GAP);
    const uint8_t n = (usableW - TILE_GAP * 4) / 3 >= MIN_DENSE_TILE_W ? 3 : 2;
    return Grid{n, n};
}

int16_t railCellW(int16_t screenW, int16_t screenH) {
    return LetterRail::columnWidth(screenW < screenH ? screenW : screenH);
}

Rect railArea(Board::LayoutMode mode, int16_t screenW, int16_t screenH, int16_t railW) {
    const bool tall = mode == Board::LayoutMode::Vertical;
    const int16_t top = static_cast<int16_t>((tall ? LAUNCHER_HEADER_H_TALL : LAUNCHER_HEADER_H_WIDE) + TILE_GAP);
    const int16_t bottom = static_cast<int16_t>(screenH - FOOTER_H - TILE_GAP);
    return Rect{static_cast<int16_t>(screenW - TILE_GAP - railW), top, railW,
                static_cast<int16_t>(bottom - top)};
}

int16_t railWidth(Board::LayoutMode mode, int16_t screenW, int16_t screenH, uint8_t letters) {
    if (letters == 0) return 0;
    const Rect area = railArea(mode, screenW, screenH, 0);
    const uint8_t cols = LetterRail::Geometry::colsFor(area.h, letters);
    return static_cast<int16_t>(cols * railCellW(screenW, screenH));
}

uint8_t pageSize(Board::LayoutMode mode, int16_t screenW, int16_t screenH) {
    const Grid g = grid(mode, screenW, screenH);
    return static_cast<uint8_t>(g.cols * g.rows);
}

uint8_t tileFillIndex(uint8_t slot, const Grid& g) {
    if (g.cols % 3 != 0) {
        return static_cast<uint8_t>(slot % 3);
    }
    return static_cast<uint8_t>((slot % g.cols + slot / g.cols) % 3);
}

}  // namespace LauncherLayout
