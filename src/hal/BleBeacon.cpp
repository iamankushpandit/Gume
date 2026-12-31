// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BleBeacon.h"
#include "BleBeaconInternal.h"
#include "BleScanner.h"
#include "RadioRest.h"
#include "Watchdog.h"
#include "ui/Lang.h"

#include <NimBLEDevice.h>
#include <esp_mac.h>
#include <string>

namespace BleBeacon {
namespace {

Advertisement adv_;
bool built_ = false;
bool enabled_ = false;
bool active_ = false;
/* The last attempt to go on air failed: no controller (an Android app is
 * refused the raw HCI socket), or one that would not start. Cleared by a
 * success and by a deliberate stop, so it never outlives the attempt. */
bool failed_ = false;
uint32_t pokeStartedMs_ = 0;    // when the live poke went on air
/* Where giving Bluetooth back has got to, and a start that waits for the rest
 * after it. See stopRadio(). */
RadioRest rest_;
bool startDue_ = false;

/* NimBLE takes the interval in 0.625ms units. */
uint16_t intervalUnits(uint16_t ms) {
    const uint32_t units = (static_cast<uint32_t>(ms) * 1000UL) / 625UL;
    return static_cast<uint16_t>(constrain(units, 32UL, 16384UL));
}

void startRadio() {
    if (active_) {
        return;
    }
    /* Switched off and on again within the rest: tickRadio() starts it. */
    startDue_ = !rest_.mayStart(millis());
    if (startDue_) {
        return;
    }
    rest_.started();
    /* Bringing the controller up blocks for a couple of hundred milliseconds,
     * which from the loop task looks exactly like a hang. */
    Watchdog::Pause guard;

    if (!NimBLEDevice::getInitialized()) {
        NimBLEDevice::init(adv_.deviceName);
    }
    NimBLEDevice::setPower(static_cast<esp_power_level_t>(ESP_PWR_LVL_P3));

    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    NimBLEAdvertisementData data;
    /* Raw bytes, not the helper setters: the controller must receive exactly
     * the buffer System Info will display, byte for byte. */
    data.addData(std::string(reinterpret_cast<const char*>(adv_.payload), adv_.payloadLen));
    advertising->setAdvertisementData(data);
    advertising->setScanResponse(false);
    advertising->setAdvertisementType(adv_.connectable ? BLE_GAP_CONN_MODE_UND
                                                       : BLE_GAP_CONN_MODE_NON);
    const uint16_t units = intervalUnits(adv_.advIntervalMs);
    advertising->setMinInterval(units);
    advertising->setMaxInterval(units);

    active_ = advertising->start();
    failed_ = !active_;
    Serial.printf("[ble] advertising %s as %s (%u byte payload)\n",
                  active_ ? "started" : "FAILED", adv_.deviceName, adv_.payloadLen);
}

/* Take the beacon off the air at once, and give Bluetooth back after a rest.
 *
 * Those are two steps, and making them one crashed the device: measured on
 * hardware, advertising->stop() followed at once by NimBLEDevice::deinit(true)
 * panics now and then with
 *
 *     Guru Meditation Error: Core 0 panic'ed (InstrFetchProhibited)
 *     PC : 0x00000000
 *
 * a call through a null pointer. For a long time this waited for Wi-Fi to go
 * down before it gave anything back, taking Wi-Fi for the cause, so a console
 * on a network kept about 33 KB for a radio that was switched off until it was
 * restarted. Wi-Fi is not the cause: what was missing is a rest between the
 * steps. With RadioRest::REST_MS after going quiet and as much after giving
 * back, 200 of 200 rounds held beside a joined network, and 200 of 200 beside
 * an idle one.
 *
 * Off the air is unconditional and immediate, because that is the half the
 * privacy promise rests on: when the setting says the radio is quiet, nothing
 * is on the air. The rest is waited out in tickRadio(), a frame at a time. */
void stopRadio() {
    failed_ = false;
    startDue_ = false;
    active_ = false;
    if (!NimBLEDevice::getInitialized()) {
        return;
    }
    Watchdog::Pause guard;
    NimBLEDevice::getAdvertising()->stop();
    rest_.quiet(millis());
    Serial.println("[ble] advertising stopped");
}

/* Push a rebuilt payload to a controller that is already advertising. NimBLE
 * will not swap the data underneath a running advertisement, so this is a
 * stop/start. It is cheap but not free, which is why setActivity() only calls
 * it when the bytes actually changed. */
void restartRadio() {
    if (!active_) {
        return;
    }
    Watchdog::Pause guard;
    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->stop();
    NimBLEAdvertisementData data;
    data.addData(std::string(reinterpret_cast<const char*>(adv_.payload), adv_.payloadLen));
    advertising->setAdvertisementData(data);
    active_ = advertising->start();
}

}   // namespace

void begin(bool startEnabled) {
    if (!built_) {
        deriveIdentity(adv_);
        buildPayload(adv_);
        built_ = true;
    }
    enabled_ = startEnabled;
    if (enabled_) {
        startRadio();
    }
}

void setEnabled(bool on) {
    if (!built_) {
        begin(on);
        return;
    }
    if (on == enabled_) {
        return;
    }
    enabled_ = on;
    if (on) {
        startRadio();
    } else {
        stopRadio();
    }
}

/* The rest of what stopRadio() and startRadio() began, once a frame from the
 * runtime; the common case is two tests and a return. Nearby's scan is over
 * before this gives anything back: NearbyPlay::tick() ends it in the frame
 * after the switch, and one still running is waited for. */
void tickRadio() {
    if (startDue_) {
        startRadio();
        return;
    }
    if (!rest_.mayGiveBack(millis()) || BleScan::scanning()) {
        return;
    }
    Watchdog::Pause guard;
    /* Everything, or "off" would hold the memory the games would rather have. */
    NimBLEDevice::deinit(true);
    rest_.givenBack(millis());
    Serial.println("[ble] Bluetooth given back");
}

void setActivity(bool share, uint8_t gameIndex, uint32_t bestScore) {
    if (!built_) {
        deriveIdentity(adv_);
        built_ = true;
    }
    /* Normalise before comparing, so "stop sharing" collapses to one state
     * rather than leaving whatever game was last open sitting in the struct
     * where a reader could mistake it for something still on air. */
    const uint8_t game = share ? gameIndex : GAME_NONE;
    const uint32_t score = share ? bestScore : 0;
    if (adv_.sharesActivity == share && adv_.gameIndex == game && adv_.bestScore == score) {
        return;
    }
    adv_.sharesActivity = share;
    adv_.gameIndex = game;
    adv_.bestScore = score;
    buildPayload(adv_);
    restartRadio();
}

/* Invite one peer to a two-player game.
 *
 * Deliberately the poke's machinery with a different flag, because it is the
 * same problem: an event aimed at one peer, on a medium with no delivery
 * guarantee, that must be acted on once however many times it is heard. The
 * session id doubles as the nonce -- one number, and the thing that ties the
 * invitation to every move that follows it.
 *
 * The same two honest limits apply as to a poke, and for the same reasons.
 * It is a BROADCAST: everyone in range hears who was invited, and only the
 * named device acts. And it displaces the score while it is on air, because a
 * 31-byte payload has no spare bytes. */
bool invitePeer(const char* targetDeviceId, uint8_t session,
                uint8_t gameIndex) {
    uint8_t target[2];
    if (!parseDeviceId(targetDeviceId, target)) {
        return false;
    }
    if (!enabled_ || !active_ || !adv_.sharesActivity) {
        return false;
    }
    /* An invitation and a poke share one four-byte hole, so they cannot both
     * be on air. The invitation wins: it is the one the other person is
     * waiting for. */
    adv_.hasTurn = false;
    adv_.poking = false;
    adv_.findMe = false;
    adv_.inviting = true;
    adv_.pokeTarget[0] = target[0];
    adv_.pokeTarget[1] = target[1];
    /* Seven bits pass through: the caller's session id plus whatever else it
     * needs both consoles to agree before the first move -- NearbyPlay puts
     * the who-moves-first bit here. This layer does not interpret any of it. */
    adv_.pokeNonce = static_cast<uint8_t>(session & 0x7F);
    /* The invitation SAYS which game it is for rather than inheriting whatever
     * the activity block happened to be advertising. Those are two different
     * facts and they were conflated once already: a game with no score
     * advertised GAME_NONE, so an invitation to play chess arrived as an
     * invitation to play nothing, and the banner on the other console could
     * only say "wants to play". Stating it here means an invitation is
     * self-describing however the sharing state is set. */
    adv_.gameIndex = gameIndex;
    pokeStartedMs_ = millis();
    buildPayload(adv_);
    restartRadio();
    Serial.printf("[ble] game invite to %s, session %u\n",
                  targetDeviceId, static_cast<unsigned>(session & 0x3F));
    return true;
}

/* Advertise our latest move, and keep advertising it.
 *
 * A poke is an event and stops after a few seconds. A move is a STATE and must
 * not: the opponent may be anywhere in its scan cycle, may have missed the
 * last three windows, or may have just come back into range. Leaving the move
 * on air until it is replaced is what makes the protocol reliable without an
 * acknowledgement channel -- the ack rides the opponent's own advertisement.
 *
 * Idempotent on purpose. Re-setting the same move does not touch the radio;
 * restarting an advertisement costs a stop and a start, and this is called
 * every frame by a screen that has no idea whether anything changed. */
void setTurn(uint8_t session, uint8_t ply, uint8_t from, uint8_t to,
                  uint8_t ack) {
    const uint8_t s6 = static_cast<uint8_t>(session & 0x3F);
    const uint8_t p7 = static_cast<uint8_t>(ply & 0x7F);
    const uint8_t f6 = static_cast<uint8_t>(from & 0x3F);
    const uint8_t t6 = static_cast<uint8_t>(to & 0x3F);
    const uint8_t a7 = static_cast<uint8_t>(ack & 0x7F);

    if (adv_.hasTurn && adv_.turnSession == s6 && adv_.turnPly == p7 &&
        adv_.turnFrom == f6 && adv_.turnTo == t6 && adv_.turnAck == a7) {
        return;
    }
    if (!built_) {
        deriveIdentity(adv_);
        built_ = true;
    }
    adv_.hasTurn = true;
    adv_.poking = false;
    adv_.findMe = false;
    adv_.inviting = false;
    adv_.turnSession = s6;
    adv_.turnPly = p7;
    adv_.turnFrom = f6;
    adv_.turnTo = t6;
    adv_.turnAck = a7;
    buildPayload(adv_);
    restartRadio();
}

void clearInvite() {
    if (!adv_.inviting) {
        return;
    }
    adv_.inviting = false;
    adv_.pokeTarget[0] = 0;
    adv_.pokeTarget[1] = 0;
    buildPayload(adv_);
    restartRadio();
}

void clearTurn() {
    if (!adv_.hasTurn) {
        return;
    }
    adv_.hasTurn = false;
    buildPayload(adv_);
    restartRadio();
}

bool poke(const char* targetDeviceId, bool findMe) {
    if (!active_) {
        /* Nothing is on air, so nothing would carry it. Refusing beats
         * arming a poke that expires unheard six seconds later. */
        return false;
    }
    uint8_t target[2];
    if (!parseDeviceId(targetDeviceId, target)) {
        return false;
    }
    adv_.poking = true;
    /* A poke and an invitation share the target and the nonce, so a poke
     * takes an invitation's place: left flagged, the invitation would go on
     * naming the poke's target and a session number that is now a nonce. */
    adv_.inviting = false;
    adv_.findMe = findMe;
    adv_.pokeTarget[0] = target[0];
    adv_.pokeTarget[1] = target[1];
    /* Wraps at 256 and that is fine: the receiver only asks whether this nonce
     * differs from the last one it acted on for this peer, and 256 pokes from
     * one device inside one sighting's lifetime is not a thing that happens. */
    ++adv_.pokeNonce;
    pokeStartedMs_ = millis();
    buildPayload(adv_);
    restartRadio();
    Serial.printf("[ble] %s %s (nonce %u)\n", findMe ? "finding" : "poking",
                  targetDeviceId, static_cast<unsigned>(adv_.pokeNonce));
    return true;
}

/* Expires a poke. A poke is an event, and an advertisement left up for ever
 * would turn it into a state somebody is stuck in.
 *
 * An invitation shares the poke's wire block but is NOT expired here, and it
 * used to be. It is a question somebody is waiting on: the console that asked
 * sits in its lobby until it is answered, so an invitation that left the air
 * after six seconds left that console waiting for an answer nobody could give
 * any more -- and the other player's tap, a moment late, became a second
 * invitation crossing the first. It stands until it is answered (the first
 * turn replaces it, see setTurn), withdrawn (clearInvite) or replaced. */
void clearExpiredPoke() {
    if (!adv_.poking) {
        return;
    }
    if (millis() - pokeStartedMs_ < POKE_ADVERTISE_MS) {
        return;
    }
    adv_.poking = false;
    adv_.findMe = false;
    adv_.pokeTarget[0] = 0;
    adv_.pokeTarget[1] = 0;
    /* The nonce is deliberately NOT reset: it has to keep increasing across
     * pokes or the next one to the same peer would look like a repeat of this
     * one and be ignored. */
    buildPayload(adv_);
    restartRadio();
}

bool poking() { return adv_.poking; }

bool enabled() { return enabled_; }
bool active() { return active_; }
bool unavailable() { return failed_; }
const Advertisement& configured() { return adv_; }
const Advertisement* broadcasting() { return active_ ? &adv_ : nullptr; }

String address() {
    if (!NimBLEDevice::getInitialized()) {
        return String();
    }
    return String(NimBLEDevice::getAddress().toString().c_str());
}

const char* modeText() {
    return adv_.connectable ? Lang::key("BLE Connectable") : Lang::key("BLE Advertise Only");
}

String toHex(const uint8_t* data, uint8_t len) {
    String out;
    out.reserve(static_cast<unsigned>(len) * 3);
    char buf[4];
    for (uint8_t i = 0; i < len; ++i) {
        snprintf(buf, sizeof(buf), "%02X", data[i]);
        if (i > 0) out += ' ';
        out += buf;
    }
    return out;
}

}   // namespace BleBeacon
