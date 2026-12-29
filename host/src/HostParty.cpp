// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostParty.h. */
#include "HostParty.h"

#include "HostLangUtf8.h"
#include "HostPartyGame.h"
#include "HostSeed.h"
#include "HostStage.h"
#include "PartyBand.h"
#include "engine/GameSearch.h"
#include "ui/Lang.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

namespace HostParty {

/* ---- What the games share ---- */

void Ctx::note(int seat, const std::string& text) {
    if (sendTo) sendTo(seat, "{\"t\":\"note\",\"text\":" + jsonText(text) + "}");
}

std::string jsonText(const std::string& s) {
    /* What the games compose is in the firmware's encoding (Lang::tr()); a
     * phone is sent UTF-8 (HostLangUtf8.h). A name typed on a phone is
     * ASCII and comes through as it is. */
    const std::string utf8 = HostLangUtf8::of(s);
    std::string r = "\"";
    for (unsigned char c : utf8) {
        if (c == '"' || c == '\\') r += '\\';
        if (c < 0x20) continue;
        r += static_cast<char>(c);
    }
    return r + "\"";
}

std::string cleanText(const std::string& s, size_t max) {
    std::string out;
    for (unsigned char c : s) {
        if (out.size() >= max) break;
        if (c < 0x20 || c > 0x7e) continue;
        if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += static_cast<char>(c);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

std::string fmt(const char* format, ...) {
    char buf[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buf, sizeof buf, format, args);
    va_end(args);
    return buf;
}

int secondsLeft(uint32_t now, uint32_t until) {
    return until > now ? static_cast<int>((until - now + 999) / 1000) : 0;
}

namespace {

using HostStage::Align;
using HostStage::Canvas;

enum class Mode : uint8_t { Off, Join, Pick, Lobby, Play, Scores };
const char* modeName(Mode m) {
    switch (m) {
        case Mode::Join: return "join";
        case Mode::Pick: return "pick";
        case Mode::Lobby: return "lobby";
        case Mode::Play: return "play";
        case Mode::Scores: return "scores";
        default: return "off";
    }
}

Game* const* games() {
    static Game* const list[] = {&mapGame(),  &drawGame(), &bluffGame(), &spellGame(),
                                 &raceGame(), &moreGame(), &namesGame(), &quizGame()};
    return list;
}
constexpr int GAME_COUNT = 8;

Party::Room* room = nullptr;
SendFn sendTo = nullptr;
Mode mode = Mode::Off;
Game* game = nullptr;
int points[Party::MAX_PLAYERS] = {};
/* Seeded by BRAINO_SEED when it is set, so a seeded run asks the same
 * questions (HostSeed.h). */
std::mt19937 rng{HostSeed::of(HostSeed::GROUP_GAMES)};
uint32_t lastNow = 0;
bool tell = false;
bool repaint = true;
bool delta = false;
std::string lastStatus;
Lang::Id lastLanguage = Lang::current();
Door way;                        // in, while Mode::Join shows it
uint32_t joinedAt = 0;

Canvas canvas;
uint32_t generation = 0;
int builtW = 0, builtH = 0, builtUnit = 0;
std::string builtUrl;
HostQr::Code builtQr;   // as well as the address: a new hotspot has the last one's, under a new password

/* The part of the game the clock was last set for, and the moment the room
 * is given before a question, during which the game stands still. */
uint32_t clockPart = 0;
bool clockRevealed = false;
uint32_t readyUntil = 0;
bool ready(uint32_t now) { return mode == Mode::Play && now < readyUntil; }
/* Emptying quickly since then, from this much of it. */
bool runningOut = false;
uint32_t ranOutFrom = 0;
float ranOutShare = 0;
int clockStep = -1;              // what of it was last drawn

/* Buttons on the television, in logical pixels, as last drawn. */
struct Stop {
    float x, y, w, h;
    enum Kind : uint8_t { Start, Next, End, Again, Other, PickGame, Choose, Unchoose } kind;
    int arg;
};
std::vector<Stop> stopList;

Ctx makeCtx(uint32_t now) {
    Ctx c{*room, now, rng, points, sendTo};
    return c;
}

void absorb(const Ctx& c) {
    if (c.repaint) repaint = true;
    if (c.tell) tell = true;
}

/* How much of the clock is left, 0 to 1. */
float clockShare(uint32_t now) {
    if (game->length() == 0) return 0;
    if (ready(now)) return std::min(1.f, 1.f - (static_cast<float>(readyUntil - now) - (READY_MS - 400)) / 400.f);
    if (runningOut) return ranOutShare * std::max(0.f, 1.f - static_cast<float>(now - ranOutFrom) / RUN_OUT_MS);
    const uint32_t left = game->until() > now ? game->until() - now : 0;
    return std::min(1.f, static_cast<float>(left) / static_cast<float>(game->length()));
}
/* And the seconds to write in it. */
int clockSeconds(uint32_t now) {
    if (ready(now)) return static_cast<int>(game->length() / 1000);
    if (runningOut) return static_cast<int>(std::ceil(clockShare(now) * static_cast<float>(game->length()) / 1000.f));
    return secondsLeft(now, game->until());
}

int answered(const Ctx& c, int& of) {
    int n = 0;
    of = 0;
    for (int s = 0; s < Party::MAX_PLAYERS; ++s) {
        if (!c.connected(s)) continue;
        ++of;
        n += game->has(s) ? 1 : 0;
    }
    return n;
}

/* After anything that can have moved the game on: a new part sets the clock
 * afresh, and everybody having answered lets it run out. */
void minuteTheClock(uint32_t now) {
    if (mode != Mode::Play || !game || game->over()) return;
    if (game->part() != clockPart) {
        clockPart = game->part();
        runningOut = false;
        if (clockRevealed && !game->reveals()) {
            readyUntil = now + READY_MS;
            game->later(READY_MS);
        }
        clockRevealed = game->reveals();
        repaint = tell = true;
    }
    if (ready(now)) return;
    Ctx c = makeCtx(now);
    int of = 0;
    const float share = clockShare(now);
    if (game->counts() && answered(c, of) == of && of > 0) game->hurry(now);
    if (game->hurried() && !runningOut) {
        ranOutShare = share;
        ranOutFrom = now;
        runningOut = tell = true;
    }
}

void setMode(Mode m) {
    mode = m;
    repaint = tell = true;
    std::printf("[party] %s%s%s\n", modeName(m), game ? " " : "", game ? game->id() : "");
    std::fflush(stdout);
}

void startGame(uint32_t now) {
    if (!game || room->connected() < game->minPlayers() || !game->choosing().empty()) return;
    std::fill(points, points + Party::MAX_PLAYERS, 0);
    Ctx c = makeCtx(now);
    game->start(c);
    absorb(c);
    setMode(Mode::Play);
    clockPart = game->part() - 1;
    clockRevealed = true;            // so the first question is announced as well
    minuteTheClock(now);
}

/* A game ended in the middle, by End or by Back, shows who won first; from
 * there both leave it. Draw and guess has no other way to its scores. */
void endPlay(uint32_t now) {
    if (game) {
        Ctx c = makeCtx(now);
        /* Everybody had answered and only the clock's last second was running
         * out: those answers count. */
        int of = 0;
        if (game->counts() && (game->hurried() || (answered(c, of) == of && of > 0))) game->skip(c);
        game->ended(c);
        absorb(c);
    }
    setMode(Mode::Scores);
}

void act(Stop::Kind kind, int arg, uint32_t now) {
    switch (kind) {
        case Stop::Start:
        case Stop::Again: startGame(now); break;
        case Stop::Next:
            /* Pressed twice, it must not skip the question it brought. */
            if (mode == Mode::Play && game && !ready(now)) {
                Ctx c = makeCtx(now);
                game->skip(c);
                absorb(c);
                minuteTheClock(now);
            }
            break;
        case Stop::End:
            if (mode == Mode::Play) {
                endPlay(now);
                break;
            }
            game = nullptr;
            setMode(Mode::Off);
            break;
        case Stop::Other: setMode(Mode::Pick); break;
        case Stop::PickGame:
            if (arg >= 0 && arg < GAME_COUNT) {
                game = games()[arg];
                game->resetChoices();
                setMode(Mode::Lobby);
            }
            break;
        case Stop::Choose:
            if (mode == Mode::Lobby && game && !game->choosing().empty()) {
                game->choose(arg);
                repaint = tell = true;
            }
            break;
        case Stop::Unchoose:
            if (mode == Mode::Lobby && game) {
                if (game->unchoose()) repaint = tell = true;
                else {
                    game = nullptr;
                    setMode(Mode::Pick);
                }
            }
            break;
    }
}

}   // namespace

void attach(Party::Room* r, SendFn send) {
    room = r;
    sendTo = send;
}

bool up() { return mode != Mode::Off; }

int leader() {
    if (!room) return -1;
    for (int s = 0; s < Party::MAX_PLAYERS; ++s) {
        if (room->valid(s) && room->player(s).connected) return s;
    }
    return -1;
}

void open() {
    if (mode == Mode::Off) setMode(Mode::Pick);
}

void invite() {
    if (mode != Mode::Off || !room) return;
    joinedAt = 0;
    setMode(room->connected() > 0 ? Mode::Pick : Mode::Join);
}

bool inviting() { return mode == Mode::Join; }

void door(const Door& d) {
    if (way == d) return;
    way = d;
    repaint = true;
}

bool called(const char* query) {
    if (query[0] == '\0') return false;
    for (int i = 0; i < GAME_COUNT; ++i) {
        const char* title = games()[i]->title();
        if (GameSearch::rank(Lang::tr(title), title, query) != GameSearch::None) return true;
    }
    return false;
}

void close() {
    if (mode == Mode::Off) return;
    game = nullptr;
    setMode(Mode::Off);
}

void back() {
    if (mode == Mode::Lobby && game && game->unchoose()) {
        repaint = tell = true;
    } else if (mode == Mode::Play) {
        endPlay(lastNow);
    } else if (mode != Mode::Pick && mode != Mode::Join) {
        game = nullptr;
        setMode(Mode::Pick);
    } else {
        close();
    }
}

void newPlayer(int seat) {
    if (seat >= 0 && seat < Party::MAX_PLAYERS) points[seat] = 0;
}

bool message(int seat, const std::string& text, uint32_t now) {
    if (!room || !room->valid(seat)) return false;
    const bool leads = seat == leader();
    if (text.rfind("g ", 0) == 0) {
        if (mode != Mode::Play || !game || ready(now)) return true;
        const size_t sp = text.find(' ', 2);
        const std::string verb = text.substr(2, sp == std::string::npos ? std::string::npos : sp - 2);
        const std::string arg = sp == std::string::npos ? std::string() : text.substr(sp + 1);
        Ctx c = makeCtx(now);
        game->message(c, seat, verb, arg);
        absorb(c);
        if (c.small) delta = true;
        minuteTheClock(now);
        return true;
    }
    if (text.rfind("pick ", 0) == 0) {
        if (!leads && mode != Mode::Off) return true;
        const std::string id = text.substr(5);
        for (int i = 0; i < GAME_COUNT; ++i) {
            if (id == games()[i]->id()) act(Stop::PickGame, i, now);
        }
        if (id == "list" && (mode == Mode::Off || mode == Mode::Lobby || mode == Mode::Scores)) setMode(Mode::Pick);
        return true;
    }
    if (text.rfind("choose ", 0) == 0) {
        if (!leads) return true;
        const std::string arg = text.substr(7);
        if (arg == "back") act(Stop::Unchoose, 0, now);
        else if (!arg.empty() && arg.find_first_not_of("0123456789") == std::string::npos && arg.size() < 4)
            act(Stop::Choose, std::atoi(arg.c_str()), now);
        return true;
    }
    if (text == "start") {
        if (leads && (mode == Mode::Lobby || mode == Mode::Scores)) act(Stop::Start, 0, now);
        return true;
    }
    if (text == "next") {
        if (leads) act(Stop::Next, 0, now);
        return true;
    }
    if (text == "end") {
        if (leads) act(Stop::End, 0, now);
        return true;
    }
    return false;
}

void tick(uint32_t now) {
    lastNow = now;
    if (!room || mode == Mode::Off) return;
    /* Who is in the room is on the screen (the band, the lobby) and decides
     * who leads, so any change to it is a repaint and a word to the phones. */
    uint32_t who = 0;
    for (int s = 0; s < Party::MAX_PLAYERS; ++s) {
        if (room->valid(s)) who = who * 131 + 1 + (room->player(s).connected ? 2 : 0) + s * 7;
    }
    static uint32_t lastWho = 0;
    if (who != lastWho) {
        lastWho = who;
        repaint = tell = true;
    }
    /* Settings changed the language: every word on the screen and on the
     * phones is in the old one. */
    if (Lang::current() != lastLanguage) {
        lastLanguage = Lang::current();
        repaint = tell = true;
        lastStatus.clear();
    }
    /* A seat given up after its grace is somebody else's next time. */
    for (int s = 0; s < Party::MAX_PLAYERS; ++s) {
        if (!room->valid(s) && points[s] != 0) points[s] = 0;
    }
    if (mode == Mode::Join) {
        if (room->connected() == 0) joinedAt = 0;
        else if (joinedAt == 0) joinedAt = now ? now : 1;
        else if (now - joinedAt >= JOINED_MS) setMode(Mode::Pick);
    }
    if (mode == Mode::Play && game) {
        Ctx c = makeCtx(now);
        if (!ready(now)) {
            if (readyUntil != 0) repaint = tell = true;   // the question itself
            readyUntil = 0;
            game->tick(c);
            absorb(c);
        }
        if (game->over()) setMode(Mode::Scores);
        else minuteTheClock(now);
        const std::string st = game->status(c);
        if (st != lastStatus) {
            lastStatus = st;
            repaint = true;
        }
    }
}

bool takeTell() {
    const bool t = tell;
    tell = false;
    return t;
}

namespace {
/* status() is the round and, after three spaces, whatever else there is. */
void statusLines(const std::string& s, std::string& line, std::string& more) {
    const size_t cut = s.find("   ");
    line = s.substr(0, cut);
    more = cut == std::string::npos ? std::string() : s.substr(cut + 3);
}
}   // namespace

std::string phoneJson(int seat) {
    /* To a phone, how to join is the list of games: the first may pick one. */
    std::string j = "{\"mode\":\"" + std::string(modeName(mode == Mode::Join ? Mode::Pick : mode)) + "\",\"leader\":";
    j += seat >= 0 && seat == leader() ? "true" : "false";
    const int lead = leader();
    j += ",\"leaderName\":" + jsonText(room && room->valid(lead) ? room->player(lead).name : "");
    j += ",\"games\":[";
    for (int i = 0; i < GAME_COUNT; ++i) {
        if (i) j += ",";
        j += "[" + jsonText(games()[i]->id()) + "," + jsonText(Lang::tr(games()[i]->title())) + "]";
    }
    j += "]";
    if (game) {
        j += ",\"game\":" + jsonText(game->id()) + ",\"title\":" + jsonText(Lang::tr(game->title())) +
             ",\"how\":" + jsonText(Lang::tr(game->howTo()));
        if (game->englishWords() && Lang::current() != Lang::Id::English)
            j += ",\"english\":" + jsonText(Lang::tr("The words in this game are in English."));
        j += ",\"points\":" + std::to_string(seat >= 0 && seat < Party::MAX_PLAYERS ? points[seat] : 0);
        const std::string ask = game->choosing();
        if (mode == Mode::Lobby && !ask.empty()) {
            j += ",\"ask\":" + jsonText(ask) + ",\"choices\":[";
            const std::vector<std::string> list = game->choices();
            for (size_t i = 0; i < list.size(); ++i) j += (i ? "," : "") + jsonText(list[i]);
            j += "]";
        }
        if (mode == Mode::Play) {
            Ctx c = makeCtx(lastNow);
            const bool wait = ready(lastNow);
            if (wait) {
                std::string line, more;
                statusLines(game->status(c), line, more);
                j += ",\"phase\":\"ready\",\"ready\":" + jsonText(line) + ",\"more\":" + jsonText(more) +
                     ",\"get\":" + jsonText(Lang::tr("Get ready"));
            } else {
                game->phone(c, seat, j);
            }
            const uint32_t left = wait ? game->length() : game->until() > lastNow ? game->until() - lastNow : 0;
            j += ",\"sec\":" + std::to_string((left + 999) / 1000) + ",\"left\":" + std::to_string(left) +
                 ",\"len\":" + std::to_string(game->length());
            if (!wait && game->reveals() && game->length() > 0)
                j += ",\"next\":" + jsonText(Lang::tr(game->last(c) ? Lang::key("Scores in %d") : game->nextWords()));
        }
    }
    return j + "}";
}

namespace {

/* ---- The television ---- */

void addStop(float x, float y, float w, float h, Stop::Kind kind, int arg, const std::string& label,
             bool primary) {
    canvas.button(x, y, w, h, label, primary);
    stopList.push_back(Stop{x, y, w, h, kind, arg});
}

struct Ranked { int seat; int points; };
std::vector<Ranked> ranking() {
    std::vector<Ranked> r;
    for (int s = 0; s < Party::MAX_PLAYERS; ++s) {
        if (room->valid(s)) r.push_back(Ranked{s, points[s]});
    }
    std::stable_sort(r.begin(), r.end(), [](const Ranked& a, const Ranked& b) { return a.points > b.points; });
    return r;
}

/* Where the clock stands in the band while a game is played: the ring's
 * middle and radius, and the words to its right. The title keeps to the left
 * of the box, the join code to the right of it. */
struct ClockBox { float x, w, cx, cy, r, words, wordsW, bar; };
ClockBox clockBox(float W, float top, float right) {
    ClockBox b{};
    b.bar = std::max(1.f, top * 0.08f);
    b.r = (top - b.bar) * 0.4f;
    b.cx = W * 0.41f;
    b.cy = (top - b.bar) / 2;
    b.x = b.cx - b.r * 1.22f;
    b.words = b.cx + b.r * 1.45f;
    b.w = right - b.x;
    b.wordsW = right - b.words;
    return b;
}
float clockRight = 0;            // where the join code begins, as last drawn

/* The ring that empties, the seconds in it, what they lead to beside it and
 * the bar under the band: all that is painted again each second. */
void paintClock(float W, float top, uint32_t now) {
    const ClockBox b = clockBox(W, top, clockRight);
    canvas.rect(b.x, 0, b.w, top - b.bar, HostStage::BAND);
    if (game->length() == 0) {   // it waits for somebody, not for a time
        canvas.rect(0, top - b.bar, W, b.bar, HostStage::CARD);
        return;
    }
    const Ctx c = makeCtx(now);
    const bool wait = ready(now), next = !wait && game->reveals();
    const float share = clockShare(now);
    const int n = clockSeconds(now);
    /* Told by its size as well as its colour. */
    const bool low = !wait && !next && !runningOut && n <= 5;
    const float r = low ? b.r * 1.12f : b.r, thick = r * 0.2f;
    const uint32_t ink = next ? HostStage::NEXT : low ? HostStage::BAD : HostStage::ACCENT;
    canvas.ring(b.cx, b.cy, r - thick / 2, thick, HostStage::CARD);
    canvas.arc(b.cx, b.cy, r - thick / 2, thick, share, ink);
    const float cap = r * (low ? 0.86f : 0.78f);
    canvas.text(b.cx, b.cy + cap / 2, std::to_string(n), cap, HostStage::INK, Align::Centre, (r - thick) * 1.7f);
    canvas.rect(0, top - b.bar, W, b.bar, HostStage::CARD);
    canvas.rect(0, top - b.bar, W * share, b.bar, ink);

    std::string words;
    int of = 0;
    if (wait) words = Lang::tr("Get ready");
    else if (next) words = fmt(Lang::tr(game->last(c) ? Lang::key("Scores in %d") : game->nextWords()), n);
    else if (game->counts()) {
        const int got = answered(c, of);
        words = fmt(Lang::tr("%d of %d answered"), got, of);
    }
    if (words.empty()) return;
    const float size = top * 0.2f, lead = top * 0.36f;
    const HostStage::Paragraph p = canvas.fit(words, b.wordsW, size, lead, 2);
    canvas.paragraph(b.words, b.cy + p.cap / 2 - p.depth() / 2, b.wordsW, words, size, lead,
                     next ? HostStage::NEXT : HostStage::INK, Align::Left, 2);
}

/* Which picture of the clock that is: another number, another picture. The
 * time by itself is one a second; filling and running out are quicker. */
int clockPicture(uint32_t now) {
    if (game->length() == 0) return -1;
    if (ready(now)) return 100000 + static_cast<int>(std::max(0.f, clockShare(now)) * 5);
    if (runningOut) return 200000 + static_cast<int>(clockShare(now) * 40);
    return clockSeconds(now);
}

/* A moment before a question: which it is. */
void paintReady(float x, float y, float w, float h) {
    std::string line, more;
    statusLines(lastStatus, line, more);
    canvas.text(x + w / 2, y + h * 0.5f, line, h * 0.15f, HostStage::ACCENT, Align::Centre, w * 0.92f);
    canvas.text(x + w / 2, y + h * 0.7f, more, h * 0.065f, HostStage::DIM, Align::Centre, w * 0.92f);
}

void paintBands(float W, float H, float top, float bottom, const std::string& url, const HostQr::Code& qr) {
    canvas.rect(0, 0, W, top, HostStage::BAND);
    canvas.rect(0, H - bottom, W, bottom, HostStage::BAND);
    const bool play = mode == Mode::Play && game;
    const float m = top * (play ? 0.1f : 0.12f);
    const std::string title = Lang::tr(game && mode != Mode::Pick ? game->title() : Lang::key("Group games"));
    std::string sub;
    if (mode == Mode::Join && way.looking) sub = Lang::tr("Please wait...");
    else if (mode == Mode::Lobby || mode == Mode::Join) sub = Lang::tr(qr.size > 0 ? "Scan the code to join" : "No network for phones");
    else if (mode == Mode::Scores) sub = Lang::tr("Final scores");
    else sub = Lang::tr("Pick a game on the leader's phone or here");
    /* The join code, right: big enough for a camera across a room. */
    const float bar = play ? clockBox(W, top, W).bar : 0;
    const float side = play ? top * 0.62f : top - 2 * m, sideY = (top - bar - side) / 2;
    float textRight = W - m;
    if (qr.size > 0 && mode != Mode::Join) {   // which has it large
        canvas.qr(W - m - side, sideY, side, qr.size, qr.dark.data());
        textRight = W - 2 * m - side;
        /* On a 4:3 screen the clock has the address's place: the code is
         * there, and the lobby has said the address. */
        const float room = !play ? 0.3f : W > H * 1.5f ? 0.17f : 0;
        if (room > 0) {
            canvas.text(textRight, top * 0.42f, Lang::tr("Join"), top * (play ? 0.13f : 0.16f), HostStage::DIM, Align::Right);
            canvas.text(textRight, top * 0.7f, url, top * 0.14f, HostStage::INK, Align::Right, W * room);
            textRight -= W * (room + 0.01f);
        }
    }
    if (play) {
        clockRight = textRight - m;
        const float wide = clockBox(W, top, clockRight).x - 3 * m;
        std::string line, more;
        statusLines(lastStatus, line, more);
        const bool three = !more.empty();
        canvas.text(m * 2, top * (three ? 0.34f : 0.44f), title, top * 0.22f, HostStage::INK, Align::Left, wide);
        canvas.text(m * 2, top * (three ? 0.58f : 0.74f), line, top * 0.14f, HostStage::ACCENT, Align::Left, wide);
        canvas.text(m * 2, top * 0.8f, more, top * 0.12f, HostStage::DIM, Align::Left, wide);
        paintClock(W, top, lastNow);
        clockStep = clockPicture(lastNow);
    } else {
        canvas.text(m * 2, top * 0.48f, title, top * 0.28f, HostStage::INK, Align::Left, textRight - 3 * m);
        canvas.text(m * 2, top * 0.84f, sub, top * 0.17f, HostStage::ACCENT, Align::Left, textRight - 3 * m);
    }

    /* Bottom: the players and their points, then the buttons. */
    stopList.clear();
    const float bh = bottom * 0.62f, by = H - bottom + (bottom - bh) / 2;
    const float bw = W * 0.13f;
    float bx = W - m * 2 - bw;
    switch (mode) {
        case Mode::Join:
        case Mode::Pick:
        case Mode::Lobby:
            addStop(bx, by, bw, bh, Stop::End, 0, Lang::tr("End"), false);
            if (mode == Mode::Lobby) {
                bx -= bw + m;
                if (game && !game->choosing().empty()) addStop(bx, by, bw, bh, Stop::Unchoose, 0, Lang::tr("Back"), false);
                else addStop(bx, by, bw, bh, Stop::Start, 0, Lang::tr("Start"), true);
            }
            break;
        case Mode::Play:
            addStop(bx, by, bw, bh, Stop::End, 0, Lang::tr("End"), false);
            if (game && game->canSkip()) {
                bx -= bw + m;
                addStop(bx, by, bw, bh, Stop::Next, 0, Lang::tr("Next"), true);
            }
            break;
        case Mode::Scores:
            addStop(bx, by, bw, bh, Stop::End, 0, Lang::tr("End"), false);
            bx -= bw + m;
            addStop(bx, by, bw, bh, Stop::Other, 0, Lang::tr("Other game"), false);
            bx -= bw + m;
            addStop(bx, by, bw, bh, Stop::Again, 0, Lang::tr("Play again"), true);
            break;
        case Mode::Off: break;
    }
    /* Every player, however many: PartyBand makes them smaller, then two
     * rows, rather than leave anyone off. */
    const std::vector<Ranked> ranked = ranking();
    std::vector<std::string> labels;
    for (const Ranked& r : ranked) {
        labels.push_back(std::string(room->player(r.seat).name) +
                         (mode == Mode::Lobby || mode == Mode::Pick ? "" : "  " + std::to_string(r.points)));
    }
    const std::vector<PartyBand::Chip> chips =
        PartyBand::layout(static_cast<int>(labels.size()), m * 2, bx - m, H - bottom, bottom,
                          [&](int i, float cap) { return canvas.textWidth(labels[static_cast<size_t>(i)], cap); });
    for (size_t i = 0; i < chips.size(); ++i) {
        const PartyBand::Chip& k = chips[i];
        const Party::Player& p = room->player(ranked[i].seat);
        canvas.roundRect(k.x, k.y, k.w, k.h, k.h / 2, p.connected ? HostStage::seatColour(ranked[i].seat) : HostStage::CARD);
        canvas.text(k.x + k.w / 2, k.y + k.h / 2 + k.cap / 2, labels[i], k.cap, HostStage::GROUND, Align::Centre,
                    k.w - k.cap * 1.2f);
    }
}

void paintPick(float x, float y, float w, float h) {
    /* Two rows, as many columns as the games need; the last row centred. */
    const float m = h * 0.04f;
    const int cols = (GAME_COUNT + 1) / 2, rows = (GAME_COUNT + cols - 1) / cols;
    const float cw = (w - (cols + 1) * m) / cols, ch = (h - (rows + 1) * m) / rows;
    const float cap = std::min(ch * 0.15f, cw * 0.1f);
    for (int i = 0; i < GAME_COUNT; ++i) {
        const int row = i / cols, inRow = std::min(cols, GAME_COUNT - row * cols);
        const float shift = (cols - inRow) * (cw + m) / 2;
        const float cx = x + m + shift + (i % cols) * (cw + m), cy = y + m + row * (ch + m);
        canvas.roundRect(cx, cy, cw, ch, ch * 0.12f, HostStage::CARD);
        stopList.push_back(Stop{cx, cy, cw, ch, Stop::PickGame, i});
        canvas.text(cx + cw / 2, cy + ch * 0.3f, Lang::tr(games()[i]->title()), cap, HostStage::ACCENT, Align::Centre,
                    cw * 0.9f);
        /* As large as the card's height allows, whatever its width: the
         * paragraph makes itself smaller where the words need it. */
        canvas.paragraph(cx + cw * 0.05f, cy + ch * 0.44f, cw * 0.9f, Lang::tr(games()[i]->howTo()), ch * 0.053f,
                         ch * 0.096f, HostStage::INK, Align::Centre, 6);
    }
}

/* The game's choice before it starts, as a grid of cards: each a stop. */
void paintChoices(float x, float y, float w, float h) {
    const std::vector<std::string> list = game->choices();
    const int n = static_cast<int>(list.size());
    canvas.text(x + w / 2, y + h * 0.1f, Lang::tr(game->title()), h * 0.07f, HostStage::ACCENT, Align::Centre, w * 0.9f);
    canvas.text(x + w / 2, y + h * 0.2f, game->choosing(), h * 0.05f, HostStage::INK, Align::Centre, w * 0.9f);
    if (n == 0) return;
    /* Columns for a picture about twice as wide as it is tall. */
    int cols = 1;
    while (cols * (cols + 1) / 2 < n) ++cols;
    cols = std::min(cols, n);
    const int rows = (n + cols - 1) / cols;
    const float top = y + h * 0.26f, avail = h * 0.72f, m = std::min(w, h) * 0.025f;
    const float cw = (w - (cols + 1) * m) / cols, ch = std::min((avail - (rows - 1) * m) / rows, cw * 0.45f);
    const float cap = std::min(ch * 0.3f, h * 0.05f);
    const float gridH = rows * ch + (rows - 1) * m;
    for (int i = 0; i < n; ++i) {
        const int row = i / cols, inRow = std::min(cols, n - row * cols);
        const float shift = (cols - inRow) * (cw + m) / 2;
        const float cx = x + m + shift + (i % cols) * (cw + m), cy = top + (avail - gridH) / 2 + row * (ch + m);
        canvas.roundRect(cx, cy, cw, ch, ch * 0.15f, HostStage::CARD);
        stopList.push_back(Stop{cx, cy, cw, ch, Stop::Choose, i});
        canvas.text(cx + cw / 2, cy + ch / 2 + cap / 2, list[static_cast<size_t>(i)], cap, HostStage::INK,
                    Align::Centre, cw * 0.88f);
    }
}

void paintLobby(float x, float y, float w, float h) {
    if (!game->choosing().empty()) {
        paintChoices(x, y, w, h);
        return;
    }
    canvas.text(x + w / 2, y + h * 0.22f, Lang::tr(game->title()), h * 0.11f, HostStage::ACCENT, Align::Centre, w * 0.9f);
    const bool note = game->englishWords() && Lang::current() != Lang::Id::English;
    canvas.paragraph(x + w * 0.1f, y + h * 0.38f, w * 0.8f, Lang::tr(game->howTo()), h * 0.05f, h * 0.09f,
                     HostStage::INK, Align::Centre, note ? 4 : 5);
    if (note) {
        canvas.text(x + w / 2, y + h * 0.76f, Lang::tr("The words in this game are in English."), h * 0.045f,
                    HostStage::ACCENT, Align::Centre, w * 0.9f);
    }
    const int lead = leader();
    const int need = game->minPlayers() - room->connected();
    const int n = room->connected();
    const char* leaderName = lead >= 0 ? room->player(lead).name : "";
    const std::string who = n == 0      ? std::string(Lang::tr("Waiting for players to join"))
                            : need == 1 ? std::string(Lang::tr("Waiting for 1 more player"))
                            : need > 1  ? fmt(Lang::tr("Waiting for %d more players"), need)
                            : n == 1    ? fmt(Lang::tr("1 player. %s starts the game."), leaderName)
                                        : fmt(Lang::tr("%d players. %s starts the game."), n, leaderName);
    canvas.text(x + w / 2, y + h * 0.88f, who, h * 0.05f, HostStage::DIM, Align::Centre, w * 0.9f);
}

void paintScores(float x, float y, float w, float h) {
    const std::vector<Ranked> r = ranking();
    const float row = std::min(h / 9.f, h * 0.12f);
    float ry = y + row;
    int place = 0;
    for (size_t i = 0; i < r.size(); ++i) {
        if (i == 0 || r[i].points != r[i - 1].points) place = static_cast<int>(i) + 1;
        const uint32_t ink = place == 1 ? HostStage::ACCENT : HostStage::INK;
        canvas.disc(x + w * 0.28f, ry - row * 0.3f, row * 0.32f, HostStage::seatColour(r[i].seat));
        canvas.text(x + w * 0.22f, ry, std::to_string(place), row * 0.5f, ink, Align::Right);
        canvas.text(x + w * 0.32f, ry, room->player(r[i].seat).name, row * 0.5f, ink);
        canvas.text(x + w * 0.72f, ry, std::to_string(r[i].points), row * 0.5f, ink, Align::Right);
        ry += row;
        if (ry > y + h) break;
    }
}

}   // namespace

bool overlay(HostPhones::Overlay& out, int physW, int physH, int unit, const std::string& url,
             const HostQr::Code& qr) {
    if (mode == Mode::Off || !room) return false;
    const bool resized = physW != builtW || physH != builtH || unit != builtUnit || url != builtUrl ||
                         qr.size != builtQr.size || qr.dark != builtQr.dark;
    if (resized) {
        canvas.resize(physW, physH, unit);
        builtW = physW;
        builtH = physH;
        builtUnit = unit;
        builtUrl = url;
        builtQr = qr;
        repaint = true;
    }
    const bool playing = mode == Mode::Play && game;
    const float topShare = playing ? 0.19f : 0.15f;
    if (repaint) {
        canvas.clear(HostStage::GROUND);
        const float W = canvas.width(), H = canvas.height();
        const float top = H * topShare, bottom = H * 0.14f;
        paintBands(W, H, top, bottom, url, qr);
        const float bx = W * 0.03f, by = top, bw = W * 0.94f, bh = H - top - bottom;
        switch (mode) {
            case Mode::Join:
                paintJoin(canvas, bx, by, bw, bh, way, room->connected() > 0, qr, games(), GAME_COUNT,
                          [](float x, float y, float w, float h, int i) {
                              stopList.push_back(Stop{x, y, w, h, Stop::PickGame, i});
                          });
                break;
            case Mode::Pick: paintPick(bx, by, bw, bh); break;
            case Mode::Lobby: paintLobby(bx, by, bw, bh); break;
            case Mode::Scores: paintScores(bx, by, bw, bh); break;
            case Mode::Play: {
                if (ready(lastNow)) {
                    paintReady(bx, by, bw, bh);
                    break;
                }
                Ctx c = makeCtx(lastNow);
                game->paint(c, canvas, bx, by, bw, bh);
                break;
            }
            case Mode::Off: break;
        }
        repaint = delta = false;
        ++generation;
    } else if (playing) {
        Ctx c = makeCtx(lastNow);
        if (delta && !ready(lastNow) && game->paintDelta(c, canvas)) ++generation;
        delta = false;
        if (const int step = clockPicture(lastNow); step != clockStep) {
            clockStep = step;
            paintClock(canvas.width(), canvas.height() * topShare, lastNow);
            ++generation;
        }
    }
    out.x = 0;
    out.y = 0;
    out.w = canvas.realW();
    out.h = canvas.realH();
    out.argb = canvas.pixels();
    out.generation = generation;
    return true;
}

int stops(int16_t* x0, int16_t* y0, int16_t* x1, int16_t* y1, int max) {
    int n = 0;
    for (const Stop& s : stopList) {
        if (n >= max) break;
        x0[n] = static_cast<int16_t>(s.x);
        y0[n] = static_cast<int16_t>(s.y);
        x1[n] = static_cast<int16_t>(s.x + s.w);
        y1[n] = static_cast<int16_t>(s.y + s.h);
        ++n;
    }
    return n;
}

void press(int16_t x, int16_t y, uint32_t now) {
    for (const Stop& s : stopList) {
        if (x >= s.x && x <= s.x + s.w && y >= s.y && y <= s.y + s.h) {
            act(s.kind, s.arg, now);
            return;
        }
    }
}

}   // namespace HostParty
