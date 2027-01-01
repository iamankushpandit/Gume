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
#include "engine/GroupGames.h"
#include "engine/LauncherApp.h"
#include "engine/TourCard.h"
#include "games/ProfileApp.h"
#include "ui/FocusRecorder.h"
#include "ui/Lang.h"
#include "ui/LauncherIcons.h"
#include "ui/LauncherLayout.h"
#include "ui/Stops.h"
#if GUME_CARD_GAMES
#include "ui/HeaderSigns.h"
#endif

using Lang::tr;

/* The administrator's tour: where things are, one at a time.
 *
 * THE PICTURES ARE THE SCREENS. Each page has the launcher, a game's top bar
 * or the player picker drawn on the panel by the code that draws it for real,
 * and the ring goes round the rectangle that code lays the control out in, so
 * a control that moves takes its ring with it. Nothing here states where
 * anything is.
 *
 * Over the picture is a card with the words and Back, End tour and Next. It
 * keeps clear of what the ring is round (TourCard.h, which also says how many
 * lines a page's words may take), and while it is up only what is on it can
 * be pressed: the picture is not a screen.
 *
 * Which pages there are, and in what order, is SetupFlow::TourPage: the page
 * about games from a card is there only on a console that takes them. */

using SetupFlow::TourPage;

namespace {
#if GUME_CARD_GAMES
constexpr const char* EXPANSIONS_ID = "expansions";   // AppRegistry.cpp's systemApp()
#endif

using TourCard::BUTTON_H;
using TourCard::EDGE;
using TourCard::MAX_LINES;
using TourCard::PAD;
using TourCard::RING;

constexpr int16_t MIDDLE_W = 60;        // End tour's least: its words at font 1
constexpr int16_t APP_W = 38;           // an app's tile on the last page, round a whole icon
constexpr int16_t APP_H = 34;
constexpr int16_t APP_PITCH_MAX = 56;

/* From one line of the card to the next: taller in Hindi. */
int16_t lineH() { return max<int16_t>(18, static_cast<int16_t>(Lang::lineHeight(Ui::Type::Text) + 1)); }

/* A page's words, in English. A page that says more on some consoles than on
 * others has a sentence for each, whole, so that each can be translated and
 * measured whole: a dimmed tile only where the launcher shows one -- with such
 * games hidden not every game has a tile, and it does not say so -- and a card's games
 * only where a card can bring any. */
const char* pageWords(TourPage page, Board& board) {
    switch (page) {
        case TourPage::Tiles:
            return playableHereCount() < playableAppCount() && board.unplayableShown()
                ? Lang::key("Every game has a tile. Press one to play it. A dimmed one cannot be played here: press it to see why.")
                : Lang::key("Press a game's tile to play it.");
        case TourPage::Group:
            return Lang::key("Group games: the whole room plays together, each on their own phone.");
        case TourPage::Pages:
            return Lang::key("Prev and Next turn the page. A letter on the right goes straight to the games that begin with it.");
        case TourPage::Name:
            return Lang::key("This is the profile in use. Press the name to choose another.");
        case TourPage::Lock:
            return Board::hasSound()
                ? Lang::key("The padlock turns the screen off and locks it. The speaker beside it mutes the sound.")
                : Lang::key("The padlock turns the screen off and locks it.");
        case TourPage::Gear:
            return Lang::key("The gear opens Settings. Only the administrator sees it.");
        case TourPage::Game:
            return BOARD.hasBootButton()
                ? Lang::key("Home leaves a game, and the game waits for you to come back. The BOOT button does the same.")
                : Lang::key("Home leaves a game, and the game waits for you to come back.");
        case TourPage::Picker:
            return Lang::key("The console starts by asking for your profile. The administrator's asks for the PIN.");
        case TourPage::Edit:
            return Lang::key("The pencil renames a player, removes one, and opens their list of games.");
        case TourPage::Games:
            return SetupScreen::takesCards()
                ? Lang::key("A player sees the games that are ticked here. Only the administrator can change the ticks. A card's games start unticked.")
                : Lang::key("A player sees the games that are ticked here. Only the administrator can change the ticks.");
        case TourPage::Cards:
            return Lang::key("Expansions lists what a card brought. Its games have a card on their tile.");
        default:
            return "";
    }
}

/* Three lines, dark or light as the theme has them: the middle one in the
 * colour of writing with the ground's either side of it, so the ring is seen
 * on a header, on a tile and across the edge of one. */
void drawRing(Ui::Renderer& tft, const Rect& t) {
    const int16_t x0 = max<int16_t>(0, static_cast<int16_t>(t.x - RING));
    const int16_t y0 = max<int16_t>(0, static_cast<int16_t>(t.y - RING));
    const int16_t x1 = min<int16_t>(static_cast<int16_t>(tft.width()),
                                    static_cast<int16_t>(t.x + t.w + RING));
    const int16_t y1 = min<int16_t>(static_cast<int16_t>(tft.height()),
                                    static_cast<int16_t>(t.y + t.h + RING));
    for (int16_t i = 0; i < RING; ++i) {
        tft.drawRect(static_cast<int16_t>(x0 + i), static_cast<int16_t>(y0 + i),
                     static_cast<int16_t>(x1 - x0 - 2 * i), static_cast<int16_t>(y1 - y0 - 2 * i),
                     i == 0 || i == RING - 1 ? Ui::bg() : Ui::text());
    }
}

#if GUME_CARD_GAMES
/* The card in the launcher's header, which says whether one is in: where
 * renderStatic() draws it. The card page's ring, where there is no
 * Expansions tile to put it round. */
Rect sdMarkRect(Board::LayoutMode mode, int16_t w) {
    return LauncherLayout::signRect(mode, w, HeaderLayout::Card);
}
#endif
}   // namespace

bool SetupScreen::onPicture() const { return tourPage_ != TourPage::Apps; }

/* What this page points at, where the screen in the picture says it is. */
Rect SetupScreen::tourTarget(GameHost& host) const {
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());
    const Board::LayoutMode mode = host.board().layoutMode();
    switch (tourPage_) {
        case TourPage::Tiles: {
            const Rect rail = launcher_->railBox(host);
            /* The first game's, after the group games' where there is one. */
            return LauncherLayout::tileRect(GroupGames::tile() != nullptr ? 1 : 0, mode, w, h, rail.w);
        }
        case TourPage::Group:  return LauncherLayout::tileRect(0, mode, w, h, launcher_->railBox(host).w);
        case TourPage::Pages:  return launcher_->railBox(host);
        case TourPage::Name:   return launcher_->nameButton();
        case TourPage::Lock: {
            const Rect lock = LauncherLayout::lockRect(mode, w);
            if (!Board::hasSound()) return lock;
            const Rect speaker = LauncherLayout::speakerRect(mode, w);
            return Rect{lock.x, lock.y, static_cast<int16_t>(speaker.x + speaker.w - lock.x), lock.h};
        }
        case TourPage::Gear:   return LauncherLayout::gearRect(mode, w);
        case TourPage::Game:   return LauncherLayout::topBarHomeRect();
        case TourPage::Picker:
            return ProfileApp::playerRect(0, w, h, host.board().activeProfile() == 0,
                                          ProfileApp::lookOf(host, true));
        case TourPage::Edit:
            return ProfileApp::pencilRect(0, w, h, host.board().activeProfile() == 0,
                                          ProfileApp::lookOf(host, true));
        case TourPage::Games:  return ProfileApp::gameCheckRect(0, w);
#if GUME_CARD_GAMES
        case TourPage::Cards: {
            /* Expansions' tile, on the page it is on. The administrator,
             * who takes the tour, always has one; where a player had none,
             * the card in the header that says whether one is in. */
            const int slot = launcher_->slotOf(host, EXPANSIONS_ID);
            if (slot < 0) return sdMarkRect(mode, w);
            const uint8_t pageSize = host.launcherPageSize();
            return LauncherLayout::tileRect(static_cast<uint8_t>(slot % pageSize), mode, w, h,
                                            launcher_->railBox(host).w);
        }
#endif
        default:          return Rect{};
    }
}

/* The card: as tall as its words, clear of the ring above or below it, and
 * stopping short of something that runs down the side. */
Rect SetupScreen::tourCard(GameHost& host) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    if (!onPicture()) {
        return Rect{0, static_cast<int16_t>(h - BUTTON_H - 2 * PAD), w,
                    static_cast<int16_t>(BUTTON_H + 2 * PAD)};
    }
    const Rect t = tourTarget(host);
    int16_t cardW = static_cast<int16_t>(w - 2 * EDGE);
    const bool sideways = t.h > h / 2 && t.x > w / 2;
    if (sideways) cardW = static_cast<int16_t>(t.x - RING - 4 - EDGE);
    char lines[MAX_LINES][Ui::WRAP_LINE_MAX];
    const uint8_t n = TourCard::linesShown(
        Ui::wrapLines(tft, tr(pageWords(tourPage_, host.board())), static_cast<int16_t>(cardW - 2 * PAD),
                      Ui::Type::Text, lines, MAX_LINES));
    const int16_t cardH = TourCard::height(n, lineH());
    const int16_t headerH = LauncherLayout::headerHeight(host.board().layoutMode());
    /* The pager under the rail is part of what that page is about. */
    const int16_t y = sideways ? headerH
                               : TourCard::top(h, headerH, static_cast<int16_t>(t.y - RING),
                                               static_cast<int16_t>(t.y + t.h + RING), cardH);
    return Rect{EDGE, y, cardW, cardH};
}

Rect SetupScreen::tourButton(GameHost& host, uint8_t which) const {
    const Rect c = tourCard(host);
    const int16_t inner = static_cast<int16_t>(c.w - 2 * PAD);
    /* On the narrowest card, beside a rail of two columns on a 240px panel,
     * Back and Next give way to the longer words between them. */
    const int16_t side = inner >= 220 ? 70
                                      : min<int16_t>(56, static_cast<int16_t>((inner - 12 - MIDDLE_W) / 2));
    const int16_t y = static_cast<int16_t>(c.y + c.h - PAD - BUTTON_H);
    if (which == 0) return Rect{static_cast<int16_t>(c.x + PAD), y, side, BUTTON_H};
    if (which == 2) {
        return Rect{static_cast<int16_t>(c.x + c.w - PAD - side), y, side, BUTTON_H};
    }
    int16_t mid = static_cast<int16_t>(inner - 2 * side - 12);
    if (mid > 90) mid = 90;
    return Rect{static_cast<int16_t>(c.x + (c.w - mid) / 2), y, mid, BUTTON_H};
}

void SetupScreen::updateTour(GameHost& host, const TouchPoint& touch) {
    for (uint8_t which = 0; which < 3; ++which) {
        if (which == 0 && !hasBack(host.board())) continue;
        if (!tourButton(host, which).contains(touch.x, touch.y, 4)) continue;
        host.playSound(Sound::Tap);
        if (which == 0) {
            goBack(host);
        } else if (which == 1) {
            pressLeave(host);
        } else {
            goNext(host);
        }
        return;
    }
}

/* The card's words, or a notice in their place, down to its buttons. */
void SetupScreen::drawTourWords(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Rect c = tourCard(host);
    tft.fillRect(static_cast<int16_t>(c.x + PAD), static_cast<int16_t>(c.y + 3),
                 static_cast<int16_t>(c.w - 2 * PAD),
                 static_cast<int16_t>(c.h - 3 - PAD - BUTTON_H - 1), Ui::surface());
    if (const char* words = host.headerNotice()) {
        Ui::drawNoticeBox(tft, tourNotice_, words);
        return;
    }
    char lines[MAX_LINES][Ui::WRAP_LINE_MAX];
    const uint8_t n = TourCard::linesShown(
        Ui::wrapLines(tft, tr(pageWords(tourPage_, host.board())), static_cast<int16_t>(c.w - 2 * PAD),
                      Ui::Type::Text, lines, MAX_LINES));
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(TL_DATUM);
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], static_cast<int16_t>(c.x + PAD),
                       static_cast<int16_t>(c.y + PAD + i * lineH()), Ui::Type::Text);
    }
}

void SetupScreen::drawTour(GameHost& host) {
    Ui::Renderer& tft = host.display();
    Board& board = host.board();
    const int16_t w = static_cast<int16_t>(tft.width());
    Ui::clearOverlayStops();
    switch (tourPage_) {
        case TourPage::Game: {
            const AppDefinition& game = playableAppAt(0);
            Ui::drawTopBar(board, tr(game.title()));
            break;
        }
        case TourPage::Picker:
        case TourPage::Edit:
            profiles_->drawAsPicture(host, false, 0);
            break;
        case TourPage::Games: {
            /* A player's list, or the administrator's where there is nobody
             * else yet. */
            uint8_t who = board.adminProfileIndex();
            for (uint8_t i = 0; i < board.playerCount(); ++i) {
                if (!board.isAdminProfile(i)) {
                    who = i;
                    break;
                }
            }
            profiles_->drawAsPicture(host, true, who);
            break;
        }
        case TourPage::Apps:
            drawHeader(host);
            drawTourApps(host);
            break;
#if GUME_CARD_GAMES
        case TourPage::Cards: {
            /* The page Expansions is on, as the gear opens it. */
            const int slot = launcher_->slotOf(host, EXPANSIONS_ID);
            const uint8_t pageSize = host.launcherPageSize();
            launcher_->drawAsPicture(
                host, slot < 0 || pageSize == 0 ? 0 : static_cast<uint8_t>(slot / pageSize));
            break;
        }
#endif
        default:
            launcher_->drawAsPicture(host);
            break;
    }

    const Rect c = tourCard(host);
    if (onPicture()) {
        using TourCard::GROUND;
        drawRing(tft, tourTarget(host));
        if (tourPage_ == TourPage::Pages) {
            const int16_t h = static_cast<int16_t>(tft.height());
            drawRing(tft, LauncherLayout::pagerPrevRect(w, h));
            drawRing(tft, LauncherLayout::pagerNextRect(w, h));
        }
        tft.fillRect(static_cast<int16_t>(c.x - GROUND), static_cast<int16_t>(c.y - GROUND),
                     static_cast<int16_t>(c.w + 2 * GROUND), static_cast<int16_t>(c.h + 2 * GROUND),
                     Ui::bg());
        tft.fillRoundRect(c.x, c.y, c.w, c.h, 6, Ui::surface());
        tft.drawRoundRect(c.x, c.y, c.w, c.h, 6, Ui::accent());
        /* The rows of the card's words; a notice is no taller than two lines
         * need, in the middle of them. */
        const int16_t wordsH = static_cast<int16_t>(c.h - 2 * PAD - 4 - BUTTON_H);
        const int16_t noticeH = min<int16_t>(40, static_cast<int16_t>(wordsH + 4));
        tourNotice_ = Rect{static_cast<int16_t>(c.x + PAD),
                           static_cast<int16_t>(c.y + PAD + (wordsH - noticeH) / 2),
                           static_cast<int16_t>(c.w - 2 * PAD), noticeH};
        drawTourWords(host);
    }

    for (uint8_t which = 0; which < 3; ++which) {
        if (which == 0 && !hasBack(board)) continue;
        const Rect r = tourButton(host, which);
        const char* label = which == 0   ? tr("Back")
                            : which == 1 ? tr("End tour")
                                         : tr("Next");
        const uint16_t fill = which == 2 ? Ui::accent() : Ui::panel();
        Ui::drawButton(tft, r, label, fill, Ui::outline(), which == 2 ? Ui::onFill(fill) : Ui::text(),
                       false, Ui::Type::Text);
    }
    /* The page buttons turn the tour's pages, not the picture's. */
    Focus::notePager(tourButton(host, 0), false, hasBack(board));
    Focus::notePager(tourButton(host, 2), true, true);
    Ui::setOverlayStops(c);
}

/* The last page: the apps that are not games, each with its icon on a tile's
 * colour and the line its tile says, as the registry has them. The line goes
 * under the icon on a panel too narrow to have it beside. With more apps than
 * two columns have rows for -- a 240px panel on a console that takes cards --
 * there are three, each icon over its name and no line. The entry a card's
 * game is played in has no tile, so it is not shown. */
void SetupScreen::drawTourApps(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t top = 36;
    const int16_t room = static_cast<int16_t>(tourCard(host).y - top);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(tr("After the games in the launcher:"), EDGE, top, Ui::Type::Text);
    uint8_t cols = 2;
    const bool narrow = w < 280;
    uint8_t shown = 0;
    for (uint8_t i = 0; i < SYSTEM_APP_COUNT; ++i) {
        if (!neverATile(APP_REGISTRY[PLAYABLE_APP_COUNT + i])) ++shown;
    }
    int16_t pitch = static_cast<int16_t>((room - 20) / ((shown + cols - 1) / cols));
    const bool under = !narrow && pitch < APP_H + 2;
    if (under) {
        cols = 3;
        pitch = static_cast<int16_t>((room - 20) / ((shown + cols - 1) / cols));
    }
    if (pitch > APP_PITCH_MAX) pitch = APP_PITCH_MAX;
    const int16_t cw = static_cast<int16_t>((w - EDGE) / cols);
    uint8_t i = 0;
    for (uint8_t k = 0; k < SYSTEM_APP_COUNT; ++k) {
        const AppDefinition& app = APP_REGISTRY[PLAYABLE_APP_COUNT + k];
        if (neverATile(app)) continue;
        const int16_t x = static_cast<int16_t>(EDGE + (i % cols) * cw);
        const int16_t y = static_cast<int16_t>(top + 20 + (i / cols) * pitch);
        const Rect icon{x, y, APP_W, APP_H};
        const uint16_t fill = Ui::tileFill(static_cast<uint8_t>((under ? i + i / 3 : i) % 3));
        tft.fillRoundRect(icon.x, icon.y, icon.w, icon.h, 4, fill);
        drawLauncherIcon(tft, app.icon(), icon, fill, static_cast<int16_t>(x + APP_W / 2),
                         static_cast<int16_t>(y + APP_H / 2));
        const int16_t tx = static_cast<int16_t>(under ? x : x + APP_W + 6);
        const char* title = tr(app.title());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(title, tx, static_cast<int16_t>(under ? y + APP_H - 1 : narrow ? y + 9 : y + 1),
                       tft.textWidth(title, Ui::Type::Text) <= (under ? cw - 4 : cw - APP_W - 8) ? 2 : 1);
        ++i;
        /* The line, where the row has room for it. */
        if (under || (narrow && pitch < APP_H + 14)) continue;
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr(app.subtitle()), narrow ? x : tx,
                       static_cast<int16_t>(narrow ? y + APP_H + 4 : y + 20), Ui::Type::Caption);
    }
}
