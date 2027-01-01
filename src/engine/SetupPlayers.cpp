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
#include "engine/GameSets.h"
#include "engine/GameSubjects.h"
#include "hal/PlayerLook.h"
#include "ui/Lang.h"
#if GUME_CARD_GAMES
#include "wasm/WasmShelf.h"
#endif

using Lang::tr;

/* The players, and the games each of them sees: who there is, one of them,
 * a set of games at a time, or game by game. What is stored is what Profiles
 * stores, in the same place -- a game's own setting for that player -- so
 * the list there and the sets here are two views of one thing. */

namespace {
using GameSubjects::Subject;

/* The cells of a player's games: a set of them each (GameSets.h), and the way
 * to the whole list, where everything is by name -- a card's games too, which
 * no set holds. */
constexpr uint8_t SET_EACH = GameSets::COUNT;
constexpr uint8_t SET_CELLS = SET_EACH + 1;

/* The administrator sees every system app whatever is ticked, so only the
 * games are theirs to choose -- as in their own list in Profiles. */
uint8_t choosable(Board& board, uint8_t player) {
    return board.isAdminProfile(player) ? playableAppCount() : playerChoosableCount();
}

/* What an entry of the list is. A card's game has a listing as the console's
 * own games have, so having one is not enough: the shelf says which it is. */
GameSets::Entry entryAt(uint8_t index) {
    const AppDefinition& app = playerChoosableAt(index);
    GameSets::Kind kind = app.isCatalogApp() ? GameSets::Kind::Game : GameSets::Kind::App;
#if GUME_CARD_GAMES
    if (WasmShelf::holds(app)) kind = GameSets::Kind::CardGame;
#endif
    return {kind, app.id(), app.defaultVisible()};
}

GameSets::Tally tally(Board& board, uint8_t player, uint8_t set) {
    return GameSets::tally(board.visibilityOf(player), set, choosable(board, player), entryAt);
}

/* A whole set shown or hidden, in one write. False when the storage did not
 * take it, and the list is what it was. */
bool giveSet(Board& board, uint8_t player, uint8_t set, bool shown) {
    GameVisibility::Table table = board.visibilityOf(player);
    GameSets::give(table, set, shown, choosable(board, player), entryAt);
    return board.storeVisibility(player, table);
}

/* A player's own theme: one cell above Rename and Remove, which steps
 * through the console's and then every theme, as Profiles -> Edit ->
 * Theme and saver does. The administrator and Guest see the console's, so
 * they have no such cell. */
constexpr uint8_t THEME_COUNT = static_cast<uint8_t>(Board::ThemeMode::Count);

bool themeCell(Board& board, uint8_t player) {
    return PlayerLook::hasOwn(player, Board::GUEST_INDEX, board.adminProfileIndex());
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
#if GUME_CARD_GAMES
        case Pane::Give: {
            const AppDefinition* app = host.askedToGive();      // the maker's own word, as written
            snprintf(out.headline, sizeof(out.headline), "%s", app != nullptr ? app->title() : "");
            out.text[0] = tr(CardSign::warning());
            return;
        }
#endif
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
            const bool theme = themeCell(board, player_);
            const uint8_t n = static_cast<uint8_t>(1 + (theme ? 1 : 0) + (removable ? 1 : 0));
            if (i >= n) return false;
            /* The theme takes a row of its own, above Rename and Remove: its
             * words and the theme's name do not fit a third of a 320px row. */
            const uint8_t rows = theme ? 2 : 1;
            const uint8_t cols = removable ? 2 : 1;
            if (theme && i == 1) {
                out.r = gridRect(w, h, rows, 0, 1, 0);
                const uint8_t own = board.playerLook(player_).theme;
                const bool given = own != PlayerLook::NONE && own < THEME_COUNT;
                const uint8_t shown = given ? own : static_cast<uint8_t>(board.themeMode());
                out.style = Style::Row;
                snprintf(out.text, sizeof(out.text), "%s",
                         given ? tr("Theme") : tr("Theme: the console's"));
                snprintf(out.side, sizeof(out.side), "%s",
                         Ui::themeWord(static_cast<Ui::Theme>(shown)));
                return true;
            }
            out.r = gridRect(w, h, rows, static_cast<uint8_t>(rows - 1), cols, i == 0 ? 0 : 1);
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
        case Pane::Give:
            if (i > 1) return false;
            out.r = gridRect(w, h, 1, 0, 2, i);
            out.style = i == 0 ? Style::Chosen : Style::Plain;
            snprintf(out.text, sizeof(out.text), "%s", i == 0 ? tr("Not now") : tr("Give it"));
            return true;
        case Pane::PlayerGames: {
            if (i >= SET_CELLS) return false;
            out.r = gridRect(w, h, SET_CELLS / 2, static_cast<uint8_t>(i / 2), 2,
                             static_cast<uint8_t>(i % 2));
            if (i == SET_EACH) {
                snprintf(out.text, sizeof(out.text), "%s", tr("One by one"));
                return true;
            }
            const GameSets::Tally t = tally(board, player_, i);
            if (i == GameSets::APPS && t.total == 0) {
                out.style = Style::Empty;       // the administrator has them all
                return true;
            }
            out.style = Style::Toggle;
            out.on = t.state();
            snprintf(out.text, sizeof(out.text), "%s",
                     i == GameSets::ALL    ? tr("All games")
                     : i == GameSets::APPS ? tr("Scores and other apps")
                                           : tr(GameSubjects::name(
                                                 static_cast<Subject>(i - GameSets::SUBJECTS))));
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
            const GameSets::Tally t = tally(board, i, GameSets::ALL);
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

/* A game given to the player or taken back, or the question first
 * (wasm/CardSign.h). */
void SetupScreen::tickGame(GameHost& host, const AppDefinition& app, bool give) {
    Board& board = host.board();
    const Giving may = give ? host.mayGive(app) : Giving::Yes;
    if (may == Giving::Ask) {
        show(Pane::Give);
        return;
    }
    if (may == Giving::No) {        // a notice says why
        board.beepError();
        return;
    }
    if (!board.setGameVisibleFor(app.visibilityKey(), player_, give)) board.beepError();
    markDirty();
}

/* From the question to the page of the list it was asked on. */
void SetupScreen::backToList() {
    show(Pane::GameList);
    page_ = tickedPage_;
}

void SetupScreen::playerPress(GameHost& host, uint8_t i) {
    Board& board = host.board();
    host.playSound(Sound::Tap);
    switch (pane_) {
        case Pane::Player:
            if (i == 0) {
                openName(host, player_);
            } else if (i == 1 && themeCell(board, player_)) {
                PlayerLook::Look look = board.playerLook(player_);
                look.theme = PlayerLook::step(look.theme, THEME_COUNT, false);
                board.setPlayerLook(player_, look);
                markDirty();
            } else {
                show(Pane::Remove);
            }
            return;
        case Pane::Remove:
            if (i == 0) {
                show(Pane::Player);
            } else {
                if (!board.removePlayer(player_)) board.beepError();   // still on the list
                show(Pane::Step);
            }
            return;
        case Pane::PlayerGames:
            if (i == SET_EACH) {
                ticked_ = NO_CELL;
                show(Pane::GameList);
                return;
            }
            if (!giveSet(board, player_, i, tally(board, player_, i).state() != 2)) board.beepError();
            markDirty();
            return;
        case Pane::GameList: {
            /* A card's games came in this very frame: the press was for the
             * list still on the panel. */
            if (needsFullRender()) return;
            const uint8_t perPage = static_cast<uint8_t>(
                listRows(static_cast<int16_t>(host.display().height()), true) *
                listCols(static_cast<int16_t>(host.display().width())));
            if (i >= perPage) {
                turnPage(host, i == perPage + 2, choosable(board, player_), perPage);
                return;
            }
            ticked_ = i;
            tickedPage_ = page_;
            const AppDefinition& app = playerChoosableAt(static_cast<uint8_t>(page_ * perPage + i));
            tickGame(host, app, !board.gameVisibleFor(app.visibilityKey(), player_, app.defaultVisible()));
            return;
        }
        case Pane::Give: {
            const AppDefinition* app = host.askedToGive();
            host.answerGive(i == 1);
            backToList();
            /* Given, and not turned over: the cable may have given it meanwhile. */
            if (i == 1 && app != nullptr) tickGame(host, *app, true);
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
