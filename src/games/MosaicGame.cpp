// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MosaicGame.h"

#include "engine/Heard.h"
#include <stdio.h>

#include "engine/AppRegistry.h"
#include "engine/Entropy.h"
#include "games/MosaicArt.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using namespace MosaicArt;
using Lang::tr;

namespace {

/* Everything the computer does is slowed to a pace a young player can follow:
 * a moment's thought, then its take shown ringed on the plate before it
 * lands. Without these its whole turn is one frame. */
constexpr uint32_t CPU_THINK_MS = 650;
constexpr uint32_t CPU_SHOW_MS = 950;
/* The end of a round is watched row by row: each step moves the full rows of
 * one height to the walls, then the floors are charged, then the next deal. */
constexpr uint32_t TILE_STEP_MS = 650;

}   // namespace

const char* MosaicGame::title() const {
    return mosaicAppMetadata().title;
}

const char* MosaicGame::seatName(uint8_t seat) const {
    switch (mode_) {
        case Mode::Computer: return seat == 0 ? tr("You") : tr("Computer");
        case Mode::Remote: return seat == ourSeat_ ? tr("You") : opponentLabel();
        default: return seat == 0 ? tr("Player 1") : tr("Player 2");
    }
}

void MosaicGame::begin(AppContext& host) {
    best_ = host.getScore(mosaicAppMetadata().score->bestKey, 0);
    regions_ = 0;
    confirmUntilMs_ = 0;
    pausePainted_ = false;
    markFullDirty();
    /* A nearby game is the console's: the one this instance still holds from
     * this boot, else one kept in the console's storage, else the lobby. */
    if (mode_ == Mode::Remote && !ended_ && phase_ != Phase::Lobby && phase_ != Phase::Help) {
        regions_ = R_TABLE;
        restate();
        return;
    }
    if (loadGame(host)) return;
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) mode_ = Mode::Computer;
    phase_ = Phase::Lobby;
    selSource_ = selColour_ = Mo::NONE;
    seatsAtMs_ = 0;
    seatCount_ = 0;
    lobbyStale_ = true;
    if (!lastWordStanding()) host.nearbyStop();
}

void MosaicGame::end(AppContext& host) {
    if (mode_ == Mode::Waiting) {
        /* An invitation stands while somebody is here to see it answered. */
        host.nearbyStop();
        mode_ = Mode::Computer;
        return;
    }
    if (mode_ == Mode::Remote && !ended_) {
        /* Leaving the screen does not end a game across consoles: its last
         * move stays on the air and the game in the console's storage. One
         * that is over has only its last word left, given a minute. */
        saveGame(host);
        if (state_.over) host.nearbyStopLater();
        return;
    }
    if (!lastWordStanding()) host.nearbyStop();
}

/* A game under way is kept and asked about; the lobby, How to play and the
 * result card are not -- there is nothing on them to lose. A game across
 * consoles comes straight back: it has its own End game. */
Game::Keep MosaicGame::keepsGame() const {
    if (mode_ == Mode::Remote && !ended_) return Keep::Quietly;
    switch (phase_) {
        case Phase::Play:
        case Phase::CpuThink:
        case Phase::CpuShow:
        case Phase::Tiling:
        case Phase::Their:
            return Keep::Ask;
        default:
            return Keep::No;
    }
}

void MosaicGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (phase_ == Phase::CpuThink || phase_ == Phase::CpuShow || phase_ == Phase::Tiling) {
        movedOn(timerMs_, awayMs);
    }
    regions_ = R_TABLE;
    pausePainted_ = false;
    lobbyStale_ = true;
    restate();
}

void MosaicGame::setStatus(const char* line1, const char* line2) {
    /* Callers keep the first line by passing status1_ itself back. */
    if (line1 != status1_) snprintf(status1_, sizeof(status1_), "%s", line1);
    if (line2 != status2_) snprintf(status2_, sizeof(status2_), "%s", line2);
    saidIn_ = Lang::current();
    regions_ |= R_STATUS;
}

/* A line composed in one language and drawn after a change to another would
 * be the old language's bytes: the turn is said again. A passing remark (a
 * refusal, a take being shown) gives way to the turn's own line. */
void MosaicGame::restate() {
    if (saidIn_ == Lang::current()) return;
    switch (phase_) {
        case Phase::Play:
        case Phase::Their:
        case Phase::CpuThink:
            sayTurn();
            break;
        case Phase::Tiling: {
            char line1[84];
            snprintf(line1, sizeof(line1), tr("Round %u done"), static_cast<unsigned>(state_.round));
            setStatus(line1, Lang::key("Full rows move to the walls"));
            break;
        }
        default:
            break;
    }
}

void MosaicGame::setBoardStops() const {
    if (!tableUp()) {
        Ui::clearBoardStops();
        return;
    }
    const bool live = phase_ == Phase::Play;
    Ui::setBoardStops(Rect{0, PLATE_TOP, 320, PLATE_BOX}, live,
                      Rect{BIG.x, ROWS_BOX.y, BIG.w,
                           static_cast<int16_t>(FLOOR_BOX.y + FLOOR_BOX.h - ROWS_BOX.y)});
}

void MosaicGame::dirtySource(uint8_t source) {
    if (source < Mo::PLATES) {
        regions_ = static_cast<uint16_t>(regions_ | (R_PLATE0 << source));
    } else if (source == Mo::MIDDLE) {
        regions_ |= R_MIDDLE;
    }
}

// ----------------------------------------------------------------------
// Flow
// ----------------------------------------------------------------------

void MosaicGame::startGame(AppContext& host, Mode mode, uint32_t seed) {
    mode_ = mode;
    if (mode != Mode::Remote) ourSeat_ = 0;
    Mo::newGame(state_, seed, 0);
    view_ = ourSeat_;
    selSource_ = selColour_ = Mo::NONE;
    glow_[0] = glow_[1] = Mo::NONE;
    newBest_ = false;
    showingRemote_ = false;
    phase_ = Phase::Play;
    host.playSound(Sound::Whoosh);
    markFullDirty();
    enterTurn(host);
    saveGame(host);   // a nearby game is the console's from its first deal
}

void MosaicGame::enterTurn(AppContext& host) {
    (void)host;
    selSource_ = selColour_ = Mo::NONE;
    if (state_.over) {
        finish(host);
        return;
    }
    if (Mo::roundOver(state_)) {
        startTiling(host);
        return;
    }
    const uint8_t seat = state_.turn;
    regions_ |= R_HEAD | R_SMALL | R_ROWS | R_FLOOR;
    if (isRemote(seat)) {
        phase_ = Phase::Their;
        sayTurn();
        return;
    }
    if (isComputer(seat)) {
        phase_ = Phase::CpuThink;
        timerMs_ = millis() + CPU_THINK_MS;
        sayTurn();
        return;
    }
    phase_ = Phase::Play;
    if (mode_ == Mode::Local && view_ != seat) {
        /* Two players on one console: the board in front of you is yours. */
        view_ = seat;
        regions_ |= R_WALL;
    }
    sayTurn();
}

void MosaicGame::sayTurn() {
    char line1[84];
    snprintf(line1, sizeof(line1), tr("Round %u"), static_cast<unsigned>(state_.round));
    if (phase_ == Phase::Their) {
        char wait[132];
        snprintf(wait, sizeof(wait), tr("Waiting for %s"), opponentLabel());
        setStatus(line1, wait);
        return;
    }
    if (phase_ == Phase::CpuThink) {
        setStatus(line1, Lang::key("The computer is choosing..."));
        return;
    }
    char line2[192];
    if (mode_ != Mode::Local) {
        snprintf(line2, sizeof(line2), "%s", Lang::key("Your turn: tap a plate"));
    } else {
        snprintf(line2, sizeof(line2), tr("%s: tap a plate"), seatName(state_.turn));
    }
    setStatus(line1, line2);
}

void MosaicGame::select(AppContext& host, uint8_t source, uint8_t colour) {
    dirtySource(selSource_);
    if (selSource_ == source && selColour_ == colour) {
        selSource_ = selColour_ = Mo::NONE;
        host.playSound(Sound::Tap);
        setStatus(status1_, Lang::key("Tap tiles on a plate"));
    } else {
        selSource_ = source;
        selColour_ = colour;
        dirtySource(source);
        host.playSound(Sound::Select);
        char line2[192];
        const unsigned n = Mo::available(state_, source, colour);
        snprintf(line2, sizeof(line2), tr("%u %s: tap a row"), n, colourName(colour));
        setStatus(status1_, line2);
    }
    regions_ |= R_ROWS | R_FLOOR;
}

void MosaicGame::place(AppContext& host, uint8_t row) {
    if (selColour_ == Mo::NONE) {
        setStatus(status1_, Lang::key("First tap tiles on a plate"));
        host.beepError();
        return;
    }
    const Mo::Refusal why = Mo::refusal(state_.p[state_.turn], selColour_, row);
    if (why != Mo::Refusal::None) {
        char line2[192];
        const char* name = colourName(selColour_);
        switch (why) {
            case Mo::Refusal::OnWall:
                snprintf(line2, sizeof(line2), tr("That wall row has %s already"), name);
                break;
            case Mo::Refusal::OtherColour:
                snprintf(line2, sizeof(line2), tr("That row is saving %s"),
                         colourName(state_.p[state_.turn].rowColour[row]));
                break;
            case Mo::Refusal::RowFull:
                snprintf(line2, sizeof(line2), "%s", Lang::key("That row is full"));
                break;
            default:
                snprintf(line2, sizeof(line2), "%s", Lang::key("Not there"));
                break;
        }
        setStatus(status1_, line2);
        host.beepError();
        return;
    }
    applyMove(host, Mo::Move{selSource_, selColour_, row});
}

void MosaicGame::applyMove(AppContext& host, const Mo::Move& m) {
    const uint8_t mover = state_.turn;
    const uint8_t take = Mo::available(state_, m.source, m.colour);
    const Mo::Player& pl = state_.p[mover];
    const uint8_t space = m.row < Mo::ROWS ? static_cast<uint8_t>(m.row + 1 - pl.rowCount[m.row]) : 0;
    const bool fell = take > space || (m.source == Mo::MIDDLE && state_.tokenInMiddle);
    if (!Mo::play(state_, m)) return;   // cannot happen: every caller checked
    dirtySource(m.source);
    if (m.source < Mo::PLATES) regions_ |= R_MIDDLE;   // the rest slid in
    regions_ |= mover == view_ ? (R_ROWS | R_FLOOR) : R_SMALL;
    regions_ |= R_HEAD | R_SMALL;
    host.playSound(fell ? Sound::Whoosh : Sound::Pop);
    selSource_ = selColour_ = Mo::NONE;
    if (mode_ == Mode::Remote && mover == ourSeat_) publishMove(host, m);
    enterTurn(host);
    saveGame(host);
    if ((isComputer(mover) || isRemote(mover)) && phase_ == Phase::Play) {
        char line2[192];
        if (isComputer(mover)) {
            snprintf(line2, sizeof(line2), tr("It took %u %s. Your turn!"),
                     static_cast<unsigned>(take), colourName(m.colour));
        } else {
            snprintf(line2, sizeof(line2), tr("%s took %u %s. Your turn!"), opponentLabel(),
                     static_cast<unsigned>(take), colourName(m.colour));
        }
        setStatus(status1_, line2);
        host.playSound(Sound::YourTurn);
    }
}

void MosaicGame::updateCpu(AppContext& host, uint32_t now) {
    if (static_cast<int32_t>(now - timerMs_) < 0) return;
    if (phase_ == Phase::CpuThink) {
        cpuMove_ = Mo::chooseMove(state_, Entropy::below(0xFFFFFFFFU));
        selSource_ = cpuMove_.source;
        selColour_ = cpuMove_.colour;
        dirtySource(cpuMove_.source);
        char line2[192];
        snprintf(line2, sizeof(line2), tr("The computer takes %u %s"),
                 static_cast<unsigned>(Mo::available(state_, cpuMove_.source, cpuMove_.colour)),
                 colourName(cpuMove_.colour));
        setStatus(status1_, line2);
        phase_ = Phase::CpuShow;
        timerMs_ = now + CPU_SHOW_MS;
        return;
    }
    /* CpuShow: it lands. The other console's move counts as played here
     * only now, so a screen left while it was being shown hears it again
     * rather than losing it. */
    if (showingRemote_) {
        showingRemote_ = false;
        applied_ = static_cast<uint8_t>((applied_ + 1) & 0x7F);
    }
    applyMove(host, cpuMove_);
}

void MosaicGame::startTiling(AppContext& host) {
    phase_ = Phase::Tiling;
    tileStep_ = 0;
    timerMs_ = millis() + TILE_STEP_MS;
    char line1[84];
    snprintf(line1, sizeof(line1), tr("Round %u done"), static_cast<unsigned>(state_.round));
    setStatus(line1, Lang::key("Full rows move to the walls"));
    regions_ |= R_HEAD | R_SMALL | R_ROWS | R_FLOOR;
    host.playSound(Sound::LevelUp);
}

void MosaicGame::tilingStep(AppContext& host) {
    const uint32_t now = millis();
    for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
        if (glow_[p] != Mo::NONE) {
            glow_[p] = Mo::NONE;
            regions_ |= p == view_ ? R_WALL : R_SMALL;
        }
    }
    while (tileStep_ < Mo::ROWS) {
        const uint8_t r = tileStep_++;
        int16_t gained[Mo::PLAYERS] = {-1, -1};
        bool any = false;
        for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
            uint8_t col = 0;
            gained[p] = Mo::tileRow(state_, p, r, col);
            if (gained[p] < 0) continue;
            any = true;
            glow_[p] = static_cast<uint8_t>(r * 5 + col);
            regions_ |= p == view_ ? (R_ROWS | R_WALL | R_HEAD) : R_SMALL;
        }
        if (!any) continue;
        char line2[192];
        if (gained[0] >= 0 && gained[1] >= 0) {
            snprintf(line2, sizeof(line2), "%s +%d, %s +%d", seatName(0), gained[0], seatName(1), gained[1]);
        } else {
            const uint8_t p = gained[0] >= 0 ? 0 : 1;
            snprintf(line2, sizeof(line2), "%s +%d", seatName(p), gained[p]);
        }
        setStatus(status1_, line2);
        host.playSound(Sound::Coin);
        host.pulseRgb(255, 200, 0, 200);
        timerMs_ = now + TILE_STEP_MS;
        return;
    }
    if (tileStep_ == Mo::ROWS) {
        ++tileStep_;
        int16_t lost[Mo::PLAYERS] = {0, 0};
        for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
            if (state_.p[p].floorCount == 0) continue;
            lost[p] = Mo::clearFloor(state_, p);
            regions_ |= p == view_ ? (R_FLOOR | R_HEAD) : R_SMALL;
        }
        if (lost[0] || lost[1]) {
            char line2[192];
            if (lost[0] && lost[1]) {
                snprintf(line2, sizeof(line2), tr("Floor: %s -%d, %s -%d"), seatName(0), lost[0], seatName(1), lost[1]);
            } else {
                const uint8_t p = lost[0] ? 0 : 1;
                snprintf(line2, sizeof(line2), tr("Floor: %s -%d"), seatName(p), lost[p]);
            }
            setStatus(status1_, line2);
            host.playSound(Sound::Whoosh);
            timerMs_ = now + TILE_STEP_MS;
            return;
        }
    }
    /* The next deal, or the end. */
    if (Mo::gameEnds(state_) || !Mo::startRound(state_)) {
        finish(host);
        return;
    }
    for (uint8_t i = 0; i < Mo::PLATES; ++i) dirtySource(i);
    regions_ |= R_MIDDLE;
    host.playSound(Sound::Whoosh);
    enterTurn(host);
    saveGame(host);
}

void MosaicGame::finish(AppContext& host) {
    for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
        beforeBonus_[p] = state_.p[p].score;
        bonus_[p] = Mo::bonusFor(state_.p[p]);
    }
    Mo::finishGame(state_);
    phase_ = Phase::Result;
    selSource_ = selColour_ = Mo::NONE;
    const uint8_t w = Mo::winner(state_);
    Heard::finished(mode_ != Mode::Computer || w >= Mo::PLAYERS ? Heard::What::Finished
                    : w == ourSeat_                             ? Heard::What::Won
                                                                : Heard::What::Lost);
    newBest_ = false;
    if (mode_ != Mode::Local) {
        const uint32_t mine = static_cast<uint32_t>(state_.p[ourSeat_].score);
        newBest_ = host.saveBestScore(mosaicAppMetadata().score->bestKey, mine, false) && mine > 0;
        if (mine > best_) best_ = mine;
    }
    if (newBest_) {
        host.pulseRgb(0, 255, 40, 600);
        host.playSound(Sound::HighScore);
    } else if (mode_ == Mode::Local || w == ourSeat_) {
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::Victory);
    } else {
        host.playSound(Sound::GameOver);
    }
    saveGame(host);
    markFullDirty();
}

// ----------------------------------------------------------------------
// Touch
// ----------------------------------------------------------------------

void MosaicGame::tapTable(AppContext& host, int16_t x, int16_t y) {
    for (uint8_t i = 0; i < Mo::PLATES; ++i) {
        if (!plateBox(i).contains(x, y)) continue;
        /* The quarter of the plate that was pressed; an empty quarter means
         * the nearest tile that is there. */
        uint8_t k = static_cast<uint8_t>((x >= plateCx(i) ? 1 : 0) + (y >= PLATE_CY ? 2 : 0));
        static constexpr uint8_t NEXT[4][3] = {{1, 2, 3}, {0, 3, 2}, {3, 0, 1}, {2, 1, 0}};
        uint8_t t = state_.plate[i][k];
        for (uint8_t j = 0; j < 3 && t == Mo::NONE; ++j) t = state_.plate[i][NEXT[k][j]];
        if (t != Mo::NONE) select(host, i, t);
        return;
    }
    for (uint8_t c = 0; c < Mo::COLOURS; ++c) {
        if (state_.middle[c] && middleChip(c).contains(x, y, 1)) {
            select(host, Mo::MIDDLE, c);
            return;
        }
    }
    for (uint8_t r = 0; r < Mo::ROWS; ++r) {
        if (rowRect(r).contains(x, y) || wallRowHit(r).contains(x, y)) {
            place(host, r);
            return;
        }
    }
    if (FLOOR_BOX.contains(x, y)) {
        place(host, Mo::FLOOR);
    }
}

void MosaicGame::update(AppContext& host, const TouchPoint& touch) {
    /* The player pressed this console's invitation on the launcher and said
     * Join: take it as a press on this lobby's Accept, wherever the game
     * opened (AppContext::nearbyTakeJoin()). */
    {
        NearbySeat join;
        if (host.nearbyTakeJoin(join)) {
            host.nearbyStop();
            host.playSound(Sound::Select);
            startRemote(host, join, join.session, join.weMoveFirst, false);
            markFullDirty();
            return;
        }
    }
    setBoardStops();
    const uint32_t now = millis();
    /* The other console first, so a move that did arrive is played before
     * its silence is measured, and the pause before any tap, so a press
     * through the card is never a move. */
    if ((mode_ == Mode::Remote && !ended_) || mode_ == Mode::Waiting) {
        pollRemote(host, now);
    }
    if (phase_ == Phase::Lobby && now - seatsAtMs_ >= 1000) refreshSeats(host);
    if (phase_ == Phase::CpuThink || phase_ == Phase::CpuShow) {
        updateCpu(host, now);
    } else if (phase_ == Phase::Tiling && static_cast<int32_t>(now - timerMs_) >= 0) {
        tilingStep(host);
    }
    if (confirmUntilMs_ != 0 && static_cast<int32_t>(now - confirmUntilMs_) >= 0) {
        confirmUntilMs_ = 0;
        regions_ |= R_STATUS;
    }
    const bool swallowed = updatePause(host, touch, now);
    if (touch.justPressed && !swallowed) {
        if (mode_ == Mode::Remote && tableUp() && END_BUTTON.contains(touch.x, touch.y, 2)) {
            tapEnd(host);
        } else {
            switch (phase_) {
                case Phase::Lobby:  tapLobby(host, touch.x, touch.y); break;
                case Phase::Help:   tapHelp(host, touch.x, touch.y); break;
                case Phase::Result: tapResult(host, touch.x, touch.y); break;
                case Phase::Play:   tapTable(host, touch.x, touch.y); break;
                default: break;
            }
        }
    }
    if (regions_ || lobbyStale_) markDirty();
}

void MosaicGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    switch (phase_) {
        case Phase::Lobby:  drawLobby(host); break;
        case Phase::Help:   drawHelp(host); break;
        case Phase::Result: drawResult(host); break;
        default:
            drawTableFrame(tft);
            Ui::setNextStop(Rect{0, 0, 0, 0});   // a pause card names its own
            regions_ = R_TABLE;
            pausePainted_ = false;
            break;
    }
}

void MosaicGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (phase_ == Phase::Lobby) {
        if (lobbyStale_) drawLobbyRows(tft);
        lobbyStale_ = false;
        regions_ = 0;
        return;
    }
    if (!tableUp()) {
        regions_ = 0;
        return;
    }
    if (regions_) {
        const uint16_t todo = regions_;
        regions_ = 0;
        drawRegions(tft, todo);
        pausePainted_ = false;   // whatever was under the card is drawn over it
    }
    drawPause(tft);
}
