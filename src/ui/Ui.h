// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>
#include "BoardConfig.h"
#include "ui/Renderer.h"
#include "ui/Type.h"

struct Rect {
    int16_t x = 0;
    int16_t y = 0;
    int16_t w = 0;
    int16_t h = 0;

    bool contains(int16_t px, int16_t py, int16_t pad = 0) const {
        return px >= x - pad && px < x + w + pad && py >= y - pad && py < y + h + pad;
    }
};

enum class Align {
    Left,
    Center
};

class Board;

namespace Ui {
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b);

/* Lighten or darken an RGB565 colour by a percentage (100 = unchanged).
 * Integer maths only -- used for the button bevels, so it runs per-draw. */
uint16_t shade(uint16_t color, uint8_t percent);
uint16_t bg();
uint16_t surface();
uint16_t panel();
uint16_t text();
uint16_t muted();
uint16_t outline();
uint16_t success();
uint16_t error();
uint16_t warning();
/* The fill of a primary action -- Settings' Network button, Wi-Fi's Scan and
 * JOIN. Pair it with onFill(accent()) for the label rather than assuming
 * white: on the themes whose accent is light, white on it cannot be read. */
uint16_t accent();
void clear(Ui::Renderer& tft);
/* Whether the gear -- the way into Settings -- is drawn and pressable: only
 * while the active player may open Settings (it is admin-only). Ui does not
 * know the app registry, so the runtime registers the question once at boot
 * and every top bar and the launcher header ask it as they draw, which keeps
 * the answer live across a profile switch. Unregistered, the gear shows. */
using SettingsShownQuery = bool (*)();
void setSettingsShownQuery(SettingsShownQuery query);
bool settingsShown();
/* A notice in the top bar, in the title's place (drawTopBar()): the runtime
 * says which, if any, through this query. topBarNoticeRect() is where the
 * last top bar drew it -- where a press on it lands -- and empty when none.
 * topBarDraws() counts top bars drawn, so the runtime can tell a screen that
 * has one from a screen that does not. */
void setTopBarNoticeQuery(const char* (*query)());
Rect topBarNoticeRect();
uint32_t topBarDraws();
/* A notice in a box of its own: the warning amber, the bell, the words on one
 * line or two (font 2 in a box 34px high or more, font 1 below). */
void drawNoticeBox(Renderer& tft, const Rect& r, const char* text);
void drawTopBar(Board& board, const String& title);
/* The top bar's clock alone, for the minute: the new time over the old one,
 * nothing cleared. False when it cannot be done alone -- the time's width
 * changed, or the bar has not been drawn at this size -- and the caller
 * repaints the bar instead. */
bool drawTopBarClock(Board& board);
/* Home, a sign in the middle of `r` (SIGN_H, below). */
void drawHomeIcon(Ui::Renderer& tft, const Rect& r, uint16_t bg);

/* Padlock, drawn to fill `r`. `bg` is whatever is behind it: the keyhole is
 * punched back out in that colour, which is what makes the glyph read as a
 * lock at 18px rather than as a filled blob. Used by the top bar, by the
 * launcher header and at four times the size by the lock screen, so it takes
 * its proportions from the rect rather than from constants. */
void drawLockIcon(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg);
/* The sign of the administrator, in the middle of `r`: a shield with a star
 * taken out in `bg`. Never the padlock, which turns the screen off. */
void drawAdminSign(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg);
/* Change this player: a pencil, in the middle of `r`, its cut point taken out
 * in `bg`. */
void drawEditSign(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg);
/* The gear: a wheel, eight teeth and a bore. `bg` is what is behind it, which
 * the bore is punched back out in. Sized by the rect -- signBox() in a
 * header, larger on the Settings tile. */
void drawGearIcon(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg);

/* THE PRODUCT MARK, centred on (cx, cy) and painted in `colour`.
 *
 * One-bit silhouettes generated from the artwork by tools/gen_logo_mask.py.
 * Only the ink is painted -- the background is left alone -- so a caller that
 * wants the mark in a new colour simply draws it again in the same place,
 * which is what the screen saver does on every paddle hit.
 *
 * THE PRODUCT NAME IS NOT DRAWN AS TEXT ANYWHERE BUT THE LAUNCHER. It is the
 * mark, and a font-4 approximation of it is not; every other screen that used
 * to spell "Braino!" in the UI font now draws `Logo::Word` or
 * `Logo::WordSmall`, which are the real letterforms at the size that text was.
 * The launcher keeps its text because its header is laid out to the pixel
 * around a measured string, and that is a separate change.
 *
 * Sizes are fixed, because the masks are: ask logoWidth()/logoHeight() for the
 * variant you are drawing and lay out around them rather than assuming. */
enum class Logo : uint8_t {
    Badge,       // the whole artwork: brain over wordmark, for the saver
    Word,        // the wordmark alone, at the height a font-4 heading was
    WordSmall,   // the wordmark alone, at the height a font-2 row was
    BadgeMid,    // the whole artwork at two thirds: the lock screen
    Icon,        // the brain alone, beside a header row's wordmark
    IconBig,     // the brain alone, for a page corner
    WordBig,     // the wordmark alone, 32 rows: the player picker on a larger board
};

/* `cx` is where the mark should LOOK centred. That is not the middle of its
 * bitmap: the trade mark sign hangs off the right-hand end, so a mark centred
 * by its image sits visibly left of centre. To place one against a left edge,
 * pass `x + logoCentre(which)`. */
void drawLogo(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour,
              Logo which = Logo::Badge);
/* The same mark `zoom` times its mask's size, its left edge at `x` and its
 * middle row at `cy`: drawn from the artwork where the platform can
 * (ui/PanelArt.h), and from the mask in blocks where it cannot, which is why
 * a screen asks for a zoom only on a panel no board has. */
void drawLogoZoomed(Ui::Renderer& tft, int16_t x, int16_t cy, uint16_t colour, Logo which,
                    float zoom);
int16_t logoWidth(Logo which = Logo::Badge);
int16_t logoHeight(Logo which = Logo::Badge);
int16_t logoCentre(Logo which = Logo::Badge);

/* The copyright line -- the sign, then the holder BRAINO_COPYRIGHT_SHORT
 * names -- in font 1, its top-left at (x, y). Font 1 has no copyright sign,
 * which is why that macro spells it "(C)": the sign is drawn instead, in the
 * platform's typeface where it has one (Renderer::drawLettersArt()) and as a
 * seven-pixel mask on a board, sized as the text beside it. */
int16_t copyrightWidth(Ui::Renderer& tft);
void drawCopyright(Ui::Renderer& tft, int16_t x, int16_t y, uint16_t ink, uint16_t bg);

/* THE HEADER'S SIGNS ARE ONE FAMILY, as in a phone's status bar. This is the
 * whole rule, and ui/HeaderSigns.cpp draws every one of them by it:
 *
 *   - One box. Home, the padlock, the speaker, the phone, the rotation lock,
 *     the gear, the SD card and the sync check are drawn SIGN_H tall and no
 *     wider, all of it: the drawing itself reaches the first row and the
 *     last, so no sign looks bigger than the next. Bluetooth, Wi-Fi and the
 *     battery have shapes of their own and the same height.
 *   - One line: SIGN_LINE pixels. The battery's shell alone has one, for the
 *     digits' sake.
 *   - One ink: the ground's own, inkFor(). A state is a shape -- arcs lit or
 *     not, a tick or an exclamation mark, a full card or an empty one, and
 *     one slash for everything that is off -- and never a colour. The one
 *     colour is the battery's red when it is low, and that is a shape too.
 *
 * They were 13, 15, 18 and 20 rows, in green, amber, red, grey and two inks.
 * 15 is the least at which each still reads at 320x240, and odd, so a sign
 * has a middle column to be even about. test/host/header_signs_test.cpp
 * measures the drawn pixels and fails on a sign that breaks any of it. */
constexpr int16_t SIGN_H = 15;
constexpr int16_t SIGN_LINE = 2;

/* What a finger presses, which is not what is drawn: every control in a
 * header has a slot this size (LauncherLayout), widened by TOUCH_HIT_SLOP,
 * and its sign in the middle of it. The slots stay where they are however
 * small the sign: closer together, a press on the speaker would reach the
 * padlock's slop, which is asked first. */
constexpr int16_t CONTROL_H = 18;
inline Rect signBox(const Rect& slot) {
    return slot.w <= 0 || slot.h <= 0
               ? Rect{0, 0, 0, 0}
               : Rect{static_cast<int16_t>(slot.x + slot.w / 2 - SIGN_H / 2),
                      static_cast<int16_t>(slot.y + slot.h / 2 - SIGN_H / 2), SIGN_H, SIGN_H};
}

/* Small badge shown beside the clock: a disc with a tick when the time came
 * from NTP, an open ring with an exclamation mark while it is still the
 * free-running build-time estimate. (cx, cy) is its centre. */
void drawSyncBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, bool synced, uint16_t bg);

/* Wi-Fi state beside the clock: an arc lit for each step of signal, and all
 * of it unlit under the slash when there is no network. Centred on (cx, cy). */
void drawWifiBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t bg);

/* Battery beside Wi-Fi: a battery shell holding the percentage as numerals,
 * over a bordered two-pixel level gauge along its inside bottom. That is all
 * it says -- except where the platform is *told* a charger is connected
 * (Board::batteryCharger(), a handheld's or a tablet's power-supply driver):
 * then `charging` puts a small bolt beside the digits, in the same ink, inside
 * the same width (at 100, where the two do not fit, the digits alone). An ESP32 board is never told, so it never
 * shows one: a verdict inferred from the cell voltage was shown as a fact
 * once, and a guess shown as a fact is worse than a plain percentage.
 *
 * It is in the header's one ink, and red -- shell, digits and gauge -- at or
 * below Board::BATTERY_LOW_PERCENT and never otherwise: that is what makes
 * "charge me" visible across the room, and it only works while it is rare.
 * Red is not enough on every theme's bar, or for every eye, so a low battery
 * also has an exclamation mark beside its number in place of the gauge.
 *
 * The badge is one width at every level -- the width "100" needs -- with the
 * digits centred, so it never resizes as the number changes. Lay out from
 * batteryBadgeWidth() anyway: it is 0 on a board with no battery sense or no
 * usable reading. `cx` is the centre of the whole badge, terminal nub
 * included. */
void drawBatteryBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, int8_t percent, uint16_t bg,
                      bool charging = false);

/** Width the badge will occupy at this percentage. Lay headers out from the right. */
int16_t batteryBadgeWidth(Ui::Renderer& tft, int8_t percent);

/* BLE beacon indicator: the Bluetooth rune, drawn only while the radio is
 * actually advertising. There is no "off" variant on purpose -- an icon that is
 * always present but sometimes greyed makes "is it transmitting?" a question of
 * shade, and that is the one question this icon exists to answer at a glance.
 * Its upright stands on (cx, cy), SIGN_H tall and ten columns wide. */
void drawBleBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t bg);

/* The magnifier: a ring and its handle down to the right, in the sign box
 * `r` (SIGN_H square). The launcher shows it while the letters are off. */
void drawSearchSign(Ui::Renderer& tft, const Rect& r, uint16_t bg);

/* THIS CONSOLE'S TAG: the Bluetooth sign and, beside it in small letters, the
 * four characters other consoles see this one as. From `x`, centred on `cy`,
 * on the launcher header's ground, which is the one place it stands. It is
 * there to be read out, not pressed, so there is no box round it. */
void drawConsoleTag(Ui::Renderer& tft, int16_t x, int16_t cy, const char* tag);
int16_t consoleTagWidth(Ui::Renderer& tft, const char* tag);

/* Sound, as a CONTROL rather than an indicator: one tap mutes or unmutes the
 * console from wherever the player is, which before this meant leaving the
 * game, opening Settings, finding the Sound tab and being the admin.
 *
 * It always shows the state it is in -- waves when sound is on, a slash when
 * it is muted -- because a toggle that looks the same either way makes the
 * question "is it muted?" answerable only by making a noise, which is the one
 * thing you cannot do in the room where somebody muted it. A sign in the
 * middle of its slot `r`, as the two below are. */
void drawSpeakerIcon(Ui::Renderer& tft, const Rect& r, bool muted, uint16_t bg);
/* A phone, upright: the control beside the speaker where phones can join
 * (hal/PhoneLink.h). An empty rect draws nothing. */
void drawPhoneIcon(Ui::Renderer& tft, const Rect& r, uint16_t bg);
/* The rotation lock: two arrows chasing round a ring while the screen turns
 * with the device, and the muted speaker's slash through them while it is
 * held still (Board::autoRotate() off). Only where hal/DevicePose.h has a
 * sensor; an empty rect draws nothing. */
void drawRotateIcon(Ui::Renderer& tft, const Rect& r, bool locked, uint16_t bg);

/* A notice as a transient strip, along the bottom edge of the panel, for a
 * screen with no top bar that names no place of its own. There is none today:
 * the notice is a box (drawNoticeBox()) in the top bar, where the title was,
 * or where Game::noticeRect() says. Either way it is up for a few seconds
 * and then taken away, so it is genuinely removed rather than accumulating
 * into a list nobody clears.
 *
 * It is at the bottom because the top is the header. Painted over the top bar
 * it hid Home, the padlock, the clock and the battery for as long as it was
 * up, on every screen. Down here it is over part of the screen instead, which
 * is why a press on it puts it away (BrainoApp::dismissNotice).
 *
 * notificationRect() is where it is drawn, where that press lands, and what
 * the runtime keeps every other painter out of while it is up: one rectangle,
 * so the three cannot disagree. Full width, in the panel's own pixels, in
 * whichever rotation is in force. */
constexpr int16_t NOTIFICATION_HEIGHT = 26;
inline Rect notificationRect(int16_t screenW, int16_t screenH) {
    return Rect{0, static_cast<int16_t>(screenH - NOTIFICATION_HEIGHT), screenW,
                NOTIFICATION_HEIGHT};
}
void drawNotification(Ui::Renderer& tft, const char* text);

/** True when the station interface is associated. */
bool wifiUp();
/* Web-style slider: rounded track, filled portion, round handle.
 * `pct` and the returned value are both in [minPct, maxPct] -- the full travel
 * maps to that range, so the value can never fall outside it.
 *
 * `maxPct` exists because a setting can have a ceiling as well as a floor, and
 * the two must be expressed the same way. Volume is capped at
 * `Board::AUDIO_VOLUME_MAX` for a handheld held near a young player's ears; the
 * honest way to show that is a slider whose travel ends at 80 and a readout
 * that says 80, not a full-width slider relabelled so that 80 reads as 100.
 * A control that lies about its range is worse than one with a shorter range. */
void drawSlider(Ui::Renderer& tft, const Rect& r, uint8_t pct, uint8_t minPct,
                uint8_t maxPct = 100);

/* A level set by a minus at the left end of `row` and a plus at its right
 * end, with drawSlider()'s bar between them showing it (issue 185, the
 * owner's decision of 24 December 2026): the brightness and the volume, in
 * Settings and in the first-time setup. The bar takes no touch and is no
 * stop for a selector; the two buttons are each a fill and an outline of
 * one rectangle, so the d-pad stops on them. A press is one step
 * (LevelSlide.h, Board::stepVolume()). */
constexpr int16_t LEVEL_BUTTON_W = 40;
constexpr int16_t LEVEL_BUTTON_GAP = 8;
Rect levelLess(const Rect& row);
Rect levelMore(const Rect& row);
Rect levelBar(const Rect& row);
/* The two buttons, and the bar between them. `live` false draws all three
 * as a control that does nothing now (muted, or not the administrator's). */
void drawLevel(Ui::Renderer& tft, const Rect& row, uint8_t pct, uint8_t minPct,
               uint8_t maxPct, bool live);
/* One of them, `more` the plus: a button whose sign is two strokes, not a
 * letter -- a "-" of the Text size in a 40 by 30 box read as a speck on the
 * 2.8-inch panel. LEVEL_SIGN_LEN long and LEVEL_SIGN_LINE thick, centred,
 * in the UI's own pixels like the header's signs (SIGN_H), so a platform
 * that scales the UI scales them with it. The button still says "-" or "+",
 * in its own fill, where the d-pad's selector, the walk and the phones read
 * a control's name; that leaves no pixel. Settings and the setup both draw
 * it here. */
constexpr int16_t LEVEL_SIGN_LEN = 13;    // odd, so the plus has a middle
constexpr int16_t LEVEL_SIGN_LINE = 3;
void drawLevelButton(Ui::Renderer& tft, const Rect& r, bool more, uint16_t fill, uint16_t ink);

/* Browser-style tab. The selected one is filled with `page` -- the colour of
 * whatever lies under the strip, the ground unless the caller says otherwise
 * -- carries a bar of the accent, and is left open at the foot so that it
 * joins that page; the others stand lower, in the panel colour. Rounded on
 * top where the theme's buttons are rounded, square where they are square.
 * Draw the tabs first, then call drawTabBaseline(), and start the page one
 * row below the baseline. */
void drawTab(Ui::Renderer& tft, const Rect& r, const String& label, bool active,
             uint16_t page = bg());
void drawTabBaseline(Ui::Renderer& tft, int16_t y, int16_t x0, int16_t x1,
                     const Rect& activeTab);

/* A CHIP: a small label over a value in one box, with a triangle at the right
 * that says a tap changes it. Chess and Go offer their level, colour, rules
 * and board this way.
 *
 * It is a helper because each lobby drew its own, the same way, and the same
 * way was wrong: a 16-row value placed 12 rows down a 26-row box, with its
 * background filled, so the cell ran two rows out of the bottom of the box
 * and painted the surface colour through the outline. The value is placed up
 * from the box's foot here, both lines are drawn without a background -- the
 * box has just been filled, so there is nothing for a text cell to clear --
 * and a value too long for the box is shortened rather than run under the
 * triangle. CHIP_H is the least height that holds both lines clear of the
 * outline; lay a chip out at least that tall. */
constexpr int16_t CHIP_H = 30;
void drawChip(Ui::Renderer& tft, const Rect& r, const char* label, const char* value);

/* Prev/Next style button that visibly disables. Several screens greyed only
 * the fill and left the label at full strength, so a dead button still looked
 * live; routing them all through here keeps that consistent. */
void drawPagerButton(Ui::Renderer& tft, const Rect& r, const String& label, bool enabled);

void drawButton(Ui::Renderer& tft, const Rect& r, const String& label, uint16_t fill, uint16_t outline, uint16_t text, bool pressed = false, uint8_t font = 2);
/** A button's label alone, by drawButton()'s own rule, in part of a button
 *  whose other part has a mark: `fill` is what it stands on. */
void drawButtonLabel(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t fill, uint16_t text, uint8_t font = 2);
/* Truncate `text` to fit `maxW` at `font`, ending in '.' when it was cut.
 * Header and row values both need this; System Info had its own copy. */
String fitted(Ui::Renderer& tft, const String& text, int16_t maxW, uint8_t font);
/* The same into the caller's buffer, which allocates nothing. */
void fitInto(Ui::Renderer& tft, const char* text, char* out, size_t size, int16_t maxW,
             uint8_t font);
/* And without the mark, for where it would read as part of the words. None
 * of the three cuts a character in half. */
void shortenInto(Ui::Renderer& tft, const char* text, char* out, size_t size, int16_t maxW,
                 uint8_t font);

void drawLabel(Ui::Renderer& tft, const Rect& r, const String& text, uint16_t color, uint8_t font = 2, Align align = Align::Left);
int16_t drawWrappedText(Ui::Renderer& tft, const String& text, const Rect& r, uint16_t color, uint8_t font = 2, Align align = Align::Left);

/* Break `text` into lines that each fit `maxW` at `font`, WITHOUT ALLOCATING.
 *
 * `drawWrappedText` above does the same job and does it with `String` --
 * a concatenation per word and a reallocation per line. That is fine where it
 * is used (a Backgammon message changes when the game says something), and it
 * is the wrong shape for a quiz, which rewrites its question every few
 * seconds for as long as a young player keeps playing. The memory rule in the root
 * CLAUDE.md is about exactly that: not a leak, but many small allocations of
 * differing sizes made and freed over and over until no large block is left.
 * So this one writes into the caller's fixed buffers and touches no heap.
 *
 * Returns the number of lines the text NEEDS, which may be more than
 * `maxLines` -- only the first `maxLines` are written. That is what lets a
 * caller say "wrap at font 2, and if it did not fit in three lines, wrap it
 * again at font 1" rather than discovering the overflow on the panel.
 *
 * A single word wider than `maxW` is placed anyway and will overrun: there is
 * nothing better to do with it, and the caller chose the font. */
constexpr uint8_t WRAP_LINE_MAX = 52;
uint8_t wrapLines(Ui::Renderer& tft, const char* text, int16_t maxW, uint8_t font,
                  char (*lines)[WRAP_LINE_MAX], uint8_t maxLines);
/* A paragraph, left-aligned at x, its first line at y and the rest `step`
 * apart -- further in a language whose letters are taller than the step
 * (Lang::lineHeight()). A line ends where the text has a '\n' and wherever
 * one is wider than maxW, so English can be broken where it reads best and a
 * translation, which has its own idea of that, is simply written without.
 * Draws in the colours already set, and returns where the next line would
 * start. Allocates nothing. */
int16_t drawLines(Ui::Renderer& tft, const char* text, int16_t x, int16_t y, int16_t maxW,
                  int16_t step, uint8_t font = 1);
/* How many lines drawLines() would draw `text` in, drawing nothing: what a
 * screen that lays itself out measures before it decides where a paragraph
 * goes, or whether it goes on this page at all. */
uint8_t countLines(Ui::Renderer& tft, const char* text, int16_t maxW, uint8_t font = 1);
/* Smooth semicircular hop from x1 to x2, peaking `height` above baseY.
 * Plotted as short chords around a half ellipse -- drawing two straight lines
 * to a midpoint (as the number line game did) renders a triangle, not an arc. */
void drawHopArc(Ui::Renderer& tft, int16_t x1, int16_t x2, int16_t baseY,
                int16_t height, uint16_t color, bool arrowAtEnd = true);

void drawTriangleShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint16_t color, bool filled);
void drawStarShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint16_t color, bool filled);

/*
 * map-n-flag image blitting.
 *
 * The library's images are 4-bit indexed and live in flash. These helpers
 * decode one row at a time into a small stack buffer and push it, so drawing a
 * flag costs ~200 bytes of scratch rather than a framebuffer.
 *
 * `img` is an mnf_img_t*, taken as void* so Ui.h does not have to pull in
 * map_n_flag.h for every translation unit. Passing nullptr is a no-op, which
 * means callers can hand over mnf_flag()/mnf_map() results unchecked.
 */

/** Draw at native size with the top-left corner at (x, y). */
void drawCountryImage(Ui::Renderer& tft, const void* img, int16_t x, int16_t y, uint16_t bgColor);

/** Draw centred inside `r`, at native size. Returns false if img was null. */
bool drawCountryImageCentred(Ui::Renderer& tft, const void* img, const Rect& r, uint16_t bgColor);

/**
 * Draw centred inside `r` using only the image's alpha, painted in `inkColor`.
 * Map outlines store a 16-step alpha ramp, so this recolours them at draw time.
 */
bool drawCountryImageTinted(Ui::Renderer& tft, const void* img, const Rect& r,
                            uint16_t bgColor, uint16_t inkColor);

/** Integer-scaled draw (2x, 3x...) centred in `r`, nearest-neighbour. */
bool drawCountryImageScaled(Ui::Renderer& tft, const void* img, const Rect& r,
                            uint16_t bgColor, uint8_t scale);

/** drawCountryImageScaled() for an alpha-ramp image, painted in `inkColor`
 *  the way drawCountryImageTinted() paints one at native size. */
bool drawCountryImageTintedScaled(Ui::Renderer& tft, const void* img, const Rect& r,
                                  uint16_t bgColor, uint16_t inkColor, uint8_t scale);

/* The display themes.
 *
 * Order is storage: the value is persisted as a uint8_t and Board::ThemeMode
 * mirrors it one for one, so entries may be APPENDED but never reordered or
 * removed -- a device that has been switched to Paper and then downgraded must
 * not come back up in a different theme. Count is the cycle length and must
 * stay last.
 *
 * Dark and Light are the originals. The rest were chosen for a 2.8-inch panel
 * behind a resistive overlay, read by a young player, not ported from editor palettes:
 * the overlay diffuses and slightly greys everything, and RGB565 gives 5-6-5
 * bits, so the low-contrast pairings those themes are admired for turn to mud
 * here. See PALETTES in Ui.cpp. */
enum class Theme : uint8_t {
    Dark = 0,
    Light = 1,
    Midnight = 2,
    Dusk = 3,
    Paper = 4,
    HighContrast = 5,
    /* Three period looks. Named for what they evoke rather than for the
     * products they evoke: the Windows 98 and System 7 desktops and the Game
     * Boy screen are Microsoft's, Apple's and Nintendo's trade dress, and
     * NOTICE.md keeps this project on the right side of that line. Anyone who
     * recognises them will recognise them. */
    Classic = 6,        // System 7: grey desktop, white paper, black hairlines
    Silver = 7,         // Windows 98: teal ground, silver panels, navy bar
    Pocket = 8,         // the original handheld: four shades of green
    /* Four colour themes, two dark and two light, added together. */
    Ocean = 9,          // deep teal-navy
    Forest = 10,        // moss and bark
    Sunset = 11,        // peach and coral under a plum bar
    Candy = 12,         // lavender and pastels
    /* Ten more, five dark and five light; see PALETTES for each. */
    Aurora = 13,
    Mocha = 14,
    Rose = 15,
    Slate = 16,
    Arctic = 17,
    Plum = 18,
    Mint = 19,
    Ember = 20,
    Sand = 21,
    Neon = 22,
    /* For players who see colour differently -- deuteranopia, protanopia and
     * tritanopia. Its status colours and tiles differ in lightness as well as
     * hue, measured through all three by tools/check_contrast.py. */
    ColourSafe = 23,
    /* Dusk over a tropical coast: violet, hot pink, sunset tiles. */
    Coast = 24,
    Count = 25,
};

/* drawButton() paints a drop shadow offset from the button rect by this much,
 * at the SAME width and height -- so it protrudes past the rect's right and
 * bottom edges. Anything erasing a button has to cover the rect plus this, and
 * these exist so that erase can be derived rather than typed. Getting it wrong
 * leaves an L-shaped sliver of shadow behind, which is what the launcher did
 * on a short last page. */
constexpr int16_t BUTTON_SHADOW_DX = 2;
constexpr int16_t BUTTON_SHADOW_DY = 3;

/** Text and glyphs drawn on the top bar. A palette role, not a constant. */
uint16_t barText();
/* The top bar's own fill, for anything drawn over it that must stand out. */
uint16_t bar();

/* THE INK THAT CAN BE READ ON `fill`: black or white, whichever contrasts
 * more. Use it wherever text or a glyph goes on a colour the THEME chose --
 * a launcher tile, the success badge -- rather than picking one and hoping.
 *
 * The launcher's tile labels were a fixed white over a palette fill, which is
 * how Classic came to draw white on a light grey tile at 1.3:1 and Pocket
 * white on pale green at 2.6:1. Neither is readable, and neither was visible
 * in a mock-up of the Dark theme.
 *
 * `onFillSoft` is the same decision, backed off towards the fill, for the
 * second line of a tile -- the subtitle that used to be a fixed near-white. It
 * stays the readable side of the fill, so it dims without vanishing. */
uint16_t onFill(uint16_t fill);
uint16_t onFillSoft(uint16_t fill);
/* THE THEME'S OWN INK FOR `ground`: its text colour where that reads there,
 * its bar text where that does, and black or white only when neither can.
 * Use it for a glyph or a label on a ground the theme owns -- a header, a
 * coloured key -- so that Pocket stays four greens. onFill() is still right
 * for a launcher tile, whose label is nobody's. */
uint16_t inkFor(uint16_t ground);
/* WORDS IN A COLOUR THAT MEANS SOMETHING -- "Correct" in green, "Waiting" in
 * amber -- on `ground`: the colour itself where it can be read there, else the
 * nearest shade towards inkFor() that can. success(), error() and warning()
 * are chosen to be SEEN on the theme's grounds, not read on every one, so no
 * text takes one bare: tools/check_contrast.py refuses it. drawLabel(),
 * drawWrappedText() and RowList already ask. */
uint16_t readOn(uint16_t colour, uint16_t ground);
/* The same for a MARK, which has to be found rather than read: 3:1. */
uint16_t seenOn(uint16_t colour, uint16_t ground);
/* The unlit part of a sign on `ground` (SIGN_H): its ink, most of the way back. */
uint16_t signUnlit(uint16_t ground);
/* `pct` of the way from `from` towards `to`, per channel. */
uint16_t mix(uint16_t from, uint16_t to, uint8_t pct);
/* THE FILL OF A KEY THAT MEANS SOMETHING: OK, Add, Sync on one side, DEL and
 * Remove on the other. The theme's panel taken most of the way to its own
 * green or red, so the key belongs to the palette it is drawn in. These were
 * rgb(45,154,96) and rgb(150,60,60) typed into six screens with the theme's
 * text colour on top -- dark type on a dark red on every light theme, and a
 * red and a green key on a theme made of four greens. Label them with
 * inkFor() of the fill. */
uint16_t goFill();
uint16_t stopFill();
/* A tick, in two strokes two pixels thick, about (cx, cy): seven wide. The
 * sync badge's, and a ticked box's -- which was the letter "v". */
void drawTick(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour);
/* The three launcher tile fills, cycled by slot. They are palette entries
 * because a theme built from four shades of green cannot survive three bright
 * RGB tiles on its first screen. */
uint16_t tileFill(uint8_t index);
/* Corner radius for buttons and tiles. 6 everywhere except the period themes,
 * which are square -- a rounded Windows 98 button is not a Windows 98 button. */
uint8_t cornerRadius();

void setTheme(Theme t);
Theme currentTheme();
/** Display name for the Settings label. Never null. */
const char* themeName(Theme t);
/** themeName() in the current language. "Light" is also what a lamp gives. */
const char* themeWord(Theme t);
/** The four positions a panel can be read in, named once. Settings puts this
 *  on its control and System Info on its row, so the two cannot disagree
 *  about what the third one is called. Never null. */
const char* orientationName(bool portrait, bool flipped);
}
