// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "NearbyWatch.h"

#include <stdio.h>

#include "engine/NearbyPlay.h"
#include "ui/Stops.h"
#include "ui/Lang.h"

using Lang::tr;

/* See NearbyWatch.h. The thresholds are the service's, not this file's:
 * NearbyPlay::PEER_QUIET_MS and the scanner's SIGHTING_TTL_MS decide when a
 * peer is Quiet and Gone; this only turns those into a card. */

namespace {

constexpr int16_t CARD_W = 196;
constexpr int16_t CARD_H = 100;    // title, seconds, one row of two buttons
constexpr int16_t EXTRA_H = 30;    // the third button, when there is one
constexpr int16_t PAD = 8;
constexpr int16_t BUTTON_H = 26;
constexpr int16_t BUTTON_MARGIN = 6;   // the two buttons' side margins
constexpr int16_t BUTTON_GAP = 4;      // and the gap between them
constexpr int16_t TITLE_H = 18;
constexpr int16_t LINE_H = 14;

}   // namespace

void NearbyWatch::reset() {
    state_ = State::Present;
    dismissed_ = State::Present;
    who_ = 0;
    seconds_ = 0;
    resumed_ = false;
    graceArmed_ = true;
    Ui::clearOverlayStops();
}

NearbyWatch::State NearbyWatch::stateFor(uint32_t silentMs) {
    if (silentMs == NearbyPlay::PEER_SILENT_UNKNOWN) return State::Gone;
    if (silentMs >= NearbyPlay::PEER_QUIET_MS) return State::Quiet;
    return State::Present;
}

bool NearbyWatch::tick(AppContext& host, const char* peerId, uint32_t now) {
    char ids[1][5];
    snprintf(ids[0], sizeof(ids[0]), "%s", peerId != nullptr ? peerId : "");
    return tickTable(host, ids, 1, 0xFF, 0, now);
}

bool NearbyWatch::tickTable(AppContext& host, const char (*ids)[5], uint8_t count,
                            uint8_t skip, uint8_t dropped, uint32_t now) {
    if (graceArmed_) {
        graceArmed_ = false;
        graceFromMs_ = now;
    }
    const bool inGrace = now - graceFromMs_ < NearbyPlay::PEER_QUIET_MS;
    /* The worst peer decides. Present beats nothing; Gone beats Quiet. A peer
     * no longer at the table is not waited for -- that is what dropping one
     * is for. */
    State worst = State::Present;
    uint32_t worstMs = 0;
    uint8_t worstWho = who_;
    for (uint8_t i = 0; i < count; ++i) {
        if (i == skip || (dropped & (1U << i)) != 0) continue;
        uint32_t ms = host.nearbyPeerSilentMs(ids[i]);
        State s = stateFor(ms);
        if (s == State::Present) {
            /* Heard -- but is it still in this game? */
            const uint32_t away = host.nearbyPeerAwayMs(ids[i]);
            if (away >= NearbyPlay::PEER_AWAY_MS) {
                s = State::Away;
                ms = away;
            }
        }
        if (s > worst || (s == worst && s != State::Present && ms > worstMs)) {
            worst = s;
            worstMs = ms;
            worstWho = i;
        }
    }

    const State before = state_;
    const bool wasShown = cardShown();
    const uint16_t secondsBefore = seconds_;

    resumed_ = false;
    /* Just reset, and not heard at all: a console just switched on, or a
     * game just restored, has not had a scan yet. Not yet anything to wait
     * for. Quiet and Away are things actually heard, and are not graced. */
    if (inGrace && before == State::Present && worst == State::Gone) worst = State::Present;
    if (worst == State::Present) {
        if (before != State::Present) {
            resumed_ = true;
            dismissed_ = State::Present;   // the next silence is a new one
        }
        state_ = State::Present;
        seconds_ = 0;
        Ui::clearOverlayStops();
        return resumed_;
    }

    state_ = worst;
    who_ = worstWho;
    seconds_ = worst == State::Gone ? 0 : static_cast<uint16_t>(worstMs / 1000);
    /* Set again by draw() when the card is painted; taken down here on the
     * frame after Keep waiting. */
    if (!cardShown()) Ui::clearOverlayStops();
    /* Report a change the screen would draw: the state, the card coming up,
     * or the seconds line while the card is up. A dismissed card counting in
     * the background is not a repaint. */
    return state_ != before || cardShown() != wasShown ||
           (cardShown() && seconds_ != secondsBefore);
}

// ---- the card ---------------------------------------------------------------

Rect NearbyWatch::cardRect(const Rect& area, bool hasExtra) {
    const int16_t h = static_cast<int16_t>(CARD_H + (hasExtra ? EXTRA_H : 0));
    const int16_t w = area.w - 8 < CARD_W ? static_cast<int16_t>(area.w - 8) : CARD_W;
    return Rect{static_cast<int16_t>(area.x + (area.w - w) / 2),
                static_cast<int16_t>(area.y + (area.h - h) / 2), w, h};
}

Rect NearbyWatch::secondsRect(const Rect& area, bool hasExtra) const {
    const Rect c = cardRect(area, hasExtra);
    return Rect{static_cast<int16_t>(c.x + PAD), static_cast<int16_t>(c.y + PAD + TITLE_H),
                static_cast<int16_t>(c.w - 2 * PAD), LINE_H};
}

Rect NearbyWatch::waitRect(const Rect& area, bool hasExtra) const {
    const Rect c = cardRect(area, hasExtra);
    /* Tighter at the sides and between than the card's own padding: on
     * Ludo's board the card is 188 wide, and "Keep waiting" needs 72px of
     * font 1 inside a button's 12px of margin. */
    const int16_t w = static_cast<int16_t>((c.w - 2 * BUTTON_MARGIN - BUTTON_GAP) / 2);
    return Rect{static_cast<int16_t>(c.x + BUTTON_MARGIN),
                static_cast<int16_t>(c.y + PAD + TITLE_H + LINE_H + PAD), w, BUTTON_H};
}

Rect NearbyWatch::endRect(const Rect& area, bool hasExtra) const {
    const Rect w = waitRect(area, hasExtra);
    return Rect{static_cast<int16_t>(w.x + w.w + BUTTON_GAP), w.y, w.w, w.h};
}

Rect NearbyWatch::extraRect(const Rect& area) const {
    const Rect c = cardRect(area, true);
    const Rect w = waitRect(area, true);
    return Rect{w.x, static_cast<int16_t>(w.y + BUTTON_H + 4),
                static_cast<int16_t>(c.w - 2 * BUTTON_MARGIN), BUTTON_H};
}

void NearbyWatch::draw(Ui::Renderer& tft, const Rect& area, const char* who,
                       const char* extra) const {
    const bool hasExtra = extra != nullptr;
    const Rect c = cardRect(area, hasExtra);
    tft.fillRoundRect(c.x + 2, c.y + Ui::BUTTON_SHADOW_DY, c.w, c.h, 8, Ui::shade(Ui::bg(), 60));
    /* The border is a fill under the face, not an outline over it: a fill
     * and an outline of one rectangle is what the d-pad's selector takes for
     * a control, and the card as a whole is not one -- A on its middle
     * landed between the buttons and counted as Keep waiting. */
    tft.fillRoundRect(c.x, c.y, c.w, c.h, 8,
                      state_ == State::Gone ? Ui::error() : Ui::warning());
    tft.fillRoundRect(c.x + 1, c.y + 1, c.w - 2, c.h - 2, 7, Ui::surface());
    /* While the card is up, only its buttons take a press. */
    Ui::setOverlayStops(c);

    char line[128];
    snprintf(line, sizeof(line), tr("Waiting for %s"), who != nullptr ? who : "");
    Ui::drawLabel(tft, Rect{static_cast<int16_t>(c.x + PAD), static_cast<int16_t>(c.y + PAD),
                            static_cast<int16_t>(c.w - 2 * PAD), TITLE_H},
                  Ui::fitted(tft, line, static_cast<int16_t>(c.w - 2 * PAD), Ui::Type::Text), Ui::text(), Ui::Type::Text,
                  Align::Center);
    drawSeconds(tft, area, hasExtra);

    /* Measured, never trusted: on a board 200px wide the card is 192 and
     * each button 84, which cuts "Keep waiting" at font 2 to "Keep waiti.".
     * Both buttons take the smaller font together, so they read as a pair. */
    const Rect wait = waitRect(area, hasExtra);
    const uint8_t font = tft.textWidth(tr("Keep waiting"), Ui::Type::Text) <= wait.w - 12 ? 2 : 1;
    Ui::drawButton(tft, wait, tr("Keep waiting"), Ui::panel(), Ui::outline(), Ui::text(), false,
                   font);
    Ui::setNextStop(tft, wait);   // never End game
    Ui::drawButton(tft, endRect(area, hasExtra), tr("End game"), Ui::panel(), Ui::outline(),
                   Ui::text(), false, font);
    if (hasExtra) {
        Ui::drawButton(tft, extraRect(area), extra, Ui::panel(), Ui::outline(), Ui::text(),
                       false, Ui::Type::Text);
    }
}

void NearbyWatch::drawSeconds(Ui::Renderer& tft, const Rect& area, bool hasExtra) const {
    /* The card's own colour behind it, since this line is the one thing on
     * the card that repaints on its own. */
    const Rect r = secondsRect(area, hasExtra);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::surface());
    char line[128];
    if (state_ == State::Gone) {
        snprintf(line, sizeof(line), "%s", tr("Out of range, or switched off"));
    } else if (state_ == State::Away) {
        snprintf(line, sizeof(line), tr("Not in this game for %us"), static_cast<unsigned>(seconds_));
    } else {
        snprintf(line, sizeof(line), tr("Nothing heard for %us"), static_cast<unsigned>(seconds_));
    }
    Ui::drawLabel(tft, r, line, state_ == State::Gone ? Ui::error() : Ui::muted(), Ui::Type::Caption,
                  Align::Center);
}

NearbyWatch::Press NearbyWatch::press(const Rect& area, const TouchPoint& touch,
                                      bool hasExtra) const {
    if (!touch.justPressed || !cardShown()) return Press::None;
    if (waitRect(area, hasExtra).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) return Press::Wait;
    if (endRect(area, hasExtra).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) return Press::End;
    if (hasExtra && extraRect(area).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        return Press::Extra;
    }
    /* Anywhere else on the card. The caller returns without touching the
     * board while cardShown(): a press through the card must not be a move. */
    return Press::None;
}
