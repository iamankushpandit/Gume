// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AboutApp.h"
#include "AppVersion.h"
#include "FirmwareVersion.h"
#include "BuildStamp.h"
#include "UpdateChannel.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "hal/BleBeacon.h"
#include "hal/HearNearby.h"
#include "hal/PhoneLink.h"
#include "hal/SecretStore.h"
#include "AboutPages.h"
#include "ui/Lang.h"
#if GUME_CARD_GAMES
#include "hal/SleepPower.h"
#include "wasm/WasmShelf.h"
#endif

using Lang::tr;

namespace {
/* The game list is paged straight out of the playable app registry. An earlier version kept
 * its own hand-written list and had quietly fallen six games behind, so nothing
 * here names a game directly.
 *
 * The radio page follows the same principle for the same reason: it reports
 * what the radios are actually doing rather than repeating a claim someone
 * typed once. A privacy statement that has drifted from the hardware is worse
 * than no statement at all, because it is believed. */
constexpr uint8_t GAMES_PER_PAGE = 7;
/* A row of the list of games: the name in Text, its sentence beside it. */
constexpr int16_t GAME_ROW_TOP = 48;
constexpr int16_t GAME_ROW_PITCH = 21;
constexpr int16_t GAME_LINE_GAP = 2;    // between a sentence's two lines, and below them
static_assert(Ui::Type::height(Ui::Type::Caption) * 2 + GAME_LINE_GAP * 2 <= GAME_ROW_PITCH,
              "two lines of Caption must fit a row of the list of games");
constexpr uint8_t GAME_PAGES =
    (playableAppCount() + GAMES_PER_PAGE - 1) / GAMES_PER_PAGE;
constexpr uint8_t PAGE_INTRO = 0;
constexpr uint8_t PAGE_FIRST_GAME = 1;
/* The controls page exists only where there is a control to describe. A board
 * whose profile wires no BOOT key does not get a page explaining a key it does
 * not have -- the same derive-do-not-restate rule as the game list, applied to
 * hardware: ask the profile rather than typing in what this board has. */
constexpr uint8_t CONTROLS_PAGES = BOARD.hasBootButton() ? 1 : 0;
constexpr uint8_t PAGE_CONTROLS = PAGE_FIRST_GAME + GAME_PAGES;
/* The modules page likewise exists only on a board that takes plug-in
 * modules, and what it lists is the module table, read at render time. */
constexpr uint8_t MODULE_PAGES = GUME_HAS_ATTAKY_MODULES ? 1 : 0;
constexpr uint8_t PAGE_MODULES = PAGE_CONTROLS + CONTROLS_PAGES;
/* And a page about games from a card, only in a build that runs them: they
 * are somebody else's programs, so what one can reach is said here, where
 * the owner is holding the console, and the count is read from the shelf. */
#if GUME_CARD_GAMES
constexpr uint8_t CARD_PAGES = 1;
#else
constexpr uint8_t CARD_PAGES = 0;
#endif
/* Not every console such a build runs on takes a card (the Meta Portal+ does
 * not), so the page is stepped over there, as the phones page is. */
constexpr uint8_t PAGE_CARDS = PAGE_MODULES + MODULE_PAGES;
constexpr uint8_t PAGE_RADIOS = PAGE_CARDS + CARD_PAGES;
/* What the console's Wi-Fi does for phones in the room, on a console that
 * serves them a page (hal/PhoneLink.h). It is not a fact of the build -- one
 * Linux program runs on a television and on a desktop -- so the page keeps
 * its number everywhere and is stepped over where phones are not offered
 * (AboutPages.h). Right after the radios, because it is the radios' Wi-Fi. */
constexpr uint8_t PAGE_PHONES = PAGE_RADIOS + 1;
/* What the radio page's Wi-Fi lines asked, kept: the traffic log. Right
 * after them, because it is the same subject -- what goes out -- seen from the
 * other end. */
constexpr uint8_t PAGE_TRAFFIC = PAGE_PHONES + 1;
/* And then what the radio LEAVES BEHIND, which is the question the radio page
 * raises and does not answer: the network password is kept on the device. It
 * is two pages because it is two things -- what is true, and what the owner is
 * accepting by using it -- and because eight font-1 lines is what a page
 * holds. */
constexpr uint8_t PAGE_PASSWORD = PAGE_TRAFFIC + 1;
constexpr uint8_t PAGE_WARRANTY = PAGE_PASSWORD + 1;
constexpr uint8_t PAGE_CREDITS = PAGE_WARRANTY + 1;
/* The build stamp gets a page of its own rather than a line on the intro.
 * The intro page already runs to y=190 and the panel bottom is y=196 in
 * landscape, so there is no room there -- and this is the page somebody is
 * sent to when a bug report needs to say which firmware is on the board,
 * which is easier to describe as "the last page of About" than as a line
 * part-way down the first one. */
constexpr uint8_t PAGE_BUILD = PAGE_CREDITS + 1;
/* And then, right after "which firmware is this", the other half of the same
 * question: is there a newer one. They are deliberately adjacent -- somebody
 * reading a version number is usually asking one of the two. */
constexpr uint8_t PAGE_UPDATES = PAGE_BUILD + 1;
constexpr uint8_t PAGE_COUNT = PAGE_UPDATES + 1;

constexpr int16_t PANEL_TOP = 38;
constexpr int16_t FOOTER_H = 44;
static_assert(PAGE_COUNT <= 32, "AboutApp::MAX_PAGES holds every page");

/* Where a page's title stands, on every screen of it, and the most screens
 * one page may take: no page has ever needed a third. */
constexpr int16_t HEADING_Y = 48;
constexpr uint8_t MAX_SCREENS = 8;

/* The steps between the lines of one paragraph, at least: Lang::lineHeight()
 * takes over where a language's letters stand taller than this. */
constexpr int16_t CAPTION_STEP = 14;
constexpr int16_t TEXT_STEP = 20;

/* Rows between one block and the next, in the cells' terms -- from the foot
 * of one line's cell to the top of the next one's. The Placer adds what a
 * tall language's letters need on top of these. */
constexpr int16_t LINE_GAP = 6;    // the next line of the same thought
constexpr int16_t PARA_GAP = 10;   // a new paragraph
constexpr int16_t BREAK_GAP = 14;  // a new part of the page

int16_t stepOf(uint8_t font) {
    const int16_t least = static_cast<int16_t>(Lang::lineHeight(font) + 1);
    const int16_t step = font == Ui::Type::Caption ? CAPTION_STEP : TEXT_STEP;
    return step > least ? step : least;
}

/* The rows a paragraph of `lines` lines covers, from its first cell's top to
 * its last cell's foot. */
int16_t cellsOf(uint8_t lines, uint8_t font) {
    if (lines == 0) lines = 1;
    return static_cast<int16_t>((lines - 1) * stepOf(font) + Ui::Type::height(font));
}

/* What this console has that a page is about. */
AboutPages::Console thisConsole() {
#if GUME_CARD_GAMES
    return AboutPages::Console{PhoneLink::offered(), WasmFiles::takesCards()};
#else
    return AboutPages::Console{PhoneLink::offered(), false};
#endif
}

AboutPages::About subjectOf(uint8_t page) {
    if (page == PAGE_PHONES) return AboutPages::About::Phones;
    if (CARD_PAGES != 0 && page == PAGE_CARDS) return AboutPages::About::Cards;
    return AboutPages::About::Anything;
}
}

const char* AboutApp::title() const {
    return "About";
}

void AboutApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_DEVICE_STATUS, "open about");
    page_ = 0;
    screen_ = 0;
    markFullDirty();
}

/* About is a system app, so it lays out against the live screen size rather
 * than SCREEN_WIDTH/SCREEN_HEIGHT and works in either orientation. */
Rect AboutApp::panelRect(int16_t w, int16_t h) const {
    return Rect{10, PANEL_TOP, static_cast<int16_t>(w - 20),
                static_cast<int16_t>(h - PANEL_TOP - FOOTER_H)};
}

Rect AboutApp::prevRect(int16_t w, int16_t h) const {
    (void)w;
    return Rect{12, static_cast<int16_t>(h - 34), 92, 28};
}

Rect AboutApp::nextRect(int16_t w, int16_t h) const {
    return Rect{static_cast<int16_t>(w - 104), static_cast<int16_t>(h - 34), 92, 28};
}

AboutApp::Flow::Flow(Ui::Renderer& t, bool d, uint8_t first, int16_t bottom)
    : tft(t),
      draw(d),
      placer(first, static_cast<int16_t>(HEADING_Y + Ui::Type::height(Ui::Type::Text)),
             Lang::below(Ui::Type::Text), bottom),
      width(static_cast<int16_t>(t.width() - 2 * TEXT_X)) {}

int16_t AboutApp::Flow::widthAt(int16_t gap, uint8_t font) const {
    const int16_t at = placer.peek(gap, Lang::above(font));
    return at - Lang::above(font) < narrowUntil ? narrowWidth : width;
}

void AboutApp::Flow::heading(const char* text) {
    if (!draw) return;
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.drawString(Ui::fitted(tft, text, width, Ui::Type::Text), TEXT_X, HEADING_Y, Ui::Type::Text);
}

void AboutApp::Flow::para(const char* text, uint16_t colour, int16_t gap, uint8_t font) {
    const int16_t w = widthAt(gap, font);
    const int16_t y = block(gap, font, cellsOf(Ui::countLines(tft, text, w, font), font));
    if (y == AboutPages::Placer::NOWHERE) return;
    tft.setTextColor(Ui::readOn(colour, Ui::surface()), Ui::surface());
    Ui::drawLines(tft, text, TEXT_X, y, w, stepOf(font), font);
}

void AboutApp::Flow::value(const char* text, uint16_t colour, int16_t gap, uint8_t font) {
    const int16_t w = widthAt(gap, font);
    const int16_t y = block(gap, font, Ui::Type::height(font));
    if (y == AboutPages::Placer::NOWHERE) return;
    tft.setTextColor(Ui::readOn(colour, Ui::surface()), Ui::surface());
    tft.drawString(Ui::fitted(tft, text, w, font), TEXT_X, y, font);
}

void AboutApp::Flow::label(const char* text, uint16_t colour, int16_t gap, uint8_t font,
                           int16_t nextGap, uint8_t nextFont) {
    const int16_t w = widthAt(gap, font);
    const int16_t clear = static_cast<int16_t>(Lang::below(font) + Lang::above(nextFont));
    const int16_t withNext = static_cast<int16_t>((nextGap > clear ? nextGap : clear) +
                                                  Ui::Type::height(nextFont) + Lang::below(nextFont));
    const int16_t y = placer.place(gap, Lang::above(font),
                                   cellsOf(Ui::countLines(tft, text, w, font), font),
                                   Lang::below(font), withNext);
    if (!draw || y == AboutPages::Placer::NOWHERE) return;
    tft.setTextColor(Ui::readOn(colour, Ui::surface()), Ui::surface());
    Ui::drawLines(tft, text, TEXT_X, y, w, stepOf(font), font);
}

int16_t AboutApp::Flow::block(int16_t gap, uint8_t font, int16_t cells) {
    const int16_t y = placer.place(gap, Lang::above(font), cells, Lang::below(font));
    return draw ? y : AboutPages::Placer::NOWHERE;
}

void AboutApp::update(GameHost& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    const int16_t w = host.display().width();
    const int16_t h = host.display().height();
    /* From the screens as they were last drawn: what the reader is looking at. */
    const AboutPages::Spot at{page_, screen_};
    const AboutPages::Spot back = AboutPages::prev(at, screens_);
    const AboutPages::Spot on = AboutPages::next(at, screens_, PAGE_COUNT);
    if (prevRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && !AboutPages::same(back, at)) {
        page_ = back.page;
        screen_ = back.screen;
        markFullDirty();
        return;
    }
    if (nextRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && !AboutPages::same(on, at)) {
        page_ = on.page;
        screen_ = on.screen;
        markFullDirty();
        return;
    }
    /* New code: the administrator's, asked again here rather than trusted
     * from the frame that drew the button. */
    Board& board = host.board();
    if (page_ == PAGE_PHONES && newCodeRect_.w > 0 && newCodeRect_.contains(touch.x, touch.y, TOUCH_HIT_SLOP) &&
        board.isAdminProfile(board.activeProfile())) {
        PhoneLink::newPairingCode();
        board.beepOk();
        markFullDirty();
    }
}

/* The product name and the copyright are two separate facts here, and the
 * intro page is the one screen an owner reads to learn either. Braino! is the
 * console; GoodTime Micro Company still owns it. Both come from AppVersion.h --
 * this page must not be where either gets re-typed. */
void AboutApp::renderIntro(Flow& f, Board& board) {
    Ui::Renderer& tft = f.tft;
    /* The brain sits in the corner the text does not reach, beside the first
     * rows rather than above or below them: it costs the page no rows, which
     * is what it has none of. A line that would run under it is wrapped
     * short of it instead (Flow::narrowUntil). */
    const int16_t iconLeft = static_cast<int16_t>(tft.width() - 20 - Ui::logoWidth(Ui::Logo::IconBig));
    f.narrowUntil = static_cast<int16_t>(52 + Ui::logoHeight(Ui::Logo::IconBig));
    f.narrowWidth = static_cast<int16_t>(iconLeft - 6 - TEXT_X);
    if (f.draw) {
        /* The mark itself. This page is the one place an owner reads to learn
         * what the console is called, so it shows them the thing on the case
         * rather than the name set in the UI font. THE SMALL WORDMARK: it
         * stands where a page's heading does, as tall as font 2's cell, and
         * the lines below are laid from that. */
        Ui::drawLogo(tft,
                     static_cast<int16_t>(TEXT_X + Ui::logoCentre(Ui::Logo::WordSmall)),
                     static_cast<int16_t>(HEADING_Y + Ui::logoHeight(Ui::Logo::WordSmall) / 2),
                     Ui::text(), Ui::Logo::WordSmall);
        Ui::drawLogo(tft, static_cast<int16_t>(iconLeft + Ui::logoWidth(Ui::Logo::IconBig) / 2),
                     static_cast<int16_t>(52 + Ui::logoHeight(Ui::Logo::IconBig) / 2),
                     Ui::muted(), Ui::Logo::IconBig);
    }
    char line[96];
    /* The holder and the year in one line: a board with a long name wraps
     * the line under it, and this is the row that pays for it. */
    snprintf(line, sizeof(line), "%s, 2026", BRAINO_COPYRIGHT);
    f.para(line, Ui::muted(), LINE_GAP, Ui::Type::Caption);
    snprintf(line, sizeof(line), tr("Educational games for %s."), BOARD_NAME);
    f.para(line, Ui::muted(), LINE_GAP, Ui::Type::Caption);
    /* The whole version, device part included: a dropped "Version " is
     * better than a version cut short, which is what fitted() would do to
     * a snapshot in portrait. */
    snprintf(line, sizeof(line), tr("Version %s"), FIRMWARE_VERSION);
    f.value(tft.textWidth(line, Ui::Type::Text) <= f.widthAt(PARA_GAP, Ui::Type::Text) ? line : FIRMWARE_VERSION,
            Ui::text(), PARA_GAP, Ui::Type::Text);
    /* How many of the games play HERE, and of how many. One program serves
     * consoles that differ in what they can do, and the ESP32 images leave some
     * games out, so the home screen can hold more tiles than this console
     * plays; a bare "48 games built in" left the other five unexplained.
     * Both numbers are the registry's. Where all of them play, nothing is
     * dimmed and nothing is said about it. */
    const unsigned here = playableHereCount();
    const unsigned all = playableAppCount();
    if (here < all) {
        snprintf(line, sizeof(line), tr("%u of %u games play on this console."), here, all);
        f.para(line, Ui::text(), 8, Ui::Type::Text);
        f.para(board.unplayableShown() ? tr("Dimmed on the home screen: press one to see why.")
                                       : tr("The others are hidden from the home screen."),
               Ui::muted(), 0, Ui::Type::Caption);
    } else {
        snprintf(line, sizeof(line), tr("%u games built in"), here);
        f.para(line, Ui::text(), 8, Ui::Type::Text);
    }
    f.para(tr("195 flags and 50 US states, stored."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    /* PLAYING ACROSS CONSOLES IS CALLED EXPERIMENTAL, ON THE DEVICE.
     *
     * It is the one thing shipped here that has not been exercised end to end
     * on two boards since the defects in it were fixed -- the changelog has
     * carried that check over three releases now. Saying so where the owner
     * reads it is the honest way to ship it: a feature that sometimes does not
     * connect is a disappointment when it was promised and a curiosity when it
     * was labelled.
     *
     * Two consoles is the claim being qualified, not the radio. The beacon,
     * the Nearby list and a poke are all mature; it is invitations, turns and
     * acks between two devices that are new enough to say this about. Take the
     * line out when that check has actually been run, and not before. */
    f.para(tr("Two-console play: experimental."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("Up to 5 players, plus a Guest."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
}

/* A game's sentence beside its name: one line of Caption, level with the
 * middle of the name, where it fits; otherwise two, broken between words, in
 * the same row (issue 199: on a 320 panel the column holds about 31 letters,
 * and "Timed runs, or Practice with n." was what was left of a sentence).
 * Two lines are drawn only where two of this language's lines fit the row:
 * Hindi's stand taller than their cell, and there a sentence keeps to one
 * line and its translation is made to fit it. What is still too long is
 * fitted with its mark, which about_fit_test.py fails. No page more and no
 * smaller letters: the rows stay where they are. */
void AboutApp::drawGameSentence(Ui::Renderer& tft, const char* text, int16_t x, int16_t y,
                                int16_t maxW) {
    const int16_t capH = Lang::lineHeight(Ui::Type::Caption);
    const int16_t step = static_cast<int16_t>(capH + GAME_LINE_GAP);
    const bool twoFit = capH + step <= GAME_ROW_PITCH - GAME_LINE_GAP;
    char lines[2][Ui::WRAP_LINE_MAX];
    const uint8_t need = Ui::wrapLines(tft, text, maxW, Ui::Type::Caption, lines, 2);
    if (need <= 1 || !twoFit) {
        tft.drawString(Ui::fitted(tft, text, maxW, Ui::Type::Caption), x,
                       static_cast<int16_t>(y + 4), Ui::Type::Caption);
        return;
    }
    /* The rows' top is the name's: two lines of Caption start there. */
    tft.drawString(lines[0], x, y, Ui::Type::Caption);
    if (need == 2) {
        tft.drawString(lines[1], x, static_cast<int16_t>(y + step), Ui::Type::Caption);
        return;
    }
    /* Three lines' worth: the rest after the first line, fitted, so the cut
     * is seen (and failed) rather than a word quietly dropped. */
    const char* rest = text + strlen(lines[0]);
    while (*rest == ' ' || *rest == '\n' || *rest == '\t') ++rest;
    tft.drawString(Ui::fitted(tft, rest, maxW, Ui::Type::Caption), x,
                   static_cast<int16_t>(y + step), Ui::Type::Caption);
}

void AboutApp::renderGames(Ui::Renderer& tft, int16_t w) {
    /* The pages are sized for every game in the firmware; a console that
     * leaves some out (playableHereCount()) spreads the rest over the same
     * pages rather than ending on an empty one. */
    const uint8_t here = playableHereCount();
    const uint8_t perPage = static_cast<uint8_t>((here + GAME_PAGES - 1) / GAME_PAGES);
    const uint8_t start = static_cast<uint8_t>((page_ - PAGE_FIRST_GAME) * perPage);
    /* Blurbs start at a fraction of the width, not a fixed 118px, so the column
     * does not run off the edge of a 240px portrait screen. */
    int16_t blurbX = max<int16_t>(100, static_cast<int16_t>((w * 37) / 100));
    /* And a page with a longer name on it starts them further along, so that
     * no game's name is cut: 14 before the name, 4 to its version and 6 after. */
    for (uint8_t i = 0; i < perPage && start + i < here; ++i) {
        const AppDefinition& app = playableHereAt(static_cast<uint8_t>(start + i));
        char version[12] = "";
        if (app.version() != 0) {
            snprintf(version, sizeof(version), tr("v%u"), static_cast<unsigned>(app.version()));
        }
        const int16_t vw = static_cast<int16_t>(tft.textWidth(version, Ui::Type::Caption));
        const int16_t end = static_cast<int16_t>(20 + tft.textWidth(tr(app.title()), Ui::Type::Text) +
                                                 (vw > 0 ? vw + 4 : 0));
        blurbX = min<int16_t>(max(blurbX, end), static_cast<int16_t>(w / 2));
    }
    const int16_t blurbMaxW = static_cast<int16_t>(w - blurbX - 16);

    for (uint8_t i = 0; i < perPage; ++i) {
        const uint8_t idx = static_cast<uint8_t>(start + i);
        if (idx >= here) break;
        const int16_t y = static_cast<int16_t>(GAME_ROW_TOP + i * GAME_ROW_PITCH);
        const AppDefinition& app = playableHereAt(idx);

        /* The game's own version straight after its name, small and muted,
         * from its listing (issue 191): "Odd One v2". The name is fitted to
         * the column less the version, so the two never reach the blurb. */
        char version[12] = "";
        if (app.version() != 0) {
            snprintf(version, sizeof(version), tr("v%u"), static_cast<unsigned>(app.version()));
        }
        const int16_t vw = static_cast<int16_t>(tft.textWidth(version, Ui::Type::Caption));
        const int16_t nameW = static_cast<int16_t>(blurbX - 20 - (vw > 0 ? vw + 4 : 0));
        char name[48];
        Ui::fitInto(tft, tr(app.title()), name, sizeof(name), nameW, Ui::Type::Text);
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.drawString(name, 14, y, Ui::Type::Text);
        if (vw > 0) {
            tft.setTextColor(Ui::muted(), Ui::surface());
            tft.drawString(version, static_cast<int16_t>(14 + tft.textWidth(name, Ui::Type::Text) + 4),
                           static_cast<int16_t>(y + 4), Ui::Type::Caption);
        }
        tft.setTextColor(Ui::muted(), Ui::surface());
        drawGameSentence(tft, tr(app.blurb()), blurbX, y, blurbMaxW);
    }
}

/* GAMES FROM A CARD. The count is the shelf's; the rest is what the host
 * API in src/wasm/ gives a game and does not, and who finds a card's new
 * games (wasm/CardGrant.h, mayRead()), and must be re-read whenever either
 * changes. While anybody but the administrator plays, only the games given
 * to players are counted, and none may mean only that the card is out. The administrator is also told how many wait to
 * be given: new ones, and any whose file changed since it was given. */
#if GUME_CARD_GAMES
void AboutApp::renderCards(Flow& f, Board& board) {
    f.heading(tr("Games from a card"));
    f.para(tr("Somebody else's program, run shut in.\nOnly the administrator finds new ones."),
           Ui::muted(), PARA_GAP, Ui::Type::Caption);

    const unsigned onCard = WasmShelf::onCardCount();
    const bool admin = board.isAdminProfile(board.activeProfile());
    /* Waiting: on the card, and given to nobody -- new, or a file that
     * changed since it was given, which is new again (CardGrant::Approvals).
     * Read from the shelf, like the count. The shelf can hold one while
     * somebody else plays, too: a changed file is found by reading it. */
    unsigned waiting = 0, given = 0, notSigned = 0;
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        const AppDefinition& app = WasmShelf::at(i);
        if (!WasmShelf::onCard(app)) continue;
        if (WasmShelf::markOf(app) != CardSign::Mark::Braino) ++notSigned;
        if (!WasmShelf::waiting(app)) ++given;
        else if (app.playableHere()) ++waiting;
    }
    char now[96];
    if ((admin ? onCard : given) == 0) {
        snprintf(now, sizeof(now), "%s", admin ? tr("Now: none from a card") : tr("Now: none here to play"));
    } else if (admin) {
        if (notSigned > 0) {       // theirs to answer for, so they are told (CardSign.h)
            snprintf(now, sizeof(now), tr("Now: %u from a card, %u waiting, %u not signed"), onCard, waiting, notSigned);
        } else if (waiting > 0) {
            snprintf(now, sizeof(now), tr("Now: %u from a card, %u waiting"), onCard, waiting);
        } else {
            snprintf(now, sizeof(now), onCard == 1 ? tr("Now: %u game from a card")
                                                   : tr("Now: %u games from a card"), onCard);
        }
    } else {
        snprintf(now, sizeof(now), given == 1 ? tr("Now: %u game given to players")
                                              : tr("Now: %u games given to players"), given);
    }
    f.para(now, Ui::text(), PARA_GAP, Ui::Type::Caption);

    /* Where a game from a card keeps Wi-Fi away while it is
     * open (SleepPower::stationRestsForCardGames(): the ESP32 boards), the
     * paragraph about what it cannot reach says that too; the clock and the
     * update check wait for the game to close, which README's "Games from a
     * card" says in full. In the same two lines, not a line of its own. */
    f.para(SleepPower::stationRestsForCardGames()
               ? tr("It cannot reach the internet, the settings\nor a player's name; Wi-Fi is off while it runs.")
               : tr("It cannot reach the internet,\nthe settings or a player's name."),
           Ui::muted(), PARA_GAP, Ui::Type::Caption);
    f.para(tr("Its card keeps its scores, and the ID of a\nconsole it plays. With Nearby, it sends moves."),
           Ui::muted(), PARA_GAP, Ui::Type::Caption);
}
#endif

/* Everything on this page is read from the running system. Nothing here is a
 * claim that can quietly stop being true. */
void AboutApp::renderRadios(Flow& f, Board& board) {
    f.heading(tr("What the radios do"));

    const bool wifiCreds = board.hasWifiCredentials();
    /* Everything that uses the Wi-Fi, in one line (AboutPages::wifiLine()):
     * "clock only" was said here while the update check went out daily. Where
     * phones are served a page (hal/PhoneLink.h), the next page of About says
     * what that page is. */
    const bool clockSync = board.ntpEnabled();
    const unsigned hours = board.ntpResyncHours();
    char syncLine[112];
    switch (AboutPages::wifiLine(clockSync, PhoneLink::offered(), board.updateCheckEnabled())) {
        case AboutPages::WifiLine::Off:
            snprintf(syncLine, sizeof(syncLine), "%s", tr("Wi-Fi: clock sync is off."));
            break;
        case AboutPages::WifiLine::OffPhones:
            snprintf(syncLine, sizeof(syncLine), "%s", tr("Wi-Fi: phones; clock sync is off."));
            break;
        case AboutPages::WifiLine::Clock:
            snprintf(syncLine, sizeof(syncLine), tr("Wi-Fi: clock only; sync every %uh."), hours);
            break;
        case AboutPages::WifiLine::ClockPhones:
            snprintf(syncLine, sizeof(syncLine), tr("Wi-Fi: clock every %uh, and phones."), hours);
            break;
        case AboutPages::WifiLine::ClockUpdates:
            snprintf(syncLine, sizeof(syncLine), tr("Wi-Fi: clock every %uh, daily update check."), hours);
            break;
        case AboutPages::WifiLine::ClockPhonesUpdates:
            snprintf(syncLine, sizeof(syncLine), tr("Wi-Fi: clock every %uh, phones, update check."), hours);
            break;
    }
    f.para(syncLine, Ui::muted(), PARA_GAP, Ui::Type::Caption);
    switch (AboutPages::zoneLine(clockSync, board.tzZoneChosen())) {
        case AboutPages::ZoneLine::None:
            break;
        case AboutPages::ZoneLine::NoLookup:
            f.para(tr("No time-zone web lookup."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
            break;
        case AboutPages::ZoneLine::EachStart:
            f.para(tr("Time-zone lookup at each start until picked."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
            break;
    }
    f.para(wifiCreds ? (board.isWifiConnected() ? tr("Now: connected") : tr("Now: set up, not connected"))
                     : tr("Now: no network set up"),
           wifiCreds ? Ui::text() : Ui::muted(), 8, Ui::Type::Caption);

    const BleBeacon::Advertisement& cfg = BleBeacon::configured();
    const bool onAir = BleBeacon::active();
    f.para(tr("Bluetooth beacon"), Ui::text(), BREAK_GAP, Ui::Type::Text);
    snprintf(syncLine, sizeof(syncLine), tr("Now: broadcasting %s"), cfg.deviceName);
    f.para(onAir ? syncLine : tr("Now: off, broadcasting nothing"), onAir ? Ui::warning() : Ui::success(), 8,
           Ui::Type::Caption);

    /* Nearby play adds two fields to that beacon, so this page reads the
     * beacon's own flag rather than restating a list that was written before
     * the feature existed. A privacy claim that has drifted from the hardware
     * is worse than no claim, because it is believed. */
    f.para(cfg.sharesActivity ? tr("Nearby on: game + best score.") : tr("Nearby off: no game, no score."),
           cfg.sharesActivity ? Ui::warning() : Ui::muted(), 8, Ui::Type::Caption);
    if (cfg.sharesActivity) {
        f.para(board.nearbyNewsShown()
                   ? tr("What others play: told every 15 minutes at most.")
                   : tr("What others play and score is not told here."),
               Ui::muted(), LINE_GAP, Ui::Type::Caption);
    }
    f.para(cfg.sharesActivity ? tr("No name, no profile, no location.") : tr("Never sent: names, scores, progress."),
           Ui::muted(), LINE_GAP, Ui::Type::Caption);
    const char* wants = HearNearby::words(HearNearby::Words::About);
    if (wants[0] != '\0') f.para(tr(wants), Ui::muted(), LINE_GAP, Ui::Type::Caption);
}

/* PHONES IN THE ROOM, on a console that serves them (hal/PhoneLink.h). The
 * owner decided this is not a fifth outbound flow -- the console answers
 * phones on its own network and asks nothing itself -- and that About says
 * so where the radios are described. Whether the page is up and how many
 * phones have it open are read from PhoneLink; the rest is what the page
 * does and keeps (host/src/HostPhones*.cpp, PRIVACY.md), and must be re-read
 * when that changes -- a way of pairing a phone is a line here as well. The
 * network the console makes for them when it has none (HotspotPolicy.h) is
 * said in the Now line, read from PhoneLink::ownNetwork().
 *
 * The code a phone types before its remote is taken is shown here as well as
 * on the join card, and the administrator gets New code beside it, which puts
 * every phone's remote out until it types the new one. */
void AboutApp::renderPhones(Flow& f, bool admin) {
    Ui::Renderer& tft = f.tft;
    f.heading(tr("Phones in the room"));
    f.para(tr("Phones on the same Wi-Fi can be its\nremote, and play group games."), Ui::muted(), 4,
           Ui::Type::Caption);

    const unsigned joined = PhoneLink::phonesJoined();
    char now[64];
    if (!PhoneLink::serving()) {
        snprintf(now, sizeof(now), "%s", tr("Now: the page is not up"));
    } else if (PhoneLink::ownNetwork()) {
        /* Its own Wi-Fi, which reaches nothing else: the line below still
         * holds word for word. */
        if (joined == 0) {
            snprintf(now, sizeof(now), "%s", tr("Now: on its own Wi-Fi, no phones"));
        } else {
            snprintf(now, sizeof(now), joined == 1 ? tr("Now: on its own Wi-Fi, %u phone")
                                                   : tr("Now: on its own Wi-Fi, %u phones"), joined);
        }
    } else if (joined == 0) {
        snprintf(now, sizeof(now), "%s", tr("Now: the page is up, no phones"));
    } else {
        snprintf(now, sizeof(now), joined == 1 ? tr("Now: the page is up, %u phone")
                                               : tr("Now: the page is up, %u phones"), joined);
    }
    f.para(now, Ui::text(), PARA_GAP, Ui::Type::Caption);

    /* The code, and New code for the administrator: one row, as tall as the
     * button or as the code's lines, whichever is more. The button is as wide
     * as its label in this language, measured off the right edge, and the
     * code wraps in what is left -- in Text always: a line made smaller to
     * fit beside a button is the clutter the type scale is there to stop. */
    char code[8];
    char codeLine[48];
    if (!PhoneLink::pairingCode(code, sizeof(code))) {
        snprintf(code, sizeof(code), "%s", "-");
    }
    snprintf(codeLine, sizeof(codeLine), tr("Remote code: %s"), code);
    const char* label = tr("New code");
    const int16_t buttonW = max<int16_t>(NEW_CODE_W, static_cast<int16_t>(tft.textWidth(label, Ui::Type::Text) + 16));
    const int16_t textW = static_cast<int16_t>(f.width - (admin ? buttonW + 8 : 0));
    const int16_t textCells = cellsOf(Ui::countLines(tft, codeLine, textW, Ui::Type::Text), Ui::Type::Text);
    const int16_t y = f.block(PARA_GAP, Ui::Type::Text, max<int16_t>(NEW_CODE_H, textCells));
    if (y != AboutPages::Placer::NOWHERE) {
        tft.setTextColor(Ui::text(), Ui::surface());
        Ui::drawLines(tft, codeLine, TEXT_X,
                      static_cast<int16_t>(y + (textCells < NEW_CODE_H ? (NEW_CODE_H - textCells) / 2 : 0)), textW,
                      stepOf(Ui::Type::Text), Ui::Type::Text);
        if (admin) {
            newCodeRect_ = Rect{static_cast<int16_t>(tft.width() - TEXT_X - buttonW), y, buttonW, NEW_CODE_H};
            Ui::drawButton(tft, newCodeRect_, label, Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
        }
    }

    /* Never stored: the pairing code, which phone it is, and the name given
     * to join a group game. A phone is a keyboard as well, and what it types
     * into a screen -- a player's name, a Wi-Fi password -- is kept as if it
     * had been typed on the console, so that is said too. */
    f.para(tr("Nothing leaves this network for it. The code,\na phone and a group-game name are never stored;\n"
              "what a phone types into a screen is kept."),
           Ui::muted(), 4, Ui::Type::Caption);
}

/* THE RECORD OF WHAT WAS ASKED, said where the owner reads about the radios.
 * The count is read from the log itself, so it is what System Info's Traffic
 * tab lists; the rest is what hal/TrafficLog.h keeps and does not keep, and
 * must be re-read if that changes. */
void AboutApp::renderTraffic(Flow& f, Board& board) {
    f.heading(tr("What it asked the internet"));
    f.para(tr("Each time query, time-zone\nlookup and update check of the\n"
              "last 31 days is kept here."),
           Ui::muted(), PARA_GAP, Ui::Type::Caption);

    const Traffic::Log& log = board.trafficLog();
    uint32_t requests = 0;
    for (uint8_t i = 0; i < log.count(); ++i) requests += log.newest(i).count;
    char now[96];
    if (requests == 0) {
        snprintf(now, sizeof(now), "%s", tr("Now: none kept"));
    } else {
        snprintf(now, sizeof(now), requests == 1 ? tr("Now: %lu request kept")
                                                 : tr("Now: %lu requests kept"),
                 static_cast<unsigned long>(requests));
    }
    f.para(now, Ui::text(), PARA_GAP, Ui::Type::Caption);
    f.para(tr("It is never sent. It keeps no IP\naddress, network name or place."), Ui::muted(), PARA_GAP,
           Ui::Type::Caption);
    f.para(tr("An administrator can read it in\nSystem Info, on the Traffic tab."), Ui::muted(), 12,
           Ui::Type::Caption);
    /* The other record only the administrator reads (engine/PlayRecord.h). */
    f.para(tr("Scores is for players. Progress, eight weeks of\nhow they get on, is only for the administrator\nand never leaves this console."),
           Ui::muted(), 12, Ui::Type::Caption);
}

/* WHERE THE WI-FI PASSWORD LIVES, said on the device rather than only in a
 * README nobody reads on a phone.
 *
 * It is not kept the same way on every console, so the platform is asked
 * (hal/SecretStore.h) and each answer has its own words: this page told an
 * owner of a Raspberry Pi that the password was plain text, which there it
 * is not, and about a USB cable that reads nothing.
 *
 * On a board it says "nearly every ESP32 project" deliberately. This is not a defect of
 * this firmware to be apologised for: an ESP32 keeps its settings in plain
 * flash, its download mode will read that flash back over USB, and neither
 * the Arduino toolchain nor most projects built on it turn either off. An
 * owner who knows that can choose a network they do not mind sharing, which
 * is worth more than a reassurance would be. */
void AboutApp::renderPassword(Flow& f) {
    f.heading(tr("The Wi-Fi password"));
    switch (SecretStore::wifiPassword()) {
        case SecretStore::Keeping::Readable:
            break;
        case SecretStore::Keeping::Sealed:
            f.para(tr("Braino's copy is sealed (encrypted)\nbefore it is kept on this device."), Ui::text(),
                   PARA_GAP, Ui::Type::Caption);
            f.para(tr("Read on another device, that file shows\nthe password only as scrambled bytes."), Ui::muted(), PARA_GAP,
                   Ui::Type::Caption);
            f.para(tr("Someone who has the whole device and\nknows where to look could still open it."),
                   Ui::muted(), PARA_GAP, Ui::Type::Caption);
            return;
        case SecretStore::Keeping::MemoryOnly:
            f.para(tr("Braino has no key to seal it with here,\nso it does not store it."), Ui::text(), PARA_GAP,
                   Ui::Type::Caption);
            f.para(tr("After a restart, Braino asks for it again."), Ui::muted(), PARA_GAP, Ui::Type::Caption);
            return;
    }
    f.para(tr("Kept in this device's memory\nas plain text, not encrypted."), Ui::text(), PARA_GAP,
           Ui::Type::Caption);
    f.para(tr("Anyone holding the device with\na USB cable can read it. Over\n"
              "the air, nobody can."),
           Ui::muted(), PARA_GAP, Ui::Type::Caption);
    f.para(tr("This is how nearly every ESP32\ndevice works, open source or\n"
              "not. It is not specific to us."),
           Ui::muted(), PARA_GAP, Ui::Type::Caption);
}

/* The second half, and the one that is a statement rather than a fact: what
 * the owner is accepting. It is the licence's own position -- GPL-3.0 section
 * 15 disclaims warranty and 16 disclaims liability -- said in words a parent
 * reads rather than as a clause reference. */
void AboutApp::renderWarranty(Flow& f) {
    f.heading(tr("Use it knowing this"));
    f.para(tr("Use a network you would not\n"
              "mind sharing: a phone hotspot,\nor a guest network."),
           Ui::text(), PARA_GAP, Ui::Type::Caption);
    f.para(tr("This console is provided as is,\nwith no warranty and no\n"
              "responsibility accepted for any\nloss or damage. Using it means\n"
              "accepting that, and the risk\ndescribed here."),
           Ui::muted(), LINE_GAP, Ui::Type::Caption);
}

/* What the physical keys do -- which is the one thing About cannot leave to the
 * launcher to explain, because there is nothing on screen to point at. A key
 * nobody knows about is the same as no key.
 *
 * RESET is named here despite doing nothing of ours, because an owner looking
 * at two identical buttons will press both and deserves to know why only one
 * of them appears to work. */
void AboutApp::renderControls(Flow& f) {
    f.heading(tr("The buttons on the board"));
    f.para(tr("BOOT  goes back to the menu."), Ui::text(), 12, Ui::Type::Caption);
    f.para(tr("It also wakes the screen, just\nas touching it does."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("Everything it does can be done\nby touch as well."), Ui::muted(), 8, Ui::Type::Caption);
    f.para(tr("RESET  restarts the console."), Ui::text(), 12, Ui::Type::Caption);
    f.para(tr("Scores and settings are kept."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("Neither button erases anything."), Ui::muted(), PARA_GAP, Ui::Type::Caption);
}

void AboutApp::renderCredits(Flow& f) {
    f.heading(tr("Artwork credits"));
    f.para(tr("Flags: lipis/flag-icons (MIT)."), Ui::muted(), PARA_GAP, Ui::Type::Caption);
    f.para(tr("State flags: fonttools/region-flags."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("State outlines: Natural Earth."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("Capitals: mledoze/countries (ODbL)."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    /* Human Body's organs and skeleton are traced from DBCLS's drawings,
     * under CC BY 4.0, which asks for the credit, the licence and a note that
     * they were changed wherever the pictures are shown -- and this device is
     * where they are shown. NOTICE.md has the full attribution. */
    f.para(tr("Human Body: DBCLS (CC BY 4.0), modified."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    /* This page used to make an absolute claim of network silence, which the
     * radio page two Prevs back disproves live on the same device: Wi-Fi
     * reaches an NTP server, the time-zone lookup reaches ip-api.com, and the
     * beacon broadcasts once it is switched on. A claim the firmware itself
     * contradicts is worse than no claim, because it is the one a player
     * believes. So point at the page that reads the real state rather than
     * restating a promise here -- the same derive-do-not-restate rule as the
     * game list. tools/check_privacy.py now fails on the absolute forms. */
    f.para(tr("No accounts. No tracking."), Ui::text(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("See \"What the radios do\"."), Ui::text(), LINE_GAP, Ui::Type::Caption);
    f.para(tr("Scores and progress live in this\ndevice's own memory."), Ui::muted(), LINE_GAP, Ui::Type::Caption);
}

/* Every value here is read from BuildStamp, which reads it from the build. The
 * same rule as the game list and the radio page: a commit typed into a screen
 * is a commit that will be wrong by the next build, and a build stamp nobody
 * can trust is worse than none -- its whole job is to be believed when someone
 * is trying to work out what is on the board.
 *
 * "unknown" is shown plainly rather than hidden. A build from a source tarball
 * has no git to ask, and saying so is the honest answer. */
void AboutApp::renderBuild(Flow& f) {
    f.heading(tr("This build"));
    f.para(tr("Which firmware is on this device."), Ui::muted(), PARA_GAP, Ui::Type::Caption);
    f.label(tr("Branch"), Ui::text(), BREAK_GAP, Ui::Type::Caption, LINE_GAP, Ui::Type::Text);
    f.value(BuildStamp::branch(), Ui::muted(), LINE_GAP, Ui::Type::Text);
    f.label(tr("Commit"), Ui::text(), 8, Ui::Type::Caption, LINE_GAP, Ui::Type::Text);
    f.value(BuildStamp::commit(), Ui::muted(), LINE_GAP, Ui::Type::Text);
    f.label(tr("Built"), Ui::text(), 8, Ui::Type::Caption, LINE_GAP, Ui::Type::Caption);
    f.value(BuildStamp::builtAt(), Ui::muted(), LINE_GAP, Ui::Type::Caption);
}

/* What is installed, what the last check saw, and where a person goes to do
 * something about it.
 *
 * Everything here is read from the device: FIRMWARE_VERSION for the installed
 * build, the stored result of the last check for the available one, and
 * BRAINO_UPDATE_PAGE_URL -- compiled in -- for the address. The manifest has no
 * field for that address and must never be given one; a response that could
 * choose where to send a young player is a different and much worse thing than a
 * response that can only be wrong about a number. See include/UpdateChannel.h.
 *
 * The privacy sentence at the bottom is exact, not reassuring. The device does
 * make a request, so any absolute phrasing here -- the sort check_privacy.py
 * exists to catch -- would be a claim that is believed and is false. What is
 * true is narrower and worth stating precisely: the request carries nothing
 * about this device, not its version, not its board, not a profile. That is
 * what the line says, and it should not be rounded up. */
void AboutApp::renderUpdates(Flow& f, Board& board) {
    f.heading(tr("Updates"));
    f.para(tr("Braino does not update itself."), Ui::muted(), PARA_GAP, Ui::Type::Caption);
    f.label(tr("Installed"), Ui::text(), 12, Ui::Type::Caption, LINE_GAP, Ui::Type::Text);
    f.value(FIRMWARE_VERSION, Ui::muted(), LINE_GAP, Ui::Type::Text);
    /* A version is a value in Text; a sentence about the check is Caption,
     * and the rows under it stand where they did either way. */
    const bool known = board.updateCheckEnabled() && board.latestKnownVersion()[0] != '\0';
    f.label(tr("Latest available"), Ui::text(), 8, Ui::Type::Caption, LINE_GAP,
            known ? Ui::Type::Text : Ui::Type::Caption);
    if (!board.updateCheckEnabled()) {
        f.para(tr("Checking is switched off"), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    } else if (!known) {
        f.para(tr("Not checked yet"), Ui::muted(), LINE_GAP, Ui::Type::Caption);
    } else {
        f.value(board.latestKnownVersion(), Ui::muted(), LINE_GAP, Ui::Type::Text);
    }
    if (board.updateAvailable()) {
        f.label(tr("Get it from"), Ui::text(), known ? 8 : 16, Ui::Type::Caption, LINE_GAP, Ui::Type::Caption);
        f.value(BRAINO_UPDATE_PAGE_URL, Ui::muted(), LINE_GAP, Ui::Type::Caption);
    } else {
        f.para(tr("The check sends nothing about\n"
                  "this device -- not even its version."),
               Ui::muted(), known ? PARA_GAP : 18, Ui::Type::Caption);
    }
}

uint8_t AboutApp::layOut(Ui::Renderer& tft, Board& board, uint8_t page, uint8_t first, bool draw) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const Rect panel = panelRect(w, static_cast<int16_t>(tft.height()));
    /* Nothing may ink the panel's outline or pass it: two rows of daylight
     * inside it, and under it are Prev, Next and the counter. */
    Flow f(tft, draw, first, static_cast<int16_t>(panel.y + panel.h - 2));
    if (page == PAGE_INTRO) {
        renderIntro(f, board);
    /* Ahead of the game-page range, which is "everything below PAGE_RADIOS"
     * and would otherwise swallow this one. */
    } else if (CONTROLS_PAGES != 0 && page == PAGE_CONTROLS) {
        renderControls(f);
    } else if (MODULE_PAGES != 0 && page == PAGE_MODULES) {
        renderModules(f);
    } else if (CARD_PAGES != 0 && page == PAGE_CARDS) {
        renderCards(f, board);
    } else if (page < PAGE_RADIOS) {
        /* Seven rows a page, whatever the language: a game list is paged by
         * its count, and always one screen. */
        if (draw) renderGames(tft, w);
    } else if (page == PAGE_RADIOS) {
        renderRadios(f, board);
    } else if (page == PAGE_PHONES) {
        renderPhones(f, board.isAdminProfile(board.activeProfile()));
    } else if (page == PAGE_TRAFFIC) {
        renderTraffic(f, board);
    } else if (page == PAGE_PASSWORD) {
        renderPassword(f);
    } else if (page == PAGE_WARRANTY) {
        renderWarranty(f);
    } else if (page == PAGE_UPDATES) {
        renderUpdates(f, board);
    } else if (page == PAGE_CREDITS) {
        renderCredits(f);
    } else {
        renderBuild(f);
    }
    return f.placer.stopped();
}

/* Every page is laid out without being drawn, to count its screens: a page
 * a translation made longer takes two, and the counter has to say so before
 * the reader gets there. It is a few hundred text widths, done when About
 * repaints -- a page turned -- and never per frame. */
uint8_t AboutApp::measure(Ui::Renderer& tft, Board& board) {
    const AboutPages::Console console = thisConsole();
    for (uint8_t p = 0; p < PAGE_COUNT; ++p) {
        uint8_t n = 0;
        if (AboutPages::shown(subjectOf(p), console)) {
            uint8_t from = 0;
            for (;;) {
                const uint8_t stop = layOut(tft, board, p, from, false);
                ++n;
                if (stop == AboutPages::NONE || n >= MAX_SCREENS) break;
                from = stop;
            }
        }
        screens_[p] = n;
    }
    const AboutPages::Spot at = AboutPages::settle(AboutPages::Spot{page_, screen_}, screens_, PAGE_COUNT);
    page_ = at.page;
    screen_ = at.screen;
    /* Where the screen being read starts: the blocks the screens before it
     * took, again. */
    uint8_t first = 0;
    for (uint8_t i = 0; i < screen_; ++i) {
        const uint8_t stop = layOut(tft, board, page_, first, false);
        if (stop == AboutPages::NONE) break;
        first = stop;
    }
    return first;
}

void AboutApp::render(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Rect panel = panelRect(w, h);
    newCodeRect_ = Rect{0, 0, 0, 0};   // drawn, and pressable, on the phones page alone
    const uint8_t first = measure(tft, board);

    Ui::clear(tft);
    Ui::drawTopBar(board, title());

    tft.fillRoundRect(panel.x, panel.y, panel.w, panel.h, 6, Ui::surface());
    tft.drawRoundRect(panel.x, panel.y, panel.w, panel.h, 6, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(TL_DATUM);
    layOut(tft, board, page_, first, true);

    const AboutPages::Spot at{page_, screen_};
    Ui::drawPagerButton(tft, prevRect(w, h), tr("Prev"), !AboutPages::same(AboutPages::prev(at, screens_), at));
    Ui::drawPagerButton(tft, nextRect(w, h), tr("Next"),
                        !AboutPages::same(AboutPages::next(at, screens_, PAGE_COUNT), at));
    char counter[12];
    snprintf(counter, sizeof(counter), "%u/%u", static_cast<unsigned>(AboutPages::ordinal(at, screens_)),
             static_cast<unsigned>(AboutPages::total(screens_, PAGE_COUNT)));
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(counter, static_cast<int16_t>(w / 2), static_cast<int16_t>(h - 20), Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}
