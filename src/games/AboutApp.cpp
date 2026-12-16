// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AboutApp.h"
#include "AppVersion.h"
#include "FirmwareVersion.h"
#include "BuildStamp.h"
#include "UpdateChannel.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "hal/BleBeacon.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
/* The game list is paged straight out of the playable app registry. An earlier version kept
 * its own hand-written list and had quietly fallen six games behind, so nothing
 * here names a game directly.
 *
 * The radio page follows the same principle for the same reason: it reports
 * what the radios are actually doing rather than repeating a claim someone
 * typed once. A privacy statement that has drifted from the hardware is worse
 * than no statement at all, because it is believed. */
constexpr uint8_t GAMES_PER_PAGE = 7;
constexpr uint8_t GAME_PAGES =
    (playableAppCount() + GAMES_PER_PAGE - 1) / GAMES_PER_PAGE;
constexpr uint8_t PAGE_INTRO = 0;
constexpr uint8_t PAGE_FIRST_GAME = 1;
/* The controls page exists only where there is a control to describe. A board
 * whose profile wires no BOOT key does not get a page explaining a key it does
 * not have -- the same derive-do-not-restate rule as the game list, applied to
 * hardware: ask the profile rather than typing in what this board has. */
constexpr uint8_t CONTROLS_PAGES = BOARD.hasBootButton() ? 1 : 0;
constexpr uint8_t PAGE_CONTROLS = PAGE_FIRST_GAME + GAME_PAGES;
/* The modules page likewise exists only on a board that takes plug-in
 * modules, and what it lists is the module table, read at render time. */
constexpr uint8_t MODULE_PAGES = GUME_HAS_ATTAKY_MODULES ? 1 : 0;
constexpr uint8_t PAGE_MODULES = PAGE_CONTROLS + CONTROLS_PAGES;
constexpr uint8_t PAGE_RADIOS = PAGE_MODULES + MODULE_PAGES;
/* What the radio page's Wi-Fi lines asked, kept: the traffic log. Right
 * after it, because it is the same subject -- what goes out -- seen from the
 * other end. */
constexpr uint8_t PAGE_TRAFFIC = PAGE_RADIOS + 1;
/* And then what the radio LEAVES BEHIND, which is the question the radio page
 * raises and does not answer: the network password is kept on the device. It
 * is two pages because it is two things -- what is true, and what the owner is
 * accepting by using it -- and because eight font-1 lines is what a page
 * holds. */
constexpr uint8_t PAGE_PASSWORD = PAGE_TRAFFIC + 1;
constexpr uint8_t PAGE_WARRANTY = PAGE_PASSWORD + 1;
constexpr uint8_t PAGE_CREDITS = PAGE_WARRANTY + 1;
/* The build stamp gets a page of its own rather than a line on the intro.
 * The intro page already runs to y=190 and the panel bottom is y=196 in
 * landscape, so there is no room there -- and this is the page somebody is
 * sent to when a bug report needs to say which firmware is on the board,
 * which is easier to describe as "the last page of About" than as a line
 * part-way down the first one. */
constexpr uint8_t PAGE_BUILD = PAGE_CREDITS + 1;
/* And then, right after "which firmware is this", the other half of the same
 * question: is there a newer one. They are deliberately adjacent -- somebody
 * reading a version number is usually asking one of the two. */
constexpr uint8_t PAGE_UPDATES = PAGE_BUILD + 1;
constexpr uint8_t PAGE_COUNT = PAGE_UPDATES + 1;

constexpr int16_t PANEL_TOP = 38;
constexpr int16_t FOOTER_H = 44;
}

const char* AboutApp::title() const {
    return "About";
}

void AboutApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_DEVICE_STATUS, "open about");
    page_ = 0;
    markFullDirty();
}

/* About is a system app, so it lays out against the live screen size rather
 * than SCREEN_WIDTH/SCREEN_HEIGHT and works in either orientation. */
Rect AboutApp::panelRect(int16_t w, int16_t h) const {
    return Rect{10, PANEL_TOP, static_cast<int16_t>(w - 20),
                static_cast<int16_t>(h - PANEL_TOP - FOOTER_H)};
}

Rect AboutApp::prevRect(int16_t w, int16_t h) const {
    (void)w;
    return Rect{12, static_cast<int16_t>(h - 34), 92, 28};
}

Rect AboutApp::nextRect(int16_t w, int16_t h) const {
    return Rect{static_cast<int16_t>(w - 104), static_cast<int16_t>(h - 34), 92, 28};
}

void AboutApp::drawLine(Ui::Renderer& tft, int16_t y, const String& text, uint8_t font) const {
    tft.drawString(Ui::fitted(tft, text, static_cast<int16_t>(tft.width() - 28), font),
                   14, y, font);
}

/* A font-1 paragraph, one string so that a translation can break where it
 * likes; returns where the next one starts. */
int16_t AboutApp::paragraph(Ui::Renderer& tft, int16_t y, const char* text) const {
    return static_cast<int16_t>(
        Ui::drawLines(tft, text, 14, y, static_cast<int16_t>(tft.width() - 28), 14) + 4);
}

void AboutApp::update(GameHost& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    const int16_t w = host.display().width();
    const int16_t h = host.display().height();
    if (prevRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ > 0) {
        --page_;
        markFullDirty();
        return;
    }
    if (nextRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ + 1 < PAGE_COUNT) {
        ++page_;
        markFullDirty();
    }
}

/* The product name and the copyright are two separate facts here, and the
 * intro page is the one screen an owner reads to learn either. Braino! is the
 * console; GoodTime Micro Company still owns it. Both come from AppVersion.h --
 * this page must not be where either gets re-typed. */
void AboutApp::renderIntro(Ui::Renderer& tft) {
    /* The mark itself. This page is the one place an owner reads to learn what
     * the console is called, so it shows them the thing on the case rather
     * than the name set in the UI font.
     *
     * THE SMALL WORDMARK, because this line was font 2 and the next line sits
     * 22px below it. The 26px variant is for a font-4 heading; drawn here it
     * ran to y=74 and the copyright line at y=70 painted its own background
     * over the bottom of the letters -- which reads as a logo with its feet
     * cut off. Match the mark to the row it replaces, not to the page. */
    Ui::drawLogo(tft,
                 static_cast<int16_t>(14 + Ui::logoCentre(Ui::Logo::WordSmall)),
                 static_cast<int16_t>(48 + Ui::logoHeight(Ui::Logo::WordSmall) / 2),
                 Ui::text(), Ui::Logo::WordSmall);
    /* And the brain, in the corner the text does not reach. The lines on this
     * page run to about x=210 at their longest, so the icon sits to the right
     * of them rather than above or below: it costs the page no rows, which is
     * what it has none of. */
    Ui::drawLogo(tft,
                 static_cast<int16_t>(tft.width() - 20 -
                                      Ui::logoWidth(Ui::Logo::IconBig) / 2),
                 static_cast<int16_t>(52 + Ui::logoHeight(Ui::Logo::IconBig) / 2),
                 Ui::muted(), Ui::Logo::IconBig);
    char line[96];
    snprintf(line, sizeof(line), tr("Educational games for %s."), BOARD_NAME);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 70, BRAINO_COPYRIGHT, 1);
    drawLine(tft, 84, String(line), 1);
    drawLine(tft, 98, tr("Copyright 2026."), 1);
    tft.setTextColor(Ui::text(), Ui::surface());
    /* The whole version, device part included: a dropped "Version " is
     * better than a version cut short, which is what fitted() would do to
     * a snapshot in portrait. */
    snprintf(line, sizeof(line), tr("Version %s"), FIRMWARE_VERSION);
    drawLine(tft, 116, tft.textWidth(line, 2) <= tft.width() - 28 ? line : FIRMWARE_VERSION, 2);
    snprintf(line, sizeof(line), tr("%u games built in"),
             static_cast<unsigned>(playableAppCount()));
    /* Three rows up where the line below stands taller than its cell: its
     * ground would take the feet off these words. */
    drawLine(tft, Lang::tall() ? 137 : 140, line, 2);
    tft.setTextColor(Ui::muted(), Ui::surface());
    /* The last three sit clear of the panel's bottom edge, which is at
     * y=196 in landscape (PANEL_TOP + h - PANEL_TOP - FOOTER_H). At 190 the
     * final line overflowed it by two pixels and read as cut off. */
    drawLine(tft, 156, tr("195 flags and 50 US states, stored."), 1);
    /* PLAYING ACROSS CONSOLES IS CALLED EXPERIMENTAL, ON THE DEVICE.
     *
     * It is the one thing shipped here that has not been exercised end to end
     * on two boards since the defects in it were fixed -- the changelog has
     * carried that check over three releases now. Saying so where the owner
     * reads it is the honest way to ship it: a feature that sometimes does not
     * connect is a disappointment when it was promised and a curiosity when it
     * was labelled.
     *
     * Two consoles is the claim being qualified, not the radio. The beacon,
     * the Nearby list and a poke are all mature; it is invitations, turns and
     * acks between two devices that are new enough to say this about. Take the
     * line out when that check has actually been run, and not before. */
    drawLine(tft, 170, tr("Two-console play: experimental."), 1);
    drawLine(tft, 184, tr("Up to 5 players, plus a Guest."), 1);
}

void AboutApp::renderGames(Ui::Renderer& tft, int16_t w) {
    const uint8_t start = static_cast<uint8_t>((page_ - PAGE_FIRST_GAME) * GAMES_PER_PAGE);
    /* Blurbs start at a fraction of the width, not a fixed 118px, so the column
     * does not run off the edge of a 240px portrait screen. */
    const int16_t blurbX = max<int16_t>(100, static_cast<int16_t>((w * 37) / 100));
    const int16_t blurbMaxW = static_cast<int16_t>(w - blurbX - 16);

    for (uint8_t i = 0; i < GAMES_PER_PAGE; ++i) {
        const uint8_t idx = static_cast<uint8_t>(start + i);
        if (idx >= playableAppCount()) break;
        const int16_t y = static_cast<int16_t>(48 + i * 21);
        const AppDefinition& app = playableAppAt(idx);

        tft.setTextColor(Ui::text(), Ui::surface());
        tft.drawString(Ui::fitted(tft, tr(app.title()),
                                  static_cast<int16_t>(blurbX - 20), 2), 14, y, 2);
        tft.setTextColor(Ui::muted(), Ui::surface());
        tft.drawString(Ui::fitted(tft, tr(app.blurb()), blurbMaxW, 1),
                       blurbX, static_cast<int16_t>(y + 4), 1);
    }
}

/* Everything on this page is read from the running system. Nothing here is a
 * claim that can quietly stop being true. */
void AboutApp::renderRadios(Ui::Renderer& tft, Board& board) {
    drawLine(tft, 48, tr("What the radios do"), 2);

    const bool wifiCreds = board.hasWifiCredentials();
    char syncLine[96];
    if (board.ntpEnabled()) {
        snprintf(syncLine, sizeof(syncLine), tr("Wi-Fi: clock only; sync every %uh."),
                 static_cast<unsigned>(board.ntpResyncHours()));
    } else {
        snprintf(syncLine, sizeof(syncLine), "%s", tr("Wi-Fi: clock sync is off."));
    }
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 74, syncLine, 1);
    drawLine(tft, 88, board.tzZoneChosen()
                         ? tr("No time-zone web lookup.")
                         : tr("Plus one-off time-zone lookup."), 1);
    tft.setTextColor(wifiCreds ? Ui::text() : Ui::muted(), Ui::surface());
    drawLine(tft, 104, wifiCreds ? (board.isWifiConnected() ? tr("Now: connected")
                                                            : tr("Now: set up, not connected"))
                                 : tr("Now: no network set up"), 1);

    const BleBeacon::Advertisement& cfg = BleBeacon::configured();
    const bool onAir = BleBeacon::active();
    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 126, tr("Bluetooth beacon"), 2);
    tft.setTextColor(onAir ? Ui::warning() : Ui::success(), Ui::surface());
    snprintf(syncLine, sizeof(syncLine), tr("Now: broadcasting %s"), cfg.deviceName);
    drawLine(tft, 150, onAir ? syncLine : tr("Now: off, broadcasting nothing"), 1);

    /* Nearby play adds two fields to that beacon, so this page reads the
     * beacon's own flag rather than restating a list that was written before
     * the feature existed. A privacy claim that has drifted from the hardware
     * is worse than no claim, because it is believed. */
    tft.setTextColor(cfg.sharesActivity ? Ui::warning() : Ui::muted(), Ui::surface());
    drawLine(tft, 166, cfg.sharesActivity
                 ? tr("Nearby on: game + best score.")
                 : tr("Nearby off: no game, no score."), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 180, cfg.sharesActivity
                 ? tr("No name, no profile, no location.")
                 : tr("Never sent: names, scores, progress."), 1);
}

/* THE RECORD OF WHAT WAS ASKED, said where the owner reads about the radios.
 * The count is read from the log itself, so it is what System Info's Traffic
 * tab lists; the rest is what hal/TrafficLog.h keeps and does not keep, and
 * must be re-read if that changes. */
void AboutApp::renderTraffic(Ui::Renderer& tft, Board& board) {
    drawLine(tft, 48, tr("What it asked the internet"), 2);
    tft.setTextColor(Ui::muted(), Ui::surface());
    int16_t y = paragraph(tft, 74, tr("Each time query, time-zone\nlookup and update check of the\n"
                                      "last 31 days is kept here."));

    const Traffic::Log& log = board.trafficLog();
    uint32_t requests = 0;
    for (uint8_t i = 0; i < log.count(); ++i) requests += log.newest(i).count;
    char now[96];
    if (requests == 0) {
        snprintf(now, sizeof(now), "%s", tr("Now: none kept"));
    } else {
        snprintf(now, sizeof(now), requests == 1 ? tr("Now: %lu request kept")
                                                 : tr("Now: %lu requests kept"),
                 static_cast<unsigned long>(requests));
    }
    tft.setTextColor(Ui::text(), Ui::surface());
    y = paragraph(tft, y, now);

    tft.setTextColor(Ui::muted(), Ui::surface());
    y = paragraph(tft, y, tr("It is never sent. It keeps no IP\naddress, network name or place."));
    paragraph(tft, static_cast<int16_t>(y + 2),
              tr("An administrator can read it in\nSystem Info, on the Traffic tab."));
}

/* What the physical keys do -- which is the one thing About cannot leave to the
 * launcher to explain, because there is nothing on screen to point at. A key
 * nobody knows about is the same as no key.
 *
 * RESET is named here despite doing nothing of ours, because an owner looking
 * at two identical buttons will press both and deserves to know why only one
 * of them appears to work. */
/* WHERE THE WI-FI PASSWORD LIVES, said on the device rather than only in a
 * README nobody reads on a phone.
 *
 * It says "nearly every ESP32 project" deliberately. This is not a defect of
 * this firmware to be apologised for: an ESP32 keeps its settings in plain
 * flash, its download mode will read that flash back over USB, and neither
 * the Arduino toolchain nor most projects built on it turn either off. An
 * owner who knows that can choose a network they do not mind sharing, which
 * is worth more than a reassurance would be. */
void AboutApp::renderPassword(Ui::Renderer& tft) {
    drawLine(tft, 48, tr("The Wi-Fi password"), 2);
    tft.setTextColor(Ui::text(), Ui::surface());
    int16_t y = paragraph(tft, 74, tr("Kept in this device's memory\nas plain text, not encrypted."));
    tft.setTextColor(Ui::muted(), Ui::surface());
    y = paragraph(tft, y, tr("Anyone holding the device with\na USB cable can read it. Over\n"
                             "the air, nobody can."));
    paragraph(tft, y, tr("This is how nearly every ESP32\ndevice works, open source or\n"
                         "not. It is not specific to us."));
}

/* The second half, and the one that is a statement rather than a fact: what
 * the owner is accepting. It is the licence's own position -- GPL-3.0 section
 * 15 disclaims warranty and 16 disclaims liability -- said in words a parent
 * reads rather than as a clause reference. */
void AboutApp::renderWarranty(Ui::Renderer& tft) {
    drawLine(tft, 48, tr("Use it knowing this"), 2);
    tft.setTextColor(Ui::text(), Ui::surface());
    const int16_t y = paragraph(tft, 74, tr("Use a network you would not\n"
                                            "mind sharing: a phone hotspot,\nor a guest network."));
    tft.setTextColor(Ui::muted(), Ui::surface());
    paragraph(tft, y, tr("This console is provided as is,\nwith no warranty and no\n"
                         "responsibility accepted for any\nloss or damage. Using it means\n"
                         "accepting that, and the risk\ndescribed here."));
}

void AboutApp::renderControls(Ui::Renderer& tft) {
    drawLine(tft, 48, tr("The buttons on the board"), 2);
    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 76, tr("BOOT  goes back to the menu."), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    int16_t y = paragraph(tft, 90, tr("It also wakes the screen, just\nas touching it does."));
    paragraph(tft, static_cast<int16_t>(y + 2),
              tr("Everything it does can be done\nby touch as well."));
    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 158, tr("RESET  restarts the console."), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    y = paragraph(tft, 172, tr("Scores and settings are kept."));
    paragraph(tft, y, tr("Neither button erases anything."));
}

void AboutApp::renderCredits(Ui::Renderer& tft) {
    drawLine(tft, 48, tr("Artwork credits"), 2);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 74, tr("Flags: lipis/flag-icons (MIT)."), 1);
    drawLine(tft, 88, tr("State flags: fonttools/region-flags."), 1);
    drawLine(tft, 102, tr("State outlines: Natural Earth."), 1);
    drawLine(tft, 116, tr("Capitals: mledoze/countries (ODbL)."), 1);
    /* This page used to make an absolute claim of network silence, which the
     * radio page two Prevs back disproves live on the same device: Wi-Fi
     * reaches an NTP server, the time-zone lookup reaches ip-api.com, and the
     * beacon broadcasts once it is switched on. A claim the firmware itself
     * contradicts is worse than no claim, because it is the one a player
     * believes. So point at the page that reads the real state rather than
     * restating a promise here -- the same derive-do-not-restate rule as the
     * game list. tools/check_privacy.py now fails on the absolute forms. */
    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 142, tr("No accounts. No tracking."), 1);
    drawLine(tft, 156, tr("See \"What the radios do\"."), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    paragraph(tft, 176, tr("Scores and progress live in this\ndevice's own memory."));
}

/* Every value here is read from BuildStamp, which reads it from the build. The
 * same rule as the game list and the radio page: a commit typed into a screen
 * is a commit that will be wrong by the next build, and a build stamp nobody
 * can trust is worse than none -- its whole job is to be believed when someone
 * is trying to work out what is on the board.
 *
 * "unknown" is shown plainly rather than hidden. A build from a source tarball
 * has no git to ask, and saying so is the honest answer. */
void AboutApp::renderBuild(Ui::Renderer& tft) {
    drawLine(tft, 48, tr("This build"), 2);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 74, tr("Which firmware is on this device."), 1);

    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 96, tr("Branch"), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 110, BuildStamp::branch(), 2);

    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 134, tr("Commit"), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 148, BuildStamp::commit(), 2);

    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 172, tr("Built"), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 186, BuildStamp::builtAt(), 1);
}

/* What is installed, what the last check saw, and where a person goes to do
 * something about it.
 *
 * Everything here is read from the device: FIRMWARE_VERSION for the installed
 * build, the stored result of the last check for the available one, and
 * BRAINO_UPDATE_PAGE_URL -- compiled in -- for the address. The manifest has no
 * field for that address and must never be given one; a response that could
 * choose where to send a young player is a different and much worse thing than a
 * response that can only be wrong about a number. See include/UpdateChannel.h.
 *
 * The privacy sentence at the bottom is exact, not reassuring. The device does
 * make a request, so any absolute phrasing here -- the sort check_privacy.py
 * exists to catch -- would be a claim that is believed and is false. What is
 * true is narrower and worth stating precisely: the request carries nothing
 * about this device, not its version, not its board, not a profile. That is
 * what the line says, and it should not be rounded up. */
void AboutApp::renderUpdates(Ui::Renderer& tft, Board& board) {
    drawLine(tft, 48, tr("Updates"), 2);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 74, tr("Braino does not update itself."), 1);

    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 94, tr("Installed"), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    drawLine(tft, 108, FIRMWARE_VERSION, 2);

    tft.setTextColor(Ui::text(), Ui::surface());
    drawLine(tft, 132, tr("Latest available"), 1);
    tft.setTextColor(Ui::muted(), Ui::surface());
    if (!board.updateCheckEnabled()) {
        drawLine(tft, 146, tr("Checking is switched off"), 1);
    } else if (board.latestKnownVersion()[0] == '\0') {
        drawLine(tft, 146, tr("Not checked yet"), 1);
    } else {
        drawLine(tft, 146, board.latestKnownVersion(), 2);
    }

    if (board.updateAvailable()) {
        tft.setTextColor(Ui::text(), Ui::surface());
        drawLine(tft, 170, tr("Get it from"), 1);
        tft.setTextColor(Ui::muted(), Ui::surface());
        drawLine(tft, 184, BRAINO_UPDATE_PAGE_URL, 1);
    } else {
        tft.setTextColor(Ui::muted(), Ui::surface());
        paragraph(tft, 172, tr("The check sends nothing about\n"
                               "this device -- not even its version."));
    }
}

void AboutApp::render(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Rect panel = panelRect(w, h);

    Ui::clear(tft);
    Ui::drawTopBar(board, title());

    tft.fillRoundRect(panel.x, panel.y, panel.w, panel.h, 6, Ui::surface());
    tft.drawRoundRect(panel.x, panel.y, panel.w, panel.h, 6, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(TL_DATUM);

    if (page_ == PAGE_INTRO) {
        renderIntro(tft);
    /* Ahead of the game-page range, which is "everything below PAGE_RADIOS"
     * and would otherwise swallow this one. */
    } else if (CONTROLS_PAGES != 0 && page_ == PAGE_CONTROLS) {
        renderControls(tft);
    } else if (MODULE_PAGES != 0 && page_ == PAGE_MODULES) {
        renderModules(tft);
    } else if (page_ < PAGE_RADIOS) {
        renderGames(tft, w);
    } else if (page_ == PAGE_RADIOS) {
        renderRadios(tft, board);
    } else if (page_ == PAGE_TRAFFIC) {
        renderTraffic(tft, board);
    } else if (page_ == PAGE_PASSWORD) {
        renderPassword(tft);
    } else if (page_ == PAGE_WARRANTY) {
        renderWarranty(tft);
    } else if (page_ == PAGE_UPDATES) {
        renderUpdates(tft, board);
    } else if (page_ == PAGE_CREDITS) {
        renderCredits(tft);
    } else {
        renderBuild(tft);
    }

    Ui::drawPagerButton(tft, prevRect(w, h), tr("Prev"), page_ > 0);
    Ui::drawPagerButton(tft, nextRect(w, h), tr("Next"), page_ + 1 < PAGE_COUNT);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(String(page_ + 1) + "/" + PAGE_COUNT,
                   static_cast<int16_t>(w / 2), static_cast<int16_t>(h - 20), 2);
    tft.setTextDatum(TL_DATUM);
}
