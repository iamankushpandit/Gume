// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Draw and guess: one phone is the drawing pad, the television shows the
 * picture as it is drawn, and everybody else types guesses on their phones.
 * The players draw in turn until the game is ended; the sooner a right guess, the more it scores, and
 * the one drawing scores for every player who got it. */
#include "HostPartyGame.h"
#include "PartyContent.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace HostParty {
namespace {

using HostStage::Align;
using HostStage::Canvas;

constexpr uint32_t DRAW_MS = 75000;
constexpr uint32_t REVEAL_MS = 9000;
constexpr size_t MAX_POINTS = 6000;   // a drawing's whole ink, so a phone cannot fill memory
constexpr int PAD = 1000;             // the phone sends points 0..PAD across and down

/* The pens a drawer may pick, and a rubber the colour of the paper. */
constexpr uint32_t PENS[] = {0xFF1B1F27, 0xFFD8433A, 0xFF3A8FE8, 0xFF3CC46A, 0xFFF5B82E, 0xFFB062E0, 0xFFFFFFFF};
constexpr int PEN_COUNT = static_cast<int>(sizeof PENS / sizeof PENS[0]);
constexpr uint32_t PAPER = 0xFFFFFFFF;

struct Dot { int16_t x, y; uint8_t pen; bool start; };

class DrawGame : public Game {
public:
    const char* id() const override { return "draw"; }
    const char* title() const override { return Lang::key("Draw and guess"); }
    int minPlayers() const override { return 2; }
    const char* inShort() const override { return Lang::key("One draws, the rest guess."); }
    const char* howTo() const override {
        return Lang::key("One player draws a secret word on their phone. Everyone else types guesses. Guess "
                         "sooner, score more. Then the next player draws.");
    }
    /* The secret word is typed on a phone and checked against an English
     * list, so it stays English; everything around it is translated. */
    bool englishWords() const override { return true; }

    void start(Ctx& ctx) override {
        drawer_ = -1;
        used_.clear();
        phase_ = Phase::Done;
        alone_ = false;
        nextTurn(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ != Phase::Draw) return;
        if (seat == drawer_) {
            if (verb == "d") addInk(ctx, arg);
            else if (verb == "clear") {
                dots_.clear();
                ctx.repaint = true;
            }
            return;
        }
        if (verb != "guess" || seat < 0 || seat >= PartyRules::MAX || got_[seat] >= 0) return;
        const std::string guess = cleanText(arg, 40);
        if (guess.empty()) return;
        if (PartyRules::sameWord(guess.c_str(), word_)) {
            got_[seat] = rightGuesses_;
            const int p = PartyRules::guessPoints(rightGuesses_);
            ++rightGuesses_;
            ctx.points[seat] += p;
            ctx.note(seat, fmt(Lang::tr("Right! +%d"), p));
            ctx.changed();
            if (allGuessed(ctx)) hurry(ctx.now);
        } else {
            /* The guess is the player's own typing, and is shown as typed. */
            ctx.note(seat, PartyRules::closeWord(guess.c_str(), word_) ? std::string(Lang::tr("Close!"))
                                                                       : fmt(Lang::tr("Not %s"), guess.c_str()));
        }
    }

    void tick(Ctx& ctx) override {
        if (phase_ == Phase::Draw) {
            if (ctx.now >= until_ || !ctx.connected(drawer_)) reveal(ctx);
        } else if (phase_ == Phase::Reveal && ctx.now >= until_) {
            nextTurn(ctx);
        }
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Draw) reveal(ctx);
        else if (phase_ == Phase::Reveal) nextTurn(ctx);
    }

    bool reveals() const override { return phase_ == Phase::Reveal; }
    /* It has no last drawing: it goes on until it is ended. */
    bool last(const Ctx& ctx) const override {
        (void)ctx;
        return false;
    }
    const char* nextWords() const override { return Lang::key("Next drawing in %d"); }
    void ended(Ctx& ctx) override {
        if (phase_ == Phase::Draw) payDrawer(ctx);
    }

    std::string status(const Ctx& ctx) const override {
        if (alone_) return Lang::tr("Waiting for 1 more player");
        if (phase_ == Phase::Reveal) return fmt(Lang::tr("It was %s"), word_);
        return fmt(Lang::tr("%s is drawing"), ctx.name(drawer_));
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        const bool drawing = seat == drawer_ && phase_ == Phase::Draw;
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Reveal ? "reveal" : drawing ? "draw" : "guess") + "\"";
        j += ",\"drawer\":" + jsonText(ctx.name(drawer_));
        if (drawing || phase_ == Phase::Reveal) j += ",\"word\":" + jsonText(word_);
        if (drawing) {
            j += ",\"pens\":[";
            for (int i = 0; i < PEN_COUNT; ++i) {
                char b[12];
                std::snprintf(b, sizeof b, "\"#%06X\"", static_cast<unsigned>(PENS[i] & 0xFFFFFF));
                j += (i ? "," : "") + std::string(b);
            }
            j += "]";
        }
        const bool got = seat >= 0 && seat < PartyRules::MAX && got_[seat] >= 0;
        j += ",\"got\":" + std::string(got ? "true" : "false");
        const int letters = static_cast<int>(PartyRules::reduce(word_).size());
        j += ",\"letters\":" + std::to_string(letters);
        /* What a guesser reads, in the console's language. */
        if (phase_ == Phase::Draw && !drawing) {
            const char* who = ctx.name(drawer_);
            j += ",\"line\":" + jsonText(letters == 1 ? fmt(Lang::tr("%s is drawing. 1 letter."), who)
                                                      : fmt(Lang::tr("%s is drawing. %d letters."), who, letters));
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        /* The paper: square-ish, as the phone's pad is, as large as fits
         * beside the list of who has guessed it. */
        const float side = std::min(h * 0.96f, w * 0.68f);
        px_ = x + w * 0.02f;
        py_ = y + (h - side) / 2;
        ps_ = side;
        c.roundRect(px_ - 1, py_ - 1, ps_ + 2, ps_ + 2, 4, HostStage::CARD);
        c.rect(px_, py_, ps_, ps_, PAPER);
        for (size_t i = 0; i < dots_.size(); ++i) ink(c, i);
        painted_ = dots_.size();

        const float lx = px_ + ps_ + w * 0.04f, lw = x + w - lx;
        float ly = y + h * 0.1f;
        const float cap = h * 0.045f;
        if (phase_ == Phase::Reveal) {
            c.text(lx, ly, Lang::tr("It was"), cap, HostStage::DIM, Align::Left, lw);
            ly += cap * 2.4f;
            c.text(lx, ly, word_, cap * 1.7f, HostStage::ACCENT, Align::Left, lw);
            ly += cap * 3;
        } else {
            std::string blanks;
            for (const char* p = word_; *p; ++p) blanks += *p == ' ' ? "   " : "_ ";
            c.text(lx, ly, blanks, cap * 1.3f, HostStage::INK, Align::Left, lw);
            ly += cap * 3;
        }
        c.text(lx, ly, Lang::tr(rightGuesses_ ? "Got it:" : "Nobody has it yet"), cap, HostStage::DIM, Align::Left, lw);
        ly += cap * 2.2f;
        for (int order = 0; order < rightGuesses_; ++order) {
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (got_[s] != order) continue;
                c.disc(lx + cap * 0.5f, ly - cap * 0.5f, cap * 0.5f, HostStage::seatColour(s));
                c.text(lx + cap * 1.6f, ly, std::string(ctx.name(s)) + "  +" + std::to_string(PartyRules::guessPoints(order)),
                       cap, HostStage::INK, Align::Left, lw - cap * 1.6f);
                ly += cap * 1.9f;
            }
        }
    }

    bool paintDelta(const Ctx& ctx, Canvas& c) override {
        (void)ctx;
        if (painted_ > dots_.size()) return false;   // cleared: the whole picture
        if (painted_ == dots_.size()) return false;
        for (size_t i = painted_; i < dots_.size(); ++i) ink(c, i);
        painted_ = dots_.size();
        return true;
    }

private:
    enum class Phase : uint8_t { Draw, Reveal, Done };

    /* "d <start> <pen> x y x y ...": start is 1 for a new stroke. */
    void addInk(Ctx& ctx, const std::string& arg) {
        const char* p = arg.c_str();
        char* end = nullptr;
        bool start = std::strtol(p, &end, 10) != 0;
        if (end == p) return;
        p = end;
        const long pen = std::strtol(p, &end, 10);
        if (end == p || pen < 0 || pen >= PEN_COUNT) return;
        p = end;
        bool any = false;
        while (dots_.size() < MAX_POINTS) {
            const long a = std::strtol(p, &end, 10);
            if (end == p) break;
            p = end;
            const long b = std::strtol(p, &end, 10);
            if (end == p) break;
            p = end;
            dots_.push_back(Dot{static_cast<int16_t>(std::clamp<long>(a, 0, PAD)),
                                static_cast<int16_t>(std::clamp<long>(b, 0, PAD)), static_cast<uint8_t>(pen), start});
            start = false;
            any = true;
        }
        if (any) ctx.small = true;
    }

    /* The piece of line ending at dot i. */
    void ink(Canvas& c, size_t i) const {
        const Dot& d = dots_[i];
        const float x = px_ + d.x * ps_ / PAD, y = py_ + d.y * ps_ / PAD;
        const bool rubber = PENS[d.pen] == PAPER;
        const float thick = ps_ * (rubber ? 0.04f : 0.012f);
        if (d.start || i == 0) {
            c.disc(x, y, thick / 2, PENS[d.pen]);
            return;
        }
        const Dot& e = dots_[i - 1];
        c.line(px_ + e.x * ps_ / PAD, py_ + e.y * ps_ / PAD, x, y, thick, PENS[d.pen]);
    }

    bool allGuessed(const Ctx& ctx) const {
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (s != drawer_ && ctx.connected(s) && got_[s] < 0) return false;
        }
        return true;
    }

    void payDrawer(Ctx& ctx) {
        if (ctx.room.valid(drawer_)) ctx.points[drawer_] += PartyRules::drawerPoints(rightGuesses_);
    }

    void reveal(Ctx& ctx) {
        payDrawer(ctx);
        phase_ = Phase::Reveal;
        lasts(ctx, REVEAL_MS);
        ctx.changed();
    }

    void nextTurn(Ctx& ctx) {
        /* Round and round the seats until the player who leads ends the game:
         * with two players it used to be over after two drawings. With one
         * left there is nobody to guess, so the last word stays up, and it is
         * looked at again every second whether somebody is back. */
        if (ctx.room.connected() == 1) {
            if (!alone_) ctx.changed();
            alone_ = true;
            phase_ = Phase::Reveal;
            waits(ctx, 1000);
            return;
        }
        alone_ = false;
        drawer_ = PartyRules::nextTurn(drawer_, [&](int s) { return ctx.connected(s); });
        if (drawer_ < 0) {   // nobody is left
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        /* No word twice until every word has been drawn: from a chance place in
         * the list, the first that has not been used. */
        if (static_cast<int>(used_.size()) >= PartyContent::DRAW_WORD_COUNT) used_.clear();
        const int from = static_cast<int>(ctx.rng() % static_cast<unsigned>(PartyContent::DRAW_WORD_COUNT));
        for (int i = 0; i < PartyContent::DRAW_WORD_COUNT; ++i) {
            word_ = PartyContent::DRAW_WORDS[(from + i) % PartyContent::DRAW_WORD_COUNT];
            if (std::find(used_.begin(), used_.end(), word_) == used_.end()) break;
        }
        used_.push_back(word_);
        dots_.clear();
        painted_ = 0;
        std::fill(got_, got_ + PartyRules::MAX, -1);
        rightGuesses_ = 0;
        phase_ = Phase::Draw;
        lasts(ctx, DRAW_MS);
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int drawer_ = -1;
    bool alone_ = false;   // one player left: waiting for another
    const char* word_ = "";
    std::vector<const char*> used_;
    int got_[PartyRules::MAX] = {};
    int rightGuesses_ = 0;
    std::vector<Dot> dots_;
    size_t painted_ = 0;
    float px_ = 0, py_ = 0, ps_ = 1;
};

}   // namespace

Game& drawGame() {
    static DrawGame g;
    return g;
}

}   // namespace HostParty
