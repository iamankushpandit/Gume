// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The number race: the television shows a sum and every phone the same four
 * answers. Each player has one try; the first right answer scores most, so
 * it is quick mental arithmetic against the room. The sums go from adding
 * within twenty to the times tables and two-digit sums as the game goes on.
 * The rules are PartyRules::makeSum and PartyRules::Race. */
#include "HostPartyGame.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cstdlib>

namespace HostParty {
namespace {

using HostStage::Align;
using HostStage::Canvas;

constexpr int QUESTIONS = 8;
constexpr uint32_t ANSWER_MS = 15000;
constexpr uint32_t REVEAL_MS = 5000;

class RaceGame : public Game {
public:
    const char* id() const override { return "race"; }
    const char* title() const override { return Lang::key("Number race"); }
    const char* howTo() const override {
        return Lang::key("A sum on the TV, four answers on your phone. One try each: the first right answer scores the "
                         "most.");
    }

    void start(Ctx& ctx) override {
        question_ = 0;
        next(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ != Phase::Answer || verb != "opt" || arg.empty()) return;
        const PartyRules::Race::Try t = race_.answer(seat, std::atoi(arg.c_str()));
        if (t == PartyRules::Race::Try::Again) return;
        ctx.changed();
        bool all = false;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.connected(s)) continue;
            all = true;
            if (!race_.tried(s)) return;
        }
        if (all) reveal(ctx);
    }

    void tick(Ctx& ctx) override {
        if (ctx.now >= until_) skip(ctx);
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Answer) reveal(ctx);
        else if (phase_ == Phase::Reveal) next(ctx);
    }

    std::string status(const Ctx& ctx) const override {
        std::string s = fmt(Lang::tr("Sum %d of %d"), question_, QUESTIONS);
        if (phase_ == Phase::Answer) s += "   " + fmt(Lang::tr("%d s"), secondsLeft(ctx.now, until_));
        return s;
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Answer ? "answer" : "reveal") + "\"";
        j += ",\"q\":" + jsonText(text()) + ",\"n\":" + std::to_string(question_);
        j += ",\"sec\":" + std::to_string(secondsLeft(ctx.now, until_));
        j += ",\"done\":" + std::string(race_.tried(seat) ? "true" : "false");
        j += ",\"choice\":" + std::to_string(race_.choiceOf(seat));
        j += ",\"opts\":[";
        for (int i = 0; i < 4; ++i) j += (i ? "," : "") + std::to_string(sum_.options[i]);
        j += "]";
        /* Whether the press was right is the phone's to know at once; which
         * one was right, everybody's once the sum is over. */
        if (race_.tried(seat)) j += ",\"right\":" + std::string(race_.placeOf(seat) >= 0 ? "true" : "false");
        if (phase_ == Phase::Reveal) {
            j += ",\"answer\":" + std::to_string(sum_.right) + ",\"got\":" + std::to_string(race_.pointsOf(seat));
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const float cap = h * 0.17f;
        c.text(x + w / 2, y + h * 0.27f, text(), cap, HostStage::INK, Align::Centre, w * 0.9f);
        /* The four answers, as the phones lay them out. */
        const float gap = w * 0.02f, cw = (w * 0.7f - gap) / 2, ch = h * 0.22f;
        const float left = x + (w - 2 * cw - gap) / 2, top = y + h * 0.36f;
        const bool shown = phase_ == Phase::Reveal;
        for (int i = 0; i < 4; ++i) {
            const float cx = left + (i % 2) * (cw + gap), cy = top + (i / 2) * (ch + gap);
            const bool right = shown && i == sum_.right;
            c.roundRect(cx, cy, cw, ch, ch * 0.2f, right ? HostStage::GOOD : HostStage::CARD);
            c.text(cx + ch * 0.25f, cy + ch * 0.68f, std::string(1, static_cast<char>('A' + i)), ch * 0.32f,
                   right ? HostStage::GROUND : HostStage::DIM);
            c.text(cx + cw / 2, cy + ch * 0.7f, std::to_string(sum_.options[i]), ch * 0.45f,
                   right ? HostStage::GROUND : HostStage::INK, Align::Centre);
            if (!shown) continue;
            /* Who chose it, in their colours. */
            float dx = cx + cw - ch * 0.25f;
            for (int s = PartyRules::MAX - 1; s >= 0; --s) {
                if (!ctx.room.valid(s) || race_.choiceOf(s) != i) continue;
                c.disc(dx, cy + ch * 0.5f, ch * 0.13f, HostStage::seatColour(s));
                dx -= ch * 0.32f;
            }
        }
        const float foot = y + h * 0.95f, fcap = h * 0.06f;
        if (!shown) {
            int asked = 0, tried = 0;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (!ctx.connected(s)) continue;
                ++asked;
                tried += race_.tried(s) ? 1 : 0;
            }
            c.text(x + w / 2, foot, fmt(Lang::tr("%d of %d answered"), tried, asked), fcap, HostStage::DIM,
                   Align::Centre, w * 0.95f);
            return;
        }
        std::string line;
        for (int place = 0; place < 3; ++place) {
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (ctx.room.valid(s) && race_.placeOf(s) == place) {
                    line += (line.empty() ? "" : "   ") + std::string(ctx.name(s)) + " +" +
                            std::to_string(race_.pointsOf(s));
                }
            }
        }
        /* The names and points are the players' own and need no words. */
        c.text(x + w / 2, foot,
               line.empty() ? std::string(Lang::tr("Nobody got this one")) : fmt(Lang::tr("Fastest: %s"), line.c_str()),
               fcap, line.empty() ? HostStage::DIM : HostStage::ACCENT, Align::Centre, w * 0.95f);
    }

private:
    enum class Phase : uint8_t { Answer, Reveal, Done };

    /* "7 x 5 = ?" with a real times sign, in UTF-8, which the television
     * and the phones both draw. Signs and digits: nothing to translate. */
    std::string text() const {
        const std::string op = sum_.op == 'x' ? "\xC3\x97" : sum_.op == '-' ? "-" : "+";
        return std::to_string(sum_.a) + " " + op + " " + std::to_string(sum_.b) + " = ?";
    }

    void next(Ctx& ctx) {
        if (question_ >= QUESTIONS) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        sum_ = PartyRules::makeSum(question_ * PartyRules::RACE_LEVELS / QUESTIONS, ctx.rng);
        ++question_;
        race_.reset(sum_.right);
        phase_ = Phase::Answer;
        until_ = ctx.now + ANSWER_MS;
        ctx.changed();
    }

    void reveal(Ctx& ctx) {
        for (int s = 0; s < PartyRules::MAX; ++s) ctx.points[s] += race_.pointsOf(s);
        phase_ = Phase::Reveal;
        until_ = ctx.now + REVEAL_MS;
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int question_ = 0;
    uint32_t until_ = 0;
    PartyRules::Sum sum_;
    PartyRules::Race race_;
};

}   // namespace

Game& raceGame() {
    static RaceGame g;
    return g;
}

}   // namespace HostParty
