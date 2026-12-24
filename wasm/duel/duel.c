// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* duel.wasm -- the spike's two-console test: a game across consoles, written
 * as an app on the card, using every call the built-in nearby games use.
 *
 * The game is a take-away race, not any built-in game: 21 stones, a turn
 * takes 1, 2 or 3, and whoever takes the last stone loses. It is the
 * smallest game that still has everything the protocol has to carry -- a
 * lobby, an invitation, a coin toss for who starts, numbered plies, acks, a
 * move checked against this console's own position, an ending, a save in the
 * console's slot, and a best score.
 *
 * It plays itself so two consoles can be tested with nobody holding them:
 * in the lobby the console with the smaller tag invites the other, and on
 * its turn a console takes stones after a moment unless a finger picks first
 * (the three buttons). After a game it goes back to the lobby and starts
 * another. Every step is logged, and the console's own log says what each
 * call cost.
 *
 * The protocol is Mancala's (src/games/MancalaNet.cpp), the reference every
 * nearby game follows: ply 0 with from = to = 0 answers an invitation; plies
 * number every move by either console; a console moves only once its last
 * move is acked; a move off the air is played only if it is the very next
 * ply, it is the other side's turn here, and it is legal HERE. A move is
 * from = stones taken (1..3), to = stones left + 32 (32..52), so it can be
 * neither the presence (0/0) nor the ending (63/63). */

#include "../braino.h"

#define STONES 21
#define TO_MARK 32
#define LOBBY_LOOK_MS 1000
#define INVITE_AFTER_MS 2500
#define AUTO_MOVE_MS 1500
#define NEXT_GAME_MS 6000
#define LAST_WORD_MS 60000

enum { LOBBY, WAITING, PLAYING, OVER };

/* What the console's slot keeps: the game being played against another
 * console, so leaving the screen or a power cut does not lose it. */
typedef struct {
    uint16_t magic;
    uint8_t version;
    uint8_t mode;
    char opp[4];
    uint8_t session, plies, myPly, myTake, stones, weFirst, lastAcked, wonByUs;
} Saved;
#define SAVE_MAGIC 0xD7E1

static Saved g;          /* the game, exactly as saved */
static char self[4];
static uint32_t modeAt, lookedAt, turnAt;
static int dirty = 1;
static int32_t wins;
static char line1[48], line2[48];

/* ---- small things the app has no libc for ---------------------------- */

static int same4(const char* a, const char* b) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}
static void copy4(char* to, const char* from) {
    to[0] = from[0]; to[1] = from[1]; to[2] = from[2]; to[3] = from[3];
}
/* Tags are hex; comparing them as text is comparing them as numbers. */
static int less4(const char* a, const char* b) {
    for (int i = 0; i < 4; ++i) {
        if (a[i] != b[i]) return a[i] < b[i];
    }
    return 0;
}
static char* put(char* p, const char* s) {
    while (*s) *p++ = *s++;
    *p = 0;
    return p;
}
static char* putn(char* p, int32_t v) {
    char t[12];
    int n = 0;
    if (v < 0) { *p++ = '-'; v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}
static char* put4(char* p, const char* tag) {
    copy4(p, tag);
    p[4] = 0;
    return p + 4;
}
static void say(const char* s) { braino_log(s, braino_strlen(s)); }

/* ---- the game --------------------------------------------------------- */

static int myTurn(void) {
    /* Plies count both consoles' moves; ply 1 is the first move. */
    const int nextIsOdd = ((g.plies + 1) & 1) != 0;
    return g.weFirst ? nextIsOdd : !nextIsOdd;
}

static void save(void) { braino_console_save(&g, sizeof(g)); }

static void enter(int mode, uint32_t now) {
    g.mode = (uint8_t)mode;
    modeAt = now;
    dirty = 1;
}

static void republish(void) {
    if (g.myPly == 0) braino_near_publish(g.session, 0, 0, 0, g.plies);
    else braino_near_publish(g.session, g.myPly, g.myTake, g.stones + TO_MARK, g.plies);
}

static void start(const char* opp, int session, int weFirst, uint32_t now) {
    g.magic = SAVE_MAGIC;
    g.version = 1;
    copy4(g.opp, opp);
    g.session = (uint8_t)session;
    g.plies = 0;
    g.myPly = 0;
    g.myTake = 0;
    g.stones = STONES;
    g.weFirst = (uint8_t)(weFirst ? 1 : 0);
    g.lastAcked = 1;
    g.wonByUs = 0;
    enter(PLAYING, now);
    turnAt = now;
}

static void celebrate(void) {
    ++wins;
    braino_store_save(0, &wins, sizeof(wins));
    braino_score_best(wins, 0);
    braino_sound(BRAINO_VICTORY);
    braino_light(0x00C040, 600);
}

static void sayEnd(int weWon, const char* why) {
    char t[48];
    char* p = put(t, weWon ? "won: " : "lost: ");
    put(p, why);
    say(t);
}

static void finish(int weWon, const char* why, uint32_t now) {
    g.wonByUs = (uint8_t)weWon;
    enter(OVER, now);
    braino_console_clear();
    /* The move that finished it may not have been heard yet: it is given a
     * minute on the air, as every built-in game gives its last word. */
    braino_near_stop_later();
    if (weWon) celebrate();
    else braino_sound(BRAINO_GAME_OVER);
    sayEnd(weWon, why);
}

/* "took 2, left 19" and "they took 2, left 17". */
static void sayMove(const char* who, int k) {
    char t[40];
    char* p = put(t, who);
    p = putn(p, k);
    p = put(p, ", left ");
    putn(p, g.stones);
    say(t);
}

static void take(int k, uint32_t now) {
    g.stones = (uint8_t)(g.stones - k);
    g.plies = (uint8_t)((g.plies + 1) & 0x7F);
    g.myPly = g.plies;
    g.myTake = (uint8_t)k;
    g.lastAcked = 0;
    republish();
    save();
    braino_sound(BRAINO_TAP);
    sayMove("took ", k);
    dirty = 1;
    turnAt = now;
    if (g.stones == 0) finish(0, "took the last stone", now);
}

static void theirMove(int k, uint8_t ply, uint32_t now) {
    g.stones = (uint8_t)(g.stones - k);
    g.plies = ply;
    g.lastAcked = 1;
    republish();   /* the ack */
    save();
    braino_sound(BRAINO_YOUR_TURN);
    sayMove("they took ", k);
    dirty = 1;
    turnAt = now;
    if (g.stones == 0) finish(1, "they took the last stone", now);
}

static void poll(uint32_t now) {
    braino_turn t;
    if (!braino_near_turn_from(g.opp, g.session, &t)) return;
    if (t.ended) {
        finish(1, "they ended it", now);
        return;
    }
    if (!g.lastAcked && ((uint8_t)(t.ack - g.myPly) & 0x7F) < 64) {
        g.lastAcked = 1;
        dirty = 1;
    }
    const uint8_t expected = (uint8_t)((g.plies + 1) & 0x7F);
    if (t.ply != expected || myTurn()) return;
    /* Legal HERE, or it is not played: a hostile advertiser cannot put this
     * game somewhere play could not. */
    const int k = t.from;
    if (k < 1 || k > 3 || k > g.stones || t.to != g.stones - k + TO_MARK) {
        say("refused a move that is not legal here");
        return;
    }
    theirMove(k, t.ply, now);
}

/* ---- the lobby -------------------------------------------------------- */

static void accept(const braino_seat* seat, uint32_t now) {
    start(seat->id, seat->session, (seat->flags & BRAINO_SEAT_WE_MOVE_FIRST) != 0, now);
    republish();   /* ply 0, the answer */
    save();
    braino_sound(BRAINO_SELECT);
    char t[40];
    char* p = put(t, "accepted ");
    p = put4(p, seat->id);
    p = put(p, " session ");
    p = putn(p, seat->session);
    put(p, g.weFirst ? ", we start" : ", they start");
    say(t);
}

static void invite(const braino_seat* seat, uint32_t now) {
    const int session = braino_near_fresh_session(0, 0);
    const int first = braino_near_invite(seat->id, session);
    if (first < 0) return;
    copy4(g.opp, seat->id);
    g.session = (uint8_t)session;
    g.weFirst = (uint8_t)first;
    enter(WAITING, now);
    char t[40];
    char* p = put(t, "invited ");
    p = put4(p, seat->id);
    p = put(p, " session ");
    putn(p, session);
    say(t);
}

static void lobby(uint32_t now) {
    if (now - lookedAt < LOBBY_LOOK_MS) return;
    lookedAt = now;
    if (!braino_near_self(self)) return;   /* the beacon is off */
    const int n = braino_near_count();
    braino_seat seat;
    /* An invitation for this game, from anybody, is answered first. */
    for (int i = 0; i < n; ++i) {
        if (!braino_near_seat(i, &seat)) continue;
        if ((seat.flags & BRAINO_SEAT_INVITING) && (seat.flags & BRAINO_SEAT_FOR_THIS_GAME)) {
            accept(&seat, now);
            return;
        }
    }
    if (g.mode != LOBBY || now - modeAt < INVITE_AFTER_MS) return;
    /* Nobody asked: the smaller tag asks the first free console that has
     * this game open -- any other Braino in the room would never answer. */
    for (int i = 0; i < n; ++i) {
        if (!braino_near_seat(i, &seat)) continue;
        if (!(seat.flags & BRAINO_SEAT_SAME_APP)) continue;
        if (seat.flags & (BRAINO_SEAT_IN_GAME | BRAINO_SEAT_ASKING)) continue;
        if (!less4(self, seat.id)) continue;
        invite(&seat, now);
        return;
    }
}

static void waiting(uint32_t now) {
    braino_turn t;
    if (braino_near_turn_from(g.opp, g.session, &t) && !t.ended) {
        const int weFirst = g.weFirst;
        char opp[4];
        copy4(opp, g.opp);
        start(opp, g.session, weFirst, now);
        save();
        say("they answered");
        return;
    }
    /* Asked each other at once: the greater tag gives way and accepts. */
    if (now - lookedAt >= LOBBY_LOOK_MS) {
        lookedAt = now;
        const int n = braino_near_count();
        braino_seat seat;
        for (int i = 0; i < n; ++i) {
            if (!braino_near_seat(i, &seat) || !same4(seat.id, g.opp)) continue;
            if ((seat.flags & BRAINO_SEAT_INVITING) && (seat.flags & BRAINO_SEAT_FOR_THIS_GAME) &&
                less4(g.opp, self)) {
                braino_near_stop();
                accept(&seat, now);
            }
        }
    }
    if (now - modeAt > 30000) {   /* nobody answered: ask again later */
        braino_near_stop();
        say("no answer");
        enter(LOBBY, now);
    }
}

/* ---- drawing: everything only when something changed ------------------- */

#define BG 0x0000
#define FG 0xFFFF
#define DIM 0x8410
#define STONE 0xFD20
#define BTN 0x2945

static int32_t W, H;

static int buttonX(int k) { return 8 + (k - 1) * ((W - 16) / 3); }
static int buttonW(void) { return (W - 16) / 3 - 8; }
static int buttonY(void) { return H - 44; }

/* Every function here is short, and that is deliberate: on an ESP32 wasm3
 * spends 48 bytes of the interpreter's native stack on each instruction a
 * function runs before it returns (or its loop goes round), and the parent
 * keeps its share while a child runs. One long frame() with the drawing in
 * it reached 9.6 KB; the 4-inch board with Wi-Fi up affords 8. */
static void drawWords(void) {
    char* p = line1;
    char* q = line2;
    line2[0] = 0;
    switch (g.mode) {
    case LOBBY:
        p = put(p, "Looking for a console...");
        q = put(q, "This console: ");
        if (self[0]) put4(q, self);
        break;
    case WAITING:
        p = put(p, "Asked ");
        put4(p, g.opp);
        put(q, "waiting for an answer");
        break;
    case PLAYING:
        p = put(p, "Against ");
        p = put4(p, g.opp);
        p = put(p, "  wins ");
        putn(p, wins);
        put(q, myTurn() ? (g.lastAcked ? "Your turn: take 1, 2 or 3" : "Your turn (waiting for their ack)")
                        : "Their turn");
        break;
    default:
        put(p, g.wonByUs ? "You won" : "You lost");
        put(q, "next game soon");
        break;
    }
}

static void drawStone(int i) {
    const int r = W / 60 + 4;
    const int col = i % 7, row = i / 7;
    braino_fill_circle(20 + r + col * (r * 2 + 8), 54 + r + row * (r * 2 + 8), r, STONE);
}

static void drawButton(int k) {
    braino_fill_rect(buttonX(k), buttonY(), buttonW(), 36, BTN);
    char b[2] = {(char)('0' + k), 0};
    braino_text(buttonX(k) + buttonW() / 2 - 4, buttonY() + 10, b, 1, 2, FG, -1);
}

static void draw(void) {
    braino_fill_rect(0, 0, W, H, BG);
    drawWords();
    braino_text(8, 6, line1, braino_strlen(line1), 2, FG, -1);
    braino_text(8, 26, line2, braino_strlen(line2), 1, DIM, -1);
    if (g.mode == PLAYING || g.mode == OVER) {
        for (int i = 0; i < g.stones; ++i) drawStone(i);
    }
    if (g.mode == PLAYING && myTurn()) {
        for (int k = 1; k <= 3; ++k) drawButton(k);
    }
}

/* ---- the app ---------------------------------------------------------- */

BRAINO_EXPORT("init") void init(void) {
    W = braino_screen_w();
    H = braino_screen_h();
    braino_store_load(0, &wins, sizeof(wins));
    const uint32_t now = (uint32_t)braino_millis();
    /* A game left in the middle is still the console's: carry on with it. */
    if (braino_console_load(&g, sizeof(g)) == sizeof(g) && g.magic == SAVE_MAGIC &&
        g.mode == PLAYING) {
        modeAt = now;
        turnAt = now;
        republish();
        say("carried on a saved game");
    } else {
        g.magic = 0;
        enter(LOBBY, now);
    }
    say("duel ready");
    braino_mark("duel", 4);
}

/* Which button a finger is on, 0 for none. */
static int pressed(void) {
    braino_touch touch;
    if (!braino_touch_read(&touch) || touch.y < buttonY()) return 0;
    for (int b = 1; b <= 3; ++b) {
        if (touch.x >= buttonX(b) && touch.x < buttonX(b) + buttonW()) return b;
    }
    return 0;
}

static int goneQuiet(uint32_t now) {
    if (braino_near_silent_ms(g.opp) <= 45000) return 0;
    /* Gone (the scanner's TTL): the built-in games offer Keep waiting or
     * End game; this one ends it. */
    braino_near_end(g.session, g.myPly, g.plies);
    finish(0, "they went quiet", now);
    return 1;
}

static void myMove(uint32_t now) {
    int k = pressed();
    if (!k && now - turnAt > AUTO_MOVE_MS) k = 1 + braino_random(3);
    if (k > g.stones) k = g.stones;
    if (k) take(k, now);
}

static void playing(uint32_t now) {
    poll(now);
    if (g.mode != PLAYING || goneQuiet(now)) return;
    if (myTurn() && g.lastAcked) myMove(now);
}

static void over(uint32_t now) {
    if (now - modeAt <= NEXT_GAME_MS) return;
    g.magic = 0;
    enter(LOBBY, now);
}

BRAINO_EXPORT("frame") void frame(int32_t nowSigned) {
    const uint32_t now = (uint32_t)nowSigned;
    if (g.mode == LOBBY) lobby(now);
    else if (g.mode == WAITING) waiting(now);
    else if (g.mode == PLAYING) playing(now);
    else over(now);
    if (dirty) {
        dirty = 0;
        draw();
    }
}
