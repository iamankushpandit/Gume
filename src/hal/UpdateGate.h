// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* WHEN THE DAILY UPDATE CHECK MAY RUN -- the decision alone, with no Arduino
 * in it, so test/host/update_gate_test.cpp can hold it.
 *
 * The check (BoardUpdate.cpp, include/UpdateChannel.h for what it may say)
 * is one HTTPS request, made on the loop task under a Watchdog::Pause: the
 * screen does not move while it runs. Three things have gone wrong with it,
 * and each is a rule here rather than a hope:
 *
 * - It froze the screen for two minutes. WiFiClientSecure waits 120 s for a
 *   TLS handshake unless told otherwise, and a handshake short of heap does
 *   not fail, it waits. HANDSHAKE_TIMEOUT_S bounds it, and every other step
 *   has a limit too: 14 s for the name (lwIP's own), 6 to connect, 6 for the
 *   headers and 4 for the body. A good network answers in a second or two; a
 *   bad one can hold the screen for about forty. That is no ceiling: the
 *   headers' six seconds count from the last byte that came, and a redirect
 *   followed starts the connection again (SECURITY.md).
 * - It ran out of heap. The handshake takes about 50 KB at its peak
 *   (measured on the E32R28T-1, Wi-Fi up and the beacon on: from 49.6 KB
 *   free it failed, from 56.8 KB it succeeded with 6.8 KB to spare), and
 *   the beacon, the scanner and audio allocate on their own schedule
 *   beside it. So it starts only with TLS_MIN_FREE free and a block of
 *   TLS_MIN_BLOCK; short of that it is not sent at all, and is tried again
 *   RETRY_INTERVAL_MS later like any other failure.
 * - It was switched off in every image with games from a card, because the
 *   runtime holds the heap a handshake needs. A game from a card holds it
 *   only while it is open, so the check waits while one is (HoldOff) --
 *   and asks no radio for it, or a console whose station is on demand
 *   would bring it up for work that cannot start. The launcher's card
 *   watcher is a task with a 6 KB stack that mounts the card every ten
 *   seconds, which is about 14 KB more (Board::sdHold()); it is asked to
 *   stop first (QuietCards), and the heap is read once it has.
 *
 * The order of the answers is the order of the questions, cheapest first:
 * a frame on which nothing is due reads two clocks and returns. */

#include <stdint.h>

namespace UpdateGate {

/* Once a day. The NTP resync cadence is a different question with a
 * different default (6h), and borrowing it would have made this fire four
 * times as often as anybody wants for a thing that changes a few times a
 * year. */
constexpr uint32_t CHECK_INTERVAL_S = 24UL * 60UL * 60UL;

/* Do not hammer a failing network, or a heap that cannot carry a handshake:
 * a try that fails, or is not made, waits this long before the next. */
constexpr uint32_t RETRY_INTERVAL_MS = 30UL * 60UL * 1000UL;

/* What a handshake needs: about 50 KB at its peak, and 10 KB to spare. */
constexpr uint32_t TLS_MIN_FREE = 60UL * 1024UL;
/* mbedTLS's 16 KB record buffer and its headers, in one block. */
constexpr uint32_t TLS_MIN_BLOCK = 20UL * 1024UL;

/* The longest the handshake may take, in seconds. A good network does it in
 * under one; WiFiClientSecure's own default is 120. */
constexpr uint32_t HANDSHAKE_TIMEOUT_S = 8;

/* What the console remembers about the check. Epochs are seconds, 0 when
 * the clock is not set or nothing was recorded; the attempt is millis(), 0
 * when nothing has been tried since start-up. */
struct Schedule {
    bool enabled = true;
    int64_t nowEpoch = 0;
    int64_t lastCheckEpoch = 0;
    uint32_t nowMs = 0;
    uint32_t lastAttemptMs = 0;
};

/* A day since the last answer, and no try in the last RETRY_INTERVAL_MS. An
 * unset clock cannot say a day has passed, so it does not hold the check
 * back here; next() waits for the clock instead. */
inline bool due(const Schedule& s) {
    if (!s.enabled) return false;
    if (s.nowEpoch > 0 && s.lastCheckEpoch != 0 &&
        s.nowEpoch - s.lastCheckEpoch < static_cast<int64_t>(CHECK_INTERVAL_S)) {
        return false;
    }
    return s.lastAttemptMs == 0 || s.nowMs - s.lastAttemptMs >= RETRY_INTERVAL_MS;
}

/* What the console is doing this frame. */
struct Moment {
    bool timeSynced = false;
    bool wifiUp = false;
    bool cardGameOpen = false;   // a game from a card is the active screen
    bool cardsLooking = false;   // the launcher's card watcher is running
};

enum class Step : uint8_t {
    NotDue,       // nothing to do today, or not yet again
    Wait,         // due, but no set clock or no network yet
    HoldOff,      // due, but a game from a card is open
    QuietCards,   // due; stop the card watcher, and ask again
    Ready,        // ask the heap (heapCarries()), then send or skip
};

inline Step next(const Schedule& s, const Moment& m) {
    if (!due(s)) return Step::NotDue;
    if (!m.timeSynced || s.nowEpoch <= 0 || !m.wifiUp) return Step::Wait;
    if (m.cardGameOpen) return Step::HoldOff;
    if (m.cardsLooking) return Step::QuietCards;
    return Step::Ready;
}

/* Whether the heap can carry a handshake. A try that cannot is not made. */
inline bool heapCarries(uint32_t freeHeap, uint32_t largestBlock) {
    return freeHeap >= TLS_MIN_FREE && largestBlock >= TLS_MIN_BLOCK;
}

/* Whether the check is work the Wi-Fi station should be up for, where the
 * station is on demand (RadioDuty.h). Not while a game from a card is open:
 * the check would not start, and the station would be brought up for three
 * minutes in every fifteen for nothing. */
inline bool radioWants(const Schedule& s, bool cardGameOpen) {
    return due(s) && !cardGameOpen;
}

}  // namespace UpdateGate
