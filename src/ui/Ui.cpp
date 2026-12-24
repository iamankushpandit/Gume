// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Ui.h"
#include "hal/Clock.h"
#include "hal/Board.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/LauncherLayout.h"
#include "ui/FocusRecorder.h"
#include "ui/GreyRenderer.h"
#include "ui/LogoMask.h"
#include "AppVersion.h"
#include <string.h>
#include "ui/TftRenderer.h"
#include <WiFi.h>
#include "map_n_flag.h"
#include <cstdio>

namespace {

/* Status colours used to be theme-independent brights. On the light theme's
 * white background a pale yellow warning was almost invisible and the green
 * washed out, so each has a darker light-theme counterpart. */
constexpr uint16_t DARK_SUCCESS  = 0x37F0;   // bright green on dark
constexpr uint16_t DARK_ERROR    = 0xF9EA;
constexpr uint16_t DARK_WARNING  = 0xFFE6;   // pale yellow on dark
/* Deep enough to be READ on a light theme's panel, not only seen on its
 * ground: it is the words under a solved maze and Expansions' "Plays
 * here". 0x04A0 was 2.5:1 on Paper's panel; this is 4.65. */
constexpr uint16_t LIGHT_SUCCESS = 0x0320;   // deep green on white
constexpr uint16_t LIGHT_ERROR   = 0xC0C3;   // deep red on white
constexpr uint16_t LIGHT_WARNING = 0xBB40;   // amber on white

/* The palettes, one row per Ui::Theme, in enum order.
 *
 * A table rather than the chain of ternaries this used to be. That chain read
 * `dark ? DARK_X : LIGHT_X` ten times, which is fine for two themes and
 * silently wrong for six -- every theme that was not Light would have come out
 * Dark, and nothing would have complained.
 *
 * Roles, and what they have to keep meaning in every row:
 *   BG       the ground the screen is cleared to
 *   BAR      the top bar. Deliberately dark on the light themes too: it
 *            carries white glyphs and the badges are drawn for it.
 *   SURFACE  a card or panel laid on the ground
 *   PANEL    a control sitting on a surface
 *   TEXT     primary text. Must be legible against BG *and* SURFACE.
 *   MUTED    secondary text. This is the pairing that fails first -- About and
 *            System Info draw most of their body text muted-on-surface, so a
 *            palette that looks fine in a mock-up dies here on real glass.
 *   OUTLINE  hairlines and borders
 *   SUCCESS/ERROR/WARNING  green/red/amber. These must stay semantically
 *            obvious in every row: a red that reads brown on a warm ground
 *            makes a wrong answer ambiguous, which matters more than taste.
 *
 * Do not judge these in tools/gen_screens.py. PIL renders every palette
 * cleanly and cannot show you the overlay diffusing a marginal pairing.
 *
 * AND DO NOT JUDGE THEM BY EYE ALONE EITHER. `tools/check_contrast.py`
 * measures every pairing this table can produce, against the WCAG floors, and
 * it found sixty-five failures the first time it was run on colours that had
 * all been chosen by looking at them: greyed text at 1.2:1 on Silver's
 * desktop, Classic's green tick at 1.1:1 on its grey one, and a Pocket warning
 * colour that was the background colour exactly. Run it after touching a row.
 *
 * The check is a floor and not a design: passing it does not make a palette
 * good, it only means nothing in it is unreadable. */
struct Palette {
    uint16_t bg, bar, barText, surface, panel, text, muted, outline;
    uint16_t success, error, warning;
    /* ACCENT: the fill of a primary action -- Settings' Network button, Wi-Fi's
     * Scan and JOIN. It is a role because it was three copies of
     * `Ui::rgb(36, 132, 204)` typed into two screens, which is a blue that
     * belongs to the Dark theme and was drawn on all nine: a flat web blue on
     * Pocket's four greens, on Paper's cream and on Classic's System 7 grey.
     * Same lesson as barText and the tile fills -- when a theme cannot be
     * done, look for the colour that is a constant and should be a role. */
    uint16_t accent;
    uint16_t tile[3];   // launcher tile fills, cycled by slot
    uint8_t radius;     // button/tile corner radius; 0 is square
};

/* The tile fills every pre-existing theme uses, unchanged from when they were
 * written inline in the launcher. Listed once so a new theme opts out
 * deliberately rather than by forgetting. */
#define TILES_RGB {0x24BD, 0x2CD3, 0xDAAA}

constexpr Palette PALETTES[static_cast<uint8_t>(Ui::Theme::Count)] = {
    // Dark -- the original.
    {0x0843, 0x10A6, 0xFFFF, 0x18E8, 0x212B, 0xF7BE, 0xA534, 0x52AA,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x1C7B, TILES_RGB, 6},
    // Light -- the original. Dark bar, because the bar text was white.
    {0xFFFF, 0x10A6, 0xFFFF, 0xEF7D, 0xDEFB, 0x2124, 0x630C, 0xA514,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0x1C7B, TILES_RGB, 6},
    // Midnight -- deep indigo; saturated tiles sit better on navy than black.
    {0x10A3, 0x1906, 0xFFFF, 0x1926, 0x3230, 0xE77E, 0xB5DB, 0x3A2C,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x3B1C, TILES_RGB, 6},
    // Dusk -- warm charcoal, amber type, almost no blue anywhere.
    {0x18C2, 0x2103, 0xF719, 0x2923, 0x41A4, 0xF719, 0xB4CF, 0x5A67,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0xA2E3, TILES_RGB, 6},
    /* Paper -- cream and brown. Now that bar text is a role, the bar can be
     * the warm brown it always wanted instead of the shared dark one. */
    {0xF77C, 0x3985, 0xF77C, 0xEF3A, 0xDE56, 0x3984, 0x6246, 0xC5B3,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0x3985, TILES_RGB, 6},
    // High Contrast -- accessibility. MUTED is nearly white on purpose.
    {0x0000, 0x0000, 0xFFFF, 0x0000, 0x2104, 0xFFFF, 0xE71C, 0xFFFF,
     0x07E0, 0xF800, 0xFFE0, 0x07FF, TILES_RGB, 6},
    /* Classic -- System 7. Mid-grey desktop, white paper, black hairlines and
     * black type, and a white bar with black glyphs, which is the whole reason
     * barText had to stop being a constant. Square. The drop shadow
     * drawButton already paints is period-correct by accident. */
    {0x8C51, 0xFFFF, 0x0000, 0xFFFF, 0xE71C, 0x0000, 0x2124, 0x0000,
     0x0240, 0x7861, 0x61A0, 0x0010,
     {0xCE59, 0xE71C, 0xA534}, 0},
    /* Silver -- Windows 98. Teal desktop, silver face, navy bar with white
     * type. Square, and the bevel drawButton already draws is exactly the
     * period's raised-button idiom. */
    /* MUTED IS BLACK HERE, the same as text, and that is the theme
     * answering a question rather than a mistake. Secondary text has to be
     * readable on the teal desktop as well as on the silver face, and on that
     * teal nothing lighter than black reaches 4.5:1 -- the grey it used to be
     * measured 1.2. So this theme separates primary from secondary by size
     * and position instead of by shade, and keeps both readable. */
    {0x0410, 0x0010, 0xFFFF, 0xC618, 0xC618, 0x0000, 0x0000, 0x9CB3,
     0x01A0, 0x5861, 0x4120, 0x0010,
     {0x0010, 0x03EB, 0x8000}, 0},
    /* Pocket -- the original handheld's four greens, and nothing else.
     *
     * The status trio cannot be green, red and amber here; there is no hue to
     * spend. They separate by lightness instead, which is what games on that
     * hardware did. The console does not rely on colour for right and wrong in
     * any case: beepOk()/beepError() pulse the RGB LED and play distinct cues,
     * and the LED is deliberately not gated by Mute -- so the feedback still
     * arrives through two other channels. The tiles have to be palette entries
     * for this theme to work at all; three bright RGB rectangles on green is
     * the first thing anyone would see.
     *
     * Success is words on a control as well as a mark, so it has to be
     * read on the panel at 4.5:1 -- and on the second-lightest green that
     * leaves no room above the text green. So right is a deep green just
     * lighter than the text, and wrong is a near-black green below it:
     * the two stay 1.66:1 apart by lightness, where they were 1.70 when
     * right was a mid green that could not be read on a control. */
    {0x9DE1, 0x09C1, 0x9DE1, 0x8D61, 0x8D61, 0x09C1, 0x21E4, 0x3306,
     0x1202, 0x0080, 0x4AC0, 0x09C1,
     {0x8D61, 0x3306, 0x09C1}, 0},
    /* Ocean -- deep teal-navy, sea-blue controls, a teal accent. A dark
     * theme that is not grey: the one a player asked for by colour. */
    {0x00E5, 0x00A4, 0xFFFF, 0x0968, 0x120B, 0xEFBF, 0x963A, 0x43B1,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x04B7,
     {0x0374, 0x046F, 0xDB2A}, 6},
    /* Forest -- moss and bark: dark greens, a leaf-green accent, warm tiles. */
    {0x10E2, 0x08A1, 0xEF9B, 0x1963, 0x2A05, 0xEF9C, 0xA5F3, 0x536A,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x64A7,
     {0x3BA8, 0x9365, 0x3BD1}, 6},
    /* Sunset -- a light theme in peach and coral under a plum bar. Rounder
     * corners than the rest, because nothing about it is formal. */
    {0xFF9C, 0x7127, 0xFFFF, 0xFF3A, 0xF697, 0x38E3, 0x7207, 0xC44E,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0xC246,
     {0xDB49, 0xBA0D, 0xECA6}, 8},
    /* Candy -- lavender ground, violet bar, pastel pink, blue and mint
     * tiles, and the roundest corners of any theme. */
    {0xFFBF, 0x69D1, 0xFFFF, 0xF73F, 0xEEBE, 0x30E8, 0x6A70, 0xBCFA,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0x9258,
     {0xEB54, 0x64BC, 0x7E30}, 10},
    /* Aurora -- night sky with the northern lights: green and violet on near-black. */
    {0x0863, 0x0042, 0xEFFE, 0x10C4, 0x1947, 0xE7DE, 0x9637, 0x3AAD,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x3E92,
     {0x2CAD, 0x7A97, 0x1BD5}, 8},
    /* Mocha -- coffee and cream: dark roast browns, a caramel accent. */
    {0x20C2, 0x1881, 0xF75A, 0x3103, 0x4185, 0xF75B, 0xC552, 0x6AA8,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0xC408,
     {0x9307, 0x7A27, 0x436C}, 6},
    /* Rose -- a light theme of blush and rose under a deep wine bar. */
    {0xFFBE, 0x68E7, 0xFFFF, 0xFF3D, 0xF6BB, 0x40C5, 0x7A0A, 0xCCB5,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0xC1CD,
     {0xDAAF, 0xA294, 0xE40D}, 8},
    /* Slate -- cool blue-greys, quiet and even, with a steel-blue accent. */
    {0x1904, 0x10C3, 0xE77E, 0x2966, 0x3A09, 0xEF7E, 0xA597, 0x5B2E,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x649A,
     {0x4374, 0x53CF, 0x92CB}, 6},
    /* Arctic -- ice and snow: white and pale blue under a deep navy bar. */
    {0xF7DF, 0x118B, 0xFFFF, 0xE79F, 0xD71E, 0x1148, 0x42EF, 0x95BA,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0x1B77,
     {0x447A, 0x3D15, 0x7BD9}, 8},
    /* Plum -- deep purple, a violet accent, jewel-toned tiles. */
    {0x1885, 0x1063, 0xF75F, 0x28E7, 0x414A, 0xF75F, 0xBD39, 0x626F,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0xB31B,
     {0x8235, 0xA9ED, 0x42D5}, 8},
    /* Mint -- a fresh light theme: mint and sage, a deep teal bar. */
    {0xF7FF, 0x12A9, 0xFFFF, 0xE7BD, 0xCF5B, 0x11C6, 0x3B2B, 0x8DF5,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0x146E,
     {0x2D10, 0x5CB9, 0xD40B}, 8},
    /* Ember -- charcoal and glowing coals: orange and red on near-black. */
    {0x1081, 0x0841, 0xFF5A, 0x20C2, 0x3923, 0xFF7C, 0xCD52, 0x6247,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0xEB65,
     {0xCA85, 0xA986, 0x9365}, 6},
    /* Sand -- a light desert theme: sand and terracotta, a dusk-blue bar. */
    {0xFFBC, 0x422C, 0xFFFF, 0xF75A, 0xEED7, 0x3983, 0x6AA7, 0xAC8C,
     LIGHT_SUCCESS, LIGHT_ERROR, LIGHT_WARNING, 0xBB26,
     {0xCBC8, 0x5C14, 0x9468}, 6},
    /* Neon -- black with electric cyan and magenta: an arcade at night. */
    {0x0021, 0x0000, 0x7FFF, 0x0863, 0x18E6, 0xF7BF, 0xADBB, 0x5291,
     DARK_SUCCESS, DARK_ERROR, DARK_WARNING, 0x06FE,
     {0xD956, 0x04B9, 0x79FB}, 4},
    /* Colour-safe -- for players who see colour differently: red-green
     * (deuteranopia, protanopia) or blue-yellow (tritanopia).
     *
     * Built from the Okabe-Ito set rather than chosen by eye, and every
     * colour that carries a meaning differs in LIGHTNESS as well as hue,
     * because lightness is what survives all three. A right answer is a
     * bright bluish green and a wrong one a darker vermillion: the pair a
     * player must never confuse, and tools/check_contrast.py holds them 1.5x
     * apart in luminance in normal vision and through a simulation of each
     * of the three (Machado et al. 2009). The warning is a pale yellow, the
     * accent a cornflower blue, and the tiles a dark blue, a mid reddish
     * purple and a light orange -- three steps of lightness, so the launcher
     * reads as three kinds of tile in every view. A dark ground because the
     * ladder runs upward from it: protanopia darkens the vermillion, and on a
     * dark ground that only moves it further from the green.
     *
     * The wrong answer's vermillion reads as WORDS on the panel as it is
     * (4.5:1), so readOn() never lightens it towards the green: when it had
     * to, right and wrong came out 1.29:1 apart for a deuteranope. The five
     * colours are balanced on that and on the 1.2 between the green and the
     * yellow, so move one and run the check.
     *
     * "Green is correct" in a quiz's own words stays true here -- the right
     * answer is still a green, just one a red-green player can tell apart. */
    {0x1083, 0x0041, 0xFFFF, 0x1905, 0x2968, 0xF79E, 0xB5B8, 0x634F,
     0x2F34, 0xF342, 0xFF8A, 0x7DDF,
     {0x0396, 0xCBD4, 0xF5A5}, 6},
    /* Coast -- dusk over a tropical coast: a violet sky going dark, a hot
     * pink accent, warm white type, and launcher tiles in the three colours
     * of a sunset over the sea -- orange, magenta, turquoise. Right answers
     * are sea-glass turquoise and wrong ones coral, so neither is the pink
     * the accent already uses. Its own palette, made for this console: no
     * name, mark or picture of anything it calls to mind. */
    {0x1866, 0x0823, 0xFF7B, 0x28AA, 0x410D, 0xFF9C, 0xF599, 0x7212,
     0x4758, 0xFAEB, 0xFE2A, 0xFA12,
     {0xEB05, 0xC8EF, 0x0CB4}, 6},
};

/* The live palette, copied out of PALETTES by setTheme(). The accessors below
 * read these rather than indexing the table on every call: Ui::text() and
 * friends are on the path of essentially every draw in the firmware, and a
 * bounds-checked table lookup per glyph is not what that budget is for. */
uint16_t COLOR_BG       = PALETTES[0].bg;
uint16_t COLOR_BAR_TEXT = PALETTES[0].barText;
uint16_t COLOR_TILE[3]  = {PALETTES[0].tile[0], PALETTES[0].tile[1], PALETTES[0].tile[2]};
uint8_t  COLOR_RADIUS   = PALETTES[0].radius;
uint16_t COLOR_BAR     = PALETTES[0].bar;
uint16_t COLOR_SURFACE = PALETTES[0].surface;
uint16_t COLOR_PANEL   = PALETTES[0].panel;
uint16_t COLOR_TEXT    = PALETTES[0].text;
uint16_t COLOR_MUTED   = PALETTES[0].muted;
uint16_t COLOR_OUTLINE = PALETTES[0].outline;
uint16_t COLOR_SUCCESS = PALETTES[0].success;
uint16_t COLOR_ERROR   = PALETTES[0].error;
uint16_t COLOR_WARNING = PALETTES[0].warning;
uint16_t COLOR_ACCENT  = PALETTES[0].accent;
}

/* The two theme enums are cast into each other rather than mapped, so they
 * have to agree. If you add a theme, add it to both and add a line here; the
 * build is then what tells you, rather than a device coming up the wrong
 * colour. */
static_assert(static_cast<uint8_t>(Ui::Theme::Dark) == static_cast<uint8_t>(Board::ThemeMode::Dark), "theme enums disagree: Dark");
static_assert(static_cast<uint8_t>(Ui::Theme::Light) == static_cast<uint8_t>(Board::ThemeMode::Light), "theme enums disagree: Light");
static_assert(static_cast<uint8_t>(Ui::Theme::Midnight) == static_cast<uint8_t>(Board::ThemeMode::Midnight), "theme enums disagree: Midnight");
static_assert(static_cast<uint8_t>(Ui::Theme::Dusk) == static_cast<uint8_t>(Board::ThemeMode::Dusk), "theme enums disagree: Dusk");
static_assert(static_cast<uint8_t>(Ui::Theme::Paper) == static_cast<uint8_t>(Board::ThemeMode::Paper), "theme enums disagree: Paper");
static_assert(static_cast<uint8_t>(Ui::Theme::HighContrast) == static_cast<uint8_t>(Board::ThemeMode::HighContrast), "theme enums disagree: HighContrast");
static_assert(static_cast<uint8_t>(Ui::Theme::Classic) == static_cast<uint8_t>(Board::ThemeMode::Classic), "theme enums disagree: Classic");
static_assert(static_cast<uint8_t>(Ui::Theme::Silver) == static_cast<uint8_t>(Board::ThemeMode::Silver), "theme enums disagree: Silver");
static_assert(static_cast<uint8_t>(Ui::Theme::Pocket) == static_cast<uint8_t>(Board::ThemeMode::Pocket), "theme enums disagree: Pocket");
static_assert(static_cast<uint8_t>(Ui::Theme::Ocean) == static_cast<uint8_t>(Board::ThemeMode::Ocean), "theme enums disagree: Ocean");
static_assert(static_cast<uint8_t>(Ui::Theme::Forest) == static_cast<uint8_t>(Board::ThemeMode::Forest), "theme enums disagree: Forest");
static_assert(static_cast<uint8_t>(Ui::Theme::Sunset) == static_cast<uint8_t>(Board::ThemeMode::Sunset), "theme enums disagree: Sunset");
static_assert(static_cast<uint8_t>(Ui::Theme::Candy) == static_cast<uint8_t>(Board::ThemeMode::Candy), "theme enums disagree: Candy");
static_assert(static_cast<uint8_t>(Ui::Theme::Aurora) == static_cast<uint8_t>(Board::ThemeMode::Aurora), "theme enums disagree: Aurora");
static_assert(static_cast<uint8_t>(Ui::Theme::Mocha) == static_cast<uint8_t>(Board::ThemeMode::Mocha), "theme enums disagree: Mocha");
static_assert(static_cast<uint8_t>(Ui::Theme::Rose) == static_cast<uint8_t>(Board::ThemeMode::Rose), "theme enums disagree: Rose");
static_assert(static_cast<uint8_t>(Ui::Theme::Slate) == static_cast<uint8_t>(Board::ThemeMode::Slate), "theme enums disagree: Slate");
static_assert(static_cast<uint8_t>(Ui::Theme::Arctic) == static_cast<uint8_t>(Board::ThemeMode::Arctic), "theme enums disagree: Arctic");
static_assert(static_cast<uint8_t>(Ui::Theme::Plum) == static_cast<uint8_t>(Board::ThemeMode::Plum), "theme enums disagree: Plum");
static_assert(static_cast<uint8_t>(Ui::Theme::Mint) == static_cast<uint8_t>(Board::ThemeMode::Mint), "theme enums disagree: Mint");
static_assert(static_cast<uint8_t>(Ui::Theme::Ember) == static_cast<uint8_t>(Board::ThemeMode::Ember), "theme enums disagree: Ember");
static_assert(static_cast<uint8_t>(Ui::Theme::Sand) == static_cast<uint8_t>(Board::ThemeMode::Sand), "theme enums disagree: Sand");
static_assert(static_cast<uint8_t>(Ui::Theme::Neon) == static_cast<uint8_t>(Board::ThemeMode::Neon), "theme enums disagree: Neon");
static_assert(static_cast<uint8_t>(Ui::Theme::ColourSafe) == static_cast<uint8_t>(Board::ThemeMode::ColourSafe), "theme enums disagree: ColourSafe");
static_assert(static_cast<uint8_t>(Ui::Theme::Coast) == static_cast<uint8_t>(Board::ThemeMode::Coast), "theme enums disagree: Coast");
static_assert(static_cast<uint8_t>(Ui::Theme::Count) == static_cast<uint8_t>(Board::ThemeMode::Count), "theme enums disagree: Count");

namespace Ui {

static Theme s_theme = Theme::Dark;

void setTheme(Theme t) {
    /* Clamp rather than trust. The value arrives from NVS, and a device that
     * was on a theme a later build removed -- or a downgrade -- must land
     * somewhere legible rather than indexing off the end of the table. */
    if (static_cast<uint8_t>(t) >= static_cast<uint8_t>(Theme::Count)) {
        t = Theme::Dark;
    }
    s_theme = t;
    const Palette& p = PALETTES[static_cast<uint8_t>(t)];
    COLOR_BG      = p.bg;
    COLOR_BAR     = p.bar;
    COLOR_SURFACE = p.surface;
    COLOR_PANEL   = p.panel;
    COLOR_TEXT    = p.text;
    COLOR_MUTED   = p.muted;
    COLOR_OUTLINE = p.outline;
    COLOR_SUCCESS = p.success;
    COLOR_ERROR   = p.error;
    COLOR_WARNING = p.warning;
    COLOR_BAR_TEXT = p.barText;
    /* The accent was missing from this list from the day it became a role, so
     * every theme drew Dark's: the primary buttons, the sliders, the scroll
     * bars and the launcher's lit letters were one web blue on all nine --
     * the exact thing the role was created to end. tools/gen_screens.py reads
     * the table itself, so the mock-ups showed each theme's own accent and
     * nothing looked wrong until the panel's own frame was photographed. */
    COLOR_ACCENT  = p.accent;
    COLOR_TILE[0] = p.tile[0];
    COLOR_TILE[1] = p.tile[1];
    COLOR_TILE[2] = p.tile[2];
    COLOR_RADIUS  = p.radius;
}

uint16_t bar() {
    return COLOR_BAR;
}

uint16_t barText() {
    return COLOR_BAR_TEXT;
}

uint16_t tileFill(uint8_t index) {
    return COLOR_TILE[index % 3];
}

uint8_t cornerRadius() {
    return COLOR_RADIUS;
}

const char* themeName(Theme t) {
    switch (t) {
        case Theme::Dark:         return Lang::key("Dark");
        case Theme::Light:        return Lang::key("Light");
        case Theme::Midnight:     return Lang::key("Midnight");
        case Theme::Dusk:         return Lang::key("Dusk");
        case Theme::Paper:        return Lang::key("Paper");
        case Theme::HighContrast: return Lang::key("Contrast");
        case Theme::Classic:      return Lang::key("Classic");
        case Theme::Silver:       return Lang::key("Silver");
        case Theme::Pocket:       return Lang::key("Pocket");
        case Theme::Ocean:        return Lang::key("Ocean");
        case Theme::Forest:       return Lang::key("Forest");
        case Theme::Sunset:       return Lang::key("Sunset");
        case Theme::Candy:        return Lang::key("Candy");
        case Theme::Aurora:        return Lang::key("Aurora");
        case Theme::Mocha:         return Lang::key("Mocha");
        case Theme::Rose:          return Lang::key("Rose");
        case Theme::Slate:         return Lang::key("Slate");
        case Theme::Arctic:        return Lang::key("Arctic");
        case Theme::Plum:          return Lang::key("Plum");
        case Theme::Mint:          return Lang::key("Mint");
        case Theme::Ember:         return Lang::key("Ember");
        case Theme::Sand:          return Lang::key("Sand");
        case Theme::Neon:          return Lang::key("Neon");
        case Theme::ColourSafe:    return Lang::key("Colour-safe");
        case Theme::Coast:         return Lang::key("Coast");
        case Theme::Count:        break;
    }
    return Lang::key("Dark");
}

/* "180" rather than "flipped" or "upside down": it is the same word for both
 * shapes, it says how far rather than passing judgement on a case that holds
 * the board that way round, and the longest of these still has to fit a
 * 144px Settings cell at font 2 between two chevrons -- which it does, at
 * 115px of the 132 the button leaves for a label. Measure a new wording
 * against that before changing one. */
const char* orientationName(bool portrait, bool flipped) {
    if (flipped) {
        return portrait ? Lang::key("Portrait 180") : Lang::key("Landscape 180");
    }
    return portrait ? Lang::key("Portrait") : Lang::key("Landscape");
}

Theme currentTheme() {
    return s_theme;
}

uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

uint16_t bg() {
    return COLOR_BG;
}

uint16_t surface() {
    return COLOR_SURFACE;
}

uint16_t panel() {
    return COLOR_PANEL;
}

uint16_t text() {
    return COLOR_TEXT;
}

uint16_t muted() {
    return COLOR_MUTED;
}

uint16_t outline() {
    return COLOR_OUTLINE;
}

uint16_t success() {
    return COLOR_SUCCESS;
}

uint16_t error() {
    return COLOR_ERROR;
}

uint16_t warning() {
    return COLOR_WARNING;
}

uint16_t accent() {
    return COLOR_ACCENT;
}

uint16_t shade(uint16_t color, uint8_t percent) {
    /* A grey stays one: worked out a channel at a time, a dimmed tile's bevel
     * came out a shade green (GreyRenderer.h). */
    if (Grey::isGrey(color)) {
        const int level = (color & 0x1F) * percent / 100;
        return Grey::at(level > 31 ? 31 : level);
    }
    uint16_t r = (color >> 11) & 0x1F;
    uint16_t g = (color >> 5) & 0x3F;
    uint16_t b = color & 0x1F;
    r = static_cast<uint16_t>((r * percent) / 100);
    g = static_cast<uint16_t>((g * percent) / 100);
    b = static_cast<uint16_t>((b * percent) / 100);
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

void clear(Ui::Renderer& tft) {
    tft.fillScreen(COLOR_BG);
}

/* Proportional to the rect since the top-bar slot narrowed to 32px to make
 * room for the lock: the roof, the body and the door were all fixed insets off
 * a 42px slot, and at 32px the door was as wide as the house. */
/* THE HOUSE TAKES THE BAR'S OWN INK, not white.
 *
 * It was TFT_WHITE, which is right on every dark bar and invisible on
 * Classic's white one -- the Home button was simply not there, on the one
 * theme built around a white title bar. The doorway is still punched in the
 * bar's colour, because that is what makes it read as a doorway. */
void drawHomeIcon(Ui::Renderer& tft, const Rect& r) {
    const int16_t cx = r.x + r.w / 2;
    const int16_t inset = max<int16_t>(3, static_cast<int16_t>(r.w / 6));
    const int16_t roofY = r.y + 6;
    tft.fillTriangle(cx, roofY, static_cast<int16_t>(r.x + inset), r.y + 16,
                     static_cast<int16_t>(r.x + r.w - inset), r.y + 16, COLOR_BAR_TEXT);
    const int16_t bodyW = max<int16_t>(8, static_cast<int16_t>(r.w - 2 * inset - 6));
    tft.fillRoundRect(static_cast<int16_t>(cx - bodyW / 2), r.y + 15, bodyW,
                      static_cast<int16_t>(r.h - 20), 2, COLOR_BAR_TEXT);
    const int16_t doorW = max<int16_t>(4, static_cast<int16_t>(bodyW / 3));
    tft.fillRect(static_cast<int16_t>(cx - doorW / 2),
                 static_cast<int16_t>(r.y + r.h - 12), doorW, 7, COLOR_BAR);
}

void drawLockIcon(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg) {
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t bodyW = max<int16_t>(8, static_cast<int16_t>(r.w - r.w / 4));
    const int16_t bodyH = max<int16_t>(7, static_cast<int16_t>(r.h * 5 / 11));
    const int16_t bodyX = static_cast<int16_t>(cx - bodyW / 2);
    const int16_t bodyY = static_cast<int16_t>(r.y + r.h - bodyH - r.h / 10);
    const int16_t shackleW = max<int16_t>(6, static_cast<int16_t>(bodyW - bodyW / 3));
    const int16_t shackleH = static_cast<int16_t>(bodyY - r.y + bodyH / 2);
    const int16_t shackleX = static_cast<int16_t>(cx - shackleW / 2);
    const int16_t stroke = max<int16_t>(1, static_cast<int16_t>(r.w / 12));

    /* The shackle is the top half of a rounded rect; the body is painted over
     * its lower half afterwards, which is what turns a ring into a hoop. */
    for (int16_t i = 0; i < stroke; ++i) {
        tft.drawRoundRect(static_cast<int16_t>(shackleX + i),
                          static_cast<int16_t>(r.y + i),
                          static_cast<int16_t>(shackleW - 2 * i),
                          static_cast<int16_t>(shackleH - 2 * i),
                          max<int16_t>(2, static_cast<int16_t>(shackleW / 2 - i)),
                          color);
    }
    tft.fillRoundRect(bodyX, bodyY, bodyW, bodyH,
                      max<int16_t>(2, static_cast<int16_t>(bodyW / 6)), color);

    const int16_t keyR = max<int16_t>(1, static_cast<int16_t>(bodyW / 8));
    const int16_t keyCy = static_cast<int16_t>(bodyY + bodyH / 2 - keyR / 2);
    tft.fillCircle(cx, keyCy, keyR, bg);
    tft.fillRect(static_cast<int16_t>(cx - max<int16_t>(1, keyR / 2)), keyCy,
                 max<int16_t>(1, keyR), static_cast<int16_t>(bodyH / 3), bg);
}

/* Black or white, whichever can be read on `fill`.
 *
 * The threshold is the standard one: a relative luminance above 0.179 takes
 * black ink, below it takes white, which is the point where the two contrast
 * ratios cross. Channels are linearised first -- comparing raw 5- and 6-bit
 * values instead gets the mid-tones wrong, and mid-tones are exactly what the
 * launcher tiles are.
 *
 * Not on a per-pixel path: this is called once per label, not once per glyph,
 * so the arithmetic is affordable and the alternative -- a second palette
 * entry per tile -- would have to be maintained by hand for every theme. */
float relLuminance(uint16_t colour) {
    auto linear = [](float c) {
        return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
    };
    const float r = linear(((colour >> 11) & 0x1F) / 31.0f);
    const float g = linear(((colour >> 5) & 0x3F) / 63.0f);
    const float b = linear((colour & 0x1F) / 31.0f);
    return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}

/** The WCAG contrast ratio between two colours: 1.0 is identical, 21 is
 * black on white. */
float contrast(uint16_t a, uint16_t b) {
    const float la = relLuminance(a);
    const float lb = relLuminance(b);
    const float hi = la > lb ? la : lb;
    const float lo = la > lb ? lb : la;
    return (hi + 0.05f) / (lo + 0.05f);
}

uint16_t onFill(uint16_t fill) {
    return relLuminance(fill) > 0.179f ? TFT_BLACK : TFT_WHITE;
}

/* THE THEME'S OWN INK FOR `ground`, where it has one that can be read there.
 *
 * onFill() answers black or white, which is right for a tile whose fill is
 * the theme's but whose label is nobody's. A glyph in a header is different:
 * the theme already chose an ink for its ground and another for its bar, and
 * Pocket's four greens do not include white. So this prefers the palette's
 * text colours and only falls back to black or white when neither can be
 * read on `ground`. */
uint16_t inkFor(uint16_t ground) {
    if (contrast(COLOR_TEXT, ground) >= 4.5f) return COLOR_TEXT;
    if (contrast(COLOR_BAR_TEXT, ground) >= 4.5f) return COLOR_BAR_TEXT;
    return onFill(ground);
}

/* `colour`, if it can be SEEN on `ground`; otherwise the ink that can.
 *
 * The status colours are chosen against a theme's surfaces. A bar is another
 * ground: the light themes keep a dark bar, and on Classic, Silver and Pocket
 * the green that reads on paper is a dark green on a dark bar -- the sync
 * tick, the Wi-Fi fan and its slash were all drawn there and none could be
 * seen. 3:1 is the floor for a graphic that has to be found, not read. */
uint16_t seenOn(uint16_t colour, uint16_t ground) {
    return contrast(colour, ground) >= 3.0f ? colour : inkFor(ground);
}

/* `colour` as WORDS on `ground`. seenOn() is for a mark that has to be found;
 * a word has to be read, and "Waiting" in Paper's amber on its own panel was
 * 2.6:1. A colour that reads is returned as it is; one that does not is taken
 * towards the ink that does, a quarter at a time, so it keeps as much of its
 * hue as can be read. */
uint16_t readOn(uint16_t colour, uint16_t ground) {
    if (contrast(colour, ground) >= 4.5f) return colour;
    const uint16_t ink = inkFor(ground);
    for (uint8_t pct = 25; pct < 100; pct = static_cast<uint8_t>(pct + 25)) {
        const uint16_t c = mix(colour, ink, pct);
        if (contrast(c, ground) >= 4.5f) return c;
    }
    return ink;
}

/* `pct` of the way from `from` towards `to`, per channel. */
uint16_t mix(uint16_t from, uint16_t to, uint8_t pct) {
    const int16_t fr = (from >> 11) & 0x1F, fg = (from >> 5) & 0x3F, fb = from & 0x1F;
    const int16_t tr = (to >> 11) & 0x1F, tg = (to >> 5) & 0x3F, tb = to & 0x1F;
    const uint16_t r = static_cast<uint16_t>(fr + (tr - fr) * pct / 100);
    const uint16_t g = static_cast<uint16_t>(fg + (tg - fg) * pct / 100);
    const uint16_t b = static_cast<uint16_t>(fb + (tb - fb) * pct / 100);
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

uint16_t goFill() {
    return mix(COLOR_PANEL, COLOR_SUCCESS, 60);
}

uint16_t stopFill() {
    return mix(COLOR_PANEL, COLOR_ERROR, 60);
}

void drawTick(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour) {
    tft.drawLine(cx - 3, cy,     cx - 1, cy + 2, colour);
    tft.drawLine(cx - 3, cy + 1, cx - 1, cy + 3, colour);
    tft.drawLine(cx - 1, cy + 2, cx + 3, cy - 2, colour);
    tft.drawLine(cx - 1, cy + 3, cx + 3, cy - 1, colour);
}

/* How far onFillSoft() travels from the fill towards the ink. Checked by
 * tools/check_contrast.py against every tile of every theme. */
constexpr int16_t SOFT_MIX = 88;

uint16_t onFillSoft(uint16_t fill) {
    /* 78% of the way from the fill towards the readable ink: enough to read as
     * a second line rather than a heading, and still far enough from the fill
     * to stay above the body-text ratio on every palette -- 78 was not: it
     * left Silver's subtitle at 3.7:1 on its green tile, which is the same
     * class of failure as the fixed white it replaced, just smaller. Mixed per
     * channel in 565, which is exact here because the ink is black or white. */
    const uint16_t ink = onFill(fill);
    const int16_t fr = (fill >> 11) & 0x1F, fg = (fill >> 5) & 0x3F, fb = fill & 0x1F;
    const int16_t ir = (ink >> 11) & 0x1F, ig = (ink >> 5) & 0x3F, ib = ink & 0x1F;
    const uint16_t r = static_cast<uint16_t>(fr + (ir - fr) * SOFT_MIX / 100);
    const uint16_t g = static_cast<uint16_t>(fg + (ig - fg) * SOFT_MIX / 100);
    const uint16_t b = static_cast<uint16_t>(fb + (ib - fb) * SOFT_MIX / 100);
    const uint16_t soft = static_cast<uint16_t>((r << 11) | (g << 5) | b);
    /* On a mid-tone fill there is not enough room to soften at all: Silver's
     * green tile tops out at 5.1:1 against white, so the softened ink lands at
     * 4.3 and the second line becomes the unreadable thing the first one used
     * to be. Where that happens the subtitle keeps the full ink and gives up
     * the tonal step -- it is a nicety, and being read is not. */
    return contrast(soft, fill) >= 4.5f ? soft : ink;
}

/* The product mark, blitted from its one-bit mask.
 *
 * RUNS, NOT PIXELS: each row is emitted as horizontal spans, so the mark costs
 * a few hundred line calls rather than 6,480 pixel calls. The screen saver
 * repaints it whenever the rally colour changes, which is every paddle hit, so
 * this sits on a path that runs while nobody is watching a frame budget but
 * the panel is: a pixel-at-a-time blit is visible as the mark wiping in.
 *
 * Only the ink is painted. Nothing is erased first, which is what lets a
 * colour change be an overdraw of exactly the same shape. */
namespace {
/* Which table, how wide, how tall, and how many bytes a row takes. One place
 * that knows the three variants apart; everything below is size-agnostic. */
struct LogoArt {
    const uint8_t* bits;
    int16_t width, height, stride;
    /* Where the mark LOOKS centred, which is not width/2: the trade mark sign
     * hangs off the right, so centring the bitmap put the brain and the name
     * visibly left of centre on the lock screen and the saver. Generated
     * alongside the bits. */
    int16_t centre;
};

LogoArt logoArt(Logo which) {
    switch (which) {
        case Logo::Word:
            return {&LogoMask::WORD_BITS[0][0], LogoMask::WORD_WIDTH,
                    LogoMask::WORD_HEIGHT, LogoMask::WORD_BYTES_PER_ROW,
                    LogoMask::WORD_CENTRE};
        case Logo::WordSmall:
            return {&LogoMask::WORD_SMALL_BITS[0][0], LogoMask::WORD_SMALL_WIDTH,
                    LogoMask::WORD_SMALL_HEIGHT, LogoMask::WORD_SMALL_BYTES_PER_ROW,
                    LogoMask::WORD_SMALL_CENTRE};
        case Logo::BadgeMid:
            return {&LogoMask::BADGE_MID_BITS[0][0], LogoMask::BADGE_MID_WIDTH,
                    LogoMask::BADGE_MID_HEIGHT, LogoMask::BADGE_MID_BYTES_PER_ROW,
                    LogoMask::BADGE_MID_CENTRE};
        case Logo::Icon:
            return {&LogoMask::ICON_BITS[0][0], LogoMask::ICON_WIDTH,
                    LogoMask::ICON_HEIGHT, LogoMask::ICON_BYTES_PER_ROW,
                    LogoMask::ICON_CENTRE};
        case Logo::IconBig:
            return {&LogoMask::ICON_BIG_BITS[0][0], LogoMask::ICON_BIG_WIDTH,
                    LogoMask::ICON_BIG_HEIGHT, LogoMask::ICON_BIG_BYTES_PER_ROW,
                    LogoMask::ICON_BIG_CENTRE};
        case Logo::Badge:
        default:
            return {&LogoMask::BADGE_BITS[0][0], LogoMask::BADGE_WIDTH,
                    LogoMask::BADGE_HEIGHT, LogoMask::BADGE_BYTES_PER_ROW,
                    LogoMask::BADGE_CENTRE};
    }
}
}   // namespace

void drawLogo(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour,
              Logo which) {
    const LogoArt art = logoArt(which);
    /* cx is where the mark should LOOK centred, so the bitmap hangs off its
     * optical centre rather than its own middle. A caller placing the mark
     * against a left edge passes x + logoCentre(). */
    const int16_t x0 = static_cast<int16_t>(cx - art.centre);
    const int16_t y0 = static_cast<int16_t>(cy - art.height / 2);
    /* A platform that can draw the mark better than its mask does (PanelArt). */
    if (tft.drawLogoArt(static_cast<uint8_t>(which), x0, y0, 1.0f, art.bits, art.width,
                        art.height, art.stride, colour)) {
        return;
    }
    for (int16_t y = 0; y < art.height; ++y) {
        const uint8_t* row = art.bits + y * art.stride;
        int16_t runStart = -1;
        for (int16_t x = 0; x <= art.width; ++x) {
            const bool on = x < art.width &&
                            ((row[x >> 3] >> (7 - (x & 7))) & 1u) != 0;
            if (on && runStart < 0) {
                runStart = x;
            } else if (!on && runStart >= 0) {
                tft.drawFastHLine(static_cast<int16_t>(x0 + runStart),
                                  static_cast<int16_t>(y0 + y),
                                  static_cast<int16_t>(x - runStart), colour);
                runStart = -1;
            }
        }
    }
}

int16_t logoWidth(Logo which) {
    return logoArt(which).width;
}

int16_t logoHeight(Logo which) {
    return logoArt(which).height;
}

int16_t logoCentre(Logo which) {
    return logoArt(which).centre;
}

namespace {
/* Seven rows, the height of font 1's capitals. tools/gen_screens.py draws
 * the same bits (SPLASH_COPY). */
constexpr int16_t COPY_W = 7, COPY_H = 7, COPY_GAP = 3;
constexpr uint8_t COPY_BITS[COPY_H][1] = {
    {0x38}, {0x44}, {0xBA}, {0xA2}, {0xBA}, {0x44}, {0x38},
};

const char* copyrightHolder() {
    const char* line = BRAINO_COPYRIGHT_SHORT;
    return strncmp(line, "(C) ", 4) == 0 ? line + 4 : line;
}
}   // namespace

int16_t copyrightWidth(Ui::Renderer& tft) {
    return static_cast<int16_t>(COPY_W + COPY_GAP + tft.textWidth(copyrightHolder(), Ui::Type::Caption));
}

void drawCopyright(Ui::Renderer& tft, int16_t x, int16_t y, uint16_t ink, uint16_t bg) {
    if (!tft.drawLettersArt("\xC2\xA9", x, y, COPY_H, ink, true)) {
        tft.drawMask(x, y, &COPY_BITS[0][0], COPY_W, COPY_H, 1, ink);
    }
    /* Leaves the datum top-left, as it draws. */
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(ink, bg);
    tft.drawString(copyrightHolder(), static_cast<int16_t>(x + COPY_W + COPY_GAP), y, Ui::Type::Caption);
}

/* THE GEAR: a wheel, eight teeth and a bore, built from fills.
 *
 * It was eight outlined quadrilaterals round three concentric outlines, placed
 * with float trigonometry and truncated to pixels. Truncation rounds towards
 * the origin of the PANEL, not of the gear, so the teeth on the left and top
 * came out a pixel longer than the ones opposite; and at 18px an outline of a
 * tooth is three or four stray pixels. Read off the device it was a dotted
 * ring -- a cookie, or a film reel -- and it was a different cookie at every
 * size it was drawn at.
 *
 * So: no trigonometry and no outlines. Four teeth on the axes are rectangles,
 * and the four between them are the same tooth turned an eighth of a turn,
 * which on a pixel grid is a diamond. Everything is an integer offset from the
 * centre pixel, mirrored, so the glyph is symmetric by construction; and every
 * part is a filled shape, which is what a platform that smooths shapes
 * (ui/PanelArt.h) can smooth. `bg` is what the bore is punched back out in --
 * the padlock's keyhole is done the same way, for the same reason.
 *
 * Proportions come off the rect: it is 18px in a header and 34px on the
 * Settings tile. */
void drawGearIcon(Ui::Renderer& tft, const Rect& r, uint16_t color, uint16_t bg) {
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t outer = static_cast<int16_t>((min<int16_t>(r.w, r.h) - 1) / 2);   // 18 -> 8
    const int16_t wheel = static_cast<int16_t>(outer * 3 / 4);                      // 6
    const int16_t bore = max<int16_t>(2, static_cast<int16_t>(outer * 3 / 8));      // 3
    const int16_t half = max<int16_t>(1, static_cast<int16_t>((outer + 2) / 6));    // 1: a 3px tooth
    const int16_t wide = static_cast<int16_t>(2 * half + 1);
    const int16_t len = static_cast<int16_t>(outer - wheel + 1);   // one row into the wheel

    tft.fillRect(static_cast<int16_t>(cx - half), static_cast<int16_t>(cy - outer), wide, len, color);
    tft.fillRect(static_cast<int16_t>(cx - half), static_cast<int16_t>(cy + outer - len + 1), wide, len, color);
    tft.fillRect(static_cast<int16_t>(cx - outer), static_cast<int16_t>(cy - half), len, wide, color);
    tft.fillRect(static_cast<int16_t>(cx + outer - len + 1), static_cast<int16_t>(cy - half), len, wide, color);

    /* Halfway up a tooth, along the diagonal: (wheel + outer) / 2 * cos 45. */
    const int16_t d = static_cast<int16_t>(((wheel + outer) * 181 + 256) / 512);
    const int16_t tip = static_cast<int16_t>(half + 1);
    for (int8_t sy = -1; sy <= 1; sy += 2) {
        for (int8_t sx = -1; sx <= 1; sx += 2) {
            const int16_t tx = static_cast<int16_t>(cx + sx * d);
            const int16_t ty = static_cast<int16_t>(cy + sy * d);
            tft.fillTriangle(static_cast<int16_t>(tx - tip), ty, static_cast<int16_t>(tx + tip), ty,
                             tx, static_cast<int16_t>(ty - tip), color);
            tft.fillTriangle(static_cast<int16_t>(tx - tip), ty, static_cast<int16_t>(tx + tip), ty,
                             tx, static_cast<int16_t>(ty + tip), color);
        }
    }

    tft.fillCircle(cx, cy, wheel, color);
    tft.fillCircle(cx, cy, bore, bg);
}

/* The narrowest title worth drawing: about four characters at font 2. Below
 * this the title is not shortened any further -- the clock is dropped and the
 * title takes its room instead. 240px portrait panels land under it; 320px
 * landscape ones are well clear, so nothing about the wide layout changes. */
constexpr int16_t TOP_BAR_MIN_TITLE_W = 44;

/* Where drawTopBar() last put the clock, so the minute can change the time
 * alone (drawTopBarClock()). Stateless otherwise; this is one panel. */
struct TopBarClock {
    int16_t screenW = 0;
    int16_t right = 0;
    int16_t width = -1;
    bool shown = false;
};
static TopBarClock s_topBarClock;

static SettingsShownQuery s_settingsShown = nullptr;

void setSettingsShownQuery(SettingsShownQuery query) { s_settingsShown = query; }

bool settingsShown() { return s_settingsShown == nullptr || s_settingsShown(); }

namespace {
const char* (*s_topBarNoticeQuery)() = nullptr;
uint32_t s_topBarDraws = 0;
Rect s_topBarNoticeRect{0, 0, 0, 0};
}

void drawTopBar(Board& board, const String& english) {
    TftRenderer tft(board.display());
    /* Looked up here, for every screen with a bar: a screen passes its title
     * as its metadata has it, in English, or anything it made up itself --
     * which is in no table and comes back as it is. */
    const char* const title = Lang::tr(english.c_str());
    const int16_t w = static_cast<int16_t>(tft.width());
    tft.fillRect(0, 0, w, TOP_BAR_HEIGHT, COLOR_BAR);
    // Raised edge: highlight along the top, shadow along the bottom seam.
    tft.drawFastHLine(0, 0, w, shade(COLOR_BAR, 145));
    tft.drawFastHLine(0, TOP_BAR_HEIGHT - 1, w, shade(COLOR_BAR, 60));
    drawHomeIcon(tft, LauncherLayout::topBarHomeRect());
    /* Lock beside Home: one tap blanks the panel and the next wake asks for a
     * hold. The 18px it occupies come out of the title, which is why the
     * title's start and its budget below both moved. */
    drawLockIcon(tft, LauncherLayout::topBarLockRect(w), COLOR_BAR_TEXT, COLOR_BAR);
    /* Mute, beside the padlock. The two together are what a parent reaches
     * for without wanting to leave the game -- quiet, or put it down. */
    drawSpeakerIcon(tft, LauncherLayout::topBarSpeakerRect(w),
                    !board.soundEnabled(), COLOR_BAR_TEXT);
    drawPhoneIcon(tft, LauncherLayout::topBarPhoneRect(w), COLOR_BAR_TEXT, COLOR_BAR);
    drawRotateIcon(tft, LauncherLayout::topBarRotateRect(w), !board.autoRotate(), COLOR_BAR_TEXT,
                   COLOR_BAR);
    /* Settings is the admin's. For anyone else there is no gear, and the
     * cluster below closes up to the edge rather than leaving its place empty.
     * Nothing in the cluster is a control, so nothing moves under a finger. */
    const bool gear = settingsShown();
    if (gear) drawGearIcon(tft, LauncherLayout::topBarSettingsRect(w), COLOR_BAR_TEXT, COLOR_BAR);
    tft.setTextColor(COLOR_BAR_TEXT, COLOR_BAR);
    tft.setTextDatum(ML_DATUM);
    /* The right-hand cluster is laid out from the gear leftwards off MEASURED
     * widths: the battery badge is one size, but it is no size at all on a
     * board with no battery sense, and the clock's text varies. */
    const int8_t battPct = board.getBatteryPercent();
    const int16_t battW = Ui::batteryBadgeWidth(tft, battPct);
    /* Derived from the gear rather than stated, so the two cannot drift: the
     * gear shrank to Ui::CONTROL_H and moved right, and every one of those
     * pixels is worth having on a bar this full. */
    const int16_t battRight = gear
        ? static_cast<int16_t>(LauncherLayout::topBarSettingsRect(w).x - 6)
        : static_cast<int16_t>(w - 8);
    const int16_t battCx = static_cast<int16_t>(battRight - battW / 2);
    /* Wi-Fi a badge gap before the battery, or against the edge without one. */
    const int16_t wifiCx = static_cast<int16_t>(battRight - (battW > 0 ? battW + 6 : 0) - 8);
    const int16_t syncCx = static_cast<int16_t>(wifiCx - 8 - 6 - 6);
    const int16_t clockRight = static_cast<int16_t>(syncCx - 6 - 6);

    ++s_topBarDraws;
    /* A NOTICE TAKES THE TITLE'S PLACE, and only the title's: Home, the
     * padlock, the speaker, the gear, Wi-Fi and the battery are all where
     * they always are, and nothing on the screen below is covered. The
     * clock gives way to it as it gives way to a long title. */
    const char* notice = s_topBarNoticeQuery != nullptr ? s_topBarNoticeQuery() : nullptr;
    if (notice != nullptr) {
        const int16_t left = LauncherLayout::topBarTitleLeft(w);
        s_topBarNoticeRect = Rect{left, 3, static_cast<int16_t>(clockRight - left - 2),
                                  static_cast<int16_t>(TOP_BAR_HEIGHT - 6)};
        drawNoticeBox(tft, s_topBarNoticeRect, notice);
        s_topBarClock = TopBarClock{w, clockRight, tft.textWidth(Clock::timeText(), Ui::Type::Text), false};
        tft.setTextColor(COLOR_BAR_TEXT, COLOR_BAR);
        Ui::drawWifiBadge(tft, wifiCx, TOP_BAR_HEIGHT / 2, COLOR_BAR);
        Ui::drawBatteryBadge(tft, battCx, TOP_BAR_HEIGHT / 2, battPct, COLOR_BAR,
                             board.batteryCharger() == 1);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    s_topBarNoticeRect = Rect{0, 0, 0, 0};

    const int16_t statusLeft =
        static_cast<int16_t>(clockRight - tft.textWidth(Clock::timeText(), Ui::Type::Text));
    const int16_t titleLeft = LauncherLayout::topBarTitleLeft(w);

    /* The title is truncated to the gap before the clock, and that gap is the
     * whole of its budget. It used to be floored at 32px -- but on a 240px
     * portrait panel the real gap is about 14px, so the floor won and the
     * title was drawn straight underneath the clock, two strings of text on
     * the same pixels. A floor wider than the space available is not a
     * minimum size, it is an overlap.
     *
     * So when the gap is too small to say anything, the CLOCK gives way
     * instead of the title. That is the right one to drop: the title is the
     * only thing on this bar that says which screen you are looking at, while
     * the time is also on the launcher header and on the Wi-Fi screen, and is
     * never more than one tap away. Both are better than two unreadable
     * things on top of each other. */
    /* The same reasoning goes one step further on a portrait game: "Guess the
     * Flag" fits a 240px bar whole once the clock is gone, and was being cut
     * to "Guess the F" to keep a clock that is on the launcher anyway. So the
     * clock also gives way when that is what lets the title be read whole.
     * A title too long even then keeps the clock and is fitted with the
     * usual mark, rather than losing letters silently. */
    const int16_t titleGap = static_cast<int16_t>(statusLeft - titleLeft - 4);
    const int16_t wideGap = static_cast<int16_t>(clockRight - titleLeft - 4);
    const int16_t titleW = tft.textWidth(title, Ui::Type::Text);
    const bool showClock = titleGap >= TOP_BAR_MIN_TITLE_W &&
                           (titleW <= titleGap || titleW > wideGap);
    const int16_t titleMax = showClock ? titleGap : wideGap;
    char shown[96];
    fitInto(tft, title, shown, sizeof(shown), titleMax, Ui::Type::Text);
    tft.drawString(shown, titleLeft, TOP_BAR_HEIGHT / 2, Ui::Type::Text);
    tft.setTextDatum(MR_DATUM);
    /* Right side: clock and its sync badge kept together (the badge describes
     * the clock), then the wifi badge, then the gear. The sync badge goes with
     * the clock when the clock goes -- a tick or an exclamation mark with
     * nothing to qualify says nothing. */
    s_topBarClock = TopBarClock{w, clockRight, tft.textWidth(Clock::timeText(), Ui::Type::Text), showClock};
    if (showClock) {
        tft.drawString(Clock::timeText(), clockRight, TOP_BAR_HEIGHT / 2, Ui::Type::Text);
        Ui::drawSyncBadge(tft, syncCx, TOP_BAR_HEIGHT / 2, Clock::synced(), COLOR_BAR);
    }
    Ui::drawWifiBadge(tft, wifiCx, TOP_BAR_HEIGHT / 2, COLOR_BAR);
    Ui::drawBatteryBadge(tft, battCx, TOP_BAR_HEIGHT / 2, battPct, COLOR_BAR,
                         board.batteryCharger() == 1);
    tft.setTextDatum(TL_DATUM);
}

namespace {
/* A notice's first line into `first`, cut at the last space that leaves it
 * whole, and where the second begins; nullptr if one line holds the words, or
 * no space does. */
const char* breakNotice(Ui::Renderer& tft, const char* text, char* first, size_t cap, int16_t tw,
                        uint8_t font) {
    LangText::copy(first, cap, text);
    if (tft.textWidth(first, font) <= tw) return nullptr;
    for (size_t i = strlen(first); i-- > 1;) {
        if (first[i] != ' ') continue;
        first[i] = '\0';
        if (tft.textWidth(first, font) <= tw) return text + i + 1;
        first[i] = ' ';
    }
    return nullptr;
}
}   // namespace

/* A notice drawn into a box of its own -- a screen's place for one
 * (ui/NoticePlace.h) or the top bar's title slot: the strip's amber and its bell, the
 * words on up to two lines, the second cut with a dot if even two cannot
 * hold them. It paints its whole box, so it needs no erase. */
void drawNoticeBox(Ui::Renderer& tft, const Rect& r, const char* text) {
    const uint16_t fill = warning();
    /* The ink follows the fill: warning() is a light amber on most themes and
     * dark on Classic, Silver and Pocket, where black words could not be read. */
    const uint16_t ink = onFill(fill);
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, fill);
    const int16_t bx = static_cast<int16_t>(r.x + 12);
    const int16_t by = static_cast<int16_t>(r.y + r.h / 2);
    int16_t tx = static_cast<int16_t>(r.x + 24);
    int16_t tw = static_cast<int16_t>(r.w - 30);
    /* Font 2 in the header's two rows; font 1 in the pager row, which is one
     * button high and holds two lines of it. */
    const uint8_t font = r.h >= 34 ? 2 : 1;
    const int16_t half = font == 2 ? 8 : 5;
    tft.setTextColor(ink, fill);
    tft.setTextDatum(ML_DATUM);
    char first[64];
    const char* rest = breakNotice(tft, text, first, sizeof(first), tw, font);
    if (tft.textWidth(rest != nullptr ? rest : first, font) > tw) {
        /* The words before the bell: two lines beside it cannot hold them, so
         * it is left out and they have its room. */
        tx = static_cast<int16_t>(r.x + 5);
        tw = static_cast<int16_t>(r.w - 9);
        rest = breakNotice(tft, text, first, sizeof(first), tw, font);
    } else {
        tft.fillCircle(bx, static_cast<int16_t>(by - 1), 5, ink);
        tft.fillRect(static_cast<int16_t>(bx - 6), static_cast<int16_t>(by + 2), 13, 2, ink);
        tft.fillRect(static_cast<int16_t>(bx - 1), static_cast<int16_t>(by + 5), 3, 2, ink);
    }
    if (rest == nullptr) {
        tft.drawString(fitted(tft, text, tw, font), tx, by, font);
    } else {
        char second[96];
        fitInto(tft, rest, second, sizeof(second), tw, font);
        tft.drawString(first, tx, static_cast<int16_t>(by - half), font);
        tft.drawString(second, tx, static_cast<int16_t>(by + half + 1), font);
    }
    tft.setTextDatum(TL_DATUM);
}



void setTopBarNoticeQuery(const char* (*query)()) { s_topBarNoticeQuery = query; }
uint32_t topBarDraws() { return s_topBarDraws; }
Rect topBarNoticeRect() { return s_topBarNoticeRect; }

bool drawTopBarClock(Board& board) {
    TftRenderer tft(board.display());
    const int16_t w = static_cast<int16_t>(tft.width());
    /* Only the same width can be redrawn alone. A wider or narrower time
     * moves the title's budget, and with it whether the clock shows at all,
     * so that minute takes the whole bar (false). */
    if (w != s_topBarClock.screenW || tft.textWidth(Clock::timeText(), Ui::Type::Text) != s_topBarClock.width) {
        return false;
    }
    if (!s_topBarClock.shown) {
        return true;   // given way to a long title: nothing on the bar to change
    }
    /* Drawn over the old time with its background filled, glyph by glyph:
     * the same width means every old pixel is painted again, and nothing is
     * cleared first, so there is nothing to see but the digits changing. */
    tft.setTextColor(COLOR_BAR_TEXT, COLOR_BAR);
    tft.setTextDatum(MR_DATUM);
    tft.drawString(Clock::timeText(), s_topBarClock.right, TOP_BAR_HEIGHT / 2, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    return true;
}

void drawNotification(Ui::Renderer& tft, const char* text) {
    if (text == nullptr || text[0] == '\0') {
        return;
    }
    const Rect strip = notificationRect(static_cast<int16_t>(tft.width()),
                                        static_cast<int16_t>(tft.height()));
    const int16_t w = strip.w;
    const uint16_t fill = warning();
    /* The ink the fill can carry, not black. Black was right when there were
     * two themes and both warnings were light; Classic's is a dark brown,
     * Silver's darker and Pocket's a dark green, and on all three the notice
     * was black words on a dark strip. */
    const uint16_t ink = onFill(fill);
    tft.fillRect(strip.x, strip.y, strip.w, strip.h, fill);
    /* The hairline goes on the edge that meets the screen, which is the upper
     * one now that the strip lies along the bottom. */
    tft.drawFastHLine(strip.x, strip.y, strip.w, shade(fill, 60));

    // Small bell, so the strip reads as a notice before it is read as words.
    const int16_t cx = 16;
    const int16_t cy = static_cast<int16_t>(strip.y + strip.h / 2);
    tft.fillCircle(cx, static_cast<int16_t>(cy - 1), 5, ink);
    tft.fillRect(static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy + 2), 13, 2, ink);
    tft.fillRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy + 5), 3, 2, ink);

    tft.setTextColor(ink, fill);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(fitted(tft, text, static_cast<int16_t>(w - 40), Ui::Type::Text), 30, cy, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

void drawSyncBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, bool synced, uint16_t bg) {
    /* A disc that can be seen on `bg`, and a tick that can be seen on the
     * disc. Both were fixed: the theme's green whatever it was drawn on, and
     * a tick that was black unless the theme was Light -- so Classic and
     * Silver showed a black tick on a dark green disc, which is a dot, and
     * on Pocket's bar the disc itself was dark green on dark green. The tick
     * is the ground showing through where that reads; otherwise it is the ink
     * the disc can carry. */
    const uint16_t col = seenOn(synced ? COLOR_SUCCESS : COLOR_WARNING, bg);
    const uint16_t glyph = contrast(bg, col) >= 4.5f ? bg : onFill(col);
    tft.fillCircle(cx, cy, BADGE_H / 2, col);
    tft.drawCircle(cx, cy, BADGE_H / 2, bg);
    if (synced) {
        drawTick(tft, cx, cy, glyph);
    } else {
        // exclamation
        tft.drawFastVLine(cx, cy - 3, 4, glyph);
        tft.drawFastVLine(cx + 1, cy - 3, 4, glyph);
        tft.drawPixel(cx, cy + 3, glyph);
        tft.drawPixel(cx + 1, cy + 3, glyph);
    }
}

bool wifiUp() {
    return WiFi.status() == WL_CONNECTED;
}

namespace {
/* Wi-Fi glyph: three arcs radiating from a dot, offsets relative to the dot.
 * Generated for radii 3/6/9 over a +/-38 degree fan; see drawWifiBadge. */
struct WifiPixel { int8_t dx; int8_t dy; };
constexpr WifiPixel WIFI_ARC1[] = {{-2,-3}, {-1,-3}, {0,-3}, {1,-3}, {2,-3}, {-2,-2}, {2,-2}};
constexpr WifiPixel WIFI_ARC2[] = {{-2,-6}, {-1,-6}, {0,-6}, {1,-6}, {2,-6}, {-4,-5}, {-3,-5}, {-2,-5}, {2,-5}, {3,-5}, {4,-5}};
constexpr WifiPixel WIFI_ARC3[] = {{-3,-9}, {-2,-9}, {-1,-9}, {0,-9}, {1,-9}, {2,-9}, {3,-9}, {-5,-8}, {-4,-8}, {-3,-8}, {3,-8}, {4,-8}, {5,-8}, {-6,-7}, {-5,-7}, {5,-7}, {6,-7}};
constexpr const WifiPixel* WIFI_ARCS[] = {WIFI_ARC1, WIFI_ARC2, WIFI_ARC3};
constexpr uint8_t WIFI_ARC_COUNTS[] = {
    sizeof(WIFI_ARC1) / sizeof(WIFI_ARC1[0]),
    sizeof(WIFI_ARC2) / sizeof(WIFI_ARC2[0]),
    sizeof(WIFI_ARC3) / sizeof(WIFI_ARC3[0]),
};
}  // namespace

void drawWifiBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t bg) {
    const bool up = wifiUp();

    /* Bars track the real RSSI rather than always showing full strength.
     * Thresholds follow the usual desktop convention. */
    uint8_t lit = 0;
    if (up) {
        const int32_t rssi = WiFi.RSSI();
        lit = rssi > -55 ? 4 : (rssi > -65 ? 3 : (rssi > -75 ? 2 : 1));
    }

    /* Every colour here is taken against `bg`. They were two greys picked for
     * Dark and Light and the theme's green and red as they came, so on a bar
     * the theme's surfaces were never chosen for -- Classic's white one,
     * Pocket's dark green -- the unlit arcs, the lit ones or the slash went
     * missing. Unlit is the ground's own ink most of the way back to the
     * ground; lit-but-down is the same ink half way. */
    const uint16_t ink = inkFor(bg);
    const uint16_t on  = up ? seenOn(COLOR_SUCCESS, bg) : mix(bg, ink, 55);
    const uint16_t off = mix(bg, ink, 30);

    /* A fan of arcs over a dot -- the Wi-Fi convention. This used to be four
     * ascending bars, which is the mobile-signal convention and read as cell
     * data on a device that has no cellular radio at all.
     *
     * The arcs are precomputed pixel offsets rather than trig at draw time:
     * the top bar is on every screen, and Ui:: has no arc primitive to call.
     * Origin is the dot; y is negative upwards. */
    const int16_t dotY = static_cast<int16_t>(cy + 5);
    tft.fillRect(static_cast<int16_t>(cx - 1), static_cast<int16_t>(dotY - 1),
                 2, 2, lit >= 1 ? on : off);
    for (uint8_t band = 0; band < 3; ++band) {
        const WifiPixel* arc = WIFI_ARCS[band];
        const uint8_t count = WIFI_ARC_COUNTS[band];
        const uint16_t col = lit >= band + 2 ? on : off;
        /* The same arc, drawn by a platform that can (ui/PanelArt.h). */
        if (tft.drawArcArt(cx, dotY, static_cast<int16_t>(3 * (band + 1)), -132, -48, col)) continue;
        for (uint8_t i = 0; i < count; ++i) {
            tft.drawPixel(static_cast<int16_t>(cx + arc[i].dx),
                          static_cast<int16_t>(dotY + arc[i].dy), col);
        }
    }
    if (!up) {
        const uint16_t slash = seenOn(COLOR_ERROR, bg);
        tft.drawLine(cx - 7, cy - 5, cx + 7, cy + 7, slash);
        tft.drawLine(cx - 7, cy - 6, cx + 7, cy + 6, slash);
    }
}

void shortenInto(Ui::Renderer& tft, const char* text, char* out, size_t size, int16_t maxW,
                 uint8_t font) {
    LangText::copy(out, size, text);
    /* A character at a time, which in a translation may be several bytes --
     * and, in Hindi, a letter with the vowel signs drawn on it. */
    for (size_t n = strlen(out); n > 2 && tft.textWidth(out, font) > maxW;) {
        n = LangText::safeLength(out, n - 1);
        out[n] = '\0';
    }
}

void fitInto(Ui::Renderer& tft, const char* text, char* out, size_t size, int16_t maxW,
             uint8_t font) {
    shortenInto(tft, text, out, size, maxW, font);
    const size_t n = strlen(out);
    if (n >= strlen(text) || n < 2) return;
    /* The mark takes the last character's place. */
    const size_t at = LangText::safeLength(out, n - 1);
    out[at] = '.';
    out[at + 1] = '\0';
}

String fitted(Ui::Renderer& tft, const String& text, int16_t maxW, uint8_t font) {
    char out[192];
    fitInto(tft, text.c_str(), out, sizeof(out), maxW, font);
    return out;
}

void drawBleBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t bg) {
    /* The Bluetooth rune is one continuous stroke through six points on a
     * 9x14 box -- (0,3) (8,9) (4,13) (4,0) (8,4) (0,10). Drawing it as a
     * polyline rather than two triangles keeps the crossing stems aligned at
     * any size. Stroked twice, offset by a pixel, so it reads at this size.
     *
     * THE BOX IS BADGE_H TALL, like the sync dot and the Wi-Fi fan beside it.
     * It was a 10x16 rune among 13px badges, which is what made the header
     * look like three icons and one sticker. */
    const int16_t x0 = static_cast<int16_t>(cx - 4);
    const int16_t y0 = static_cast<int16_t>(cy - BADGE_H / 2);
    const int16_t px[6] = {0, 8, 4, 4, 8, 0};
    const int16_t py[6] = {3, 9, 13, 0, 4, 10};
    /* The ink of whatever it sits on, like every other glyph in the header.
     * It was Bluetooth's own blue, which is a brand colour rather than a
     * meaning: the rune already says Bluetooth, and no theme chose that blue,
     * so it read as a foreign object on eight of the nine. */
    const uint16_t col = inkFor(bg);

    for (int8_t pass = 0; pass < 2; ++pass) {
        for (uint8_t i = 0; i + 1 < 6; ++i) {
            tft.drawLine(static_cast<int16_t>(x0 + px[i] + pass),
                         static_cast<int16_t>(y0 + py[i]),
                         static_cast<int16_t>(x0 + px[i + 1] + pass),
                         static_cast<int16_t>(y0 + py[i + 1]), col);
        }
    }
}

namespace {
constexpr int16_t TAG_SIGN_W = 9 + 3;   // the sign's nine columns, and the gap after them
constexpr int16_t TAG_PAD = 4;          // of the pill, either side of the characters

int16_t tagPillWidth(Ui::Renderer& tft, const char* tag) {
    return static_cast<int16_t>(tft.textWidth(tag, Ui::Type::Caption) + 2 * TAG_PAD);
}
}   // namespace

int16_t consoleTagWidth(Ui::Renderer& tft, const char* tag) {
    return static_cast<int16_t>(TAG_SIGN_W + tagPillWidth(tft, tag));
}

void drawConsoleTag(Ui::Renderer& tft, int16_t x, int16_t cy, const char* tag) {
    const uint16_t ground = surface();
    const uint16_t ink = inkFor(ground);   // so the ground is as easy to read on the ink
    drawBleBadge(tft, static_cast<int16_t>(x + 4), cy, ground);
    const int16_t pillX = static_cast<int16_t>(x + TAG_SIGN_W);
    /* Round ends where the theme rounds its buttons, square where it squares
     * them, as the selector's ring is. */
    tft.fillRoundRect(pillX, static_cast<int16_t>(cy - BADGE_H / 2), tagPillWidth(tft, tag), BADGE_H,
                      COLOR_RADIUS > 0 ? BADGE_H / 2 : 0, ink);
    tft.setTextColor(ground, ink);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(tag, static_cast<int16_t>(pillX + TAG_PAD), static_cast<int16_t>(cy + 1), Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}

/* ---- battery badge -------------------------------------------------------
 *
 * The shell carries the number, the way both iOS and Android status bars do it:
 * a percentage a parent can read beats eleven pixels of fill they cannot. The
 * fill did not go away -- it became a bordered two-pixel gauge along the
 * inside bottom, so the analogue cue and the digits are both there and neither
 * is guessing.
 *
 * The badge is ONE WIDTH, sized for "100", with the digits centred inside it.
 * It grew with its digits for a while, so it shrank on the way from 10 to 9 --
 * at the moment it also turned red, which made a status badge look like a
 * glitch. Callers still lay out from batteryBadgeWidth(), because a board with
 * no battery sense gets no badge at all. It used to be wider still while
 * charging, to fit a bolt beside the digits; where a charger is now shown,
 * the bolt shares the shell with them instead, so the width never changes. */
namespace {

constexpr int16_t BATT_H        = 15;   // shell height, outline included
constexpr int16_t BATT_PAD      = 3;    // inner padding, each side
constexpr int16_t BATT_TERM_W   = 2;    // the positive terminal nub
constexpr int16_t BATT_MIN_INNER = 11;  // the no-battery case still needs a shell
constexpr int16_t BATT_TRACK_H  = 4;    // border plus the two-pixel gauge fill

/* One place decides what the badge says, so the width helper and the draw
 * routine cannot disagree about it -- which is the only way a measured layout
 * stays honest. No '%' sign: iOS omits it inside the shell for the same
 * reason, and here it is four pixels the launcher header does not have. */
void batteryText(char* out, size_t len, int8_t percent) {
    if (percent < 0) {
        out[0] = '\0';
        return;
    }
    if (percent > 100) percent = 100;
    snprintf(out, len, "%d", static_cast<int>(percent));
}

/* Measured on the widest thing the shell ever holds, whatever it holds now. */
int16_t batteryShellWidth(Ui::Renderer& tft) {
    int16_t inner = static_cast<int16_t>(BATT_PAD * 2 + tft.textWidth("100", Ui::Type::Caption));
    if (inner < BATT_MIN_INNER) inner = BATT_MIN_INNER;
    return static_cast<int16_t>(inner + 2);   // the two outline pixels
}

}  // namespace

int16_t batteryBadgeWidth(Ui::Renderer& tft, int8_t percent) {
    /* NO BADGE AT ALL, in either of the two ways there is nothing to show,
     * and they are different questions: this board has no sense line, or it
     * has one and the reading is unusable. Width 0 lets every header that
     * packs itself off this function reclaim the space -- they all measure
     * rather than assume.
     *
     * An empty shell is the wrong answer to both. It reads as a flat battery,
     * and an empty rounded box with a nub on one end was read off the device
     * as an SD-card icon: a symbol for a thing this console does not have,
     * where a battery should be.
     *
     * Neither is a claim that no pack is fitted. Nothing here can tell a
     * missing pack from a present one -- the charger holds the sense line at
     * float voltage either way, which is measured and written down in
     * src/hal/CLAUDE.md. */
    if (!Board::batterySensed() || percent < 0) {
        return 0;
    }
    return static_cast<int16_t>(batteryShellWidth(tft) + BATT_TERM_W);
}

void drawPhoneIcon(Ui::Renderer& tft, const Rect& r, uint16_t colour, uint16_t bg) {
    if (r.w <= 0 || r.h <= 0) return;
    /* A solid body, its screen cut out of it, and the button under the
     * screen: the padlock's way of drawing, so the two are one family. */
    const int16_t w = static_cast<int16_t>(r.h * 5 / 9);
    const int16_t h = static_cast<int16_t>(r.h - 2);
    const int16_t x = static_cast<int16_t>(r.x + (r.w - w) / 2);
    const int16_t y = static_cast<int16_t>(r.y + 1);
    tft.fillRoundRect(x, y, w, h, 2, colour);
    tft.fillRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + 2),
                 static_cast<int16_t>(w - 4), static_cast<int16_t>(h - 7), bg);
    tft.fillCircle(static_cast<int16_t>(x + w / 2), static_cast<int16_t>(y + h - 3), 1, bg);
}

void drawRotateIcon(Ui::Renderer& tft, const Rect& r, bool locked, uint16_t colour, uint16_t bg) {
    if (r.w <= 0 || r.h <= 0) return;
    /* Two arrows chasing each other round a ring, clockwise: the ring is a
     * disc with its middle taken out, cut at the top and the bottom, with an
     * arrowhead at the end of each half running into its cut. Proportions
     * come off the rect, like the speaker's and the padlock's. */
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t ring = static_cast<int16_t>(r.h / 2 - 2);
    const int16_t stroke = max<int16_t>(2, static_cast<int16_t>(r.h / 9));
    const int16_t head = max<int16_t>(3, static_cast<int16_t>(r.h / 6));
    tft.fillCircle(cx, cy, ring, colour);
    tft.fillCircle(cx, cy, static_cast<int16_t>(ring - stroke), bg);
    /* The cuts, each a turn of 180 degrees from the other. */
    const int16_t topMid = static_cast<int16_t>(cy - ring + stroke / 2);
    const int16_t bottomMid = static_cast<int16_t>(cy + ring - stroke / 2);
    tft.fillRect(static_cast<int16_t>(cx - head - 1), static_cast<int16_t>(cy - ring - 1),
                 static_cast<int16_t>(2 * head), static_cast<int16_t>(stroke + 2), bg);
    tft.fillRect(static_cast<int16_t>(cx - head + 2), static_cast<int16_t>(cy + ring - stroke),
                 static_cast<int16_t>(2 * head), static_cast<int16_t>(stroke + 2), bg);
    /* The heads: along the top the ring runs rightwards, along the bottom
     * leftwards, so each points into its cut from the arc behind it. */
    tft.fillTriangle(static_cast<int16_t>(cx - head - 1), static_cast<int16_t>(topMid - head),
                     static_cast<int16_t>(cx - head - 1), static_cast<int16_t>(topMid + head),
                     static_cast<int16_t>(cx + 1), topMid, colour);
    tft.fillTriangle(static_cast<int16_t>(cx + head + 1), static_cast<int16_t>(bottomMid - head),
                     static_cast<int16_t>(cx + head + 1), static_cast<int16_t>(bottomMid + head),
                     static_cast<int16_t>(cx - 1), bottomMid, colour);
    if (!locked) return;
    /* Locked: the muted speaker's slash, corner to corner, with a line of the
     * ground cut either side of it so it reads as a slash and not as a spoke
     * of the ring. */
    for (int8_t i = -1; i < 3; ++i) {
        tft.drawLine(static_cast<int16_t>(r.x + 1 + i), static_cast<int16_t>(r.y + 1),
                     static_cast<int16_t>(r.x + r.w - 3 + i), static_cast<int16_t>(r.y + r.h - 1),
                     (i < 0 || i > 1) ? bg : colour);
    }
}

void drawSpeakerIcon(Ui::Renderer& tft, const Rect& r, bool muted, uint16_t colour) {
    /* A speaker in an r.h box: a small square body, a cone opening right, and
     * either two arcs of sound or a slash through the lot. Proportions come
     * off the rect so the same glyph serves the bar and anywhere else it is
     * wanted -- the padlock does the same, for the same reason. */
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t unit = static_cast<int16_t>(r.h);
    const int16_t bodyW = static_cast<int16_t>(unit * 3 / 16);
    const int16_t bodyH = static_cast<int16_t>(unit * 6 / 16);
    const int16_t coneW = static_cast<int16_t>(unit * 4 / 16);
    const int16_t coneH = static_cast<int16_t>(unit * 12 / 16);
    const int16_t left = static_cast<int16_t>(cx - unit * 6 / 16);

    tft.fillRect(left, static_cast<int16_t>(cy - bodyH / 2), bodyW, bodyH, colour);
    const int16_t coneX = static_cast<int16_t>(left + bodyW);
    tft.fillTriangle(coneX, static_cast<int16_t>(cy - bodyH / 2),
                     coneX, static_cast<int16_t>(cy + bodyH / 2),
                     static_cast<int16_t>(coneX + coneW),
                     static_cast<int16_t>(cy - coneH / 2), colour);
    tft.fillTriangle(coneX, static_cast<int16_t>(cy + bodyH / 2),
                     static_cast<int16_t>(coneX + coneW),
                     static_cast<int16_t>(cy - coneH / 2),
                     static_cast<int16_t>(coneX + coneW),
                     static_cast<int16_t>(cy + coneH / 2), colour);

    const int16_t waveX = static_cast<int16_t>(coneX + coneW + 1);
    if (muted) {
        /* A slash, corner to corner across the whole glyph. Not a small cross
         * beside it: at this size anything subtler is a smudge, and "muted"
         * has to survive being glanced at by a parent from across a room. */
        for (int8_t i = 0; i < 2; ++i) {
            tft.drawLine(static_cast<int16_t>(r.x + 1 + i), static_cast<int16_t>(r.y + 1),
                         static_cast<int16_t>(r.x + r.w - 3 + i),
                         static_cast<int16_t>(r.y + r.h - 1), colour);
        }
        return;
    }
    /* Two arcs, drawn as circle segments clipped to the right-hand side --
     * there is no arc primitive, and at this size the right half of a circle
     * plotted by hand is four pixels each. */
    for (int8_t band = 0; band < 2; ++band) {
        const int16_t rad = static_cast<int16_t>(2 + band * 3);
        /* The same arc, drawn by a platform that can (ui/PanelArt.h). */
        if (tft.drawArcArt(static_cast<int16_t>(waveX - 1), cy, rad, -60, 60, colour)) continue;
        for (int16_t dy = static_cast<int16_t>(-rad); dy <= rad; ++dy) {
            const int32_t dx2 = static_cast<int32_t>(rad) * rad - static_cast<int32_t>(dy) * dy;
            if (dx2 < 0) continue;
            int16_t dx = 0;
            while ((dx + 1) * (dx + 1) <= dx2) ++dx;
            if (dx <= 0) continue;
            tft.drawPixel(static_cast<int16_t>(waveX + dx - 1),
                          static_cast<int16_t>(cy + dy), colour);
        }
    }
}

void drawBatteryBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, int8_t percent, uint16_t bg,
                      bool charging) {
    // No sense line, or no usable reading: no badge. See batteryBadgeWidth().
    if (!Board::batterySensed() || percent < 0) {
        return;
    }
    char text[8];
    batteryText(text, sizeof(text), percent);

    const int16_t shellW = batteryShellWidth(tft);
    const int16_t totalW = static_cast<int16_t>(shellW + BATT_TERM_W);
    const int16_t bx = static_cast<int16_t>(cx - totalW / 2);
    const int16_t by = static_cast<int16_t>(cy - BATT_H / 2);

    /* THE SHELL AND DIGITS TAKE THE INK OF WHATEVER THEY SIT ON.
     *
     * This was one of two greys chosen for Dark and Light, used by all nine
     * themes -- so the badge was grey on Classic's white bar, grey on Silver's
     * silver one and grey on Pocket's green, while the gear and the padlock
     * beside it were drawn in the bar's own text colour and were perfectly
     * clear. Deriving it from `bg` puts the badge in the same ink as its
     * neighbours on every theme, including the launcher header and the lock
     * screen, which pass their own backgrounds in. */
    const uint16_t neutralClr = inkFor(bg);
    const bool low = percent >= 0 && percent <= Board::BATTERY_LOW_PERCENT;
    /* Shell and digits stay neutral except when it is low. Red is the "charge
     * me" signal and it only works while it is rare -- colouring the shell at
     * every level is what would spend it. */
    const uint16_t outClr = low ? seenOn(COLOR_ERROR, bg) : neutralClr;

    /* The gauge carries the level instead. Three bands: red means charge it,
     * amber means soon. */
    uint16_t levelCol;
    if (percent <= Board::BATTERY_LOW_PERCENT) {
        levelCol = COLOR_ERROR;
    } else if (percent <= 40) {
        levelCol = COLOR_WARNING;
    } else {
        levelCol = COLOR_SUCCESS;
    }
    levelCol = seenOn(levelCol, bg);   // the gauge sits on the bar, not on a surface

    // Shell and positive terminal.
    tft.fillRect(static_cast<int16_t>(bx + 1), static_cast<int16_t>(by + 1),
                 static_cast<int16_t>(shellW - 2), static_cast<int16_t>(BATT_H - 2), bg);
    tft.drawRect(bx, by, shellW, BATT_H, outClr);
    tft.drawFastVLine(static_cast<int16_t>(bx + shellW), static_cast<int16_t>(cy - 3), 7, outClr);
    tft.drawFastVLine(static_cast<int16_t>(bx + shellW + 1), static_cast<int16_t>(cy - 2), 5, outClr);

    const int16_t trackX = static_cast<int16_t>(bx + 2);
    const int16_t trackY = static_cast<int16_t>(by + BATT_H - 1 - BATT_TRACK_H);
    const int16_t trackW = static_cast<int16_t>(shellW - 4);
    const uint16_t trackBorder = neutralClr;
    if (trackW > 2) {
        tft.drawRect(trackX, trackY, trackW, BATT_TRACK_H, trackBorder);
    }

    // Gauge first, so the digits sit over it rather than under.
    if (percent > 0 && trackW > 2) {
        const int16_t fillTrack = static_cast<int16_t>(trackW - 2);
        int16_t gw = static_cast<int16_t>((static_cast<int32_t>(percent) * fillTrack) / 100);
        if (gw == 0) gw = 1;
        tft.fillRect(static_cast<int16_t>(trackX + 1), static_cast<int16_t>(trackY + 1),
                     gw, static_cast<int16_t>(BATT_TRACK_H - 2), levelCol);
    }

    if (text[0] != '\0') {
        /* On the charger, a small bolt beside the digits, the pair centred
         * together -- the number stays, since how full it is is still the
         * question. The shell is sized for "100" alone, so the bolt goes in
         * only where it is measured to fit with a pixel either side: every
         * reading but 100, which on the charger means full. */
        constexpr int16_t BOLT_W = 5;
        constexpr int16_t BOLT_H = 7;
        const int16_t textW = tft.textWidth(text, Ui::Type::Caption);
        const bool bolt =
            charging && BOLT_W + 1 + textW <= static_cast<int16_t>(shellW - 4);
        const int16_t groupW = static_cast<int16_t>(textW + (bolt ? BOLT_W + 1 : 0));
        const int16_t left = static_cast<int16_t>(bx + (shellW - groupW + 1) / 2);
        if (bolt) {
            /* Two triangles: a zigzag down from the top right to the bottom
             * left, in the digits' ink. */
            const int16_t top = static_cast<int16_t>(cy - 1 - BOLT_H / 2);
            const int16_t mid = static_cast<int16_t>(top + BOLT_H / 2);
            tft.fillTriangle(static_cast<int16_t>(left + BOLT_W - 1), top, left,
                             static_cast<int16_t>(mid + 1), static_cast<int16_t>(left + 2),
                             static_cast<int16_t>(mid + 1), outClr);
            tft.fillTriangle(static_cast<int16_t>(left + 2), static_cast<int16_t>(mid - 1),
                             static_cast<int16_t>(left + BOLT_W - 1), static_cast<int16_t>(mid - 1),
                             left, static_cast<int16_t>(top + BOLT_H - 1), outClr);
        }
        // Centred, so 9 and 100 sit in the same shell without either hugging an end.
        const int16_t penX = static_cast<int16_t>(left + (bolt ? BOLT_W + 1 : 0));
        /* Transparent text: the gauge runs under the glyph box and a filled
         * background would punch a notch out of it. */
        tft.setTextColor(outClr);
        tft.setTextDatum(ML_DATUM);
        tft.drawString(text, penX, static_cast<int16_t>(cy - 1), Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
    }
}

void drawSlider(Ui::Renderer& tft, const Rect& r, uint8_t pct, uint8_t minPct,
                uint8_t maxPct) {
    if (maxPct < minPct) maxPct = minPct;
    if (pct < minPct) pct = minPct;
    if (pct > maxPct) pct = maxPct;

    /* The theme's accent, not a chosen blue. It was rgb(36,132,204) -- the
     * same web blue the primary buttons carried -- so the brightness and
     * volume sliders were the one blue thing on eight of the nine palettes,
     * sitting a few pixels from a button that had already been fixed. */
    const uint16_t accent = COLOR_ACCENT;
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t trackH = 8;
    const int16_t pad = 11;                       // keeps the handle inside r
    const int16_t x0 = static_cast<int16_t>(r.x + pad);
    const int16_t span = static_cast<int16_t>(r.w - 2 * pad);

    const uint16_t range = static_cast<uint16_t>(maxPct - minPct);
    const int16_t fill = range == 0 ? span
        : static_cast<int16_t>((static_cast<int32_t>(pct - minPct) * span) / range);

    tft.fillRoundRect(x0, static_cast<int16_t>(cy - trackH / 2), span, trackH, trackH / 2, COLOR_PANEL);
    tft.drawRoundRect(x0, static_cast<int16_t>(cy - trackH / 2), span, trackH, trackH / 2, COLOR_OUTLINE);
    if (fill > 2) {
        tft.fillRoundRect(x0, static_cast<int16_t>(cy - trackH / 2), fill, trackH, trackH / 2, accent);
    }

    const int16_t hx = static_cast<int16_t>(x0 + fill);
    tft.fillCircle(hx, cy, 10, COLOR_SURFACE);
    tft.drawCircle(hx, cy, 10, COLOR_OUTLINE);
    tft.fillCircle(hx, cy, 6, accent);
}

uint8_t sliderValueAt(const Rect& r, int16_t x, uint8_t minPct, uint8_t maxPct) {
    if (maxPct < minPct) maxPct = minPct;
    const int16_t pad = 11;
    const int16_t x0 = static_cast<int16_t>(r.x + pad);
    const int16_t span = static_cast<int16_t>(r.w - 2 * pad);
    if (span <= 0) return minPct;

    int32_t rel = x - x0;
    if (rel < 0) rel = 0;
    if (rel > span) rel = span;
    return static_cast<uint8_t>(minPct + (rel * (maxPct - minPct)) / span);
}

void drawChip(Ui::Renderer& tft, const Rect& r, const char* label, const char* value) {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, COLOR_RADIUS, COLOR_SURFACE);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, COLOR_RADIUS, COLOR_OUTLINE);

    constexpr int16_t PAD = 7;
    constexpr int16_t ARROW_W = 8;
    /* Both lines without a background: see the note in Ui.h. */
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COLOR_MUTED);
    tft.drawString(label != nullptr ? label : "", static_cast<int16_t>(r.x + PAD),
                   static_cast<int16_t>(r.y + 4), Ui::Type::Caption);
    /* The value's cell ends two rows above the foot's outline, wherever the
     * foot is, so a taller chip opens up between the lines rather than under
     * the value. */
    const int16_t valueMax = static_cast<int16_t>(r.w - 2 * PAD - ARROW_W - 6);
    tft.setTextColor(COLOR_TEXT);
    tft.drawString(fitted(tft, value != nullptr ? value : "", valueMax, Ui::Type::Text),
                   static_cast<int16_t>(r.x + PAD), static_cast<int16_t>(r.y + r.h - 18), Ui::Type::Text);

    const int16_t ax = static_cast<int16_t>(r.x + r.w - PAD - ARROW_W);
    const int16_t ay = static_cast<int16_t>(r.y + r.h / 2 - 3);
    tft.fillTriangle(ax, ay, static_cast<int16_t>(ax + ARROW_W), ay,
                     static_cast<int16_t>(ax + ARROW_W / 2), static_cast<int16_t>(ay + 6),
                     COLOR_MUTED);
}

void drawPagerButton(Ui::Renderer& tft, const Rect& r, const String& label, bool enabled) {
    drawButton(tft, r, label,
               enabled ? COLOR_PANEL : COLOR_SURFACE,
               COLOR_OUTLINE,
               enabled ? COLOR_TEXT : COLOR_MUTED,
               false, Ui::Type::Text);
    /* Where the page buttons (L1/R1) and walking off a row of tiles go. */
    Focus::notePager(r, label == Lang::tr("Next"), enabled);
}

namespace {
/* One corner of a tab's outline: a quarter circle about (cx, cy), the top
 * left or the top right. A platform that draws arcs draws this one
 * (ui/PanelArt.h); otherwise it is the midpoint circle fillRoundRect() fills
 * its corners with, plotted, so the outline lies on the fill's own edge
 * pixels rather than beside them. The two ends -- straight up and straight
 * out from the centre -- belong to the edges that meet there. */
void drawTabCorner(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, bool right,
                   uint16_t colour) {
    if (radius <= 0) return;
    if (tft.drawArcArt(cx, cy, radius, right ? -90 : -180, right ? 0 : -90, colour)) return;
    int16_t f = static_cast<int16_t>(1 - radius);
    int16_t ddx = 1;
    int16_t ddy = static_cast<int16_t>(-2 * radius);
    int16_t x = 0;
    int16_t y = radius;
    while (x < y) {
        if (f >= 0) {
            --y;
            ddy = static_cast<int16_t>(ddy + 2);
            f = static_cast<int16_t>(f + ddy);
        }
        ++x;
        ddx = static_cast<int16_t>(ddx + 2);
        f = static_cast<int16_t>(f + ddx);
        const int16_t sx = static_cast<int16_t>(right ? 1 : -1);
        tft.drawPixel(static_cast<int16_t>(cx + sx * x), static_cast<int16_t>(cy - y), colour);
        tft.drawPixel(static_cast<int16_t>(cx + sx * y), static_cast<int16_t>(cy - x), colour);
    }
}

/* What a tab's top corners are rounded by: the fill's own six, or nothing on
 * the themes whose buttons are square. */
constexpr int16_t TAB_RADIUS = 6;
constexpr int16_t TAB_FOOT = 7;      // the square foot under the rounded fill
constexpr int16_t TAB_DROP = 3;      // how much lower an unselected tab stands
}   // namespace

/* A TAB: three outlined sides, an open foot, and the page's colour inside the
 * selected one.
 *
 * What was wrong with the one before, read off the panel in every theme:
 *
 *   - THE CORNERS HAD NO OUTLINE. The top edge stopped six pixels short of
 *     each end and the sides began six pixels down, and nothing was drawn
 *     round the corner between them -- so every tab had two bites out of its
 *     border. On a theme whose outline is close to its fills that reads as
 *     softness; on Classic and High Contrast, where the outline is black or
 *     white, it reads as missing pixels, which is how it was reported.
 *   - IT WAS ROUNDED ON THE SQUARE THEMES. Classic, Silver and Pocket draw
 *     square buttons (cornerRadius() is 0) under round tabs.
 *   - THE SELECTED TAB DID NOT JOIN ITS PAGE. It was filled with the surface
 *     colour over a page cleared to the ground, so it stood on the page like
 *     a button. It is filled with `page` now -- whatever is under the strip.
 *   - TWO TABS SHARED NO EDGE, THEY DOUBLED ONE: each drew its own side on
 *     adjacent columns. A tab now keeps a pixel of the ground either side, so
 *     a strip is separate tabs rather than one box with thick dividers.
 *
 * The selected tab also carries a bar of the theme's accent under its top
 * edge. Height and shade alone do not survive Pocket, which has four greens
 * to say everything with.
 *
 * THE FIRST TWO CALLS ARE A CONTRACT WITH host/. The PC and Android panels
 * find the tabs on a screen by how they are drawn -- a radius-6 rounded fill
 * followed by a seven-row square fill across its foot (noteTabFill() and
 * noteTabSquare() in host/src/HostTft.cpp) -- and the taller one is the
 * selected one. That is what the M key and the selector's tab stops read, so
 * both calls stay exactly this shape on every theme; a square theme squares
 * the two top corners afterwards instead of asking for a different fill. */
namespace {
/* The colour of words on a fill this function has just painted. With its
 * ground, as ever; without one when the words stand taller than their line,
 * as a Hindi vowel sign does, because the ground would then be painted over
 * the outline the fill was given. */
void inkOn(Ui::Renderer& tft, const char* words, uint16_t ink, uint16_t fill) {
    if (LangText::plain(words)) tft.setTextColor(ink, fill);
    else tft.setTextColor(ink);
}
}  // namespace

void drawTab(Ui::Renderer& tft, const Rect& r, const String& label, bool active, uint16_t page) {
    const int16_t top = static_cast<int16_t>(active ? r.y : r.y + TAB_DROP);
    const int16_t h   = static_cast<int16_t>(active ? r.h : r.h - TAB_DROP);
    const int16_t x   = static_cast<int16_t>(r.x + 1);
    const int16_t w   = static_cast<int16_t>(r.w - 2);
    const uint16_t fill = active ? page : COLOR_PANEL;
    const int16_t radius = COLOR_RADIUS == 0 ? 0 : TAB_RADIUS;

    tft.fillRoundRect(x, top, w, h, TAB_RADIUS, fill);
    tft.fillRect(x, static_cast<int16_t>(top + h - TAB_FOOT), w, TAB_FOOT, fill);
    if (radius == 0) {
        tft.fillRect(x, top, TAB_RADIUS, TAB_RADIUS, fill);
        tft.fillRect(static_cast<int16_t>(x + w - TAB_RADIUS), top, TAB_RADIUS, TAB_RADIUS, fill);
    }

    /* The selected sheet's bar of accent, inside the outline. */
    if (active) {
        const int16_t inset = static_cast<int16_t>(radius == 0 ? 1 : 4);
        tft.fillRect(static_cast<int16_t>(x + inset), static_cast<int16_t>(top + 1),
                     static_cast<int16_t>(w - 2 * inset), 2, COLOR_ACCENT);
    }

    tft.drawFastHLine(static_cast<int16_t>(x + radius), top, static_cast<int16_t>(w - 2 * radius),
                      COLOR_OUTLINE);
    tft.drawFastVLine(x, static_cast<int16_t>(top + radius), static_cast<int16_t>(h - radius),
                      COLOR_OUTLINE);
    tft.drawFastVLine(static_cast<int16_t>(x + w - 1), static_cast<int16_t>(top + radius),
                      static_cast<int16_t>(h - radius), COLOR_OUTLINE);
    drawTabCorner(tft, static_cast<int16_t>(x + radius), static_cast<int16_t>(top + radius), radius,
                  false, COLOR_OUTLINE);
    drawTabCorner(tft, static_cast<int16_t>(x + w - 1 - radius), static_cast<int16_t>(top + radius),
                  radius, true, COLOR_OUTLINE);

    /* The label, whole where it can be: at font 2, or at font 1 before it is
     * cut. Six tabs across a 320px panel are 53px each, and "Network" was
     * drawn "Networ" there -- TFT_eSPI drops what does not fit without a
     * mark. Only a label too long for font 1 as well is shortened. */
    tft.setTextDatum(MC_DATUM);
    const int16_t room = static_cast<int16_t>(w - 8);
    uint8_t font = 2;
    if (tft.textWidth(label, Ui::Type::Text) > room) font = 1;
    char shown[96];
    shortenInto(tft, label.c_str(), shown, sizeof(shown), room, font);
    inkOn(tft, shown, active ? COLOR_TEXT : COLOR_MUTED, fill);
    /* A pixel lower in the selected tab: its bar takes the top two rows. */
    tft.drawString(shown, static_cast<int16_t>(x + w / 2),
                   static_cast<int16_t>(top + h / 2 + (active ? 1 : 0)), font);
    tft.setTextDatum(TL_DATUM);
    /* A tab is not drawn as a fill and an outline of one rectangle, so the
     * selector is told where it is (FocusRecorder.h). */
    Focus::noteTab(Rect{x, top, w, h}, active, fill);
}

void drawTabBaseline(Ui::Renderer& tft, int16_t y, int16_t x0, int16_t x1,
                     const Rect& activeTab) {
    /* The rule under the strip, open under the selected tab so that it joins
     * the page below -- the detail that makes it a tab rather than a button.
     * It runs up to that tab's own sides, which stand a pixel inside its rect
     * (drawTab), and takes in the pixel under each so the corner is closed. */
    const int16_t leftEnd = static_cast<int16_t>(activeTab.x + 1);
    const int16_t rightStart = static_cast<int16_t>(activeTab.x + activeTab.w - 2);
    if (leftEnd >= x0) {
        tft.drawFastHLine(x0, y, static_cast<int16_t>(leftEnd - x0 + 1), COLOR_OUTLINE);
    }
    if (x1 > rightStart) {
        tft.drawFastHLine(rightStart, y, static_cast<int16_t>(x1 - rightStart), COLOR_OUTLINE);
    }
}

void drawButton(Ui::Renderer& tft, const Rect& r, const String& label, uint16_t fill, uint16_t outline, uint16_t text, bool pressed, uint8_t font) {
    const int16_t yOffset = pressed ? 1 : 0;
    if (!pressed) {
        /* The ground, darkened -- not black. A black shadow is right on a
         * dark theme, where it is nearly the ground anyway, and heavy on a
         * light one: Light and Paper drew every button over a hard black
         * offset copy of itself, and Pocket's shadow was the one colour on
         * the panel that was not a green. */
        tft.fillRoundRect(r.x + BUTTON_SHADOW_DX, r.y + BUTTON_SHADOW_DY,
                          r.w, r.h, COLOR_RADIUS, shade(COLOR_BG, 45));
    }
    tft.fillRoundRect(r.x, r.y + yOffset, r.w, r.h, COLOR_RADIUS, fill);

    /* Bevel: a lighter line under the top edge and a darker one above the
     * bottom edge reads as a raised surface. Inverted while pressed so the
     * button visibly sinks. Two hlines, so the cost is negligible. */
    if (r.w > 10 && r.h > 8) {
        const uint16_t hi = shade(fill, 138);
        const uint16_t lo = shade(fill, 68);
        tft.drawFastHLine(r.x + 4, r.y + yOffset + 1, r.w - 8, pressed ? lo : hi);
        tft.drawFastHLine(r.x + 4, r.y + yOffset + r.h - 2, r.w - 8, pressed ? hi : lo);
    }

    tft.drawRoundRect(r.x, r.y + yOffset, r.w, r.h, COLOR_RADIUS, outline);
    tft.setTextDatum(MC_DATUM);

    /* A translation is often longer than the English the button was sized
     * for, and small words whole are better than large ones cut short. English
     * is left as it is: each screen chose its own font for it. */
    const int16_t room = static_cast<int16_t>(r.w - 12);
    if (font == 2 && Lang::current() != Lang::Id::English && tft.textWidth(label, Ui::Type::Text) > room) font = 1;
    char shown[96];
    fitInto(tft, label.c_str(), shown, sizeof(shown), room, font);
    inkOn(tft, shown, text, fill);
    tft.drawString(shown, r.x + r.w / 2, r.y + yOffset + r.h / 2, font);
    tft.setTextDatum(TL_DATUM);
}

void drawLabel(Ui::Renderer& tft, const Rect& r, const String& text, uint16_t color, uint8_t font, Align align) {
    tft.setTextColor(readOn(color, COLOR_BG), COLOR_BG);
    if (align == Align::Center) {
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, r.x + r.w / 2, r.y + r.h / 2, font);
    } else {
        tft.setTextDatum(TL_DATUM);
        tft.drawString(text, r.x, r.y, font);
    }
    tft.setTextDatum(TL_DATUM);
}

int16_t drawWrappedText(Ui::Renderer& tft, const String& text, const Rect& r, uint16_t color, uint8_t font, Align align) {
    tft.setTextColor(readOn(color, COLOR_BG), COLOR_BG);
    const int16_t lineHeight = max<int16_t>(font == 4 ? 26 : 18, Lang::lineHeight(font));
    int16_t y = r.y;
    String line;
    String word;

    auto drawLine = [&]() {
        if (line.length() == 0 || y > r.y + r.h - lineHeight) {
            return;
        }
        int16_t x = r.x;
        if (align == Align::Center) {
            x = r.x + (r.w - tft.textWidth(line, font)) / 2;
        }
        tft.drawString(line, x, y, font);
        y += lineHeight;
        line = "";
    };

    for (uint16_t i = 0; i <= text.length(); ++i) {
        const char c = i < text.length() ? text.charAt(i) : ' ';
        if (c == ' ' || c == '\n' || c == '\t' || i == text.length()) {
            if (word.length() > 0) {
                String candidate = line.length() == 0 ? word : line + " " + word;
                if (tft.textWidth(candidate, font) > r.w && line.length() > 0) {
                    drawLine();
                    candidate = word;
                }
                line = candidate;
                word = "";
            }
            if (c == '\n') {
                drawLine();
            }
        } else {
            word += c;
        }
    }
    drawLine();
    return y;
}

/* See the header for why this exists beside drawWrappedText: it allocates
 * nothing, and it reports how many lines the text really needed. Greedy
 * word wrapping, measured against the live font rather than a character
 * count -- the panel's width is pixels and a proportional font makes
 * "Willow" and "IIIIII" different widths. */
uint8_t wrapLines(Ui::Renderer& tft, const char* text, int16_t maxW, uint8_t font,
                  char (*lines)[WRAP_LINE_MAX], uint8_t maxLines) {
    if (text == nullptr) {
        return 0;
    }
    char line[WRAP_LINE_MAX];
    char candidate[WRAP_LINE_MAX];
    line[0] = '\0';
    size_t lineLen = 0;
    uint8_t needed = 0;

    /* Commit whatever is in `line`. Lines past `maxLines` are counted and not
     * written, which is the whole of how the caller learns it did not fit. */
    auto commit = [&]() {
        if (lineLen == 0) return;
        if (needed < maxLines) {
            memcpy(lines[needed], line, lineLen + 1);
        }
        ++needed;
        line[0] = '\0';
        lineLen = 0;
    };

    const char* p = text;
    while (*p != '\0') {
        while (*p == ' ' || *p == '\n' || *p == '\t') {
            ++p;
        }
        if (*p == '\0') break;
        const char* word = p;
        while (*p != '\0' && *p != ' ' && *p != '\n' && *p != '\t') {
            ++p;
        }
        size_t wordLen = static_cast<size_t>(p - word);
        if (wordLen > WRAP_LINE_MAX - 1) {
            // cannot fit any line; keep the buffer safe
            wordLen = LangText::safeLength(word, WRAP_LINE_MAX - 1);
        }

        const size_t joined = lineLen + (lineLen > 0 ? 1 : 0) + wordLen;
        bool fits = joined < WRAP_LINE_MAX;
        if (fits) {
            memcpy(candidate, line, lineLen);
            size_t at = lineLen;
            if (lineLen > 0) candidate[at++] = ' ';
            memcpy(candidate + at, word, wordLen);
            candidate[at + wordLen] = '\0';
            /* The first word on a line goes on it whatever it measures --
             * there is no narrower place to put it. */
            fits = lineLen == 0 || tft.textWidth(candidate, font) <= maxW;
        }
        if (fits) {
            memcpy(line, candidate, joined + 1);
            lineLen = joined;
        } else {
            commit();
            memcpy(line, word, wordLen);
            line[wordLen] = '\0';
            lineLen = wordLen;
        }
    }
    commit();
    return needed;
}

namespace {
/* drawLines() and countLines() are one loop, so the count is always the
 * lines that would be drawn. */
uint8_t eachLine(Ui::Renderer& tft, const char* text, int16_t x, int16_t y, int16_t maxW,
                 int16_t step, uint8_t font, bool draw) {
    uint8_t count = 0;
    char line[128];
    while (text != nullptr && *text != '\0') {
        /* The longest run of whole words that fits, or one word whatever it
         * measures. */
        size_t take = 0;
        for (size_t end = 0; text[end] != '\0' && text[end] != '\n';) {
            while (text[end] == ' ') ++end;
            while (text[end] != '\0' && text[end] != '\n' && text[end] != ' ') ++end;
            if (end >= sizeof(line)) {
                if (take == 0) take = LangText::safeLength(text, sizeof(line) - 1);
                break;
            }
            memcpy(line, text, end);
            line[end] = '\0';
            if (take > 0 && tft.textWidth(line, font) > maxW) break;
            take = end;
        }
        memcpy(line, text, take);
        line[take] = '\0';
        if (draw) tft.drawString(line, x, y, font);
        y = static_cast<int16_t>(y + step);
        if (count < 255) ++count;
        text += take;
        while (*text == ' ') ++text;
        if (*text == '\n') ++text;
    }
    return count;
}
}  // namespace

int16_t drawLines(Ui::Renderer& tft, const char* text, int16_t x, int16_t y, int16_t maxW,
                  int16_t step, uint8_t font) {
    const int16_t least = static_cast<int16_t>(Lang::lineHeight(font) + 1);
    if (step < least) step = least;
    tft.setTextDatum(TL_DATUM);
    return static_cast<int16_t>(y + eachLine(tft, text, x, y, maxW, step, font, true) * step);
}

uint8_t countLines(Ui::Renderer& tft, const char* text, int16_t maxW, uint8_t font) {
    return eachLine(tft, text, 0, 0, maxW, 0, font, false);
}

void drawHopArc(Ui::Renderer& tft, int16_t x1, int16_t x2, int16_t baseY,
                int16_t height, uint16_t color, bool arrowAtEnd) {
    const float cx = (x1 + x2) * 0.5f;
    const float rx = fabsf(static_cast<float>(x2 - x1)) * 0.5f;
    if (rx < 1.0f) return;

    /* Enough chords that the curve reads as smooth at this size; the arc spans
     * roughly 28px, so 18 segments puts each chord well under 2px. */
    constexpr uint8_t SEGMENTS = 18;
    const float dir = (x2 >= x1) ? 1.0f : -1.0f;

    float px = static_cast<float>(x1);
    float py = static_cast<float>(baseY);
    for (uint8_t i = 1; i <= SEGMENTS; ++i) {
        const float t = static_cast<float>(PI) * i / SEGMENTS;   // 0..PI
        const float nx = cx - dir * cosf(t) * rx;
        const float ny = baseY - sinf(t) * height;
        // Two parallel chords give a 2px stroke without a thick-line helper.
        tft.drawLine(static_cast<int16_t>(px), static_cast<int16_t>(py),
                     static_cast<int16_t>(nx), static_cast<int16_t>(ny), color);
        tft.drawLine(static_cast<int16_t>(px), static_cast<int16_t>(py - 1),
                     static_cast<int16_t>(nx), static_cast<int16_t>(ny - 1), color);
        px = nx; py = ny;
    }

    if (arrowAtEnd) {
        // Small head at the landing point so the direction of travel is clear.
        const int16_t ax = static_cast<int16_t>(x2);
        const int16_t ay = static_cast<int16_t>(baseY);
        const int16_t back = static_cast<int16_t>(dir * 5);
        tft.drawLine(ax, ay, static_cast<int16_t>(ax - back), static_cast<int16_t>(ay - 5), color);
        tft.drawLine(ax, ay, static_cast<int16_t>(ax - back), static_cast<int16_t>(ay + 1), color);
    }
}

void drawTriangleShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint16_t color, bool filled) {
    const int16_t x0 = cx;
    const int16_t y0 = cy - radius;
    const int16_t x1 = cx - radius;
    const int16_t y1 = cy + radius;
    const int16_t x2 = cx + radius;
    const int16_t y2 = cy + radius;
    if (filled) {
        tft.fillTriangle(x0, y0, x1, y1, x2, y2, color);
    } else {
        tft.drawTriangle(x0, y0, x1, y1, x2, y2, color);
        tft.drawTriangle(x0, y0 + 1, x1 + 1, y1 - 1, x2 - 1, y2 - 1, color);
    }
}

void drawStarShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint16_t color, bool filled) {
    const int16_t inner = radius / 2;
    int16_t px[10];
    int16_t py[10];
    for (int i = 0; i < 10; ++i) {
        const float angle = -PI / 2.0f + i * PI / 5.0f;
        const int16_t rr = (i % 2 == 0) ? radius : inner;
        /* Rounded, not truncated: truncation pulls every point towards the
         * centre on the left and top only, so the arms came out uneven. */
        px[i] = cx + static_cast<int16_t>(lroundf(cosf(angle) * rr));
        py[i] = cy + static_cast<int16_t>(lroundf(sinf(angle) * rr));
    }
    if (filled) {
        /* A star is not convex, so it is filled from its centre, one
         * triangle per edge. It used to be a fan from the top point, whose
         * triangles crossed the notches between the arms and filled them
         * in: the "star" was a lumpy pentagon. */
        for (int i = 0; i < 10; ++i) {
            const int next = (i + 1) % 10;
            tft.fillTriangle(cx, cy, px[i], py[i], px[next], py[next], color);
        }
    }
    for (int i = 0; i < 10; ++i) {
        const int next = (i + 1) % 10;
        tft.drawLine(px[i], py[i], px[next], py[next], color);
    }
}

// ---------------------------------------------------------------------------
// map-n-flag image blitting
// ---------------------------------------------------------------------------
namespace {
// Widest thing we ever draw is max(flag width, map box) pixels.
constexpr int16_t MNF_MAX_ROW = (MNF_FLAG_WIDTH > MNF_MAP_BOX) ? MNF_FLAG_WIDTH : MNF_MAP_BOX;
}

/*
 * TFT_eSPI's pushPixels() sends the raw 16-bit values straight out; whether the
 * high or low byte goes first is governed by the swapBytes flag. Our buffers
 * hold host-order RGB565, so without swapBytes the panel reads the halves
 * transposed: red 0xF800 arrives as 0x00F8 (blue) and blue 0x001F as 0x1F00
 * (green). White survives, which is why only the coloured parts looked wrong.
 *
 * Save/restore rather than setting it globally, so we do not disturb any other
 * drawing code that relies on the current setting.
 */
/* Where a native-size image goes on the real panel.
 *
 * Artwork is never resampled: these are small bitmaps and stretching them by a
 * non-integer factor with no filtering turns a flag's stripes into ragged
 * steps. So the pixels keep their size and only the destination moves -- but
 * that destination has to be computed here, against the physical panel, for
 * two separate reasons.
 *
 * The blit is row by row, one scanline per setAddrWindow. Sent through a
 * scaling renderer each 1px row becomes 1.33px, so consecutive rows
 * alternately overlap and leave gaps and the image tears into bands. That is
 * the distortion; it is not a scaling artefact of the artwork but of the
 * addressing. Writing straight to the physical renderer keeps rows 1:1.
 *
 * And the image is CENTRED in the scaled rect rather than placed at a scaled
 * origin. Scaling the origin alone leaves it short of centre by a quarter of
 * its own width -- correct-looking on a board that does not scale, visibly
 * off on one that does.
 *
 * On a board whose panel is the canvas both scales are 1 and this returns
 * exactly the coordinates it was given. */
static void physicalImageOrigin(Ui::Renderer& tft, const Rect& r,
                                int16_t imgW, int16_t imgH,
                                Ui::Renderer** phys, int32_t* px, int32_t* py) {
    *phys = tft.physicalRenderer();
    const float sxAxis = tft.imageScaleX();
    const float syAxis = tft.imageScaleY();
    *px = static_cast<int32_t>(lroundf(tft.imageOriginX() + r.x * sxAxis + (r.w * sxAxis - imgW) / 2.0f));
    *py = static_cast<int32_t>(lroundf(tft.imageOriginY() + r.y * syAxis + (r.h * syAxis - imgH) / 2.0f));
}

void drawCountryImage(Ui::Renderer& tft, const void* img, int16_t x, int16_t y, uint16_t bgColor) {
    const mnf_img_t* im = static_cast<const mnf_img_t*>(img);
    if (im == nullptr) return;

    Ui::Renderer* phys = nullptr;
    int32_t px = 0;
    int32_t py = 0;
    physicalImageOrigin(tft, Rect{x, y, static_cast<int16_t>(im->w), static_cast<int16_t>(im->h)},
                        static_cast<int16_t>(im->w), static_cast<int16_t>(im->h), &phys, &px, &py);

    uint16_t row[MNF_MAX_ROW];
    const bool prevSwap = phys->getSwapBytes();
    phys->setSwapBytes(true);
    phys->startWrite();
    for (uint16_t yy = 0; yy < im->h; ++yy) {
        mnf_row_rgb565(im, yy, row, bgColor);
        phys->setAddrWindow(px, py + yy, im->w, 1);
        phys->pushPixels(row, im->w);
    }
    phys->endWrite();
    phys->setSwapBytes(prevSwap);
}

bool drawCountryImageCentred(Ui::Renderer& tft, const void* img, const Rect& r, uint16_t bgColor) {
    const mnf_img_t* im = static_cast<const mnf_img_t*>(img);
    if (im == nullptr) return false;
    drawCountryImage(tft, im,
                     static_cast<int16_t>(r.x + (r.w - im->w) / 2),
                     static_cast<int16_t>(r.y + (r.h - im->h) / 2), bgColor);
    return true;
}

bool drawCountryImageTinted(Ui::Renderer& tft, const void* img, const Rect& r,
                            uint16_t bgColor, uint16_t inkColor) {
    const mnf_img_t* im = static_cast<const mnf_img_t*>(img);
    if (im == nullptr) return false;

    Ui::Renderer* phys = nullptr;
    int32_t px = 0;
    int32_t py = 0;
    physicalImageOrigin(tft, r, static_cast<int16_t>(im->w), static_cast<int16_t>(im->h),
                        &phys, &px, &py);

    uint16_t row[MNF_MAX_ROW];
    const bool prevSwap = phys->getSwapBytes();
    phys->setSwapBytes(true);
    phys->startWrite();
    for (uint16_t yy = 0; yy < im->h; ++yy) {
        mnf_row_rgb565_tint(im, yy, row, bgColor, inkColor);
        phys->setAddrWindow(px, py + yy, im->w, 1);
        phys->pushPixels(row, im->w);
    }
    phys->endWrite();
    phys->setSwapBytes(prevSwap);
    return true;
}

/* Shared by the plain and the tinted scaled draws. `tinted` decodes each row
 * through mnf_row_rgb565_tint() in `inkColor`, as the native-size tinted draw
 * does, so the two scaled forms differ only in which decoder fills a row. */
static bool drawScaledImpl(Ui::Renderer& tft, const mnf_img_t* im, const Rect& r,
                           uint16_t bgColor, bool tinted, uint16_t inkColor,
                           uint8_t scale) {
    if (im == nullptr) return false;
    if (scale < 1) scale = 1;

    /* Cap the scale against the rect as it exists ON THE PANEL, not in canvas
     * units. The artwork is enlarged by whole-pixel replication, so a board
     * with a physically bigger rect can carry a bigger multiple -- which is
     * the one way this artwork gets larger at all, since it is never resampled.
     * On a board where the canvas is the panel both are the same number. */
    const int16_t availW = static_cast<int16_t>(r.w * tft.imageScaleX());
    const int16_t availH = static_cast<int16_t>(r.h * tft.imageScaleY());
    while (scale > 1 && (im->w * scale > availW || im->h * scale > availH)) --scale;
    const int16_t outW = static_cast<int16_t>(im->w * scale);
    const int16_t outH = static_cast<int16_t>(im->h * scale);

    uint16_t src[MNF_MAX_ROW];
    uint16_t dst[MNF_MAX_ROW * 3];   // scale is clamped to 3 by the rect check below
    if (scale == 1 || outW > static_cast<int16_t>(sizeof(dst) / sizeof(dst[0]))) {
        return tinted ? drawCountryImageTinted(tft, im, r, bgColor, inkColor)
                      : drawCountryImageCentred(tft, im, r, bgColor);
    }

    Ui::Renderer* phys = nullptr;
    int32_t px = 0;
    int32_t py = 0;
    physicalImageOrigin(tft, r, outW, outH, &phys, &px, &py);

    const bool prevSwap = phys->getSwapBytes();
    phys->setSwapBytes(true);
    phys->startWrite();
    for (uint16_t yy = 0; yy < im->h; ++yy) {
        if (tinted) mnf_row_rgb565_tint(im, yy, src, bgColor, inkColor);
        else        mnf_row_rgb565(im, yy, src, bgColor);
        for (uint16_t xx = 0; xx < im->w; ++xx) {
            for (uint8_t s = 0; s < scale; ++s) dst[xx * scale + s] = src[xx];
        }
        /* Integer row replication, straight to the panel: every output row is
         * a whole pixel tall, so the nearest-neighbour enlargement stays clean
         * instead of tearing the way a fractional row pitch does. */
        for (uint8_t s = 0; s < scale; ++s) {
            phys->setAddrWindow(px, py + yy * scale + s, outW, 1);
            phys->pushPixels(dst, outW);
        }
    }
    phys->endWrite();
    phys->setSwapBytes(prevSwap);
    return true;
}

bool drawCountryImageScaled(Ui::Renderer& tft, const void* img, const Rect& r,
                            uint16_t bgColor, uint8_t scale) {
    return drawScaledImpl(tft, static_cast<const mnf_img_t*>(img), r, bgColor,
                          false, 0, scale);
}

bool drawCountryImageTintedScaled(Ui::Renderer& tft, const void* img, const Rect& r,
                                  uint16_t bgColor, uint16_t inkColor, uint8_t scale) {
    return drawScaledImpl(tft, static_cast<const mnf_img_t*>(img), r, bgColor,
                          true, inkColor, scale);
}

}
