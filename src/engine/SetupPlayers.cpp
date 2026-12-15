// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SetupScreen.h"

#include "engine/AppRegistry.h"
#include "engine/GameSubjects.h"
#include "ui/Lang.h"

using Lang::tr;

/* The players, and the games each of them sees: who there is, one of them,
 * a set of games at a time, or game by game. What is stored is what Profiles
 * stores, in the same place -- a game's own setting for that player -- so
 * the list there and the sets here are two views of one thing. */

namespace {
using GameSubjects::Subject;

/* The cells of a player's games: everything, a subject each, the system apps
 * that are the administrator's to give, and the way to the whole list. */
constexpr uint8_t SET_ALL = 0;
constexpr uint8_t SET_SUBJECTS = 1;
constexpr uint8_t SET_APPS = SET_SUBJECTS + GameSubjects::COUNT;
constexpr uint8_t SET_EACH = SET_APPS + 1;
constexpr uint8_t SET_CELLS = SET_EACH + 1;

/* The administrator sees every system app whatever is ticked, so only the
 * games are theirs to choose -- as in their own list in Profiles. */
uint8_t choosable(Board& board, uint8_t player) {
    return board.isAdminProfile(player) ? playableAppCount() : playerChoosableCount();
}

bool inSet(uint8_t index, uint8_t set) {
    const bool game = index < playableAppCount();
    if (set == SET_ALL) return game;
    if (set == SET_APPS) return !game;
    return game && static_cast<uint8_t>(GameSubjects::of(playerChoosableAt(index).id())) ==
                       set - SET_SUBJECTS;
}

struct Tally {
    uint8_t shown = 0;
    uint8_t total = 0;
    uint8_t state() const { return shown == 0 ? 0 : shown < total ? 1 : 2; }
};

Tally tally(Board& board, uint8_t player, uint8_t set) {
    const GameVisibility::Table table = board.visibilityOf(player);
    Tally t;
    const uint8_t count = choosable(board, player);
    for (uint8_t i = 0; i < count; ++i) {
        if (!inSet(i, set)) continue;
        const AppDefinition& app = playerChoosableAt(i);
        ++t.total;
        if (table.shown(app.visibilityKey().value, app.defaultVisible())) ++t.shown;
    }
    return t;
}

/* A whole set shown or hidden, in one write. */
void giveSet(Board& board, uint8_t player, uint8_t set, bool shown) {
    GameVisibility::Table table = board.visibilityOf(player);
    const uint8_t count = choosable(board, player);
    for (uint8_t i = 0; i < count; ++i) {
        if (inSet(i, set)) (void)table.set(playerChoosableAt(i).visibilityKey().value, shown);
    }
    board.storeVisibility(player, table);
}

}   // namespace

void SetupScreen::playerWords(GameHost& host, Words& out) {
    Board& board = host.board();
    char name[Board::PROFILE_NAME_MAX + 1] = {};
    if (player_ < board.playerCount()) board.copyProfileName(player_, name, sizeof(name));
    switch (pane_) {
        case Pane::Player:
            snprintf(out.headline, sizeof(out.headline), "%s", name);
            if (board.isAdminProfile(player_)) {
                out.text[0] = tr("This is the administrator's profile.");
            }
            return;
        case Pane::Remove:
            snprintf(out.headline, sizeof(out.headline), tr("Remove %s?"), name);
            out.text[0] = tr("Their scores and their list of games go too.");
            return;
        case Pane::PlayerGames:
            snprintf(out.headline, sizeof(out.headline), tr("Games for %s"), name);
            return;
        case Pane::GameList:
            snprintf(out.headline, sizeof(out.headline), tr("Games for %s: tick to show"), name);
            return;
        default:
            snprintf(out.headline, sizeof(out.headline), "%s",
                     step_ == Step::Players ? tr("Who will play?") : tr("Choose games for a player"));
            return;
    }
}

bool SetupScreen::playerCell(GameHost& host, uint8_t i, Cell& out) {
    Board& board = host.board();
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());
    switch (pane_) {
        case Pane::Player: {
            const bool removable =
                SetupFlow::mayRemovePlayer(mode_, board.isAdminProfile(player_));
            if (i > (removable ? 1 : 0)) return false;
            out.r = gridRect(w, h, 1, 0, removable ? 2 : 1, i);
            out.style = i == 0 ? Style::Plain : Style::Stop;
            snprintf(out.text, sizeof(out.text), "%s", i == 0 ? tr("Rename") : tr("Remove"));
            return true;
        }
        case Pane::Remove:
            if (i > 1) return false;
            out.r = gridRect(w, h, 1, 0, 2, i);
            out.style = i == 0 ? Style::Chosen : Style::Stop;
            snprintf(out.text, sizeof(out.text), "%s", i == 0 ? tr("Keep") : tr("Remove"));
            return true;
        case Pane::PlayerGames: {
            if (i >= SET_CELLS) return false;
            out.r = gridRect(w, h, SET_CELLS / 2, static_cast<uint8_t>(i / 2), 2,
                             static_cast<uint8_t>(i % 2));
            if (i == SET_EACH) {
                snprintf(out.text, sizeof(out.text), "%s", tr("One by one"));
                return true;
            }
            const Tally t = tally(board, player_, i);
            if (i == SET_APPS && t.total == 0) {
                out.style = Style::Empty;       // the administrator has them all
                return true;
            }
            out.style = Style::Toggle;
            out.on = t.state();
            snprintf(out.text, sizeof(out.text), "%s",
                     i == SET_ALL    ? tr("All games")
                     : i == SET_APPS ? tr("Scores and other apps")
                                     : tr(GameSubjects::name(
                                           static_cast<Subject>(i - SET_SUBJECTS))));
            snprintf(out.side, sizeof(out.side), tr("%u of %u"), static_cast<unsigned>(t.shown),
                     static_cast<unsigned>(t.total));
            return true;
        }
        case Pane::GameList: {
            const uint8_t cols = listCols(w);
            const uint8_t perPage = static_cast<uint8_t>(listRows(h, true) * cols);
            const uint8_t count = choosable(board, player_);
            if (i >= perPage) {
                return pagerCell(w, h, static_cast<uint8_t>(i - perPage), count, perPage, out);
            }
            const uint8_t item = static_cast<uint8_t>(page_ * perPage + i);
            out.r = listRect(w, i, cols);
            if (item >= count) {
                out.style = Style::Empty;
                return true;
            }
            const AppDefinition& app = playerChoosableAt(item);
            out.style = Style::Tick;
            out.on = board.gameVisibleFor(app.visibilityKey(), player_, app.defaultVisible()) ? 1 : 0;
            snprintf(out.text, sizeof(out.text), "%s", tr(app.label()));
            return true;
        }
        default:
            break;
    }

    /* Who there is: a row a player, and under them somebody new. */
    const uint8_t count = board.playerCount();
    if (i < count) {
        out.r = listRect(w, i, 1);
        out.style = Style::Row;
        board.copyProfileName(i, out.text, sizeof(out.text));
        if (step_ == Step::Games) {
            const Tally t = tally(board, i, SET_ALL);
            snprintf(out.side, sizeof(out.side), tr("%u of %u"), static_cast<unsigned>(t.shown),
                     static_cast<unsigned>(t.total));
        } else if (board.isAdminProfile(i)) {
            snprintf(out.side, sizeof(out.side), "%s", tr("Administrator"));
        }
        return true;
    }
    if (i > count || step_ != Step::Players || count >= Board::MAX_PLAYERS) return false;
    out.r = listRect(w, i, 1);
    out.style = Style::Chosen;
    snprintf(out.text, sizeof(out.text), "%s", tr("Add a player"));
    return true;
}

void SetupScreen::playerPress(GameHost& host, uint8_t i) {
    Board& board = host.board();
    host.playSound(Sound::Tap);
    switch (pane_) {
        case Pane::Player:
            if (i == 0) {
                openName(host, player_);
            } else {
                show(Pane::Remove);
            }
            return;
        case Pane::Remove:
            if (i == 0) {
                show(Pane::Player);
            } else {
                board.removePlayer(player_);
                show(Pane::Step);
            }
            return;
        case Pane::PlayerGames:
            if (i == SET_EACH) {
                show(Pane::GameList);
                return;
            }
            giveSet(board, player_, i, tally(board, player_, i).state() != 2);
            markDirty();
            return;
        case Pane::GameList: {
            const uint8_t perPage = static_cast<uint8_t>(
                listRows(static_cast<int16_t>(host.display().height()), true) *
                listCols(static_cast<int16_t>(host.display().width())));
            if (i >= perPage) {
                turnPage(host, i == perPage + 2, choosable(board, player_), perPage);
                return;
            }
            const AppDefinition& app = playerChoosableAt(static_cast<uint8_t>(page_ * perPage + i));
            board.setGameVisibleFor(
                app.visibilityKey(), player_,
                !board.gameVisibleFor(app.visibilityKey(), player_, app.defaultVisible()));
            markDirty();
            return;
        }
        default:
            break;
    }
    if (i >= board.playerCount()) {
        openName(host, NO_PLAYER);
        return;
    }
    player_ = i;
    show(step_ == Step::Games ? Pane::PlayerGames : Pane::Player);
}
