// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CircuitsGame.h"
#include "CircuitsLayout.h"
#include "ui/Lang.h"

/* Every pixel of Circuits. One rule holds the screen together: drawEdge()
 * paints the whole box of the part on an edge and both its leads, so it can
 * be run again whenever that edge's picture changes and nothing ever has to
 * be erased first. */

namespace {
namespace CC = CircuitsCourse;
namespace CL = CircuitsLayout;
using Circuit::EDGES;
using Circuit::Part;
using Lang::tr;
using Lang::trc;

/* Colour exemption: these are the subject, the way the primaries are Color
 * Mix's -- a lit bulb is yellow and a live wire is warm on every theme, and
 * each is a fill or a line, never something to be read. */
constexpr uint16_t GLOW_BRIGHT = 0xFFE0;
constexpr uint16_t GLOW_DIM = 0xA3A0;
constexpr uint16_t LIVE = 0xFD20;
constexpr uint16_t COIN = 0xFE60;
constexpr uint16_t NAIL = 0xA534;
constexpr uint16_t ERASER = 0xFB56;
constexpr uint16_t ERASER_BAND = 0x4C9F;
constexpr uint16_t STICK = 0x9A85;

constexpr int16_t SOCKET_RADIUS = 4;
/* A part is drawn this far along its edge at most, inside a socket's rim. */
constexpr int16_t REACH = CL::HALF_ALONG - 1;

/* A drawing surface turned to lie along an edge: `a` runs along it from the
 * middle, `b` across it. */
struct Along {
    Ui::Renderer& tft;
    bool across;
    int16_t cx;
    int16_t cy;

    int16_t x(int16_t a, int16_t b) const { return static_cast<int16_t>(cx + (across ? a : b)); }
    int16_t y(int16_t a, int16_t b) const { return static_cast<int16_t>(cy + (across ? b : a)); }
    void box(int16_t a0, int16_t a1, int16_t b0, int16_t b1, uint16_t colour) const {
        if (across) {
            tft.fillRect(cx + a0, cy + b0, a1 - a0 + 1, b1 - b0 + 1, colour);
        } else {
            tft.fillRect(cx + b0, cy + a0, b1 - b0 + 1, a1 - a0 + 1, colour);
        }
    }
    /* A wire: three pixels thick. */
    void bar(int16_t a0, int16_t a1, uint16_t colour) const { box(a0, a1, -1, 1, colour); }
    void line(int16_t a0, int16_t b0, int16_t a1, int16_t b1, uint16_t colour) const {
        tft.drawLine(x(a0, b0), y(a0, b0), x(a1, b1), y(a1, b1), colour);
    }
};

void drawBulb(const Along& d, uint8_t glow, uint16_t wire, uint16_t ground) {
    d.bar(-REACH, -9, wire);
    d.bar(9, REACH, wire);
    const uint16_t fill = glow == Circuit::GLOW_BRIGHT ? GLOW_BRIGHT
                        : glow == Circuit::GLOW_DIM ? GLOW_DIM : ground;
    d.tft.fillCircle(d.cx, d.cy, 8, fill);
    d.tft.drawCircle(d.cx, d.cy, 8, Ui::text());
    if (glow == Circuit::GLOW_BLOWN) {
        d.line(-4, -4, 4, 4, Ui::error());
        d.line(-4, 4, 4, -4, Ui::error());
        return;
    }
    /* The filament, in the ink that reads on what the glass is showing. */
    const uint16_t ink = glow == Circuit::GLOW_OFF ? Ui::text() : Ui::onFill(fill);
    d.line(-4, 2, -2, -3, ink);
    d.line(-2, -3, 0, 2, ink);
    d.line(0, 2, 2, -3, ink);
    d.line(2, -3, 4, 2, ink);
    if (glow == Circuit::GLOW_BRIGHT) {
        for (int8_t sa = -1; sa <= 1; sa += 2) {
            for (int8_t sb = -1; sb <= 1; sb += 2) {
                d.line(sa * 8, sb * 8, sa * 10, sb * 10, GLOW_BRIGHT);
            }
        }
    }
}

void drawSwitch(const Along& d, bool closed, uint16_t wire) {
    d.bar(-REACH, -8, wire);
    d.bar(8, REACH, wire);
    if (closed) {
        d.bar(-8, 8, wire);
    } else {
        d.line(-8, 0, 6, -9, Ui::text());
        d.line(-8, -1, 6, -10, Ui::text());
    }
    d.tft.fillCircle(d.x(-8, 0), d.y(-8, 0), 2, Ui::text());
    d.tft.fillCircle(d.x(8, 0), d.y(8, 0), 2, Ui::text());
}

/* The long thin plate is the + end, and says so. */
void drawCell(const Along& d, bool plusFirst, uint16_t wire) {
    const int8_t s = plusFirst ? 1 : -1;
    d.bar(-REACH, -5, wire);
    d.bar(5, REACH, wire);
    if (plusFirst) {
        d.box(-4, -3, -9, 9, Ui::text());
        d.box(2, 4, -5, 5, Ui::text());
    } else {
        d.box(3, 4, -9, 9, Ui::text());
        d.box(-4, -2, -5, 5, Ui::text());
    }
    const int16_t pa = static_cast<int16_t>(-9 * s);
    d.line(pa - 2, -8, pa + 2, -8, Ui::text());
    d.line(pa, -10, pa, -6, Ui::text());
}

void drawLettered(const Along& d, const char* text, uint16_t ground) {
    d.tft.setTextDatum(MC_DATUM);
    d.tft.setTextColor(Ui::text(), ground);
    d.tft.drawString(text, d.cx, d.cy + 1, 1);
    d.tft.setTextDatum(TL_DATUM);
}

void drawPart(const Along& d, Part part, uint8_t glow, bool closed, uint16_t wire,
              uint16_t ground) {
    char digits[4];
    switch (part) {
        case Part::Wire:
            d.bar(-REACH, REACH, wire);
            break;
        case Part::Bulb:
            drawBulb(d, glow, wire, ground);
            break;
        case Part::Switch:
            drawSwitch(d, closed, wire);
            break;
        case Part::Cell:
        case Part::CellRev:
            drawCell(d, part == Part::Cell, wire);
            break;
        case Part::Meter:
            d.bar(-REACH, -10, wire);
            d.bar(10, REACH, wire);
            d.tft.fillCircle(d.cx, d.cy, 9, ground);
            d.tft.drawCircle(d.cx, d.cy, 9, Ui::text());
            drawLettered(d, "A", ground);
            break;
        case Part::Coin:
            d.bar(-REACH, -8, wire);
            d.bar(8, REACH, wire);
            d.tft.fillCircle(d.cx, d.cy, 7, COIN);
            d.tft.drawCircle(d.cx, d.cy, 7, Ui::text());
            d.tft.drawCircle(d.cx, d.cy, 4, Ui::shade(COIN, 70));
            break;
        case Part::Nail:
            d.bar(-REACH, -12, wire);
            d.bar(12, REACH, wire);
            d.box(-11, 11, -1, 1, NAIL);
            d.box(-11, -9, -4, 4, NAIL);
            break;
        case Part::Eraser:
            d.bar(-REACH, -11, wire);
            d.bar(11, REACH, wire);
            d.box(-10, 10, -5, 5, ERASER);
            d.box(-10, -4, -5, 5, ERASER_BAND);
            break;
        case Part::Stick:
            d.bar(-REACH, -13, wire);
            d.bar(13, REACH, wire);
            d.box(-12, 12, -3, 3, STICK);
            d.box(-12, -11, -3, 3, Ui::shade(STICK, 70));
            break;
        case Part::Gap:
            /* An empty socket: the two contacts a part would bridge. */
            d.tft.fillCircle(d.x(-8, 0), d.y(-8, 0), 2, Ui::muted());
            d.tft.fillCircle(d.x(8, 0), d.y(8, 0), 2, Ui::muted());
            break;
        case Part::None:
            break;
        default:
            /* A resistor: a box with its ohms in it. */
            d.bar(-REACH, -12, wire);
            d.bar(12, REACH, wire);
            d.box(-11, 11, -7, 7, Ui::text());
            d.box(-10, 10, -6, 6, ground);
            snprintf(digits, sizeof(digits), "%u", static_cast<unsigned>(Circuit::resistorOhms(part)));
            drawLettered(d, digits, ground);
            break;
    }
}
}  // namespace

uint16_t CircuitsGame::wireColour(uint8_t edge) const {
    const Circuit::Sim* sim = shown();
    if (sim == nullptr || !sim->live(edge)) return Ui::text();
    return sim->shorted ? Ui::error() : LIVE;
}

/* Everything about an edge's picture, so that it is repainted exactly when
 * the picture changes. Never zero, which is what a stale tracker holds. */
uint16_t CircuitsGame::edgeCode(uint8_t edge) const {
    const Circuit::Sim* sim = shown();
    uint16_t code = static_cast<uint16_t>(0x8000 | static_cast<uint8_t>(q_.board.part[edge]));
    if (sim != nullptr) {
        code |= static_cast<uint16_t>(sim->glow[edge] << 5);
        if (sim->live(edge)) code |= sim->shorted ? 0x180 : 0x80;
    }
    if (switchesClosed()) code |= 0x200;
    return code;
}

void CircuitsGame::drawEdge(Ui::Renderer& tft, uint8_t edge) const {
    const Part part = q_.board.part[edge];
    if (part == Part::None) return;
    const CL::EdgeBox box = CL::edgeBox(edge);
    const Along d{tft, box.across, box.cx, box.cy};
    const uint16_t wire = wireColour(edge);
    /* The junctions keep their own three pixels: see drawJunctions(). */
    const int16_t reach = static_cast<int16_t>(box.half - 2);
    if (part == Part::Wire && !q_.board.slot[edge]) {
        d.bar(-reach, reach, wire);
        return;
    }
    const Rect r = CL::partRect(edge);
    uint16_t ground = Ui::bg();
    if (q_.board.slot[edge]) {
        ground = Ui::surface();
        tft.fillRoundRect(r.x, r.y, r.w, r.h, SOCKET_RADIUS, ground);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, SOCKET_RADIUS, Ui::outline());
    } else {
        tft.fillRect(r.x, r.y, r.w, r.h, ground);
    }
    /* A socket keeps its rim; a soldered part's lead runs right up to it. */
    d.bar(-reach, q_.board.slot[edge] ? -CL::HALF_ALONG - 1 : -CL::HALF_ALONG, wire);
    d.bar(CL::HALF_ALONG, reach, wire);
    const Circuit::Sim* sim = shown();
    drawPart(d, part, sim != nullptr ? sim->glow[edge] : Circuit::GLOW_OFF, switchesClosed(),
             wire, ground);
}

/* Each junction is three pixels square, live when anything meeting at it is. */
void CircuitsGame::drawJunctions(Ui::Renderer& tft) const {
    bool used[Circuit::NODES] = {};
    bool live[Circuit::NODES] = {};
    const Circuit::Sim* sim = shown();
    for (uint8_t e = 0; e < EDGES; ++e) {
        if (q_.board.part[e] == Part::None) continue;
        const uint8_t ends[2] = {Circuit::edgeA(e), Circuit::edgeB(e)};
        for (uint8_t node : ends) {
            used[node] = true;
            if (sim != nullptr && sim->live(e)) live[node] = true;
        }
    }
    for (uint8_t node = 0; node < Circuit::NODES; ++node) {
        if (!used[node]) continue;
        const uint16_t colour = !live[node] ? Ui::text() : sim->shorted ? Ui::error() : LIVE;
        tft.fillRect(CL::nodeX(node % Circuit::COLS) - 1, CL::nodeY(node / Circuit::COLS) - 1,
                     3, 3, colour);
    }
}

/* The battery's voltage beside it, once the course has started counting
 * volts: above an edge that runs across, beside one that runs down -- on the
 * inside for the last column, where the tray is. */
void CircuitsGame::drawVolts(Ui::Renderer& tft) const {
    if (!CC::showsVolts(questionLevel_)) return;
    char buf[8];   // "%uV": the unit's symbol, not a word
    tft.setTextColor(Ui::muted(), Ui::bg());
    for (uint8_t e = 0; e < EDGES; ++e) {
        if (q_.board.slot[e] || !Circuit::isCell(q_.board.part[e])) continue;
        const CL::EdgeBox box = CL::edgeBox(e);
        snprintf(buf, sizeof(buf), "%uV", static_cast<unsigned>(q_.board.volts));
        if (box.across) {
            tft.setTextDatum(MC_DATUM);
            tft.drawString(buf, box.cx, box.cy - CL::VOLTS_OFF, 1);
        } else if (box.cx + CL::VOLTS_OFF + 20 > CL::BOARD_RECT.x + CL::BOARD_RECT.w) {
            tft.setTextDatum(MR_DATUM);
            tft.drawString(buf, box.cx - CL::HALF_ACROSS - 4, box.cy, 1);
        } else {
            tft.setTextDatum(ML_DATUM);
            tft.drawString(buf, box.cx + CL::HALF_ACROSS + 4, box.cy, 1);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

void CircuitsGame::drawTrayButton(Ui::Renderer& tft, uint8_t index) const {
    const Rect r = CL::trayRect(index);
    const bool picked = index == selected_;
    const uint16_t fill = picked ? Ui::panel() : Ui::surface();
    tft.fillRoundRect(r.x, r.y, r.w, r.h, SOCKET_RADIUS, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, SOCKET_RADIUS, picked ? Ui::accent() : Ui::outline());
    if (picked) {
        tft.drawRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, SOCKET_RADIUS, Ui::accent());
    }
    const Part part = q_.tray[index];
    const Along d{tft, true, static_cast<int16_t>(r.x + CL::HALF_ALONG + 1),
                  static_cast<int16_t>(r.y + r.h / 2)};
    drawPart(d, part, Circuit::GLOW_OFF, false, Ui::text(), fill);
    tft.setTextColor(Ui::text(), fill);
    tft.setTextDatum(ML_DATUM);
    const char* name = part == Part::Switch      ? Lang::trc("a part's button", "Switch")
                       : Circuit::isCell(part) ? Lang::trc("a part's button", "Cell")
                       : part == Part::Bulb     ? Lang::trc("a part's button", "Bulb")
                       : part == Part::Eraser   ? Lang::trc("a part's button", "Eraser")
                                               : tr(CC::partName(part));
    /* Three pixels from the picture. A long word begins up to two nearer, so
     * that it keeps off the frame, which is two pixels thick while picked. */
    constexpr int16_t NEAREST = 2 * CL::HALF_ALONG + 2;
    constexpr int16_t INSIDE = CL::TRAY_W - 2;
    static_assert(INSIDE - NEAREST == CC::TRAY_NAME_ROOM, "the room the test measures names against is not the button's");
    int16_t at = static_cast<int16_t>(INSIDE - tft.textWidth(name, Ui::Type::Caption));
    if (at > NEAREST + 2) at = NEAREST + 2;
    if (at < NEAREST) at = NEAREST;
    tft.drawString(name, r.x + at, d.cy + 1, Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}

void CircuitsGame::drawPower(Ui::Renderer& tft) const {
    const Rect& r = CL::POWER_RECT;
    const bool on = phase_ == Phase::Powered;
    const uint16_t fill = on ? Ui::success() : Ui::accent();
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
    tft.setTextColor(Ui::onFill(fill), fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(on ? tr("ON") : trc("a switch", "Power"), r.x + r.w / 2, r.y + r.h / 2, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

/* One card of a lesson: the part as the board draws it, on a length of wire,
 * with its name and what it does. */
void CircuitsGame::drawCard(Ui::Renderer& tft) const {
    const CC::Lesson& lesson = CC::lessonOf(questionLevel_);
    const CC::Card& card = lesson.cards[card_ < lesson.count ? card_ : 0];
    char buf[72];

    snprintf(buf, sizeof(buf), tr("Meet the parts  %u/%u"), static_cast<unsigned>(card_ + 1),
             static_cast<unsigned>(lesson.count));
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(buf, CL::LINE_RECT.x + CL::LINE_RECT.w / 2, CL::LINE_RECT.y + CL::LINE_RECT.h / 2, 2);

    const Rect& p = CL::CARD_PART_RECT;
    tft.fillRoundRect(p.x, p.y, p.w, p.h, SOCKET_RADIUS, Ui::surface());
    tft.drawRoundRect(p.x, p.y, p.w, p.h, SOCKET_RADIUS, Ui::outline());
    const Along d{tft, true, static_cast<int16_t>(p.x + p.w / 2), static_cast<int16_t>(p.y + p.h / 2)};
    const uint16_t wire = card.glow == Circuit::GLOW_OFF ? Ui::text() : LIVE;
    const int16_t lead = static_cast<int16_t>(p.w / 2 - 8);
    d.bar(-lead, -REACH - 1, wire);
    d.bar(REACH + 1, lead, wire);
    drawPart(d, card.part, card.glow, false, wire, Ui::surface());

    tft.setTextColor(Ui::text(), Ui::bg());
    /* Measured, not trusted: the English fits, a translation may not. */
    char fit[3 * (CC::MAX_CARD_TEXT + 1)];
    Ui::fitInto(tft, tr(card.name), fit, sizeof(fit), GAME_CANVAS_WIDTH - 8, Ui::Type::Display);
    tft.drawString(fit, GAME_CANVAS_WIDTH / 2, CL::CARD_NAME_Y, Ui::Type::Display);
    Ui::fitInto(tft, tr(card.does), fit, sizeof(fit), GAME_CANVAS_WIDTH - 8, Ui::Type::Text);
    tft.drawString(fit, GAME_CANVAS_WIDTH / 2, CL::CARD_TEXT_Y, Ui::Type::Text);
    Ui::fitInto(tft, tr(card.more), fit, sizeof(fit), GAME_CANVAS_WIDTH - 8, Ui::Type::Text);
    tft.drawString(fit, GAME_CANVAS_WIDTH / 2, CL::CARD_TEXT_Y + CL::CARD_TEXT_STEP, Ui::Type::Text);

    const Rect& r = CL::CARD_NEXT_RECT;
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::accent());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
    tft.setTextColor(Ui::onFill(Ui::accent()), Ui::accent());
    tft.drawString(card_ + 1 < lesson.count ? tr("Next") : tr("Build"), r.x + r.w / 2, r.y + r.h / 2, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

void CircuitsGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnHeader_ = false;
    drawnLine_ = false;
    drawnBoard_ = false;
    drawnTray_ = false;
    drawnCard_ = false;
}

void CircuitsGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    char buf[144];

    /* The level and its name, in the level-up colour over a new level's
     * first puzzle; and how the visit is going. */
    if (!drawnHeader_) {
        tft.fillRect(0, CL::HEADER_Y, GAME_CANVAS_WIDTH, CL::HEADER_H, Ui::bg());
        char tally[96];
        snprintf(tally, sizeof(tally), tr("%u/%u  Best %u"), static_cast<unsigned>(score_),
                 static_cast<unsigned>(attempts_), static_cast<unsigned>(bestStreak_));
        const int16_t to = static_cast<int16_t>(GAME_CANVAS_WIDTH - 8 - tft.textWidth(tally, Ui::Type::Text) - 4);
        CC::levelLine(questionLevel_, buf, sizeof(buf), Lang::tr);
        /* After its first puzzle the level's name gives way to the dots where
         * the two do not both fit. */
        const int16_t room = static_cast<int16_t>(to - LevelGoal::ROW_W - 7 - 8);
        if (!banner_ && tft.textWidth(buf, Ui::Type::Text) > room) {
            snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(questionLevel_));
        }
        tft.setTextColor(Ui::readOn(banner_ ? Ui::success() : Ui::text(), Ui::bg()), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        tft.drawString(buf, 8, CL::HEADER_Y + 2, Ui::Type::Text);
        const int16_t from = static_cast<int16_t>(8 + tft.textWidth(buf, Ui::Type::Text) + 7);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        tft.drawString(tally, GAME_CANVAS_WIDTH - 8, CL::HEADER_Y + 2, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        goal_.forget();
        goal_.between(tft, ladder_, announce_, from, to, CL::HEADER_Y + 2);
        drawnHeader_ = true;
    }

    /* A lesson has everything below the header; every card arrives by a full
     * repaint, so it is drawn once on a cleared screen. */
    if (phase_ == Phase::Learn) {
        if (!drawnCard_) {
            drawCard(tft);
            drawnCard_ = true;
        }
        return;
    }

    /* What to build, or what the powered circuit did. */
    if (!drawnLine_) {
        const Rect& r = CL::LINE_RECT;
        const uint16_t colour = lineKind_ == LineKind::Good ? Ui::success()
                              : lineKind_ == LineKind::Bad ? Ui::error()
                              : lineKind_ == LineKind::Told ? Ui::warning() : Ui::text();
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        if (lineKind_ == LineKind::Good || lineKind_ == LineKind::Bad) {
            CC::verdictLine(questionLevel_, verdict_, q_.goal, on_, buf, sizeof(buf), Lang::tr);
        } else {
            snprintf(buf, sizeof(buf), "%s", tr(line_));
        }
        char fit[sizeof(buf)];
        Ui::fitInto(tft, buf, fit, sizeof(fit), r.w, Ui::Type::Text);
        tft.drawString(fit, r.x + r.w / 2, r.y + r.h / 2, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        drawnLine_ = true;
    }

    /* A new puzzle is a new picture: its area is cleared once, here. */
    if (!drawnBoard_) {
        const Rect& r = CL::BOARD_RECT;
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        memset(drawnEdge_, 0, sizeof(drawnEdge_));
        drawVolts(tft);
        drawnBoard_ = true;
    }
    bool repainted = false;
    for (uint8_t e = 0; e < EDGES; ++e) {
        const uint16_t code = edgeCode(e);
        if (code == drawnEdge_[e]) continue;
        drawEdge(tft, e);
        drawnEdge_[e] = code;
        repainted = true;
    }
    if (repainted) drawJunctions(tft);

    if (!drawnTray_) {
        tft.fillRect(CL::TRAY_X, CL::TRAY_Y, CL::TRAY_W,
                     CL::POWER_RECT.y - CL::TRAY_Y, Ui::bg());
        for (uint8_t i = 0; i < q_.trayCount; ++i) drawTrayButton(tft, i);
        drawnTray_ = true;
        drawnSelected_ = selected_;
        drawnPower_ = 0xFF;
    } else if (drawnSelected_ != selected_) {
        if (drawnSelected_ < q_.trayCount) drawTrayButton(tft, drawnSelected_);
        const uint8_t was = drawnSelected_;
        drawnSelected_ = selected_;
        if (was != selected_) drawTrayButton(tft, selected_);
    }

    const uint8_t power = phase_ == Phase::Powered ? 1 : 0;
    if (power != drawnPower_) {
        drawPower(tft);
        drawnPower_ = power;
    }
}

#if GUME_HAS_NAV_KEYS
/* The selector's ring is drawn two pixels inside a socket, across the wire
 * that runs through it, so painting the socket's fill back would cut the
 * wire. Drawing the edge again puts back exactly what was there; the same
 * goes for a tray button and the part drawn on it. */
bool CircuitsGame::repaintUnderRing(AppContext& host, const Rect& box) {
    const int16_t mx = static_cast<int16_t>(box.x + box.w / 2);
    const int16_t my = static_cast<int16_t>(box.y + box.h / 2);
    if (phase_ == Phase::Learn) return false;
    for (uint8_t e = 0; e < EDGES; ++e) {
        if (q_.board.slot[e] && CL::partRect(e).contains(mx, my)) {
            drawEdge(host.display(), e);
            return true;
        }
    }
    for (uint8_t i = 0; i < q_.trayCount; ++i) {
        if (CL::trayRect(i).contains(mx, my)) {
            drawTrayButton(host.display(), i);
            return true;
        }
    }
    return false;
}
#endif
