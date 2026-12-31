// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WifiApp.h"
#include <string.h>
#include <WiFi.h>
#include <esp_bt.h>
#include <esp_sntp.h>
#include "hal/Board.h"
#include "hal/Clock.h"
#include "hal/PhoneLink.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

const char WifiApp::KEYS_LOWER[4][11] = {
    "1234567890",
    "qwertyuiop",
    "asdfghjkl-",
    "zxcvbnm.@_"
};
const char WifiApp::KEYS_UPPER[4][11] = {
    "1234567890",
    "QWERTYUIOP",
    "ASDFGHJKL-",
    "ZXCVBNM.@_"
};
/* Symbol layer. The letter layers only carried  - . @ _  which is not
 * enough for a typical WPA passphrase. */
const char WifiApp::KEYS_SYMBOL[4][11] = {
    "1234567890",
    "!@#$%^&*()",
    "-_=+[]{};:",
    "'\",.<>/?~\\",
};

const char* WifiApp::title() const { return "Wi-Fi"; }

void WifiApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_NETWORK, "open wifi");
    /* Where the station is on demand it may be stopped; this screen scans
     * and joins, so it holds it up until end() (Board::holdWifi()). */
    host.board().holdWifi(true);
    phase_ = Phase::Idle;
    stopFor_ = Phase::Scanning;
    password_ = "";
    capsLock_ = false;
    showPassword_ = false;
    selectedNet_ = -1;
    listPage_ = 0;
    netCount_ = 0;
    connectOk_ = false;
    markFullDirty();
}

namespace {
/* The size this screen's geometry was authored against. */
constexpr int16_t WIFI_BASE_W = 320;
constexpr int16_t WIFI_BASE_H = 240;
/* The time zones: a heading, whose letters are 16 rows and 18 down to their
 * foot in Hindi, five rows of zones, and the buttons at 208. */
constexpr int16_t ZONE_HEAD_Y = 34, ZONE_Y = 54, ZONE_PITCH = 28, ZONE_H = 26;
static_assert(ZONE_HEAD_Y + 18 <= ZONE_Y && ZONE_Y + 4 * ZONE_PITCH + ZONE_H + 8 <= 208,
              "the zones stand on their heading or on the buttons");
}  // namespace

void WifiApp::syncPanel(GameHost& host) {
    panelW_ = static_cast<int16_t>(host.display().width());
    panelH_ = static_cast<int16_t>(host.display().height());
}

/* Map a rect from the design size onto the panel. Exact identity at 320x240. */
Rect WifiApp::baseRect(int16_t x, int16_t y, int16_t w, int16_t h) const {
    return Rect{static_cast<int16_t>(static_cast<int32_t>(x) * panelW_ / WIFI_BASE_W),
                static_cast<int16_t>(static_cast<int32_t>(y) * panelH_ / WIFI_BASE_H),
                static_cast<int16_t>(static_cast<int32_t>(w) * panelW_ / WIFI_BASE_W),
                static_cast<int16_t>(static_cast<int32_t>(h) * panelH_ / WIFI_BASE_H)};
}

int16_t WifiApp::baseX(int16_t x) const {
    return static_cast<int16_t>(static_cast<int32_t>(x) * panelW_ / WIFI_BASE_W);
}

int16_t WifiApp::baseY(int16_t y) const {
    return static_cast<int16_t>(static_cast<int32_t>(y) * panelH_ / WIFI_BASE_H);
}

Rect WifiApp::netRect(uint8_t slot) const {
    // 31px pitch keeps all five rows clear of the Prev/Back/Next row at y=206.
    return baseRect(8, static_cast<int16_t>(48 + slot * 31), 304, 29);
}

Rect WifiApp::zoneRect(uint8_t slot) const {
    return baseRect(8, static_cast<int16_t>(ZONE_Y + slot * ZONE_PITCH), 304, ZONE_H);
}

void WifiApp::update(GameHost& host, const TouchPoint& touch) {
    syncPanel(host);
    if (phase_ == Phase::Idle) {
        // Repaint when the link or sync state changes, so the badges and the
        // status line do not sit stale while the user watches them. And when
        // a join this screen was left in the middle of has been saved.
        const bool up = Ui::wifiUp();
        const bool sy = Clock::checked();
        const bool saved = host.board().hasWifiCredentials();
        if (up != lastUpShown_ || sy != lastSyncShown_ || saved != lastSavedShown_) {
            lastUpShown_ = up;
            lastSyncShown_ = sy;
            lastSavedShown_ = saved;
            markFullDirty();
        }
    }
    if (phase_ == Phase::Scanning) {
        if (!host.requireCapability(APP_CAP_NETWORK, "run wifi scan")) {
            phase_ = Phase::Idle;
            markFullDirty();
            return;
        }
        checkScan(host.board());
        return;
    }
    if (phase_ == Phase::Connecting) { checkConnect(host); return; }
    if (phase_ == Phase::Ask) { updateAsk(host, touch); return; }

    /* The keyboard came off with the keys left off: put them back. */
    if (phase_ == Phase::Keyboard && keypad_.lost()) {
        keyboardPainted_ = false;
        markFullDirty();
    }

    /* A keyboard types into the password and nowhere else, and never runs
     * the touch tests below, whose coordinates are stale on its frame. */
    const char typed = hostTypedChar(host);
    if (typed != 0) {
        if (phase_ == Phase::Keyboard &&
            host.requireCapability(APP_CAP_NETWORK, "change wifi settings")) {
            typePassword(host, typed);
        }
        return;
    }

    if (!touch.justPressed) return;
    if (!host.requireCapability(APP_CAP_NETWORK, "change wifi settings")) {
        return;
    }

    Board& board = host.board();

    if (phase_ == Phase::Idle) {
        // --- Wi-Fi section ---
        if (baseRect(14, 64, 140, 30).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) { startScan(host); return; }
        if (baseRect(166, 64, 140, 30).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && board.hasWifiCredentials()) {
            askForget_ = true;
            if (!askFirst("")) forget(host);
            return;
        }
        // --- Time section ---
        if (baseRect(14, 132, 140, 30).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            board.setNtpEnabled(!board.ntpEnabled()); markFullDirty(); return;
        }
        if (baseRect(166, 132, 140, 30).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            zonePage_ = static_cast<uint8_t>(board.tzZoneIndex() / 5);
            phase_ = Phase::TimeZone; markFullDirty(); return;
        }
        if (baseRect(14, 172, 140, 30).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (Ui::wifiUp() && board.ntpEnabled()) { board.syncTimeNow(); markFullDirty(); }
            return;
        }
        if (baseRect(166, 172, 140, 30).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) { host.openSettings(); return; }

    } else if (phase_ == Phase::List) {
        const uint8_t pages = max<uint8_t>(1, (netCount_ + 4) / 5);
        if (baseRect(8, 206, 84, 26).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && listPage_ > 0) {
            --listPage_; markFullDirty(); return;
        }
        if (baseRect(228, 206, 84, 26).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && listPage_ + 1 < pages) {
            ++listPage_; markFullDirty(); return;
        }
        if (baseRect(104, 206, 112, 26).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::Idle; rejoinSaved(host); markFullDirty(); return;
        }
        for (uint8_t slot = 0; slot < 5; ++slot) {
            const uint8_t idx = listPage_ * 5 + slot;
            if (idx >= netCount_) break;
            if (netRect(slot).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                /* Already on it: there is nothing to join, and a password
                 * typed here would be saved unchecked against it. */
                if (netIdx_[idx] == connectedNet_ && Ui::wifiUp()) {
                    phase_ = Phase::Idle; markFullDirty(); return;
                }
                selectedNet_ = netIdx_[idx];
                selectedSsid_ = WiFi.SSID(netIdx_[idx]);   // capture now, not at JOIN
                Serial.printf("[wifi] selected network %d\n", (int)selectedNet_);
                password_ = "";
                capsLock_ = false;
                showPassword_ = false;
                phase_ = Phase::Keyboard;
                keypad_.begin();
                markFullDirty();
                return;
            }
        }

    } else if (phase_ == Phase::Keyboard) {
        updatePassword(host, touch);

    } else if (phase_ == Phase::TimeZone) {
        const uint8_t n = Board::tzZoneCount();
        const uint8_t pages = static_cast<uint8_t>((n + 4) / 5);
        if (baseRect(8, 208, 90, 26).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && zonePage_ > 0) {
            --zonePage_; markFullDirty(); return;
        }
        if (baseRect(222, 208, 90, 26).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && zonePage_ + 1 < pages) {
            ++zonePage_; markFullDirty(); return;
        }
        if (baseRect(106, 208, 108, 26).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::Idle; markFullDirty(); return;
        }
        for (uint8_t slot = 0; slot < 5; ++slot) {
            const uint8_t idx = static_cast<uint8_t>(zonePage_ * 5 + slot);
            if (idx >= n) break;
            if (zoneRect(slot).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                board.setTzZoneIndex(idx);
                phase_ = Phase::Idle;
                markFullDirty();
                return;
            }
        }

    } else if (phase_ == Phase::Done) {
        phase_ = Phase::Idle; markFullDirty();
    }
}

/* WI-FI IS A FULL-REPAINT SCREEN, ON PURPOSE.
 *
 * Eight phases, each a different layout -- an idle summary, a scan, a network
 * list, a full on-screen keyboard, a connecting spinner, a result, a
 * timezone picker and a question -- and thirty places that ask for a repaint between them.
 * Almost every one of those is a phase change, where everything on the panel
 * is replaced anyway.
 *
 * The one candidate for a partial repaint is typing: a character changes the
 * password field and nothing else, while the keyboard beneath it is thirty-odd
 * keys that do not move. That is a real win and it is deliberately not taken
 * here. This screen has just had a four-and-a-half second blocking scan put
 * behind a watchdog guard, it is the least exercised screen in the firmware,
 * and it is the one where a stale row costs an owner their network. The
 * keyboard is recorded in the audit as the thing to do next, on its own, with
 * a device in hand.
 *
 * So the split below is a migration onto the base class's methods. Every
 * invalidation is now markFullDirty(), which is exactly what render() gave
 * them before by opening with Ui::clear(). */
void WifiApp::renderStatic(GameHost& host) {
    syncPanel(host);
    /* The panel is about to be wiped, so whatever the keyboard had on it is
     * gone: say so, or the first partial frame draws a field over a blank
     * screen and no keys. */
    keyboardPainted_ = false;
    Ui::clear(host.display());
    Ui::drawTopBar(host.board(), title());
}

void WifiApp::renderDynamic(GameHost& host) {
    syncPanel(host);
    Board& board = host.board();
    Ui::Renderer& tft = host.display();

    if (phase_ == Phase::Idle) {
        /* With nothing saved here, the network the console is on is still
         * worth naming: where the operating system owns the radio (Android,
         * Linux) it joined one of its own, and "No saved network" beside a
         * connected badge read as a fault. */
        const bool up = Ui::wifiUp();
        const bool saved = board.hasWifiCredentials();
        const String ssid = saved || !up ? board.wifiSsid() : WiFi.SSID();
        const bool hasCreds = saved && ssid.length() > 0;   // what Forget forgets

        // ---------- Wi-Fi ----------
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("WI-FI"), baseX(14), baseY(36), Ui::Type::Caption);
        /* The rule starts where it was drawn to, or past a longer word. */
        const int16_t wifiRule = max<int16_t>(
            baseX(52), static_cast<int16_t>(baseX(14) + tft.textWidth(tr("WI-FI"), Ui::Type::Caption) + 6));
        tft.drawFastHLine(wifiRule, baseY(41), static_cast<int16_t>(baseX(52 + 254) - wifiRule),
                          Ui::outline());

        tft.setTextColor(Ui::text(), Ui::bg());
        const String ssidText = hasCreds ? ssid : String(tr("No saved network"));
        tft.drawString(ssidText, baseX(14), baseY(48), Ui::Type::Text);
        /* Measured off the text it belongs to, exactly like the sync badge on
         * the TIME row below -- the same fault, fixed the same way. Pinned at
         * baseX(296) it sat alone against the right-hand edge with the whole
         * width of the row empty between it and the SSID, which reads as an
         * icon adrift rather than as this network's signal; it was reported
         * off the panel as "hanging in air", and it is plainly visible in
         * docs/screens/network-time.png, which is the check that should have
         * caught it. Portrait made it worse without causing it: baseX and
         * baseY stretch each axis independently, so the anchor moved a further
         * quarter left and a third down while the glyph stayed a fixed 15px.
         *
         * The badge is a fixed-size glyph, so it centres on the text's own
         * centre line rather than on a stretched y -- font 2 is 16px tall,
         * drawn here from a TL datum. Clamped at the right so a long SSID
         * cannot push it off the panel; the fan reaches cx +/- 8
         * and the not-connected slash cx +/- 7. */
        const int16_t ssidMidY = static_cast<int16_t>(baseY(48) + 8);
        const int16_t wifiBadgeLimit = static_cast<int16_t>(panelW_ - 8 - 7);
        const int16_t wifiBadgeCx =
            static_cast<int16_t>(baseX(14) + tft.textWidth(ssidText, Ui::Type::Text) + 14);
        Ui::drawWifiBadge(tft,
                          wifiBadgeCx < wifiBadgeLimit ? wifiBadgeCx : wifiBadgeLimit,
                          ssidMidY, Ui::bg());

        Ui::drawButton(tft, baseRect(14, 64, 140, 30), tr("Scan Wi-Fi"), Ui::accent(), Ui::outline(), Ui::onFill(Ui::accent()), false, Ui::Type::Text);
        Ui::drawButton(tft, baseRect(166, 64, 140, 30), hasCreds ? tr("Forget") : "---",
                       hasCreds ? Ui::panel() : Ui::surface(), Ui::outline(),
                       hasCreds ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

        // ---------- Time ----------
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("TIME"), baseX(14), baseY(104), Ui::Type::Caption);
        const int16_t timeRule = max<int16_t>(
            baseX(48), static_cast<int16_t>(baseX(14) + tft.textWidth(tr("TIME"), Ui::Type::Caption) + 6));
        tft.drawFastHLine(timeRule, baseY(109), static_cast<int16_t>(baseX(48 + 258) - timeRule),
                          Ui::outline());

        const bool synced = Clock::checked();
        // Date alongside the time: NTP delivers both, and seeing the date is
        // the quickest way to spot a clock that is wrong. One kept through a
        // restart has its date too; only the mark says it was checked.
        const String stamp = Clock::synced() ? (Clock::dateText() + "  " + Clock::timeText())
                                    : Clock::timeText();
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(stamp, baseX(14), baseY(116), Ui::Type::Text);

        /* Measured, so it lives in panel pixels -- the 14 it starts from is a
         * design-space origin and has to be mapped before the two are added,
         * or the badge lands short of the text it belongs to and the caption
         * lands on top of it. */
        const int16_t badgeX =
            static_cast<int16_t>(baseX(14) + tft.textWidth(stamp, Ui::Type::Text) + 12);
        Ui::drawSyncBadge(tft, badgeX, baseY(122), synced, Ui::bg());
        tft.setTextColor(Ui::readOn(synced ? Ui::success() : Ui::warning(), Ui::bg()), Ui::bg());
        tft.drawString(synced ? "" : (up ? tr("not synced") : tr("needs Wi-Fi")),
                       static_cast<int16_t>(badgeX + 12), baseY(116), Ui::Type::Text);

        char autoTime[64];
        snprintf(autoTime, sizeof(autoTime), tr("Auto time: %s"),
                 board.ntpEnabled() ? tr("On") : tr("Off"));
        Ui::drawButton(tft, baseRect(14, 132, 140, 30), autoTime,
                       board.ntpEnabled() ? Ui::goFill() : Ui::panel(),
                       Ui::outline(),
                       board.ntpEnabled() ? Ui::inkFor(Ui::goFill()) : Ui::text(), false, Ui::Type::Text);
        // Say "Auto" until a zone is picked by hand, rather than showing the
        // index-0 default ("UTC") as though it were a deliberate choice.
        Ui::drawButton(tft, baseRect(166, 132, 140, 30),
                       board.tzZoneChosen() ? tr(Board::tzZoneName(board.tzZoneIndex()))
                                            : tr("Zone: Auto"),
                       Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);

        const bool canSync = up && board.ntpEnabled();   // with the time off, nothing is asked
        Ui::drawButton(tft, baseRect(14, 172, 140, 30), tr("Sync now"),
                       canSync ? Ui::goFill() : Ui::surface(), Ui::outline(),
                       canSync ? Ui::inkFor(Ui::goFill()) : Ui::muted(), false, Ui::Type::Text);
        Ui::drawButton(tft, baseRect(166, 172, 140, 30), tr("Back"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);

        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        tft.drawString(board.tzAutoDetected() ? tr("Zone detected automatically")
                                              : tr("Tap the zone to change it"),
                       baseX(WIFI_BASE_W / 2), baseY(210), Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);

    } else if (phase_ == Phase::TimeZone) {
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        tft.drawString(tr("Choose your time zone"), baseX(8), baseY(ZONE_HEAD_Y), Ui::Type::Text);

        const uint8_t n = Board::tzZoneCount();
        const uint8_t current = board.tzZoneChosen() ? board.tzZoneIndex() : 0xFF;
        for (uint8_t slot = 0; slot < 5; ++slot) {
            const uint8_t idx = static_cast<uint8_t>(zonePage_ * 5 + slot);
            if (idx >= n) break;
            const Rect r = zoneRect(slot);
            const bool sel = (idx == current);
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, sel ? Ui::accent() : Ui::surface());
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
            tft.setTextColor(sel ? Ui::onFill(Ui::accent()) : Ui::text(),
                             sel ? Ui::accent() : Ui::surface());
            tft.setTextDatum(ML_DATUM);
            tft.drawString(tr(Board::tzZoneName(idx)), r.x + 10, r.y + r.h / 2, Ui::Type::Text);
        }

        const uint8_t pages = static_cast<uint8_t>((n + 4) / 5);
        Ui::drawPagerButton(tft, baseRect(8, 208, 90, 26), tr("Prev"), zonePage_ > 0);
        Ui::drawButton(tft, baseRect(106, 208, 108, 26), tr("Cancel"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
        Ui::drawPagerButton(tft, baseRect(222, 208, 90, 26), tr("Next"), zonePage_ + 1 < pages);

    } else if (phase_ == Phase::Scanning) {

        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        const uint32_t dots = (millis() / 450) % 4;
        String s = tr("Scanning");
        for (uint32_t i = 0; i < dots; ++i) s += '.';
        tft.drawString(s, baseX(WIFI_BASE_W / 2), baseY(90), Ui::Type::Display);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("Looking for networks"), baseX(WIFI_BASE_W / 2), baseY(130), Ui::Type::Text);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(tr("Please wait..."), baseX(WIFI_BASE_W / 2), baseY(160), Ui::Type::Text);
        markFullDirty(); // keep refreshing for animation

    } else if (phase_ == Phase::List) {
        // Header above list
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        char found[80];
        snprintf(found, sizeof(found), netCount_ == 0 ? tr("No networks found")
                                                      : tr("%d found - tap to connect"),
                 static_cast<int>(netCount_));
        tft.drawString(found, baseX(8), baseY(34), Ui::Type::Text);
        if (netCount_ == 0) {
            // -1 = still running, -2 = scan failed, 0 = radio saw nothing.
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.setTextDatum(TR_DATUM);
            snprintf(found, sizeof(found), tr("code %d"), static_cast<int>(lastScanCode_));
            tft.drawString(found, baseX(WIFI_BASE_W - 8), baseY(34), Ui::Type::Caption);
            tft.setTextDatum(TL_DATUM);
            tft.setTextColor(Ui::text(), Ui::bg());
            Ui::drawLabel(tft, baseRect(20, 96, 280, 20),
                          tr("2.4GHz only - a 5GHz-only network will not appear"),
                          Ui::muted(), Ui::Type::Text, Align::Center);
        }
        // Network rows starting below header
        for (uint8_t slot = 0; slot < 5; ++slot) {
            const uint8_t idx = listPage_ * 5 + slot;
            if (idx >= static_cast<uint8_t>(netCount_)) break;
            const Rect r = netRect(slot);
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
            tft.setTextColor(Ui::text(), Ui::surface());
            tft.setTextDatum(ML_DATUM);
            /* The network the console is on says so, and the name gives way
             * to the word rather than running under it. */
            const bool onIt = netIdx_[idx] == connectedNet_;
            const char* onItText = tr("Connected");
            const int16_t onItW = onIt ? static_cast<int16_t>(tft.textWidth(onItText, Ui::Type::Caption) + 12) : 0;
            char name[33];
            Ui::shortenInto(tft, WiFi.SSID(netIdx_[idx]).c_str(), name, sizeof(name),
                            static_cast<int16_t>(220 - onItW), Ui::Type::Text);
            tft.drawString(name, r.x + 8, r.y + r.h / 2, Ui::Type::Text);
            if (onIt) {
                tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
                tft.setTextDatum(MR_DATUM);
                tft.drawString(onItText, static_cast<int16_t>(r.x + r.w - 54), r.y + r.h / 2, Ui::Type::Caption);
                tft.setTextColor(Ui::text(), Ui::surface());
            }
            const int32_t rssi = WiFi.RSSI(netIdx_[idx]);
            const uint8_t bars = rssi > -55 ? 4 : (rssi > -70 ? 3 : (rssi > -80 ? 2 : 1));
            for (uint8_t b = 0; b < 4; ++b) {
                const int16_t bx = static_cast<int16_t>(r.x + r.w - 36 + b * 8);
                const int16_t bh = static_cast<int16_t>(4 + b * 4);
                tft.fillRect(bx, r.y + r.h - 2 - bh, 6, bh, b < bars ? Ui::success() : Ui::outline());
            }
            if (WiFi.encryptionType(netIdx_[idx]) != WIFI_AUTH_OPEN) {
                tft.setTextDatum(MR_DATUM);
                tft.drawString("*", static_cast<int16_t>(r.x + r.w - 42), r.y + r.h / 2, Ui::Type::Text);
            }
        }
        const uint8_t pages = max<uint8_t>(1, (netCount_ + 4) / 5);
        Ui::drawPagerButton(tft, baseRect(8, 206, 84, 26), tr("Prev"), listPage_ > 0);
        Ui::drawButton(tft, baseRect(104, 206, 112, 26), tr("Back"), Ui::panel(), Ui::outline(), Ui::text());
        Ui::drawPagerButton(tft, baseRect(228, 206, 84, 26), tr("Next"), listPage_ + 1 < pages);

    } else if (phase_ == Phase::Keyboard) {
        renderPassword(host);

    } else if (phase_ == Phase::Connecting) {
        const String ssid = selectedSsid_.length() ? selectedSsid_ : board.wifiSsid();
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(tr("Connecting to"), baseX(WIFI_BASE_W / 2), baseY(88), Ui::Type::Text);
        tft.drawString(ssid, baseX(WIFI_BASE_W / 2), baseY(112), Ui::Type::Display);
        const uint32_t dots = (millis() - connectStart_) / 500 % 4;
        String prog;
        for (uint32_t i = 0; i < dots + 1; ++i) prog += "...";
        tft.drawString(prog, baseX(WIFI_BASE_W / 2), baseY(152), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);   // wrapped text is placed from its left, whatever the lines above left behind
        Ui::drawWrappedText(tft, PhoneLink::leavingNote(), baseRect(20, 172, 280, 48), Ui::muted(), Ui::Type::Text,
                            Align::Center);
        markFullDirty();

    } else if (phase_ == Phase::Ask) {
        renderAsk(host);

    } else if (phase_ == Phase::Done) {
        tft.setTextColor(Ui::readOn(connectOk_ ? Ui::success() : Ui::error(), Ui::bg()), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(connectOk_ ? tr("Connected!") : tr("Connection failed"), baseX(WIFI_BASE_W / 2), baseY(96), Ui::Type::Display);
        /* A stack buffer rather than String concatenation: this is a render
         * path, and the memory rule counts every allocation made on one. */
        const bool saved = connectOk_ && saveReadback_.length() > 0;
        char line[96];
        const char* msg = connectOk_  ? tr("NOT saved - empty SSID")
                          : notFound_ ? tr("That network was not found.")
                                      : tr("Check the password, then try again.");
        if (saved) {
            snprintf(line, sizeof(line), tr("Saved: %s"), saveReadback_.c_str());
            msg = line;
        }
        tft.setTextColor(Ui::readOn(saved ? Ui::success() : Ui::error(), Ui::bg()), Ui::bg());
        tft.drawString(msg, baseX(WIFI_BASE_W / 2), baseY(122), Ui::Type::Text);
        if (connectOk_ && board.ntpEnabled()) {
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(tr("Clock sync started"), baseX(WIFI_BASE_W / 2), baseY(136), Ui::Type::Text);
        }
        /* A fill and an outline in the ground's own colour, under the words:
         * nothing to see, and somewhere for a key to press that is not the
         * header. */
        const Rect stop = returnRect();
        tft.fillRect(stop.x, stop.y, stop.w, stop.h, Ui::bg());
        tft.drawRect(stop.x, stop.y, stop.w, stop.h, Ui::bg());
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("Tap to return"), baseX(WIFI_BASE_W / 2), baseY(200), Ui::Type::Text);
    }
    tft.setTextDatum(TL_DATUM);
    nameNextStop(board);
}

Rect WifiApp::returnRect() const { return baseRect(80, 188, 160, 24); }

/* Where a key's selector stands as each phase comes up (issue 302): on what
 * goes on, or on the button that opened the phase just closed. Once a phase,
 * so turning a page of the list leaves it on Next. Never on Forget. */
void WifiApp::nameNextStop(Board& board) {
    if (phase_ == stopFor_) return;
    const Phase from = stopFor_;
    stopFor_ = phase_;
    const Rect scan = baseRect(14, 64, 140, 30);
    const Rect back = baseRect(166, 172, 140, 30);
    Rect to{0, 0, 0, 0};
    switch (phase_) {
        case Phase::Scanning:
        case Phase::Connecting:
            break;                                   // nothing to press yet
        case Phase::Idle:
            to = from == Phase::TimeZone               ? baseRect(166, 132, 140, 30)
                 : from == Phase::Done && connectOk_   ? back
                                                       : scan;
            break;
        case Phase::List: {
            to = netCount_ > 0 ? netRect(0) : baseRect(104, 206, 112, 26);
            for (uint8_t slot = 0; from == Phase::Keyboard && slot < 5; ++slot) {
                const uint8_t idx = static_cast<uint8_t>(listPage_ * 5 + slot);
                if (idx < netCount_ && netIdx_[idx] == selectedNet_) to = netRect(slot);
            }
            break;
        }
        case Phase::Keyboard:
            to = keypad_.hidden() ? baseRect(246, 208, 72, 24) : keyRect(0, 0);
            break;
        case Phase::Done:
            to = returnRect();
            break;
        case Phase::Ask:
            to = baseRect(14, 200, 140, 30);         // Not now
            break;
        case Phase::TimeZone: {
            const uint8_t current = board.tzZoneChosen() ? board.tzZoneIndex() : 0;
            to = zoneRect(current / 5 == zonePage_ ? current % 5 : 0);
            break;
        }
    }
    Ui::placeNextStop(to);
}
