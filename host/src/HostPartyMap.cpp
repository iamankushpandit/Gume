// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The pin drop: the television names a place, everybody taps where they
 * think it is on the world map on their phone, and the closest pins win.
 * The map is the console's own (PartyWorldMap.h, also served to the phones
 * as /map.svg by HostPartyMapSvg()), so the game needs no internet. */
#include "HostPartyGame.h"
#include "PartyContent.h"
#include "PartyRules.h"
#include "PartyWorldMap.h"
#include "PinLabels.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace HostParty {

/* The map's frame, shared with the phone's: equirectangular, and Antarctica
 * left off, which no question asks about and which would take a third of
 * the height. */
constexpr float LAT_TOP = 84.f, LAT_BOTTOM = -58.f;

std::string mapSvg() {
    std::string s;
    char buf[64];
    std::snprintf(buf, sizeof buf, "<svg xmlns='http://www.w3.org/2000/svg' viewBox='-180 %d 360 %d'>",
                  static_cast<int>(-LAT_TOP), static_cast<int>(LAT_TOP - LAT_BOTTOM));
    s = buf;
    s += "<rect x='-180' y='-90' width='360' height='180' fill='#173a5e'/><path fill='#4e8a4a' stroke='#2f5c2e' "
         "stroke-width='0.25' d='";
    for (int r = 0; r < PartyWorld::RING_COUNT; ++r) {
        const PartyWorld::Ring& ring = PartyWorld::RINGS[r];
        if (std::string(PartyWorld::COUNTRIES[ring.country].iso) == "AQ") continue;
        for (int k = 0; k < ring.count; ++k) {
            const PartyWorld::Point& p = PartyWorld::POINTS[ring.start + k];
            std::snprintf(buf, sizeof buf, "%c%.1f %.1f", k ? 'L' : 'M', p.lon / 10.0, -p.lat / 10.0);
            s += buf;
        }
        s += "Z";
    }
    return s + "'/></svg>";
}

namespace {

using HostStage::Align;
using HostStage::Canvas;

constexpr int ROUNDS = 6;
constexpr uint32_t AIM_MS = 25000;
constexpr uint32_t REVEAL_MS = 8000;

/* A country is asked by its English name from the world map and drawn as
 * Lang::tr(name). Most of those names are already translated, because the
 * flag games ask for them; these few are asked only here, so they are
 * marked for the translation tools here. Nothing reads this table: the
 * lookup is by the name itself. */
constexpr const char* EXTRA_COUNTRIES[] = {
    Lang::key("United States of America"), Lang::key("Greenland"), Lang::key("Côte d'Ivoire"),
    Lang::key("New Caledonia"),            Lang::key("Taiwan"),
};
static_assert(sizeof EXTRA_COUNTRIES / sizeof EXTRA_COUNTRIES[0] == 5, "the countries only Pin drop names");

struct Target { std::string name; float lat, lon; };

class MapGame : public Game {
public:
    const char* id() const override { return "map"; }
    const char* title() const override { return Lang::key("Pin drop"); }
    const char* howTo() const override {
        return Lang::key("A place comes up on the TV. Tap where you think it is on the map on your phone. The "
                         "closest pins win.");
    }

    void start(Ctx& ctx) override {
        round_ = 0;
        used_.clear();
        nextRound(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (verb != "pin" || phase_ != Phase::Aim || seat < 0 || seat >= PartyRules::MAX || placed_[seat]) return;
        char* end = nullptr;
        const double lon = std::strtod(arg.c_str(), &end);
        const double lat = std::strtod(end, nullptr);
        if (!(lon >= -180 && lon <= 180 && lat >= LAT_BOTTOM - 1 && lat <= LAT_TOP + 1)) return;
        placed_[seat] = true;
        pinLat_[seat] = static_cast<float>(lat);
        pinLon_[seat] = static_cast<float>(lon);
        ctx.changed();
        bool all = true;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (ctx.connected(s) && !placed_[s]) all = false;
        }
        if (all) reveal(ctx);
    }

    void tick(Ctx& ctx) override {
        if (phase_ == Phase::Aim && ctx.now >= until_) reveal(ctx);
        else if (phase_ == Phase::Reveal && ctx.now >= until_) nextRound(ctx);
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Aim) reveal(ctx);
        else if (phase_ == Phase::Reveal) nextRound(ctx);
    }

    std::string status(const Ctx& ctx) const override {
        std::string s = fmt(Lang::tr("Round %d of %d"), round_, ROUNDS);
        if (phase_ == Phase::Aim) s += "   " + fmt(Lang::tr("%d s"), secondsLeft(ctx.now, until_));
        return s;
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        const bool mine = seat >= 0 && seat < PartyRules::MAX;
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Aim ? "aim" : "reveal") + "\"";
        j += ",\"prompt\":" + jsonText(prompt());
        j += ",\"sec\":" + std::to_string(secondsLeft(ctx.now, until_));
        j += ",\"placed\":" + std::string(mine && placed_[seat] ? "true" : "false");
        if (phase_ == Phase::Reveal && mine) {
            j += ",\"km\":" + std::to_string(placed_[seat] ? static_cast<int>(km_[seat]) : -1);
            j += ",\"got\":" + std::to_string(got_[seat]);
            j += ",\"lat\":" + std::to_string(target_.lat) + ",\"lon\":" + std::to_string(target_.lon);
            /* The same, said in the console's language. */
            const std::string got = "  +" + std::to_string(got_[seat]);
            const int km = static_cast<int>(km_[seat]);
            j += ",\"result\":" + jsonText(!placed_[seat] ? std::string(Lang::tr("No pin this round."))
                                           : km < 10       ? Lang::tr("Spot on!") + got
                                                           : fmt(Lang::tr("%d km away."), km) + got);
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const float promptH = h * 0.16f;
        c.text(x + w / 2, y + promptH * 0.72f, prompt(), promptH * 0.5f, HostStage::INK,
               Align::Centre, w * 0.95f);
        /* The map: as large as fits below the prompt, its own shape. */
        const float aspect = 360.f / (LAT_TOP - LAT_BOTTOM);
        float mh = h - promptH - h * 0.02f, mw = mh * aspect;
        if (mw > w) {
            mw = w;
            mh = mw / aspect;
        }
        mx_ = x + (w - mw) / 2;
        my_ = y + promptH;
        mw_ = mw;
        mh_ = mh;
        drawMap(c);
        if (phase_ == Phase::Aim) {
            /* Who has pinned, not where: the pins are a surprise. */
            std::string who;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (!ctx.room.valid(s) || !placed_[s]) continue;
                who += (who.empty() ? "" : ", ") + std::string(ctx.name(s));
            }
            if (!who.empty()) c.text(mx_ + mw_ / 2, my_ + mh_ - mh_ * 0.04f, fmt(Lang::tr("Pinned: %s"), who.c_str()),
                                     mh_ * 0.06f, HostStage::INK, Align::Centre, mw_ * 0.9f);
            return;
        }
        float tx, ty;
        project(target_.lat, target_.lon, tx, ty);
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.room.valid(s) || !placed_[s]) continue;
            float px, py;
            project(pinLat_[s], pinLon_[s], px, py);
            c.line(px, py, tx, ty, mh_ * 0.008f, 0xC0FFFFFF);
        }
        /* Every label is laid out before any is drawn, so two pins close
         * together never put one label over another (PinLabels.h). */
        const float r = mh_ * 0.022f, cap = mh_ * 0.045f;
        const float padX = cap * 0.35f, ascent = cap * 1.2f, descent = cap * 0.45f;
        std::vector<int> seats;
        std::vector<std::string> labels;
        std::vector<PinLabels::Pin> pins;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.room.valid(s) || !placed_[s]) continue;
            float px, py;
            project(pinLat_[s], pinLon_[s], px, py);
            labels.push_back(std::string(ctx.name(s)) + " " + kmText(km_[s]) + "  +" + std::to_string(got_[s]));
            pins.push_back(PinLabels::Pin{px, py, c.textWidth(labels.back(), cap) + 2 * padX, ascent + descent});
            seats.push_back(s);
        }
        const std::vector<PinLabels::Placed> at =
            PinLabels::place(pins, r * 1.3f, tx, ty, mh_ * 0.042f, PinLabels::Box{mx_, my_, mw_, mh_});
        for (size_t i = 0; i < pins.size(); ++i) {
            if (!at[i].leader) continue;
            float ex, ey;
            PinLabels::leaderEnd(at[i].box, pins[i].x, pins[i].y, ex, ey);
            c.line(pins[i].x, pins[i].y, ex, ey, mh_ * 0.006f, HostStage::seatColour(seats[i]));
        }
        for (size_t i = 0; i < pins.size(); ++i) {
            c.disc(pins[i].x, pins[i].y, r * 1.3f, HostStage::GROUND);
            c.disc(pins[i].x, pins[i].y, r, HostStage::seatColour(seats[i]));
        }
        c.ring(tx, ty, mh_ * 0.03f, mh_ * 0.012f, HostStage::ACCENT);
        c.disc(tx, ty, mh_ * 0.01f, HostStage::ACCENT);
        for (size_t i = 0; i < pins.size(); ++i) {
            const PinLabels::Box& b = at[i].box;
            c.roundRect(b.x, b.y, b.w, b.h, cap * 0.3f, HostStage::GROUND);
            c.text(b.x + padX, b.y + ascent, labels[i], cap, HostStage::INK);
        }
    }

private:
    enum class Phase : uint8_t { Aim, Reveal, Done };

    static std::string kmText(double km) {
        if (km < 10) return Lang::tr("spot on");
        return fmt(Lang::tr("%d km"), static_cast<int>(km + 0.5));
    }

    /* The question, in the console's language: the place is kept in
     * English, as the map and PartyContent name it, and translated here. */
    std::string prompt() const { return fmt(Lang::tr("Where is %s?"), Lang::tr(target_.name.c_str())); }

    void project(float lat, float lon, float& px, float& py) const {
        px = mx_ + (lon + 180.f) / 360.f * mw_;
        py = my_ + (LAT_TOP - std::clamp(lat, LAT_BOTTOM, LAT_TOP)) / (LAT_TOP - LAT_BOTTOM) * mh_;
    }

    /* The sea and the land, drawn once for a size and copied after that. */
    void drawMap(Canvas& c) {
        const int u = c.unit();
        const int X = static_cast<int>(mx_ * u), Y = static_cast<int>(my_ * u);
        const int W = static_cast<int>(mw_ * u), H = static_cast<int>(mh_ * u);
        std::vector<uint32_t>& px = c.raw();
        if (baseW_ != W || baseH_ != H || baseX_ != X || baseY_ != Y || baseFor_ != c.realW()) {
            c.rect(mx_, my_, mw_, mh_, HostStage::SEA);
            std::vector<float> pts;
            for (int r = 0; r < PartyWorld::RING_COUNT; ++r) {
                const PartyWorld::Ring& ring = PartyWorld::RINGS[r];
                if (std::string(PartyWorld::COUNTRIES[ring.country].iso) == "AQ") continue;
                pts.clear();
                for (int k = 0; k < ring.count; ++k) {
                    const PartyWorld::Point& p = PartyWorld::POINTS[ring.start + k];
                    float qx, qy;
                    project(p.lat / 10.f, p.lon / 10.f, qx, qy);
                    pts.push_back(qx);
                    pts.push_back(qy);
                }
                c.polygon(pts.data(), ring.count, HostStage::LAND);
                c.outline(pts.data(), ring.count, 0.35f, HostStage::COAST);
            }
            base_.resize(static_cast<size_t>(W) * H);
            for (int j = 0; j < H; ++j) {
                for (int i = 0; i < W; ++i) base_[j * W + i] = px[(Y + j) * c.realW() + X + i];
            }
            baseW_ = W;
            baseH_ = H;
            baseX_ = X;
            baseY_ = Y;
            baseFor_ = c.realW();
            return;
        }
        for (int j = 0; j < H; ++j) {
            std::copy(base_.begin() + j * W, base_.begin() + (j + 1) * W, px.begin() + (Y + j) * c.realW() + X);
        }
    }

    void nextRound(Ctx& ctx) {
        if (round_ >= ROUNDS) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        ++round_;
        /* Countries and landmarks by turns, never the same one twice. */
        for (int tries = 0; tries < 200; ++tries) {
            Target t;
            if (round_ % 2 == 1) {
                const PartyWorld::Country& k =
                    PartyWorld::COUNTRIES[ctx.rng() % static_cast<unsigned>(PartyWorld::COUNTRY_COUNT)];
                if (k.rank > 3 || std::string(k.name).find('.') != std::string::npos ||
                    std::string(k.iso) == "AQ")
                    continue;
                t = Target{k.name, k.labelLat / 10.f, k.labelLon / 10.f};
            } else {
                const PartyContent::Place& p =
                    PartyContent::PLACES[ctx.rng() % static_cast<unsigned>(PartyContent::PLACE_COUNT)];
                t = Target{p.name, p.lat, p.lon};
            }
            if (std::find(used_.begin(), used_.end(), t.name) != used_.end()) continue;
            used_.push_back(t.name);
            target_ = t;
            break;
        }
        std::fill(placed_, placed_ + PartyRules::MAX, false);
        std::fill(got_, got_ + PartyRules::MAX, 0);
        phase_ = Phase::Aim;
        until_ = ctx.now + AIM_MS;
        ctx.changed();
    }

    void reveal(Ctx& ctx) {
        for (int s = 0; s < PartyRules::MAX; ++s) {
            km_[s] = placed_[s] ? PartyRules::distanceKm(pinLat_[s], pinLon_[s], target_.lat, target_.lon) : 0;
        }
        PartyRules::pinPoints(km_, placed_, got_);
        for (int s = 0; s < PartyRules::MAX; ++s) ctx.points[s] += got_[s];
        phase_ = Phase::Reveal;
        until_ = ctx.now + REVEAL_MS;
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int round_ = 0;
    uint32_t until_ = 0;
    Target target_{"", 0, 0};
    std::vector<std::string> used_;
    bool placed_[PartyRules::MAX] = {};
    float pinLat_[PartyRules::MAX] = {}, pinLon_[PartyRules::MAX] = {};
    double km_[PartyRules::MAX] = {};
    int got_[PartyRules::MAX] = {};
    float mx_ = 0, my_ = 0, mw_ = 1, mh_ = 1;
    std::vector<uint32_t> base_;
    int baseW_ = 0, baseH_ = 0, baseX_ = 0, baseY_ = 0, baseFor_ = 0;
};

}   // namespace

Game& mapGame() {
    static MapGame g;
    return g;
}

}   // namespace HostParty
