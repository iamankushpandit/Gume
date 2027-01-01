// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Board.h"
#include "CardProbe.h"

/* For Board::deviceId(): the MAC and the clocks are the ingredients, mbedtls
 * does the one-way step that stops the MAC being recoverable from the result.
 * OUTSIDE the capacitive-touch guard below -- these have nothing to do with
 * touch, and putting them inside it compiled them out on every resistive
 * board, which is most of them. */
#include <esp_mac.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <time.h>
#include <mbedtls/sha256.h>
#include <mutex>

#if GUME_TOUCH_CAPACITIVE
#include <Wire.h>
#endif

#include "BleBeacon.h"
#include "BoardExpander.h"
#include "PanelLamp.h"
#include "modules/Modules.h"
#include "ui/Ui.h"
#include "ui/Lang.h"

Board::Board() {}

#if !GUME_TOUCH_CAPACITIVE
namespace {
/* The bit-banged XPT2046 bus, idle: clock low, chip deselected. Called twice
 * on a board with DAC audio -- see the second call in Board::begin(). */
void configureResistiveTouchPins() {
    pinMode(BOARD.touch.mosi, OUTPUT);
    pinMode(BOARD.touch.miso, INPUT);
    pinMode(BOARD.touch.sclk, OUTPUT);
    pinMode(BOARD.touch.cs, OUTPUT);
    pinMode(BOARD.touch.irq, INPUT);
    digitalWrite(BOARD.touch.cs, HIGH);
    digitalWrite(BOARD.touch.sclk, LOW);
}
}  // namespace
#endif

void Board::begin() {
    Serial.begin(115200);
    delay(100);

    /* Every peripheral below is optional in the profile. A board that does not
     * wire one sets PIN_NONE and skips it here -- that is what makes a port a
     * header rather than a patch. Touch and the panel are not optional. */
    if (BOARD.hasBatteryAdc()) {
        pinMode(BOARD.battery.adcPin, INPUT);
    }
    /* Takes the first reading synchronously and then hands the gauge to its own
     * task, so no frame ever pays for a conversion. Safe on a board with no
     * sense line: it publishes the zeroed snapshot and starts nothing. A fuel
     * gauge is on the touch bus, which is not up yet, so that board starts its
     * monitor below, once Wire is. */
    if (!BOARD.hasFuelGauge()) {
        beginBatteryMonitor();
    }

    if (BOARD.hasBacklightControl()) {
        pinMode(BOARD.panel.backlightPin, OUTPUT);
        digitalWrite(BOARD.panel.backlightPin, BOARD.panel.backlightActiveHigh ? HIGH : LOW);
    }

    /* An LED on an expander waits for the I2C bus, below. */
    if (BOARD.hasRgbLed() && BOARD.rgb.expander == 0) {
        if (BOARD.rgb.r != PIN_NONE) pinMode(BOARD.rgb.r, OUTPUT);
        if (BOARD.rgb.g != PIN_NONE) pinMode(BOARD.rgb.g, OUTPUT);
        if (BOARD.rgb.b != PIN_NONE) pinMode(BOARD.rgb.b, OUTPUT);
        setRgb(false, false, false);
    }

    /* A speaker pin driven by the built-in DAC is claimed by beginAudio(), and
     * must not be configured as a plain GPIO first: this ran long before
     * beginAudio() and left the digital output driver enabled and holding the
     * pin low, on the pad the DAC is about to take over. Idling it is the
     * DAC's job, and it does that by writing mid-scale.
     *
     * On a board whose speaker is a bare pin with no DAC behind it, driving it
     * low is still the right thing -- that is what stops a transducer sitting
     * with a DC level across it. */
#if !GUME_HAS_AUDIO_DAC
    if (BOARD.hasSpeaker()) {
        pinMode(BOARD.audio.speakerPin, OUTPUT);
        digitalWrite(BOARD.audio.speakerPin, LOW);
    }
#endif

    /* An input, and only ever an input. BOOT has an external pull-up on every
     * board here, but asking for the internal one costs nothing and means the
     * profile does not have to promise the external one exists. Driving this
     * pin is what would be dangerous -- it is the ROM's download-mode strap --
     * so nothing in this firmware ever makes it an OUTPUT. */
    if (BOARD.hasBootButton()) {
        pinMode(BOARD.button.bootPin,
                BOARD.button.activeLow ? INPUT_PULLUP : INPUT_PULLDOWN);
    }

    /* Guarded by the preprocessor, not `if constexpr`: in a non-template
     * function both arms of an `if constexpr` are still compiled, so the
     * capacitive arm alone dragged Wire into every resistive build. */
#if GUME_TOUCH_CAPACITIVE
    {
        pinMode(BOARD.touch.irq, INPUT_PULLUP);
        /* ASSERT reset here and RELEASE it after the panel comes up.
         *
         * The controller must be brought out of reset before the first
         * transaction, or a chip that is present answers nothing and the pins
         * take the blame. It needs a hold low, then a settle before it
         * acknowledges its own address -- but neither has to be a delay().
         * tft_.init() runs a full panel init sequence between the two halves,
         * which is tens of milliseconds of real work, and the NVS and profile
         * setup below covers the settle before the first pollTouch(). Blocking
         * boot for 320ms to wait for something the boot was going to do anyway
         * would be waste, and check_frame_rules.py is right to refuse it. */
        if (BOARD.touch.reset != PIN_NONE) {
            pinMode(BOARD.touch.reset, OUTPUT);
            digitalWrite(BOARD.touch.reset, LOW);
        }
#if GUME_HAS_IO_EXPANDER
        /* The same hold, through an expander. That needs the bus up now,
         * rather than after the panel as on a board with a GPIO reset. */
        if (BOARD.touch.resetExpanderAddress != 0) {
            Wire.begin(BOARD.touch.sda, BOARD.touch.scl, BOARD.touch.i2cHz);
            BoardExpander::driveTouchReset(false);
        }
#endif
    }
#else
    configureResistiveTouchPins();
#endif

    tft_.init();
    /* Some panels come up with their colours inverted relative to the driver
     * TFT_eSPI was built with, and this is the ONE line that fixes it.
     *
     * TFT_eSPI's own TFT_INVERT_COLORS macro does NOT do this job here: it is
     * only consulted by the ST7789 and ST7735 init sequences. Build an
     * ILI9341 driver and define it and absolutely nothing happens -- which is
     * exactly what happened on the bench, twice, and looked like the flag
     * being ignored rather than being inapplicable.
     *
     * So the profile states it and the call is made here, after init() and
     * before anything is drawn. A board whose panel is genuinely the driver's
     * own answers false and nothing is sent. */
    if (BOARD.panel.invertColours) {
        tft_.invertDisplay(true);
    }
    tft_.setRotation(BOARD.panel.landscapeRotation);
    displayRotation_ = BOARD.panel.landscapeRotation;
    tft_.setTextWrap(false, false);
    tft_.fillScreen(Ui::bg());

#if GUME_TOUCH_CAPACITIVE
    /* Release the touch controller. The panel init above was its reset pulse;
     * everything below is its settling time, and the first pollTouch() does
     * not happen until the loop starts. */
    if (BOARD.touch.reset != PIN_NONE) {
        digitalWrite(BOARD.touch.reset, HIGH);
    }
#if GUME_HAS_IO_EXPANDER
    if (BOARD.touch.resetExpanderAddress == 0) {
        Wire.begin(BOARD.touch.sda, BOARD.touch.scl, BOARD.touch.i2cHz);
    }                                               // else the bus is already up
    /* An expander this firmware drives no port of still has to be told so.
     *
     * An AW9523 strapped to its lowest address powers up with all sixteen
     * ports OUTPUTS driving LOW, and on the Attaky Core that part (0x58) is
     * where the other chips' interrupt outputs arrive: touch, the IMU, the
     * power module's gauge, the gamepad's and keyboard's halves and the
     * second expander. Never written, it held every one of those lines low
     * against its owner's output or pull-up for as long as the console ran.
     * Inputs are high-impedance, which is what a line nobody here uses
     * should see; park() is allInputs() plus the part's own interrupt
     * output switched off, since nothing reads that either.
     *
     * Before the touch controller is let out of reset, because one of those
     * lines is its interrupt, and before the module table or the battery
     * task read anything. The two INPUT registers are logged afterwards:
     * with nothing driving them they are the lines' own levels, which is
     * the only place a bench can read them. */
    if (BOARD.parked.parkedExpander != 0) {
        const uint8_t parked = BOARD.parked.parkedExpander;
        BoardExpander::park(parked);
        uint8_t p0 = 0;
        uint8_t p1 = 0;
        if (BoardExpander::readInputs(parked, p0, p1)) {
            Serial.printf("[expander] 0x%02X inputs P0=0x%02X P1=0x%02X\n", parked, p0, p1);
        } else {
            Serial.printf("[expander] 0x%02X not answering\n", parked);
        }
    }
    if (BOARD.touch.resetExpanderAddress != 0) {
        BoardExpander::driveTouchReset(true);
    }
    if (BOARD.hasNavKeys() && BOARD.keys.keyExpander != BOARD.touch.resetExpanderAddress) {
        BoardExpander::allInputs(BOARD.keys.keyExpander);
    }
    /* After the reset is released, because that writes the whole bank; this
     * then touches only the LED's own bits. */
    if (BOARD.rgb.expander != 0) {
        BoardExpander::setupLed();
        setRgb(false, false, false);
    }
#else
    Wire.begin(BOARD.touch.sda, BOARD.touch.scl, BOARD.touch.i2cHz);
#endif
    if (BOARD.hasFuelGauge()) {
        beginBatteryMonitor();                      // the gauge's bus is up now
    }
#endif

    prefs_.begin("cydkids", false);
    migrateStorageSchema();
    logStorageUsage("boot");
    /* Before any radio code: the station is named here, once, so the core's
     * MAC-derived default is never the name in force. See BoardNetwork.cpp. */
    applyWifiHostname();
    loadNtpEnabled();
    takeWifiRoomEarly();
    loadNtpResyncHours();
    /* A new console starts at medium light and sound (StartLevels.h). Asked
     * here, before anything of this start is recorded: the runtime adds the
     * administrator and opens the setup after this. A power cut before that
     * leaves the console as new as it was, and with the levels it has. */
    const bool isNew = StartLevels::newConsole(setupStage(), playerCount());
    if (isNew && PanelLamp::ours() && !prefs_.isKey("bright")) {
        setBrightness(BRIGHTNESS_MEDIUM);           // and lights the panel with it
    } else {
        applyBrightness();
    }
    if (StartLevels::lettersStartOff(isNew, prefs_.isKey("letters"), BOARD.hasKeyboard())) {
        setLettersShown(false);
    }
    loadTouchCalibration();
    /* What is clipped on: the profile says where each module could be, and
     * this decides whether it is there (hal/modules/Modules.h). Before audio
     * as well as before the SD slot: on Media I/O the GPS's line is the
     * amplifier's bit clock, and the LoRa/GPS probe listens to it. Nothing on
     * a board without modules. */
    Modules::probeAll();
    beginAudio();
    /* The sound after audio is up, and nothing has sounded yet. On Android the
     * level audio starts with gives way to the tablet's own, and one set from
     * then on is put on the tablet. */
    if (isNew && hasSound() && !prefs_.isKey("sndVol")) setVolume(AUDIO_VOLUME_MEDIUM);
#if GUME_HAS_AUDIO_DAC && !GUME_TOUCH_CAPACITIVE && !defined(TOUCH_CS)
    /* Again, after audio. On the 2.8-inch boards the touch clock is a DAC pad;
     * beginAudio() hands it back, and this puts it back into the state the
     * touch driver expects. Cheap, idempotent, and the difference between a
     * board with sound and a board with sound and touch -- see BoardConfig.h.
     *
     * NOT on a board where touch shares the display's bus (TOUCH_CS defined:
     * the E32R40T and E32R32P). There the touch pins ARE the panel's MOSI,
     * MISO and SCLK, and this runs after tft_.init(): pinMode() on them
     * re-routes the pads from the SPI peripheral to plain GPIO, and every
     * draw after that goes nowhere. The 4-inch came up with a dark panel and a
     * perfectly healthy serial log. The first call, before tft_.init(), is
     * harmless on those boards because init() takes the pads back. */
    configureResistiveTouchPins();
#endif
    mountSd();
    BleBeacon::begin(bleBeaconEnabled());
}

namespace {
constexpr int8_t SD_CS = BOARD.sd.cs;
constexpr int8_t SD_MOSI = BOARD.sd.mosi;
constexpr int8_t SD_MISO = BOARD.sd.miso;
constexpr int8_t SD_SCLK = BOARD.sd.sclk;
constexpr uint32_t SD_HZ = BOARD.sd.spiHz;

std::recursive_mutex& sdLock() {
    static std::recursive_mutex lock;
    return lock;
}
uint8_t sdDepth = 0;       // holds outstanding, under sdLock()
bool sdSeen = false;       // what the last look at the slot found
bool sdBusUp = false;
bool sdBad = false;        // a card is in, and nothing Braino can read on it
bool sdFailed = false;     // this card looked right and would not mount: left alone until it is out
}  // namespace

bool Board::sdReady() const {
    return sdSeen;
}

bool Board::sdUnreadable() { return sdBad; }

bool Board::sdHold() {
    if (SD_CS == PIN_NONE) return false;
    /* On a board with modules, the slot is used only if the module wearing
     * its lines provides it; the table has already said which module that
     * is. Driving somebody else's lines as an SD card is what it prevents.
     * A constant true on every other board. */
    if (!Modules::allows(ModuleCapability::Storage)) return false;
    sdLock().lock();
    if (sdDepth > 0) {
        ++sdDepth;
        return true;
    }
    static SPIClass bus(VSPI);
    if (!sdBusUp) {
        bus.begin(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
        sdBusUp = true;
    }
    /* How many files may be open at once, and so how much heap the mount
     * holds: FATFS keeps a file object with its own sector buffer for every
     * one. The core's default is five, about 4 KB each on top of the
     * volume's own work area. Nothing here holds more than two at once: a
     * folder being walked (one) and an entry in it being read (two). */
    constexpr uint8_t SD_MAX_OPEN_FILES = 2;
    /* Asked before it is mounted, unless it was good the last time: a mount
     * that fails is not safe to make again and again (CardProbe.h). */
    const bool knownGood = sdSeen;
    const CardFormat::Slot slot = knownGood ? CardFormat::Slot::Readable : CardProbe::look(bus, SD_CS, SD_HZ);
    if (slot == CardFormat::Slot::Empty) sdFailed = false;
    const bool mount = slot == CardFormat::Slot::Readable && !sdFailed;
    sdSeen = mount && SD.begin(SD_CS, bus, SD_HZ, SD_ROOT, SD_MAX_OPEN_FILES);
    if (mount && !sdSeen && !knownGood) sdFailed = true;   // a good card that fails was taken out
    sdBad = slot == CardFormat::Slot::Unreadable || sdFailed;
    if (!sdSeen) {
        SD.end();
        sdLock().unlock();
        return false;
    }
    sdDepth = 1;
    return true;
}

void Board::sdLetGo() {
    if (sdDepth == 0) return;
    if (--sdDepth == 0) SD.end();
    sdLock().unlock();
}

bool Board::mountSd() {
    const bool found = sdHold();
    if (found) sdLetGo();
    // The log alone. The status light used to come on here, red with no card
    // in, and stay on, whatever the Light setting said: no card is no fault.
    if (SD_CS != PIN_NONE) Serial.printf("SD card: %s\n", found ? "found" : "none");
    return found;
}

String Board::profileName(uint8_t index) {
    if (index == GUEST_INDEX) return String("Guest");
    char key[10];
    snprintf(key, sizeof(key), "pname%u", index);
    const String stored = prefs_.isKey(key) ? prefs_.getString(key, "") : String();
    if (stored.length() > 0) return stored;
    return String("Player ") + static_cast<int>(index + 1);
}

const char* Board::shownProfileName(uint8_t index) {
    if (index == GUEST_INDEX) return Lang::tr("Guest");
    char key[10];
    snprintf(key, sizeof(key), "pname%u", index);
    shownName_[0] = '\0';
    if (prefs_.isKey(key)) prefs_.getString(key, shownName_, sizeof(shownName_));
    if (shownName_[0] == '\0') {
        snprintf(shownName_, sizeof(shownName_), Lang::tr("Player %u"),
                 static_cast<unsigned>(index + 1));
    }
    return shownName_;
}

void Board::copyProfileName(uint8_t index, char* out, size_t cap) {
    if (out == nullptr || cap == 0) return;
    out[0] = '\0';
    if (index == GUEST_INDEX) {
        snprintf(out, cap, "Guest");
        return;
    }
    char key[10];
    snprintf(key, sizeof(key), "pname%u", index);
    if (prefs_.isKey(key)) prefs_.getString(key, out, cap);
    // Same fallback as profileName(): an unnamed slot is "Player N".
    if (out[0] == '\0') snprintf(out, cap, "Player %u", (unsigned)(index + 1));
}

bool Board::setProfileName(uint8_t index, const char* name) {
    if (index >= MAX_PLAYERS) return false;
    char key[10];
    snprintf(key, sizeof(key), "pname%u", index);
    // Same PROFILE_NAME_MAX truncation substring() applied, without a temporary.
    char stored[PROFILE_NAME_MAX + 1];
    strncpy(stored, name ? name : "", PROFILE_NAME_MAX);
    stored[PROFILE_NAME_MAX] = '\0';
    return prefs_.putString(key, stored) > 0;
}

uint8_t Board::addPlayer(const char* name) {
    const uint8_t n = playerCount();
    if (n >= MAX_PLAYERS) return 0xFF;
    if (prefs_.putUChar("kids", static_cast<uint8_t>(n + 1)) == 0) return 0xFF;
    /* The first player is the administrator, whoever adds them. The runtime
     * adds one as a new console starts, but a storage that took nothing then
     * can take somebody later, and a console with players and nobody the
     * administrator would stay one for good. */
    if (n == 0 && adminProfileIndex() == GUEST_INDEX) setAdminProfileIndex(0);

    /* Truncation is the same PROFILE_NAME_MAX the String path applied via
     * substring(); doing it in a stack buffer just means no temporary. */
    char stored[PROFILE_NAME_MAX + 1];
    if (name == nullptr || name[0] == '\0') {
        snprintf(stored, sizeof(stored), "Player %u", static_cast<unsigned>(n + 1));
    } else {
        snprintf(stored, sizeof(stored), "%s", name);
    }
    char key[10];
    snprintf(key, sizeof(key), "pname%u", n);
    prefs_.putString(key, stored);
    return n;
}

bool Board::removePlayer(uint8_t index) {
    const uint8_t n = playerCount();
    if (index >= n) return false;

    const uint8_t oldActive = activeProfile();
    const uint8_t oldAdmin = adminProfileIndex();

    /* Their own keys first, which says whether the storage takes a change at
     * all. Where it does not -- a full card, on Linux and Android -- nobody
     * may move up: the files would go and the keys stay, and one player's
     * records end up in another's slot. */
    if (!clearProfileSlot(index)) return false;
    ++playersEpoch_;
    for (uint8_t i = index; i + 1 < n; ++i) {
        moveProfileSlot(static_cast<uint8_t>(i + 1), i);
    }
    clearProfileSlot(static_cast<uint8_t>(n - 1));
    prefs_.putUChar("kids", static_cast<uint8_t>(n - 1));

    visibilityCached_ = false;

    lookProfile_ = 0xFF;

    if (oldActive == index) {
        setActiveProfile(GUEST_INDEX);
    } else if (oldActive > index && oldActive < n) {
        setActiveProfile(static_cast<uint8_t>(oldActive - 1));
    } else if (oldActive != GUEST_INDEX && oldActive >= playerCount()) {
        setActiveProfile(GUEST_INDEX);
    }

    if (oldAdmin == index) {
        setAdminProfileIndex(GUEST_INDEX);
    } else if (oldAdmin > index && oldAdmin < n) {
        setAdminProfileIndex(static_cast<uint8_t>(oldAdmin - 1));
    }

    logStorageUsage("profile delete");
    return true;
}

Board::ThemeMode Board::themeMode() {
    if (!themeCached_) {
        cachedTheme_ = prefs_.getUChar("themeMode", static_cast<uint8_t>(ThemeMode::Dark));
        themeCached_ = true;
    }
    /* Clamp, do not map. This used to answer "Light if the byte says Light,
     * otherwise Dark", which quietly turned every other stored value into Dark
     * -- fine while there were two, and a silent downgrade of four themes the
     * moment there were six. A value outside the enum can still arrive from a
     * newer build's NVS, so it is bounded rather than trusted. */
    if (cachedTheme_ >= static_cast<uint8_t>(ThemeMode::Count)) {
        return ThemeMode::Dark;
    }
    return static_cast<ThemeMode>(cachedTheme_);
}

uint8_t Board::language() {
    if (!languageCached_) {
        cachedLanguage_ = prefs_.getUChar("language", 0);
        languageCached_ = true;
    }
    return cachedLanguage_;
}

void Board::setLanguage(uint8_t id) {
    prefs_.putUChar("language", id);
    cachedLanguage_ = id;
    languageCached_ = true;
}

uint8_t Board::setupStage() {
    if (!setupStageCached_) {
        cachedSetupStage_ = prefs_.getUChar("setupStage", 0);
        setupStageCached_ = true;
    }
    return cachedSetupStage_;
}

void Board::setSetupStage(uint8_t stage) {
    if (setupStage() == stage) return;
    prefs_.putUChar("setupStage", stage);
    cachedSetupStage_ = stage;
}

void Board::setThemeMode(ThemeMode mode) {
    prefs_.putUChar("themeMode", static_cast<uint8_t>(mode));
    cachedTheme_ = static_cast<uint8_t>(mode);
    themeCached_ = true;
}

uint16_t Board::screenSaverSeconds() {
    if (!idleCached_) {
        const uint16_t stored = prefs_.getUShort("idleSecs", 300);
        cachedIdleSecs_ = stored < 15 ? 15 : stored;
        idleCached_ = true;
    }
    return cachedIdleSecs_;
}

void Board::setScreenSaverSeconds(uint16_t seconds) {
    const uint16_t clamped = seconds < 15 ? 15 : seconds;
    prefs_.putUShort("idleSecs", clamped);
    cachedIdleSecs_ = clamped;
    idleCached_ = true;
}

Board::IdleAction Board::idleAction() {
    if (!idleActionCached_) {
        cachedIdleAction_ = prefs_.getUChar("idleAct",
                                static_cast<uint8_t>(IdleAction::SaverThenSleep));
        if (cachedIdleAction_ > static_cast<uint8_t>(IdleAction::SaverOnly)) {
            cachedIdleAction_ = static_cast<uint8_t>(IdleAction::SaverThenSleep);
        }
        idleActionCached_ = true;
    }
    return static_cast<IdleAction>(cachedIdleAction_);
}

void Board::setIdleAction(IdleAction action) {
    prefs_.putUChar("idleAct", static_cast<uint8_t>(action));
    cachedIdleAction_ = static_cast<uint8_t>(action);
    idleActionCached_ = true;
}

uint16_t Board::sleepSeconds() {
    if (!sleepSecsCached_) {
        const uint16_t stored = prefs_.getUShort("sleepSecs", 60);
        cachedSleepSecs_ = stored < 5 ? 5 : stored;
        sleepSecsCached_ = true;
    }
    return cachedSleepSecs_;
}

void Board::setSleepSeconds(uint16_t seconds) {
    const uint16_t clamped = seconds < 5 ? 5 : seconds;
    prefs_.putUShort("sleepSecs", clamped);
    cachedSleepSecs_ = clamped;
    sleepSecsCached_ = true;
}

/* Mirrored in RAM: the loop asks on every touch that reaches a sleeping or
 * screen-saving device, and Preferences is flash-backed. Defaults to on --
 * the guard is the point of the feature, and an owner who wants the old
 * single-touch behaviour can say so in Settings. */
/* THE DEVICE'S OWN NAME FOR ITSELF. Generated once, on first boot, and kept
 * in NVS for the life of the installation.
 *
 * WHY THIS EXISTS. Identification used to mean the MAC, and the MAC is burned
 * into eFuse -- it cannot be changed, so publishing one publishes a permanent
 * identifier for a specific piece of hardware in somebody's home, and no
 * later commit can undo it. That happened here: tools/board_registry.json
 * mapped six boards' MACs to the firmware each was running, and it reached a
 * public repository and two releases before anybody noticed. This id is the
 * replacement, and it is better in every direction -- the firmware owns it, it
 * means nothing off this device, and a factory reset issues a new one.
 *
 * HOW IT IS BUILT, AND WHY EACH INGREDIENT IS THERE.
 *
 *   the MAC          the only globally unique input available, and what makes
 *                    a collision between two devices impossible rather than
 *                    merely unlikely
 *   the wall clock   distinguishes successive ids on the SAME board, which a
 *                    MAC alone cannot -- after a factory reset the new id has
 *                    to differ from the old one. Weak at first boot, before
 *                    NTP, which is precisely why it is not relied on alone
 *   64 bits of RNG   esp_random() draws on the hardware entropy source. This
 *                    is the ingredient that makes the digest un-guessable: an
 *                    attacker who knew the MAC and the minute could otherwise
 *                    search the whole input space
 *   time since boot  microseconds, free, and different on every unit
 *
 * They go through SHA-256 and only the first four bytes of the digest are
 * kept. THE HASH IS THE POINT, not a formality: it is one-way, so the id
 * cannot be turned back into the MAC that helped make it. Truncating to 32
 * bits is safe against reversal for the same reason -- the 64 random bits are
 * not in the attacker's hands -- and 32 bits is ample for telling apart the
 * handful of boards on one desk, which is the entire job.
 *
 * The id is NOT a secret and does not need to be: it identifies a board to its
 * owner, not a person to anybody. It is also NOT a hardware fact -- it does
 * not survive a merged-image install, which paves the NVS region, and a board
 * with no firmware has none at all. Those two cases are why esptool still
 * reads a MAC when a board cannot introduce itself, LOCALLY, on the machine
 * holding the hardware, and never into a file this repository tracks. */
const char* Board::deviceId() {
    if (cachedDeviceId_[0] != 0) {
        return cachedDeviceId_;
    }

    /* An id already issued is never regenerated -- it is how the owner's own
     * notes refer to this board. */
    if (prefs_.getString("devId", cachedDeviceId_, sizeof(cachedDeviceId_)) > 0
        && cachedDeviceId_[0] != 0) {
        return cachedDeviceId_;
    }

    struct {
        uint8_t  mac[6];
        uint64_t wallClock;
        uint32_t random[2];
        uint64_t sinceBoot;
    } seed{};

    esp_read_mac(seed.mac, ESP_MAC_WIFI_STA);
    seed.wallClock = (uint64_t)time(nullptr);
    seed.random[0] = esp_random();
    seed.random[1] = esp_random();
    seed.sinceBoot = (uint64_t)esp_timer_get_time();

    uint8_t digest[32] = {0};
    mbedtls_sha256((const unsigned char*)&seed, sizeof(seed), digest, 0);

    snprintf(cachedDeviceId_, sizeof(cachedDeviceId_), "%s-%02X%02X%02X%02X",
             BOARD.idTag, digest[0], digest[1], digest[2], digest[3]);
    prefs_.putString("devId", cachedDeviceId_);
    Serial.printf("[boot] issued a new device id: %s\n", cachedDeviceId_);
    return cachedDeviceId_;
}

bool Board::wakeLockEnabled() {
    if (!wakeLockCached_) {
        cachedWakeLock_ = prefs_.getBool("wakeLock", true);
        wakeLockCached_ = true;
    }
    return cachedWakeLock_;
}

uint8_t Board::saverStyle() {
    if (!saverStyleCached_) {
        cachedSaverStyle_ = prefs_.getUChar("saverStyle", 0);
        saverStyleCached_ = true;
    }
    return cachedSaverStyle_;
}

void Board::setSaverStyle(uint8_t style) {
    prefs_.putUChar("saverStyle", style);
    cachedSaverStyle_ = style;
    saverStyleCached_ = true;
}

namespace {
void lookKey(char* out, size_t cap, uint8_t profileIndex) {
    snprintf(out, cap, "p%u_look", static_cast<unsigned>(profileIndex));
}
}

PlayerLook::Look Board::playerLook(uint8_t profileIndex) {
    if (!PlayerLook::hasOwn(profileIndex, GUEST_INDEX, adminProfileIndex()) ||
        profileIndex >= playerCount()) {
        return PlayerLook::Look{};
    }
    char key[12];
    lookKey(key, sizeof(key), profileIndex);
    /* isKey() first: a missing key is the usual case and getUShort() logs
     * NOT_FOUND for it. */
    if (!prefs_.isKey(key)) return PlayerLook::Look{};
    return PlayerLook::unpack(prefs_.getUShort(key, 0));
}

uint16_t Board::playerCardId(uint8_t profileIndex) {
    if (profileIndex == GUEST_INDEX || profileIndex >= playerCount()) return 0;
    char key[12];
    snprintf(key, sizeof(key), "p%u_cid", static_cast<unsigned>(profileIndex));
    if (prefs_.isKey(key)) {
        const uint16_t kept = prefs_.getUShort(key, 0);
        if (kept != 0) return kept;
    }
    uint16_t drawn = 0;
    for (uint8_t tries = 0; tries < 16 && drawn == 0; ++tries) {
        drawn = static_cast<uint16_t>(esp_random());
        for (uint8_t other = 0; other < playerCount() && drawn != 0; ++other) {
            char otherKey[12];
            snprintf(otherKey, sizeof(otherKey), "p%u_cid", static_cast<unsigned>(other));
            if (other != profileIndex && prefs_.isKey(otherKey) && prefs_.getUShort(otherKey, 0) == drawn) {
                drawn = 0;
            }
        }
    }
    if (drawn == 0) drawn = static_cast<uint16_t>(0x8000u | (profileIndex + 1u));
    /* One that is not kept would be another each time it is asked for, and the
     * card would fill with saves nobody finds again. */
    return prefs_.putUShort(key, drawn) == sizeof(drawn) ? drawn : 0;
}

bool Board::setPlayerLook(uint8_t profileIndex, PlayerLook::Look look) {
    if (!PlayerLook::hasOwn(profileIndex, GUEST_INDEX, adminProfileIndex()) ||
        profileIndex >= playerCount()) {
        return false;
    }
    char key[12];
    lookKey(key, sizeof(key), profileIndex);
    const uint16_t v = PlayerLook::pack(look);
    if (v == 0) {
        if (prefs_.isKey(key)) prefs_.remove(key);   // nothing given: no entry
    } else {
        prefs_.putUShort(key, v);
    }
    if (profileIndex == lookProfile_) look_ = look;
    return true;
}

PlayerLook::Look Board::activeLook() {
    const uint8_t active = activeProfile();
    if (lookProfile_ != active) {
        look_ = playerLook(active);
        lookProfile_ = active;
    }
    return look_;
}

Board::ThemeMode Board::activeThemeMode() {
    const uint8_t console = static_cast<uint8_t>(themeMode());
    return static_cast<ThemeMode>(PlayerLook::effective(
        activeLook().theme, console, static_cast<uint8_t>(ThemeMode::Count)));
}

uint8_t Board::activeSaverStyle() {
    const uint8_t own = activeLook().saver;
    return own != PlayerLook::NONE ? own : saverStyle();
}

void Board::setWakeLockEnabled(bool enabled) {
    prefs_.putBool("wakeLock", enabled);
    cachedWakeLock_ = enabled;
    wakeLockCached_ = true;
}

bool Board::lettersShown() {
    if (!lettersCached_) {
        cachedLetters_ = prefs_.getBool("letters", true);
        lettersCached_ = true;
    }
    return cachedLetters_;
}

void Board::setLettersShown(bool shown) {
    prefs_.putBool("letters", shown);
    cachedLetters_ = shown;
    lettersCached_ = true;
}

bool Board::unplayableShown() {
    if (!unplayableCached_) {
        cachedUnplayable_ = prefs_.getBool("unplayable", true);
        unplayableCached_ = true;
    }
    return cachedUnplayable_;
}

void Board::setUnplayableShown(bool shown) {
    prefs_.putBool("unplayable", shown);
    cachedUnplayable_ = shown;
    unplayableCached_ = true;
}

bool Board::deepSleepEnabled() {
    if (!deepSleepCached_) {
        cachedDeepSleep_ = prefs_.getBool("deepSleep", false);
        deepSleepCached_ = true;
    }
    return cachedDeepSleep_;
}

void Board::setDeepSleepEnabled(bool enabled) {
    prefs_.putBool("deepSleep", enabled);
    cachedDeepSleep_ = enabled;
    deepSleepCached_ = true;
}

bool Board::gameVisible(GameVisibility::Key game, bool fallback) {
    if (isGuest()) return true;
    return gameVisibleFor(game, activeProfile(), fallback);
}

void Board::setGameVisible(GameVisibility::Key game, bool visible) {
    if (isGuest()) return;
    setGameVisibleFor(game, activeProfile(), visible);
}

void Board::visibilityKey(char* out, size_t cap, uint8_t profileIndex) {
    snprintf(out, cap, "p%u_gvis", profileIndex);
}

void Board::loadVisibility(uint8_t profileIndex) {
    char key[16];
    visibilityKey(key, sizeof(key), profileIndex);
    uint8_t blob[GameVisibility::BLOB_BYTES] = {};
    size_t len = 0;
    if (prefs_.isKey(key)) {
        len = prefs_.getBytesLength(key);
        if (len > sizeof(blob)) len = sizeof(blob);
        prefs_.getBytes(key, blob, len);
    }
    visibility_.load(blob, len);
    visibilityProfile_ = profileIndex;
    visibilityCached_ = true;
}

bool Board::gameVisibleFor(GameVisibility::Key game, uint8_t profileIndex, bool fallback) {
    if (profileIndex == GUEST_INDEX) return true;
    if (!visibilityCached_ || visibilityProfile_ != profileIndex) {
        loadVisibility(profileIndex);
    }
    return visibility_.shown(game.value, fallback);
}

bool Board::setGameVisibleFor(GameVisibility::Key game, uint8_t profileIndex, bool visible) {
    if (profileIndex == GUEST_INDEX) return false;
    if (!visibilityCached_ || visibilityProfile_ != profileIndex) {
        loadVisibility(profileIndex);
    }
    if (!visibility_.set(game.value, visible)) {
        Serial.printf("[storage] p%u visibility table full, game %u not stored\n",
                      profileIndex, game.value);
        return false;
    }
    return storeVisibility(profileIndex, visibility_);
}

GameVisibility::Table Board::visibilityOf(uint8_t profileIndex) {
    if (profileIndex == GUEST_INDEX) return GameVisibility::Table{};
    if (!visibilityCached_ || visibilityProfile_ != profileIndex) {
        loadVisibility(profileIndex);
    }
    return visibility_;
}

bool Board::storeVisibility(uint8_t profileIndex, const GameVisibility::Table& table) {
    if (profileIndex == GUEST_INDEX) return false;
    ++visibilityEpoch_;
    if (&table != &visibility_) visibility_ = table;
    visibilityProfile_ = profileIndex;
    visibilityCached_ = true;
    char key[16];
    visibilityKey(key, sizeof(key), profileIndex);
    uint8_t blob[GameVisibility::BLOB_BYTES];
    visibility_.store(blob);
    if (prefs_.putBytes(key, blob, sizeof(blob)) == sizeof(blob)) return true;
    /* What is stored is still the list from before, so it is read again. The
     * one here would hide a tick that was not cleared from the card games'
     * approvals (CardGrant::settleShelf()), until the next start found it. */
    visibilityCached_ = false;
    Serial.printf("[storage] p%u games list not stored\n", profileIndex);
    return false;
}
