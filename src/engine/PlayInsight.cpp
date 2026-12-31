// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "PlayInsight.h"

#include <string.h>

#include "PlayTable.h"

namespace PlayInsight {
namespace {

using PlayRecord::Game;
using PlayRecord::Week;

/* PlayTable.h without its words, a game a byte. */
enum G : uint8_t {
#define X(id) id,
    PLAY_GAMES(X)
#undef X
    None
};
constexpr const char* IDS[] = {
#define X(id) #id,
    PLAY_GAMES(X)
#undef X
};
constexpr uint8_t PRACTICES = 3;      // the first of them have a Practice

struct Row {
    uint8_t game, from, to, before, level, otherwise;
    Why why;
    uint8_t next;
};
constexpr Why Picture = Why::Picture, Another = Why::Another;
constexpr Row TABLE[] = {
#define R(game, from, to, teaches, before, level, otherwise, why, next) \
    {game, from, to, before, level, otherwise, why, next},
    PLAY_TABLE(R)
#undef R
};

const Row* rowOf(const char* id, uint8_t level) {
    for (const Row& r : TABLE) {
        if (level >= r.from && level <= r.to && strcmp(IDS[r.game], id) == 0) return &r;
    }
    return nullptr;
}

/* Answers, or games won and lost: a game with levels answers. */
bool answers(const Game& g) { return g.levels != 0; }

bool dated(uint16_t day) { return day != 0 && (day & PlayRecord::UNDATED) == 0; }

/* Days since `then`; 0 where either is not a date. */
uint16_t daysSince(uint16_t then, uint16_t today) {
    return dated(then) && dated(today) && today > then ? static_cast<uint16_t>(today - then) : 0;
}

/* The two sides of the comparison. `value` is 0..20 for each counted. */
struct Sides {
    uint32_t nowCount = 0, nowPoints = 0, thenCount = 0, thenPoints = 0;
};

Sides sidesOf(const Game& g) {
    Sides s;
    for (uint8_t i = 0; i < PlayRecord::WEEKS; ++i) {
        const Week& w = g.week[i];
        /* A game that can be won: ten points of `points` each could be. */
        const uint32_t count = answers(g) ? w.tried : w.points / 10;
        const uint32_t points = answers(g) ? w.points : w.right * 20u;
        (i < RECENT ? s.nowCount : s.thenCount) += count;
        (i < RECENT ? s.nowPoints : s.thenPoints) += points;
    }
    return s;
}

/* Tenths of a point for each answer, 0..200. */
int32_t rate(uint32_t points, uint32_t count) {
    return count == 0 ? 0 : static_cast<int32_t>((points * 10 + count / 2) / count);
}

/* How far a game moved, in tenths of a point for each answer lately, times
 * those answers; 0 where a side has fewer than `least`. */
__attribute__((noinline)) int32_t moved(const Game& g, uint8_t least, Sides& s) {
    s = sidesOf(g);
    if (s.nowCount < least || s.thenCount < least) {
        s = Sides{};
        return 0;
    }
    return static_cast<int32_t>(s.nowCount) * (rate(s.nowPoints, s.nowCount) - rate(s.thenPoints, s.thenCount));
}

State judged(int32_t difference, uint32_t fewer) {
    const int32_t enough = 12 + static_cast<int32_t>(400 / fewer);
    return difference >= enough ? State::Better : difference <= -enough ? State::Harder : State::Same;
}

void addUp(const Game& g, View& v) {
    for (uint8_t i = 0; i < SHOWN; ++i) {
        const Week& w = g.week[i];
        if (answers(g)) {
            v.tried = static_cast<uint16_t>(v.tried + w.tried);
            v.right = static_cast<uint16_t>(v.right + w.right);
            v.besideTried = static_cast<uint16_t>(v.besideTried + w.besideTried);
            v.besideRight = static_cast<uint16_t>(v.besideRight + w.besideRight);
        } else {
            v.games = static_cast<uint16_t>(v.games + w.tried);
            v.couldWin = static_cast<uint16_t>(v.couldWin + w.points / 10);
            v.won = static_cast<uint16_t>(v.won + w.right);
        }
    }
}

bool isStuck(const Game& g, uint16_t today) {
    if (g.level == 0 || g.level >= g.levels || g.levelTried < STUCK_AFTER) return false;
    if (static_cast<uint32_t>(g.levelRight) * 3 > static_cast<uint32_t>(g.levelTried) * 2) return false;
    /* Reached some time after a day: at most as long ago as that. */
    if (dated(today) && daysSince(g.since & ~PlayRecord::UNDATED, today) < AWAY_DAYS) return false;
    return daysSince(g.last, today) < AWAY_DAYS;
}

/* The game to play filled in, if it is one this console plays, and whether it
 * has to be given first. The one way a rule names a game. */
bool name(Tip& tip, const char* id, Offered offered, void* ctx) {
    const Offer o = offered(id, ctx);
    if (o == Offer::NotHere) return false;
    tip.play = id;
    tip.give = o == Offer::NotGiven;
    return true;
}

bool name(Tip& tip, uint8_t game, Offered offered, void* ctx) {
    return game != None && name(tip, IDS[game], offered, ctx);
}

/* Played enough lately that nobody needs to be told of it. */
bool atHome(const Game* g) {
    const View v = countOf(g);
    return v.tried + v.besideTried >= ENOUGH || v.games >= 3;
}

/* 17 in 20 right of 20 answers or more. */
bool sure(const Game* g, View& v) {
    v = countOf(g);
    return v.tried >= ENOUGH && v.right * 20 >= v.tried * 17;
}

uint8_t weeksOf(uint16_t days) { return days / 7 > 99 ? 99 : static_cast<uint8_t>(days / 7); }

}  // namespace

View countOf(const Game* g) {
    View v;
    if (g != nullptr) addUp(*g, v);
    return v;
}

View hardOf(const Tip& tip, const Game* g) {
    if (tip.rule != Rule::Stuck || g == nullptr) return countOf(g);
    View v;
    v.tried = g->levelTried;
    v.right = g->levelRight;
    return v;
}

View look(const Line* lines, uint8_t count, uint16_t today) {
    View v;
    uint16_t last = 0;
    bool any = false;
    /* Answers and wins apart: they are not the same thing to add up. */
    struct { uint32_t now = 0, then = 0; int32_t weighted = 0; } sum[2];
    for (uint8_t i = 0; i < count; ++i) {
        const Game* g = lines[i].game;
        if (g == nullptr) continue;
        if (!any || PlayRecord::order(g->last) > PlayRecord::order(last)) last = g->last;
        any = true;
        addUp(*g, v);
        Sides s;
        auto& to = sum[answers(*g) ? 0 : 1];
        to.weighted += moved(*g, answers(*g) ? 5 : 2, s);
        to.now += s.nowCount;
        to.then += s.thenCount;
    }
    if (!any) return v;
    const uint16_t away = daysSince(last, today);
    if (away >= AWAY_DAYS) {
        v.state = State::Away;
        v.weeksAway = weeksOf(away);
        return v;
    }
    for (uint8_t k = 0; k < 2; ++k) {
        const uint8_t enough = k == 0 ? ENOUGH : ENOUGH_GAMES;
        if (sum[k].now < enough || sum[k].then < enough) continue;
        v.state = judged(sum[k].weighted / static_cast<int32_t>(sum[k].now),
                         sum[k].now < sum[k].then ? sum[k].now : sum[k].then);
        return v;
    }
    v.state = v.tried >= ENOUGH || v.games >= 3 ? State::Played : State::Little;
    return v;
}

Tip suggest(const Line* lines, uint8_t count, uint16_t today, Offered offered, void* ctx) {
    Tip tip;
    const View subject = look(lines, count, today);
    if (subject.state == State::Never) return tip;

    /* Stuck: the game with the most answers at its level. */
    const Line* found = nullptr;
    for (uint8_t i = 0; i < count; ++i) {
        const Game* g = lines[i].game;
        if (g != nullptr && isStuck(*g, today) &&
            (found == nullptr || g->levelTried > found->game->levelTried)) {
            found = &lines[i];
        }
    }
    if (found != nullptr) {
        tip.rule = Rule::Stuck;
        tip.game = found->id;
        tip.level = found->game->level;
        const Row* r = rowOf(tip.game, tip.level);
        if (r != nullptr && name(tip, r->otherwise, offered, ctx)) {
            tip.why = r->why;
        } else if (r != nullptr && name(tip, r->before, offered, ctx)) {
            tip.why = Why::Steps;
            if (r->before < PRACTICES) tip.practise = r->level;
        } else {
            (void)name(tip, tip.game, offered, ctx);
        }
        return tip;
    }

    if (subject.state == State::Harder) {
        int32_t worst = 0;
        for (uint8_t i = 0; i < count; ++i) {
            const Game* g = lines[i].game;
            if (g == nullptr) continue;
            Sides s;
            const int32_t fell = moved(*g, 2, s);
            if (fell < worst) {
                worst = fell;
                found = &lines[i];
            }
        }
        if (found != nullptr) {
            tip.rule = Rule::Harder;
            tip.game = found->id;
            (void)name(tip, tip.game, offered, ctx);
            return tip;
        }
    }

    if (subject.state == State::Away) {
        tip.rule = Rule::Away;
        /* One the player has, if there is one: the one played last. */
        for (uint8_t i = 0; i < count; ++i) {
            if (lines[i].game == nullptr) continue;
            const bool give = offered(lines[i].id, ctx) != Offer::Given;
            if (found != nullptr && (give != tip.give ? give
                                                      : PlayRecord::order(lines[i].game->last) <=
                                                            PlayRecord::order(found->game->last))) continue;
            found = &lines[i];
            tip.give = give;
        }
        if (found != nullptr) tip.play = found->id;
        return tip;
    }

    /* Sure: the surest of them whose next game is not played as much already,
     * so that two games never send a player back and forth. */
    uint32_t most = 0;
    for (uint8_t i = 0; i < count; ++i) {
        View v;
        if (!sure(lines[i].game, v)) continue;
        const Row* r = rowOf(lines[i].id, lines[i].game->level);
        if (r == nullptr) continue;
        bool done = false;
        for (uint8_t k = 0; k < count; ++k) {
            done = done || (strcmp(lines[k].id, IDS[r->next]) == 0 && atHome(lines[k].game));
        }
        const uint32_t share = v.right * 1000u / v.tried;
        Tip t;
        if (done || share <= most || !name(t, r->next, offered, ctx)) continue;
        most = share;
        t.rule = Rule::Sure;
        t.game = lines[i].id;
        tip = t;
    }
    if (tip.rule == Rule::Sure) return tip;

    /* Fewer than half right is not going well, whatever it was before. */
    tip.rule = subject.state == State::Little || subject.right * 2 < subject.tried ? Rule::Little : Rule::Fine;
    return tip;
}

const Line* best(const Line* lines, uint8_t count, const char* hard) {
    const Line* found = nullptr;
    uint32_t most = 0;
    for (uint8_t i = 0; i < count; ++i) {
        if (lines[i].game == nullptr || lines[i].id == hard) continue;
        const View v = countOf(lines[i].game);
        /* Answers before wins: they are the larger numbers. */
        const uint32_t share = v.tried >= 10 && v.right * 4 >= v.tried * 3 ? 1000u + v.right * 1000u / v.tried
                               : v.couldWin >= 3 && v.won * 2 >= v.couldWin ? v.won * 1000u / v.couldWin
                                                                            : 0;
        if (share <= most) continue;
        most = share;
        found = &lines[i];
    }
    return found;
}

}  // namespace PlayInsight
