// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HostPartyJoin.h"

#include <algorithm>

namespace HostParty {

using HostStage::Align;

void paintJoin(HostStage::Canvas& canvas, float x, float y, float w, float h, const Door& door, bool joined,
               const HostQr::Code& qr, Game* const* games, int count, void (*card)(float, float, float, float, int)) {
    const float m = h * 0.035f;
    const float side = std::min(h * 0.56f, w * 0.36f), top = y + m;
    if (qr.size > 0) {
        canvas.qr(x, top, side, qr.size, qr.dark.data());
    } else {
        canvas.roundRect(x, top, side, side, side * 0.06f, HostStage::CARD);
        const std::string why = Lang::tr(door.looking ? "Looking for networks" : "Join a Wi-Fi network in Settings first.");
        const HostStage::Paragraph p = canvas.fit(why, side * 0.86f, h * 0.05f, h * 0.085f, 5);
        canvas.paragraph(x + side * 0.07f, top + side / 2 + p.cap / 2 - p.depth() / 2, side * 0.86f, why, h * 0.05f,
                         h * 0.085f, HostStage::INK, Align::Centre, 5);
    }

    const char* const steps[] = {Lang::key("Scan this code with your phone's camera."), Lang::key("Type your name."),
                                 Lang::key("The first to join picks a game.")};
    const bool done[] = {door.phones > 0 || joined, joined, false};
    /* The first step has the address under it, and so more of the height. */
    const float share[] = {0.46f, 0.29f, 0.25f};
    const float r = side * 0.085f, sx = x + side + m * 2, tx = sx + 2 * r + m, tw = x + w - tx;
    float sy = top, step = h * 0.058f;   // one size for the three, the widest fitting
    for (const char* s : steps) step = std::min(step, step * tw / std::max(1.f, canvas.textWidth(Lang::tr(s), step)));
    for (int i = 0; i < 3; ++i) {
        const float cx = sx + r, cy = sy + r;
        const bool now = !done[i] && (i == 0 || done[i - 1]);
        canvas.disc(cx, cy, r, done[i] ? HostStage::GOOD : now ? HostStage::ACCENT : HostStage::CARD);
        if (done[i]) {
            const float t = r * 0.24f;
            canvas.line(cx - r * 0.45f, cy + r * 0.05f, cx - r * 0.1f, cy + r * 0.4f, t, HostStage::GROUND);
            canvas.line(cx - r * 0.1f, cy + r * 0.4f, cx + r * 0.5f, cy - r * 0.35f, t, HostStage::GROUND);
        } else {
            const float cap = r * 0.95f;
            canvas.text(cx, cy + cap / 2, std::to_string(i + 1), cap, now ? HostStage::GROUND : HostStage::INK, Align::Centre);
        }
        canvas.text(tx, cy + step / 2, Lang::tr(steps[i]), step, HostStage::INK, Align::Left, tw);
        if (i == 0) {
            float ly = cy + step / 2 + h * 0.07f;
            if (!door.first.empty()) {
                canvas.text(tx, ly, door.first, h * 0.038f, HostStage::ACCENT, Align::Left, tw);
                ly += h * 0.06f;
            }
            for (const std::string& line : door.how) {
                canvas.text(tx, ly, line, h * 0.038f, HostStage::DIM, Align::Left, tw);
                ly += h * 0.06f;
            }
        }
        sy += side * share[i];
    }

    /* What is coming: the games, and a line about each. */
    const int cols = (count + 1) / 2;
    const float gy = top + side + m * 1.4f, gap = m * 0.8f;
    const float cw = (w - (cols - 1) * gap) / cols, ch = (y + h - m * 0.6f - gy - gap) / 2;
    for (int i = 0; i < count; ++i) {
        const float cx = x + (i % cols) * (cw + gap), cy = gy + (i / cols) * (ch + gap);
        canvas.roundRect(cx, cy, cw, ch, ch * 0.16f, HostStage::CARD);
        canvas.text(cx + cw / 2, cy + ch * 0.44f, Lang::tr(games[i]->title()), ch * 0.24f, HostStage::ACCENT, Align::Centre,
                    cw * 0.92f);
        canvas.text(cx + cw / 2, cy + ch * 0.8f, Lang::tr(games[i]->inShort()), ch * 0.19f, HostStage::INK, Align::Centre,
                    cw * 0.92f);
        card(cx, cy, cw, ch, i);
    }
}

}   // namespace HostParty
