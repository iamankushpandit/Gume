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
#include "engine/LauncherApp.h"
#include "games/ProfileApp.h"
#include "ui/FocusRecorder.h"
#include "ui/Lang.h"
#include "ui/LauncherIcons.h"
#include "ui/LauncherLayout.h"
#include "ui/Stops.h"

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
 * keeps clear of what the ring is round, and while it is up only what is on
 * it can be pressed: the picture is not a screen. */

namespace {
enum Page : uint8_t {
    PAGE_TILES,
    PAGE_PAGES,
    PAGE_NAME,
    PAGE_LOCK,
    PAGE_GEAR,
    PAGE_GAME,
    PAGE_PICKER,
    PAGE_EDIT,
    PAGE_GAMES,
    PAGE_APPS,
    PAGE_COUNT,
};

constexpr int16_t EDGE = 8;             // the card's, from the panel's
constexpr int16_t PAD = 8;              // inside the card
constexpr int16_t BUTTON_H = 24;
constexpr int16_t RING = 4;             // how far the ring reaches past its control
constexpr uint8_t MAX_LINES = 7;
constexpr int16_t APP_W = 38;           // an app's tile on the last page, round a whole icon
constexpr int16_t APP_H = 34;
constexpr int16_t APP_PITCH_MAX = 56;

/* From one line of the card to the next: taller in Hindi. */
int16_t lineH() { return max<int16_t>(18, static_cast<int16_t>(Lang::lineHeight(2) + 1)); }

const char* pageWords(uint8_t page) {
    switch (page) {
        case PAGE_TILES:
            return Lang::key("Every game has a tile. Press one to play it.");
        case PAGE_PAGES:
            return Lang::key("Prev and Next turn the page. A letter on the right goes straight to the games that begin with it.");
        case PAGE_NAME:
            return Lang::key("This is who is playing. Press the name to change player.");
        case PAGE_LOCK:
            return Board::hasSound()
                ? Lang::key("The padlock turns the screen off and locks it. The speaker beside it mutes the sound.")
                : Lang::key("The padlock turns the screen off and locks it.");
        case PAGE_GEAR:
            return Lang::key("The gear opens Settings. Only the administrator sees it.");
        case PAGE_GAME:
            return BOARD.hasBootButton()
                ? Lang::key("Home leaves a game, and the game waits for you to come back. The BOOT button does the same.")
                : Lang::key("Home leaves a game, and the game waits for you to come back.");
        case PAGE_PICKER:
            return Lang::key("The console starts by asking who is playing. The administrator's profile asks for the PIN.");
        case PAGE_EDIT:
            return Lang::key("Edit renames a player, removes one, and opens their list of games.");
        case PAGE_GAMES:
            return Lang::key("A player sees the games that are ticked here. Only the administrator can change the ticks.");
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
}   // namespace

uint8_t SetupScreen::tourPages() { return PAGE_COUNT; }
bool SetupScreen::onPicture() const { return tourPage_ != PAGE_APPS; }

/* What this page points at, where the screen in the picture says it is. */
Rect SetupScreen::tourTarget(GameHost& host) const {
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());
    const Board::LayoutMode mode = host.board().layoutMode();
    switch (tourPage_) {
        case PAGE_TILES: {
            const Rect rail = launcher_->railBox(host);
            return LauncherLayout::tileRect(0, mode, w, h, rail.w);
        }
        case PAGE_PAGES:  return launcher_->railBox(host);
        case PAGE_NAME:   return LauncherLayout::profileRect(mode, w);
        case PAGE_LOCK: {
            const Rect lock = LauncherLayout::lockRect(mode, w);
            if (!Board::hasSound()) return lock;
            const Rect speaker = LauncherLayout::speakerRect(mode, w);
            return Rect{lock.x, lock.y, static_cast<int16_t>(speaker.x + speaker.w - lock.x), lock.h};
        }
        case PAGE_GEAR:   return LauncherLayout::gearRect(mode, w);
        case PAGE_GAME:   return LauncherLayout::topBarHomeRect();
        case PAGE_PICKER: return ProfileApp::slotRect(0, w, h);
        case PAGE_EDIT:   return ProfileApp::menuRect(0, w, h);
        case PAGE_GAMES:  return ProfileApp::gameCheckRect(0, w);
        default:          return Rect{};
    }
}

/* The card: as tall as its words, on whichever half of the panel the ring is
 * not, and stopping short of something that runs down the side. */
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
    const uint8_t n = Ui::wrapLines(tft, tr(pageWords(tourPage_)),
                                    static_cast<int16_t>(cardW - 2 * PAD), 2, lines, MAX_LINES);
    const int16_t cardH = static_cast<int16_t>(PAD + n * lineH() + 4 + BUTTON_H + PAD);
    /* The pager under the rail is part of what that page is about. */
    const bool low = sideways || t.y + t.h / 2 > h / 2;
    const int16_t y = low ? LauncherLayout::headerHeight(host.board().layoutMode())
                          : static_cast<int16_t>(h - EDGE - cardH);
    return Rect{EDGE, y, cardW, cardH};
}

Rect SetupScreen::tourButton(GameHost& host, uint8_t which) const {
    const Rect c = tourCard(host);
    const int16_t inner = static_cast<int16_t>(c.w - 2 * PAD);
    const int16_t side = inner < 220 ? 56 : 70;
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
            pressMiddle(host);
        } else {
            goNext(host);
        }
        return;
    }
}

void SetupScreen::drawTour(GameHost& host) {
    Ui::Renderer& tft = host.display();
    Board& board = host.board();
    const int16_t w = static_cast<int16_t>(tft.width());
    Ui::clearOverlayStops();
    switch (tourPage_) {
        case PAGE_GAME: {
            const AppDefinition& game = playableAppAt(0);
            Ui::drawTopBar(board, tr(game.title()));
            break;
        }
        case PAGE_PICKER:
        case PAGE_EDIT:
            profiles_->drawAsPicture(host, false, 0);
            break;
        case PAGE_GAMES: {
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
        case PAGE_APPS:
            drawHeader(host);
            drawTourApps(host);
            break;
        default:
            launcher_->drawAsPicture(host);
            break;
    }

    const Rect c = tourCard(host);
    if (onPicture()) {
        Rect target = tourTarget(host);
        if (tourPage_ == PAGE_PICKER) {
            /* Inside the row: the line above it is closer than a ring is wide. */
            target = Rect{static_cast<int16_t>(target.x + RING), static_cast<int16_t>(target.y + RING),
                          static_cast<int16_t>(target.w - 2 * RING),
                          static_cast<int16_t>(target.h - 2 * RING)};
        }
        drawRing(tft, target);
        if (tourPage_ == PAGE_PAGES) {
            const int16_t h = static_cast<int16_t>(tft.height());
            drawRing(tft, LauncherLayout::pagerPrevRect(w, h));
            drawRing(tft, LauncherLayout::pagerNextRect(w, h));
        }
        tft.fillRect(static_cast<int16_t>(c.x - 3), static_cast<int16_t>(c.y - 3),
                     static_cast<int16_t>(c.w + 6), static_cast<int16_t>(c.h + 6), Ui::bg());
        tft.fillRoundRect(c.x, c.y, c.w, c.h, 6, Ui::surface());
        tft.drawRoundRect(c.x, c.y, c.w, c.h, 6, Ui::accent());
        char lines[MAX_LINES][Ui::WRAP_LINE_MAX];
        const uint8_t n = Ui::wrapLines(tft, tr(pageWords(tourPage_)),
                                        static_cast<int16_t>(c.w - 2 * PAD), 2, lines, MAX_LINES);
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.setTextDatum(TL_DATUM);
        for (uint8_t i = 0; i < n; ++i) {
            tft.drawString(lines[i], static_cast<int16_t>(c.x + PAD),
                           static_cast<int16_t>(c.y + PAD + i * lineH()), 2);
        }
    }

    for (uint8_t which = 0; which < 3; ++which) {
        if (which == 0 && !hasBack(board)) continue;
        const Rect r = tourButton(host, which);
        const char* label = which == 0   ? tr("Back")
                            : which == 1 ? tr("End tour")
                                         : tr("Next");
        const uint16_t fill = which == 2 ? Ui::accent() : Ui::panel();
        Ui::drawButton(tft, r, label, fill, Ui::outline(), which == 2 ? Ui::onFill(fill) : Ui::text(),
                       false, tft.textWidth(label, 2) <= r.w - 12 ? 2 : 1);
    }
    /* The page buttons turn the tour's pages, not the picture's. */
    Focus::notePager(tourButton(host, 0), false, hasBack(board));
    Focus::notePager(tourButton(host, 2), true, true);
    Ui::setOverlayStops(c);
}

/* The last page: the apps that are not games, each with its icon on a tile's
 * colour and the line its tile says, as the registry has them. The line goes
 * under the icon on a panel too narrow to have it beside. */
void SetupScreen::drawTourApps(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t top = 36;
    const int16_t room = static_cast<int16_t>(tourCard(host).y - top);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(tr("After the games in the launcher:"), EDGE, top, 2);
    constexpr uint8_t COLS = 2;
    const bool narrow = w < 280;
    const uint8_t rows = static_cast<uint8_t>((SYSTEM_APP_COUNT + COLS - 1) / COLS);
    int16_t pitch = static_cast<int16_t>((room - 20) / rows);
    if (pitch > APP_PITCH_MAX) pitch = APP_PITCH_MAX;
    const int16_t cw = static_cast<int16_t>((w - EDGE) / COLS);
    for (uint8_t i = 0; i < SYSTEM_APP_COUNT; ++i) {
        const AppDefinition& app = APP_REGISTRY[PLAYABLE_APP_COUNT + i];
        const int16_t x = static_cast<int16_t>(EDGE + (i % COLS) * cw);
        const int16_t y = static_cast<int16_t>(top + 20 + (i / COLS) * pitch);
        const Rect icon{x, y, APP_W, APP_H};
        const uint16_t fill = Ui::tileFill(static_cast<uint8_t>(i % 3));
        tft.fillRoundRect(icon.x, icon.y, icon.w, icon.h, 4, fill);
        drawLauncherIcon(tft, app.icon(), icon, fill, static_cast<int16_t>(x + APP_W / 2),
                         static_cast<int16_t>(y + APP_H / 2));
        const int16_t tx = static_cast<int16_t>(x + APP_W + 6);
        const char* title = tr(app.title());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(title, tx, static_cast<int16_t>(narrow ? y + 9 : y + 1),
                       tft.textWidth(title, 2) <= cw - APP_W - 8 ? 2 : 1);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr(app.subtitle()), narrow ? x : tx,
                       static_cast<int16_t>(narrow ? y + APP_H + 4 : y + 20), 1);
    }
}
