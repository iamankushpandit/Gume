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
#include <Preferences.h>
#include <atomic>
#include <SD.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include "JoinAgain.h"
#include "RadioRest.h"
#include "WifiAway.h"
#include "WifiHeld.h"
#include "BoardConfig.h"
#include "hal/GameVisibility.h"
#include "hal/HeldControls.h"
#include "hal/LevelSlide.h"
#include "hal/PlayerLook.h"
#include "hal/ScreenPin.h"
#include "hal/Sound.h"
#include "hal/SoundSets.h"
#include "hal/StartLevels.h"
#include "hal/TouchTypes.h"
#include "hal/TrafficLog.h"

class WiFiClient;   // readHttpBody() takes one; only the two callers need the type

/* Board headers that wire a speaker to the ESP32 built-in DAC define this to
 * 1. All other boards get 0 here, so the #if guards in BoardAudio.cpp and the
 * hasSound() constexpr below are always valid regardless of which board is
 * selected. The analogous guard for GUME_HAS_AUDIO_CODEC is not needed because
 * every board header already defines it. */
#ifndef GUME_HAS_AUDIO_DAC
#define GUME_HAS_AUDIO_DAC 0
#endif

class BoardDisplayAccess;
class BoardTouchAccess;
class BoardStorageAccess;
class BoardPowerAccess;
class BoardNetworkAccess;
class BoardFeedbackAccess;

class Board {
public:
    struct BatteryTelemetry {
        uint16_t rawAdc = 0;
        float adcVoltage = 0.0f;
        float batteryVoltage = 0.0f;
    };

    struct NetworkActivity {
        uint32_t atMs = 0;
        char detail[40] = {0};
    };

    struct DisplaySleepTelemetry {
        uint32_t sleepCount = 0;
        uint32_t wakeCount = 0;
        uint32_t lastSleepMs = 0;
        uint32_t lastWakeMs = 0;
        uint32_t lastSleepDurationMs = 0;
        uint32_t lastWakeDelayMs = 0;
    };

    struct StorageTelemetry {
        bool available = false;
        uint32_t usedEntries = 0;
        uint32_t freeEntries = 0;
        uint32_t totalEntries = 0;
        uint32_t namespaceCount = 0;
        bool appNamespaceAvailable = false;
        uint32_t appEntries = 0;
        bool watchdogNamespaceAvailable = false;
        uint32_t watchdogEntries = 0;
    };

    struct TouchCalibration {
        uint32_t magic = 0;
        float ax = 0.0f;
        float bx = 0.0f;
        float cx = 0.0f;
        float ay = 0.0f;
        float by = 0.0f;
        float cy = 0.0f;
    };

    /* Mirrors Ui::Theme one for one, and Ui.cpp static_asserts that they agree
     * so the two can be cast rather than mapped. Two enums exist because Ui.h
     * is included by game code that must not pull in Board.h.
     *
     * The value is persisted, so entries may be appended but never reordered:
     * a device set to Paper and then downgraded must not wake up in a
     * different theme. */
    enum class ThemeMode : uint8_t {
        Dark = 0,
        Light = 1,
        Midnight = 2,
        Dusk = 3,
        Paper = 4,
        HighContrast = 5,
        Classic = 6,
        Silver = 7,
        Pocket = 8,
        Ocean = 9,
        Forest = 10,
        Sunset = 11,
        Candy = 12,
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
        ColourSafe = 23,
        Coast = 24,
        Count = 25,
    };

    enum class LayoutMode : uint8_t {
        Horizontal = 0,
        Vertical = 1,
    };

    Board();

    void begin();
    BoardDisplayAccess displayAccess();
    BoardTouchAccess touchAccess();
    BoardStorageAccess storageAccess();
    BoardPowerAccess powerAccess();
    BoardNetworkAccess networkAccess();
    BoardFeedbackAccess feedbackAccess();

    TFT_eSPI& display();

    /* On an ESP32 board the battery is a percentage and nothing more: the
     * board brings no charge-status line out to a GPIO, so any "charging"
     * answer was inferred from the cell voltage, and showing that guess as a
     * fact was removed in 5.10.0. The TODO that stands: the divider ratio
     * still wants a meter on a real board. */
    BatteryTelemetry readBatteryTelemetry();
    float getBatteryVoltage();
    int8_t getBatteryPercent();
    /* Whether a charger is connected -- 1, 0, or -1 where the platform cannot
     * tell (every ESP32 board) -- from platformPowerProbe().charger(), sampled
     * by the battery task beside the percentage. A RAM read: safe per frame. */
    int8_t batteryCharger() const { return charger_.load(std::memory_order_relaxed); }
    /* Is there a battery to show: the board can sense one
     * (BOARD.hasBatterySense()) and the platform says one is fitted
     * (PowerProbe::batteryFitted()). Ask this, not the profile, wherever a
     * badge, a warning or a battery row depends on it. Settled once in
     * beginBatteryMonitor(); a RAM read. */
    static bool batterySensed() {
        return BOARD.hasBatterySense() && batteryFitted_.load(std::memory_order_relaxed);
    }
    /* The percentage at or below the thresholds below. On the charger the
     * reading climbs past them within a minute or so, which is what clears
     * the warning. */
    bool isBatteryLow();
    bool isBatteryCritical();

    /* The charge-me thresholds, in percent. LOW is what the user is asked to
     * act on; CRITICAL escalates the wording when there is very little left. */
    static constexpr int8_t BATTERY_LOW_PERCENT = 15;
    static constexpr int8_t BATTERY_CRITICAL_PERCENT = 5;

    /* Whether a card answered the last time the slot was looked at. */
    bool sdReady() const;
    /* Whether it found a card with no file system Braino can read. */
    static bool sdUnreadable();
    /* Looks at the slot once, at boot: mounts the card and gives it back. */
    bool mountSd();
    /* The card, mounted for one piece of work and given back after it. A
     * mounted card holds heap from the mount until the unmount whether a
     * file is open or not, and nothing reads the card for long: Memory its
     * settings once a visit, a card game its code once and its saves now and
     * then. So nobody keeps it. sdHold() is true with the card mounted, and
     * every true is answered by one sdLetGo(); a false needs none. They nest,
     * and they are safe from the loop and from a task at once. A card put in
     * or taken out is therefore seen at the next hold, with no reboot. */
    static bool sdHold();
    /* Where it is while it is held, for open() and stat(): a file opened as
     * the core's File takes 4 KB more, for a buffer of its own. */
    static constexpr const char* SD_ROOT = "/sd";
    static void sdLetGo();

    bool hasTouchCalibration() const;
    void runTouchCalibration();
    TouchPoint pollTouch();
    TouchPoint touch() const;

    /* What the BOOT key did since the last call.
     *
     * Edge-detected here rather than at the call site, so "was it pressed this
     * frame" has one answer however many places come to ask. No interrupt is
     * used: this firmware runs no ISRs and no tasks of its own beyond the
     * watchdog monitor, and the edge is consumed at a frame boundary anyway.
     *
     * The debounce is the sampling rate. The loop reads this once per frame --
     * every FRAME_BUDGET_MS awake, every SLEEP_POLL_MS with the panel off --
     * and a tactile switch settles well inside either. Poll it faster than
     * that and it will need a real one.
     *
     * All-false on a board whose profile wires no BOOT key, so callers do not
     * need their own `hasBootButton()` guard. */
    struct ButtonEvent {
        bool down = false;
        bool justPressed = false;
        bool justReleased = false;
    };
    ButtonEvent pollBootButton();

#if GUME_HAS_NAV_KEYS
    /* The keys held this frame, directions in screen terms: the board's own
     * and any clipped-on module's, as one set. Called once per frame by the
     * runtime, beside pollBootButton(). Only on a board with
     * GUME_HAS_NAV_KEYS; no other image has it. See hal/BoardKeys.cpp. */
    HeldControls pollControls();
    /* The controls this console has, as ControlJobs::assign() wants them:
     * the board's own keys and those of any key module boot found. */
    uint32_t controlsPresent() const;
#endif

#if GUME_HAS_KEYBOARD
    /* This frame's typed character from an attached keyboard, or 0: a
     * printable ASCII character, '\b' for Delete or '\n' for Enter. Always 0
     * with the module unclipped. Only on a board with GUME_HAS_KEYBOARD. See
     * hal/modules/KeyboardModule.cpp. */
    char pollTypedChar();
#endif

    void beepOk();
    void beepError();

    /* Play one cue from the console's sound vocabulary. See hal/Sound.h for
     * what the words mean and BoardAudio.cpp for how they are synthesised.
     * Silent on a board with no audio path, codec or built-in DAC.
     *
     * This is the ONLY way a screen makes a noise. `beep()` stays private
     * because a game choosing its own frequency is how a shared vocabulary
     * stops being shared. */
    void playSound(Sound cue);

    /* Codec volume, 0-100, as a fraction of amplitude: 100 is the codec's
     * unity gain, 50 is -6 dB, 10 is -20 dB. See applyCodecVolume() in
     * BoardAudio.cpp -- the register underneath is logarithmic, and treating
     * it as linear is what made the first version of this nearly inaudible.
     *
     * AUDIO_VOLUME_MAX IS NOW PER-BOARD, IN BoardProfile.
     *
     * It is a hearing-safety ceiling for a handheld held near a young player's
     * ears, in the same spirit as BRIGHTNESS_MIN below -- one floors what a
     * player can do to the screen, the other caps what they can do to their
     * hearing.
     *
     * For the Freenove FNK0104B (ES8311 codec), the ceiling is 85. It was
     * arrived at by listening on that board's driver after the volume curve
     * bug was fixed; it is -1.4 dB from unity and describes one speaker in
     * one case.
     *
     * For the boards that play through the ESP32's built-in DAC on GPIO26,
     * into an onboard amplifier, the ceiling is 75. Above that the 1-inch
     * driver distorts audibly without becoming meaningfully louder. This was
     * established by ear on a 2.8-inch board; each profile says whether its
     * own 75 has been confirmed by listening or is still inherited.
     *
     * Each board states its own ceiling as `BOARD.audio.maxVolume`; a board
     * with no audio path sets it to 0. AUDIO_VOLUME_MAX reads it from the
     * profile so the settings slider and the NVS clamp are always consistent.
     *
     * AUDIO_VOLUME_DEFAULT sits at the ceiling, because the console's whole
     * problem in testing was being too quiet to hear across a room, and the
     * ceiling is the level someone judged comfortable. It is the level of a
     * console with none stored; a new console has one stored as it starts,
     * AUDIO_VOLUME_MEDIUM (hal/StartLevels.h). */
    static constexpr uint8_t AUDIO_VOLUME_MAX = BOARD.audio.maxVolume;
    static constexpr uint8_t AUDIO_VOLUME_DEFAULT = BOARD.audio.maxVolume;
    static constexpr uint8_t AUDIO_VOLUME_MEDIUM = StartLevels::middle(0, AUDIO_VOLUME_MAX);

    /* The mute switch and the output level. Both are GLOBAL device settings,
     * like theme and brightness and unlike anything profile-scoped: the
     * speaker belongs to whoever is in the room, not to whoever is signed in,
     * and a console that came back loud because a different player picked it
     * up would be a poor thing to hand a young player in a quiet house.
     *
     * Both are mirrored in RAM. `soundEnabled()` is consulted on EVERY cue and
     * cues fire several times a second in a game like Whack-a-Mole, so reading
     * it from flash-backed Preferences each time is exactly the hot-path NVS
     * read CLAUDE.md's responsiveness rule is about.
     *
     * `setVolume()` clamps to AUDIO_VOLUME_MAX rather than rescaling, so the
     * number a control shows is the number the backend is set to. */
    bool soundEnabled();
    void setSoundEnabled(bool on);
#if GUME_SOUND_SETS
    /* Which set of sounds was chosen (hal/SoundSets.h), or that it follows
     * the theme, in a build that carries more than one; and the set that
     * plays, which is the one to ask for a sound. The console's, never a
     * player's: only a theme of the player's own changes what they hear. */
    uint8_t soundSet();
    void setSoundSet(uint8_t choice);
    uint8_t soundSetPlaying();
#endif
    uint8_t volume();
    void setVolume(uint8_t percent);
    /* A press of the minus or the plus beside the volume or the brightness,
     * in Settings or the setup: one step (LevelSlide::stepped()), applied at
     * once and stored once, by tickLevels() when the presses have stopped or
     * the finger lifts after holding, or by settleLevels() on the way out
     * (issue 185, LevelSlide.h). `held` is a step a button held down made.
     * False when the level was already at that end. setVolume() and
     * setBrightness() store at once, as they always did: the device's own
     * keys, the serial console. volume() and brightness() answer the level
     * as applied. */
    bool stepVolume(bool up, bool held = false);
    bool stepBrightness(bool up, bool held = false);
    /* Every frame, from the loop: stores a level the presses have left. */
    void tickLevels(uint32_t nowMs, bool fingerDown);
    /* Stores whatever a press still owes: the screen left, the saver,
     * sleep, the lock, the program ending. */
    void settleLevels();

    /* Whether this board can make a sound at all. Distinct from the mute
     * switch: a muted console could be unmuted, a board with no audio path
     * could not, and a settings screen has to say which of the two it is
     * looking at rather than offering controls that do nothing.
     *
     * Covers all three backends -- the codec (GUME_HAS_AUDIO_CODEC), the
     * built-in DAC (GUME_HAS_AUDIO_DAC) and a bare I2S amplifier
     * (GUME_HAS_AUDIO_I2S) -- through GUME_HAS_AUDIO in BoardConfig.h. */
    static constexpr bool hasSound() {
        return GUME_HAS_AUDIO != 0;
    }

    /* Feeds queued audio to the I2S DMA without blocking. Called once per
     * frame from the runtime, beside tickRgb(), and a no-op on a board with
     * no audio path. See BoardAudio.cpp for why a sound cannot simply be
     * played. */
    void tickAudio();
    /* ---- Profiles -------------------------------------------------------
     * Scores, best/worst records and spaced-repetition data are stored per
     * player. Every key that goes through getScore/setScore/saveBestScore and
     * loadBlob/saveBlob is transparently prefixed with the active profile, so
     * catalog games get per-profile storage without touching their own files.
     * Device settings (theme, layout, Wi-Fi, NTP, brightness) stay global. */
    /* Up to five players plus a permanent Guest slot.
     *
     * Guest deliberately does NOT persist anything: every write through
     * setScore/saveBestScore/saveBlob is dropped while it is active. That is
     * what makes it a guest rather than a sixth player -- a visitor can play
     * without leaving results behind or disturbing anyone's records. */
    static constexpr uint8_t MAX_PLAYERS      = 5;
    static constexpr uint8_t GUEST_INDEX   = MAX_PLAYERS;   // 5
    static constexpr uint8_t PROFILE_SLOTS = MAX_PLAYERS + 1;
    static constexpr uint8_t PROFILE_NAME_MAX = 9;   // NAME_MAX is a POSIX macro
    static constexpr uint8_t STORAGE_WARN_PERCENT = 80;
    static constexpr uint8_t STORAGE_CRITICAL_PERCENT = 92;

    uint8_t activeProfile();
    void setActiveProfile(uint8_t index);
    String profileName(uint8_t index);
    /** The name as a screen shows it: one somebody typed, as they typed it;
     *  "Guest" and an unnamed "Player 2", which are the firmware's words, in
     *  the language of the screens. profileName() is what is stored, edited
     *  and sent to the serial console. Good until the next call. */
    const char* shownProfileName(uint8_t index);
    /* The same name into a caller's buffer, allocating nothing -- for the
     * serial console, which compares and prints names from a fixed buffer. */
    void copyProfileName(uint8_t index, char* out, size_t cap);
    /* The char* form is the real one, as with addPlayer(); the String
     * overload is kept for ProfileApp's draft name. False where the storage
     * does not take it, and the name is what it was. */
    bool setProfileName(uint8_t index, const char* name);
    bool setProfileName(uint8_t index, const String& name) {
        return setProfileName(index, name.c_str());
    }

    /** How many player profiles exist (0..MAX_PLAYERS). Guest is always extra. */
    uint8_t playerCount();
    /* Append a player. Returns its index, or 0xFF when full or when the
     * storage does not take one more. The first is the administrator.
     *
     * The char* form is the real one: it builds the stored name in a stack
     * buffer, so a caller with a literal -- boot's default Admin profile --
     * allocates nothing, and the empty-name fallback no longer builds
     * `String("Player ") + n` to throw it away. The String overload is kept
     * for ProfileApp, whose draft name genuinely is a String. */
    uint8_t addPlayer(const char* name);
    uint8_t addPlayer(const String& name) { return addPlayer(name.c_str()); }
    /** Delete a player, shifting later names and persisted profile data down.
     *  False, and nobody has moved, where the storage does not take it. */
    bool removePlayer(uint8_t index);
    /* Counts removals. Removing a player moves the ones after down a slot, so
     * anything held in memory against a slot number -- a game left in the
     * middle, the levels of whoever is in that slot -- has to notice. */
    uint8_t playersEpoch() const { return playersEpoch_; }
    bool isGuest() { return activeProfile() == GUEST_INDEX; }

    /* Admin profile with PIN protection for device settings access. */
    uint8_t adminProfileIndex();
    void setAdminProfileIndex(uint8_t index);
    uint16_t adminPin();
    void setAdminPin(uint16_t pin);
    bool verifyAdminPin(uint16_t pin);
    bool isAdminProfile(uint8_t profileIndex);

    StorageTelemetry storageTelemetry();

    /** Wipe every stored setting, score and credential, then reboot. */
    void factoryReset();

    uint32_t getScore(const char* key, uint32_t fallback = 0);
    void setScore(const char* key, uint32_t value);
    bool saveBestScore(const char* key, uint32_t value, bool lowerIsBetter);
    /** The opposite extreme, recorded automatically alongside every best. */
    uint32_t worstScore(const char* key, uint32_t fallback = 0);
    bool hasScore(const char* key);
    /* Read another profile's record without switching to it. Scores are
     * normally scoped to whoever is playing; the Scores screen needs to look
     * across every player to show who holds the device best. Guest
     * (GUEST_INDEX) never persists anything, so it is never a holder. */
    uint32_t scoreFor(uint8_t profileIndex, const char* key, uint32_t fallback = 0);
    bool hasScoreFor(uint8_t profileIndex, const char* key);

    /* Small binary blobs, used by engine/Progress for per-item mastery.
     * Save answers whether the storage took it, which it never does for
     * Guest. */
    void loadBlob(const char* key, void* dst, size_t len);
    bool saveBlob(const char* key, const void* src, size_t len);

    /* Blobs that belong to the console rather than to a player: the state of
     * a game being played against another console. Kept under a slot of
     * their own (CONSOLE_SLOT), so they are untouched by a change of player,
     * by removing one, and by Guest's rule that nothing is written -- the
     * other console is playing THIS console, whoever is holding it. The
     * card games the administrator approved, with their files' hashes
     * (CardGrant::Approvals), are kept here too: an approval is the
     * console's, not any player's. Scores and progress never go here.
     *
     * Load answers whether one of exactly `len` was there and read; save,
     * whether the storage took it. False from save, when the storage is full,
     * leaves what was kept before: whoever then goes on as if it were kept
     * must ask. */
    static constexpr uint8_t CONSOLE_SLOT = 9;
    bool hasConsoleBlob(const char* key);
    bool loadConsoleBlob(const char* key, void* dst, size_t len);
    bool saveConsoleBlob(const char* key, const void* src, size_t len);
    void clearConsoleBlob(const char* key);

    ThemeMode themeMode();
    void setThemeMode(ThemeMode mode);

    /* The language the screens are in, as Lang::Id's number: the HAL keeps
     * it and does not know what it means. Global and RAM-mirrored. */
    uint8_t language();
    void setLanguage(uint8_t id);

    /* How far the first-time setup has got, as engine/SetupFlow.h's one
     * byte: nothing recorded, a step, or done. The console's, not a
     * player's, and cleared with everything else by a factory reset. */
    uint8_t setupStage();
    void setSetupStage(uint8_t stage);
    /* Backlight brightness as a percentage. The floor is deliberately well
     * above zero: at very low duty the panel is unreadable, and a player who
     * took it to the bottom would have no way to see the control to undo
     * it. The level's whole range is BRIGHTNESS_MIN..100, and 100 is
     * the level of a console with none stored. BRIGHTNESS_MEDIUM is stored in
     * a new one as it starts (hal/StartLevels.h). */
    static constexpr uint8_t BRIGHTNESS_MIN = 25;
    static constexpr uint8_t BRIGHTNESS_MEDIUM = StartLevels::middle(BRIGHTNESS_MIN, 100);
    uint8_t brightness();
    void setBrightness(uint8_t percent);
    void applyBrightness();
    /* The lamp as it is being driven right now, from RAM: 0 while the panel
     * sleeps, unlike brightness(), which is the stored setting and an NVS read. */
    uint8_t lampPercent() const { return displayAsleep_ ? 0 : lampLevel_; }

    LayoutMode layoutMode();
    void setLayoutMode(LayoutMode mode);
    /* Whether the whole display is turned half a turn from the way the board
     * profile says it sits.
     *
     * The profile's rotations put the USB socket at the bottom, which is a
     * fact about the board. Which way up the board ends up is a fact about
     * the enclosure it was put in, and plenty of printed cases hold one the
     * other way round -- so this is an owner's setting, not a profile field.
     * With layoutMode() it gives the four positions a panel can be read in.
     *
     * Unlike the layout it turns EVERYTHING, games included: a game is
     * authored for landscape and this is still landscape. Touch needs nothing
     * told to it -- pollTouch() already maps all four rotations.
     *
     * Global and RAM-mirrored: it is read on every screen change. Off by
     * default, so a console that has never seen the setting sits exactly as
     * it always did.
     *
     * Where the screen cannot turn (ScreenTurns::possible() false, a
     * television), this and layoutMode() answer unflipped landscape whatever
     * is stored, and the stored choice is left as it was
     * (hal/ScreenOrientation.h). */
    bool screenFlipped();
    void setScreenFlipped(bool flipped);
    /* Auto: on a device with a motion sensor (DevicePose), the layout and the
     * half-turn follow the way the device is held, and layoutMode() and
     * screenFlipped() answer with that rather than the stored choice -- so
     * every screen that already honours them turns with the device and none
     * of them learns a new question. The stored choice is kept, and comes
     * back when Auto is turned off.
     *
     * Global and RAM-mirrored, on by default: a device with a sensor turns
     * out of the box. Where there is no sensor -- every ESP32 board -- it
     * changes nothing and Settings does not offer it.
     *
     * The header's rotation lock is this same setting, not a second one:
     * locked is Auto off. Turning it off while the pose is deciding stores
     * the way the device is held as the layout and the flip, so the screen
     * stays where it is (BoardDisplay.cpp). */
    bool autoRotate();
    void setAutoRotate(bool on);
    /* Whether the pose is deciding right now: Auto on, a sensor present, and
     * a pose settled. */
    bool autoRotating();
    uint16_t screenSaverSeconds();
    void setScreenSaverSeconds(uint16_t seconds);
    /* What happens when the device has been idle for screenSaverSeconds().
     *
     * SaverThenSleep  the Pong saver runs, then the panel blanks after
     *                 sleepSeconds() more.
     * SleepOnly       skip the saver; blank the panel immediately.
     * SaverOnly       run the saver and never blank. */
    enum class IdleAction : uint8_t {
        SaverThenSleep = 0,
        SleepOnly      = 1,
        SaverOnly      = 2,
    };
    IdleAction idleAction();
    void setIdleAction(IdleAction action);

    /* Seconds spent in the screen saver before the panel blanks. Ignored when
     * idleAction() is SleepOnly (the panel blanks at screenSaverSeconds()) or
     * SaverOnly (it never blanks). */
    uint16_t sleepSeconds();
    void setSleepSeconds(uint16_t seconds);

    /* Require a deliberate press-and-hold before the screen saver or panel
     * sleep hands the device back.
     *
     * This is an accidental-touch guard, not access control: in a bag or a
     * pocket a single stray press used to dismiss the saver and land on
     * whatever screen was underneath, live. It is unrelated to the admin PIN
     * and neither grants nor revokes admin. Default on; global, like every
     * other device setting.
     *
     * Mirrored in RAM because the loop consults it on every wake path. */
    /* THIS DEVICE'S OWN NAME FOR ITSELF -- eight hex characters, generated by
     * the firmware on first boot and kept in NVS.
     *
     * It exists so that identifying a board never requires its MAC. A MAC is
     * burned into eFuse: it cannot be changed, so publishing one publishes a
     * permanent identifier for a specific piece of hardware in somebody's
     * home, and nothing can undo it afterwards. This id is the opposite in
     * every respect that matters -- the firmware owns it, it means nothing off
     * this device, and a factory reset issues a new one. Prefer it anywhere a
     * board has to be told apart: the boot banner, tools/ESP32_boardUtil.py,
     * a bug report.
     *
     * The trade is honest and worth knowing: because it lives in NVS it does
     * NOT survive a merged-image install (which paves the NVS region) and it
     * does not exist at all on a board with no firmware. A MAC answers in both
     * of those cases, which is why esptool still reads one when a board cannot
     * introduce itself -- locally, on the machine holding the hardware, and
     * never into a file this repository tracks. */
    const char* deviceId();

    bool wakeLockEnabled();
    void setWakeLockEnabled(bool enabled);
    /* Whether the launcher shows its A to Z letters (issue 207). On by
     * default; off, the rail goes and its search moves into the header. The
     * console's, like the theme, and RAM-mirrored because every launcher
     * paint and press asks it. */
    bool lettersShown();
    void setLettersShown(bool shown);
    /* Whether the launcher shows the games this console cannot play, dimmed
     * (issue 465). On by default; off, they have no tile. The console's, and
     * RAM-mirrored because the launcher asks it of every entry. */
    bool unplayableShown();
    void setUnplayableShown(bool shown);
    /* Which screen saver runs: a Savers::Style, stored as its number. Global
     * and RAM-mirrored like the rest of the idle settings; Board does not
     * know the styles, so it stores whatever it is given and Savers decides
     * what an out-of-range value means. */
    uint8_t saverStyle();
    void setSaverStyle(uint8_t style);

    /* A player's own theme and saver, given by the administrator in
     * Profiles: PlayerLook::NONE for "the console's", else a ThemeMode or a
     * Savers::Style number. One "p<N>_look" key per player (PlayerLook.h),
     * moved and cleared with the player. Guest and the administrator have
     * none -- they see the console's -- so a write for either is refused.
     * The active player's is mirrored in RAM, reloaded on a change of
     * player. */
    PlayerLook::Look playerLook(uint8_t profileIndex);
    bool setPlayerLook(uint8_t profileIndex, PlayerLook::Look look);
    /* The number a card game's files are named by for this player
     * (wasm/CardGame.h, saveName()): drawn at random the first time it is
     * asked for, never 0, no two players' alike, and kept as "p<N>_cid" --
     * so it moves with the player when one before them is removed, and is
     * cleared with them. It says nothing about the player and is not the
     * slot, which the next player is given. 0 for Guest, who keeps nothing,
     * and while the storage does not take a new one. */
    uint16_t playerCardId(uint8_t profileIndex);
    /* What the active player sees: their own theme or saver if they have
     * one, the console's if not. themeMode() and saverStyle() stay the
     * console's. */
    ThemeMode activeThemeMode();
    uint8_t activeSaverStyle();

    /* Deep sleep: after a while asleep, suspend the whole device
     * (SystemSuspend). Off by default, global like every device setting, and
     * meaningful only where SystemSuspend::supported() -- Settings does not
     * offer it elsewhere. RAM-mirrored because the asleep view asks it on
     * every poll. */
    bool deepSleepEnabled();
    void setDeepSleepEnabled(bool enabled);

    /* Whether the administrator wants the tablet kept on Braino
     * (ScreenPin): not asked yet, yes or no. Global like every device
     * setting, meaningful only where ScreenPin::available(), and cleared by
     * a factory reset like the rest. RAM-mirrored because Settings' Admin
     * tab reads it as it draws. In BoardKiosk.cpp. */
    ScreenPin::Choice screenPinChoice();
    void setScreenPinChoice(ScreenPin::Choice choice);

    /* Panel sleep. Backlight to zero and the controller to its low-power
     * state; the CPU stays up so touch still wakes it. This is NOT
     * esp_deep_sleep -- there is no wake source wired for that on this board.
     * displayWake() restores the user's brightness setting. Wrap the call in
     * a Watchdog::Pause guard so the 120ms panel wake delay does not look like
     * a hang. */
    void displaySleep();
    void displayWake();
    /** ILI9341 Sleep In / Sleep Out guard time, both directions. */
    static constexpr uint32_t PANEL_SLEEP_SETTLE_MS = 120;
    bool displayAsleep() const { return displayAsleep_; }
    DisplaySleepTelemetry displaySleepTelemetry() const { return displaySleepTelemetry_; }
    /* Per-player game visibility, keyed by the game's id
     * (GameVisibility::keyFor(id)), never by its launcher index. */
    bool gameVisible(GameVisibility::Key game, bool fallback = true);
    void setGameVisible(GameVisibility::Key game, bool visible);
    bool gameVisibleFor(GameVisibility::Key game, uint8_t profileIndex, bool fallback = true);
    /** False when nothing was stored, and the list is what it was: the
     *  player's table is full of other games -- SLOTS is half as long again
     *  as the catalogue -- or the storage did not take it. */
    bool setGameVisibleFor(GameVisibility::Key game, uint8_t profileIndex, bool visible);
    /* A player's whole table, and back again in ONE write -- for a screen
     * that shows or hides many games at a press. A write a game would be up
     * to fifty-seven of them. False when it was not stored, and the list is
     * what it was: Guest has no table, or the storage did not take it. */
    GameVisibility::Table visibilityOf(uint8_t profileIndex);
    bool storeVisibility(uint8_t profileIndex, const GameVisibility::Table& table);
    /* Counts writes of any player's table. A RAM read, so the runtime can
     * tell on every frame that a game was given or taken back -- from a
     * screen or from the serial console -- and work out again which card
     * folders may be read (CardGrant::Readable). */
    uint8_t visibilityEpoch() const { return visibilityEpoch_; }
    /* Schema 2 -> 3: the per-index visibility keys ("p0_gv12") become each
     * player's id-keyed blob. Board cannot know which game sits at an index,
     * so the runtime calls this straight after begin() with the key of the
     * game at each launcher index -- the index the old keys were read
     * against, so every player sees exactly what they saw before. */
    void migrateGameVisibility(const uint16_t* keyAtIndex, uint8_t count);
    String wifiSsid();
    String wifiPassword();
    /* The char* form is the real one, as with addPlayer(): the serial console
     * has the values in a stack buffer and should not build Strings to hand
     * them over. The String overload is kept for WifiApp. */
    void setWifiCredentials(const char* ssid, const char* password);
    void setWifiCredentials(const String& ssid, const String& password) {
        setWifiCredentials(ssid.c_str(), password.c_str());
    }
    void clearWifiCredentials();
    bool hasWifiCredentials();
    /* Off the network the console is on, or is still joining, with nothing
     * left that could bring it back there. For a network that is not to be
     * come back to: Forget, Reset device, and a join that was given up on. */
    void leaveWifi();
    void freshStation();   // stopped and started again, for a scan
    /* Onto the network just saved, at once, whatever the console is on: the
     * serial console's `wifi`. A station that rests because the panel sleeps
     * or a card game is open joins it as it wakes. */
    void joinChosenNetwork();
    /* A join the Wi-Fi screen was left in the middle of. It goes on, and the
     * network is saved once the console is on it, as the screen would have;
     * refused, or not made by `untilMs`, it is given up on and the console
     * goes back to the network that is saved. */
    void finishJoin(const char* ssid, const char* password, uint32_t untilMs);
    bool joiningWifi() const { return pendingSsid_[0] != '\0'; }
    /* A network is set up, as the first-time setup asks it: one is saved, or
     * one has just been chosen and is being joined. */
    bool wifiChosen() { return joiningWifi() || hasWifiCredentials(); }
    bool ntpEnabled();
    void setNtpEnabled(bool enabled);
    static constexpr uint8_t NTP_RESYNC_MIN_HOURS = 1;
    static constexpr uint8_t NTP_RESYNC_DEFAULT_HOURS = 6;
    static constexpr uint8_t NTP_RESYNC_MAX_HOURS = 24;
    uint8_t ntpResyncHours();
    void setNtpResyncHours(uint8_t hours);
    uint32_t ntpResyncIntervalMs() const;
    String ntpServer();
    void setNtpServer(const String& server);
    bool isWifiConnected();

    /* The name this console gives the router: DHCP option 12, the name in the
     * router's client list. One fixed word, the same from every console, so
     * it says what the device is and nothing about which one. Left alone, the
     * Arduino core makes this name up from the Wi-Fi MAC -- see
     * applyWifiHostname() in BoardNetwork.cpp. tools/check_privacy.py asserts
     * that this stays a literal and that nothing else names the station. */
    static constexpr char WIFI_HOSTNAME[] = "braino";
    /* Call before anything that can start the station interface. */
    static void applyWifiHostname();

    /* Update availability -- a NOTICE, not an OTA. The console never downloads
     * or installs firmware; it reads one static file, compares a version string
     * locally, and tells the owner where to go. Nothing about this device is
     * transmitted: no version, no board id, no query string. The reasoning, and
     * the rules that bound what a hostile response can do, are in
     * include/UpdateChannel.h and must be read before changing any of it. */
    static constexpr size_t VERSION_STR_CAP = 24;
    bool updateCheckEnabled();
    void setUpdateCheckEnabled(bool on);
    /** Newest version offered for THIS board, or "" if never learned. */
    const char* latestKnownVersion();
    /** True when latestKnownVersion() is newer than the running firmware. */
    bool updateAvailable();
    /** Epoch of the last successful check, 0 if there has never been one. */
    time_t lastUpdateCheckEpoch();
    /* Once per frame from the runtime; does real work at most once a day, and
     * only with Wi-Fi up, the clock synced, no game from a card open and a
     * heap that can carry the handshake (hal/UpdateGate.h). The runtime says
     * whether a game from a card is open and whether the card watcher is
     * running. True asks it to stop the watcher: the check is due and waits
     * only for that, so that it has the watcher's heap and no mount of the
     * card begins during the handshake. */
    bool tickUpdateCheck(bool cardGameOpen, bool cardsLooking);
    /* "a.b.c[-SUFFIX]" ordering. >0 when a is newer. A -SUFFIX pre-release
     * sorts BEFORE the release of the same number -- see the definition. */
    static int compareVersions(const char* a, const char* b);
    /* True while a banner is owed: an update stands, and either it has not
     * been announced at all or the last announcement was over a day ago. */
    bool updateNoticeDue();
    /** Record that the banner has just been shown. */
    void markUpdateNoticeShown();

    /* Time sync. Wi-Fi is used for nothing but NTP: we connect, set the clock,
     * and then re-issue the sync on the user's configured cadence so drift is
     * corrected without a busy recent-calls log.
     * Both calls are non-blocking; tickTimeSync() drives a small state machine
     * from the main loop. */
    void beginTimeSync();
    /** Force an immediate re-sync; ignores the automatic cadence. */
    void syncTimeNow();
    void applyTimeConfig();   // programs SNTP with the stored tz offset
    /* Queries an NTP server over raw UDP. Doubles as a diagnostic (it logs DNS
     * and reachability) and as a fallback: if lwIP's SNTP never answers we set
     * the clock from this reply directly. Returns true if the clock was set. */
    bool ntpUdpProbe(const char* host);
    void tickTimeSync();
    /* PUT WI-FI AWAY, driver and memory and all, and bring it back. The time
     * sync state machine is held still meanwhile.
     *
     * restWifi() is the first step, the station off the network; the second
     * comes a rest later (RadioRest.h) from tickTimeSync(), so no frame waits
     * for it. putWifiAwayNow() waits it out, a tenth of a second, for a game
     * from a card, which needs the memory before it can go on: only under a
     * screen that stands still. wakeWifi() brings the station back and joins
     * once nothing wants it away any more (WifiAway.h). Each blocks inside
     * its own Watchdog::Pause; none belongs on a render path. */
    void restWifi(WifiAway::Why why);
    void putWifiAwayNow();
    void wakeWifi(WifiAway::Why why);
    bool wifiResting() const { return wifiAway_.away(); }
    void takeWifiRoomEarly();
    /* RadioDuty (hal/RadioDuty.h): where the station is on demand, start it
     * for the time sync and the update check and stop it again once they
     * are done (BoardRadioDuty.cpp). Once per frame from the runtime; returns
     * at once everywhere else. */
    void tickRadioDuty();
    /* A screen that needs the network for itself -- Wi-Fi's scan and join --
     * holds the station up while it is open. Counted; every hold is let go
     * in the screen's end(). */
    void holdWifi(bool on);
    bool timeSynced() const;
    uint32_t lastTimeSyncMs() const;
    time_t lastTimeSyncEpoch() const;
    /* Time zone.
     *
     * Routers do not advertise a zone (DHCP option 100/101 exists but is
     * essentially never implemented), so we either look it up from the public
     * IP or let the user pick a named zone. Stored as minutes to support the
     * :30 and :45 zones. */
    int16_t tzOffsetMinutes();
    void setTzOffsetMinutes(int16_t minutes);
    /** False while the zone is still being auto-detected from the public IP. */
    bool tzZoneChosen();
    uint8_t tzZoneIndex();
    void setTzZoneIndex(uint8_t index);
    /* Back to automatic: the zone is looked up again, now if the network is
     * up and otherwise when it next is; not at all with the time off. */
    void setTzAutomatic();
    static uint8_t tzZoneCount();
    static const char* tzZoneName(uint8_t index);
    static const char* tzZonePosix(uint8_t index);
    /** Look the zone up from the public IP. Requires an active connection. */
    bool detectTimezone();
    bool tzAutoDetected() const { return tzAutoDetected_; }
    /* An automatic timezone is looked up once per boot, by whichever sync
     * reaches the network first -- the boot connect, or a join made in the
     * Wi-Fi screen. A chosen zone is never looked up. */
    void lookUpTimezoneOnce() {
        if (!tzZoneChosen() && !tzAutoDetected_) detectTimezone();
    }
    void setDisplayRotation(uint8_t rotation);
    uint8_t displayRotation() const;

    void setRgb(bool red, bool green, bool blue);

    /* The RGB case LED, wherever BOARD.rgb puts it. On GPIOs it is driven by
     * LEDC PWM for full-brightness colour mixing -- bright enough to light a
     * translucent case; on an I2C expander each channel is on or off, and
     * only a change of colour reaches the bus. setRgbColor() holds a colour; pulseRgb() shows
     * one for a moment and then fades out via tickRgb(), which the main loop
     * calls every frame. On an expander tickRgb() also holds the LED off for
     * as long as the panel sleeps -- see keepExpanderRgbDark(). */
    void setRgbColor(uint8_t r, uint8_t g, uint8_t b);
    void pulseRgb(uint8_t r, uint8_t g, uint8_t b, uint16_t ms);
    void tickRgb();

    /* Brings up the codec and the I2S stream. Called from begin(); a no-op
     * where the profile describes no codec. */
    void beginAudio();
    void setRgbEnabled(bool on);
    bool rgbEnabled();

    /* BLE presence beacon. A global device setting like theme and layout, not
     * a per-profile one -- the radio broadcasts the same thing whoever is
     * playing, and nothing profile-scoped ever reaches it. The advertisement
     * itself lives in hal/BleBeacon.h; this is only the on/off switch. */
    bool bleBeaconEnabled();
    void setBleBeaconEnabled(bool on);

    /* Nearby play -- the anonymous score exchange with other Braino devices.
     * Also a global device setting: it is a property of the radio, not of the
     * player, and the beacon is its master switch. Read every frame by
     * engine/NearbyPlay, so it keeps a RAM mirror like the rest of the hot
     * settings. The policy lives in engine/NearbyPlay.h; this is the switch. */
    bool nearbyEnabled();
    void setNearbyEnabled(bool on);

    /* Whether a find from a nearby console makes this one RING.
     *
     * Off leaves the banner and the LED and takes only the noise -- and with
     * it the unmute, which is the part worth knowing about: an alert flips the
     * mute switch so a silenced console can still be found, and puts it back
     * when the alert ends. An owner who does not want that has this switch.
     * Global, like every other device setting; the speaker belongs to whoever
     * is in the room. */
    bool findAlertEnabled();
    void setFindAlertEnabled(bool on);

    /* Settings' "Who is playing what": whether this console tells its players
     * what others nearby play and score. It changes what is shown here and
     * nothing that is sent, and who is nearby is told either way. */
    bool nearbyNewsShown();
    void setNearbyNewsShown(bool on);

    /* Local labels for the devices Nearby can see -- "RAVI" against the tag
     * A4F2, so a poke says who rather than what.
     *
     * THIS NEVER LEAVES THE DEVICE. BleBeacon does not read it and must never
     * be given a reason to: the advertisement composes its name from the
     * family id and the hardware id, and a label reaching the payload would be
     * a privacy defect rather than a bug. Storing is not collecting -- these
     * live in this device's own NVS beside the scores, and the radio stays as
     * anonymous as it was. See docs/BLE_BEACON_SPEC.md.
     *
     * Global rather than profile-scoped, deliberately. The other consoles in
     * the room are the same consoles whoever is holding this one, so this is a
     * device fact like Wi-Fi credentials. It also avoids a trap: saveBlob() is
     * transparently profile-prefixed and Guest silently DROPS writes, so a
     * guest naming a peer would watch it work and then lose it.
     *
     * Mirrored in RAM because the Nearby list resolves a label per peer per
     * rebuild, and Preferences is flash-backed. */
    static constexpr uint8_t PEER_NAME_MAX = 10;
    static constexpr uint8_t PEER_NAME_SLOTS = 8;

    /** The label for a device id, or nullptr when it has never been named. */
    const char* peerName(const char* deviceId);

    /* Name a device, or forget it by passing nullptr or an empty string.
     * Returns false when the id is malformed or every slot is taken by some
     * other device. */
    bool setPeerName(const char* deviceId, const char* name);
    /** Whether a device other than this one has that name, here or not. */
    bool peerNameTaken(const char* name, const char* exceptId);
    bool drawBmp(const char* path, int16_t x, int16_t y, int16_t maxW, int16_t maxH);
    uint8_t networkActivityCount() const;
    NetworkActivity networkActivity(uint8_t newestFirstIndex) const;

    /* Every request made to the internet in the last 31 days, with what came
     * back (hal/TrafficLog.h, BoardTraffic.cpp). Kept in NVS, never sent.
     * Loaded on first use and expired against the clock on every call, so
     * read it on a rebuild, not per frame. */
    const Traffic::Log& trafficLog();

private:
    /* WiFi.mode(WIFI_STA) and WiFi.begin() with the saved network, the
     * station named first. Shared by beginTimeSync() and the wake from a
     * station rest. */
    void joinSavedNetwork(uint32_t now);
    bool startStationAgain(WifiAway::Why why);   // wakeWifi() without the join
    void tickPendingJoin(uint32_t now);
    void dropPendingJoin();

    struct RawTouch {
        bool down = false;
        int16_t x = 0;
        int16_t y = 0;
        uint16_t pressure = 0;
    };

    uint16_t readTouchAdc(uint8_t command);
    /* One dispatcher, two implementations, chosen at compile time from the
     * board's TouchKind -- so a board carries only the controller it wires. */
    /* One dispatcher, two implementations. Both are DECLARED on every board --
     * an unused member declaration costs nothing, and guarding the declaration
     * as well as the definition just means the two guards can disagree, which
     * they promptly did. Only the definitions are compiled conditionally, in
     * BoardTouch.cpp, so a board still carries just the controller it wires. */
    RawTouch readRawTouch();
    RawTouch readResistiveTouch();
    RawTouch readCapacitiveTouch();
    bool waitForStableRaw(int16_t& rawX, int16_t& rawY);
    bool loadTouchCalibration();
    void saveTouchCalibration();
    bool mapTouch(const RawTouch& raw, int16_t& x, int16_t& y) const;
    void beep(uint16_t frequency, uint16_t ms);

    TFT_eSPI tft_;
    Preferences prefs_;
    TouchCalibration cal_;
    TouchPoint lastTouch_;
    /* Previous sample of the BOOT key, for the edge in pollBootButton(). */
    bool bootButtonDown_ = false;
#if GUME_HAS_NAV_KEYS
    /* The Core's key port as last read, kept for a failed read. */
    uint8_t keyLevel_ = 0xFF;
#endif
    uint8_t displayRotation_ = 1;

    enum class TimeSyncState : uint8_t { Idle, Connecting, Syncing, Synced };
    TimeSyncState timeSyncState_ = TimeSyncState::Idle;
    uint32_t timeSyncStartedMs_ = 0;
    uint32_t lastSyncAttemptMs_ = 0;
    uint32_t lastResyncMs_ = 0;
    uint32_t lastWifiBeginMs_ = 0;   // throttles our own WiFi.begin()
    WifiAway wifiAway_;              // who wants the station away just now
    RadioRest wifiRest_;             // how far putting it away has got
    WifiHeld wifiHeld_;              // what its driver holds of the heap just now
    JoinAgain joinAgain_;            // a join the router refused, asked for again
    bool rejoinDue_ = false;         // woken within the rest: join after it
    void tickWifiAway(uint32_t now);
    void tickJoinAgain(uint32_t now);
    bool tzAutoDetected_ = false;
    /* finishJoin()'s network, in memory alone until it is joined: the longest
     * name and password there are. */
    char pendingSsid_[33] = {};
    char pendingPass_[65] = {};
    uint32_t pendingUntilMs_ = 0;

    /* Credentials are cached in RAM. hasWifiCredentials() is polled every
     * loop by the time-sync state machine; hitting NVS at ~27Hz wasted
     * cycles and flooded the log with nvs_get_str NOT_FOUND errors. */
    String wifiSsidCache_;
    String wifiPassCache_;
    char shownName_[32] = {};           // shownProfileName()
    bool wifiCacheLoaded_ = false;
    /* 2: the scoped key format, migrated in begin(). 3: game visibility
     * keyed by id, migrated by migrateGameVisibility() once the runtime can
     * say which game is at which index. "schema" reads 3 only when both are
     * done. */
    static constexpr uint16_t KEY_SCHEMA_VERSION = 2;
    static constexpr uint16_t STORAGE_SCHEMA_VERSION = 3;
    static constexpr size_t STORAGE_KEY_CAP = 16;   // NVS keys cap at 15 chars + NUL
    void loadWifiCache();
    void migrateStorageSchema();
    void logStorageUsage(const char* context);
    bool clearProfileSlot(uint8_t slot);
    void moveProfileSlot(uint8_t fromSlot, uint8_t toSlot);
    void scopedKey(char* out, size_t cap, const char* key);
    static void scopedKeyForProfile(char* out, size_t cap, uint8_t profileIndex, const char* key);
    static void legacyScopedKeyForProfile(char* out, size_t cap, uint8_t profileIndex, const char* key);
    void logNetworkActivity(const char* fmt, ...);
    void noteTimeSyncSuccess();
    /* Whether the console may ask the internet anything at all: a network
     * saved and the time on. Asked by every call that makes a request. */
    bool mayAskInternet();
    void stopTimeSync();
    /* BoardTraffic.cpp: one call at the place each request is made. */
    void recordTraffic(const Traffic::Entry& entry);
    void loadTraffic();
    void saveTraffic();
    /* lwIP's SNTP client asks on its own schedule, on its own task; its
     * answers are counted there and recorded here, from the loop. */
    void watchSntp();
    void drainSntpAnswers();
    /* The clock has just been set: date what was recorded before it. */
    void trafficClockSet();
    static Traffic::Host ntpHostFor(const char* host, const char* setServer);
    void loadNtpEnabled();
    void loadUpdateState();
    bool fetchUpdateManifest();
    /* The body of an HTTP reply, into the caller's buffer: at most `want`
     * bytes, and no longer than `withinMs` in all. Both of the firmware's
     * HTTP requests read their reply through this and nothing else -- see
     * the definition in BoardNetwork.cpp for what it refuses. */
    static size_t readHttpBody(WiFiClient* stream, char* out, size_t want,
                               uint32_t withinMs);
    bool updateStateLoaded_ = false;
    bool updateCheckEnabled_ = true;
    char latestVersion_[VERSION_STR_CAP] = {0};
    time_t lastUpdateCheckEpoch_ = 0;
    char notifiedVersion_[VERSION_STR_CAP] = {0};   // what the last notice said, and when
    time_t notifiedEpoch_ = 0;
    uint32_t updateAttemptMs_ = 0;
    /* What the runtime said at the last tickUpdateCheck(): a game from a
     * card is open, so the check waits and no radio is wanted for it. */
    bool updateHeldOff_ = false;
    /* RadioDuty's view of the update check: enabled, a day since the last
     * one, not just tried, and not held off (BoardUpdate.cpp). */
    bool updateCheckWanted();
    bool radioWorkDue(uint32_t nowMs);
    uint32_t radioUpSinceMs_ = 0;    // when the station last started; 0 unknown
    uint32_t radioRetryAtMs_ = 0;    // not before this after work kept failing
    uint8_t wifiHolds_ = 0;
    void loadNtpResyncHours();
    static uint8_t clampNtpResyncHours(uint8_t hours);

    /* RAM mirrors of the settings that are read every frame.
     *
     * Preferences is flash-backed: every getter is a hash lookup into NVS, and
     * several of these were being hit at frame rate. screenSaverSeconds() ran
     * once per loop iteration; gameVisible() ran up to ~180 times per launcher
     * repaint and built three String temporaries each time, which broke the
     * memory rule as well as the frame budget.
     *
     * Write-through: the setters update the mirror and NVS together, so a
     * stale read is not possible. The Wi-Fi credentials already worked this
     * way -- this extends the same pattern to the rest of the hot settings. */
    bool profileCached_ = false;
    uint8_t playersEpoch_ = 0;
    uint8_t visibilityEpoch_ = 0;
    uint8_t cachedProfile_ = 0;
    bool themeCached_ = false;
    uint8_t cachedLanguage_ = 0;
    bool languageCached_ = false;
    uint8_t cachedSetupStage_ = 0;
    bool setupStageCached_ = false;
    uint8_t cachedTheme_ = 0;
    bool layoutCached_ = false;
    uint8_t cachedLayout_ = 0;
    bool flipCached_ = false;
    bool cachedFlip_ = false;
    /* What the owner stored, read through the mirrors above. layoutMode() and
     * screenFlipped() may answer otherwise -- the pose, or a screen that
     * cannot turn (hal/ScreenOrientation.h); these never do, and write
     * nothing. */
    bool storedPortrait();
    bool storedFlipped();
    bool autoRotCached_ = false;
    bool cachedAutoRot_ = true;
    bool idleCached_ = false;
    uint16_t cachedIdleSecs_ = 0;
    bool idleActionCached_ = false;
    uint8_t cachedIdleAction_ = 0;
    bool sleepSecsCached_ = false;
    uint16_t cachedSleepSecs_ = 0;
    bool wakeLockCached_ = false;
    bool saverStyleCached_ = false;
    uint8_t cachedSaverStyle_ = 0;
    /* Tag, hyphen, eight hex characters, terminator. Mirrored because the boot
     * banner, System Info and any tool asking "which board is this?" all read
     * it, and it never changes while the device is up. */
    char cachedDeviceId_[20] = {0};
    bool cachedWakeLock_ = true;
    bool lettersCached_ = false;
    bool cachedLetters_ = true;
    bool unplayableCached_ = false;
    bool cachedUnplayable_ = true;
    bool deepSleepCached_ = false;
    bool cachedDeepSleep_ = false;
    bool screenPinCached_ = false;
    ScreenPin::Choice cachedScreenPin_ = ScreenPin::Choice::Unasked;
    bool ntpEnabledCached_ = false;
    bool cachedNtpEnabled_ = true;
    bool ntpResyncCached_ = false;
    uint8_t cachedNtpResyncHours_ = NTP_RESYNC_DEFAULT_HOURS;
    bool nearbyCached_ = false;
    bool cachedNearby_ = false;
    bool findAlertCached_ = false;
    bool cachedFindAlert_ = true;
    bool nearbyNewsCached_ = false;
    bool cachedNearbyNews_ = true;

    /* Fixed slots, no allocation, written as one blob. 8 x 16 bytes is 128
     * bytes of NVS and matches BleScan::MAX_SIGHTINGS -- there is no point
     * being able to name more devices than the scanner can hold. */
    struct PeerLabel {
        char id[5] = {0};
        char name[PEER_NAME_MAX + 1] = {0};
    };
    bool peerNamesCached_ = false;
    PeerLabel peerLabels_[PEER_NAME_SLOTS];
    void loadPeerNames();
    bool soundCached_ = false;
    bool cachedSound_ = true;
#if GUME_SOUND_SETS
    bool soundSetCached_ = false;
    uint8_t cachedSoundSet_ = SoundSets::DEFAULT_SET;
#endif
    /* The volume and the brightness, as applied, with what a step of their
     * minus and plus still owes storage. The brightness was an NVS read on
     * every call. */
    LevelSlide::Level volumeLevel_;
    LevelSlide::Level brightLevel_;
    void applyVolume(uint8_t percent);   // per backend: BoardAudioBackend.cpp, host/src/HostAudio.cpp
    bool adminIdxCached_ = false;
    uint8_t cachedAdminIdx_ = 0;
    bool adminPinCached_ = false;
    uint16_t cachedAdminPin_ = 0;
    bool displayAsleep_ = false;
    uint8_t lampLevel_ = 100;
    DisplaySleepTelemetry displaySleepTelemetry_{};

    /* The NTP server name handed to lwIP, owned for the lifetime of the board.
     *
     * lwIP's sntp_setservername() keeps the pointer it is given; it does not
     * copy the string. applyTimeConfig() used to pass ntpServer().c_str() --
     * the buffer of a String temporary destroyed at the end of that statement
     * -- leaving the SNTP daemon holding freed heap that it dereferences on
     * its own schedule, hours later. See applyTimeConfig().
     *
     * appliedTz_ records what was last programmed so applyTimeConfig() can be
     * idempotent, rather than tearing SNTP down and back up every resync. */
    static constexpr size_t NTP_NAME_CAP = 64;
    static constexpr size_t TZ_SPEC_CAP = 64;
    char ntpServerName_[NTP_NAME_CAP] = {0};
    char appliedTz_[TZ_SPEC_CAP] = {0};
    bool sntpConfigured_ = false;

    /* The game visibility of one profile, mirrored from its "p<N>_gvis" blob
     * (see GameVisibility.h). Loaded in one read, then answered from RAM:
     * gameVisible() is asked for every tile on every launcher repaint. A game
     * with no entry is at its default, which the caller passes in. */
    bool visibilityCached_ = false;
    uint8_t visibilityProfile_ = 0xFF;
    /* The active player's own look, and whose it is (0xFF: not loaded). */
    uint8_t lookProfile_ = 0xFF;
    PlayerLook::Look look_;
    PlayerLook::Look activeLook();
    GameVisibility::Table visibility_;
    void loadVisibility(uint8_t profileIndex);
    /** Build "p<N>_gvis" without allocating. */
    static void visibilityKey(char* out, size_t cap, uint8_t profileIndex);

    /* One battery sample shared by every accessor. Two battery getters were
     * once called while drawing a single top bar, and each ran its own
     * blocking 10ms conversion.
     *
     * The sampling then became a 2s cache, which was cheap on average but paid
     * for by whichever frame happened to find it expired -- almost always a
     * top bar being drawn. It now runs on its own task at this period, and the
     * accessors do nothing but copy the snapshot below. See sampleBattery(). */
    static constexpr uint32_t BATTERY_SAMPLE_MS = 2000;

    /* What the readers see: one sample and its percentage, swapped together
     * so a caller cannot mix a voltage from one sample with a percentage from
     * the next. Written only by the battery task. */
    struct BatteryPublic {
        BatteryTelemetry sample{};
        int8_t pct = -1;
    };
    BatteryPublic batteryPublished_{};
    std::atomic<int8_t> charger_{-1};
    inline static std::atomic<bool> batteryFitted_{true};
    void sampleCharger();
    portMUX_TYPE batteryMux_ = portMUX_INITIALIZER_UNLOCKED;
    TaskHandle_t batteryTaskHandle_ = nullptr;

    void beginBatteryMonitor();
    void sampleBattery();
#if GUME_HAS_ATTAKY_MODULES
    /* The battery module's path of sampleBattery(): whatever the module table
     * reads, on a board whose profile names a fuel gauge. BoardModules.cpp. */
    void sampleModuleBattery();
#endif
    /* The deadband both paths share: moves displayPct_ towards a fresh raw
     * percentage only when it has genuinely moved. Battery task only. */
    void settleDisplayPercent(int8_t raw);
    BatteryPublic batterySnapshot();
    static void batteryTask(void* arg);

    /* Gauge smoothing: separate low-pass filter for the battery percentage
     * display, with a long time constant. This ignores load transients (SPI
     * bursts, backlight steps, Wi-Fi activity) while still responding to real
     * discharge over minutes. Updated once per fresh battery sample, on the
     * battery task. */
    void updateGaugeFilter(float volts);
    float gaugeFilteredV_ = 0.0f;
    bool gaugeFilterReady_ = false;

    /* Display deadband, on top of the gauge filter. One percent is about 2mV
     * on the mid-discharge plateau -- under two ADC counts -- so the mapped
     * percentage crosses a boundary far more often than the pack discharges.
     * getBatteryPercent() explains what this costs and why the endpoints are
     * exempt. It holds back the percentage only -- the voltage, the charge
     * verdict and the gauge filter are all untouched by it. */
    static constexpr int8_t PERCENT_DEADBAND = 2;
    int8_t curvePercent(float vBat) const;
    /* The curve with its top moved to `fullVolts` (0: the curve's own), for a
     * battery module that reads full below 4.20 V. */
    int8_t curvePercentTo(float vBat, float fullVolts) const;
    int8_t displayPct_ = -1;   // -1 until the first good sample

    bool rgbReady_ = false;
    uint32_t rgbHoldUntilMs_ = 0;
    uint8_t rgbR_ = 0, rgbG_ = 0, rgbB_ = 0;
#if GUME_HAS_IO_EXPANDER
    /* What an expander LED is KNOWN to show, one bit a channel -- recorded
     * only when the bus took the write -- or RGB_EXPANDER_UNKNOWN: before the
     * first write, after one the part did not answer, and on the way into
     * panel sleep, when it is checked against the part rather than believed.
     * Unknown never equals a colour, so the next call always reaches the bus. */
    static constexpr uint8_t RGB_EXPANDER_UNKNOWN = 0xFF;
    uint8_t rgbExpanderBits_ = RGB_EXPANDER_UNKNOWN;
    void driveExpanderRgb(bool red, bool green, bool blue);
    /* The expander LED held off while the panel sleeps; nothing otherwise.
     * `recheck` forgets what the LED was believed to show first, so the part
     * itself is asked. Costs no bus traffic once off has been confirmed. */
    void keepExpanderRgbDark(bool recheck);
#else
    void keepExpanderRgbDark(bool) {}
#endif
    uint32_t lastTimeSyncMs_ = 0;
    time_t lastTimeSyncEpoch_ = 0;
    static constexpr uint8_t NETWORK_ACTIVITY_CAP = 8;
    NetworkActivity networkActivity_[NETWORK_ACTIVITY_CAP]{};
    uint8_t networkActivityNext_ = 0;
    uint8_t networkActivityUsed_ = 0;
    /* 2,052 bytes, static like the rest of the board: the log allocates
     * nothing, and is read from NVS once. */
    Traffic::Log trafficLog_;
    bool trafficLoaded_ = false;
};

#include "BoardAccess.h"
