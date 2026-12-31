// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ProgressApp.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "BoardConfig.h"
#include "ProgressLayout.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;
using namespace ProgressLayout;
using PlayInsight::Offer;
using PlayInsight::Rule;
using PlayInsight::State;
using PlayInsight::Tip;
using PlayInsight::View;
using PlayInsight::Why;

namespace {

/* The owner's words, whole, on both pages and on the first. */
constexpr const char* NOTE = Lang::key("Only for the administrator. This never leaves this console.");
constexpr const char* SCORES = Lang::key("Scores is for players, if you give it to them. Progress is only for you.");
constexpr uint8_t MOST_LINES = 4;
constexpr int16_t ARROW_W = 10;

const AppDefinition* appOf(const char* id) {
    /* The name before the question whether it is played here, which is the slow
     * one: playableHereAt() asks it of every game for each. */
    for (uint8_t i = 0; i < PLAYABLE_APP_COUNT; ++i) {
        const AppDefinition& app = APP_REGISTRY[i];
        if (strcmp(app.id(), id) == 0) return app.playableHere() ? &app : nullptr;
    }
    return nullptr;
}

const char* titleOf(const char* id) {
    const AppDefinition* app = id == nullptr ? nullptr : appOf(id);
    return app == nullptr ? "" : tr(app->title());
}

const char* subjectName(uint8_t subject) {
    return tr(GameSubjects::name(static_cast<GameSubjects::Subject>(subject)));
}

struct Asked {
    Board* board;
    uint8_t player;
};

Offer offeredTo(const char* id, void* ctx) {
    const Asked& a = *static_cast<Asked*>(ctx);
    const AppDefinition* app = appOf(id);
    if (app == nullptr) return Offer::NotHere;
    /* The administrator is shown every game (AppDefinition::visible()). */
    if (a.board->isAdminProfile(a.player)) return Offer::Given;
    return a.board->gameVisibleFor(app->visibilityKey(), a.player, app->defaultVisible()) ? Offer::Given
                                                                                         : Offer::NotGiven;
}

/* How it goes, in words. */
void wordsFor(const View& v, const Tip& tip, char* out, size_t size) {
    const char* word = Lang::key("Not enough yet");                    // to compare with
    if (tip.rule == Rule::Stuck) word = Lang::key("Stuck here");
    else if (v.state == State::Never) word = Lang::key("Not played yet");
    else if (v.state == State::Harder) word = Lang::key("Finding it hard just now");
    else if (v.state == State::Same) word = Lang::key("About the same");
    else if (v.state == State::Better) word = Lang::key("Getting better");
    else if (v.state == State::Away) word = Lang::key("Not for %u weeks");
    snprintf(out, size, tr(word), static_cast<unsigned>(v.weeksAway));  // the others have no place for it
}

/* The last four weeks in numbers: answers where there are any, else games. */
void countFor(const View& v, char* out, size_t size) {
    const bool answered = v.tried != 0;
    const char* words = answered          ? Lang::key("%u of %u")
                        : v.couldWin != 0 ? Lang::key("won %u of %u")
                                          : Lang::key("%u finished");
    snprintf(out, size, tr(words),
             static_cast<unsigned>(answered ? v.right : v.couldWin != 0 ? v.won : v.games),
             static_cast<unsigned>(answered ? v.tried : v.couldWin));
}

/* On the row's middle, cut with the mark where it is too wide. Answers how
 * wide it came out. */
int16_t drawCell(Ui::Renderer& tft, const char* words, int16_t x, int16_t y, int16_t room, uint8_t datum) {
    char cut[64];
    Ui::shortenInto(tft, words, cut, sizeof(cut), room, Ui::Type::Text);
    tft.setTextDatum(datum);
    tft.drawString(cut, x, y, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    return static_cast<int16_t>(tft.textWidth(cut, Ui::Type::Text));
}

/* Up, down or level, beside the words: they are never the only sign. */
void drawArrow(Ui::Renderer& tft, int16_t x, int16_t cy, int8_t way, uint16_t ink) {
    if (way == 0) {
        tft.fillRect(x, cy - 1, ARROW_W + 1, 3, ink);
    } else {
        tft.fillTriangle(x, cy + 4 * way, x + ARROW_W, cy + 4 * way, x + ARROW_W / 2, cy - 5 * way, ink);
    }
}

constexpr int8_t NO_ARROW = 2;

/* A row's name on its left and what is said of it on its right, an arrow
 * before that. `cutAt` is where the words may end if all of them do not fit. */
void drawRow(Ui::Renderer& tft, const Rect& r, const char* label, char* words, size_t cutAt, uint16_t labelInk,
             uint16_t ink, uint16_t ground, int8_t way) {
    /* A letter's tail is the last of its 16 rows. On a small panel the row is
     * no taller, so in its middle the tails of "played" lay on its outline.
     * Hindi fills the row from its top, and stays in the middle. */
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2 - (r.h <= LINE && !Lang::tall() ? 1 : 0));
    const int16_t right = static_cast<int16_t>(r.x + r.w - 5);
    /* No ground of their own: it is as tall as the row on a small panel, and
     * would take the row's outline with it. */
    tft.setTextColor(Ui::readOn(labelInk, ground));
    const int16_t labelW = drawCell(tft, label, static_cast<int16_t>(r.x + 5), cy, static_cast<int16_t>(r.w / 2),
                                    ML_DATUM);
    const int16_t room = static_cast<int16_t>(r.w - labelW - (way == NO_ARROW ? 16 : ARROW_W + 24));
    if (cutAt != 0 && tft.textWidth(words, Ui::Type::Text) > room) words[cutAt] = '\0';
    ink = Ui::readOn(ink, ground);
    tft.setTextColor(ink);
    const int16_t wordsW = drawCell(tft, words, right, cy, room, MR_DATUM);
    if (way != NO_ARROW) drawArrow(tft, static_cast<int16_t>(right - wordsW - ARROW_W - 5), cy, way, ink);
}

void drawHeadButton(Ui::Renderer& tft, const Rect& r, const char* label) {
    Ui::drawButton(tft, r, label, Ui::panel(), Ui::outline(), Ui::text());
    /* Its edges again: it is hardly taller than its letters, whose ground took
     * a piece out of them. As lines, because a second outline is a second
     * control to the selector, one with no name. */
    const int16_t in = Ui::cornerRadius();
    for (const int16_t y : {r.y, static_cast<int16_t>(r.y + r.h - 1)}) {
        tft.drawFastHLine(r.x + in, y, r.w - 2 * in, Ui::outline());
    }
}

/* `format`, a translated sentence, put behind what `out` holds. */
void say(char* out, size_t size, const char* format, ...) {
    size_t used = strlen(out);
    if (used != 0 && used + 1 < size) out[used++] = ' ';
    va_list args;
    va_start(args, format);
    vsnprintf(out + used, size - used, format, args);
    va_end(args);
}

/* The game's name standing large, or that there is nothing to do. */
const char* headline(const Tip& tip) {
    if (tip.play != nullptr) return titleOf(tip.play);
    return tip.rule == Rule::Fine ? tr("Nothing to do") : tr("Not enough yet");
}

}  // namespace

const char* ProgressApp::title() const { return "Progress"; }

void ProgressApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_SCORES, "open progress");
    /* The first player who is not the administrator, if there is one. */
    Board& board = host.board();
    player_ = 0;
    while (player_ + 1 < board.playerCount() && board.isAdminProfile(player_)) ++player_;
    if (board.isAdminProfile(player_)) player_ = 0;
    subject_ = NONE;
    showPlayer(host);
}

/* One subject: its record into file_, and this console's games of it into
 * lines_. */
void ProgressApp::read(GameHost& host, uint8_t subject, const uint8_t* subjects) {
    host.playRecordOf(player_, subject, file_);
    lineCount_ = 0;
    for (uint8_t i = 0; i < PLAYABLE_APP_COUNT && lineCount_ < PlayRecord::GAMES; ++i) {
        if (subjects[i] != subject) continue;
        const char* id = APP_REGISTRY[i].id();
        lines_[lineCount_++] = PlayInsight::Line{id, PlayRecord::find(file_, GameVisibility::keyOf(id))};
    }
}

void ProgressApp::showPlayer(GameHost& host) {
    Asked asked{&host.board(), player_};
    today_ = host.today();
    first_ = 0;
    asked_ = false;
    uint8_t subjects[PLAYABLE_APP_COUNT];      // each game asked about once
    for (uint8_t i = 0; i < PLAYABLE_APP_COUNT; ++i) {
        const AppDefinition& app = APP_REGISTRY[i];
        subjects[i] = app.playableHere() ? static_cast<uint8_t>(GameSubjects::of(app.id())) : NONE;
    }
    for (uint8_t s = 0; s < SUBJECTS; ++s) {
        read(host, s, subjects);
        Said& said = said_[s];
        said = Said{};
        said.all = PlayInsight::look(lines_, lineCount_, today_);
        said.tip = PlayInsight::suggest(lines_, lineCount_, today_, offeredTo, &asked);
        const char* hard = said.tip.rule == Rule::Stuck || said.tip.rule == Rule::Harder ? said.tip.game : nullptr;
        const PlayInsight::Line* best = PlayInsight::best(lines_, lineCount_, hard);
        for (uint8_t i = 0; i < lineCount_; ++i) {
            if (&lines_[i] == best) {
                said.best = PlayInsight::countOf(best->game);
                said.bestId = best->id;
            }
            if (lines_[i].id == said.tip.game) said.hard = PlayInsight::hardOf(said.tip, lines_[i].game);
        }
        /* The row says all that was played, Practice at any level with it. */
        said.all.tried = static_cast<uint16_t>(said.all.tried + said.all.besideTried);
        said.all.right = static_cast<uint16_t>(said.all.right + said.all.besideRight);
        if (PlayInsight::before(said.tip, said_[first_].tip)) first_ = s;
    }
    markFullDirty();
}

void ProgressApp::showSubject(GameHost& host, uint8_t subject) {
    subject_ = subject;
    asked_ = false;
    host.board().playSound(Sound::Select);
    markFullDirty();
}

void ProgressApp::ask(GameHost& host) {
    asked_ = !asked_;
    host.board().playSound(Sound::Tap);
    markFullDirty();
}

void ProgressApp::update(GameHost& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;
    Board& board = host.board();
    if (!board.isAdminProfile(board.activeProfile())) return;   // a second lock behind launch()'s
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());

    if (subject_ != NONE) {
        if (gameRect_.w != 0 && gameRect_.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            ask(host);                    // where the game is, and why again
        } else if (leftRect(BACK_W).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            cameFrom_ = subject_;
            showSubject(host, NONE);
        }
        return;
    }

    /* The row or the suggestion a press is in before the button it is near. */
    uint8_t opened = tipRect_.contains(touch.x, touch.y, 0) ? first_ : NONE;
    for (uint8_t s = 0; s < SUBJECTS; ++s) {
        if (rowRect(s, SUBJECTS, foot_, w, h).contains(touch.x, touch.y, 0)) opened = s;
    }
    if (opened != NONE) {
        showSubject(host, opened);
        return;
    }
    if (!tall(h) && whyRect(w).contains(touch.x, touch.y, 2)) {
        ask(host);
        return;
    }
    const uint8_t players = board.playerCount();
    if (players < 2) return;
    const bool back = leftRect(TURN_W).contains(touch.x, touch.y, TOUCH_HIT_SLOP);
    if (!back && !rightRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) return;
    player_ = static_cast<uint8_t>((player_ + (back ? players - 1 : 1)) % players);
    cameFrom_ = NONE;
    board.playSound(Sound::Tap);
    showPlayer(host);
}

void ProgressApp::renderStatic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(tr(title()));
    foot_ = drawFoot(tft);
    if (subject_ == NONE) {
        drawPlayer(host);
    } else {
        drawSubject(host);
    }
}

/* What is always said, at the foot; answers where it begins. */
int16_t ProgressApp::drawFoot(Ui::Renderer& tft) {
    const int16_t w = static_cast<int16_t>(tft.width());
    int16_t y = static_cast<int16_t>(tft.height() - 2);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::readOn(Ui::muted(), Ui::bg()), Ui::bg());
    for (const char* words : {SCORES, NOTE}) {
        if (words == SCORES && (subject_ != NONE || !tall(static_cast<int16_t>(tft.height())))) continue;
        char lines[3][Ui::WRAP_LINE_MAX];
        uint8_t n = Ui::wrapLines(tft, tr(words), static_cast<int16_t>(w - 2 * MARGIN), Ui::Type::Text, lines, 3);
        if (n > 3) n = 3;
        y = static_cast<int16_t>(y - n * LINE);
        for (uint8_t i = 0; i < n; ++i) tft.drawString(lines[i], MARGIN, y + i * LINE, Ui::Type::Text);
    }
    return y;
}

/* What to do, a verb first, then why: two sentences, so that each is
 * translated once. The game is the headline over them. */
void ProgressApp::sentence(GameHost& host, uint8_t subject, char* out, size_t size) const {
    const Tip& tip = said_[subject].tip;
    const char* name = host.board().shownProfileName(player_);
    out[0] = '\0';
    if (asked_ && subject_ == NONE) {
        say(out, size, "%s", tr(SCORES));
        return;
    }
    if (tip.play == nullptr) {
        say(out, size, "%s", tip.rule == Rule::Fine ? tr("Going well.") : tr("A few more visits first."));
        return;
    }
    /* A sentence with no name in it leaves the name it is handed alone. */
    const char* words;
    if (asked_) {
        words = tip.give ? Lang::key("In Profiles, the pencil of %s.") : Lang::key("On the home screen, from A to Z.");
    } else if (tip.give) {
        words = Lang::key("Give it to %s in Profiles.");
    } else {
        words = tip.rule == Rule::Sure ? Lang::key("Try it next.") : Lang::key("Play it together this week.");
    }
    if (!asked_ && !tip.give && tip.practise != 0) {
        say(out, size, tr("Ten minutes in Practice, level %u."), static_cast<unsigned>(tip.practise));
    } else {
        say(out, size, tr(words), name);
    }
    if (asked_) return;

    name = titleOf(tip.game);
    if (tip.rule == Rule::Away) {
        words = Lang::key("A short way back to %s.");
        name = subjectName(subject);
    } else if (tip.rule == Rule::Sure) {
        words = Lang::key("It comes after %s.");
    } else if (tip.rule == Rule::Harder) {
        words = Lang::key("It is hard just now.");
    } else if (tip.why == Why::Itself) {
        say(out, size, tr("Level %u is hard just now."), static_cast<unsigned>(tip.level));
        return;
    } else if (tip.why == Why::Picture) {
        words = Lang::key("It shows %s as a picture.");
    } else if (tip.why == Why::Another) {
        words = Lang::key("It shows %s another way.");
    } else if (tip.play != tip.game) {
        words = Lang::key("Smaller steps towards %s.");
    } else {
        return;
    }
    say(out, size, tr(words), name);
}

void ProgressApp::drawTip(GameHost& host, const Rect& r, uint8_t subject) {
    Ui::Renderer& tft = host.display();
    const Tip& tip = said_[subject].tip;
    char words[200];
    sentence(host, subject, words, sizeof(words));
    char lines[MOST_LINES][Ui::WRAP_LINE_MAX];
    uint8_t n = Ui::wrapLines(tft, words, static_cast<int16_t>(r.w - 2 * INDENT), Ui::Type::Text, lines, MOST_LINES);
    if (n > MOST_LINES) n = MOST_LINES;

    /* The game's name is the stop for the d-pad, so the box is two fills: it
     * is too big for a selector to take for a control. */
    const uint8_t round = Ui::cornerRadius();
    tft.fillRoundRect(r.x, r.y, r.w, r.h, round, Ui::accent());
    tft.fillRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, round, Ui::panel());

    const bool sayScores = subject_ == NONE && asked_;
    const char* big = sayScores ? tr(title()) : headline(tip);
    const bool button = !sayScores && tip.play != nullptr;
    /* The name in Display, unless the words under it need its rows. */
    int16_t bigH = static_cast<int16_t>(BIG + (button ? 2 : 0));
    uint8_t type = Ui::Type::Display;
    if (bigH + n * LINE > r.h - 2 || tft.textWidth(big, type) > r.w - 3 * INDENT) {
        type = Ui::Type::Text;
        bigH = LINE;
    }
    int16_t y = static_cast<int16_t>(r.y + (r.h - bigH - n * LINE) / 2);
    const int16_t x = static_cast<int16_t>(r.x + INDENT);
    const uint16_t ground = button ? Ui::surface() : Ui::panel();
    gameRect_ = Rect{0, 0, 0, 0};
    if (button) {
        gameRect_ = Rect{x, y, static_cast<int16_t>(tft.textWidth(big, type) + 16), static_cast<int16_t>(bigH - 1)};
        tft.fillRoundRect(gameRect_.x, gameRect_.y, gameRect_.w, gameRect_.h, round, ground);
        tft.drawRoundRect(gameRect_.x, gameRect_.y, gameRect_.w, gameRect_.h, round, Ui::accent());
    }
    tft.setTextDatum(ML_DATUM);
    // No ground of their own here either: it would rub out the button's edge.
    tft.setTextColor(Ui::readOn(Ui::accent(), ground));
    tft.drawString(big, x + (button ? 8 : 0), y + bigH / 2, type);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text());
    y = static_cast<int16_t>(y + bigH);
    for (uint8_t i = 0; i < n; ++i) tft.drawString(lines[i], x, y + i * LINE, Ui::Type::Text);
    /* Every pair drawn above the foot is a control, however few there are. */
    Ui::setBoardStops(Rect{0, TIP_Y, static_cast<int16_t>(tft.width()), static_cast<int16_t>(foot_ - TIP_Y)}, true);
}

void ProgressApp::drawPlayer(GameHost& host) {
    Ui::Renderer& tft = host.display();
    Board& board = host.board();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());

    const bool several = board.playerCount() > 1;
    if (several) {
        drawHeadButton(tft, leftRect(TURN_W), "<");
        drawHeadButton(tft, rightRect(w), ">");
    }
    if (!tall(h)) drawHeadButton(tft, whyRect(w), "?");
    tft.setTextColor(Ui::text(), Ui::bg());
    drawCell(tft, board.shownProfileName(player_), static_cast<int16_t>(w / 2), HEAD_Y + HEAD_H / 2,
             static_cast<int16_t>(w - 2 * (w - whyRect(w).x + 4)), MC_DATUM);

    for (uint8_t s = 0; s < SUBJECTS; ++s) {
        const Rect r = rowRect(s, SUBJECTS, foot_, w, h);
        const Said& said = said_[s];
        /* A fill and an outline of one rectangle: a stop for the d-pad. */
        tft.fillRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::surface());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::outline());

        /* Never red: hard is a fact about the questions, not a warning. */
        const bool down = said.tip.rule == Rule::Stuck || said.all.state == State::Harder;
        const bool up = !down && said.all.state == State::Better;
        char words[64];
        wordsFor(said.all, said.tip, words, sizeof(words));
        drawRow(tft, r, subjectName(s), words, 0, Ui::text(), down ? Ui::accent() : up ? Ui::success() : Ui::muted(),
                Ui::surface(), down ? -1 : up ? 1 : said.all.state == State::Same ? 0 : NO_ARROW);
    }
    tipRect_ = tipRect(rowRect(0, SUBJECTS, foot_, w, h).y, w);
    drawTip(host, tipRect_, first_);
    Ui::setPageOn(several ? rightRect(w) : Rect{0, 0, 0, 0});
    Ui::setNextStop(cameFrom_ == NONE && gameRect_.w != 0
                        ? gameRect_
                        : rowRect(cameFrom_ == NONE ? first_ : cameFrom_, SUBJECTS, foot_, w, h));
}

void ProgressApp::drawSubject(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Said& said = said_[subject_];

    drawHeadButton(tft, leftRect(BACK_W), tr("Back"));
    tft.setTextColor(Ui::text(), Ui::bg());
    drawCell(tft, subjectName(subject_), static_cast<int16_t>(w / 2),
             HEAD_Y + HEAD_H / 2, static_cast<int16_t>(w - 2 * (MARGIN + BACK_W + 4)), MC_DATUM);

    const bool stuck = said.tip.rule == Rule::Stuck;
    const bool hard = stuck || said.tip.rule == Rule::Harder;
    const uint8_t rows = static_cast<uint8_t>(1 + hard + (said.bestId != nullptr));
    int16_t top = rowRect(0, rows, foot_, w, h).y;
    if (top - 2 - TIP_Y > TIP_MOST) top = TIP_Y + TIP_MOST + 2;
    const int16_t foot = static_cast<int16_t>(top + 2 + rows * pitch(h));
    drawTip(host, tipRect(top, w), subject_);

    uint8_t row = 0;
    const auto fact = [&](const char* label, const char* game, const View& v, uint8_t level) {
        const Rect r = rowRect(row++, rows, foot, w, h);
        char words[48];
        countFor(v, words, sizeof(words));
        char all[112];
        all[0] = '\0';
        if (game != nullptr) say(all, sizeof(all), "%s,", titleOf(game));
        size_t cutAt = 0;
        if (level != 0) {
            /* The level is what matters; the numbers where there is room. */
            say(all, sizeof(all), tr("Level %u"), static_cast<unsigned>(level));
            cutAt = strlen(all);
        }
        say(all, sizeof(all), level != 0 ? "(%s)" : "%s", words);
        drawRow(tft, r, label, all, cutAt, Ui::muted(), Ui::text(), Ui::bg(), NO_ARROW);
    };
    if (said.bestId != nullptr) fact(tr("Goes well"), said.bestId, said.best, 0);
    if (hard) fact(stuck ? tr("Stuck here") : tr("Hard just now"), said.tip.game, said.hard, said.tip.level);
    /* Without a date there are no weeks to count. */
    fact(today_ != 0 ? tr("Last 4 weeks") : tr("Lately"), nullptr, said.all, 0);
    Ui::setNextStop(gameRect_.w != 0 ? gameRect_ : leftRect(BACK_W));
}
