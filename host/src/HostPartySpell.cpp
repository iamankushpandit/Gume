// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The team spelling bee: two teams take turns at a word, and each team
 * spells it together, one letter from each player in turn, against the
 * clock. The word is spoken on the team's phones -- by the phone's own
 * voice, never one fetched from the internet -- and the television shows
 * it in a sentence with a gap. One wrong letter ends the word. */
#include "HostPartyGame.h"
#include "PartyContent.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cctype>
#include <vector>

namespace HostParty {
namespace {

using HostStage::Align;
using HostStage::Canvas;

constexpr int WORDS = 8;              // four a team
constexpr uint32_t LETTER_MS = 12000; // to type the next letter
constexpr uint32_t FIRST_MS = 18000;  // the first, with time to hear the word
constexpr uint32_t REVEAL_MS = 8000;

class SpellGame : public Game {
public:
    const char* id() const override { return "spell"; }
    const char* title() const override { return Lang::key("Spelling bee"); }
    const char* inShort() const override { return Lang::key("Two teams spell words."); }
    const char* howTo() const override {
        return Lang::key("Two teams. Listen to the word on your phone, then spell it together, one letter each "
                         "in turn. One wrong letter ends the word.");
    }
    /* The words, their sentences and the letters are English: the phone
     * speaks them in an English voice and the spelling is checked letter by
     * letter. The rest is translated. */
    bool englishWords() const override { return true; }

    void start(Ctx& ctx) override {
        /* Teams by the order players are seated: first to Bees, second to
         * Wasps, and so on, so they come out even. */
        int n = 0;
        for (int s = 0; s < PartyRules::MAX; ++s) {
            team_[s] = -1;
            if (ctx.room.valid(s)) team_[s] = static_cast<int8_t>(n++ % 2);
        }
        teamPoints_[0] = teamPoints_[1] = 0;
        lastSpeller_[0] = lastSpeller_[1] = -1;
        word_ = 0;
        used_.clear();
        turn_ = 1;
        nextWord(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ != Phase::Spell || verb != "letter" || seat != speller_ || arg.empty()) return;
        const char ch = static_cast<char>(std::tolower(static_cast<unsigned char>(arg[0])));
        if (ch < 'a' || ch > 'z') return;
        typed_ += ch;
        switch (spelling_.letter(ch)) {
            case PartyRules::Spelling::Letter::Right:
                nextSpeller(ctx);
                lasts(ctx, LETTER_MS);
                break;
            case PartyRules::Spelling::Letter::Done: finish(ctx); break;
            case PartyRules::Spelling::Letter::Wrong: finish(ctx); break;
            default: return;
        }
        ctx.changed();
    }

    void tick(Ctx& ctx) override {
        if (phase_ == Phase::Spell && (ctx.now >= until_ || !ctx.connected(speller_))) {
            /* Out of time is a wrong letter; a speller gone passes it on. */
            if (ctx.now >= until_) finish(ctx);
            else {
                nextSpeller(ctx);
                ctx.changed();
            }
        } else if (phase_ == Phase::Reveal && ctx.now >= until_) {
            nextWord(ctx);
        }
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Spell) finish(ctx);
        else if (phase_ == Phase::Reveal) nextWord(ctx);
    }

    bool reveals() const override { return phase_ == Phase::Reveal; }
    bool last(const Ctx&) const override { return word_ >= WORDS; }
    const char* nextWords() const override { return Lang::key("Next word in %d"); }

    std::string status(const Ctx&) const override {
        std::string s = fmt(Lang::tr("Word %d of %d"), word_, WORDS) + "   " +
                        fmt(Lang::tr("Bees %d  Wasps %d"), teamPoints_[0], teamPoints_[1]);
        return s;
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        const bool mine = seat >= 0 && seat < PartyRules::MAX;
        const int team = mine ? team_[seat] : -1;
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Reveal ? "reveal" : "spell") + "\"";
        /* "team" and "playing" are names the page compares, not words to
         * show; what a player reads is "line", "turn" and "result". */
        j += ",\"team\":" + jsonText(team == 0 ? "Bees" : team == 1 ? "Wasps" : "watching");
        j += ",\"playing\":" + jsonText(turn_ == 0 ? "Bees" : "Wasps");
        j += ",\"line\":" + jsonText(std::string(Lang::tr(team == 0   ? "You are a Bee."
                                                           : team == 1 ? "You are a Wasp."
                                                                       : "You are watching.")) +
                                      " " + Lang::tr(turn_ == 0 ? "The Bees are spelling." : "The Wasps are spelling."));
        if (phase_ == Phase::Spell && seat == speller_) j += ",\"turn\":" + jsonText(Lang::tr("Your turn: the next letter."));
        else if (phase_ == Phase::Spell && team == turn_)
            j += ",\"turn\":" + jsonText(fmt(Lang::tr("%s types the next letter."), ctx.name(speller_)));
        j += ",\"ours\":" + std::string(team == turn_ ? "true" : "false");
        j += ",\"myTurn\":" + std::string(phase_ == Phase::Spell && seat == speller_ ? "true" : "false");
        j += ",\"speller\":" + jsonText(ctx.name(speller_));
        j += ",\"typed\":" + jsonText(typed_);
        j += ",\"length\":" + std::to_string(spelling_.length());
        j += ",\"n\":" + std::to_string(word_);
        /* The word goes to the team spelling it, to be spoken, and to
         * everybody once it is over. */
        if (team == turn_ || phase_ == Phase::Reveal) j += ",\"say\":" + jsonText(spell_->word);
        if (team == turn_) j += ",\"sentence\":" + jsonText(spell_->sentence);
        if (phase_ == Phase::Reveal) {
            j += ",\"spelt\":" + std::string(spelling_.spelt() ? "true" : "false");
            j += ",\"result\":" + jsonText(fmt(Lang::tr(spelling_.spelt() ? "Spelt! The word was %s."
                                                                           : "Not this time. The word was %s."),
                                                spell_->word));
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const float cap = h * 0.06f;
        const char* head = Lang::tr(phase_ != Phase::Spell ? (turn_ == 0 ? "Bees" : "Wasps")
                                                           : (turn_ == 0 ? "Bees, your word" : "Wasps, your word"));
        c.text(x + w / 2, y + cap * 1.8f, head, cap, turn_ == 0 ? HostStage::ACCENT : HostStage::seatColour(1),
               Align::Centre, w * 0.9f);
        std::string sentence = spell_->sentence;
        const size_t gap = sentence.find("___");
        if (gap != std::string::npos && phase_ == Phase::Reveal) sentence.replace(gap, 3, spell_->word);
        c.paragraph(x + w * 0.08f, y + cap * 4.2f, w * 0.84f, sentence, cap * 0.8f, cap * 1.6f, HostStage::DIM,
                    Align::Centre, 2);
        /* A tile a letter. */
        const size_t n = spelling_.length();
        const float gapX = w * 0.01f;
        const float tile = std::min(h * 0.2f, (w * 0.9f - gapX * (n - 1)) / std::max<size_t>(n, 1));
        float tx = x + (w - (tile * n + gapX * (n - 1))) / 2;
        const float ty = y + h * 0.42f;
        const std::string word = PartyRules::reduce(spell_->word);
        for (size_t i = 0; i < n; ++i, tx += tile + gapX) {
            const bool typed = i < typed_.size();
            const bool wrong = typed && typed_[i] != word[i];
            const bool shown = typed || phase_ == Phase::Reveal;
            c.roundRect(tx, ty, tile, tile, tile * 0.15f, wrong ? HostStage::BAD : typed ? HostStage::GOOD : HostStage::CARD);
            if (!shown) continue;
            const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(typed ? typed_[i] : word[i])));
            c.text(tx + tile / 2, ty + tile * 0.72f, std::string(1, ch), tile * 0.45f,
                   typed ? HostStage::GROUND : HostStage::DIM, Align::Centre);
        }
        std::string foot;
        if (phase_ == Phase::Spell) foot = fmt(Lang::tr("%s, the next letter"), ctx.name(speller_));
        else if (!spelling_.spelt()) foot = Lang::tr("Not this time");
        else foot = std::string(Lang::tr(turn_ == 0 ? "The Bees spelt it!" : "The Wasps spelt it!")) + "  +" +
                    std::to_string(PartyRules::spellPoints(n));
        c.text(x + w / 2, y + h * 0.85f, foot, cap * 0.9f, HostStage::INK, Align::Centre, w * 0.9f);
    }

private:
    enum class Phase : uint8_t { Spell, Reveal, Done };

    bool teamHasPlayers(const Ctx& ctx, int team) const {
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (team_[s] == team && ctx.connected(s)) return true;
        }
        return false;
    }

    /* The next connected player on the team after the one who typed last. */
    void nextSpeller(const Ctx& ctx) {
        for (int k = 1; k <= PartyRules::MAX; ++k) {
            const int s = (speller_ + k + PartyRules::MAX) % PartyRules::MAX;
            if (team_[s] == turn_ && ctx.connected(s)) {
                speller_ = s;
                return;
            }
        }
    }

    void nextWord(Ctx& ctx) {
        /* A player who joined since the start goes on the smaller team. */
        for (int s = 0; s < PartyRules::MAX; ++s) {
            if (!ctx.room.valid(s)) team_[s] = -1;
            else if (team_[s] < 0) team_[s] = static_cast<int8_t>(count(0) <= count(1) ? 0 : 1);
        }
        if (word_ >= WORDS || (!teamHasPlayers(ctx, 0) && !teamHasPlayers(ctx, 1))) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        ++word_;
        turn_ = 1 - turn_;
        if (!teamHasPlayers(ctx, turn_)) turn_ = 1 - turn_;
        int pick = 0;
        for (int tries = 0; tries < 100; ++tries) {
            pick = static_cast<int>(ctx.rng() % static_cast<unsigned>(PartyContent::SPELL_COUNT));
            if (std::find(used_.begin(), used_.end(), pick) == used_.end()) break;
        }
        used_.push_back(pick);
        spell_ = &PartyContent::SPELLS[pick];
        spelling_.reset(spell_->word);
        typed_.clear();
        speller_ = lastSpeller_[turn_];
        nextSpeller(ctx);
        lastSpeller_[turn_] = speller_;
        phase_ = Phase::Spell;
        lasts(ctx, FIRST_MS);
        ctx.changed();
    }

    int count(int team) const {
        int n = 0;
        for (int s = 0; s < PartyRules::MAX; ++s) n += team_[s] == team ? 1 : 0;
        return n;
    }

    void finish(Ctx& ctx) {
        if (spelling_.spelt()) {
            const int p = PartyRules::spellPoints(spelling_.length());
            teamPoints_[turn_] += p;
            for (int s = 0; s < PartyRules::MAX; ++s) {
                if (team_[s] == turn_) ctx.points[s] += p;
            }
        }
        phase_ = Phase::Reveal;
        lasts(ctx, REVEAL_MS);
        ctx.changed();
    }

    Phase phase_ = Phase::Done;
    int8_t team_[PartyRules::MAX] = {};
    int teamPoints_[2] = {};
    int lastSpeller_[2] = {-1, -1};
    int turn_ = 1;
    int word_ = 0;
    int speller_ = -1;
    std::vector<int> used_;
    const PartyContent::Spell* spell_ = &PartyContent::SPELLS[0];
    PartyRules::Spelling spelling_;
    std::string typed_;
};

}   // namespace

Game& spellGame() {
    static SpellGame g;
    return g;
}

}   // namespace HostParty
