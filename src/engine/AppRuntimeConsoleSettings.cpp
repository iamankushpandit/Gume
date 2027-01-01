// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "engine/ConsoleText.h"
#include "engine/NearbyPlay.h"
#include "engine/Savers.h"
#include "hal/DevicePose.h"
#include "hal/ScreenPin.h"
#include "hal/ScreenTurns.h"
#include "hal/SoundSets.h"
#include "hal/SystemSuspend.h"
#include "ui/Lang.h"

using namespace ConsoleText;

/* DEVICE SETTINGS OVER THE CONSOLE: ONE TABLE, READ AND UPDATE.
 *
 * Settings are not rows that come and go, so their CRUD is Read and Update:
 * `get` reports every key (or one, with the values it accepts) and `set`
 * changes one. Every row is a setting some screen already offers -- Settings
 * or Wi-Fi -- with the same choices that screen offers, and its setter is the
 * Board call that screen makes. A key the glass cannot reach does not belong
 * here either.
 *
 * Deliberately not settable: the update check (it has no switch of its own; it
 * stops with the time), the NTP server (it is where a request goes), and anything
 * about the admin. Add a row only for something the owner can already change
 * on the device, and state its choices the way that screen does.
 *
 * Global device settings, not per-player: see the list in CLAUDE.md. The
 * per-player ones (game visibility) are in AppRuntimeConsoleProfiles.cpp. */
namespace {

constexpr uint16_t SAVER_CHOICES[] = {30, 60, 120, 300};      // SettingsPanels
constexpr uint16_t SLEEP_CHOICES[] = {15, 30, 60, 120, 300};  // SettingsPanels

struct Named { const char* name; uint8_t value; };
constexpr Named IDLE_NAMES[] = {
    {"saver-then-sleep", static_cast<uint8_t>(Board::IdleAction::SaverThenSleep)},
    {"sleep", static_cast<uint8_t>(Board::IdleAction::SleepOnly)},
    {"saver", static_cast<uint8_t>(Board::IdleAction::SaverOnly)},
};

template <size_t N>
bool oneOf(const char* s, const uint16_t (&choices)[N], uint16_t& out) {
    long v = 0;
    if (!parseRange(s, 0, 65535, v)) return false;
    for (uint16_t c : choices) {
        if (c == v) { out = c; return true; }
    }
    return false;
}

void onOff(char* out, size_t cap, bool on) { snprintf(out, cap, "%s", on ? "on" : "off"); }

void listThemes(Print& out) {
    for (uint8_t i = 0; i < static_cast<uint8_t>(Board::ThemeMode::Count); ++i) {
        if (i) out.print('|');
        out.print(Ui::themeName(static_cast<Ui::Theme>(i)));
    }
}

#if GUME_SOUND_SETS
void listSoundSets(Print& out) {
    for (uint8_t i = 0; i <= SoundSets::asTheTheme(); ++i) {
        if (i) out.print('|');
        out.print(SoundSets::name(i));
    }
}
#endif

void listLanguages(Print& out) {
    bool first = true;
    for (uint8_t i = 0; i < Lang::COUNT; ++i) {
        const Lang::Id id = static_cast<Lang::Id>(i);
        if (!Lang::available(id)) continue;
        if (!first) out.print('|');
        first = false;
        out.print(Lang::englishName(id));
    }
}

void listZones(Print& out) {
    for (uint8_t i = 0; i < Board::tzZoneCount(); ++i) {
        if (i) out.print('|');
        out.print(Board::tzZoneName(i));
    }
}

void listVolume(Print& out) { out.printf("0-%u", (unsigned)Board::AUDIO_VOLUME_MAX); }

void listNtpHours(Print& out) {
    out.printf("%u-%u", (unsigned)Board::NTP_RESYNC_MIN_HOURS,
               (unsigned)Board::NTP_RESYNC_MAX_HOURS);
}

}  // namespace

/* The lambdas are defined inside a member function, so they may use
 * BrainoApp's private members through the reference they are handed. */
const BrainoApp::ConsoleSetting* BrainoApp::consoleSettings(size_t& count) {
    static const ConsoleSetting TABLE[] = {
        {"theme", nullptr, listThemes,
         [](BrainoApp& a, char* o, size_t n) {
             snprintf(o, n, "%s", Ui::themeName(static_cast<Ui::Theme>(a.board_.themeMode())));
         },
         [](BrainoApp& a, const char* v) -> const char* {
             for (uint8_t i = 0; i < static_cast<uint8_t>(Board::ThemeMode::Count); ++i) {
                 const Ui::Theme t = static_cast<Ui::Theme>(i);
                 if (strcasecmp(v, Ui::themeName(t)) == 0) {
                     a.board_.setThemeMode(static_cast<Board::ThemeMode>(i));
                     a.applyPlayerLook();   // a player with their own keeps it
                     return nullptr;
                 }
             }
             return "range unknown theme";
         }},
        /* The English name, like every other reply: "Spanish", never a name in
         * its own letters, which a terminal may not draw. */
        {"language", nullptr, listLanguages,
         [](BrainoApp&, char* o, size_t n) {
             snprintf(o, n, "%s", Lang::englishName(Lang::current()));
         },
         [](BrainoApp& a, const char* v) -> const char* {
             for (uint8_t i = 0; i < Lang::COUNT; ++i) {
                 const Lang::Id id = static_cast<Lang::Id>(i);
                 if (Lang::available(id) && strcasecmp(v, Lang::englishName(id)) == 0) {
                     a.board_.setLanguage(i);
                     Lang::setCurrent(id);
                     return nullptr;
                 }
             }
             return "range unknown language";
         }},
        {"brightness", "25-100", nullptr,
         [](BrainoApp& a, char* o, size_t n) { snprintf(o, n, "%u", (unsigned)a.board_.brightness()); },
         [](BrainoApp& a, const char* v) -> const char* {
             long x = 0;
             if (!parseRange(v, Board::BRIGHTNESS_MIN, 100, x)) return "range brightness is 25-100";
             a.board_.setBrightness(static_cast<uint8_t>(x));
             return nullptr;
         }},
        {"layout", "horizontal|vertical", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             snprintf(o, n, "%s", a.board_.layoutMode() == Board::LayoutMode::Vertical
                                      ? "vertical" : "horizontal");
         },
         [](BrainoApp& a, const char* v) -> const char* {
             Board::LayoutMode m;
             if (strcasecmp(v, "horizontal") == 0) m = Board::LayoutMode::Horizontal;
             else if (strcasecmp(v, "vertical") == 0) m = Board::LayoutMode::Vertical;
             else return "range layout is horizontal|vertical";
             /* As Settings, which offers no such control under a television. */
             if (!ScreenTurns::possible()) return "refused this screen cannot turn";
             /* As Settings does: a position chosen is Auto turned off, or the
              * pose would go on deciding and the choice would do nothing. */
             if (DevicePose::available()) a.board_.setAutoRotate(false);
             a.board_.setLayoutMode(m);
             // What launch() does: the screen that is up takes the new rotation.
             a.applyOrientation();
             return nullptr;
         }},
        /* The other half of "which way up": layout picks landscape or
         * portrait for the menu, this turns the whole display half a turn.
         * A key of its own rather than two more values of `layout`, because
         * tools already send `layout` and its two words must keep meaning
         * what they meant. */
        {"flip", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.screenFlipped()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range flip is on|off";
             if (!ScreenTurns::possible()) return "refused this screen cannot turn";
             if (DevicePose::available()) a.board_.setAutoRotate(false);
             a.board_.setScreenFlipped(on);
             a.applyOrientation();
             return nullptr;
         }},
        /* Settings' Auto, and the header's rotation lock, which is the same
         * setting: off is locked. Off keeps the screen the way the device is
         * held now (Board::setAutoRotate()). Only where a sensor can turn the
         * screen; elsewhere it reads off and refuses, like deep_sleep. */
        {"auto_rotate", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             onOff(o, n, DevicePose::available() && a.board_.autoRotate());
         },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range auto_rotate is on|off";
             if (!DevicePose::available()) return "refused this device has no motion sensor";
             a.board_.setAutoRotate(on);
             a.requestChromeRender();
             return nullptr;
         }},
        {"sound", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.soundEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range sound is on|off";
             a.board_.setSoundEnabled(on);
             return nullptr;
         }},
        {"volume", nullptr, listVolume,
         [](BrainoApp& a, char* o, size_t n) { snprintf(o, n, "%u", (unsigned)a.board_.volume()); },
         [](BrainoApp& a, const char* v) -> const char* {
             long x = 0;
             if (!parseRange(v, 0, Board::AUDIO_VOLUME_MAX, x)) return "range volume is above this board's ceiling";
             a.board_.setVolume(static_cast<uint8_t>(x));
             return nullptr;
         }},
#if GUME_SOUND_SETS
        /* By its English name, and only in a build that carries more than one
         * set: on a board there is nothing to choose and no row. */
        {"sound_set", nullptr, listSoundSets,
         [](BrainoApp& a, char* o, size_t n) {
             snprintf(o, n, "%s", SoundSets::name(a.board_.soundSet()));
         },
         [](BrainoApp& a, const char* v) -> const char* {
             for (uint8_t i = 0; i <= SoundSets::asTheTheme(); ++i) {
                 if (strcasecmp(v, SoundSets::name(i)) == 0) {
                     a.board_.setSoundSet(i);
                     return nullptr;
                 }
             }
             return "range unknown sound_set";
         }},
#endif
        {"saver", "30|60|120|300", nullptr,
         [](BrainoApp& a, char* o, size_t n) { snprintf(o, n, "%u", (unsigned)a.board_.screenSaverSeconds()); },
         [](BrainoApp& a, const char* v) -> const char* {
             uint16_t s = 0;
             if (!oneOf(v, SAVER_CHOICES, s)) return "range saver is 30|60|120|300 seconds";
             a.board_.setScreenSaverSeconds(s);
             return nullptr;
         }},
        {"sleep", "15|30|60|120|300", nullptr,
         [](BrainoApp& a, char* o, size_t n) { snprintf(o, n, "%u", (unsigned)a.board_.sleepSeconds()); },
         [](BrainoApp& a, const char* v) -> const char* {
             uint16_t s = 0;
             if (!oneOf(v, SLEEP_CHOICES, s)) return "range sleep is 15|30|60|120|300 seconds";
             a.board_.setSleepSeconds(s);
             return nullptr;
         }},
        {"idle", "saver-then-sleep|sleep|saver", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             const uint8_t cur = static_cast<uint8_t>(a.board_.idleAction());
             const char* name = "saver-then-sleep";
             for (const Named& e : IDLE_NAMES) if (e.value == cur) name = e.name;
             snprintf(o, n, "%s", name);
         },
         [](BrainoApp& a, const char* v) -> const char* {
             for (const Named& e : IDLE_NAMES) {
                 if (strcasecmp(v, e.name) == 0) {
                     a.board_.setIdleAction(static_cast<Board::IdleAction>(e.value));
                     return nullptr;
                 }
             }
             return "range idle is saver-then-sleep|sleep|saver";
         }},
        /* Which saver: the same choices, in the same order, as Settings'
         * button (engine/Savers.h). `saver` is how long until it starts. */
        {"saver_style", "pong-clock|pong|flip|analog|digital|bounce|stars", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             snprintf(o, n, "%s", Savers::key(Savers::fromStored(a.board_.saverStyle())));
         },
         [](BrainoApp& a, const char* v) -> const char* {
             for (uint8_t i = 0; i < static_cast<uint8_t>(Savers::Style::Count); ++i) {
                 if (strcasecmp(v, Savers::key(static_cast<Savers::Style>(i))) == 0) {
                     a.board_.setSaverStyle(i);
                     return nullptr;
                 }
             }
             return "range saver_style is pong-clock|pong|flip|analog|digital|bounce|stars";
         }},
        {"wakelock", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.wakeLockEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range wakelock is on|off";
             a.board_.setWakeLockEnabled(on);
             return nullptr;
         }},
        /* Keeping the tablet on Braino (hal/ScreenPin.h), as the Admin tab
         * offers it: where the platform cannot pin it is refused, like
         * deep_sleep; as the device owner it is refused too, because the
         * owner is always kept and only Settings, behind the PIN, gives the
         * tablet back. Reads "owner" there, else on, off or unasked. */
        {"kiosk", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             if (ScreenPin::available() && ScreenPin::owned()) {
                 snprintf(o, n, "owner");
                 return;
             }
             const ScreenPin::Choice c = a.board_.screenPinChoice();
             snprintf(o, n, "%s", c == ScreenPin::Choice::Yes  ? "on"
                                  : c == ScreenPin::Choice::No ? "off"
                                                               : "unasked");
         },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range kiosk is on|off";
             if (!ScreenPin::available()) return "refused this device cannot be kept on Braino";
             if (ScreenPin::owned()) return "refused braino is the device owner; give it back in Settings";
             a.board_.setScreenPinChoice(on ? ScreenPin::Choice::Yes : ScreenPin::Choice::No);
             ScreenPin::pin(on);
             return nullptr;
         }},
        /* The Settings row it mirrors is drawn only where
         * SystemSuspend::supported(), and the runtime never suspends
         * elsewhere, so on a board a stored "on" would do nothing. It is
         * refused there rather than stored, so "ok" never lies. */
        {"deep_sleep", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.deepSleepEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range deep_sleep is on|off";
             if (!SystemSuspend::supported()) return "refused this device cannot suspend";
             a.board_.setDeepSleepEnabled(on);
             return nullptr;
         }},
        {"find_alert", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.findAlertEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range find_alert is on|off";
             a.board_.setFindAlertEnabled(on);
             return nullptr;
         }},
        /* The launcher's A to Z letters, as Settings' Letter search button. */
        {"letters", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.lettersShown()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range letters is on|off";
             a.board_.setLettersShown(on);
             return nullptr;
         }},
        /* The games this console cannot play, as Settings' button. */
        {"unplayable", "dimmed|hidden", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             snprintf(o, n, "%s", a.board_.unplayableShown() ? "dimmed" : "hidden");
         },
         [](BrainoApp& a, const char* v) -> const char* {
             const bool shown = strcasecmp(v, "dimmed") == 0;
             if (!shown && strcasecmp(v, "hidden") != 0) return "range unplayable is dimmed|hidden";
             if (!anyUnplayable()) return "refused this console plays every game";
             a.board_.setUnplayableShown(shown);
             return nullptr;
         }},
        {"light", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.rgbEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range light is on|off";
             a.board_.setRgbEnabled(on);
             return nullptr;
         }},
        {"beacon", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.bleBeaconEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range beacon is on|off";
             a.board_.setBleBeaconEnabled(on);
             return nullptr;
         }},
        {"nearby", "on|off (needs the beacon)", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.nearbyEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range nearby is on|off";
             // The same refusal Settings makes: Nearby rides on the beacon.
             if (on && !a.board_.bleBeaconEnabled()) return "refused the beacon is off";
             NearbyPlay::setEnabled(a.board_, on);
             return nullptr;
         }},
        /* Settings' Who is playing what: the news of other consoles' games. */
        {"nearby_news", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.nearbyNewsShown()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range nearby_news is on|off";
             a.board_.setNearbyNewsShown(on);
             return nullptr;
         }},
        {"ntp", "on|off", nullptr,
         [](BrainoApp& a, char* o, size_t n) { onOff(o, n, a.board_.ntpEnabled()); },
         [](BrainoApp& a, const char* v) -> const char* {
             bool on = false;
             if (!parseOnOff(v, on)) return "range ntp is on|off";
             a.board_.setNtpEnabled(on);
             return nullptr;
         }},
        {"ntp_hours", nullptr, listNtpHours,
         [](BrainoApp& a, char* o, size_t n) { snprintf(o, n, "%u", (unsigned)a.board_.ntpResyncHours()); },
         [](BrainoApp& a, const char* v) -> const char* {
             long x = 0;
             if (!parseRange(v, Board::NTP_RESYNC_MIN_HOURS, Board::NTP_RESYNC_MAX_HOURS, x)) {
                 return "range ntp_hours is 1-24";
             }
             a.board_.setNtpResyncHours(static_cast<uint8_t>(x));
             return nullptr;
         }},
        {"timezone", nullptr, listZones,
         [](BrainoApp& a, char* o, size_t n) {
             snprintf(o, n, "%s", a.board_.tzZoneChosen()
                                      ? Board::tzZoneName(a.board_.tzZoneIndex()) : "auto");
         },
         [](BrainoApp& a, const char* v) -> const char* {
             for (uint8_t i = 0; i < Board::tzZoneCount(); ++i) {
                 if (strcasecmp(v, Board::tzZoneName(i)) == 0) {
                     a.board_.setTzZoneIndex(i);
                     return nullptr;
                 }
             }
             return "range unknown zone -- get timezone lists them";
         }},
        /* The first-time setup. `done` puts it away, so a bench can be set up
         * from here instead of on the glass: the runtime closes it on its
         * next frame (settleSetup()). `again` has the next start run it. */
        {"setup", "done|again", nullptr,
         [](BrainoApp& a, char* o, size_t n) {
             const uint8_t stage = a.board_.setupStage();
             if (stage == SetupFlow::STAGE_DONE || stage == SetupFlow::STAGE_OFFER) {
                 snprintf(o, n, "done");
             } else {
                 snprintf(o, n, "step-%u", (unsigned)stage);
             }
         },
         [](BrainoApp& a, const char* v) -> const char* {
             const bool done = strcasecmp(v, "done") == 0;
             if (!done && strcasecmp(v, "again") != 0) return "range setup is done|again";
             a.board_.setSetupStage(done ? SetupFlow::STAGE_DONE
                                         : static_cast<uint8_t>(SetupFlow::ORDER[0]));
             return nullptr;
         }},
    };
    count = sizeof(TABLE) / sizeof(TABLE[0]);
    return TABLE;
}

namespace {
// A template so it need not name BrainoApp's private row type.
template <typename Row>
const Row* findSetting(const Row* table, size_t count, const char* key) {
    for (size_t i = 0; i < count; ++i) {
        if (strcasecmp(key, table[i].key) == 0) return &table[i];
    }
    return nullptr;
}
}  // namespace

/* `get` alone: every setting on one line, plus three facts that are not
 * settings but answer "is this board set up?" -- counts and flags only, never
 * a name. `get <key>`: its value and what `set` accepts. */
void BrainoApp::cmdGet(int argc, char** argv, Print& out) {
    size_t count = 0;
    const ConsoleSetting* table = consoleSettings(count);
    char value[40];
    if (argc == 1) {
        const ConsoleSetting* s = findSetting(table, count, argv[0]);
        if (!s) { out.println("err unknown setting -- get lists them"); return; }
        s->get(*this, value, sizeof(value));
        out.printf("ok key=\"%s\" value=\"%s\" values=\"", s->key, value);
        if (s->listValues) s->listValues(out); else out.print(s->values);
        out.println('"');
        return;
    }
    out.print("ok v=\"1\"");
    for (size_t i = 0; i < count; ++i) {
        table[i].get(*this, value, sizeof(value));
        out.printf(" %s=\"%s\"", table[i].key, value);
    }
    out.printf(" wifi=\"%d\" profiles=\"%u\" admin=\"%d\"\n",
               (int)board_.hasWifiCredentials(), (unsigned)board_.playerCount(),
               (int)(board_.adminProfileIndex() != Board::GUEST_INDEX));
}

void BrainoApp::cmdSet(int, char** argv, Print& out) {
    size_t count = 0;
    const ConsoleSetting* table = consoleSettings(count);
    const ConsoleSetting* s = findSetting(table, count, argv[0]);
    if (!s) { out.println("err unknown setting -- get lists them"); return; }
    if (const char* err = s->set(*this, argv[1])) {
        out.printf("err %s\n", err);
        return;
    }
    repaintAfterConsoleChange();
    char value[40];
    s->get(*this, value, sizeof(value));   // read back what actually stuck
    out.printf("ok %s=\"%s\"\n", s->key, value);
}
