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
/* THE LAUNCHER'S HEADER -- one rule, HeaderLayout::layout(), fed with what
 * this console has and with the widths the launcher last measured. The
 * drawing, every press, the d-pad's stops, the tour and the notice's room all
 * read the one answer through header(). */
namespace {
bool tallMode(Board::LayoutMode mode) { return mode == Board::LayoutMode::Vertical; }

int16_t brandRight() { return static_cast<int16_t>(10 + Ui::logoWidth(Ui::Logo::Word)); }
/* Where the name starts: at the edge held upright, and lying down one fixed
 * gap after the mark and the copyright under it, however much room there is
 * beyond. */
constexpr int16_t NAME_AFTER_BRAND = 5;
constexpr int16_t EDGE = 8;
int16_t nameLeft(Board::LayoutMode mode, int16_t copyrightEnd) {
    if (tallMode(mode)) return EDGE;
    const int16_t brand = brandRight() > copyrightEnd ? brandRight() : copyrightEnd;
    return static_cast<int16_t>(brand + NAME_AFTER_BRAND);
}

bool cardShown() {
#if GUME_CARD_GAMES
    return WasmFiles::takesCards();
#else
    return false;
#endif
}

HeaderMeasures s_measures;
bool s_measured = false;

Rect rectOf(const HeaderLayout::Box& b) { return Rect{b.x, b.y, b.w, b.h}; }
}   // namespace

namespace {
LettersShownQuery s_lettersShown = nullptr;
}

void setLettersShownQuery(LettersShownQuery query) { s_lettersShown = query; }
bool lettersShown() { return s_lettersShown == nullptr || s_lettersShown(); }

void setHeaderMeasures(const HeaderMeasures& m) {
    s_measures = m;
    s_measured = true;
}

HeaderLayout::Facts headerFacts(Board::LayoutMode mode, int16_t screenW) {
    using namespace HeaderLayout;
    Facts f;
    f.w = screenW;
    f.tall = tallMode(mode);
    HeaderMeasures m = s_measures;
    if (!s_measured) m.batteryW = Board::batterySensed() ? BATTERY_MOST : 0;
    uint16_t signs = signBit(Wifi) | signBit(Lock) | signBit(Check);
    if (m.idW > 0) signs |= signBit(Bluetooth);
    if (cardShown()) signs |= signBit(Card);
    if (Ui::settingsShown()) signs |= signBit(Gear);
    if (!lettersShown()) signs |= signBit(Search);
    if (PhoneLink::offered()) signs |= signBit(Phone);
    if (DevicePose::available()) signs |= signBit(Rotate);
    if (Board::hasSound()) signs |= signBit(Speaker);
    f.signs = signs;
    f.timeW = m.timeW;
    f.batteryW = m.batteryW;
    f.leftEnd = f.tall ? 0 : brandRight();
    f.nameX = nameLeft(mode, m.copyrightEnd);
    f.nameTextW = m.nameTextW;
    f.nameCaptionW = m.nameCaptionW;
    f.idW = m.idW;
    return f;
}

const HeaderLayout::Layout& header(Board::LayoutMode mode, int16_t screenW) {
    /* Asked many times a frame; worked out again only when what it is told
     * changed. */
    static HeaderLayout::Facts last;
    static HeaderLayout::Layout answer;
    static bool have = false;
    const HeaderLayout::Facts f = headerFacts(mode, screenW);
    if (!have || !(f == last)) {
        last = f;
        answer = HeaderLayout::layout(f);
        have = true;
    }
    return answer;
}

Rect signRect(Board::LayoutMode mode, int16_t screenW, HeaderLayout::Sign s) {
    return rectOf(header(mode, screenW).sign[s]);
}
Rect signSlot(Board::LayoutMode mode, int16_t screenW, HeaderLayout::Sign s) {
    return rectOf(HeaderLayout::slot(header(mode, screenW).sign[s]));
}

int16_t tellCy(Board::LayoutMode mode) { return tallMode(mode) ? HeaderLayout::TALL_UPPER : HeaderLayout::WIDE_UPPER; }
int16_t pressCy(Board::LayoutMode mode) { return tallMode(mode) ? HeaderLayout::TALL_LOWER : HeaderLayout::WIDE_LOWER; }

Rect gearRect(Board::LayoutMode mode, int16_t screenW) { return signSlot(mode, screenW, HeaderLayout::Gear); }
Rect rotateRect(Board::LayoutMode mode, int16_t screenW) { return signSlot(mode, screenW, HeaderLayout::Rotate); }
Rect phoneRect(Board::LayoutMode mode, int16_t screenW) { return signSlot(mode, screenW, HeaderLayout::Phone); }
Rect speakerRect(Board::LayoutMode mode, int16_t screenW) { return signSlot(mode, screenW, HeaderLayout::Speaker); }
Rect lockRect(Board::LayoutMode mode, int16_t screenW) { return signSlot(mode, screenW, HeaderLayout::Lock); }
Rect searchRect(Board::LayoutMode mode, int16_t screenW) { return signSlot(mode, screenW, HeaderLayout::Search); }

/* A press is the control whose area it is in: the areas meet half way between
 * neighbours and rows, so no press is lost between two and none goes to the
 * further one. The name's button is its own box, with the slop every button
 * has, short of the line. */
Press pressAt(Board::LayoutMode mode, int16_t screenW, const Rect& name, int16_t x, int16_t y) {
    const HeaderLayout::Layout& L = header(mode, screenW);
    if (y < 0 || y >= L.bottom || x < 0 || x >= screenW) return Press::None;
    if (name.w > 0 && x < L.lineX && name.contains(x, y, TOUCH_HIT_SLOP)) return Press::Name;
    using HeaderLayout::Sign;
    struct Kind { Sign s; Press p; };
    static const Kind KINDS[] = {{HeaderLayout::Lock, Press::Lock},     {HeaderLayout::Speaker, Press::Speaker},
                                 {HeaderLayout::Phone, Press::Phone},   {HeaderLayout::Rotate, Press::Rotate},
                                 {HeaderLayout::Gear, Press::Gear},     {HeaderLayout::Search, Press::Search}};
    for (const Kind& k : KINDS) {
        const HeaderLayout::Box& b = L.press[k.s];
        if (!b.empty() && b.contains(x, y)) return k.p;
    }
    return Press::None;
}

/* Where the notice may stand: up to the line. */
int16_t groupLeft(Board::LayoutMode mode, int16_t screenW) { return header(mode, screenW).lineX; }

Rect profileRect(Board::LayoutMode mode, int16_t screenW) { return rectOf(header(mode, screenW).name); }

NameButton nameButton(Board::LayoutMode mode, int16_t screenW, int16_t textW, int16_t captionW) {
    HeaderLayout::Facts f = headerFacts(mode, screenW);
    f.nameTextW = textW;
    f.nameCaptionW = captionW;
    const HeaderLayout::Layout L = HeaderLayout::layout(f);
    return NameButton{rectOf(L.name), L.caption ? Ui::Type::Caption : Ui::Type::Text, L.textX, L.textW};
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
    /* Beside the rail where the letters are shown; the whole width where not. */
    const int16_t usableW = lettersShown()
        ? static_cast<int16_t>(screenW - railCellW(screenW, screenH) - TILE_GAP)
        : screenW;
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
    if (letters == 0 || !lettersShown()) return 0;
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
