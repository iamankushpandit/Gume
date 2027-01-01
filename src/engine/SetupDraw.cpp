// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SetupScreen.h"

#include <cstring>

#include "SetupFooter.h"
#include "hal/ScreenPin.h"
#include "ui/Lang.h"
#include "ui/LauncherLayout.h"
#include "ui/NoticePlace.h"
#include "ui/Stops.h"

using Lang::tr;

/* The frame every step shares, and how each kind of control looks.
 *
 * Top to bottom: a strip with the step's name, the padlock and the speaker; a
 * progress bar with one piece a step; the question and a few words; what
 * there is to press; and the footer: Back, the way out, Skip and Next. What
 * can be pressed is counted up from the footer and the words take what is
 * left, so a small panel loses the size of its words and never a control. */

namespace {
constexpr int16_t HEADER_H = 30;
constexpr int16_t PROGRESS_Y = HEADER_H + 4;
constexpr int16_t PROGRESS_H = 4;
constexpr int16_t BODY_TOP = PROGRESS_Y + PROGRESS_H + 5;
constexpr int16_t MARGIN = 8;
constexpr int16_t FOOTER_H = 26;
constexpr int16_t FOOTER_UP = FOOTER_H + 6;     // its top, up from the bottom edge
constexpr int16_t BODY_GAP = 8;                 // between the cells and the footer
constexpr int16_t CELL_H = 30;
constexpr int16_t CELL_PITCH = CELL_H + 6;
constexpr int16_t LIST_TOP = BODY_TOP + 20;     // a list has one line above it
constexpr int16_t ROW_H = 23;
constexpr int16_t ROW_PITCH = ROW_H + 4;
constexpr int16_t PAGER_W = 62;
constexpr int16_t NARROW = 280;                 // a panel under this is portrait at 2.8 inches
constexpr int16_t PARAGRAPH_GAP = 6;

/* Five rows -- five players, or four rows of games and a pager -- on the
 * smallest landscape panel. */
static_assert(LIST_TOP + 5 * ROW_PITCH - (ROW_PITCH - ROW_H) <= 240 - FOOTER_UP - BODY_GAP,
              "a list of five would run into the footer");

/* From one line of words to the next, with a little air: English's at least,
 * and more in a language whose lines are taller. */
int16_t linePitch(uint8_t font) {
    const int16_t least = font == 4 ? 28 : font == 2 ? 18 : 11;
    const int16_t tall = static_cast<int16_t>(Lang::lineHeight(font) + 1);
    return tall > least ? tall : least;
}

/* A label at the larger of two sizes it fits at. */
uint8_t fontFor(Ui::Renderer& tft, const char* text, int16_t room) {
    return tft.textWidth(text, Ui::Type::Text) <= room ? 2 : 1;
}
}   // namespace

Rect SetupScreen::bodyRect(int16_t w, int16_t h) {
    return Rect{MARGIN, BODY_TOP, static_cast<int16_t>(w - 2 * MARGIN),
                static_cast<int16_t>(h - FOOTER_UP - BODY_GAP - BODY_TOP)};
}

/* Shared out by the four words as this language has them, and never by which
 * of them the step shows, so that none of them moves from step to step. */
SetupScreen::Footer SetupScreen::footer(GameHost& host) const {
    using namespace SetupFooter;
    Ui::Renderer& tft = host.display();
    const int16_t room = static_cast<int16_t>(tft.width() - 2 * MARGIN);
    const char* const labels[COUNT] = {tr("Back"), leaveWords(), tr("Skip"), tr("Next")};
    int16_t words[COUNT];
    auto measure = [&](uint8_t font) {
        for (uint8_t i = 0; i < COUNT; ++i) words[i] = static_cast<int16_t>(tft.textWidth(labels[i], font));
        return font;
    };
    Footer f;
    f.font = measure(Ui::Type::Text);
    if (!fits(words, room)) f.font = measure(Ui::Type::Caption);
    Span at[COUNT];
    share(words, MARGIN, room, at);
    if (step_ == Step::Welcome || step_ == Step::Finish) {
        at[Next] = grown(at[Next], at[Skip], static_cast<int16_t>(tft.textWidth(nextWords(), f.font)));
    }
    /* Under the keyboard they give their top rows to the keys' shadows. */
    const int16_t give = pane_ == Pane::Name ? 4 : 0;
    const int16_t y = static_cast<int16_t>(tft.height() - FOOTER_UP + give);
    auto place = [&](const Span& s) {
        return Rect{s.x, y, s.w, static_cast<int16_t>(FOOTER_H - give)};
    };
    f.back = place(at[Back]);
    f.leave = place(at[Leave]);
    f.skip = place(at[Skip]);
    f.next = place(at[Next]);
    return f;
}

Rect SetupScreen::gridRect(int16_t w, int16_t h, uint8_t rows, uint8_t row, uint8_t cols,
                           uint8_t col) {
    const Rect body = bodyRect(w, h);
    const int16_t cw = static_cast<int16_t>((body.w - (cols - 1) * MARGIN) / cols);
    return Rect{static_cast<int16_t>(body.x + col * (cw + MARGIN)),
                static_cast<int16_t>(body.y + body.h - CELL_H - (rows - 1 - row) * CELL_PITCH), cw,
                CELL_H};
}

uint8_t SetupScreen::listCols(int16_t w) { return w < NARROW ? 1 : 2; }

uint8_t SetupScreen::listRows(int16_t h, bool pager) {
    const Rect body = bodyRect(0, h);
    const int16_t room = static_cast<int16_t>(body.y + body.h - LIST_TOP - (pager ? ROW_PITCH : 0));
    return static_cast<uint8_t>((room + ROW_PITCH - ROW_H) / ROW_PITCH);
}

Rect SetupScreen::listRect(int16_t w, uint8_t i, uint8_t cols) {
    const int16_t cw = static_cast<int16_t>((w - 2 * MARGIN - (cols - 1) * MARGIN) / cols);
    return Rect{static_cast<int16_t>(MARGIN + (i % cols) * (cw + MARGIN)),
                static_cast<int16_t>(LIST_TOP + (i / cols) * ROW_PITCH), cw, ROW_H};
}

bool SetupScreen::pagerCell(int16_t w, int16_t h, uint8_t which, uint8_t count, uint8_t perPage,
                            Cell& out) {
    if (which > 2 || count <= perPage) return false;
    const uint8_t pages = static_cast<uint8_t>((count + perPage - 1) / perPage);
    const Rect body = bodyRect(w, h);
    const int16_t y = static_cast<int16_t>(body.y + body.h - ROW_H);
    if (which == 1) {
        out.r = Rect{static_cast<int16_t>(w / 2 - 30), y, 60, ROW_H};
        out.style = Style::Field;
        snprintf(out.text, sizeof(out.text), "%u/%u", static_cast<unsigned>(page_ + 1),
                 static_cast<unsigned>(pages));
        return true;
    }
    /* Arrows, because the footer under them has a Next. */
    out.r = Rect{which == 0 ? MARGIN : static_cast<int16_t>(w - MARGIN - PAGER_W), y, PAGER_W,
                 ROW_H};
    out.style = (which == 0 ? page_ > 0 : page_ + 1 < pages) ? Style::Plain : Style::Off;
    snprintf(out.text, sizeof(out.text), "%s", which == 0 ? "<" : ">");
    return true;
}

bool SetupScreen::hasBack(Board& board) const {
    if (pane_ == Pane::Gate) return false;
    if (pane_ != Pane::Step) return true;
    if (step_ == Step::Tour && SetupFlow::tourBack(tourPage_, facts(board)) != tourPage_) return true;
    return mode_ != SetupFlow::Mode::Tour && SetupFlow::back(step_, facts(board)) != step_;
}

/* On a step until the last, whose Finish is the way out, and on the PIN that
 * carries a first run on. The tour has buttons of its own. */
bool SetupScreen::hasLeave() const {
    return pane_ == Pane::Gate || (pane_ == Pane::Step && step_ != Step::Finish);
}

/* Close is the button's, with a translation of its own: the word by itself is
 * how near a console is on Nearby's screen. */
const char* SetupScreen::leaveWords() const {
    return mode_ == SetupFlow::Mode::First ? tr("Leave setup") : Lang::trc("button", "Close");
}

const char* SetupScreen::nextWords() const {
    return tr(step_ == Step::Welcome ? "Start" : step_ == Step::Finish ? "Finish" : "Next");
}

const char* SetupScreen::heading() const {
    if (note_ != nullptr) return note_;
    switch (pane_) {
        case Pane::Leave:       return Lang::key("Leave setup");
        case Pane::Name:        return nameFor_ == NO_PLAYER ? Lang::key("New player") : Lang::key("Name");
        case Pane::Pin:         return Lang::key("New PIN");
        case Pane::PinAgain:    return Lang::key("Once more");
        case Pane::KeepPin:     return Lang::key("Administrator");
        case Pane::Player:
        case Pane::Remove:      return Lang::key("Players");
        case Pane::PlayerGames:
        case Pane::GameList:
        case Pane::Give:        return Lang::key("Games");
        case Pane::Gate:
            return mode_ == SetupFlow::Mode::Again ? Lang::key("Set up again")
                                                   : Lang::key("Carry on setting up");
        case Pane::Step:        break;
    }
    switch (step_) {
        case Step::Language:    return Lang::key("Language");
        case Step::Welcome:     return Lang::key("Welcome");
        case Step::Orientation: return Lang::key("Which way up");
        case Step::AdminName:
        case Step::AdminPin:    return Lang::key("Administrator");
        case Step::Wifi:        return Lang::key("Wi-Fi");
        case Step::TimeZone:    return Lang::key("Time zone");
        case Step::Sound:       return Lang::key("Sound");
        case Step::Look:        return Lang::key("Screen");
        case Step::Players:     return Lang::key("Players");
        case Step::Games:       return Lang::key("Games");
        case Step::Nearby:      return Lang::key("Nearby play");
        case Step::NearbyNames: return Lang::key("Name consoles");
        case Step::Kiosk:       return ScreenPin::words(ScreenPin::Words::Heading);
        case Step::Privacy:     return Lang::key("Privacy");
        case Step::Tour:        return Lang::key("Tour");
        case Step::Finish:      return Lang::key("Finished");
    }
    return "";
}

/* Padlock and speaker in the strip's right-hand end; the runtime takes their
 * presses. On a tour page that is a picture there are none: the ones to be
 * seen belong to the picture. */
bool SetupScreen::headerControls(int16_t screenW, int16_t, Rect& lock, Rect& speaker) const {
    lock = Rect{};
    speaker = Rect{};
    if (onStep(Step::Tour) && onPicture()) return true;
    if (Board::hasSound()) {
        speaker = LauncherLayout::setupSpeakerRect(screenW);
        lock = LauncherLayout::setupLockRect(screenW);
    } else {
        lock = LauncherLayout::setupSpeakerRect(screenW);   // the end of the strip
    }
    return true;
}

void SetupScreen::headerPhone(int16_t screenW, int16_t screenH, Rect& phone) const {
    (void)screenH;
    if (onStep(Step::Tour) && onPicture()) return;
    phone = LauncherLayout::setupPhoneRect(screenW);
}

void SetupScreen::headerRotate(int16_t screenW, int16_t screenH, Rect& rotate) const {
    (void)screenH;
    if (onStep(Step::Tour) && onPicture()) return;
    rotate = LauncherLayout::setupRotateRect(screenW);
}

/* The strip's words, or a notice in their place: left of the padlock, and
 * nothing else of the strip is touched. */
void SetupScreen::drawTitle(GameHost& host) {
    Ui::Renderer& tft = host.display();
    Rect lock, speaker;
    headerControls(static_cast<int16_t>(tft.width()), static_cast<int16_t>(tft.height()), lock,
                   speaker);
    const int16_t w = static_cast<int16_t>(lock.x - 4);
    tft.setViewport(0, 0, w, HEADER_H - 1, false);
    tft.fillRect(0, 0, w, HEADER_H - 1, Ui::surface());
    if (const char* words = host.headerNotice()) {
        Ui::drawNoticeBox(tft, NoticePlace::setupTitle(lock.x), words);
    } else {
        const char* title = tr(heading());
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(title, MARGIN, HEADER_H / 2,
                       fontFor(tft, title, static_cast<int16_t>(lock.x - 2 * MARGIN)));
        tft.setTextDatum(TL_DATUM);
    }
    tft.resetViewport();
}

/* On a picture of the tour the notice takes the place of the card's words:
 * the rest is a picture of a screen, with the ring round what it is about. */
bool SetupScreen::noticeRect(GameHost& host, Rect& place) {
    if (onStep(Step::Tour) && onPicture()) {
        place = tourNotice_;
        return place.w > 0;
    }
    Rect lock, speaker;
    headerControls(static_cast<int16_t>(host.display().width()),
                   static_cast<int16_t>(host.display().height()), lock, speaker);
    place = NoticePlace::setupTitle(lock.x);
    return true;
}

void SetupScreen::drawNotice(GameHost& host) {
    if (onStep(Step::Tour) && onPicture()) {
        drawTourWords(host);
    } else {
        drawTitle(host);
    }
}

void SetupScreen::drawHeader(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    Rect lock, speaker;
    headerControls(w, static_cast<int16_t>(tft.height()), lock, speaker);
    /* The player picker's strip, text on surface: the d-pad's selector takes
     * a screen's own header to be drawn in those two. */
    tft.fillRect(0, 0, w, HEADER_H, Ui::surface());
    tft.drawFastHLine(0, HEADER_H - 1, w, Ui::outline());
    drawTitle(host);
    Ui::drawLockIcon(tft, Ui::signBox(lock), Ui::inkFor(Ui::surface()), Ui::surface());
    Rect phone{};
    headerPhone(w, static_cast<int16_t>(tft.height()), phone);
    Ui::drawPhoneIcon(tft, phone, Ui::surface());
    Rect rotate{};
    headerRotate(w, static_cast<int16_t>(tft.height()), rotate);
    Ui::drawRotateIcon(tft, rotate, !host.board().autoRotate(), Ui::surface());
    if (Board::hasSound()) {
        Ui::drawSpeakerIcon(tft, speaker, !host.board().soundEnabled(), Ui::surface());
    }
}

/* One piece a step, those done and this one in the accent. Not over the
 * keyboard, which needs the rows, nor on the tour by itself. The strip is
 * cleared first, so it can be drawn again alone when Nearby play switched on
 * or off adds a step or takes one away and every gap moves. */
void SetupScreen::drawProgress(GameHost& host) {
    if (mode_ == SetupFlow::Mode::Tour || pane_ == Pane::Name) return;
    Ui::Renderer& tft = host.display();
    const SetupFlow::Facts f = facts(host.board());
    const int16_t n = SetupFlow::count(f);
    const int16_t at = SetupFlow::position(step_, f);
    const int16_t w = static_cast<int16_t>(tft.width() - 2 * MARGIN);
    tft.fillRect(MARGIN, PROGRESS_Y, w, PROGRESS_H, Ui::bg());
    for (int16_t i = 0; i < n; ++i) {
        const int16_t x0 = static_cast<int16_t>(MARGIN + w * i / n);
        const int16_t x1 = static_cast<int16_t>(MARGIN + w * (i + 1) / n - 3);
        tft.fillRect(x0, PROGRESS_Y, static_cast<int16_t>(x1 - x0), PROGRESS_H,
                     i < at ? Ui::accent() : Ui::outline());
    }
}

void SetupScreen::drawFooter(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Footer f = footer(host);
    auto plain = [&](const Rect& r, const char* label) {
        Ui::drawButton(tft, r, label, Ui::panel(), Ui::outline(), Ui::text(), false, f.font);
    };
    if (hasBack(host.board())) plain(f.back, tr("Back"));
    if (hasLeave()) plain(f.leave, leaveWords());
    if (pane_ != Pane::Step) return;
    if (SetupFlow::offersSkip(step_)) plain(f.skip, tr("Skip"));
    const bool on = nextGoesOn(host.board());
    Ui::drawButton(tft, f.next, nextWords(), on ? Ui::accent() : Ui::surface(), Ui::outline(),
                   on ? Ui::onFill(Ui::accent()) : Ui::muted(), false, f.font);
    /* Dimmed, it is nothing for the d-pad's selector to stop on, and nothing
     * for the page key. That key goes on from a step whatever the button
     * reads, and stops at the last one, whose Finish ends the setup. */
    if (on) {
        Ui::clearBoardStops();
    } else {
        Ui::setBoardStops(f.next, false);
    }
    Ui::setPageOn(on && step_ != Step::Finish ? f.next : Rect{});
}

void SetupScreen::nameNextStop(GameHost& host) {
    Rect to{};
    Cell c;
    auto firstCell = [&](Style style) {
        for (uint8_t i = 0; cell(host, i, c); ++i) {
            if (c.style == style) return c.r;
        }
        return Rect{};
    };
    if (onStep(Step::Tour)) {
        to = tourButton(host, 2);                  // Next, page after page
    } else if (pane_ == Pane::Step) {
        /* Next, Start or Finish; dimmed, what lights it: Choose a network,
         * a console's name. Every step's choice is in force from the start,
         * so going on is what is left to do. Where nothing lights it yet --
         * no console heard to name -- Skip is the one thing to press. */
        if (nextGoesOn(host.board())) {
            to = footer(host).next;
        } else {
            to = firstCell(Style::Plain);
            if (to.w == 0) to = footer(host).skip;
        }
    } else if (onPad()) {
        const uint8_t key = padNextKey();
        if (key != NO_KEY && cell(host, key, c)) to = c.r;
    } else if (pane_ == Pane::Leave || pane_ == Pane::KeepPin || pane_ == Pane::Remove || pane_ == Pane::Give) {
        to = firstCell(Style::Chosen);             // Carry on, Choose a PIN, Keep, Not now
    } else if (pane_ == Pane::GameList && ticked_ != NO_CELL && page_ == tickedPage_ && cell(host, ticked_, c)) {
        to = c.r;                                  // the game just asked about
    }
    Ui::setNextStop(to);
}

/* The question and its few words, in what the cells leave: the question in
 * the large font where it fits on one line with room under it, the words in
 * the middle font where all of them fit and in the small one otherwise. */
void SetupScreen::drawWords(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Rect body = bodyRect(static_cast<int16_t>(tft.width()),
                               static_cast<int16_t>(tft.height()));
    int16_t bottom = static_cast<int16_t>(body.y + body.h);
    Cell c;
    for (uint8_t i = 0; cell(host, i, c); ++i) {
        if (c.r.y < bottom) bottom = c.r.y;
    }
    int16_t y = body.y;

    Words say;
    words(host, say);
    const int16_t headlineLarge = linePitch(4);
    const int16_t lineMiddle = linePitch(2);
    /* Ui::wrapLines() answers how many lines the words need, and writes no
     * more than it is given room for: what is drawn is never more than was
     * written. */
    char lines[12][Ui::WRAP_LINE_MAX];
    constexpr uint8_t MAX_LINES = sizeof(lines) / sizeof(lines[0]);
    constexpr uint8_t HEADLINE_LINES = 2;
    /* What the paragraphs take at the middle size. */
    int16_t need = 0;
    for (const char* text : say.text) {
        if (text == nullptr) continue;
        need = static_cast<int16_t>(
            need + Ui::wrapLines(tft, text, body.w, Ui::Type::Text, lines, MAX_LINES) * lineMiddle +
            PARAGRAPH_GAP);
    }
    need = static_cast<int16_t>(need - PARAGRAPH_GAP);

    /* The mark opens the first page and the last, where it leaves the words
     * their size. */
    const int16_t markH = Ui::logoHeight(Ui::Logo::BadgeMid);
    if ((onStep(Step::Welcome) || onStep(Step::Finish)) &&
        y + markH + 6 + headlineLarge + need <= bottom) {
        Ui::drawLogo(tft, static_cast<int16_t>(tft.width() / 2),
                     static_cast<int16_t>(y + markH / 2), Ui::accent(), Ui::Logo::BadgeMid);
        y = static_cast<int16_t>(y + markH + 6);
    }
    tft.setTextDatum(TL_DATUM);
    if (say.headline[0] != '\0') {
        tft.setTextColor(Ui::text(), Ui::bg());
        /* Beside the number pad, which starts half way across a wide panel,
         * the words have the half that is left. */
        const int16_t room = onPad() && body.w > body.h ? static_cast<int16_t>(body.w / 2 - 12)
                                                        : body.w;
        if (tft.textWidth(say.headline, Ui::Type::Display) <= room && bottom - y >= headlineLarge + lineMiddle) {
            tft.drawString(say.headline, body.x, y, Ui::Type::Display);
            y = static_cast<int16_t>(y + headlineLarge);
        } else {
            const uint8_t n = min<uint8_t>(
                HEADLINE_LINES,
                Ui::wrapLines(tft, say.headline, room, Ui::Type::Text, lines, HEADLINE_LINES));
            for (uint8_t i = 0; i < n; ++i) {
                tft.drawString(lines[i], body.x, y, Ui::Type::Text);
                y = static_cast<int16_t>(y + lineMiddle);
            }
        }
    }
    tft.setTextColor(Ui::muted(), Ui::bg());
    /* Every paragraph at one size: the middle one if all of them fit at it. */
    const uint8_t font = y + need <= bottom ? 2 : 1;
    const int16_t pitch = linePitch(font);
    for (const char* text : say.text) {
        if (text == nullptr) continue;
        const uint8_t n =
            min<uint8_t>(MAX_LINES, Ui::wrapLines(tft, text, body.w, font, lines, MAX_LINES));
        for (uint8_t i = 0; i < n && y + pitch <= bottom + 3; ++i) {
            tft.drawString(lines[i], body.x, y, font);
            y = static_cast<int16_t>(y + pitch);
        }
        y = static_cast<int16_t>(y + PARAGRAPH_GAP);
    }
}

void SetupScreen::drawCell(Ui::Renderer& tft, const Cell& c) {
    const Rect& r = c.r;
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    switch (c.style) {
        case Style::Empty:
            tft.fillRect(r.x, r.y, static_cast<int16_t>(r.w + Ui::BUTTON_SHADOW_DX),
                         static_cast<int16_t>(r.h + Ui::BUTTON_SHADOW_DY), Ui::bg());
            break;
        case Style::Field:
            tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.setTextDatum(MC_DATUM);
            if (c.side[0] != '\0') {
                /* What it is and what it is set to: one line where that fits,
                 * and the first small over the second where it does not. */
                char line[sizeof(c.side) + sizeof(c.text) + 2];
                snprintf(line, sizeof(line), "%s: %s", c.side, c.text);
                if (tft.textWidth(line, Ui::Type::Text) <= r.w) {
                    tft.drawString(line, cx, cy, Ui::Type::Text);
                    break;
                }
                tft.setTextColor(Ui::muted(), Ui::bg());
                tft.drawString(c.side, cx, static_cast<int16_t>(r.y + 5), Ui::Type::Caption);
                tft.setTextColor(Ui::text(), Ui::bg());
                tft.drawString(c.text, cx, static_cast<int16_t>(r.y + r.h - 10),
                               fontFor(tft, c.text, r.w));
                break;
            }
            tft.drawString(c.text, cx, cy, fontFor(tft, c.text, r.w));
            break;
        case Style::Plain:
        case Style::Chosen:
        case Style::Stop:
        case Style::Off: {
            const uint16_t fill = c.style == Style::Chosen ? Ui::accent()
                                  : c.style == Style::Stop ? Ui::stopFill()
                                  : c.style == Style::Off  ? Ui::surface()
                                                           : Ui::panel();
            const uint16_t ink = c.style == Style::Chosen ? Ui::onFill(fill)
                                 : c.style == Style::Stop ? Ui::inkFor(fill)
                                 : c.style == Style::Off  ? Ui::muted()
                                                          : Ui::text();
            /* A level's minus and plus are Ui's, drawn as in Settings. */
            const bool less = std::strcmp(c.text, "-") == 0;
            if (less || std::strcmp(c.text, "+") == 0) {
                Ui::drawLevelButton(tft, r, !less, fill, ink);
                break;
            }
            Ui::drawButton(tft, r, c.text, fill, Ui::outline(), ink, false,
                           fontFor(tft, c.text, static_cast<int16_t>(r.w - 12)));
            break;
        }
        case Style::Row:
        case Style::Tick: {
            Ui::drawButton(tft, r, "", Ui::panel(), Ui::outline(), Ui::text());
            int16_t left = static_cast<int16_t>(r.x + 8);
            if (c.style == Style::Tick) {
                const uint16_t box = c.on != 0 ? Ui::success() : Ui::surface();
                tft.fillRoundRect(static_cast<int16_t>(r.x + 5), static_cast<int16_t>(cy - 7), 14,
                                  14, 3, box);
                tft.drawRoundRect(static_cast<int16_t>(r.x + 5), static_cast<int16_t>(cy - 7), 14,
                                  14, 3, Ui::outline());
                if (c.on != 0) {
                    Ui::drawTick(tft, static_cast<int16_t>(r.x + 12), cy, Ui::onFill(box));
                }
                left = static_cast<int16_t>(r.x + 26);
            }
            int16_t right = static_cast<int16_t>(r.x + r.w - 8);
            if (c.side[0] != '\0') {
                tft.setTextColor(Ui::muted(), Ui::panel());
                tft.setTextDatum(MR_DATUM);
                tft.drawString(c.side, right, cy, Ui::Type::Caption);
                right = static_cast<int16_t>(right - tft.textWidth(c.side, Ui::Type::Caption) - 8);
            }
            tft.setTextColor(Ui::text(), Ui::panel());
            tft.setTextDatum(ML_DATUM);
            tft.drawString(c.text, left, cy,
                           fontFor(tft, c.text, static_cast<int16_t>(right - left)));
            break;
        }
        case Style::Toggle: {
            const uint16_t fill = c.on == 2   ? Ui::goFill()
                                  : c.on == 1 ? Ui::mix(Ui::panel(), Ui::goFill(), 45)
                                              : Ui::panel();
            const uint16_t ink = Ui::inkFor(fill);
            Ui::drawButton(tft, r, "", fill, Ui::outline(), ink);
            tft.setTextColor(ink, fill);
            tft.setTextDatum(MC_DATUM);
            tft.drawString(c.text, cx, static_cast<int16_t>(r.y + 10),
                           fontFor(tft, c.text, static_cast<int16_t>(r.w - 8)));
            tft.drawString(c.side, cx, static_cast<int16_t>(r.y + r.h - 8), Ui::Type::Caption);
            break;
        }
    }
    tft.setTextDatum(TL_DATUM);
}
