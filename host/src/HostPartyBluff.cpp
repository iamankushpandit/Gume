// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The bluff quiz: the television asks a question with an odd answer, every
 * player writes a fake that might fool the others, and then everybody votes
 * for the answer they think is real. Finding the truth scores; so does
 * every vote a fake takes. The rules are PartyRules::Bluff. */
#include "HostPartyGame.h"
#include "PartyContent.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <vector>

namespace HostParty {
namespace {

using HostStage::Align;
using HostStage::Canvas;

constexpr int ROUNDS = 5;
constexpr uint32_t WRITE_MS = 50000;
constexpr uint32_t VOTE_MS = 25000;
constexpr uint32_t REVEAL_MS = 9000;

class BluffGame : public Game {
public:
    const char* id() const override { return "bluff"; }
    const char* title() const override { return Lang::key("Bluff quiz"); }
    int minPlayers() const override { return 2; }
    const char* howTo() const override {
        return Lang::key("Write a fake answer that sounds real. Then vote for the answer you think is true. "
                         "Score for finding the truth, and for every player your fake fools.");
    }
    /* The questions, the real answers and the fakes players type are
     * checked against each other, so they stay English; the rest is
     * translated. */
    bool englishWords() const override { return true; }

    void start(Ctx& ctx) override {
        round_ = 0;
        used_.clear();
        nextRound(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ == Phase::Write && verb == "fake") {
            const std::string fake = cleanText(arg, 40);
            switch (bluff_.add(seat, fake.c_str())) {
                case PartyRules::Bluff::Add::TooTrue:
                    ctx.note(seat, Lang::tr("That's the real answer! Write a fake one."));
                    return;
                case PartyRules::Bluff::Add::Empty: return;
                case PartyRules::Bluff::Add::Again: return;
                default: break;
            }
            ctx.changed();
            if (everyone(ctx, [&](int s) { return bluff_.wrote(s); })) toVote(ctx);
        } else if (phase_ == Phase::Vote && verb == "vote") {
            if (!bluff_.vote(seat, std::atoi(arg.c_str()))) return;
            ctx.changed();
            if (everyone(ctx, [&](int s) { return bluff_.voted(s) || !canVote(s); })) reveal(ctx);
        }
    }

    void tick(Ctx& ctx) override {
        if (ctx.now < until_) return;
        skip(ctx);
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Write) toVote(ctx);
        else if (phase_ == Phase::Vote) reveal(ctx);
        else if (phase_ == Phase::Reveal) nextRound(ctx);
    }

    std::string status(const Ctx& ctx) const override {
        std::string s = fmt(Lang::tr("Round %d of %d"), round_, ROUNDS);
        if (phase_ == Phase::Write) s += std::string("   ") + Lang::tr("Write a fake answer");
        if (phase_ == Phase::Vote) s += std::string("   ") + Lang::tr("Vote for the real one");
        if (phase_ != Phase::Reveal) s += "   " + fmt(Lang::tr("%d s"), secondsLeft(ctx.now, until_));
        return s;
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        const char* name = phase_ == Phase::Write ? "write" : phase_ == Phase::Vote ? "vote" : "reveal";
        j += ",\"phase\":\"" + std::string(name) + "\",\"q\":" + jsonText(question_->question);
        j += ",\"sec\":" + std::to_string(secondsLeft(ctx.now, until_));
        j += ",\"done\":" + std::string(phase_ == Phase::Write ? (bluff_.wrote(seat) ? "true" : "false")
                                                               : (bluff_.voted(seat) ? "true" : "false"));
        if (phase_ == Phase::Write) return;
        j += ",\"answers\":[";
        for (int i = 0; i < bluff_.count(); ++i) {
            if (i) j += ",";
            /* [text, mine, picked, true] -- the last only once revealed. */
            j += "[" + jsonText(bluff_.shown(i)) + "," + (bluff_.shownBy(i, seat) ? "1" : "0") + "," +
                 (bluff_.voteOf(seat) == i ? "1" : "0") + "," +
                 (phase_ == Phase::Reveal && bluff_.shownIsTruth(i) ? "1" : "0") + "]";
        }
        j += "]";
        if (phase_ == Phase::Reveal && seat >= 0 && seat < PartyRules::MAX) {
            j += ",\"got\":" + std::to_string(got_[seat]);
            j += ",\"result\":" + jsonText(fmt(Lang::tr("+%d this round"), got_[seat]));
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const float cap = h * 0.055f;
        const HostStage::Paragraph asked = c.paragraph(x + w * 0.05f, y + cap * 2, w * 0.9f, question_->question,
                                                       cap * 1.1f, cap * 2.1f, HostStage::INK, Align::Centre, 3);
        float top = y + cap * 2 + asked.depth() + asked.lead + cap;
        if (phase_ == Phase::Write) {
            /* One line a player: in one column up to four, then two, the
             * pitch shrunk to what is left above the band, so all eight
             * fit and nothing runs into the players' chips. */
            int n = 0;
            for (int s = 0; s < PartyRules::MAX; ++s) n += ctx.room.valid(s) ? 1 : 0;
            const int cols = n > 4 ? 2 : 1, rows = (n + cols - 1) / cols;
            const float pitch = std::min(cap * 2.2f, (y + h - top - cap * 0.4f) / std::max(1, rows));
            const float lineCap = std::min(cap * 0.8f, pitch * 0.42f);
            int i = 0;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (!ctx.room.valid(s)) continue;
                const bool done = bluff_.wrote(s);
                const int col = cols == 1 ? 0 : i / rows, row = cols == 1 ? i : i % rows;
                ++i;
                const float cx = cols == 1 ? x + w / 2 : x + w * (col == 0 ? 0.27f : 0.73f);
                c.text(cx, top + pitch * (row + 1) - (pitch - lineCap) * 0.3f,
                       fmt(Lang::tr(done ? "%s has written" : "%s is thinking"), ctx.name(s)), lineCap,
                       done ? HostStage::GOOD : HostStage::DIM, Align::Centre, w * (cols == 1 ? 0.9f : 0.44f));
            }
            return;
        }
        /* The answers as cards, two columns. */
        const int n = bluff_.count();
        const int rows = (n + 1) / 2;
        const float gap = h * 0.02f;
        const float ch = std::min(cap * 3.2f, (y + h - top - gap * rows) / rows);
        const float cw = (w * 0.9f - gap) / 2;
        for (int i = 0; i < n; ++i) {
            const float cx = x + w * 0.05f + (i % 2) * (cw + gap), cy = top + (i / 2) * (ch + gap);
            const bool truth = phase_ == Phase::Reveal && bluff_.shownIsTruth(i);
            c.roundRect(cx, cy, cw, ch, ch * 0.2f, truth ? HostStage::GOOD : HostStage::CARD);
            const float tcap = ch * 0.26f;
            if (phase_ != Phase::Reveal) {
                c.text(cx + cw / 2, cy + ch / 2 + tcap / 2, bluff_.shown(i), tcap, HostStage::INK, Align::Centre, cw * 0.92f);
                continue;
            }
            c.text(cx + cw / 2, cy + ch * 0.42f, bluff_.shown(i), tcap, truth ? HostStage::GROUND : HostStage::INK,
                   Align::Centre, cw * 0.92f);
            /* Who wrote it, and who fell for it. */
            std::string by;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (ctx.room.valid(s) && bluff_.shownBy(i, s)) by += (by.empty() ? "" : ", ") + std::string(ctx.name(s));
            }
            std::string votes;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (ctx.room.valid(s) && bluff_.voteOf(s) == i) votes += (votes.empty() ? "" : ", ") + std::string(ctx.name(s));
            }
            std::string foot;
            if (truth && votes.empty()) foot = Lang::tr("The real answer");
            else if (truth) foot = fmt(Lang::tr("Found by %s"), votes.c_str());
            else if (votes.empty()) foot = by.empty() ? std::string() : fmt(Lang::tr("by %s"), by.c_str());
            else if (by.empty()) foot = fmt(Lang::tr("Fooled %s"), votes.c_str());
            else foot = fmt(Lang::tr("by %s, fooled %s"), by.c_str(), votes.c_str());
            c.text(cx + cw / 2, cy + ch * 0.8f, foot, tcap * 0.62f, truth ? HostStage::GROUND : HostStage::DIM, Align::Centre,
                   cw * 0.92f);
        }
    }

private:
    enum class Phase : uint8_t { Write, Vote, Reveal, Done };

    template <class F>
    static bool everyone(const Ctx& ctx, F done) {
        int counted = 0;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.connected(s)) continue;
            ++counted;
            if (!done(s)) return false;
        }
        return counted > 0;
    }

    /* A player whose only choices are their own fake cannot vote. */
    bool canVote(int seat) const {
        for (int i = 0; i < bluff_.count(); ++i) {
            if (!bluff_.shownBy(i, seat)) return true;
        }
        return false;
    }

    void nextRound(Ctx& ctx) {
        if (round_ >= ROUNDS) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        ++round_;
        int pick = 0;
        for (int tries = 0; tries < 100; ++tries) {
            pick = static_cast<int>(ctx.rng() % static_cast<unsigned>(PartyContent::BLUFF_COUNT));
            if (std::find(used_.begin(), used_.end(), pick) == used_.end()) break;
        }
        used_.push_back(pick);
        question_ = &PartyContent::BLUFFS[pick];
        bluff_.reset(question_->answer);
        std::fill(got_, got_ + PartyRules::MAX, 0);
        phase_ = Phase::Write;
        until_ = ctx.now + WRITE_MS;
        ctx.changed();
    }

    void toVote(Ctx& ctx) {
        std::vector<int> order(static_cast<size_t>(bluff_.count()));
        std::iota(order.begin(), order.end(), 0);
        std::shuffle(order.begin(), order.end(), ctx.rng);
        bluff_.setOrder(order.data());
        phase_ = Phase::Vote;
        until_ = ctx.now + VOTE_MS;
        ctx.changed();
    }

    void reveal(Ctx& ctx) {
        bluff_.score(got_);
        for (int s = 0; s < PartyRules::MAX; ++s) ctx.points[s] += got_[s];
        phase_ = Phase::Reveal;
        until_ = ctx.now + REVEAL_MS;
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int round_ = 0;
    uint32_t until_ = 0;
    const PartyContent::Bluff* question_ = &PartyContent::BLUFFS[0];
    std::vector<int> used_;
    PartyRules::Bluff bluff_;
    int got_[PartyRules::MAX] = {};
};

}   // namespace

Game& bluffGame() {
    static BluffGame g;
    return g;
}

}   // namespace HostParty
