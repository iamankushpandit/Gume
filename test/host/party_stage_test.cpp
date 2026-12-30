// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the group games' own screens: the real controller, the
// eight real games and the real stage (host/src/HostParty*.cpp,
// HostStage.cpp), drawn in the television's own typeface.
//
//  - Every game's instructions are on the list of games and in its lobby to
//    the last word, in all five languages, on a television and on a 4:3
//    panel, and no smaller than can be read across a room. They used to stop
//    at the fifth line of a card, wherever the sentence was.
//  - No two lines of them touch, in any language: Hindi's marks stand above
//    a capital and hang below the line, so its lines keep their distance.
//  - Name one shows every answer given; it used to stop at twelve.
//  - The clock (issue 338) fits its band in every game, language and size,
//    and the piece painted again each second is the whole of what changed:
//    painted alone it leaves the very picture painting everything does.
//  - How to join (issue 326) says all of it in every language and size, ticks
//    each step as it happens and goes on to the games by itself; opened with
//    somebody in the room it starts there. The search finds the tile by each
//    game's name.
//  - A question is announced first, everybody answering lets the clock run
//    out rather than jump, and Next pressed twice skips no question.
//  - The games take their questions from BRAINO_SEED's generator: the same
//    seed asks the same, another seed something else. A game that seeds
//    itself from the system fails here.
//
// Run by CI through tools/run_host_tests.py; by hand, from the repository's
// root:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I test/host/stage -I host/src -I src -I src/games -I host/shim test/host/party_stage_test.cpp host/src/HostParty.cpp host/src/HostPartyMap.cpp host/src/HostPartyDraw.cpp host/src/HostPartyBluff.cpp host/src/HostPartySpell.cpp host/src/HostPartyRace.cpp host/src/HostPartyMore.cpp host/src/HostPartyNames.cpp host/src/HostPartyQuiz.cpp host/src/HostFlagArt.cpp host/src/HostFlagFile.cpp host/src/HostStateMapArt.cpp host/src/HostPartyJoin.cpp host/src/PartyContent.cpp host/src/PartyWorldMap.cpp host/src/PartyQuizzes.cpp host/src/HostText.cpp host/src/HostLangUtf8.cpp host/src/HostLangStrings.cpp host/src/HostLangGlyphs.cpp src/games/ElementData.cpp src/games/ElementDataTable.cpp src/games/GreWordTable.cpp src/ui/Lang.cpp src/ui/LangText.cpp -o party_stage_test && ./party_stage_test
//
// `./party_stage_test <folder>` also writes every one of those screens there
// as a .ppm, to be looked at.
#include "HostTextRun.h"

#include <cstdint>
#include <string>
#include <vector>

/* Every run of text the stage puts on the screen, as it is drawn. */
struct Drawn {
    std::string text;
    int capPx;
};
static std::vector<Drawn> drawn;
namespace HostTextRun {
template <typename Each>
int walkSeen(const char* s, int capPx, Each each) {
    drawn.push_back(Drawn{s, capPx});
    return walk(s, capPx, each);
}
}   // namespace HostTextRun
#define walk walkSeen
#include "../../host/src/HostStage.cpp"
#undef walk

#include "AnswerGrid.h"
#include "HostParty.h"
#include "HostPartyGame.h"
#include "HostSeed.h"
#include "PartyContent.h"
#include "PartyQuiz.h"
#include "PartyRules.h"
#include "ui/Lang.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

uint32_t HostSeed::of(uint32_t stream) {
    const char* seed = std::getenv("STAGE_SEED");
    return (seed ? static_cast<uint32_t>(std::atoi(seed)) : 1u) + stream * 0x9E3779B9u;
}
const PartyQuiz::Source* PartyQuiz::pictureSources(int& count) {
    count = 0;
    return nullptr;
}

static bool alone = false;       // the next picture is only what has changed
static Party::Room room;
static uint32_t now = 1000;
static const char* folder = nullptr;

struct Size {
    int w, h, unit;
    const char* name;
};
static void play(const char* id);
static void asked();
static const char* const GAME_IDS[] = {"map", "draw", "bluff", "spell", "race", "more", "names", "quiz"};
/* A 720p and a 1080p television, and the RG40XX V's own 4:3 panel. */
static const Size SIZES[] = {{1280, 720, 3, "720p"}, {1920, 1080, 4, "1080p"}, {640, 480, 2, "640x480"}};

static std::vector<uint32_t> shot;
static HostQr::Code code;        // none, until joining() has one

static void save(const uint32_t* px, const Size& s, const std::string& name) {
    const std::string path = std::string(folder) + "/" + name + "-" + s.name + ".ppm";
    if (FILE* f = std::fopen(path.c_str(), "wb")) {
        std::fprintf(f, "P6\n%d %d\n255\n", s.w, s.h);
        for (int i = 0; i < s.w * s.h; ++i) {
            const uint32_t p = px[i];
            const unsigned char rgb[3] = {static_cast<unsigned char>(p >> 16), static_cast<unsigned char>(p >> 8),
                                          static_cast<unsigned char>(p)};
            std::fwrite(rgb, 1, 3, f);
        }
        std::fclose(f);
    }
}

static void paint(const Size& s, const std::string& name) {
    drawn.clear();
    HostParty::tick(now);
    HostPhones::Overlay out;
    /* A url of its own each time, so that it is always painted. */
    static int n = 0;
    if (!alone) ++n;
    CHECK(HostParty::overlay(out, s.w, s.h, s.unit, std::string(static_cast<size_t>(1 + n % 2), ' '), code));
    shot.assign(out.argb, out.argb + static_cast<size_t>(s.w) * s.h);
    if (folder && out.argb) save(out.argb, s, name);
}

/* The capital, in real pixels, `said` was drawn at, all of its words in
 * order and nothing between them; 0 when they are not all there. */
static int saidAt(const std::string& said) {
    std::vector<std::string> words;
    std::istringstream in(said);
    for (std::string w; in >> w;) words.push_back(w);
    for (size_t from = 0; from < drawn.size(); ++from) {
        size_t w = 0;
        int cap = 0;
        for (size_t d = from; d < drawn.size() && w < words.size(); ++d) {
            std::istringstream line(drawn[d].text);
            bool fits = true;
            for (std::string l; fits && line >> l;) fits = w < words.size() && l == words[w] && ++w;
            if (!fits) break;
            cap = cap ? std::min(cap, drawn[d].capPx) : drawn[d].capPx;
            if (w == words.size()) return cap;
        }
    }
    return 0;
}

static void instructions() {
    HostParty::Game* const games[] = {&HostParty::mapGame(),  &HostParty::drawGame(), &HostParty::bluffGame(),
                                      &HostParty::spellGame(), &HostParty::raceGame(), &HostParty::moreGame(),
                                      &HostParty::namesGame(), &HostParty::quizGame()};
    int least[2][3] = {{99, 99, 99}, {99, 99, 99}};
    for (uint8_t l = 0; l < Lang::COUNT; ++l) {
        Lang::setCurrent(static_cast<Lang::Id>(l));
        const std::string lang = Lang::englishName(Lang::current());
        for (int s = 0; s < 3; ++s) {
            /* The height of a capital, as a share of the picture's: about
             * 1/70 on the list, whose cards are for the leader to choose
             * from, and 1/40 in the lobby, which the room reads. */
            const int listFloor = SIZES[s].h * 14 / 1000, lobbyFloor = SIZES[s].h * 25 / 1000;
            HostParty::close();
            HostParty::open();
            paint(SIZES[s], "list-" + lang);
            for (HostParty::Game* g : games) {
                const int cap = saidAt(Lang::tr(g->howTo()));
                least[0][s] = std::min(least[0][s], cap);
                if (cap < listFloor) std::printf("  ... %s, %s, on the list at %s: %d\n", g->id(), lang.c_str(), SIZES[s].name, cap);
                CHECK(cap >= listFloor);
            }
            for (HostParty::Game* g : games) {
                HostParty::message(0, std::string("pick ") + g->id(), now);
                while (!g->choosing().empty()) HostParty::message(0, "choose 0", now);
                paint(SIZES[s], std::string("lobby-") + g->id() + "-" + lang);
                const int cap = saidAt(Lang::tr(g->howTo()));
                least[1][s] = std::min(least[1][s], cap);
                if (cap < lobbyFloor) std::printf("  ... %s, %s, in the lobby at %s: %d\n", g->id(), lang.c_str(), SIZES[s].name, cap);
                CHECK(cap >= lobbyFloor);
                HostParty::message(0, "pick list", now);
            }
        }
    }
    for (int s = 0; s < 3; ++s) {
        std::printf("smallest capital at %s: %d px on the list, %d px in the lobby\n", SIZES[s].name, least[0][s], least[1][s]);
    }
    Lang::setCurrent(Lang::Id::English);
}

/* The tile's own screen, in a room nobody has joined yet. */
static void joining() {
    HostParty::Game* const games[] = {&HostParty::mapGame(),  &HostParty::drawGame(), &HostParty::bluffGame(),
                                      &HostParty::spellGame(), &HostParty::raceGame(), &HostParty::moreGame(),
                                      &HostParty::namesGame(), &HostParty::quizGame()};
    static const char* const STEPS[] = {"Scan this code with your phone's camera.", "Type your name.",
                                        "The first to join picks a game."};
    HostQr::Code square;
    square.size = 29;
    square.dark.assign(29 * 29, 0);
    for (size_t i = 0; i < square.dark.size(); i += 2) square.dark[i] = 1;
    HostParty::Door looking, none, open;
    looking.looking = true;
    open.how = {"Wi-Fi Braino-WXYZ, password abcd-efgh-jkmn", "http://192.168.1.20:8080"};
    HostParty::invite();
    CHECK(HostParty::up() && HostParty::inviting());
    for (uint8_t l = 0; l < Lang::COUNT; ++l) {
        Lang::setCurrent(static_cast<Lang::Id>(l));
        const std::string lang = Lang::englishName(Lang::current());
        for (const Size& s : SIZES) {
            const auto said = [&](const char* what, int perMille) {
                const int cap = saidAt(Lang::tr(what));
                if (cap < s.h * perMille / 1000) std::printf("  ... join, %s at %s: %d for \"%s\"\n", lang.c_str(), s.name, cap, what);
                CHECK(cap >= s.h * perMille / 1000);
            };
            code = HostQr::Code();
            HostParty::door(looking);
            paint(s, "join-looking-" + lang);
            said("Looking for networks", 25);
            HostParty::door(none);
            paint(s, "join-none-" + lang);
            said("Join a Wi-Fi network in Settings first.", 25);
            code = square;
            HostParty::door(open);
            paint(s, "join-" + lang);
            for (const char* step : STEPS) said(step, 25);
            for (const std::string& how : open.how) CHECK(saidAt(how) >= s.h * 14 / 1000);
            for (HostParty::Game* g : games) {
                said(g->title(), 14);
                said(g->inShort(), 14);
            }
            CHECK(saidAt("1") && saidAt("2") && saidAt("3"));
        }
    }
    Lang::setCurrent(Lang::Id::English);
    now += 60000;
    HostParty::tick(now);
    CHECK(HostParty::inviting());                   // nobody: it stays
    HostParty::door(open);
    open.phones = 1;
    HostParty::door(open);
    paint(SIZES[0], "join-scanned");
    CHECK(!saidAt("1") && saidAt("2") && saidAt("3"));   // a tick has no number
    int seat = -1;
    room.join(0, 100u + 'A', "Ana", now, seat);
    paint(SIZES[0], "join-joined");
    CHECK(!saidAt("1") && !saidAt("2") && saidAt("3") && saidAt("Ana 0"));
    now += HostParty::JOINED_MS - 1;
    HostParty::tick(now);
    CHECK(HostParty::inviting());
    ++now;
    HostParty::tick(now);
    CHECK(HostParty::up() && !HostParty::inviting());    // on to the games, by itself
    HostParty::back();
    CHECK(!HostParty::up());
    HostParty::invite();
    CHECK(HostParty::up() && !HostParty::inviting());    // somebody is here: the games at once
    HostParty::close();

    for (HostParty::Game* g : games) CHECK(HostParty::called(g->title()));
    CHECK(HostParty::called("pin") && !HostParty::called("") && !HostParty::called("zzz"));
    code = HostQr::Code();
    room.leave(seat);
}

/* What fit() promises any caller: every word, in the height asked for. */
static void paragraphs() {
    HostStage::Canvas c;
    c.resize(640, 480, 2);
    std::string s;
    for (int words = 1; words <= 60; ++words) {
        s += (words > 1 ? " " : "") + std::string("word") + std::to_string(words);
        for (int lines = 1; lines <= 6; ++lines) {
            const HostStage::Paragraph p = c.fit(s, 150, 8, 14, lines);
            std::string all;
            for (const std::string& l : p.lines) all += (all.empty() ? "" : " ") + l;
            CHECK(all == s);
            CHECK(p.depth() <= (lines - 1) * 14 + 0.02f || p.cap * 2 < 4);
            CHECK(p.cap <= 8);
        }
    }
    CHECK(c.fit("", 100, 8, 14, 3).lines.empty());
}

/* The clear rows, in real pixels, between two lines of text drawn centred,
 * the second's baseline `down` below the first's: the least over every
 * column both have ink in, 99 where they share none. */
static int clearRows(const std::string& above, const std::string& below, int capPx, int down) {
    std::vector<int> low(4000, -9999), high(4000, 9999);
    const auto ink = [&](const std::string& s, bool first) {
        const int left = 2000 - HostTextRun::width(s.c_str(), capPx) / 2;
        HostTextRun::walk(s.c_str(), capPx, [&](const HostText::Glyph& g, int gx, int gy) {
            for (int j = 0; j < g.h; ++j) {
                for (int i = 0; i < g.w; ++i) {
                    const int x = left + gx + g.xoff + i, y = gy + g.yoff + j;
                    if (g.alpha[j * g.w + i] < 64 || x < 0 || x >= 4000) continue;
                    if (first) low[x] = std::max(low[x], y);
                    else high[x] = std::min(high[x], y + down);
                }
            }
        });
    };
    ink(above, true);
    ink(below, false);
    int least = 99;
    for (int x = 0; x < 4000; ++x) {
        if (low[x] > -9999 && high[x] < 9999) least = std::min(least, high[x] - low[x] - 1);
    }
    return least;
}

/* The instructions in the shapes the list and the lobby ask fit() for, and
 * in others round them, so that the lines fall many ways. */
static void lineGaps() {
    HostParty::Game* const games[] = {&HostParty::mapGame(),  &HostParty::drawGame(), &HostParty::bluffGame(),
                                      &HostParty::spellGame(), &HostParty::raceGame(), &HostParty::moreGame(),
                                      &HostParty::namesGame(), &HostParty::quizGame()};
    for (uint8_t l = 0; l < Lang::COUNT; ++l) {
        Lang::setCurrent(static_cast<Lang::Id>(l));
        int least = 99, touching = 0;
        for (const Size& s : SIZES) {
            HostStage::Canvas c;
            c.resize(s.w, s.h, s.unit);
            for (HostParty::Game* g : games) {
                const std::string how = Lang::tr(g->howTo());
                for (const float cap : {4.f, 5.5f}) {
                    for (int wide = 14; wide <= 38; wide += 3) {
                        for (const int lines : {4, 6}) {
                            const HostStage::Paragraph p = c.fit(how, wide * cap, cap, cap * 1.8f, lines);
                            const int capPx = static_cast<int>(std::lround(p.cap * s.unit));
                            if (capPx < s.h * 12 / 1000) continue;   // smaller than a game may ask for
                            for (size_t i = 0; i + 1 < p.lines.size(); ++i) {
                                const int gap = clearRows(p.lines[i], p.lines[i + 1], capPx,
                                                          static_cast<int>(p.lead * s.unit));
                                least = std::min(least, gap);
                                touching += gap < 1;
                            }
                        }
                    }
                }
            }
        }
        std::printf("lines in %s: %d clear rows at the least, %d touching\n", Lang::englishName(Lang::current()), least,
                    touching);
        CHECK(touching == 0);
    }
    Lang::setCurrent(Lang::Id::English);
}

static std::string field(const std::string& json, const char* name) {
    const std::string key = std::string("\"") + name + "\":\"";
    const size_t at = json.find(key);
    return at == std::string::npos ? "" : json.substr(at + key.size(), json.find('"', at + key.size()) - at - key.size());
}

/* Eight players, three answers each, all of them different, or as many as
 * the longest of the console's lists has for one letter. */
static void answers() {
    int most = 0;
    for (int i = 0; i < PartyContent::NAME_LIST_COUNT; ++i) {
        const PartyContent::NameList& l = PartyContent::NAME_LISTS[i];
        for (char c = 'a'; c <= 'z'; ++c) most = std::max(most, PartyRules::namesWith(c, l.names, l.count));
    }
    most = std::min(most, 24);
    std::printf("most answers to one question: %d\n", most);
    CHECK(most > 12);
    for (const int want : {5, 12, most}) {
        std::vector<std::string> given;
        const PartyContent::NameList* list = nullptr;
        for (int tries = 0; tries < 4000 && static_cast<int>(given.size()) < want; ++tries) {
            play("names");
            asked();
            const std::string told = HostParty::phoneJson(0);
            for (int i = 0; i < PartyContent::NAME_LIST_COUNT; ++i) {
                if (field(told, "list") == PartyContent::NAME_LISTS[i].id) list = &PartyContent::NAME_LISTS[i];
            }
            given.clear();
            for (int i = 0; list && i < list->count && static_cast<int>(given.size()) < want; ++i) {
                const std::string first = PartyRules::firstName(list->names[i]), bare = PartyRules::reduce(first.c_str());
                if (!bare.empty() && bare[0] == field(told, "letter")[0]) given.push_back(first);
            }
        }
        CHECK(static_cast<int>(given.size()) == want);
        if (static_cast<int>(given.size()) != want) continue;
        for (size_t i = 0; i < given.size(); ++i) {
            HostParty::message(static_cast<int>(i % 8), "g name " + given[i], now);
        }
        HostParty::message(0, "next", now);   // the round over, with some unsaid
        for (const Size& s : SIZES) {
            paint(s, "names-" + std::to_string(want));
            for (const std::string& g : given) {
                const int cap = saidAt(g);
                if (cap < s.h * 14 / 1000) std::printf("  ... %s, one of %d at %s: %d\n", g.c_str(), want, s.name, cap);
                CHECK(cap >= s.h * 14 / 1000);
            }
        }
    }
    for (int n = 0; n <= 24; ++n) {
        const AnswerGrid::Grid g = AnswerGrid::layout(n, 82, 20.4f);
        CHECK(g.cols * g.rows >= n);
        CHECK(g.rows * g.rowH <= 82.01f);
        CHECK(n > 12 || g.rowH > 20.3f);
        CHECK(g.cols == (n <= 8 ? 2 : 3));
    }
}

/* A game picked, its choices made and started, at its first question. */
static void play(const char* id) {
    HostParty::close();
    HostParty::message(0, std::string("pick ") + id, now);
    for (int i = 0; i < 2 && std::strcmp(id, "quiz") == 0; ++i) HostParty::message(0, "choose 0", now);
    HostParty::message(0, "start", now);
}
static void asked() {
    now += HostParty::READY_MS;
    HostParty::tick(now);
}
static long number(const std::string& json, const char* name) {
    const size_t at = json.find(std::string("\"") + name + "\":");
    return at == std::string::npos ? -1 : std::atol(json.c_str() + at + std::strlen(name) + 3);
}

static void clocks() {
    for (uint8_t l = 0; l < Lang::COUNT; ++l) {
        Lang::setCurrent(static_cast<Lang::Id>(l));
        const std::string lang = Lang::englishName(Lang::current());
        for (const char* id : GAME_IDS) {
            for (const Size& s : SIZES) {
                play(id);
                const auto moment = [&](const char* what) {
                    paint(s, std::string("clock-") + id + "-" + what + "-" + lang);
                    CHECK(!drawn.empty());
                    if (Lang::current() != Lang::Id::English) return;   // the pixels are any language's
                    paint(s, "");   // the map is drawn on its first picture and copied after it
                    now += 1000;
                    alone = true;
                    paint(s, "");
                    alone = false;
                    const std::vector<uint32_t> piece = shot;
                    const size_t texts = drawn.size();
                    paint(s, "");
                    CHECK(piece == shot);
                    if (piece != shot) std::printf("  ... %s, %s, %s at %s\n", id, what, lang.c_str(), s.name);
                    CHECK(texts <= 3);          // the seconds and the words beside them, no more
                };
                paint(s, std::string("clock-") + id + "-ready-" + lang);
                CHECK(saidAt(Lang::tr("Get ready")) >= s.h * 14 / 1000);
                asked();
                moment("ask");
                now += static_cast<uint32_t>(number(HostParty::phoneJson(0), "left")) - 4400;
                moment("low");
                HostParty::message(0, "next", now);
                if (std::strcmp(id, "bluff") == 0) HostParty::message(0, "next", now);
                CHECK(field(HostParty::phoneJson(0), "phase") == "reveal");
                moment("reveal");
            }
        }
    }
    Lang::setCurrent(Lang::Id::English);
}

/* Which is more?, its answer up: the dots of a full room, all on one card, lie
 * on bare card and never on the name or the figure (issue 416). The same
 * question is drawn with nobody's pick and with everybody's, and what the dots
 * changed, with a rim round it, has to have been card. */
static void dotsKeepClear() {
    HostParty::Game& g = HostParty::moreGame();
    int points[Party::MAX_PLAYERS] = {}, twoLines = 0;
    const uint32_t cards[] = {0xFF000000u | HostStage::GOOD, 0xFF000000u | HostStage::CARD};
    for (uint8_t l = 0; l < Lang::COUNT; ++l) {
        Lang::setCurrent(static_cast<Lang::Id>(l));
        for (const Size& s : SIZES) {
            std::mt19937 one(7 + l), two(7 + l);
            const float W = static_cast<float>(s.w) / s.unit, H = static_cast<float>(s.h) / s.unit;
            const auto reveal = [&](std::mt19937& rng, int round, bool picked, HostStage::Canvas& c) {
                HostParty::Ctx ctx{room, now, rng, points, nullptr};
                g.start(ctx);
                for (int r = 0; r < round; ++r) {
                    g.skip(ctx);
                    g.skip(ctx);
                }
                for (int p = 0; picked && p < Party::MAX_PLAYERS; ++p) g.message(ctx, p, "side", round % 2 ? "1" : "0");
                g.skip(ctx);
                CHECK(g.reveals());
                c.resize(s.w, s.h, s.unit);
                c.clear(HostStage::GROUND);
                g.paint(ctx, c, W * 0.03f, H * 0.16f, W * 0.94f, H * 0.68f);
            };
            for (int round = 0; round < 8; ++round) {
                HostStage::Canvas bare, dotted;
                one.seed(7u + l);
                two.seed(7u + l);
                reveal(one, round, false, bare);
                drawn.clear();
                reveal(two, round, true, dotted);
                twoLines += drawn.size() > 7 ? 1 : 0;
                int dots = 0, on = 0;
                for (int y = 2; y < s.h - 2; ++y) {
                    for (int x = 2; x < s.w - 2; ++x) {
                        const size_t at = static_cast<size_t>(y) * s.w + x;
                        if (bare.pixels()[at] == dotted.pixels()[at]) continue;
                        ++dots;
                        for (int j = -2; j <= 2; ++j) {
                            for (int i = -2; i <= 2; ++i) {
                                const uint32_t was = bare.pixels()[at + j * s.w + i] | 0xFF000000u;
                                on += was != cards[0] && was != cards[1] ? 1 : 0;
                            }
                        }
                    }
                }
                CHECK(dots > 0 && on == 0);
                if (on) std::printf("  ... %s at %s, question %d: a dot on the words\n", Lang::englishName(Lang::current()), s.name, round + 1);
                if (folder) save(dotted.pixels(), s, "dots-" + std::string(Lang::englishName(Lang::current())) + "-" + std::to_string(round + 1));
            }
        }
    }
    CHECK(twoLines > 0);             // names on two lines were among them
    Lang::setCurrent(Lang::Id::English);
}

/* From question to question, by the clock and by the leader's thumb. */
static void turns() {
    const auto phase = [] { return field(HostParty::phoneJson(0), "phase"); };
    play("race");
    CHECK(phase() == "ready" && number(HostParty::phoneJson(0), "left") == number(HostParty::phoneJson(0), "len"));
    HostParty::message(0, "g opt 0", now);          // nothing to answer yet
    HostParty::message(0, "next", now);             // and nothing to skip
    now += HostParty::READY_MS - 1;
    HostParty::tick(now);
    CHECK(phase() == "ready");
    ++now;
    HostParty::tick(now);
    CHECK(phase() == "answer" && HostParty::phoneJson(0).find("\"done\":false") != std::string::npos);
    CHECK(number(HostParty::phoneJson(0), "left") == number(HostParty::phoneJson(0), "len"));
    for (int s = 0; s < 7; ++s) HostParty::message(s, "g opt 0", now);
    CHECK(number(HostParty::phoneJson(0), "left") > 10000);
    HostParty::message(7, "g opt 1", now);
    CHECK(phase() == "answer" && number(HostParty::phoneJson(0), "left") == HostParty::RUN_OUT_MS);
    now += HostParty::RUN_OUT_MS;
    HostParty::tick(now);
    CHECK(phase() == "reveal" && field(HostParty::phoneJson(0), "next") == "Next sum in %d");
    HostParty::message(0, "next", now);
    HostParty::message(0, "next", now);
    CHECK(phase() == "ready" && field(HostParty::phoneJson(0), "ready") == "Sum 2 of 8");
    /* The one who had not answered is gone: the rest wait for nobody. */
    asked();
    for (int s = 0; s < 7; ++s) HostParty::message(s, "g opt 0", now);
    room.drop(7, now);
    HostParty::tick(now);
    CHECK(number(HostParty::phoneJson(0), "left") == HostParty::RUN_OUT_MS);
    int seat = -1;
    room.join(100u + 'H', 0, "", now, seat);
    CHECK(seat == 7);
    for (int i = 0; i < 40 && phase() != "reveal"; ++i) HostParty::message(0, "next", now);
    for (int n = 3; n <= 8; ++n) {
        HostParty::message(0, "next", now);
        asked();
        HostParty::message(0, "next", now);
    }
    CHECK(field(HostParty::phoneJson(0), "next") == "Scores in %d");
    /* Ended while the last second runs out: what everybody answered counts.
     * With one still thinking there is nothing to count yet. */
    for (const int answers : {8, 7}) {
        play("race");
        asked();
        for (int s = 0; s < answers; ++s) HostParty::message(s, "g opt " + std::to_string(s % 4), now);
        CHECK(phase() == "answer");
        HostParty::message(0, "end", now + 100);
        long points = 0;
        for (int s = 0; s < 8; ++s) points += number(HostParty::phoneJson(s), "points");
        CHECK(field(HostParty::phoneJson(0), "mode") == "scores" && (points > 0) == (answers == 8));
    }
}

/* Draw and guess with two players: they draw in turn, each as often as the
 * other, no word twice while there are others, until it is ended. */
static void twoDraw() {
    static Party::Room pair;
    int seat = -1;
    pair.join(0, 201u, "Ana", now, seat);
    pair.join(0, 202u, "Bo", now, seat);
    HostParty::attach(&pair, nullptr);
    HostParty::close();
    HostParty::message(0, "pick draw", now);
    HostParty::message(0, "start", now);
    asked();
    std::vector<std::string> words;
    int drew[2] = {};
    for (int turn = 0; turn < PartyContent::DRAW_WORD_COUNT; ++turn) {
        const int d = turn % 2;
        const std::string told = HostParty::phoneJson(d);
        CHECK(field(told, "mode") == "play" && field(told, "phase") == "draw");
        CHECK(field(HostParty::phoneJson(1 - d), "phase") == "guess");
        const std::string word = field(told, "word");
        for (const std::string& w : words) CHECK(w != word);
        words.push_back(word);
        ++drew[d];
        if (turn < 4) {   // by the clock: the drawing, then the word shown
            CHECK(field(HostParty::phoneJson(d), "next").empty());
            for (int s = 0; s < 76 + 12 && field(HostParty::phoneJson(1 - d), "phase") != "draw"; ++s) HostParty::tick(now += 1000);
        } else {
            HostParty::message(0, "next", now);
            CHECK(field(HostParty::phoneJson(0), "next") == "Next drawing in %d");   // never the scores
            HostParty::message(0, "next", now);
            asked();
        }
    }
    CHECK(drew[0] - drew[1] <= 1 && drew[0] >= 3);
    CHECK(field(HostParty::phoneJson(0), "phase") == "draw" || field(HostParty::phoneJson(1), "phase") == "draw");
    HostParty::message(1, "end", now);   // not the one who leads
    CHECK(field(HostParty::phoneJson(0), "mode") == "play");
    HostParty::message(0, "end", now);
    CHECK(field(HostParty::phoneJson(0), "mode") == "scores");
    HostParty::message(0, "end", now);
    CHECK(field(HostParty::phoneJson(0), "mode") == "off");
    HostParty::close();
    HostParty::attach(&room, nullptr);
}

/* Every other game asks two players all its questions, by the clock alone and
 * with nobody answering: none is over early because the room is small. */
static void twoPlayAll() {
    static Party::Room pair;
    int seat = -1;
    pair.join(0, 211u, "Ana", now, seat);
    pair.join(0, 212u, "Bo", now, seat);
    HostParty::attach(&pair, nullptr);
    const struct { const char* id; int rounds; } GAMES[] = {{"map", 6},  {"bluff", 5}, {"spell", 8}, {"race", 8},
                                                             {"more", 8}, {"names", 6}, {"quiz", 8}};
    for (const auto& g : GAMES) {
        HostParty::close();
        HostParty::message(0, std::string("pick ") + g.id, now);
        if (std::strcmp(g.id, "quiz") == 0) {
            HostParty::message(0, "choose 0", now);
            HostParty::message(0, "choose 0", now);
        }
        HostParty::message(0, "start", now);
        int rounds = 0;
        std::string was;
        for (int s = 0; s < 2000 && field(HostParty::phoneJson(0), "mode") == "play"; ++s) {
            const std::string phase = field(HostParty::phoneJson(0), "phase");
            if (phase == "reveal" && was != "reveal") ++rounds;
            was = phase;
            HostParty::tick(now += 1000);
        }
        if (rounds != g.rounds) std::printf("  ... %s asked two players %d of %d\n", g.id, rounds, g.rounds);
        CHECK(rounds == g.rounds);
        CHECK(field(HostParty::phoneJson(0), "mode") == "scores");
    }
    HostParty::close();
    HostParty::attach(&room, nullptr);
}

/* Somebody new in a seat starts with none of its last player's points, and
 * nobody else loses any. */
static void newcomer() {
    static Party::Room pair;
    int seat = -1;
    pair.join(0, 221u, "Ana", now, seat);
    pair.join(0, 222u, "Bo", now, seat);
    HostParty::attach(&pair, nullptr);
    HostParty::close();
    HostParty::message(0, "pick draw", now);
    HostParty::message(0, "start", now);
    asked();
    const std::string word = field(HostParty::phoneJson(0), "word");
    CHECK(!word.empty());
    HostParty::message(1, "g guess " + word, now);
    HostParty::tick(now += HostParty::RUN_OUT_MS);   // everybody has it: the drawing ends, and its drawer is paid
    CHECK(HostParty::phoneJson(0).find("\"points\":2") != std::string::npos);
    CHECK(HostParty::phoneJson(1).find("\"points\":5") != std::string::npos);
    pair.leave(1);
    CHECK(pair.join(0, 223u, "Cy", now, seat) == Party::Join::Joined && seat == 1);
    HostParty::newPlayer(seat);
    CHECK(HostParty::phoneJson(1).find("\"points\":0") != std::string::npos);
    CHECK(HostParty::phoneJson(0).find("\"points\":2") != std::string::npos);
    HostParty::close();
    HostParty::attach(&room, nullptr);
}

/* Ended in the middle of a drawing, by End or by Back, the scores are shown,
 * and the one drawing has the points of everybody who had guessed it. Left
 * with one player, nobody draws for nobody: it waits for a second. */
static void cutShort() {
    static Party::Room three;
    int seat = -1;
    three.join(0, 231u, "Ana", now, seat);
    three.join(0, 232u, "Bo", now, seat);
    three.join(0, 233u, "Cy", now, seat);
    HostParty::attach(&three, nullptr);
    for (const bool byBack : {false, true}) {
        HostParty::close();
        HostParty::message(0, "pick draw", now);
        HostParty::message(0, "start", now);
        asked();
        HostParty::message(1, "g guess " + field(HostParty::phoneJson(0), "word"), now);
        if (byBack) HostParty::back();
        else HostParty::message(0, "end", now);
        CHECK(field(HostParty::phoneJson(0), "mode") == "scores");
        CHECK(HostParty::phoneJson(0).find("\"points\":2") != std::string::npos);
        CHECK(HostParty::phoneJson(1).find("\"points\":5") != std::string::npos);
        CHECK(HostParty::phoneJson(2).find("\"points\":0") != std::string::npos);
        HostParty::back();
        CHECK(field(HostParty::phoneJson(0), "mode") == "pick");
    }
    HostParty::message(0, "pick draw", now);
    HostParty::message(0, "start", now);
    three.drop(1, now);
    three.drop(2, now);
    for (int s = 0; s < 200; ++s) HostParty::tick(now += 1000);
    CHECK(field(HostParty::phoneJson(0), "mode") == "play" && field(HostParty::phoneJson(0), "phase") == "reveal");
    HostParty::message(0, "next", now);
    CHECK(field(HostParty::phoneJson(0), "phase") == "reveal");
    CHECK(number(HostParty::phoneJson(0), "len") == 0 && field(HostParty::phoneJson(0), "next").empty());   // no clock runs
    CHECK(three.join(232u, 0, "", now, seat) == Party::Join::Rejoined);
    for (int s = 0; s < 8; ++s) HostParty::tick(now += 1000);
    CHECK(field(HostParty::phoneJson(1), "phase") == "draw");
    HostParty::close();
    HostParty::attach(&room, nullptr);
}

/* What each game asks a phone first, on one seed. */
static std::string questions() {
    std::string all;
    for (const char* id : GAME_IDS) {
        play(id);
        asked();
        /* Both teams' phones, so that Spelling bee's word is among them. */
        all += "@" + HostParty::phoneJson(0) + HostParty::phoneJson(1);
    }
    return all;
}

static std::string questionsOf(const char* self, const char* seed) {
    const std::string cmd = std::string("STAGE_SEED=") + seed + " '" + self + "' --questions";
    std::string out;
    if (FILE* p = popen(cmd.c_str(), "r")) {
        char buf[4096];
        while (size_t n = std::fread(buf, 1, sizeof buf, p)) out.append(buf, n);
        if (pclose(p) != 0) out.clear();
    }
    return out.empty() ? out : out.substr(out.find('@'));
}

static void seeded(const char* self) {
    auto split = [](const std::string& s) {
        std::vector<std::string> parts;
        std::istringstream in(s);
        for (std::string p; std::getline(in, p, '@');) {
            if (!p.empty()) parts.push_back(p);
        }
        return parts;
    };
    const std::vector<std::string> a = split(questionsOf(self, "7")), b = split(questionsOf(self, "7")),
                                   c = split(questionsOf(self, "8"));
    CHECK(a.size() == 8 && b.size() == 8 && c.size() == 8);
    for (size_t i = 0; i < 8 && a.size() == 8 && b.size() == 8 && c.size() == 8; ++i) {
        CHECK(a[i] == b[i]);
        CHECK(a[i] != c[i]);
        if (a[i] != b[i]) std::printf("  ... one seed, two answers: %s\n      %s\n", a[i].c_str(), b[i].c_str());
    }
}

int main(int argc, char** argv) {
    HostParty::attach(&room, nullptr);
    if (argc > 1 && std::strcmp(argv[1], "--questions") != 0) folder = argv[1];
    if (argc == 1 || folder) joining();
    for (const char* name : {"Ana", "Bo", "Cy", "Dee", "Eve", "Fin", "Gus", "Hal"}) {
        int seat = -1;
        room.join(0, 100u + static_cast<uint32_t>(name[0]), name, now, seat);
    }
    if (argc > 1 && std::strcmp(argv[1], "--questions") == 0) {
        /* Alone on its line: the controller logs to standard output too. */
        const std::string q = questions();
        std::printf("%s", q.c_str());
        return 0;
    }
    paragraphs();
    instructions();
    lineGaps();
    answers();
    clocks();
    dotsKeepClear();
    turns();
    twoDraw();
    twoPlayAll();
    newcomer();
    cutShort();
    seeded(argv[0]);
    std::printf("party_stage_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
