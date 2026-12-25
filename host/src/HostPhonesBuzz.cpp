// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Buzzer rounds over the quiz on screen; see HostPhones.h. */
#include "HostPhonesState.h"

#include "HostPartyGame.h"
#include "ui/Lang.h"

#include <TFT_eSPI.h>

#include <algorithm>
#include <cstdlib>

namespace HostPhones {
namespace detail {

/* Four controls of one size, two rows of two, and no others of that size:
 * a quiz's answers. Ordered top left, top right, bottom left, bottom right. */
bool readGrid(TFT_eSPI* panel, Box out[4]) {
    static TFT_eSPI::FocusBox boxes[TFT_eSPI::MAX_FOCUS];
    const int n = panel->focusTargets(boxes, TFT_eSPI::MAX_FOCUS);
    int16_t top = 0x7fff, left = 0, hy0 = 0, hy1 = 0;
    int16_t homeX = 0, homeY = 0;
    const bool bar = panel->iconTarget(TFT_eSPI::Icon::Home, homeX, homeY);
    for (int i = 0; i < n; ++i) {
        if (!boxes[i].header && boxes[i].y0 < top) top = boxes[i].y0;
        if (bar && boxes[i].header && boxes[i].x1 < panel->width() / 2 && boxes[i].x1 > left) {
            left = boxes[i].x1;
            hy0 = boxes[i].y0;
            hy1 = boxes[i].y1;
        }
    }
    if (top != topOfScreen || left != headerLeftEnd || hy0 != headerY0 || hy1 != headerY1 ||
        panel->width() != screenW) {
        screenW = static_cast<int16_t>(panel->width());
        topOfScreen = top;
        headerLeftEnd = left;
        headerY0 = hy0;
        headerY1 = hy1;
        changed();
    }
    for (int i = 0; i < n; ++i) {
        if (boxes[i].header) continue;
        const int w = boxes[i].x1 - boxes[i].x0, h = boxes[i].y1 - boxes[i].y0;
        int same[5], count = 0;
        for (int j = 0; j < n && count < 5; ++j) {
            if (boxes[j].header) continue;
            const int wj = boxes[j].x1 - boxes[j].x0, hj = boxes[j].y1 - boxes[j].y0;
            if (std::abs(wj - w) <= 2 && std::abs(hj - h) <= 2) same[count++] = j;
        }
        if (count != 4) continue;
        Box b[4];
        for (int k = 0; k < 4; ++k) b[k] = Box{boxes[same[k]].x0, boxes[same[k]].y0, boxes[same[k]].x1, boxes[same[k]].y1};
        std::sort(b, b + 4, [](const Box& a, const Box& c) { return a.y0 != c.y0 ? a.y0 < c.y0 : a.x0 < c.x0; });
        const bool rows = std::abs(b[0].y0 - b[1].y0) <= 2 && std::abs(b[2].y0 - b[3].y0) <= 2 && b[2].y0 > b[0].y1;
        const bool cols = std::abs(b[0].x0 - b[2].x0) <= 2 && std::abs(b[1].x0 - b[3].x0) <= 2 && b[1].x0 > b[0].x1;
        if (!rows || !cols) return false;
        std::copy(b, b + 4, out);
        return true;
    }
    return false;
}

void stepParty(uint32_t now) {
    switch (phase) {
        case Phase::Wait:
            /* Not while the join card covers the question, whoever put it
             * up, nor while one is on its way. */
            if (PhoneJoinCard::roundMayOpen(gridShown, now >= phaseUntilMs, room.connected(), joinCard.wanted())) {
                room.openRound();
                phase = Phase::Buzz;
                sendState();
            }
            break;
        case Phase::Buzz:
            if (!gridShown) {
                room.closeRound();
                phase = Phase::Wait;
                sendState();
            } else if (room.buzzCount() > 0) {
                answerer = 0;
                phase = Phase::Answering;
                phaseUntilMs = now + ANSWER_MS;
                sendState();
            }
            break;
        case Phase::Answering:
            if (!gridShown) {
                room.closeRound();
                phase = Phase::Wait;
                sendState();
            } else if (now >= phaseUntilMs) {
                /* Too slow: the next to buzz has a go, then a fresh round. */
                if (answerer + 1 < room.buzzCount()) {
                    ++answerer;
                    phaseUntilMs = now + ANSWER_MS;
                } else {
                    room.closeRound();
                    phase = Phase::Wait;
                    phaseUntilMs = now + BETWEEN_ROUNDS_MS;
                }
                sendState();
            }
            break;
        case Phase::Answered:
            if (now >= phaseUntilMs) {
                phase = Phase::Wait;
                sendState();
            }
            break;
    }
}

/* What the group games are doing, in one line for the badge, in the
 * console's language. A sentence is one literal with its blanks in it. */
std::string partyLine() {
    std::lock_guard<std::mutex> g(netLock);
    const std::string join = net.own ? HostParty::fmt(Lang::tr("Wi-Fi %s"), net.ssid.c_str()) : url;
    /* Nowhere to join, or none found yet: that, rather than a line that stops
     * where its address would be. */
    const std::string nowhere = Lang::tr(netReady ? "No network for phones" : "Looking for networks");
    if (!gridShown) {
        if (url.empty()) return nowhere;
        return HostParty::fmt(Lang::tr("Group games: open a quiz. Join at %s"), join.c_str());
    }
    switch (phase) {
        case Phase::Buzz: return Lang::tr("Buzz now!");
        case Phase::Answering: {
            const char* who = room.player(room.buzzSeat(answerer)).name;
            const int left = shownSecond < 0 ? 0 : shownSecond;
            if (answerer + 1 < room.buzzCount())
                return HostParty::fmt(Lang::tr("%s answers, %d s, then %s"), who, left,
                                      room.player(room.buzzSeat(answerer + 1)).name);
            return HostParty::fmt(Lang::tr("%s answers, %d s"), who, left);
        }
        case Phase::Answered: return HostParty::fmt(Lang::tr("%s answered"), room.player(room.buzzSeat(answerer)).name);
        case Phase::Wait: break;
    }
    const int n = room.connected();
    if (n == 0 && url.empty()) return nowhere;
    if (n == 0) return HostParty::fmt(Lang::tr("Group games: nobody yet. Join at %s"), join.c_str());
    if (n == 1) return Lang::tr("Group games: 1 player, get ready");
    return HostParty::fmt(Lang::tr("Group games: %d players, get ready"), n);
}

}   // namespace detail
}   // namespace HostPhones
