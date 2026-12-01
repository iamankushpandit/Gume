// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Savers.h"

#include "AppVersion.h"
#include "hal/Board.h"
#include "hal/Clock.h"

namespace Savers {
namespace {

constexpr uint16_t BLACK = TFT_BLACK;
/* How often a still saver moves its picture, and how far it may go. */
constexpr uint32_t DRIFT_MS = 4UL * 60UL * 1000UL;
constexpr int8_t DRIFT[][2] = {{0, 0}, {-8, -4}, {7, 5}, {-5, 6}, {8, -6}, {-3, 2}};
constexpr uint8_t DRIFT_COUNT = sizeof(DRIFT) / sizeof(DRIFT[0]);

struct Named {
    const char* name;
    const char* key;
};
constexpr Named NAMES[static_cast<uint8_t>(Style::Count)] = {
    {"Pong + clock", "pong-clock"},
    {"Pong", "pong"},
    {"Flip clock", "flip"},
    {"Analog clock", "analog"},
    {"Digital clock", "digital"},
    {"Bounce", "bounce"},
    {"Stars", "stars"},
};

constexpr uint8_t RALLY[6][3] = {
    {80, 180, 255}, {80, 240, 160}, {255, 226, 90},
    {255, 160, 60}, {255, 96, 96},  {220, 120, 255},
};
constexpr uint8_t RALLY_LED[6][3] = {
    {0, 140, 255}, {0, 255, 140}, {255, 210, 0},
    {255, 110, 0}, {255, 0, 40},  {200, 0, 255},
};

/* The mark and the date under a clock, once a minute or after a drift. */
void drawCaption(Ui::Renderer& tft, int16_t cx, int16_t top, int16_t width) {
    const uint16_t dim = Ui::rgb(110, 116, 130);
    tft.fillRect(static_cast<int16_t>(cx - width / 2), top, width, 42, BLACK);
    Ui::drawLogo(tft, cx, static_cast<int16_t>(top + Ui::logoHeight(Ui::Logo::WordSmall) / 2), dim,
                 Ui::Logo::WordSmall);
    char date[24];
    Clock::dateText(date, sizeof(date));   // once a minute: see frame()
    if (strcmp(date, "--") != 0) {
        tft.setTextDatum(TC_DATUM);
        tft.setTextColor(dim, BLACK);
        tft.drawString(date, cx, static_cast<int16_t>(top + Ui::logoHeight(Ui::Logo::WordSmall) + 6), 2);
        tft.setTextDatum(TL_DATUM);
    }
}

/* Lay a still saver out at its current drift, and paint what does not tick. */
void layoutStill(State& s, Ui::Renderer& tft) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t cx = static_cast<int16_t>(w / 2 + s.driftX);
    const int16_t cy = static_cast<int16_t>(h / 2 + s.driftY);
    switch (s.style) {
        case Style::Flip: {
            const int16_t width = min<int16_t>(static_cast<int16_t>(w - 48), 460);
            s.flip.layout(cx, 0, width, static_cast<int16_t>(h / 3));
            const Rect b = s.flip.bounds();
            s.flip.layout(cx, static_cast<int16_t>(cy - (b.h + 48) / 2), width, static_cast<int16_t>(h / 3));
            break;
        }
        case Style::Analog: {
            const int16_t r = static_cast<int16_t>(min<int16_t>(w, static_cast<int16_t>(h - 56)) * 42 / 100);
            s.analog.layout(cx, static_cast<int16_t>(cy - 22), r);
            break;
        }
        case Style::Digital: {
            const int16_t width = min<int16_t>(static_cast<int16_t>(w - 40), 440);
            s.digital.layout(cx, static_cast<int16_t>(cy - 20), width);
            break;
        }
        default:
            break;
    }
}

Rect stillBounds(const State& s) {
    switch (s.style) {
        case Style::Flip: return s.flip.bounds();
        case Style::Analog: return s.analog.bounds();
        case Style::Digital: return s.digital.bounds();
        default: return Rect{0, 0, 0, 0};
    }
}

void seedStar(State::Star& st, bool anywhere) {
    /* A direction and a speed; a star born at the centre unless the field is
     * being filled for the first time. Positions are 1/16ths of a pixel. */
    int16_t vx = 0, vy = 0;
    while (vx == 0 && vy == 0) {
        vx = static_cast<int16_t>(random(-24, 25));
        vy = static_cast<int16_t>(random(-18, 19));
    }
    st.vx = vx;
    st.vy = vy;
    const int16_t steps = anywhere ? static_cast<int16_t>(random(0, 60)) : 0;
    st.x = static_cast<int16_t>(vx * steps);
    st.y = static_cast<int16_t>(vy * steps);
    st.px = st.py = -1;
}

void frameStars(State& s, Ui::Renderer& tft, const Rect& keepOut) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t cx = static_cast<int16_t>(w / 2), cy = static_cast<int16_t>(h / 2);
    for (State::Star& st : s.stars) {
        if (st.px >= 0) tft.fillRect(st.px, st.py, 2, 2, BLACK);
        /* Faster the further out: the field opens up as it passes. */
        const int16_t dist = static_cast<int16_t>((abs(st.x) + abs(st.y)) / 16);
        const int16_t boost = static_cast<int16_t>(1 + dist / 40);
        st.x = static_cast<int16_t>(st.x + st.vx * boost / 4);
        st.y = static_cast<int16_t>(st.y + st.vy * boost / 4);
        const int16_t x = static_cast<int16_t>(cx + st.x / 16);
        const int16_t y = static_cast<int16_t>(cy + st.y / 16);
        if (x < 0 || y < 0 || x >= w - 1 || y >= h - 1) {
            seedStar(st, false);
            continue;
        }
        if (keepOut.contains(x, y, 2)) {
            st.px = st.py = -1;
            continue;
        }
        const uint8_t level = static_cast<uint8_t>(min<int16_t>(255, 60 + dist * 2));
        const uint16_t ink = Ui::rgb(level, level, static_cast<uint8_t>(min<int16_t>(255, level + 30)));
        if (dist > 70) {
            tft.fillRect(x, y, 2, 2, ink);
        } else {
            tft.drawPixel(x, y, ink);
        }
        st.px = x;
        st.py = y;
    }
}

void paintBounceCard(State& s, Ui::Renderer& tft) {
    const uint16_t fill = rallyColour(s.colour);
    const int16_t radius = 10;
    tft.fillRoundRect(s.bx, s.by, s.bw, s.bh, radius, fill);
    Ui::drawLogo(tft, static_cast<int16_t>(s.bx + s.bw / 2), static_cast<int16_t>(s.by + s.bh / 2),
                 Ui::onFill(fill), Ui::Logo::Word);
}

void frameBounce(State& s, Ui::Renderer& tft, Board& board, int16_t topLimit) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t ox = s.bx, oy = s.by;
    s.bx = static_cast<int16_t>(s.bx + s.bdx);
    s.by = static_cast<int16_t>(s.by + s.bdy);
    bool hit = false;
    if (s.bx <= 0) { s.bx = 0; s.bdx = 1; hit = true; }
    if (s.bx + s.bw >= w) { s.bx = static_cast<int16_t>(w - s.bw); s.bdx = -1; hit = true; }
    if (s.by <= topLimit) { s.by = topLimit; s.bdy = 1; hit = true; }
    if (s.by + s.bh >= h) { s.by = static_cast<int16_t>(h - s.bh); s.bdy = -1; hit = true; }
    /* Only the strips the card has left are cleared; the card itself paints
     * over the rest, so the ground never shows through it. */
    if (s.bx > ox) tft.fillRect(ox, oy, static_cast<int16_t>(s.bx - ox), s.bh, BLACK);
    if (s.bx < ox) tft.fillRect(static_cast<int16_t>(s.bx + s.bw), oy, static_cast<int16_t>(ox - s.bx), s.bh, BLACK);
    if (s.by > oy) tft.fillRect(ox, oy, s.bw, static_cast<int16_t>(s.by - oy), BLACK);
    if (s.by < oy) tft.fillRect(ox, static_cast<int16_t>(s.by + s.bh), s.bw, static_cast<int16_t>(oy - s.by), BLACK);
    if (hit) {
        s.colour = static_cast<uint8_t>((s.colour + 1) % 6);
        rallyLed(board, s.colour);
    }
    paintBounceCard(s, tft);
}

}   // namespace

const char* name(Style st) {
    const uint8_t i = static_cast<uint8_t>(st);
    return i < static_cast<uint8_t>(Style::Count) ? NAMES[i].name : NAMES[0].name;
}

const char* key(Style st) {
    const uint8_t i = static_cast<uint8_t>(st);
    return i < static_cast<uint8_t>(Style::Count) ? NAMES[i].key : NAMES[0].key;
}

Style fromStored(uint8_t value) {
    return value < static_cast<uint8_t>(Style::Count) ? static_cast<Style>(value) : Style::PongClock;
}

ClockArt::Colours saverClockColours() {
    /* Ivory figures on graphite cards: warm enough to be read as print
     * rather than as a light, dim enough to sit in a dark room. */
    return ClockArt::Colours{BLACK, Ui::rgb(36, 38, 46), Ui::rgb(242, 236, 222), Ui::rgb(128, 132, 146)};
}

uint16_t rallyColour(uint8_t index) {
    const uint8_t* c = RALLY[index % 6];
    return Ui::rgb(c[0], c[1], c[2]);
}

void rallyLed(Board& board, uint8_t index) {
    const uint8_t* c = RALLY_LED[index % 6];
    board.setRgbColor(c[0], c[1], c[2]);
}

Rect drawCornerBattery(State& s, Ui::Renderer& tft, Board& board, bool force) {
    const int8_t pct = board.getBatteryPercent();
    const int8_t chg = board.batteryCharger();
    const int16_t badgeW = Ui::batteryBadgeWidth(tft, pct);
    const int16_t w = static_cast<int16_t>(tft.width());
    const Rect box{static_cast<int16_t>(w - 10 - badgeW - 2), 4, static_cast<int16_t>(badgeW + 4), 18};
    if (badgeW <= 0) return Rect{0, 0, 0, 0};
    if (force || pct != s.batteryDrawn || chg != s.chargerDrawn) {
        tft.fillRect(box.x, box.y, box.w, box.h, BLACK);
        Ui::drawBatteryBadge(tft, static_cast<int16_t>(w - 10 - badgeW / 2), 13, pct, BLACK, chg == 1);
        s.batteryDrawn = pct;
        s.chargerDrawn = chg;
    }
    return box;
}

void begin(State& s, Ui::Renderer& tft, Board& board, uint32_t nowMs) {
    s.driftX = s.driftY = 0;
    s.nextDriftMs = nowMs + DRIFT_MS;
    s.lastMinute = -1;
    s.colour = 0;
    s.batteryDrawn = s.chargerDrawn = -2;
    switch (s.style) {
        case Style::Bounce: {
            s.bw = static_cast<int16_t>(Ui::logoWidth(Ui::Logo::Word) + 36);
            s.bh = static_cast<int16_t>(Ui::logoHeight(Ui::Logo::Word) + 28);
            s.bx = static_cast<int16_t>((tft.width() - s.bw) / 2);
            s.by = static_cast<int16_t>((tft.height() - s.bh) / 2);
            s.bdx = random(2) ? 1 : -1;
            s.bdy = random(2) ? 1 : -1;
            paintBounceCard(s, tft);
            rallyLed(board, 0);
            break;
        }
        case Style::Stars:
            for (State::Star& st : s.stars) seedStar(st, true);
            board.setRgbColor(0, 0, 0);
            break;
        default:
            layoutStill(s, tft);
            break;
    }
    drawCornerBattery(s, tft, board, true);
}

void frame(State& s, Ui::Renderer& tft, Board& board, uint32_t nowMs) {
    const Rect battery = drawCornerBattery(s, tft, board, false);
    if (s.style == Style::Stars) {
        frameStars(s, tft, battery);
        return;
    }
    if (s.style == Style::Bounce) {
        frameBounce(s, tft, board, static_cast<int16_t>(battery.h > 0 ? battery.y + battery.h + 2 : 0));
        return;
    }

    /* A still saver: drift now and then, which is the one full repaint. */
    if (static_cast<int32_t>(nowMs - s.nextDriftMs) >= 0) {
        s.nextDriftMs = nowMs + DRIFT_MS;
        static uint8_t step = 0;
        step = static_cast<uint8_t>((step + 1) % DRIFT_COUNT);
        s.driftX = DRIFT[step][0];
        s.driftY = DRIFT[step][1];
        tft.fillScreen(BLACK);
        layoutStill(s, tft);
        s.lastMinute = -1;
        drawCornerBattery(s, tft, board, true);
    }

    uint8_t hour = 0, minute = 0, second = 0;
    Clock::now(hour, minute, second);
    ClockArt::Colours c = saverClockColours();
    if (s.style == Style::Digital) {
        /* A new colour each minute; the digits are repainted whole for it,
         * box by box, so nothing is cleared that is not redrawn at once. */
        if (minute != s.lastMinute && s.lastMinute >= 0) {
            s.colour = static_cast<uint8_t>((s.colour + 1) % 6);
            s.digital.invalidate();
            rallyLed(board, s.colour);
        }
        c.ink = rallyColour(s.colour);
        c.dim = Ui::shade(c.ink, 60);
        s.digital.tick(tft, hour, minute, second, c);
    } else if (s.style == Style::Analog) {
        s.analog.tick(tft, hour, minute, second, c);
    } else {
        s.flip.tick(tft, hour, minute, second, nowMs, c);
    }
    if (minute != s.lastMinute) {
        s.lastMinute = minute;
        const Rect b = stillBounds(s);
        drawCaption(tft, static_cast<int16_t>(b.x + b.w / 2), static_cast<int16_t>(b.y + b.h + 12),
                    static_cast<int16_t>(max<int16_t>(b.w, 200)));
    }
}

}   // namespace Savers
