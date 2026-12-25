// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Name one: the television asks for "An animal beginning with B", and every
 * player sends up to three from their phone. An answer is checked against
 * the console's own list, so a word it does not know is turned back with a
 * word to try another. An answer nobody else gave scores the most, so the
 * room is rewarded for the word nobody thought of. Afterwards the
 * television shows every answer, and a few more from the list nobody gave.
 * The rules are PartyRules::Names; the lists are PartyContent::NAME_LISTS. */
#include "AnswerGrid.h"
#include "HostPartyGame.h"
#include "PartyContent.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace HostParty {
namespace {

using HostStage::Align;
using HostStage::Canvas;

constexpr int ROUNDS = 6;
constexpr uint32_t NAME_MS = 40000;
constexpr uint32_t REVEAL_MS = 10000;
constexpr int MIN_ON_LIST = 5;    // a letter is asked only with this many answers to it
constexpr int SPARES = 4;         // answers nobody gave, shown afterwards

class NamesGame : public Game {
public:
    const char* id() const override { return "names"; }
    const char* title() const override { return Lang::key("Name one"); }
    const char* howTo() const override {
        return Lang::key("Name up to three things that fit, like an animal beginning with B. An answer nobody else "
                         "gave scores 3; one somebody else gave too scores 1.");
    }
    /* The answers are typed and checked against English lists. */
    bool englishWords() const override { return true; }

    void start(Ctx& ctx) override {
        round_ = 0;
        asked_.clear();
        next(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ != Phase::Name || verb != "name") return;
        const std::string typed = cleanText(arg, 40);
        if (PartyRules::reduce(typed.c_str()).empty()) return;
        const PartyContent::NameList& l = list();
        const int entry = PartyRules::findName(typed.c_str(), letter_, l.names, l.count);
        if (entry < 0) {
            const std::string first = PartyRules::reduce(typed.c_str());
            ctx.note(seat, first[0] != letter_
                               ? fmt(Lang::tr("That does not begin with %s."), upper().c_str())
                               : fmt(Lang::tr("\"%s\" is not on my list. Try another!"), typed.c_str()));
            return;
        }
        switch (names_.add(seat, entry)) {
            case PartyRules::Names::Add::Again: ctx.note(seat, Lang::tr("You have that one already.")); return;
            case PartyRules::Names::Add::Full: return;
            default: break;
        }
        ctx.changed();
        bool any = false;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.connected(s)) continue;
            any = true;
            if (names_.count(s) < PartyRules::NAMES_EACH) return;
        }
        if (any) reveal(ctx);
    }

    void tick(Ctx& ctx) override {
        if (ctx.now >= until_) skip(ctx);
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Name) reveal(ctx);
        else if (phase_ == Phase::Reveal) next(ctx);
    }

    std::string status(const Ctx& ctx) const override {
        std::string s = fmt(Lang::tr("Round %d of %d"), round_, ROUNDS);
        if (phase_ == Phase::Name) s += "   " + fmt(Lang::tr("%d s"), secondsLeft(ctx.now, until_));
        return s;
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        const bool mine = seat >= 0 && seat < PartyRules::MAX;
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Name ? "name" : "reveal") + "\"";
        j += ",\"q\":" + jsonText(prompt()) + ",\"n\":" + std::to_string(round_);
        /* Which list, by its id: the prompt is in the console's language,
         * and a scripted phone (tools/walk_test.py) needs to know the list. */
        j += ",\"list\":\"" + std::string(list().id) + "\"";
        j += ",\"letter\":\"" + std::string(1, letter_) + "\",\"each\":" + std::to_string(PartyRules::NAMES_EACH);
        j += ",\"sec\":" + std::to_string(secondsLeft(ctx.now, until_));
        j += ",\"done\":" + std::string(mine && names_.count(seat) >= PartyRules::NAMES_EACH ? "true" : "false");
        /* Mine, as [name, points] once the round is over and points are known. */
        j += ",\"found\":[";
        for (int k = 0; mine && k < names_.count(seat); ++k) {
            if (k) j += ",";
            j += "[" + jsonText(name(names_.given(seat, k))) + "," +
                 std::to_string(phase_ == Phase::Reveal ? names_.pointsFor(seat, k) : 0) + "]";
        }
        j += "]";
        if (phase_ == Phase::Reveal) {
            int got[PartyRules::MAX];
            names_.score(got);
            j += ",\"got\":" + std::to_string(mine ? got[seat] : 0) + ",\"spares\":[";
            for (size_t k = 0; k < spares_.size(); ++k) j += (k ? "," : "") + jsonText(name(spares_[k]));
            j += "]";
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const float cap = h * 0.075f;
        /* The letter large, in a tile where the sentence has its %s: the
         * words before it to its left and any after it to its right, so a
         * language that puts the letter elsewhere still reads in order. */
        const float tile = h * 0.24f;
        std::string before, after;
        splitPrompt(before, after);
        /* Measured as it will be drawn: a long category on a 4:3 panel is
         * made smaller rather than pushed against the edge. */
        const float room = w * 0.94f - tile - (before.empty() ? 0 : cap) - (after.empty() ? 0 : cap);
        float askCap = cap, beforeW = c.textWidth(before, askCap), afterW = c.textWidth(after, askCap);
        while (beforeW + afterW > room && askCap > 3) {
            askCap *= 0.92f;
            beforeW = c.textWidth(before, askCap);
            afterW = c.textWidth(after, askCap);
        }
        const float beforeGap = before.empty() ? 0 : cap, afterGap = after.empty() ? 0 : cap;
        const float left = x + (w - beforeW - beforeGap - tile - afterGap - afterW) / 2;
        const float baseline = y + h * 0.04f + tile * 0.62f;
        if (!before.empty()) c.text(left, baseline, before, askCap, HostStage::INK);
        const float tx = std::min(left + beforeW + beforeGap, x + w - tile), ty = y + h * 0.04f;
        if (!after.empty()) c.text(tx + tile + afterGap, baseline, after, askCap, HostStage::INK);
        c.roundRect(tx, ty, tile, tile, tile * 0.15f, HostStage::ACCENT);
        c.text(tx + tile / 2, ty + tile * 0.75f, upper(), tile * 0.55f, HostStage::GROUND, Align::Centre);
        const float top = ty + tile + h * 0.06f;
        if (phase_ == Phase::Name) {
            /* How many each has found, not what: the words are a secret
             * until the round is over. */
            int row = 0;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (!ctx.room.valid(s)) continue;
                const float ry = top + (row / 2) * cap * 2.2f + cap;
                const float rx = x + w * (row % 2 == 0 ? 0.12f : 0.56f);
                ++row;
                c.disc(rx, ry - cap * 0.4f, cap * 0.45f, HostStage::seatColour(s));
                /* The count is right-aligned at the column's end and the
                 * name has what is left before it, so a long name shrinks
                 * rather than running into the count. */
                const std::string count = fmt(Lang::tr("%d of %d"), names_.count(s), PartyRules::NAMES_EACH);
                const float countW = std::min(c.textWidth(count, cap * 0.8f), w * 0.2f);
                c.text(rx + cap, ry, std::string(ctx.name(s)), cap * 0.8f, HostStage::INK, Align::Left,
                       std::max(cap, w * 0.32f - cap - countW - cap * 0.6f));
                c.text(rx + w * 0.32f, ry, count, cap * 0.8f, names_.count(s) ? HostStage::GOOD : HostStage::DIM,
                       Align::Right, w * 0.2f);
            }
            return;
        }
        /* Every answer, who gave it and what it scored: AnswerGrid makes the
         * rows lower rather than leave one off. */
        struct Shown { int entry; int by; };
        std::vector<Shown> shown;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.room.valid(s)) continue;
            for (int k = 0; k < names_.count(s); ++k) {
                const int e = names_.given(s, k);
                const auto at = std::find_if(shown.begin(), shown.end(), [&](const Shown& v) { return v.entry == e; });
                if (at == shown.end()) shown.push_back(Shown{e, s});
            }
        }
        const float full = cap * 1.6f;
        const AnswerGrid::Grid grid = AnswerGrid::layout(static_cast<int>(shown.size()), y + h - top - full, full);
        const float rowH = grid.rowH, small = rowH * 0.45f;
        const float colW = grid.cols == 2 ? w * 0.455f : w * 0.31f;
        for (size_t i = 0; i < shown.size(); ++i) {
            const float cx = x + w * 0.035f + (static_cast<int>(i) / grid.rows) * (colW + w * 0.01f);
            const float cy = top + (static_cast<int>(i) % grid.rows) * rowH;
            const int many = names_.givenBy(shown[i].entry);
            const bool unique = many == 1;
            c.roundRect(cx, cy, colW, rowH * 0.86f, rowH * 0.2f, unique ? HostStage::CARD : HostStage::BAND);
            c.disc(cx + rowH * 0.4f, cy + rowH * 0.43f, rowH * 0.2f, HostStage::seatColour(shown[i].by));
            const std::string got = unique ? "+" + std::to_string(PartyRules::NAMES_UNIQUE_POINTS)
                                           : "x" + std::to_string(many) + " +" +
                                                 std::to_string(PartyRules::NAMES_SHARED_POINTS);
            const float gotW = c.text(cx + colW - rowH * 0.3f, cy + rowH * 0.62f, got, small,
                                      unique ? HostStage::GOOD : HostStage::DIM, Align::Right);
            /* The name has what the score leaves, and is made smaller to fit it. */
            c.text(cx + rowH * 0.8f, cy + rowH * 0.62f, name(shown[i].entry), small, HostStage::INK, Align::Left,
                   colW - rowH * 0.8f - gotW - rowH * 0.6f);
        }
        std::string more;
        for (int e : spares_) more += (more.empty() ? "" : ", ") + name(e);
        if (!more.empty()) {
            c.text(x + w / 2, y + h - cap * 0.3f,
                   shown.empty() ? fmt(Lang::tr("You could have said %s"), more.c_str())
                                 : fmt(Lang::tr("Also on the list: %s"), more.c_str()),
                   cap * 0.7f, HostStage::ACCENT, Align::Centre, w * 0.95f);
        }
    }

private:
    enum class Phase : uint8_t { Name, Reveal, Done };

    const PartyContent::NameList& list() const { return PartyContent::NAME_LISTS[list_]; }
    std::string name(int entry) const { return PartyRules::firstName(list().names[entry]); }
    std::string upper() const { return std::string(1, static_cast<char>(letter_ - 'a' + 'A')); }
    /* "An animal beginning with B", in the console's language. */
    std::string prompt() const { return fmt(Lang::tr(list().prompt), upper().c_str()); }
    /* The same sentence either side of its %s, without the spaces that
     * stand beside the letter: the television draws the letter in a tile. */
    void splitPrompt(std::string& before, std::string& after) const {
        const char* asked = Lang::tr(list().prompt);
        const char* at = std::strstr(asked, "%s");
        before.assign(asked, at ? static_cast<size_t>(at - asked) : std::strlen(asked));
        after = at ? std::string(at + 2) : std::string();
        while (!before.empty() && before.back() == ' ') before.pop_back();
        while (!after.empty() && after.front() == ' ') after.erase(0, 1);
    }

    void next(Ctx& ctx) {
        if (round_ >= ROUNDS) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        ++round_;
        /* The lists in turn, so a game asks about each; a letter with
         * enough answers, never one asked for that list already. */
        list_ = (round_ == 1 ? static_cast<int>(ctx.rng() % static_cast<unsigned>(PartyContent::NAME_LIST_COUNT))
                             : list_ + 1) %
                PartyContent::NAME_LIST_COUNT;
        const PartyContent::NameList& l = list();
        for (int tries = 0; tries < 200; ++tries) {
            const char c = static_cast<char>('a' + ctx.rng() % 26);
            if (PartyRules::namesWith(c, l.names, l.count) < MIN_ON_LIST) continue;
            if (std::find(asked_.begin(), asked_.end(), list_ * 32 + (c - 'a')) != asked_.end()) continue;
            letter_ = c;
            break;
        }
        asked_.push_back(list_ * 32 + (letter_ - 'a'));
        names_.reset();
        spares_.clear();
        phase_ = Phase::Name;
        until_ = ctx.now + NAME_MS;
        ctx.changed();
    }

    void reveal(Ctx& ctx) {
        int got[PartyRules::MAX];
        names_.score(got);
        for (int s = 0; s < PartyRules::MAX; ++s) ctx.points[s] += got[s];
        /* A few answers nobody gave, picked at random. */
        const PartyContent::NameList& l = list();
        std::vector<int> left;
        for (int i = 0; i < l.count; ++i) {
            const std::string e = PartyRules::reduce(l.names[i]);
            if (!e.empty() && e[0] == letter_ && names_.givenBy(i) == 0) left.push_back(i);
        }
        std::shuffle(left.begin(), left.end(), ctx.rng);
        spares_.assign(left.begin(), left.begin() + std::min<size_t>(left.size(), SPARES));
        phase_ = Phase::Reveal;
        until_ = ctx.now + REVEAL_MS;
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int round_ = 0;
    int list_ = 0;
    char letter_ = 'b';
    uint32_t until_ = 0;
    std::vector<int> asked_;
    std::vector<int> spares_;
    PartyRules::Names names_;
};

}   // namespace

Game& namesGame() {
    static NamesGame g;
    return g;
}

}   // namespace HostParty
