// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SetupScreen.h"

#include "engine/NearbyPlay.h"
#include "engine/Savers.h"
#include "hal/BleBeacon.h"
#include "hal/BleScanner.h"
#include "hal/DevicePose.h"
#include "hal/HearNearby.h"
#include "hal/ScreenPin.h"
#include "ui/Lang.h"

using Lang::tr;

/* The steps that are one choice, or a page to read: language, welcome, which
 * way up, Wi-Fi, the time zone, sound, the screen, nearby play, naming the
 * consoles nearby, privacy and the last one. Each choice is made through the call the Settings screen
 * makes, so what is set here is what Settings shows. */

namespace {
/* Settings' own positions: the layout, plus half a turn, plus Auto where the
 * device can tell how it is held. */
constexpr uint8_t POSITIONS = 4;
constexpr uint8_t POSITION_AUTO = 4;

uint8_t positionNow(Board& board) {
    if (DevicePose::available() && board.autoRotate()) return POSITION_AUTO;
    return static_cast<uint8_t>((board.screenFlipped() ? 2 : 0) +
                                (board.layoutMode() == Board::LayoutMode::Vertical ? 1 : 0));
}

/* The n-th language this image carries. */
bool languageAt(uint8_t n, Lang::Id& out) {
    for (uint8_t i = 0; i < Lang::COUNT; ++i) {
        const Lang::Id id = static_cast<Lang::Id>(i);
        if (!Lang::available(id)) continue;
        if (n-- == 0) {
            out = id;
            return true;
        }
    }
    return false;
}

uint8_t languageCount() {
    uint8_t n = 0;
    Lang::Id id;
    while (languageAt(n, id)) ++n;
    return n;
}

/* Whether a network is set up -- one just chosen counts, unless it is given up
 * on -- and whether the console is on one. A computer or a tablet can be on
 * the system's own with none set up here. */
constexpr uint8_t WIFI_CHOSEN = 1;
constexpr uint8_t WIFI_UP = 2;
uint8_t wifiState(Board& board) {
    return static_cast<uint8_t>((board.wifiChosen() ? WIFI_CHOSEN : 0) | (Ui::wifiUp() ? WIFI_UP : 0));
}

constexpr uint32_t WIFI_LOOK_MS = 500;
/* The consoles heard are looked at as often as the network is. */
constexpr uint32_t PEER_LOOK_MS = 500;

/* Consoles heard just now, and how many of them have a name on this one.
 * Names are Board's RAM copy; nothing here reads storage or scores. */
void countPeers(Board& board, uint8_t& heard, uint8_t& named) {
    heard = NearbyPlay::peerCount();
    named = 0;
    for (uint8_t i = 0; i < heard; ++i) {
        const BleScan::Sighting seen = BleScan::at(i);
        if (seen.deviceId[0] != '\0' && board.peerName(seen.deviceId) != nullptr) ++named;
    }
}
constexpr int16_t STEP_W = Ui::LEVEL_BUTTON_W;   // the - and + beside a slider, as Settings'

/* The cells of the two steps with a slider on them. */
enum SoundCell : uint8_t { SOUND_ON, SOUND_OFF, SOUND_TEST, SOUND_LESS, SOUND_MORE, SOUND_CELLS };
/* Three rows: brightness, the theme, the screen saver -- the console's own,
 * which every player sees unless the administrator gives one their own in
 * Profiles. */
enum LookCell : uint8_t {
    LOOK_LESS, LOOK_MORE, LOOK_BACK, LOOK_NAME, LOOK_ON,
    LOOK_SAVER_BACK, LOOK_SAVER_NAME, LOOK_SAVER_ON, LOOK_CELLS
};
constexpr uint8_t LOOK_ROWS = 3;

void say(char* out, size_t cap, const char* words) { snprintf(out, cap, "%s", words); }

Rect leftEnd(const Rect& row) { return Rect{row.x, row.y, STEP_W, row.h}; }
Rect rightEnd(const Rect& row) {
    return Rect{static_cast<int16_t>(row.x + row.w - STEP_W), row.y, STEP_W, row.h};
}
Rect between(const Rect& row) {
    return Rect{static_cast<int16_t>(row.x + STEP_W + Ui::LEVEL_BUTTON_GAP), row.y,
                static_cast<int16_t>(row.w - 2 * (STEP_W + Ui::LEVEL_BUTTON_GAP)), row.h};
}
}   // namespace

void SetupScreen::stepWords(GameHost& host, Words& out) {
    Board& board = host.board();
    const char* headline = "";
    switch (step_) {
        case Step::Language:
            headline = tr("Choose a language");
            break;
        case Step::Welcome:
            headline = tr("Let's set it up");
            out.text[0] = tr("A few questions about the screen, a PIN, Wi-Fi, the players and their games. Any of them but the PIN can be skipped.");
            break;
        case Step::Orientation:
            headline = tr("Which way up?");
            out.text[0] = tr("Hold the console the way it will be used, and press the one that puts these words the right way up.");
            break;
        case Step::AdminName:
            headline = tr("Who looks after it?");
            out.text[0] = tr("The administrator sets up players and games and changes the settings. This is the name on that profile.");
            break;
        case Step::AdminPin:
            headline = tr("Lock the settings");
            out.text[0] = board.adminPin() == 0
                ? tr("Four digits, asked for before the settings or a player's games can be changed. It is 0000 now, the same as on every new console.")
                : tr("Four digits, asked for before the settings or a player's games can be changed. A PIN is set.");
            break;
        case Step::Wifi:
            headline = tr("Join Wi-Fi?");
            out.text[0] = tr("It is optional, and every game works without it. It sets the clock, and shows when there is a newer version.");
            break;
        case Step::TimeZone:
            headline = tr("Which time zone is it in?");
            break;
        case Step::Sound:
            headline = tr("How loud?");
            break;
        case Step::Look:
            headline = tr("Light and colours");
            break;
        case Step::Nearby:
            headline = tr("Play with others?");
            out.text[0] = tr("This uses Bluetooth, and stays off unless you switch it on. Consoles in the same room can then play board games together.");
            out.text[1] = tr("Anyone in range can see which game is open and the best score in it. No name is ever sent.");
            if (shownHear_ != HearNearby::Can::Hear) {
                /* On, and Android will not let it hear: that, in place of
                 * what has just been answered (issue 437). */
                out.text[0] = tr(HearNearby::words(HearNearby::Words::Why));
                out.text[1] = tr(HearNearby::words(HearNearby::Words::Never));
            }
            break;
        case Step::NearbyNames:
            headline = tr("Name the consoles nearby?");
            out.text[0] = tr("Give each console in the room a name of your own. Names stay on this console and are never sent.");
            out.text[1] = tr("A console is heard once Nearby play is on there too. Wait for one, or skip. Home comes back here.");
            break;
        case Step::Kiosk:
            /* The words are the platform's (hal/ScreenPin.h): a board, which
             * never asks this, carries none of them. */
            headline = tr(ScreenPin::words(ScreenPin::Words::Question));
            out.text[0] = tr(ScreenPin::words(ScreenPin::Words::WhatYesDoes));
            out.text[1] = tr(ScreenPin::words(ScreenPin::Words::WayOut));
            break;
        case Step::Privacy:
            headline = tr("What stays here");
            out.text[0] = board.bleBeaconEnabled() && NearbyPlay::enabled()
                ? tr("Names and levels stay on this console. No accounts, no ads, no tracking.")
                : tr("Names, scores and levels stay on this console. No accounts, no ads, no tracking.");
            out.text[1] = board.wifiChosen()
                ? tr("Wi-Fi gets the time, the time zone and the newest version number. It never sends a name.")
                : tr("With no Wi-Fi set up, it never goes online.");
            out.text[2] = !board.bleBeaconEnabled() ? tr("Bluetooth is off.")
                          : NearbyPlay::enabled()
                              ? tr("Bluetooth sends the game that is open and its best score, never a name.")
                              : tr("Bluetooth sends this console's own tag, never a name.");
            break;
        case Step::Finish:
            headline = tr("All set");
            out.text[0] = tr("Next, choose a profile. Set up again and the tour are in Settings, on the Admin tab.");
            if (board.adminPin() == 0) out.text[1] = tr("The administrator's PIN is still 0000.");
            break;
        case Step::Players:
        case Step::Games:
        case Step::Tour:
            break;
    }
    say(out.headline, sizeof(out.headline), headline);
}

bool SetupScreen::stepCell(GameHost& host, uint8_t i, Cell& out) {
    Board& board = host.board();
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());
    switch (step_) {
        case Step::Language: {
            Lang::Id id;
            if (!languageAt(i, id)) return false;
            const uint8_t cols = listCols(w);
            const uint8_t rows = static_cast<uint8_t>((languageCount() + cols - 1) / cols);
            out.r = gridRect(w, h, rows, static_cast<uint8_t>(i / cols), cols,
                             static_cast<uint8_t>(i % cols));
            out.style = id == Lang::current() ? Style::Chosen : Style::Plain;
            say(out.text, sizeof(out.text), Lang::ownName(id));
            return true;
        }
        case Step::Orientation: {
            const uint8_t count = DevicePose::available() ? POSITIONS + 1 : POSITIONS;
            if (i >= count) return false;
            const uint8_t rows = static_cast<uint8_t>((count + 1) / 2);
            out.r = gridRect(w, h, rows, static_cast<uint8_t>(i / 2), 2, static_cast<uint8_t>(i % 2));
            out.style = i == positionNow(board) ? Style::Chosen : Style::Plain;
            say(out.text, sizeof(out.text),
                i == POSITION_AUTO ? tr("Auto") : tr(Ui::orientationName((i & 1) != 0, (i & 2) != 0)));
            return true;
        }
        case Step::AdminName:
            if (i > 1) return false;
            out.r = gridRect(w, h, 2, i, 1, 0);
            if (i == 0) {
                out.style = Style::Field;
                board.copyProfileName(board.adminProfileIndex(), out.text, sizeof(out.text));
            } else {
                say(out.text, sizeof(out.text), tr("Change the name"));
            }
            return true;
        case Step::AdminPin:
            if (i > 0) return false;
            out.r = gridRect(w, h, 1, 0, 1, 0);
            say(out.text, sizeof(out.text),
                board.adminPin() == 0 ? tr("Choose a PIN") : tr("Change the PIN"));
            return true;
        case Step::Wifi:
            if (i > 1) return false;
            out.r = gridRect(w, h, 2, i, 1, 0);
            if (i == 0) {
                const uint8_t state = wifiState(board);
                out.style = Style::Field;
                say(out.text, sizeof(out.text), (state & WIFI_UP)       ? tr("Connected")
                                                : (state & WIFI_CHOSEN) ? tr("Set up, not connected")
                                                                        : tr("No network yet"));
            } else {
                say(out.text, sizeof(out.text), tr("Choose a network"));
            }
            return true;
        case Step::TimeZone: {
            const uint8_t cols = listCols(w);
            const uint8_t perPage = static_cast<uint8_t>(listRows(h, true) * cols);
            const uint8_t count = static_cast<uint8_t>(Board::tzZoneCount() + 1);
            if (i >= perPage) {
                return pagerCell(w, h, static_cast<uint8_t>(i - perPage), count, perPage, out);
            }
            const uint8_t item = static_cast<uint8_t>(page_ * perPage + i);
            out.r = listRect(w, i, cols);
            if (item >= count) {
                out.style = Style::Empty;
                return true;
            }
            const bool chosen = item == 0 ? !board.tzZoneChosen()
                                          : board.tzZoneChosen() && board.tzZoneIndex() == item - 1;
            out.style = chosen ? Style::Chosen : Style::Plain;
            say(out.text, sizeof(out.text),
                item == 0 ? tr("Automatic") : tr(Board::tzZoneName(static_cast<uint8_t>(item - 1))));
            return true;
        }
        case Step::Sound: {
            if (i >= SOUND_CELLS) return false;
            const bool on = board.soundEnabled();
            if (i <= SOUND_TEST) {
                out.r = gridRect(w, h, 2, 0, 3, i);
                out.style = i == SOUND_TEST       ? (on ? Style::Plain : Style::Off)
                            : (i == SOUND_ON) == on ? Style::Chosen
                                                    : Style::Plain;
                say(out.text, sizeof(out.text), i == SOUND_ON    ? tr("On")
                                                : i == SOUND_OFF ? tr("Mute")
                                                                 : tr("Test"));
                return true;
            }
            const Rect row = gridRect(w, h, 2, 1, 1, 0);
            out.r = i == SOUND_LESS ? leftEnd(row) : rightEnd(row);
            out.style = on ? Style::Plain : Style::Off;
            say(out.text, sizeof(out.text), i == SOUND_LESS ? "-" : "+");
            return true;
        }
        case Step::Look: {
            if (i >= LOOK_CELLS) return false;
            const Rect row = gridRect(w, h, LOOK_ROWS,
                                      i <= LOOK_MORE ? 0 : (i <= LOOK_ON ? 1 : 2), 1, 0);
            if (i == LOOK_NAME) {
                out.r = between(row);
                out.style = Style::Field;
                say(out.text, sizeof(out.text), tr(Ui::themeName(Ui::currentTheme())));
                return true;
            }
            if (i == LOOK_SAVER_NAME) {
                out.r = between(row);
                out.style = Style::Field;
                say(out.side, sizeof(out.side), tr("Saver"));
                say(out.text, sizeof(out.text),
                    tr(Savers::name(Savers::fromStored(board.saverStyle()))));
                return true;
            }
            const bool left = i == LOOK_LESS || i == LOOK_BACK || i == LOOK_SAVER_BACK;
            out.r = left ? leftEnd(row) : rightEnd(row);
            say(out.text, sizeof(out.text), i == LOOK_LESS   ? "-"
                                            : i == LOOK_MORE ? "+"
                                            : left           ? "<"
                                                             : ">");
            return true;
        }
        case Step::Nearby: {
            if (i == 2 && shownHear_ != HearNearby::Can::Hear) {
                out.r = gridRect(w, h, 2, 0, 1, 0);      // over Off and On, which stay put
                say(out.text, sizeof(out.text), tr(HearNearby::words(HearNearby::Words::Button)));
                return true;
            }
            if (i > 1) return false;
            const bool on = board.bleBeaconEnabled() && NearbyPlay::enabled();
            out.r = gridRect(w, h, 1, 0, 2, i);
            out.style = (i == 1) == on ? Style::Chosen : Style::Plain;
            say(out.text, sizeof(out.text), i == 0 ? tr("Off") : tr("On"));
            return true;
        }
        case Step::Kiosk: {
            if (i > 1) return false;
            const ScreenPin::Choice c = board.screenPinChoice();
            out.r = gridRect(w, h, 1, 0, 2, i);
            /* No is lit until Yes is chosen, as Nearby's Off is on a new
             * console: unanswered, the tablet is not pinned, so it is true. */
            out.style = (i == 1) == (c == ScreenPin::Choice::Yes) ? Style::Chosen : Style::Plain;
            say(out.text, sizeof(out.text), i == 0 ? tr("No") : tr("Yes"));
            return true;
        }
        case Step::NearbyNames:
            /* What is heard, and the way into Nearby's own naming, which
             * there is nothing to press for until a console is heard. */
            if (i > 1) return false;
            out.r = gridRect(w, h, 2, i, 1, 0);
            if (i == 0) {
                out.style = Style::Field;
                if (shownPeers_ == 0) {
                    say(out.text, sizeof(out.text),
                        NearbyPlay::active()      ? tr("Listening. No console heard yet.")
                        : BleBeacon::unavailable() ? tr("Bluetooth is not available.")
                        : shownHear_ != HearNearby::Can::Hear
                            ? tr(HearNearby::words(HearNearby::Words::Line))
                                                   : tr("Bluetooth is starting."));
                } else {
                    snprintf(out.text, sizeof(out.text), tr("Heard: %u. Named: %u."),
                             static_cast<unsigned>(shownPeers_), static_cast<unsigned>(shownNamed_));
                }
            } else if (shownPeers_ == 0 && shownHear_ != HearNearby::Can::Hear) {
                say(out.text, sizeof(out.text), tr(HearNearby::words(HearNearby::Words::Button)));
            } else {
                out.style = shownPeers_ == 0 ? Style::Off : Style::Plain;
                say(out.text, sizeof(out.text), tr("Name them"));
            }
            return true;
        case Step::Welcome:
        case Step::Privacy:
        case Step::Finish:
        case Step::Players:
        case Step::Games:
        case Step::Tour:
            break;
    }
    return false;
}

void SetupScreen::stepPress(GameHost& host, uint8_t i) {
    Board& board = host.board();
    switch (step_) {
        case Step::Language: {
            Lang::Id id;
            if (!languageAt(i, id)) return;
            board.setLanguage(static_cast<uint8_t>(id));
            Lang::setCurrent(id);
            board.beepOk();
            markFullDirty();        // every word on the screen
            return;
        }
        case Step::Orientation:
            chooseOrientation(host, i);
            return;
        case Step::AdminName:
            openName(host, board.adminProfileIndex());
            return;
        case Step::AdminPin:
            openPin(Pane::Pin);
            return;
        case Step::Wifi:
            want_ = Want::Wifi;
            return;
        case Step::TimeZone: {
            const uint8_t cols = listCols(static_cast<int16_t>(host.display().width()));
            const uint8_t perPage = static_cast<uint8_t>(
                listRows(static_cast<int16_t>(host.display().height()), true) * cols);
            if (i >= perPage) {
                turnPage(host, i == perPage + 2, static_cast<uint8_t>(Board::tzZoneCount() + 1),
                         perPage);
                return;
            }
            const uint8_t item = static_cast<uint8_t>(page_ * perPage + i);
            if (item == 0) {
                board.setTzAutomatic();
            } else {
                board.setTzZoneIndex(static_cast<uint8_t>(item - 1));
            }
            board.beepOk();
            markDirty();
            return;
        }
        case Step::Sound:
            if (i == SOUND_ON || i == SOUND_OFF) {
                board.setSoundEnabled(i == SOUND_ON);
                if (i == SOUND_ON) board.playSound(Sound::Select);
                shownSetting_ = headerSetting(board);
                headerChanged_ = true;      // the speaker up there says it too
                markDirty();
            } else if (i == SOUND_TEST) {
                board.playSound(Sound::Victory);
            } else if (!board.soundEnabled()) {
                host.beepError();       // a level nobody can hear is a guess
            } else {
                heldCell_ = i;
                repeat_.press(millis());
                stepSlider(host, i == SOUND_MORE, false);
            }
            return;
        case Step::Look:
            if (i == LOOK_LESS || i == LOOK_MORE) {
                heldCell_ = i;
                repeat_.press(millis());
                stepSlider(host, i == LOOK_MORE, false);
            } else if (i == LOOK_SAVER_BACK || i == LOOK_SAVER_ON || i == LOOK_SAVER_NAME) {
                constexpr uint8_t COUNT = static_cast<uint8_t>(Savers::Style::Count);
                const uint8_t now = static_cast<uint8_t>(Savers::fromStored(board.saverStyle()));
                board.setSaverStyle(static_cast<uint8_t>(
                    (now + (i == LOOK_SAVER_BACK ? COUNT - 1 : 1)) % COUNT));
                host.playSound(Sound::Tap);
                markDirty();            // the name's cell, nothing else moves
            } else {
                chooseTheme(host, i == LOOK_ON);
            }
            return;
        case Step::Nearby:
            if (i == 2) {
                host.playSound(Sound::Tap);
                HearNearby::fix();
                return;
            }
            /* Two switches in Settings, because Nearby rides on the beacon;
             * one question here, so both go on and both go off. */
            board.setBleBeaconEnabled(i == 1);
            NearbyPlay::setEnabled(board, i == 1);
            if (i == 1) HearNearby::switchedOn();
            board.beepOk();
            progressChanged_ = true;    // naming the consoles comes or goes
            markDirty();
            return;
        case Step::NearbyNames:
            if (i == 1 && shownPeers_ > 0) {
                want_ = Want::Nearby;
            } else if (i == 1 && shownHear_ != HearNearby::Can::Hear) {
                host.playSound(Sound::Tap);
                HearNearby::fix();
            }
            return;
        case Step::Kiosk:
            /* Stored as it is chosen, like every step, and acted on at once:
             * Yes asks Android to pin, and Android asks its own question. */
            board.setScreenPinChoice(i == 1 ? ScreenPin::Choice::Yes : ScreenPin::Choice::No);
            ScreenPin::pin(i == 1);
            board.beepOk();
            markDirty();
            return;
        default:
            return;
    }
}

/* The step's setting where the header has a control for the same one, and 0
 * on every other step. RAM copies, so it can be asked every frame. */
uint8_t SetupScreen::headerSetting(Board& board) const {
    if (step_ == Step::Sound) return board.soundEnabled() ? 1 : 0;
    return step_ == Step::Orientation ? positionNow(board) : 0;
}

void SetupScreen::chooseOrientation(GameHost& host, uint8_t position) {
    Board& board = host.board();
    if (position == POSITION_AUTO) {
        board.setAutoRotate(true);
    } else {
        if (DevicePose::available()) board.setAutoRotate(false);
        board.setLayoutMode((position & 1) ? Board::LayoutMode::Vertical
                                           : Board::LayoutMode::Horizontal);
        board.setScreenFlipped((position & 2) != 0);
    }
    shownSetting_ = headerSetting(board);
    board.beepOk();
    markDirty();
    host.applyOrientation();        // asks for the whole screen if it turns
}

void SetupScreen::chooseTheme(GameHost& host, bool on) {
    Board& board = host.board();
    constexpr uint8_t COUNT = static_cast<uint8_t>(Board::ThemeMode::Count);
    const uint8_t now = static_cast<uint8_t>(board.themeMode());
    const uint8_t next = static_cast<uint8_t>((now + (on ? 1 : COUNT - 1)) % COUNT);
    board.setThemeMode(static_cast<Board::ThemeMode>(next));
    Ui::setTheme(static_cast<Ui::Theme>(next));
    host.playSound(Sound::Tap);
    markFullDirty();
}

/* ---- the slider --------------------------------------------------------- */

bool SetupScreen::sliderRect(GameHost& host, Rect& out) const {
    if (!onStep(Step::Sound) && !onStep(Step::Look)) return false;
    out = between(gridRect(static_cast<int16_t>(host.display().width()),
                           static_cast<int16_t>(host.display().height()),
                           onStep(Step::Sound) ? 2 : LOOK_ROWS,
                           onStep(Step::Sound) ? 1 : 0, 1, 0));
    return true;
}

void SetupScreen::stepSlider(GameHost& host, bool up, bool held) {
    Board& board = host.board();
    if (onStep(Step::Sound)) {
        /* The new level, at the new level (LevelSlide::heard()). */
        if (LevelSlide::heard(board.stepVolume(up, held), held)) board.playSound(Sound::Coin);
    } else if (!board.stepBrightness(up, held)) {
        return;
    }
    markDirty();
}

bool SetupScreen::holdSlider(GameHost& host, const TouchPoint& touch) {
    if (heldCell_ == NO_CELL) return false;
    Cell c;
    const bool still = touch.down && (onStep(Step::Sound) || onStep(Step::Look)) &&
                       stepCell(host, heldCell_, c) && c.r.contains(touch.x, touch.y, TOUCH_HIT_SLOP);
    if (!still) {
        heldCell_ = NO_CELL;
        repeat_.release();
        return false;
    }
    if (touch.justPressed) return false;
    if (repeat_.due(millis())) {
        stepSlider(host, onStep(Step::Sound) ? heldCell_ == SOUND_MORE : heldCell_ == LOOK_MORE, true);
    }
    return true;
}

void SetupScreen::drawSlider(GameHost& host) {
    Rect r;
    if (!sliderRect(host, r)) return;
    Ui::Renderer& tft = host.display();
    Board& board = host.board();
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());     // the handle moves
    if (onStep(Step::Sound)) {
        Ui::drawSlider(tft, r, board.volume(), 0, Board::AUDIO_VOLUME_MAX);
    } else {
        Ui::drawSlider(tft, r, board.brightness(), Board::BRIGHTNESS_MIN);
    }
}

/* ---- Wi-Fi -------------------------------------------------------------- */

/* Consoles come into range on their own, so the step about naming them
 * looks twice a second, and repaints its two cells -- and Next, once a
 * console with a name has been heard -- only when the counts move.
 *
 * Nearby play can go off while the step is up, on the screen it opens or over
 * the cable. Then no console will ever be heard and the question is one this
 * console is not asked, so the setup goes on past it. */
void SetupScreen::watchPeers(GameHost& host) {
    const uint32_t now = millis();
    if (peerLookMs_ != 0 && now - peerLookMs_ < PEER_LOOK_MS) return;
    peerLookMs_ = now == 0 ? 1 : now;
    Board& board = host.board();
    const SetupFlow::Facts asks = facts(board);
    if (!SetupFlow::asked(step_, asks)) {
        go(host, SetupFlow::next(step_, asks));
        return;
    }
    uint8_t heard = 0;
    uint8_t named = 0;
    countPeers(board, heard, named);
    if (named > 0 && !namedSeen_) {
        namedSeen_ = true;
        footerChanged_ = true;
    }
    if (heard == shownPeers_ && named == shownNamed_ && !footerChanged_) return;
    shownPeers_ = heard;
    shownNamed_ = named;
    markDirty();
}

/* Whether Android lets this console hear the others, once Nearby is on. Its
 * switch is on another page and its question over this one, so it is looked
 * at every frame (kept for a second behind HearNearby) and the step says so
 * by itself when it changes. */
void SetupScreen::watchHearing(Board& board) {
    const HearNearby::Can now = board.bleBeaconEnabled() && NearbyPlay::enabled()
                                    ? HearNearby::now()
                                    : HearNearby::Can::Hear;
    if (now == shownHear_) return;
    shownHear_ = now;
    markFullDirty();     // the words, and a button that comes or goes
}

/* The network is joined in the background, so the line that says whether it
 * has been looks twice a second. */
void SetupScreen::watchWifi(GameHost& host) {
    const uint32_t now = millis();
    if (now - wifiLookMs_ < WIFI_LOOK_MS) return;
    wifiLookMs_ = now;
    const uint8_t state = wifiState(host.board());
    if (state == shownWifi_) return;
    if ((state == 0) != (shownWifi_ == 0)) footerChanged_ = true;    // Next dims, or can be pressed
    shownWifi_ = state;
    markDirty();
}
