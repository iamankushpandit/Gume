// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The console's own quizzes as a group game: the question on the television,
 * its answers on every phone. The leader picks a quiz -- Flags, Space, Math,
 * any of the courses in PartyQuizzes.cpp and PartyQuizMaps.cpp -- and then
 * how hard; eight questions climb through that band of the course's levels.
 * Each player has one try, and the first right answer scores most, by the
 * number race's rules (PartyRules::Race), so the room races the same
 * questions a player meets alone. This file knows no course: it asks a
 * PartyQuiz::Source for a question and draws whatever picture it names.
 *
 * The question on screen is made in the console's language, and made again,
 * from the same level and seed and in the same order on the buttons, if the
 * language is changed while it is up. Which questions the room has had is
 * kept by their English, so a change of language cannot ask one twice. */
#include "HostPartyGame.h"
#include "PartyQuiz.h"
#include "PartyRules.h"
#include "map_n_flag.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace HostParty {
namespace {

/* PartyRules.h names the four bands and stays free of the firmware's
 * headers (party_rules_test builds it alone); the names are marked here so
 * the translation tools find them, and translated where they are shown. */
constexpr const char* BAND_NAMES[] = {Lang::key("First steps"), Lang::key("Further on"), Lang::key("The hardest"),
                                      Lang::key("All the way up")};
static_assert(sizeof(BAND_NAMES) / sizeof(BAND_NAMES[0]) == PartyRules::QUIZ_BANDS, "one name a band");

using HostStage::Align;
using HostStage::Canvas;
using PartyQuiz::Picture;

constexpr uint32_t ANSWER_MS = 20000;   // a sentence to read, not only a sum
constexpr uint32_t REVEAL_MS = 5000;
constexpr int REDRAWS = 40;             // draws for a question not asked yet
constexpr float PI = 3.14159265f;

uint32_t argb(uint8_t r, uint8_t g, uint8_t b) { return 0xFF000000u | (r << 16) | (g << 8) | b; }

uint32_t mix(uint32_t over, uint32_t under, unsigned a) {
    auto ch = [&](int sh) {
        return (((over >> sh) & 0xFF) * a + ((under >> sh) & 0xFF) * (255 - a)) / 255;
    };
    return 0xFF000000u | (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

class QuizGame : public Game {
public:
    QuizGame() {
        int t = 0, p = 0;
        const PartyQuiz::Source* text = PartyQuiz::textSources(t);
        const PartyQuiz::Source* pics = PartyQuiz::pictureSources(p);
        for (int i = 0; i < p; ++i) sources_.push_back(&pics[i]);
        for (int i = 0; i < t; ++i) sources_.push_back(&text[i]);
        /* By title, as the launcher lists the games. */
        std::sort(sources_.begin(), sources_.end(),
                  [](const PartyQuiz::Source* a, const PartyQuiz::Source* b) { return std::strcmp(a->title, b->title) < 0; });
    }

    const char* id() const override { return "quiz"; }
    const char* title() const override { return quiz_ ? quiz_->title : Lang::key("Quiz time"); }
    const char* howTo() const override {
        return Lang::key("Pick one of the console's quizzes. The question is on the TV and the answers on your "
                         "phone: one try each, and the first right answer scores the most.");
    }

    std::string choosing() const override {
        if (!quiz_) return Lang::tr("Which quiz?");
        if (band_ < 0) return Lang::tr("How hard?");
        return std::string();
    }
    std::vector<std::string> choices() const override {
        std::vector<std::string> out;
        if (!quiz_) {
            for (const PartyQuiz::Source* s : sources_) out.push_back(Lang::tr(s->title));
        } else if (band_ < 0) {
            for (int b = 0; b < PartyRules::QUIZ_BANDS; ++b) {
                int lo, hi;
                PartyRules::quizBand(quiz_->levels, b, lo, hi);
                const char* name = Lang::tr(PartyRules::quizBandName(b));
                out.push_back(lo == hi ? fmt(Lang::tr("%s, level %d"), name, lo)
                                       : fmt(Lang::tr("%s, levels %d-%d"), name, lo, hi));
            }
        }
        return out;
    }
    void choose(int i) override {
        if (!quiz_) {
            if (i >= 0 && i < static_cast<int>(sources_.size())) quiz_ = sources_[static_cast<size_t>(i)];
        } else if (band_ < 0 && i >= 0 && i < PartyRules::QUIZ_BANDS) {
            band_ = i;
        }
    }
    bool unchoose() override {
        if (band_ >= 0) band_ = -1;
        else if (quiz_) quiz_ = nullptr;
        else return false;
        return true;
    }
    void resetChoices() override {
        quiz_ = nullptr;
        band_ = -1;
    }

    void start(Ctx& ctx) override {
        question_ = 0;
        asked_.clear();
        next(ctx);
    }

    void message(Ctx& ctx, int seat, const std::string& verb, const std::string& arg) override {
        if (phase_ != Phase::Answer || verb != "opt" || arg.empty() || arg.size() > 2) return;
        const int choice = std::atoi(arg.c_str());
        if (choice < 0 || choice >= q_.count) return;
        if (race_.answer(seat, choice) == PartyRules::Race::Try::Again) return;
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
        if (phase_ == Phase::Done) return;
        if (Lang::current() != lang_) {
            /* Settings changed the language under the question: the same
             * question, the answers on the same buttons, in the new words. */
            PartyQuiz::Question q{};
            if (quiz_ && quiz_->make(static_cast<uint8_t>(level_), seed_, q, Lang::tr)) q_ = q;
            lang_ = Lang::current();
            ctx.changed();
        }
        if (ctx.now >= until_) skip(ctx);
    }
    bool over() const override { return phase_ == Phase::Done; }
    void skip(Ctx& ctx) override {
        if (phase_ == Phase::Answer) reveal(ctx);
        else if (phase_ == Phase::Reveal) next(ctx);
    }

    std::string status(const Ctx& ctx) const override {
        std::string s = fmt(Lang::tr("Question %d of %d"), question_, PartyRules::QUIZ_QUESTIONS);
        if (quiz_) {
            s += "   " + fmt(Lang::tr("Level %u: %s"), static_cast<unsigned>(level_),
                             Lang::tr(quiz_->levelName(static_cast<uint8_t>(level_))));
        }
        if (phase_ == Phase::Answer) s += "   " + fmt(Lang::tr("%d s"), secondsLeft(ctx.now, until_));
        return s;
    }

    void phone(const Ctx& ctx, int seat, std::string& j) const override {
        j += ",\"phase\":\"" + std::string(phase_ == Phase::Answer ? "answer" : "reveal") + "\"";
        j += ",\"q\":" + jsonText(q_.text) + ",\"subject\":" + jsonText(q_.subject);
        j += ",\"pic\":" + std::string(q_.picture != Picture::None ? "true" : "false");
        j += ",\"n\":" + std::to_string(question_);
        j += ",\"sec\":" + std::to_string(secondsLeft(ctx.now, until_));
        j += ",\"done\":" + std::string(race_.tried(seat) ? "true" : "false");
        j += ",\"choice\":" + std::to_string(race_.choiceOf(seat));
        j += ",\"opts\":[";
        for (int i = 0; i < q_.count; ++i) j += (i ? "," : "") + jsonText(shown(i));
        j += "]";
        if (race_.tried(seat)) j += ",\"right\":" + std::string(race_.placeOf(seat) >= 0 ? "true" : "false");
        if (phase_ == Phase::Reveal) {
            j += ",\"answer\":" + std::to_string(right_) + ",\"got\":" + std::to_string(race_.pointsOf(seat));
        }
    }

    void paint(const Ctx& ctx, Canvas& c, float x, float y, float w, float h) override {
        const bool shown = phase_ == Phase::Reveal;
        const bool pic = q_.picture != Picture::None;
        /* The question across the top, in two lines' height: a longer
         * translation is set smaller to fit it. */
        const float cap = h * 0.055f;
        c.paragraph(x + w * 0.04f, y + h * 0.1f, w * 0.92f, q_.text, cap, cap * 1.6f, HostStage::INK, Align::Centre, 2);
        const float bodyTop = y + h * 0.22f, bodyH = h * 0.66f;
        float optX, optW;
        int cols;
        if (pic) {
            /* The picture on the left, the answers in a column beside it. */
            const float side = std::min(w * 0.44f, bodyH);
            picture(c, x + w * 0.03f, bodyTop, w * 0.44f, bodyH, side);
            optX = x + w * 0.5f;
            optW = w * 0.47f;
            cols = 1;
        } else {
            const float sub = q_.subject[0] ? bodyH * 0.26f : 0;
            if (q_.subject[0]) {
                c.text(x + w / 2, bodyTop + sub * 0.78f, q_.subject, sub * 0.62f, HostStage::ACCENT,
                       Align::Centre, w * 0.9f);
            }
            optX = x + w * 0.08f;
            optW = w * 0.84f;
            cols = 2;
            options(ctx, c, optX, bodyTop + sub + bodyH * 0.04f, optW, bodyH - sub - bodyH * 0.04f, cols, shown);
            footer(ctx, c, x, y, w, h, shown);
            return;
        }
        options(ctx, c, optX, bodyTop, optW, bodyH, cols, shown);
        footer(ctx, c, x, y, w, h, shown);
    }

private:
    enum class Phase : uint8_t { Answer, Reveal, Done };

    const char* shown(int i) const { return q_.options[order_[i]]; }

    void options(const Ctx& ctx, Canvas& c, float x, float y, float w, float h, int cols, bool shown) {
        const int rows = (q_.count + cols - 1) / cols;
        const float gap = std::min(w, h) * 0.04f;
        const float cw = (w - (cols - 1) * gap) / cols;
        const float ch = std::min((h - (rows - 1) * gap) / rows, cw * 0.5f);
        const float top = y + (h - rows * ch - (rows - 1) * gap) / 2;
        const float cap = std::min(ch * 0.3f, cw * 0.1f);
        for (int i = 0; i < q_.count; ++i) {
            const float cx = x + (i % cols) * (cw + gap), cy = top + (i / cols) * (ch + gap);
            const bool right = shown && i == right_;
            c.roundRect(cx, cy, cw, ch, ch * 0.2f, right ? HostStage::GOOD : HostStage::CARD);
            c.text(cx + ch * 0.22f, cy + ch * 0.5f + cap * 0.5f, std::string(1, static_cast<char>('A' + i)), cap,
                   right ? HostStage::GROUND : HostStage::DIM);
            float textRight = cx + cw - ch * 0.15f;
            if (shown) {
                /* Who chose it, in their colours. */
                float dx = cx + cw - ch * 0.25f;
                for (int s = PartyRules::MAX - 1; s >= 0; --s) {
                    if (!ctx.room.valid(s) || race_.choiceOf(s) != i) continue;
                    c.disc(dx, cy + ch * 0.5f, ch * 0.12f, HostStage::seatColour(s));
                    dx -= ch * 0.3f;
                }
                textRight = std::min(textRight, dx + ch * 0.1f);
            }
            const float left = cx + ch * 0.55f;
            c.text((left + textRight) / 2, cy + ch * 0.5f + cap * 0.5f, this->shown(i), cap,
                   right ? HostStage::GROUND : HostStage::INK, Align::Centre, textRight - left);
        }
    }

    void footer(const Ctx& ctx, Canvas& c, float x, float y, float w, float h, bool shown) {
        const float foot = y + h * 0.97f, fcap = h * 0.05f;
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
        c.text(x + w / 2, foot,
               line.empty() ? std::string(Lang::tr("Nobody got this one")) : fmt(Lang::tr("Fastest: %s"), line.c_str()),
               fcap,
               line.empty() ? HostStage::DIM : HostStage::ACCENT, Align::Centre, w * 0.95f);
    }

    /* ---- The pictures ---- */

    void picture(Canvas& c, float x, float y, float w, float h, float side) {
        const float cx = x + w / 2, cy = y + h / 2;
        switch (q_.picture) {
            case Picture::Flag: image(c, mnf_flag(q_.code), x, y, w, h, false); break;
            case Picture::StateFlag: image(c, mnf_state_flag(q_.code), x, y, w, h, false); break;
            case Picture::StateMap: image(c, mnf_state_map(q_.code), x, y, w, h, true); break;
            case Picture::Clock: clock(c, cx, cy, side * 0.46f); break;
            case Picture::Pie: pie(c, cx, cy, side * 0.44f, q_.a, q_.b); break;
            case Picture::TwoPies: {
                const float r = std::min(w * 0.22f, h * 0.36f);
                const float lx = x + w * 0.27f, rx = x + w * 0.73f, py = y + h * 0.42f;
                pie(c, lx, py, r, q_.a, q_.b);
                pie(c, rx, py, r, q_.c, q_.d);
                const float cap = r * 0.4f;
                c.text(lx, py + r + cap * 2.2f, fraction(q_.a, q_.b), cap, HostStage::INK, Align::Centre);
                c.text(rx, py + r + cap * 2.2f, fraction(q_.c, q_.d), cap, HostStage::INK, Align::Centre);
                break;
            }
            case Picture::None: break;
        }
    }

    static std::string fraction(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

    /* map-n-flag's own pixels, as the solo games show them: each one a
     * square of whole real pixels, never smoothed. An outline is drawn in
     * StateMapGame's blue. */
    void image(Canvas& c, const mnf_img_t* img, float x, float y, float w, float h, bool tint) {
        if (!img || img->w == 0 || img->h == 0) return;
        const int u = c.unit();
        const int scale = std::max(1, static_cast<int>(std::min(w * u / img->w, h * u / img->h)));
        const int ow = img->w * scale, oh = img->h * scale;
        const int ox = static_cast<int>((x + w / 2) * u) - ow / 2, oy = static_cast<int>((y + h / 2) * u) - oh / 2;
        const uint32_t frame = HostStage::CARD, ink = argb(36, 132, 204);
        c.rect((ox - 2 * u) / static_cast<float>(u), (oy - 2 * u) / static_cast<float>(u),
               (ow + 4 * u) / static_cast<float>(u), (oh + 4 * u) / static_cast<float>(u), frame);
        std::vector<uint32_t>& px = c.raw();
        const uint32_t ground = tint ? HostStage::GROUND : 0xFFFFFFFFu;
        for (int yy = 0; yy < oh; ++yy) {
            const int ry = oy + yy;
            if (ry < 0 || ry >= c.realH()) continue;
            for (int xx = 0; xx < ow; ++xx) {
                const int rx = ox + xx;
                if (rx < 0 || rx >= c.realW()) continue;
                const uint32_t p = mnf_pixel_argb(img, static_cast<uint16_t>(xx / scale), static_cast<uint16_t>(yy / scale));
                const unsigned a = p >> 24;
                px[static_cast<size_t>(ry) * c.realW() + rx] = tint ? mix(ink, ground, a) : mix(p, ground, a);
            }
        }
    }

    void clock(Canvas& c, float cx, float cy, float r) {
        c.disc(cx, cy, r, HostStage::INK);
        c.ring(cx, cy, r, r * 0.04f, HostStage::DIM);
        const int marks = q_.b ? 60 : 12;
        for (int i = 0; i < marks; ++i) {
            const float a = i * 2 * PI / marks;
            const bool hour = i % (marks / 12) == 0;
            const float in = r * (hour ? 0.84f : 0.9f);
            c.line(cx + std::sin(a) * in, cy - std::cos(a) * in, cx + std::sin(a) * r * 0.95f,
                   cy - std::cos(a) * r * 0.95f, r * (hour ? 0.03f : 0.012f), HostStage::GROUND);
        }
        for (int n = 1; n <= 12; ++n) {
            const float a = n * PI / 6;
            const float cap = r * 0.13f;
            c.text(cx + std::sin(a) * r * 0.7f, cy - std::cos(a) * r * 0.7f + cap / 2, std::to_string(n), cap,
                   HostStage::GROUND, Align::Centre);
        }
        const int t = q_.a % 720;
        const float ma = (t % 60) * 2 * PI / 60, ha = (t / 60.0f) * 2 * PI / 12;
        c.line(cx, cy, cx + std::sin(ha) * r * 0.5f, cy - std::cos(ha) * r * 0.5f, r * 0.07f, HostStage::GROUND);
        c.line(cx, cy, cx + std::sin(ma) * r * 0.8f, cy - std::cos(ma) * r * 0.8f, r * 0.04f, HostStage::BAD);
        c.disc(cx, cy, r * 0.06f, HostStage::GROUND);
    }

    /* `n` of `d` equal slices shaded, from twelve o'clock; the slices are
     * marked when there are few enough to count. */
    void pie(Canvas& c, float cx, float cy, float r, int n, int d) {
        if (d <= 0) return;
        c.disc(cx, cy, r, HostStage::CARD);
        if (n > 0) {
            const float end = 2 * PI * std::min(n, d) / d;
            const int steps = std::max(2, static_cast<int>(end / (2 * PI) * 96));
            std::vector<float> pts{cx, cy};
            for (int i = 0; i <= steps; ++i) {
                const float a = end * i / steps;
                pts.push_back(cx + std::sin(a) * r);
                pts.push_back(cy - std::cos(a) * r);
            }
            if (n >= d) c.disc(cx, cy, r, HostStage::ACCENT);
            else c.polygon(pts.data(), static_cast<int>(pts.size() / 2), HostStage::ACCENT);
        }
        if (d <= 24) {
            for (int i = 0; i < d; ++i) {
                const float a = 2 * PI * i / d;
                c.line(cx, cy, cx + std::sin(a) * r, cy - std::cos(a) * r, r * 0.025f, HostStage::GROUND);
            }
        }
        c.ring(cx, cy, r, r * 0.03f, HostStage::INK);
    }

    /* ---- Rounds ---- */

    void next(Ctx& ctx) {
        if (question_ >= PartyRules::QUIZ_QUESTIONS || !quiz_) {
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        level_ = PartyRules::quizLevel(quiz_->levels, band_ < 0 ? 0 : band_, question_);
        /* A question the stage can ask and the room has not had this game;
         * after REDRAWS, whatever the course gives. */
        bool ok = false;
        for (int tries = 0; tries < REDRAWS * 4 && !ok; ++tries) {
            /* Judged in English, shown in the console's language. */
            const uint32_t seed = static_cast<uint32_t>(ctx.rng());
            PartyQuiz::Question q{};
            if (!quiz_->make(static_cast<uint8_t>(level_), seed, q, Lang::asIs)) continue;
            std::string key = std::string(q.text) + "|" + q.subject + "|" + q.code + "|" + q.options[0] + "|" +
                              std::to_string(q.a) + "/" + std::to_string(q.b);
            if (tries < REDRAWS && std::find(asked_.begin(), asked_.end(), key) != asked_.end()) continue;
            PartyQuiz::Question display{};
            if (!quiz_->make(static_cast<uint8_t>(level_), seed, display, Lang::tr)) continue;
            q_ = display;
            seed_ = seed;
            lang_ = Lang::current();
            asked_.push_back(key);
            ok = true;
        }
        if (!ok) {   // a course that can never be asked here: end rather than spin
            phase_ = Phase::Done;
            ctx.changed();
            return;
        }
        right_ = PartyRules::quizShuffle(q_.count, ctx.rng, order_);
        ++question_;
        race_.reset(right_);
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

    std::vector<const PartyQuiz::Source*> sources_;
    const PartyQuiz::Source* quiz_ = nullptr;
    int band_ = -1;
    Phase phase_ = Phase::Done;
    int question_ = 0;
    int level_ = 1;
    int right_ = 0;
    int order_[4] = {0, 1, 2, 3};
    uint32_t until_ = 0;
    uint32_t seed_ = 0;                        // q_'s, to make it again in another language
    Lang::Id lang_ = Lang::Id::English;        // the language q_ is in
    PartyQuiz::Question q_{};
    std::vector<std::string> asked_;
    PartyRules::Race race_;
};

}   // namespace

Game& quizGame() {
    static QuizGame g;
    return g;
}

}   // namespace HostParty
