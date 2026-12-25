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
#include "ui/Lang.h"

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
    {Lang::key("Pong + clock"), "pong-clock"},
    {Lang::key("Pong"), "pong"},
    {Lang::key("Flip clock"), "flip"},
    {Lang::key("Analog clock"), "analog"},
    {Lang::key("Digital clock"), "digital"},
    {Lang::key("Bounce"), "bounce"},
    {Lang::key("Stars"), "stars"},
};

constexpr uint8_t RALLY[6][3] = {
    {80, 180, 255}, {80, 240, 160}, {255, 226, 90},
    {255, 160, 60}, {255, 96, 96},  {220, 120, 255},
};
constexpr uint8_t RALLY_LED[6][3] = {
    {0, 140, 255}, {0, 255, 140}, {255, 210, 0},
    {255, 110, 0}, {255, 0, 40},  {200, 0, 255},
};

/* THE MARK ON TOP, THE CLOCK BELOW IT, THE DATE AT THE FOOT -- AND EQUAL
 * SPACE ABOVE, BETWEEN AND BELOW. The whole mark, the brain and the name
 * together, never the name alone: a saver is the device saying what it is
 * while nobody is using it.
 *
 * The mark is chosen first and the clock is sized from it -- a six-card clock
 * is several times the area of a mark of the same height, so a clock sized
 * from the panel made the brand a footnote. The whole badge wherever the
 * panel is 300 tall, the mid-size one below that. */
constexpr int16_t DATE_H = 16;   // font 2's cell
constexpr int16_t MIN_GAP = 6;

Ui::Logo captionMark(int16_t panelH) {
    return panelH >= 300 ? Ui::Logo::Badge : Ui::Logo::BadgeMid;
}

void drawMark(const State& s, Ui::Renderer& tft) {
    Ui::drawLogo(tft, s.markCx, s.markCy, Ui::rgb(110, 116, 130),
                 captionMark(static_cast<int16_t>(tft.height())));
}

/* The date, once a minute: its strip is cleared and the text drawn again. */
void drawDate(const State& s, Ui::Renderer& tft) {
    const uint16_t dim = Ui::rgb(110, 116, 130);
    tft.fillRect(static_cast<int16_t>(s.markCx - 110), s.dateY, 220, DATE_H + 2, BLACK);
    char date[Clock::DATE_MAX];
    Clock::dateText(date, sizeof(date));
    if (strcmp(date, "--") != 0) {
        tft.setTextDatum(TC_DATUM);
        tft.setTextColor(dim, BLACK);
        tft.drawString(date, s.markCx, s.dateY, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
    }
}

/* Lay a still saver out at its current drift: mark, clock and date, with the
 * gap above the mark, between each and below the date all the same. */
void layoutStill(State& s, Ui::Renderer& tft) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t cx = static_cast<int16_t>(w / 2 + s.driftX);
    const Ui::Logo mark = captionMark(h);
    const int16_t markW = Ui::logoWidth(mark);
    const int16_t markH = Ui::logoHeight(mark);
    int16_t clockH = 0;
    int16_t flipW = 0, dialR = 0, digitalW = 0;
    switch (s.style) {
        case Style::Flip: {
            /* The subject here, so wider than the mark -- 2.75 times, a card
             * about half the mark's height -- and never under 150. */
            flipW = max<int16_t>(150, min<int16_t>(static_cast<int16_t>(w - 48),
                                                    static_cast<int16_t>(markW * 275 / 100)));
            s.flip.layout(cx, 0, flipW, static_cast<int16_t>(h / 3));
            clockH = s.flip.bounds().h;
            break;
        }
        case Style::Analog: {
            /* A dial about one and a half marks across, smaller where the
             * panel needs it to be. */
            dialR = min<int16_t>(static_cast<int16_t>(markH * 80 / 100),
                                 static_cast<int16_t>((h - markH - DATE_H - 4 * MIN_GAP) / 2));
            dialR = min<int16_t>(dialR, static_cast<int16_t>(w / 2 - 12));
            clockH = static_cast<int16_t>(2 * dialR);
            break;
        }
        case Style::Digital: {
            /* Three marks wide: figures about two thirds of the mark's height. */
            digitalW = min<int16_t>(static_cast<int16_t>(w - 40), static_cast<int16_t>(markW * 3));
            clockH = static_cast<int16_t>(digitalW * 100 / 684 * 17 / 10);
            break;
        }
        default:
            break;
    }
    const int16_t gap = max<int16_t>(MIN_GAP,
                                     static_cast<int16_t>((h - markH - clockH - DATE_H) / 4));
    const int16_t top = static_cast<int16_t>(gap + s.driftY);
    s.markCx = cx;
    s.markCy = static_cast<int16_t>(top + markH / 2);
    const int16_t clockTop = static_cast<int16_t>(top + markH + gap);
    s.dateY = static_cast<int16_t>(clockTop + clockH + gap);
    switch (s.style) {
        case Style::Flip:
            s.flip.layout(cx, clockTop, flipW, static_cast<int16_t>(h / 3));
            break;
        case Style::Analog:
            s.analog.layout(cx, static_cast<int16_t>(clockTop + dialR), dialR);
            break;
        case Style::Digital:
            s.digital.layout(cx, static_cast<int16_t>(clockTop + clockH / 2), digitalW);
            break;
        default:
            break;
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

/* The star field over `field`; the whole panel for the saver, a box for the
 * preview. `reach` is how far out a star is when it looks fastest. */
void frameStarsIn(State::Star* stars, uint8_t count, Ui::Renderer& tft, const Rect& field,
                  const Rect& keepOut, int16_t reach) {
    const int16_t cx = static_cast<int16_t>(field.x + field.w / 2);
    const int16_t cy = static_cast<int16_t>(field.y + field.h / 2);
    for (uint8_t i = 0; i < count; ++i) {
        State::Star& st = stars[i];
        if (st.px >= 0) tft.fillRect(st.px, st.py, 2, 2, BLACK);
        /* Faster the further out: the field opens up as it passes. */
        const int16_t dist = static_cast<int16_t>((abs(st.x) + abs(st.y)) / 16);
        const int16_t boost = static_cast<int16_t>(1 + dist / reach);
        st.x = static_cast<int16_t>(st.x + st.vx * boost / 4);
        st.y = static_cast<int16_t>(st.y + st.vy * boost / 4);
        const int16_t x = static_cast<int16_t>(cx + st.x / 16);
        const int16_t y = static_cast<int16_t>(cy + st.y / 16);
        if (x < field.x || y < field.y || x >= field.x + field.w - 1 || y >= field.y + field.h - 1) {
            seedStar(st, false);
            continue;
        }
        if (keepOut.contains(x, y, 2)) {
            st.px = st.py = -1;
            continue;
        }
        const uint8_t level = static_cast<uint8_t>(min<int16_t>(255, 60 + dist * 80 / reach));
        const uint16_t ink = Ui::rgb(level, level, static_cast<uint8_t>(min<int16_t>(255, level + 30)));
        if (dist > reach * 7 / 4) {
            tft.fillRect(x, y, 2, 2, ink);
        } else {
            tft.drawPixel(x, y, ink);
        }
        st.px = x;
        st.py = y;
    }
}

/* The saver's own field: the whole panel, with the speed and brightness it
 * always had (40px of reach). */
void frameStars(State& s, Ui::Renderer& tft, const Rect& keepOut) {
    frameStarsIn(s.stars, State::STAR_COUNT, tft,
                 Rect{0, 0, static_cast<int16_t>(tft.width()), static_cast<int16_t>(tft.height())},
                 keepOut, 40);
}

/* The whole badge where the panel is tall enough to bounce it about, the
 * mid-size one where it is not. */
Ui::Logo bounceMark(int16_t h) {
    return h >= 300 ? Ui::Logo::Badge : Ui::Logo::BadgeMid;
}

void paintBounceCard(State& s, Ui::Renderer& tft) {
    const uint16_t fill = rallyColour(s.colour);
    const int16_t radius = 10;
    tft.fillRoundRect(s.bx, s.by, s.bw, s.bh, radius, fill);
    Ui::drawLogo(tft, static_cast<int16_t>(s.bx + s.bw / 2), static_cast<int16_t>(s.by + s.bh / 2),
                 Ui::onFill(fill), bounceMark(static_cast<int16_t>(tft.height())));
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
            const Ui::Logo mark = bounceMark(static_cast<int16_t>(tft.height()));
            s.bw = static_cast<int16_t>(Ui::logoWidth(mark) + 28);
            s.bh = static_cast<int16_t>(Ui::logoHeight(mark) + 20);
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
        s.analog.tick(tft, hour, minute, second, nowMs, c);
    } else {
        s.flip.tick(tft, hour, minute, second, nowMs, c);
    }
    if (minute != s.lastMinute) {
        if (s.lastMinute < 0) drawMark(s, tft);   // after a layout; it does not move
        s.lastMinute = minute;
        drawDate(s, tft);
    }
}

/* ---- The preview ------------------------------------------------------- */

namespace {

constexpr int16_t PAD_W = 3;
constexpr int16_t BALL = 3;
/* How often the digital preview takes its next colour: the saver does it once
 * a minute, which a person looking at Settings would never see. */
constexpr uint32_t PREVIEW_COLOUR_MS = 2500;

int16_t padH(const Preview& p) { return static_cast<int16_t>(max<int16_t>(6, p.court.h / 4)); }

void drawNet(const Preview& p, Ui::Renderer& tft) {
    const int16_t x = static_cast<int16_t>(p.court.x + p.court.w / 2);
    const uint16_t ink = Ui::rgb(70, 74, 86);
    for (int16_t y = static_cast<int16_t>(p.court.y + 1); y < p.court.y + p.court.h - 1; y += 5) {
        tft.fillRect(x, y, 1, 2, ink);
    }
}

void beginRally(Preview& p) {
    p.ballX = static_cast<int16_t>(p.court.x + p.court.w / 2);
    p.ballY = static_cast<int16_t>(p.court.y + p.court.h / 2);
    p.ballDx = random(2) ? 2 : -2;
    p.ballDy = random(2) ? 1 : -1;
    p.padL = p.padR = static_cast<int16_t>(p.court.y + (p.court.h - padH(p)) / 2);
    p.drawnBallX = p.drawnBallY = p.drawnPadL = p.drawnPadR = -1;
}

/* One paddle: a column the height of the court, of which only the paddle is
 * lit. Moving it a pixel repaints the strip it left and the paddle. */
void drawPaddle(const Preview& p, Ui::Renderer& tft, int16_t x, int16_t top, int16_t& drawn) {
    if (top == drawn) return;
    const int16_t h = padH(p);
    if (drawn >= 0) tft.fillRect(x, drawn, PAD_W, h, BLACK);
    tft.fillRect(x, top, PAD_W, h, Ui::rgb(226, 228, 236));
    drawn = top;
}

void stepRally(Preview& p, Ui::Renderer& tft) {
    const Rect& c = p.court;
    const int16_t ph = padH(p);
    const int16_t leftX = static_cast<int16_t>(c.x + 2);
    const int16_t rightX = static_cast<int16_t>(c.x + c.w - 2 - PAD_W);

    p.ballX = static_cast<int16_t>(p.ballX + p.ballDx);
    p.ballY = static_cast<int16_t>(p.ballY + p.ballDy);
    if (p.ballY <= c.y) { p.ballY = c.y; p.ballDy = static_cast<int16_t>(-p.ballDy); }
    if (p.ballY + BALL >= c.y + c.h) {
        p.ballY = static_cast<int16_t>(c.y + c.h - BALL);
        p.ballDy = static_cast<int16_t>(-p.ballDy);
    }
    /* Both sides always return it: this is a picture of a rally, not a game. */
    if (p.ballX <= leftX + PAD_W) {
        p.ballX = static_cast<int16_t>(leftX + PAD_W);
        p.ballDx = 2;
        p.colour = static_cast<uint8_t>((p.colour + 1) % 6);
    }
    if (p.ballX + BALL >= rightX) {
        p.ballX = static_cast<int16_t>(rightX - BALL);
        p.ballDx = -2;
        p.colour = static_cast<uint8_t>((p.colour + 1) % 6);
    }
    /* The paddle the ball is heading for follows it, a pixel a frame. */
    int16_t& chase = p.ballDx < 0 ? p.padL : p.padR;
    const int16_t want = static_cast<int16_t>(p.ballY + BALL / 2 - ph / 2);
    if (chase < want) ++chase;
    if (chase > want) --chase;
    chase = constrain(chase, c.y, static_cast<int16_t>(c.y + c.h - ph));

    if (p.drawnBallX >= 0) tft.fillRect(p.drawnBallX, p.drawnBallY, BALL, BALL, BLACK);
    drawNet(p, tft);
    drawPaddle(p, tft, leftX, p.padL, p.drawnPadL);
    drawPaddle(p, tft, rightX, p.padR, p.drawnPadR);
    tft.fillRect(p.ballX, p.ballY, BALL, BALL, rallyColour(p.colour));
    p.drawnBallX = p.ballX;
    p.drawnBallY = p.ballY;
}

/* The whole mark on the card, as on the saver: the mid-size badge where the
 * box has room to bounce it, the brain alone where it has not. */
Ui::Logo previewMark(const Rect& area) {
    return area.h >= Ui::logoHeight(Ui::Logo::BadgeMid) + 8 ? Ui::Logo::BadgeMid : Ui::Logo::Icon;
}

void paintPreviewCard(const Preview& p, Ui::Renderer& tft) {
    const uint16_t fill = rallyColour(p.colour);
    tft.fillRoundRect(p.bx, p.by, p.bw, p.bh, 5, fill);
    Ui::drawLogo(tft, static_cast<int16_t>(p.bx + p.bw / 2), static_cast<int16_t>(p.by + p.bh / 2),
                 Ui::onFill(fill), previewMark(p.area));
}

void stepBounce(Preview& p, Ui::Renderer& tft) {
    const Rect& a = p.area;
    const int16_t ox = p.bx, oy = p.by;
    p.bx = static_cast<int16_t>(p.bx + p.bdx);
    p.by = static_cast<int16_t>(p.by + p.bdy);
    bool hit = false;
    if (p.bx <= a.x) { p.bx = a.x; p.bdx = 1; hit = true; }
    if (p.bx + p.bw >= a.x + a.w) { p.bx = static_cast<int16_t>(a.x + a.w - p.bw); p.bdx = -1; hit = true; }
    if (p.by <= a.y) { p.by = a.y; p.bdy = 1; hit = true; }
    if (p.by + p.bh >= a.y + a.h) { p.by = static_cast<int16_t>(a.y + a.h - p.bh); p.bdy = -1; hit = true; }
    if (p.bx > ox) tft.fillRect(ox, oy, static_cast<int16_t>(p.bx - ox), p.bh, BLACK);
    if (p.bx < ox) tft.fillRect(static_cast<int16_t>(p.bx + p.bw), oy, static_cast<int16_t>(ox - p.bx), p.bh, BLACK);
    if (p.by > oy) tft.fillRect(ox, oy, p.bw, static_cast<int16_t>(p.by - oy), BLACK);
    if (p.by < oy) tft.fillRect(ox, static_cast<int16_t>(p.by + p.bh), p.bw, static_cast<int16_t>(oy - p.by), BLACK);
    if (hit) p.colour = static_cast<uint8_t>((p.colour + 1) % 6);
    paintPreviewCard(p, tft);
}

}   // namespace

void previewBegin(Preview& p, Ui::Renderer& tft, const Rect& area, Style style, uint32_t nowMs) {
    p.style = style;
    p.area = area;
    p.live = area.w > 20 && area.h > 20;
    p.colour = 0;
    p.lastMinute = -1;
    p.nextStepMs = nowMs + PREVIEW_COLOUR_MS;
    if (!p.live) return;
    tft.setViewport(area.x, area.y, area.w, area.h, false);
    tft.fillRect(area.x, area.y, area.w, area.h, BLACK);
    const int16_t cx = static_cast<int16_t>(area.x + area.w / 2);
    const int16_t cy = static_cast<int16_t>(area.y + area.h / 2);
    switch (style) {
        case Style::PongClock: {
            /* The clock along the foot, the rally above it, as on the saver. */
            p.flip.invalidate();
            p.flip.layout(cx, area.y, static_cast<int16_t>(area.w - 16),
                          static_cast<int16_t>(area.h * 2 / 5));
            const int16_t ch = p.flip.bounds().h;
            const int16_t clockTop = static_cast<int16_t>(area.y + area.h - 3 - ch);
            p.flip.layout(cx, clockTop, static_cast<int16_t>(area.w - 16),
                          static_cast<int16_t>(area.h * 2 / 5));
            p.court = Rect{area.x, area.y, area.w, static_cast<int16_t>(clockTop - 3 - area.y)};
            beginRally(p);
            break;
        }
        case Style::Pong:
            p.court = area;
            beginRally(p);
            break;
        case Style::Flip: {
            const int16_t width = static_cast<int16_t>(area.w - 12);
            const int16_t maxH = static_cast<int16_t>(area.h - 10);
            p.flip.invalidate();
            p.flip.layout(cx, area.y, width, maxH);
            const Rect b = p.flip.bounds();
            p.flip.layout(cx, static_cast<int16_t>(cy - b.h / 2), width, maxH);
            break;
        }
        case Style::Analog:
            p.analog.invalidate();
            p.analog.layout(cx, cy, static_cast<int16_t>(min(area.w, area.h) / 2 - 4));
            break;
        case Style::Digital:
            p.digital.invalidate();
            p.digital.layout(cx, cy, static_cast<int16_t>(area.w - 14));
            break;
        case Style::Bounce:
            p.bw = static_cast<int16_t>(Ui::logoWidth(previewMark(area)) + 10);
            p.bh = static_cast<int16_t>(Ui::logoHeight(previewMark(area)) + 8);
            p.bx = static_cast<int16_t>(cx - p.bw / 2);
            p.by = static_cast<int16_t>(cy - p.bh / 2);
            p.bdx = random(2) ? 1 : -1;
            p.bdy = random(2) ? 1 : -1;
            paintPreviewCard(p, tft);
            break;
        case Style::Stars:
            for (State::Star& st : p.stars) seedStar(st, true);
            break;
        default:
            break;
    }
    tft.resetViewport();
}

void previewFrame(Preview& p, Ui::Renderer& tft, uint32_t nowMs) {
    if (!p.live) return;
    tft.setViewport(p.area.x, p.area.y, p.area.w, p.area.h, false);
    uint8_t hour = 0, minute = 0, second = 0;
    Clock::now(hour, minute, second);
    ClockArt::Colours c = saverClockColours();
    switch (p.style) {
        case Style::PongClock:
            p.flip.tick(tft, hour, minute, second, nowMs, c);
            stepRally(p, tft);
            break;
        case Style::Pong:
            stepRally(p, tft);
            break;
        case Style::Flip:
            p.flip.tick(tft, hour, minute, second, nowMs, c);
            break;
        case Style::Analog:
            p.analog.tick(tft, hour, minute, second, nowMs, c);
            break;
        case Style::Digital:
            if (static_cast<int32_t>(nowMs - p.nextStepMs) >= 0) {
                p.nextStepMs = nowMs + PREVIEW_COLOUR_MS;
                p.colour = static_cast<uint8_t>((p.colour + 1) % 6);
                p.digital.invalidate();
            }
            c.ink = rallyColour(p.colour);
            c.dim = Ui::shade(c.ink, 60);
            p.digital.tick(tft, hour, minute, second, c);
            break;
        case Style::Bounce:
            stepBounce(p, tft);
            break;
        case Style::Stars:
            frameStarsIn(p.stars, Preview::STAR_COUNT, tft, p.area, Rect{0, 0, 0, 0}, 14);
            break;
        default:
            break;
    }
    tft.resetViewport();
}

}   // namespace Savers
