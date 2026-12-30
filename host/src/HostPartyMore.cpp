// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Which is more?: the television shows two real things measured the same
 * way -- two heights, two weights, two rivers, two countries' people -- and
 * every phone picks the one that is more. The figures come up after, so the
 * room learns how much more. Right answers in a row score more. The rules
 * are PartyRules::fairPair and PartyRules::morePoints; the facts are
 * PartyContent::FACTS. */
#include "HostPartyGame.h"
#include "PartyContent.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace HostParty {
namespace {

using HostStage::Align;
using HostStage::Canvas;
using PartyContent::Measure;

constexpr int ROUNDS = 8;
constexpr uint32_t PICK_MS = 15000;
constexpr uint32_t REVEAL_MS = 10000;

/* The question, in English: Lang::tr() it where it is shown. */
const char* question(Measure m) {
    switch (m) {
        case Measure::Height: return Lang::key("Which is taller?");
        case Measure::Weight: return Lang::key("Which is heavier?");
        case Measure::Speed: return Lang::key("Which is faster?");
        case Measure::River: return Lang::key("Which river is longer?");
        case Measure::People: return Lang::key("Which country has more people?");
    }
    return Lang::key("Which is more?");
}

/* A number as a reader says it: "8,849", "5.5", "0.05". */
std::string number(double v) {
    char buf[32];
    if (v >= 1000) {
        const long n = std::lround(v);
        std::string s = std::to_string(n);
        for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), ",");
        return s;
    }
    std::snprintf(buf, sizeof buf, "%.3g", v);
    return buf;
}

/* `format`, translated, with the number written into its %s. */
std::string said(const char* format, double v) { return fmt(format, number(v).c_str()); }

/* A figure and its unit, each way of saying it one sentence a translator
 * sees whole: the phone's, beside the name ("8,849 m"), and the
 * television's, under it ("about 8,849 m"). The number is written here;
 * the words around it are the translation's. */
std::string amount(const PartyContent::Fact& f, bool about) {
    const double v = f.value;
    switch (f.measure) {
        case Measure::Height: return said(about ? Lang::tr("about %s m") : Lang::tr("%s m"), v);
        case Measure::Weight:
            if (v < 1) return said(about ? Lang::tr("about %s g") : Lang::tr("%s g"), v * 1000);
            if (v < 1000) return said(about ? Lang::tr("about %s kg") : Lang::tr("%s kg"), v);
            if (v == 1000) return said(about ? Lang::tr("about %s tonne") : Lang::tr("%s tonne"), v / 1000);
            return said(about ? Lang::tr("about %s tonnes") : Lang::tr("%s tonnes"), v / 1000);
        case Measure::Speed: return said(about ? Lang::tr("about %s km/h") : Lang::tr("%s km/h"), v);
        case Measure::River: return said(about ? Lang::tr("about %s km") : Lang::tr("%s km"), v);
        case Measure::People:
            if (v >= 1e9) {
                return said(about ? Lang::tr("about %s billion people") : Lang::tr("%s billion people"), v / 1e9);
            }
            if (v >= 1e6) {
                return said(about ? Lang::tr("about %s million people") : Lang::tr("%s million people"), v / 1e6);
            }
            return said(about ? Lang::tr("about %s thousand people") : Lang::tr("%s thousand people"), v / 1e3);
    }
    return number(v);
}

/* "the Nile" on a card reads "The Nile". Given the name translated; only
 * an ASCII letter is raised, so a translation that starts otherwise is
 * shown as it was written. */
std::string capital(const char* s) {
    std::string r = s;
    if (!r.empty() && r[0] >= 'a' && r[0] <= 'z') r[0] = static_cast<char>(r[0] - 'a' + 'A');
    return r;
}

class MoreGame : public Game {
public:
    const char* id() const override { return "more"; }
    const char* title() const override { return Lang::key("Which is more?"); }
    const char* inShort() const override { return Lang::key("Pick the bigger of two."); }
    const char* howTo() const override {
        return Lang::key("Two real things on the TV. Pick the taller, heavier, faster or bigger one on your phone. "
                         "Right answers in a row score more.");
    }

    void start(Ctx& ctx) override {
        round_ = 0;
        used_.clear();
        std::fill(run_, run_ + PartyRules::MAX, 0);
        next(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ != Phase::Pick || verb != "side" || seat < 0 || seat >= PartyRules::MAX || pick_[seat] >= 0) return;
        const int side = std::atoi(arg.c_str());
        if (side != 0 && side != 1) return;
        pick_[seat] = static_cast<int8_t>(side);
        ctx.changed();
    }

    void tick(Ctx& ctx) override {
        if (ctx.now >= until_) skip(ctx);
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Pick) reveal(ctx);
        else if (phase_ == Phase::Reveal) next(ctx);
    }

    bool reveals() const override { return phase_ == Phase::Reveal; }
    bool last(const Ctx&) const override { return round_ >= ROUNDS; }
    bool counts() const override { return phase_ == Phase::Pick; }
    bool has(int seat) const override { return pick_[seat] >= 0; }

    std::string status(const Ctx&) const override {
        std::string s = fmt(Lang::tr("Round %d of %d"), round_, ROUNDS);
        return s;
    }

    void phone(const Ctx&, int seat, std::string& j) const override {
        const bool mine = seat >= 0 && seat < PartyRules::MAX;
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Pick ? "pick" : "reveal") + "\"";
        j += ",\"q\":" + jsonText(Lang::tr(question(fact(0).measure))) + ",\"n\":" + std::to_string(round_);
        j += ",\"sides\":[" + jsonText(capital(Lang::tr(fact(0).name))) + "," +
             jsonText(capital(Lang::tr(fact(1).name))) + "]";
        j += ",\"choice\":" + std::to_string(mine ? pick_[seat] : -1);
        j += ",\"done\":" + std::string(mine && pick_[seat] >= 0 ? "true" : "false");
        j += ",\"run\":" + std::to_string(mine ? run_[seat] : 0);
        if (phase_ == Phase::Reveal) {
            j += ",\"answer\":" + std::to_string(more()) + ",\"got\":" + std::to_string(mine ? got_[seat] : 0);
            j += ",\"amounts\":[" + jsonText(amount(fact(0), false)) + "," + jsonText(amount(fact(1), false)) + "]";
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const float cap = h * 0.08f;
        c.text(x + w / 2, y + cap * 1.9f, Lang::tr(question(fact(0).measure)), cap, HostStage::ACCENT, Align::Centre,
               w * 0.9f);
        const float gap = w * 0.08f, cw = (w * 0.88f - gap) / 2, ch = h * 0.5f;
        const float top = y + h * 0.2f;
        const bool shown = phase_ == Phase::Reveal;
        for (int i = 0; i < 2; ++i) {
            const float cx = x + w * 0.06f + i * (cw + gap);
            const bool right = shown && i == more();
            c.roundRect(cx, top, cw, ch, ch * 0.12f, right ? HostStage::GOOD : HostStage::CARD);
            const uint32_t ink = right ? HostStage::GROUND : HostStage::INK;
            /* The name in the middle of its card. Once the figures are up it
             * is higher, by as much as it has lines, with the figure under it:
             * the dots of who picked it have the foot of the card to
             * themselves (issue 416). */
            const float lead = ch * 0.18f;
            const std::string name = capital(Lang::tr(fact(i).name));
            const HostStage::Paragraph fit = c.fit(name, cw * 0.88f, ch * 0.1f, lead, 2);
            const float nameY = top + (shown ? ch * 0.34f - fit.depth() * 2 / 3 : ch * 0.5f + ch * 0.05f - fit.depth() / 2);
            c.paragraph(cx + cw * 0.06f, nameY, cw * 0.88f, name, ch * 0.1f, lead, ink, Align::Centre, 2);
            if (shown) {
                c.text(cx + cw / 2, nameY + fit.depth() + ch * 0.24f, amount(fact(i), true),
                       ch * 0.12f, right ? HostStage::GROUND : HostStage::ACCENT, Align::Centre, cw * 0.9f);
            }
            /* Who picked it: a dot in each player's colour. */
            float dx = cx + cw / 2 - picks(i, ctx) * ch * 0.08f + ch * 0.08f;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (!ctx.room.valid(s) || pick_[s] != i || !shown) continue;
                c.disc(dx, top + ch * 0.87f, ch * 0.06f, HostStage::seatColour(s));
                dx += ch * 0.16f;
            }
        }
        /* In the gap between the cards, which a longer word is made smaller to fit. */
        c.text(x + w / 2, top + ch / 2 + cap * 0.4f, Lang::tr("or"), cap, HostStage::DIM, Align::Centre, w * 0.1f);
        const float foot = y + h * 0.9f, fcap = h * 0.06f;
        if (!shown) {
            int asked = 0, picked = 0;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (!ctx.connected(s)) continue;
                ++asked;
                picked += pick_[s] >= 0 ? 1 : 0;
            }
            c.text(x + w / 2, foot, fmt(Lang::tr("%d of %d picked"), picked, asked), fcap, HostStage::DIM,
                   Align::Centre, w * 0.95f);
            return;
        }
        const double ratio = std::max(fact(0).value, fact(1).value) / std::min(fact(0).value, fact(1).value);
        const std::string name = capital(Lang::tr(fact(more()).name));
        const std::string times =
            ratio < 10 ? fmt(Lang::tr("%s: about %.1f times as much"), name.c_str(), ratio)
                       : fmt(Lang::tr("%s: about %s times as much"), name.c_str(), number(std::round(ratio)).c_str());
        c.text(x + w / 2, foot, times, fcap, HostStage::INK, Align::Centre, w * 0.95f);
    }

private:
    enum class Phase : uint8_t { Pick, Reveal, Done };

    const PartyContent::Fact& fact(int i) const { return PartyContent::FACTS[i == 0 ? a_ : b_]; }
    int more() const { return fact(0).value > fact(1).value ? 0 : 1; }
    int picks(int side, const Ctx& ctx) const {
        int n = 0;
        for (int s = 0; s < PartyRules::MAX; ++s) n += ctx.room.valid(s) && pick_[s] == side ? 1 : 0;
        return n;
    }

    void next(Ctx& ctx) {
        if (round_ >= ROUNDS) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        ++round_;
        /* Two facts of one measure, far enough apart to promise the answer,
         * a pair not asked before, and no thing twice in a game if it can
         * be helped. */
        const unsigned n = static_cast<unsigned>(PartyContent::FACT_COUNT);
        for (int tries = 0; tries < 400; ++tries) {
            const int a = static_cast<int>(ctx.rng() % n), b = static_cast<int>(ctx.rng() % n);
            const PartyContent::Fact &fa = PartyContent::FACTS[a], &fb = PartyContent::FACTS[b];
            if (a == b || fa.measure != fb.measure || !PartyRules::fairPair(fa.value, fb.value)) continue;
            const bool seen = std::find(used_.begin(), used_.end(), a) != used_.end() ||
                              std::find(used_.begin(), used_.end(), b) != used_.end();
            if (seen && tries < 300) continue;
            a_ = a;
            b_ = b;
            break;
        }
        used_.push_back(a_);
        used_.push_back(b_);
        std::fill(pick_, pick_ + PartyRules::MAX, static_cast<int8_t>(-1));
        std::fill(got_, got_ + PartyRules::MAX, 0);
        phase_ = Phase::Pick;
        lasts(ctx, PICK_MS);
        ctx.changed();
    }

    void reveal(Ctx& ctx) {
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (pick_[s] == more()) {
                got_[s] = PartyRules::morePoints(run_[s]);
                ++run_[s];
                ctx.points[s] += got_[s];
            } else {
                run_[s] = 0;
            }
        }
        phase_ = Phase::Reveal;
        lasts(ctx, REVEAL_MS);
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int round_ = 0;
    int a_ = 0, b_ = 1;
    std::vector<int> used_;
    int8_t pick_[PartyRules::MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int run_[PartyRules::MAX] = {};
    int got_[PartyRules::MAX] = {};
};

}   // namespace

Game& moreGame() {
    static MoreGame g;
    return g;
}

}   // namespace HostParty
