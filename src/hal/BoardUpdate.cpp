// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Board.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "AppVersion.h"
#include "FirmwareVersion.h"
#include "UpdateChannel.h"
#include "UpdateGate.h"
#include "Watchdog.h"

/* Update availability -- the notice, not an update. The whole rationale, and
 * the rules about what may and may not be read out of the response, are in
 * include/UpdateChannel.h. Read that before changing anything here. */

namespace {

/* NVS keys. Fifteen characters is the hard cap, and these are global settings
 * rather than profile-scoped: which firmware the board is running is a fact
 * about the board, and every player should be told the same thing. */
constexpr const char* KEY_ENABLED = "updChk";
constexpr const char* KEY_LATEST = "updLatest";
constexpr const char* KEY_CHECKED = "updChkAt";
constexpr const char* KEY_NOTIFIED = "updNotAt";
constexpr const char* KEY_NOTIFIED_VER = "updNotVer";

/* Once a day, and a failed try waits half an hour: hal/UpdateGate.h, with
 * the rest of when the check may run. */
using UpdateGate::CHECK_INTERVAL_S;

/* The manifest is a few hundred bytes and is read into this in one go. A fixed
 * buffer rather than http.getString(): this runs on the loop task, and the
 * memory rule in CLAUDE.md is about heap churn, not about how often the code
 * happens to run. A manifest larger than this is malformed. */
constexpr size_t MANIFEST_CAP = 768;

/* Pull the leading integer off `s`, leaving `s` on the first character that is
 * not a digit. Returns 0 for an empty or non-numeric field, which is the right
 * answer for a malformed version: it sorts oldest, so it cannot raise a
 * notice. */
uint32_t takeNumber(const char*& s) {
    uint32_t n = 0;
    while (*s >= '0' && *s <= '9') {
        n = n * 10 + static_cast<uint32_t>(*s - '0');
        ++s;
    }
    return n;
}

/* A released version and nothing else: "a.b.c", up to four digits each.
 *
 * This is what makes include/UpdateChannel.h's promise true. The manifest
 * arrives over a connection whose certificate is deliberately not checked,
 * so whoever runs the network a console has joined can write it, and the
 * value it carries is drawn on the panel: in About, and in a notice put in
 * front of whoever is holding the console. The promise is that such an
 * answer can be wrong about a number and can do nothing else. Until this
 * existed the value was any 23 characters -- "9.9 go to some.site" compared
 * newer than every release and was shown as written.
 *
 * No suffix is accepted, and that loses nothing: tools/gen_site.py never
 * writes a pre-release or a +device part into the manifest, because no
 * console may be told to install one. */
bool isReleaseVersion(const char* s) {
    if (s == nullptr) return false;
    for (int part = 0; part < 3; ++part) {
        uint8_t digits = 0;
        while (*s >= '0' && *s <= '9') {
            if (++digits > 4) return false;
            ++s;
        }
        if (digits == 0) return false;
        if (part < 2) {
            if (*s != '.') return false;
            ++s;
        }
    }
    return *s == '\0';
}

}   // namespace

/* Compare two version strings of the form "a.b.c" with an optional "-SUFFIX".
 *
 * Returns >0 when `a` is newer, <0 when `b` is newer, 0 when they are the same
 * release.
 *
 * The suffix is what makes this more than three integer comparisons, and
 * getting it backwards would be actively harmful. `dev` carries a -SNAPSHOT
 * between releases by design, so a board flashed from `dev` runs
 * 5.7.0-SNAPSHOT while the newest published release is 5.6.0. Those compare
 * the wrong way round unless a snapshot sorts BEFORE the release of the same
 * number and after the release below it. Get it wrong and the console spends
 * the whole development cycle telling its owner to downgrade. */
int Board::compareVersions(const char* a, const char* b) {
    if (a == nullptr) a = "";
    if (b == nullptr) b = "";

    const char* pa = a;
    const char* pb = b;
    for (int i = 0; i < 3; ++i) {
        const uint32_t na = takeNumber(pa);
        const uint32_t nb = takeNumber(pb);
        if (na != nb) return na < nb ? -1 : 1;
        if (*pa == '.') ++pa;
        if (*pb == '.') ++pb;
    }

    /* Same numbers. A pre-release of that number is older than the release. */
    const bool aPre = (strchr(a, '-') != nullptr);
    const bool bPre = (strchr(b, '-') != nullptr);
    if (aPre == bPre) return 0;
    return aPre ? -1 : 1;
}

void Board::loadUpdateState() {
    if (updateStateLoaded_) return;
    updateStateLoaded_ = true;
    updateCheckEnabled_ = prefs_.getBool(KEY_ENABLED, true);
    lastUpdateCheckEpoch_ =
        static_cast<time_t>(prefs_.getULong(KEY_CHECKED, 0UL));
    const size_t n = prefs_.getString(KEY_LATEST, latestVersion_,
                                      sizeof(latestVersion_));
    if (n == 0) latestVersion_[0] = '\0';
    if (prefs_.isKey(KEY_NOTIFIED_VER)) {
        prefs_.getString(KEY_NOTIFIED_VER, notifiedVersion_, sizeof(notifiedVersion_));
    }
    notifiedEpoch_ = static_cast<time_t>(prefs_.getULong(KEY_NOTIFIED, 0UL));
    /* A value stored by a build from before the manifest was checked is held
     * to the same rule as one that arrives today: anything that is not a
     * release version is forgotten rather than shown. */
    if (latestVersion_[0] != '\0' && !isReleaseVersion(latestVersion_)) {
        latestVersion_[0] = '\0';
        notifiedVersion_[0] = '\0';
        prefs_.remove(KEY_LATEST);
        prefs_.remove(KEY_NOTIFIED_VER);
    }
}

bool Board::updateCheckEnabled() {
    loadUpdateState();
    return updateCheckEnabled_;
}

void Board::setUpdateCheckEnabled(bool on) {
    loadUpdateState();
    if (updateCheckEnabled_ == on) return;
    updateCheckEnabled_ = on;                 // mirror and NVS together
    prefs_.putBool(KEY_ENABLED, on);
    if (!on) {
        /* Switching the check off drops what it had learned. Leaving a stale
         * "5.9.0 is available" on the About page after the owner has said stop
         * looking would be answering a question they withdrew. */
        latestVersion_[0] = '\0';
        lastUpdateCheckEpoch_ = 0;
        notifiedVersion_[0] = '\0';
        notifiedEpoch_ = 0;
        prefs_.remove(KEY_LATEST);
        prefs_.remove(KEY_CHECKED);
        prefs_.remove(KEY_NOTIFIED);
        prefs_.remove(KEY_NOTIFIED_VER);
    }
}

const char* Board::latestKnownVersion() {
    loadUpdateState();
    return latestVersion_;
}

time_t Board::lastUpdateCheckEpoch() {
    loadUpdateState();
    return lastUpdateCheckEpoch_;
}

bool Board::updateAvailable() {
    loadUpdateState();
    if (latestVersion_[0] == '\0') return false;
    /* BRAINO_VERSION, not FIRMWARE_VERSION: the device part after "+" says
     * which board this is, never which release is newer, and the manifest
     * carries the plain version (include/FirmwareVersion.h). */
    return compareVersions(latestVersion_, BRAINO_VERSION) > 0;
}

/* Read the manifest and pick this board's line out of it.
 *
 * Format, deliberately line-oriented rather than JSON -- the same reasoning
 * that makes the timezone lookup ask ip-api for /line/: no parser, no
 * allocation, and a malformed field costs a field rather than the document.
 *
 *     # comment
 *     * 5.7.0                 <- fallback: any board with no line of its own
 *     E32R32P 5.7.0           <- keyed by BOARD_NAME, exactly as compiled in
 *
 * A board's own line wins over the fallback wherever both are present, because
 * a board added in 5.4.0 has no 5.2.0 build and must not be told one exists.
 * The keys are BOARD_NAME rather than platformio's section ids so the firmware
 * compares against something it already knows about itself, instead of
 * carrying a second name for the same board. */
bool Board::fetchUpdateManifest() {
    if (WiFi.status() != WL_CONNECTED) return false;

    /* A TLS handshake needs one large block for mbedTLS's record buffers and
     * tens of kilobytes besides. Started without them it does not fail at
     * once: it waits out its timeouts, seconds of a frozen screen under the
     * Pause below, and then fails anyway, having taken the last of the heap
     * from whatever was running. A board without PSRAM gets there -- the
     * 4-inch board was measured at 8 KB free with Nearby and a game open. So
     * the heap is asked first (UpdateGate::heapCarries(), the figures and how
     * they were measured beside it), and when it cannot carry a handshake
     * nothing is sent: the request was never made, which is what the Traffic
     * tab records, and the next try is half an hour away like any other
     * failure. Asked here, in the call that would make the request, so that
     * nothing can come between the answer and the handshake. */
    const uint32_t freeHeap = ESP.getFreeHeap();
    const uint32_t largest = ESP.getMaxAllocHeap();
    if (!UpdateGate::heapCarries(freeHeap, largest)) {
        Serial.printf("[update] not checked: heap too low for TLS (free %lu, largest %lu)\n",
                      static_cast<unsigned long>(freeHeap), static_cast<unsigned long>(largest));
        recordTraffic(Traffic::make(Traffic::Flow::Update, Traffic::Host::UpdateManifest,
                                    Traffic::Result::NotSent, 0, 0));
        return false;
    }

    const Watchdog::Pause wdtPause;

    WiFiClientSecure client;
    /* Deliberately unverified. The response cannot choose a destination, cannot
     * start an install and cannot write anything -- its entire authority is
     * over one version string that gets displayed. Pinning a CA root here would
     * buy nothing against that threat model, and would silently brick the check
     * on every device in the field the day the root rotates, years from now.
     * See include/UpdateChannel.h. */
    client.setInsecure();
    /* WiFiClientSecure waits 120 s for a handshake unless told otherwise,
     * and that wait, under the Pause above, was the screen held for two
     * minutes. A good network does it in under a second. */
    client.setHandshakeTimeout(UpdateGate::HANDSHAKE_TIMEOUT_S);

    HTTPClient http;
    http.setTimeout(6000);
    http.setConnectTimeout(6000);
    /* Follow the redirect Pages issues; the destination is still the
     * compiled-in host. */
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    /* What came back, for the Traffic tab: the version it named, never the
     * manifest itself. */
    const auto note = [this](Traffic::Result result, int code, size_t bytes) {
        recordTraffic(Traffic::make(Traffic::Flow::Update, Traffic::Host::UpdateManifest, result,
                                    static_cast<int16_t>(code),
                                    static_cast<uint16_t>(bytes > 0xFFFF ? 0xFFFF : bytes)));
    };

    if (!http.begin(client, BRAINO_UPDATE_MANIFEST_URL)) {
        logNetworkActivity("HTTP update begin fail");
        note(Traffic::Result::NotSent, 0, 0);
        return false;
    }
    logNetworkActivity("HTTP update GET");

    const int code = http.GET();
    if (code != 200) {
        Serial.printf("[update] manifest fetch failed, http %d\n", code);
        logNetworkActivity("HTTP update %d", code);
        note(Traffic::Result::HttpStatus, code, 0);
        http.end();
        return false;
    }

    static char body[MANIFEST_CAP];
    size_t used = 0;
    {
        /* One read with one deadline for the whole body, and no delay() in
         * it -- a delay() on a path the loop task reaches is exactly what
         * tools/check_frame_rules.py refuses, correctly. The whole fetch is
         * still seconds long and still sits inside the Watchdog::Pause above.
         *
         * This was Stream::readBytes() behind stream->setTimeout(4000), and
         * neither did what it looked like: that setTimeout() counts SECONDS
         * and sets the socket's options, and readBytes() waits up to a
         * second for each byte with no limit on the total. See
         * readHttpBody() in BoardNetwork.cpp. */
        const int declared = http.getSize();
        size_t want = sizeof(body) - 1;
        if (declared > 0 && static_cast<size_t>(declared) < want) {
            want = static_cast<size_t>(declared);
        }
        used = readHttpBody(http.getStreamPtr(), body, want, 4000);
    }
    body[used] = '\0';
    http.end();

    if (used == 0) {
        logNetworkActivity("HTTP update empty");
        note(Traffic::Result::BadReply, code, 0);
        return false;
    }

    char fallback[VERSION_STR_CAP] = {0};
    char mine[VERSION_STR_CAP] = {0};

    char* line = body;
    while (line != nullptr && *line != '\0') {
        char* next = strpbrk(line, "\r\n");
        if (next != nullptr) {
            *next = '\0';
            ++next;
            while (*next == '\r' || *next == '\n') ++next;
        }

        while (*line == ' ' || *line == '\t') ++line;
        if (*line != '\0' && *line != '#') {
            char* sep = line;
            while (*sep != '\0' && *sep != ' ' && *sep != '\t') ++sep;
            if (*sep != '\0') {
                *sep = '\0';
                char* value = sep + 1;
                while (*value == ' ' || *value == '\t') ++value;
                /* Trim trailing blanks, so a manifest edited by hand cannot
                 * produce a version string with a space on the end that then
                 * fails to compare equal to itself. */
                size_t vlen = strlen(value);
                while (vlen > 0 && (value[vlen - 1] == ' ' ||
                                    value[vlen - 1] == '\t')) {
                    value[--vlen] = '\0';
                }
                /* Only a release version is taken; a line carrying anything
                 * else is a line this manifest does not have. */
                if (vlen > 0 && vlen < VERSION_STR_CAP && isReleaseVersion(value)) {
                    if (strcmp(line, "*") == 0) {
                        strncpy(fallback, value, sizeof(fallback) - 1);
                    } else if (strcmp(line, BOARD_NAME) == 0) {
                        strncpy(mine, value, sizeof(mine) - 1);
                    }
                }
            }
        }
        line = next;
    }

#if GUME_EXPERIMENTAL
    /* An experimental image (custom_env_kind = experimental, which
     * tools/envs.py checks against this flag) is never in a release, so the
     * `*` fallback -- the newest release -- is nothing that can be installed
     * on it. It takes only an entry naming its own board, which the manifest
     * does not carry while the board is experimental: "nothing to report". */
    (void)fallback;
    const char* picked = mine;
#else
    const char* picked = (mine[0] != '\0') ? mine : fallback;
#endif
    if (picked[0] == '\0') {
        Serial.println("[update] manifest had no entry for this board");
        logNetworkActivity("HTTP update no entry");
        note(Traffic::Result::BadReply, code, used);
        return false;
    }

    if (strcmp(picked, latestVersion_) != 0) {
        strncpy(latestVersion_, picked, sizeof(latestVersion_) - 1);
        latestVersion_[sizeof(latestVersion_) - 1] = '\0';
        prefs_.putString(KEY_LATEST, latestVersion_);
    }
    lastUpdateCheckEpoch_ = time(nullptr);
    prefs_.putULong(KEY_CHECKED,
                    static_cast<uint32_t>(lastUpdateCheckEpoch_));

    Serial.printf("[update] latest for %s is %s (running %s)%s\n",
                  BOARD_NAME, latestVersion_, FIRMWARE_VERSION,
                  updateAvailable() ? " -- newer available" : "");
    logNetworkActivity("HTTP update ok %s", latestVersion_);
    {
        /* isReleaseVersion() has already said a.b.c in digits. */
        unsigned long part[3] = {0, 0, 0};
        const char* p = latestVersion_;
        for (uint8_t i = 0; i < 3 && *p != '\0'; ++i) {
            char* end = nullptr;
            part[i] = strtoul(p, &end, 10);
            if (part[i] > 255) part[i] = 255;
            p = (*end == '.') ? end + 1 : end;
        }
        recordTraffic(Traffic::withVersion(
            Traffic::make(Traffic::Flow::Update, Traffic::Host::UpdateManifest,
                          Traffic::Result::Ok, static_cast<int16_t>(code),
                          static_cast<uint16_t>(used > 0xFFFF ? 0xFFFF : used)),
            static_cast<uint8_t>(part[0]), static_cast<uint8_t>(part[1]),
            static_cast<uint8_t>(part[2])));
    }
    return true;
}

/* Is a banner owed?
 *
 * An available update is a standing condition, not an event, and the two want
 * opposite things from a notification. A poke is shown once because it happened
 * once. An update is still available tomorrow, and an owner who was not the one
 * holding the device when it appeared has to find out somehow -- so it repeats,
 * daily, until the device is updated or the check is switched off.
 *
 * Both halves of the gate are persisted, and both matter. Without the
 * timestamp, a console power-cycled four times in an evening would announce the
 * same update four times. Without the version, a device sitting on 5.7.0 that
 * has already had its daily banner would stay silent through the release of
 * 5.8.0 until the following day.
 *
 * Both are in RAM too. This is asked every frame, and a storage that does not
 * take the mark -- full, or on Linux and Android a card that cannot be written
 * -- would otherwise have the notice back the moment it went, all day. */
bool Board::updateNoticeDue() {
    if (!updateAvailable()) return false;

    if (strcmp(notifiedVersion_, latestVersion_) != 0) return true;

    const time_t now = time(nullptr);
    if (now <= 0 || notifiedEpoch_ == 0) return true;
    return (now - notifiedEpoch_) >= static_cast<time_t>(CHECK_INTERVAL_S);
}

namespace {
UpdateGate::Schedule scheduleOf(bool enabled, time_t lastCheck, uint32_t lastAttemptMs) {
    UpdateGate::Schedule s;
    s.enabled = enabled;
    s.nowEpoch = static_cast<int64_t>(time(nullptr));
    s.lastCheckEpoch = static_cast<int64_t>(lastCheck);
    s.nowMs = millis();
    s.lastAttemptMs = lastAttemptMs;
    return s;
}
}   // namespace

bool Board::updateCheckWanted() {
    if (!mayAskInternet()) return false;
    loadUpdateState();
    return UpdateGate::radioWants(
        scheduleOf(updateCheckEnabled_, lastUpdateCheckEpoch_, updateAttemptMs_), updateHeldOff_);
}

void Board::markUpdateNoticeShown() {
    memcpy(notifiedVersion_, latestVersion_, sizeof(notifiedVersion_));
    const time_t now = time(nullptr);
    notifiedEpoch_ = now > 0 ? now : 0;
    prefs_.putString(KEY_NOTIFIED_VER, notifiedVersion_);
    prefs_.putULong(KEY_NOTIFIED, static_cast<uint32_t>(notifiedEpoch_));
}

/* Once per frame from the runtime. Nearly every call returns on the first or
 * second test.
 *
 * The check rides the clock rather than owning a schedule of its own: it needs
 * Wi-Fi up, and it needs a synced clock, because the once-a-day gate is kept in
 * epoch seconds so that it survives a reboot. A device that is switched on for
 * ten minutes a day would otherwise check on every single power-up, which is
 * the one behaviour that would make this feel like telemetry.
 *
 * Which frame it may run on is hal/UpdateGate.h, and it is the same in every
 * image: with games from a card in it as well, which until 5.16 had no check
 * at all, because the handshake could not find the heap beside them and each
 * try held the screen for two minutes. Now it waits while a game from a card
 * is open, has the launcher's card watcher stopped first, and is not sent
 * when the heap is short; the handshake is bounded (fetchUpdateManifest()). */
bool Board::tickUpdateCheck(bool cardGameOpen, bool cardsLooking) {
    loadUpdateState();
    updateHeldOff_ = cardGameOpen;
    if (!mayAskInternet()) return false;   // no Wi-Fi set up, or the time off
    const UpdateGate::Schedule schedule =
        scheduleOf(updateCheckEnabled_, lastUpdateCheckEpoch_, updateAttemptMs_);
    if (!UpdateGate::due(schedule)) return false;   // nearly every frame

    UpdateGate::Moment moment;
    moment.timeSynced = timeSynced();
    moment.wifiUp = WiFi.status() == WL_CONNECTED;
    moment.cardGameOpen = cardGameOpen;
    moment.cardsLooking = cardsLooking;
    switch (UpdateGate::next(schedule, moment)) {
        case UpdateGate::Step::QuietCards:
            return true;
        case UpdateGate::Step::Ready:
            break;
        default:
            return false;
    }

    updateAttemptMs_ = schedule.nowMs;
    fetchUpdateManifest();
    return false;
}
