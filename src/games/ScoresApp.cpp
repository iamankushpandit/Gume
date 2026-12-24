// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ScoresApp.h"
#include "ScoresLayout.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/LangText.h"

using Lang::tr;

const char* ScoresApp::title() const { return "Scores"; }

void ScoresApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_SCORES, "open scores");
    page_ = 0;
    activeTab_ = Tab::Mine;
    practiceOpen_ = -1;
    buildDeviceTable(host);
#if GUME_CARD_GAMES
    CardScores::read(host.board(), card_);
#endif
    markFullDirty();
}

namespace {
using namespace ScoresLayout;
constexpr int16_t SCORES_ROWS_TOP = ROWS_TOP;
constexpr int16_t SCORES_FOOTER_H = FOOTER_H;
constexpr int16_t SCORES_MARGIN = MARGIN;
constexpr int16_t SCORES_VALUE_W = VALUE_W;
using ScoreColumns = Columns;
inline ScoreColumns scoreColumns(const Rect& r) { return columns(r); }

const char* const TAB_LABELS[] = {Lang::key("Mine"), Lang::key("Device"), Lang::key("Practice")};
constexpr int16_t TAB_PAD = 16;   // label to tab edge, both sides together
constexpr int16_t TAB_GAP = 6;
}  // namespace

/* Rows share the height between the tabs and the footer, but never get
 * tighter than the 30px pitch this screen was designed with -- so 320x240
 * yields exactly the old 56 + row * 30, and a taller panel spends its extra
 * height on taller rows, which are also easier to hit. */
Rect ScoresApp::rowRect(uint8_t row, int16_t screenW, int16_t screenH) const {
    const int16_t footerY = static_cast<int16_t>(screenH - SCORES_FOOTER_H);
    const int16_t avail = static_cast<int16_t>(footerY - SCORES_ROWS_TOP - 4);
    int16_t pitch = static_cast<int16_t>(avail / ROWS_PER_PAGE);
    if (pitch < 30) {
        pitch = 30;
    }
    return Rect{SCORES_MARGIN,
                static_cast<int16_t>(SCORES_ROWS_TOP + row * pitch),
                static_cast<int16_t>(screenW - SCORES_MARGIN * 2),
                static_cast<int16_t>(pitch - 2)};
}
/* Mine and Device were 64 and 80 wide, typed in; a third tab at that rate
 * ran off a 240px portrait panel. Measured, the three take under 200px. */
Rect ScoresApp::tabRect(uint8_t tab, Ui::Renderer& tft) const {
    int16_t x = SCORES_MARGIN;
    for (uint8_t i = 0; i < tab; ++i) {
        x = static_cast<int16_t>(x + tft.textWidth(tr(TAB_LABELS[i]), Ui::Type::Text) + TAB_PAD + TAB_GAP);
    }
    return Rect{x, 34, static_cast<int16_t>(tft.textWidth(tr(TAB_LABELS[tab]), Ui::Type::Text) + TAB_PAD), 18};
}

/* The room on the tab row to the right of the tabs, out to the margin.
 *
 * The player's name (Mine) and the one-player note (Device) used to sit at
 * y = 60, and the column headings at y = 64 -- inside row 0, which starts at
 * SCORES_ROWS_TOP and is drawn after them, so on every board and in both
 * orientations the row covered all three. There is no height to give them:
 * five rows fill exactly what lies between the tabs and the footer at
 * 320x240. The tab row has width to spare, so they live there, derived from
 * the tabs' own rects so the two cannot overlap. */
Rect ScoresApp::tabRowNoteRect(Ui::Renderer& tft, int16_t screenW) const {
    const Rect tabs = tabRect(TAB_COUNT - 1, tft);
    const int16_t x = static_cast<int16_t>(tabs.x + tabs.w + SCORES_MARGIN);
    const int16_t w = static_cast<int16_t>(screenW - SCORES_MARGIN - x);
    return Rect{x, tabs.y, w > 0 ? w : static_cast<int16_t>(0), tabs.h};
}

/* Right-aligned in that room, and either whole or not at all: font 2 when the
 * caller allows it and it fits, font 1 when that fits. On a 240px portrait
 * panel the third tab leaves too little room for most names, and a name that
 * does not fit is left out rather than cut. A sentence that fits neither is
 * left out rather than cut mid-word. */
void ScoresApp::drawTabRowNote(Ui::Renderer& tft, const char* text, bool tryLargeFont,
                               int16_t screenW) const {
    const Rect room = tabRowNoteRect(tft, screenW);
    uint8_t font = 0;
    if (tryLargeFont && tft.textWidth(text, Ui::Type::Text) <= room.w) {
        font = 2;
    } else if (tft.textWidth(text, Ui::Type::Caption) <= room.w) {
        font = 1;
    }
    if (font == 0) {
        return;
    }
    tft.setTextDatum(MR_DATUM);
    tft.drawString(text, room.x + room.w, room.y + room.h / 2, font);
    tft.setTextDatum(TL_DATUM);
}

/* Prev and Next hug the edges, Switch is centred between them. The fractions
 * are the old widths over 320, so the original board keeps 88 / 112 / 88 at
 * x = 8 / 104 / 224 exactly. */
Rect ScoresApp::prevRect(int16_t screenW, int16_t screenH) const {
    return Rect{SCORES_MARGIN, static_cast<int16_t>(screenH - SCORES_FOOTER_H),
                static_cast<int16_t>(screenW * 0.275f), 26};
}
Rect ScoresApp::switchRect(int16_t screenW, int16_t screenH) const {
    const int16_t w = static_cast<int16_t>(screenW * 0.35f);
    return Rect{static_cast<int16_t>((screenW - w) / 2),
                static_cast<int16_t>(screenH - SCORES_FOOTER_H), w, 26};
}
Rect ScoresApp::nextRect(int16_t screenW, int16_t screenH) const {
    const int16_t w = static_cast<int16_t>(screenW * 0.275f);
    return Rect{static_cast<int16_t>(screenW - SCORES_MARGIN - w),
                static_cast<int16_t>(screenH - SCORES_FOOTER_H), w, 26};
}

uint8_t ScoresApp::playedCount(GameHost& host) const {
    uint8_t n = 0;
    for (uint8_t i = 0; i < playableHereCount(); ++i) {
        const AppScoreInfo* score = playableHereAt(i).score();
        if (score != nullptr && host.board().hasScore(score->bestKey)) {
            ++n;
        }
    }
#if GUME_CARD_GAMES
    n = static_cast<uint8_t>(n + card_.count);
#endif
    return n;
}

uint8_t ScoresApp::deviceRowCount() const {
    return deviceRowCount_;
}

void ScoresApp::buildDeviceTable(GameHost& host) {
    Board& board = host.board();
    deviceRowCount_ = 0;

    // Cache holder names to avoid repeated String allocations
    for (uint8_t i = 0; i < board.playerCount(); ++i) {
        LangText::copy(holderNames_[i], sizeof(holderNames_[i]), board.shownProfileName(i));
    }
    namesIn_ = Lang::current();

    // Build device best rows: one per game anyone has played
    for (uint8_t appIdx = 0; appIdx < playableHereCount(); ++appIdx) {
        const AppDefinition& app = playableHereAt(appIdx);
        const AppScoreInfo* score = app.score();
        if (score == nullptr) {
            continue;
        }

        bool anyPlayed = false;
        uint32_t bestValue = 0;
        uint8_t bestHolder = 0xFF;

        // Check all profiles (0 to playerCount-1, excluding Guest at GUEST_INDEX)
        for (uint8_t profileIdx = 0; profileIdx < board.playerCount(); ++profileIdx) {
            if (!board.hasScoreFor(profileIdx, score->bestKey)) continue;

            anyPlayed = true;
            uint32_t profileScore = board.scoreFor(profileIdx, score->bestKey, 0);

            // Determine if this is better than the current best
            bool isBetter = false;
            if (bestHolder == 0xFF) {
                // First score found
                isBetter = true;
            } else if (score->lowerIsBetter) {
                // Smaller is better
                isBetter = (profileScore < bestValue);
            } else {
                // Larger is better
                isBetter = (profileScore > bestValue);
            }

            if (isBetter) {
                bestValue = profileScore;
                bestHolder = profileIdx;
            }
        }

        if (anyPlayed && deviceRowCount_ < MAX_DEVICE_ROWS) {
            deviceRows_[deviceRowCount_].catalogIndex = appIdx;
            deviceRows_[deviceRowCount_].value = bestValue;
            deviceRows_[deviceRowCount_].holder = bestHolder;
            deviceRowCount_++;
        }
    }

    deviceStale_ = false;
}

void ScoresApp::update(GameHost& host, const TouchPoint& touch) {
    if (practiceScan_ != SCAN_DONE) {
        practiceScanStep(host);
    }
    if (!touch.justPressed) return;
    if (!host.requireCapability(APP_CAP_SCORES, "view scores")) {
        return;
    }

    const int16_t sW = static_cast<int16_t>(host.display().width());
    const int16_t sH = static_cast<int16_t>(host.display().height());

    // Tab switching
    for (uint8_t t = 0; t < TAB_COUNT; ++t) {
        if (!tabRect(t, host.display()).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        if (activeTab_ != static_cast<Tab>(t) ||
            (t == Tab::Practice && practiceOpen_ >= 0)) {
            activeTab_ = static_cast<Tab>(t);
            page_ = 0;
            if (activeTab_ == Tab::Device && deviceStale_) {
                buildDeviceTable(host);
            }
            if (activeTab_ == Tab::Practice) {
                buildPracticeTable(host);
            }
            markFullDirty();
        }
        return;
    }

    if (activeTab_ == Tab::Practice) {
        updatePractice(host, touch, sW, sH);
        return;
    }

    // Paging and switching
    if (activeTab_ == Tab::Mine) {
        const uint8_t total = playedCount(host);
        const uint8_t pages = max<uint8_t>(1, (total + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);

        if (prevRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ > 0) {
            --page_; markFullDirty(); return;
        }
        if (nextRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ + 1 < pages) {
            ++page_; markFullDirty(); return;
        }
    } else {
        const uint8_t total = deviceRowCount_;
        const uint8_t pages = max<uint8_t>(1, (total + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);

        if (prevRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ > 0) {
            --page_; markFullDirty(); return;
        }
        if (nextRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ + 1 < pages) {
            ++page_; markFullDirty(); return;
        }
    }

    if (switchRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        host.openProfiles();
        return;
    }
}

void ScoresApp::render(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t sW = static_cast<int16_t>(tft.width());
    const int16_t sH = static_cast<int16_t>(tft.height());
    /* An unnamed player's "Player 2" is kept with the table. */
    if (namesIn_ != Lang::current()) buildDeviceTable(host);
    Ui::clear(tft);
    Ui::drawTopBar(host.board(), title());

    // Draw tab strip
    if (needsFullRender()) {
        for (uint8_t t = 0; t < TAB_COUNT; ++t) {
            Ui::drawTab(tft, tabRect(t, tft), tr(TAB_LABELS[t]), activeTab_ == t);
        }
        const Rect first = tabRect(0, tft);
        const Rect last = tabRect(TAB_COUNT - 1, tft);
        Ui::drawTabBaseline(tft, first.y + first.h, first.x, last.x + last.w,
                            tabRect(activeTab_, tft));
    }

    if (activeTab_ == Tab::Practice) {
        if (practiceOpen_ < 0) {
            renderPracticeList(host, tft, sW, sH);
        } else {
            renderPracticeDetail(tft, sW, sH);
        }
    } else if (activeTab_ == Tab::Mine) {
        // Mine tab: current player's scores
        /* No column headings: best is drawn in success and worst in muted,
         * and a game where lower is better says so in its row. */
        tft.setTextColor(Ui::text(), Ui::bg());
        drawTabRowNote(tft, board.shownProfileName(board.activeProfile()), true, sW);

        const uint8_t total = playedCount(host);
        if (total == 0) {
            Ui::drawLabel(tft, Rect{static_cast<int16_t>(sW * 0.0625f), static_cast<int16_t>(sH * 0.458f), static_cast<int16_t>(sW * 0.875f), 20},
                          tr("No games played yet"), Ui::muted(), Ui::Type::Text, Align::Center);
        }

        // Walk the catalog, skipping games this player has not played.
        uint8_t seen = 0;
        uint8_t drawn = 0;
        const uint8_t first = static_cast<uint8_t>(page_ * ROWS_PER_PAGE);
        for (uint8_t i = 0; i < playableHereCount() && drawn < ROWS_PER_PAGE; ++i) {
            const AppDefinition& app = playableHereAt(i);
            const AppScoreInfo* score = app.score();
            if (score == nullptr || !board.hasScore(score->bestKey)) continue;
            if (seen++ < first) continue;

            const Rect r = rowRect(drawn++, sW, sH);
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());

            const ScoreColumns col = scoreColumns(r);

            /* Fitted to the room left beside the numbers. A game name is the
             * one thing here that can be shortened without becoming untrue. */
            tft.setTextColor(Ui::text(), Ui::surface());
            tft.setTextDatum(ML_DATUM);
            tft.drawString(Ui::fitted(tft, tr(score->label), col.labelMaxW, Ui::Type::Text),
                           r.x + 8, r.y + r.h / 2, Ui::Type::Text);

            const uint32_t best  = board.getScore(score->bestKey, 0);
            const uint32_t worst = board.worstScore(score->bestKey, best);

            tft.setTextDatum(MR_DATUM);
            tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
            char value[48];
            const char* unit = tr(score->unit);
            snprintf(value, sizeof(value), "%u%s", best, unit);
            tft.drawString(value, col.firstRight, r.y + r.h / 2, Ui::Type::Text);
            if (col.showSecond) {
                tft.setTextColor(Ui::muted(), Ui::surface());
                snprintf(value, sizeof(value), "%u%s", worst, unit);
                tft.drawString(value, col.secondRight, r.y + r.h / 2, Ui::Type::Text);
            }

            /* In the gap between the name and the best value, measured from
             * both. It was at a typed-in r.x + 100, which ran under a value
             * as wide as "35moves". The longest wording that fits whole is
             * drawn, or none: the name and the numbers are the ones that
             * have to win. */
            if (score->lowerIsBetter) {
                snprintf(value, sizeof(value), "%u%s", best, unit);
                /* The name as drawn: fitted() never returns one wider than
                 * labelMaxW, so the shorter of the two is its width. */
                const int16_t nameW = min<int16_t>(tft.textWidth(tr(score->label), Ui::Type::Text),
                                                   col.labelMaxW);
                const int16_t gapLeft = static_cast<int16_t>(r.x + 8 + nameW + 6);
                const int16_t gapRight = static_cast<int16_t>(
                    col.firstRight - tft.textWidth(value, Ui::Type::Text) - 6);
                const char* const NOTES[] = {tr("lower is better"), tr("lower wins")};
                for (const char* note : NOTES) {
                    if (tft.textWidth(note, Ui::Type::Caption) <= gapRight - gapLeft) {
                        tft.setTextColor(Ui::muted(), Ui::surface());
                        tft.setTextDatum(MR_DATUM);
                        tft.drawString(note, gapRight, r.y + r.h / 2, Ui::Type::Caption);
                        break;
                    }
                }
            }
        }
#if GUME_CARD_GAMES
        /* Then the card's games: their name as the card gives it, and the
         * one number a card game keeps. */
        for (uint8_t i = 0; i < card_.count && drawn < ROWS_PER_PAGE; ++i) {
            if (seen++ < first) continue;
            const Rect r = rowRect(drawn++, sW, sH);
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
            const ScoreColumns col = scoreColumns(r);
            tft.setTextColor(Ui::text(), Ui::surface());
            tft.setTextDatum(ML_DATUM);
            tft.drawString(Ui::fitted(tft, card_.rows[i].title, col.labelMaxW, Ui::Type::Text), r.x + 8, r.y + r.h / 2, Ui::Type::Text);
            char value[16];
            snprintf(value, sizeof(value), "%u", static_cast<unsigned>(card_.rows[i].best));
            tft.setTextDatum(MR_DATUM);
            tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
            tft.drawString(value, col.firstRight, r.y + r.h / 2, Ui::Type::Text);
        }
#endif

        const uint8_t pages = max<uint8_t>(1, (total + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
        const bool canPrev = page_ > 0;
        const bool canNext = page_ + 1 < pages;
        Ui::drawPagerButton(tft, prevRect(sW, sH), tr("Prev"), canPrev);
        Ui::drawButton(tft, switchRect(sW, sH), tr("Switch player"), Ui::accent(),
                       Ui::outline(), Ui::onFill(Ui::accent()), false, Ui::Type::Text);
        Ui::drawPagerButton(tft, nextRect(sW, sH), tr("Next"), canNext);
    } else {
        // Device tab: device-wide best
        const uint8_t playerCount = board.playerCount();

        if (needsFullRender()) {
            if (playerCount == 1) {
                // Only one player, explain the situation
                tft.setTextColor(Ui::muted(), Ui::bg());
                drawTabRowNote(tft, tr("Add a player to compete"), false, sW);
            }
        }

        const uint8_t total = deviceRowCount_;
        if (total == 0) {
            Ui::drawLabel(tft, Rect{static_cast<int16_t>(sW * 0.0625f), static_cast<int16_t>(sH * 0.458f), static_cast<int16_t>(sW * 0.875f), 20},
                          tr("No games played yet"), Ui::muted(), Ui::Type::Text, Align::Center);
        } else {
            uint8_t drawn = 0;
            const uint8_t first = static_cast<uint8_t>(page_ * ROWS_PER_PAGE);
            for (uint8_t i = first; i < deviceRowCount_ && drawn < ROWS_PER_PAGE; ++i) {
                const DeviceBest& db = deviceRows_[i];
                const AppScoreInfo* score = playableAppAt(db.catalogIndex).score();
                if (score == nullptr) {
                    continue;
                }

                const Rect r = rowRect(drawn++, sW, sH);
                tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
                tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());

                const ScoreColumns col = scoreColumns(r);

                // Game label, fitted to what the value columns leave it.
                tft.setTextColor(Ui::text(), Ui::surface());
                tft.setTextDatum(ML_DATUM);
                tft.drawString(Ui::fitted(tft, tr(score->label), col.labelMaxW, Ui::Type::Text),
                               r.x + 8, r.y + r.h / 2, Ui::Type::Text);

                // Device best, in the first column.
                char scoreStr[48];
                snprintf(scoreStr, sizeof(scoreStr), "%u%s", db.value, tr(score->unit));
                tft.setTextDatum(MR_DATUM);
                tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
                tft.drawString(scoreStr, col.firstRight, r.y + r.h / 2, Ui::Type::Text);

                /* Who holds it, in the second -- the theme's warning colour
                 * when it is this player. It was a fixed gold, which vanished
                 * on the light themes' cards.
                 * On a panel with room for only one column the score stays and
                 * the name goes: a record with no holder is still a record,
                 * but a holder with no number says nothing at all. */
                if (col.showSecond && db.holder < Board::MAX_PLAYERS) {
                    uint16_t holderColor = (board.activeProfile() == db.holder)
                        ? Ui::warning()
                        : Ui::muted();
                    tft.setTextColor(Ui::readOn(holderColor, Ui::surface()), Ui::surface());
                    tft.setTextDatum(MR_DATUM);
                    tft.drawString(Ui::fitted(tft, holderNames_[db.holder],
                                              SCORES_VALUE_W, Ui::Type::Text),
                                   col.secondRight, r.y + r.h / 2, Ui::Type::Text);
                }
            }
        }

        const uint8_t pages = max<uint8_t>(1, (total + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
        const bool canPrev = page_ > 0;
        const bool canNext = page_ + 1 < pages;
        Ui::drawPagerButton(tft, prevRect(sW, sH), tr("Prev"), canPrev);
        Ui::drawButton(tft, switchRect(sW, sH), tr("Switch player"), Ui::accent(),
                       Ui::outline(), Ui::onFill(Ui::accent()), false, Ui::Type::Text);
        Ui::drawPagerButton(tft, nextRect(sW, sH), tr("Next"), canNext);
    }

    tft.setTextDatum(TL_DATUM);
}
