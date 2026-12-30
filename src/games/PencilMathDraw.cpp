// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "PencilMathGame.h"
#include "PencilMathLayout.h"

#include <string.h>

#include "ui/Lang.h"

using Lang::tr;

/* Every pixel of Pencil Math.
 *
 * The paper is drawn a box at a time. drawCell() paints one box whole --
 * paper, its four grid lines, a rule along its top if it has one, whatever is
 * written in it, a strike, a corner mark, a ring -- so it can be re-run on
 * its own whenever anything about that box changed, and the flow
 * (PencilMathGame.cpp) only has to say WHICH boxes changed (touchStep()). A
 * digit entered repaints two or three boxes, not the paper and never the
 * screen.
 *
 * Colour is the theme's, all of it: the paper is panel(), its squares are
 * outline() -- the hairline every palette holds against its own panel -- the
 * figures are text(), carries and stars success() and warning(), a wrong
 * digit error(), the box being asked for accent(). There is not one RGB565
 * literal in this file, so a theme needs nothing from it. */

namespace {
namespace CC = PencilMathCourse;
namespace CS = PencilMathSheet;
using PencilMathLayout::layoutFor;

/* A small row (carries) is this share of a big one, and never under 12px. */
constexpr int16_t SMALL_PCT = 55;
constexpr int16_t SMALL_MIN = 12;
constexpr int16_t CELL_MAX = 32;

void ring(Ui::Renderer& tft, const Rect& r, uint16_t colour) {
    tft.drawRect(r.x + 2, r.y + 2, r.w - 3, r.h - 3, colour);
    tft.drawRect(r.x + 3, r.y + 3, r.w - 5, r.h - 5, colour);
}

/* The signs are drawn, not typed: the fonts' + and x are small and sit low,
 * and a sign as big as the digits beside it reads as part of the sum. */
void sign(Ui::Renderer& tft, char ch, int16_t cx, int16_t cy, int16_t half, uint16_t ink) {
    switch (ch) {
        case '+':
            tft.fillRect(cx - half, cy - 1, 2 * half + 1, 2, ink);
            tft.fillRect(cx - 1, cy - half, 2, 2 * half + 1, ink);
            return;
        case '-':
            tft.fillRect(cx - half, cy - 1, 2 * half + 1, 2, ink);
            return;
        case 'x':
            for (int16_t t = 0; t <= 1; ++t) {
                tft.drawLine(cx - half + t, cy - half, cx + half + t, cy + half, ink);
                tft.drawLine(cx + half + t, cy - half, cx - half + t, cy + half, ink);
            }
            return;
        case '/':   // dividing, as the sign on the choice screen
            tft.fillRect(cx - half, cy - 1, 2 * half + 1, 2, ink);
            tft.fillCircle(cx, cy - half + 1, 2, ink);
            tft.fillCircle(cx, cy + half - 1, 2, ink);
            return;
        default:
            return;
    }
}

/* A five-pointed star, the reward, in the theme's warning colour. */
void star(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour) {
    static const int8_t OUT[5][2] = {{0, -7}, {7, -2}, {4, 6}, {-4, 6}, {-7, -2}};
    static const int8_t IN[5][2] = {{2, -2}, {3, 1}, {0, 3}, {-3, 1}, {-2, -2}};
    for (uint8_t i = 0; i < 5; ++i) {
        const uint8_t p = static_cast<uint8_t>((i + 4) % 5);
        tft.fillTriangle(cx + OUT[i][0], cy + OUT[i][1], cx + IN[p][0], cy + IN[p][1],
                         cx + IN[i][0], cy + IN[i][1], colour);
        tft.fillTriangle(cx, cy, cx + IN[p][0], cy + IN[p][1], cx + IN[i][0], cy + IN[i][1], colour);
    }
}

void centred(Ui::Renderer& tft, const char* text, int16_t cx, int16_t cy, uint8_t font, uint16_t ink) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink);
    tft.drawString(text, cx, cy, font);
}
}  // namespace

/* ------------------------------------------------------------------ geometry */

/* The squares' size for this sum on this canvas: as big as fits, up to
 * CELL_MAX, every box square except the carry rows, which are shorter. */
void PencilMathGame::measureSheet(int16_t w, int16_t h) {
    const PencilMathLayout::Layout l = layoutFor(w, h);
    uint8_t big = 0, small = 0;
    for (uint8_t r = 0; r < prob_.rows; ++r) {
        if (prob_.row[r].small) ++small;
        else ++big;
    }
    /* One pixel is kept back on each axis for the paper's last line. */
    int16_t b = static_cast<int16_t>((l.sheet.w - 1) / prob_.cols);
    const int16_t byH = static_cast<int16_t>((l.sheet.h - 1) * 100 / (big * 100 + small * SMALL_PCT));
    if (byH < b) b = byH;
    if (b > CELL_MAX) b = CELL_MAX;
    int16_t s = static_cast<int16_t>(b * SMALL_PCT / 100);
    if (s < SMALL_MIN) s = SMALL_MIN;
    while (b > SMALL_MIN && big * b + small * s > l.sheet.h - 1) --b;
    cellW_ = b;
    bigH_ = b;
    smallH_ = s;
    const int16_t totalH = static_cast<int16_t>(big * b + small * s);

    /* The paper fills the whole area in squares of the sum's own size, and
     * the sum sits on its lines in the middle: whole squares across, whole
     * squares above and below. */
    const int16_t across = static_cast<int16_t>((l.sheet.w - 1) / b);
    paperX_ = static_cast<int16_t>(l.sheet.x + (l.sheet.w - 1 - across * b) / 2);
    paperW_ = static_cast<int16_t>(across * b);
    sheetX_ = static_cast<int16_t>(paperX_ + (across - prob_.cols) / 2 * b);
    const int16_t above = static_cast<int16_t>((l.sheet.h - 1 - totalH) / 2 / b);
    const int16_t below = static_cast<int16_t>((l.sheet.h - 1 - totalH - above * b) / b);
    const int16_t spare = static_cast<int16_t>(l.sheet.h - 1 - totalH - (above + below) * b);
    paperY_ = static_cast<int16_t>(l.sheet.y + spare / 2);
    paperH_ = static_cast<int16_t>(totalH + (above + below) * b);
    sheetY_ = static_cast<int16_t>(paperY_ + above * b);
    int16_t y = sheetY_;
    for (uint8_t r = 0; r < prob_.rows; ++r) {
        rowY_[r] = y;
        y = static_cast<int16_t>(y + (prob_.row[r].small ? s : b));
    }
    rowY_[prob_.rows] = y;
}

Rect PencilMathGame::cellRect(uint8_t row, uint8_t col) const {
    return Rect{static_cast<int16_t>(sheetX_ + col * cellW_), rowY_[row], cellW_,
                static_cast<int16_t>(rowY_[row + 1] - rowY_[row])};
}

/* ---------------------------------------------------------------- the paper */

void PencilMathGame::drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col) {
    const Rect r = cellRect(row, col);
    const uint16_t paper = Ui::panel();
    const uint16_t line = Ui::outline();
    const uint16_t ink = Ui::text();
    const uint8_t packed = CS::cell(row, col);
    const CS::Row& spec = prob_.row[row];
    auto ruled = [&](uint8_t rr) {
        return rr < prob_.rows && prob_.row[rr].ruleFrom != CS::NO_CELL &&
               col >= prob_.row[rr].ruleFrom && col <= prob_.row[rr].ruleTo;
    };

    tft.fillRect(r.x + 1, r.y + 1, r.w - 1, r.h - 1, paper);
    tft.drawFastVLine(r.x, r.y, r.h + 1, line);
    tft.drawFastVLine(r.x + r.w, r.y, r.h + 1, line);
    tft.drawFastHLine(r.x, r.y, r.w + 1, line);
    tft.drawFastHLine(r.x, r.y + r.h, r.w + 1, ruled(static_cast<uint8_t>(row + 1)) ? ink : line);
    if (ruled(row)) tft.fillRect(r.x, r.y, r.w + 1, 3, ink);

    /* What is in the box, and what is happening to it. */
    int8_t full = -1, corner = -1;
    bool struck = false, ten = false;
    for (uint8_t i = 0; i < prob_.stepCount; ++i) {
        const CS::Step& s = prob_.steps[i];
        if (s.row == row && s.col == col) {
            if (s.corner) corner = static_cast<int8_t>(i);
            else full = static_cast<int8_t>(i);
        }
        if (cell_[i] == Cell::Empty) continue;
        if (s.strike == packed) struck = true;
        if (s.ten == packed) ten = true;
    }
    const bool asking = (phase_ == Phase::Working || phase_ == Phase::Demo) && step_ < prob_.stepCount;
    const bool here = asking && (full == step_ || corner == step_);
    bool lighted = false;
    if (lit() && step_ < prob_.stepCount) {
        for (uint8_t f = 0; f < 3; ++f) lighted = lighted || prob_.steps[step_].focus[f] == packed;
    }

    /* The box waiting for a digit, on the blink's lit beat: filled three
     * quarters of the way from the paper to the accent -- both the theme's,
     * so it reads on all nine -- with a caret along its foot, the way a text
     * field shows where typing goes. While a wrong digit is in it only the
     * caret blinks: red is not to be read off the accent. */
    if (here && phase_ == Phase::Working && blinkOn_) {
        if (wrong_ == 0xFF) {
            const uint16_t accent = Ui::accent();
            const uint16_t half =
                static_cast<uint16_t>(((paper & 0xF7DE) >> 1) + ((accent & 0xF7DE) >> 1));
            const uint16_t tint =
                static_cast<uint16_t>(((half & 0xF7DE) >> 1) + ((accent & 0xF7DE) >> 1));
            const int16_t top = static_cast<int16_t>(r.y + (ruled(row) ? 3 : 1));
            tft.fillRect(r.x + 1, top, r.w - 1, r.y + r.h - top, tint);
        }
        const int16_t caretH = r.h >= 20 ? 3 : 2;
        if (corner == step_) {
            /* A division's carry goes in the corner, so the caret sits under
             * the corner, where the small digit will be. */
            const int16_t under = static_cast<int16_t>(cellW_ >= 24 && !spec.small ? 19 : 12);
            tft.fillRect(r.x + 3, r.y + under, r.w / 3, caretH, ink);
        } else {
            tft.fillRect(r.x + 6, r.y + r.h - 4 - caretH, r.w - 11, caretH, ink);
        }
    }

    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2 + 1);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2 + 1);
    /* Font 4's digits are about 18px of ink in a 26px line, and drawn without
     * a background they sit in a 22px square with room to spare. */
    const uint8_t bigFont = cellW_ >= 22 ? 4 : 2;
    const uint8_t font = spec.small ? (r.h >= 16 ? 2 : 1) : bigFont;
    const uint8_t markFont = cellW_ >= 24 && !spec.small ? 2 : 1;
    const bool hasMark = corner >= 0 || ten;
    /* A box with a small mark in its corner moves its own digit right, so
     * "3" then "2" reads as 32, the way it is written on paper. */
    const int16_t dx = hasMark ? static_cast<int16_t>(r.w / 7) : 0;
    char text[2] = {0, 0};

    const char fixed = prob_.fixed[row][col];
    if (fixed >= '0' && fixed <= '9') {
        text[0] = fixed;
        centred(tft, text, static_cast<int16_t>(cx + dx), cy, font, struck ? Ui::muted() : ink);
    } else if (fixed == CS::PAD) {
        /* A 0 written in front of a shorter number, in the muted ink: there to
         * be worked with, and plainly not a digit of the number as given. */
        centred(tft, "0", static_cast<int16_t>(cx + dx), cy, font, Ui::muted());
    } else if (fixed == 'r') {
        centred(tft, "r", cx, cy, 2, ink);
    } else if (fixed) {
        sign(tft, fixed, cx, cy, static_cast<int16_t>(r.w / 4), ink);
    }
    if (prob_.bracket == packed) {
        /* A division's bracket, down the left of the dividend's first box to
         * meet the rule over it. */
        tft.fillRect(r.x, r.y, 3, r.h + 1, ink);
    }
    if (struck) {
        for (int16_t t = 0; t <= 1; ++t) {
            tft.drawLine(r.x + 5 + t, r.y + r.h - 5, r.x + r.w - 5 + t, r.y + 5, Ui::error());
        }
    }

    auto colourOf = [&](int8_t i, bool mark) -> uint16_t {
        if (cell_[i] == Cell::Given) return Ui::readOn(Ui::warning(), paper);
        return mark ? Ui::readOn(Ui::success(), paper) : ink;
    };
    if (full >= 0) {
        if (here && phase_ == Phase::Working && wrong_ != 0xFF && full == step_) {
            text[0] = static_cast<char>('0' + wrong_);
            centred(tft, text, cx, cy, font, Ui::readOn(Ui::error(), paper));
        } else if (cell_[full] != Cell::Empty) {
            text[0] = static_cast<char>('0' + prob_.steps[full].digit);
            centred(tft, text, cx, cy, font, colourOf(full, spec.small));
        }
    }
    tft.setTextDatum(TL_DATUM);
    if (corner >= 0) {
        uint16_t c = 0;
        text[0] = 0;
        if (here && phase_ == Phase::Working && wrong_ != 0xFF && corner == step_) {
            text[0] = static_cast<char>('0' + wrong_);
            c = Ui::readOn(Ui::error(), paper);
        } else if (cell_[corner] != Cell::Empty) {
            text[0] = static_cast<char>('0' + prob_.steps[corner].digit);
            c = colourOf(corner, true);
        } else if (ghostCorner_ && ghostCell_ == packed && ghostShown_) {
            /* What is left over, flashing where it will be written. */
            text[0] = static_cast<char>('0' + ghostDigit_);
            c = Ui::readOn(Ui::warning(), paper);
        }
        if (text[0]) {
            tft.setTextColor(c);
            tft.drawString(text, r.x + 3, r.y + 2, markFont);
        }
    } else if (ten) {
        /* The ten a borrow brought, flashing as it arrives, then kept. */
        const bool arriving = ghostCorner_ && ghostCell_ == packed;
        if (!arriving || ghostShown_) {
            tft.setTextColor(Ui::readOn(arriving ? Ui::warning() : Ui::success(), paper));
            tft.drawString("1", r.x + 3, r.y + 2, markFont);
        }
    }

    /* A carry being shown: the 1 of 14 over the next column, flashing, then
     * (out of the last column) in the answer box beside the 4. In the
     * warning colour, not a written digit's, and gone once it is written. */
    if (!ghostCorner_ && ghostCell_ == packed && ghostShown_ && full >= 0 && cell_[full] == Cell::Empty &&
        !(here && wrong_ != 0xFF)) {
        text[0] = static_cast<char>('0' + ghostDigit_);
        centred(tft, text, cx, cy, font, Ui::readOn(Ui::warning(), paper));
    } else if (!ghostCorner_ && ghostCell_ == packed && ghostShown_ && full < 0) {
        text[0] = static_cast<char>('0' + ghostDigit_);
        centred(tft, text, cx, cy, 2, Ui::readOn(Ui::warning(), paper));
    }
    /* The carry row is short and its digits small, so the box the 1 flashes
     * in is ringed as well, on the same beat, or it is too easy to miss. */
    const bool ghostHere = ghostCell_ == packed && ghostShown_ && !here;

    if (here) ring(tft, r, Ui::accent());
    else if (lighted || ghostHere) ring(tft, r, Ui::warning());
}

void PencilMathGame::drawSheet(Ui::Renderer& tft, bool whole) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    measureSheet(w, h);
    if (whole) {
        const PencilMathLayout::Layout l = layoutFor(w, h);
        tft.fillRect(l.sheet.x, l.sheet.y, l.sheet.w, l.sheet.h, Ui::bg());
        tft.fillRect(paperX_, paperY_, paperW_ + 1, paperH_ + 1, Ui::panel());
        /* The squares beyond the sum: every column line top to bottom, the
         * sum's own row lines across the whole sheet, whole squares above
         * and below it. The boxes of the sum paint over their part. */
        const uint16_t line = Ui::outline();
        for (int16_t x = paperX_; x <= paperX_ + paperW_; x = static_cast<int16_t>(x + cellW_)) {
            tft.drawFastVLine(x, paperY_, paperH_ + 1, line);
        }
        for (int16_t y = paperY_; y < sheetY_; y = static_cast<int16_t>(y + cellW_)) {
            tft.drawFastHLine(paperX_, y, paperW_ + 1, line);
        }
        for (uint8_t r = 0; r <= prob_.rows; ++r) tft.drawFastHLine(paperX_, rowY_[r], paperW_ + 1, line);
        for (int16_t y = static_cast<int16_t>(rowY_[prob_.rows] + cellW_); y <= paperY_ + paperH_;
             y = static_cast<int16_t>(y + cellW_)) {
            tft.drawFastHLine(paperX_, y, paperW_ + 1, line);
        }
        for (uint8_t r = 0; r < prob_.rows; ++r) dirtyCells_[r] = 0xFF;
    }
    for (uint8_t r = 0; r < prob_.rows; ++r) {
        if (!dirtyCells_[r]) continue;
        for (uint8_t c = 0; c < prob_.cols; ++c) {
            if (dirtyCells_[r] & (1u << c)) drawCell(tft, r, c);
        }
        dirtyCells_[r] = 0;
    }
    for (uint8_t r = prob_.rows; r < CS::MAX_ROWS; ++r) dirtyCells_[r] = 0;
}

/* ------------------------------------------------------- around the paper */

void PencilMathGame::drawHeader(Ui::Renderer& tft) {
    const int16_t w = static_cast<int16_t>(tft.width());
    const PencilMathLayout::Layout l = layoutFor(w, static_cast<int16_t>(tft.height()));
    tft.fillRect(0, PencilMathLayout::HEADER_Y, w, PencilMathLayout::HEADER_H + Ui::BUTTON_SHADOW_DY,
                 Ui::bg());

    char label[CC::TEXT_ROOM * 24];
    snprintf(label, sizeof(label), tr("%s L%u"), tr(CC::opName(op_)), static_cast<unsigned>(level()));
    const uint16_t chipFill = Ui::tileFill(static_cast<uint8_t>(op_));
    Ui::drawButton(tft, l.chip, label, chipFill, Ui::outline(), Ui::onFill(chipFill), false, 2);
    Ui::drawButton(tft, l.hint, CC::taught(level()) ? tr("Show me") : tr("Hint"), Ui::accent(),
                   Ui::outline(), Ui::onFill(Ui::accent()), false, Ui::Type::Text);

    char count[8];
    snprintf(count, sizeof(count), "%u", static_cast<unsigned>(stars_));
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    const int16_t cy = static_cast<int16_t>(l.chip.y + l.chip.h / 2);
    tft.drawString(count, l.starsRight, cy + 1, 2);
    const int16_t starX = static_cast<int16_t>(l.starsRight - tft.textWidth(count, 2) - 10);
    star(tft, starX, cy, Ui::warning());
    tft.setTextDatum(TL_DATUM);

    /* A step is a sum with every box right first time. The dots stand between
     * the chip and the star; upright they have the row under the chip. */
    const Rect& c = l.chip;
    const int16_t right = static_cast<int16_t>(c.x + c.w + Ui::BUTTON_SHADOW_DX + 5);
    goal_.forget();
    goal_.draw(tft, ladder_, announce_ && phase_ == Phase::Solved,
               l.tall ? Rect{static_cast<int16_t>(c.x + 2), static_cast<int16_t>(c.y + c.h + Ui::BUTTON_SHADOW_DY + 1),
                             c.w, 9}
                      : Rect{right, static_cast<int16_t>(cy - 5), static_cast<int16_t>(starX - 9 - right), 10});
}

void PencilMathGame::drawKeys(Ui::Renderer& tft) {
    const PencilMathLayout::Layout l = layoutFor(static_cast<int16_t>(tft.width()),
                                              static_cast<int16_t>(tft.height()));
    char label[2] = {0, 0};
    const uint16_t fill = Ui::accent();
    for (uint8_t d = 0; d <= 9; ++d) {
        label[0] = static_cast<char>('0' + d);
        Ui::drawButton(tft, PencilMathLayout::keyRect(l, d), label, fill, Ui::outline(), Ui::onFill(fill),
                       false, 4);
    }
}

void PencilMathGame::drawStrip(Ui::Renderer& tft) {
    const PencilMathLayout::Layout l = layoutFor(static_cast<int16_t>(tft.width()),
                                              static_cast<int16_t>(tft.height()));
    Rect r = l.strip;
    /* Two lines of tall letters are two rows more than the strip (issue 436);
     * there are that many free under it, both ways up. */
    r.h = max<int16_t>(r.h, 2 * Lang::lineHeight(Ui::Type::Text));
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());

    char sum[CC::TEXT_ROOM * 40];
    if (prob_.op == PencilMathSheet::Op::Div && prob_.remainder) {
        /* "r" is the remainder's word, so the whole line is translated. */
        snprintf(sum, sizeof(sum), tr("%lu / %lu = %lu r %u"), static_cast<unsigned long>(prob_.a),
                 static_cast<unsigned long>(prob_.b), static_cast<unsigned long>(prob_.result),
                 static_cast<unsigned>(prob_.remainder));
    } else {
        snprintf(sum, sizeof(sum), "%lu %c %lu = %lu", static_cast<unsigned long>(prob_.a),
                 CC::opSymbol(prob_.op), static_cast<unsigned long>(prob_.b),
                 static_cast<unsigned long>(prob_.result));
    }
    /* Every buffer here holds translated text: TEXT_ROOM times the English. */
    char words[CC::TEXT_ROOM * CC::HINT_MAX];
    words[0] = 0;
    if (step_ < prob_.stepCount) {
        if (phase_ == Phase::Demo || phase_ == Phase::Shown) {
            CC::working(prob_.steps[step_], words, sizeof(words), Lang::tr);
        } else {
            CC::prompt(prob_.steps[step_], words, sizeof(words), Lang::tr);
        }
    }

    char text[CC::TEXT_ROOM * (CC::HINT_MAX + CC::LEVEL_LINE_MAX + 48)];
    uint16_t colour = Ui::text();
    char head[CC::TEXT_ROOM * (CC::LEVEL_LINE_MAX + 2)] = {0};
    if (banner_) {
        CC::levelLine(op_, prob_.level, head, sizeof(head), Lang::tr);
        strncat(head, ". ", sizeof(head) - strlen(head) - 1);
    }
    switch (phase_) {
        case Phase::Demo:
            snprintf(text, sizeof(text), tr("%sWatch: %s"), head, words);
            break;
        case Phase::DemoDone:
            snprintf(text, sizeof(text), "%s", tr("That is how. Your turn now: tap for a sum of your own."));
            colour = Ui::success();
            break;
        case Phase::Shown:
            snprintf(text, sizeof(text), tr("%s Tap to go on."), words);
            colour = Ui::warning();
            break;
        case Phase::Solved:
            if (misses_ == 0) {
                snprintf(text, sizeof(text), tr("Right! A star. %s. Tap for the next."), sum);
                colour = Ui::success();
            } else {
                snprintf(text, sizeof(text), tr("%s. Every box right first time wins a star."), sum);
                colour = Ui::warning();
            }
            break;
        default:
            if (tensTyped_ && step_ < prob_.stepCount) {
                /* The 1 of 14 typed where the 4 goes: say why, and where the
                 * 1 goes instead. */
                const unsigned total = CC::columnTotal(prob_.steps[step_]);
                snprintf(text, sizeof(text),
                         tr("%u has two digits, and a box holds one. Write the %u here: the %u is carried."),
                         total, total % 10, total / 10);
                colour = Ui::warning();
            } else if (tries_ > 0) {
                if (lit()) snprintf(text, sizeof(text), tr("Not %u. %s"), static_cast<unsigned>(wrong_), words);
                else snprintf(text, sizeof(text), tr("Not %u. Try again, or tap Hint."), static_cast<unsigned>(wrong_));
                colour = Ui::error();
            } else if (lit()) {
                /* Before the first digit of a column that makes ten or more,
                 * on a taught level: one digit to a box, said up front. */
                const bool twoDigits =
                    step_ < prob_.stepCount && CC::columnTotal(prob_.steps[step_]) >= 10;
                if (twoDigits) snprintf(text, sizeof(text), tr("%s%s. One digit to a box."), head, words);
                else snprintf(text, sizeof(text), "%s%s", head, words);
            } else {
                snprintf(text, sizeof(text), tr("%sFill in the blinking box."), head);
                colour = Ui::muted();
            }
            break;
    }

    /* Two lines of font 2 when it fits; a long one drops to three of font 1
     * rather than lose its end. */
    char lines[3][Ui::WRAP_LINE_MAX];
    uint8_t font = 2;
    int16_t lineH = max<int16_t>(16, Lang::lineHeight(Ui::Type::Text));
    uint8_t n = Ui::wrapLines(tft, text, r.w, 2, lines, 3);
    if (n > 2) {
        font = 1;
        lineH = max<int16_t>(11, Lang::lineHeight(Ui::Type::Caption));
        n = Ui::wrapLines(tft, text, r.w, 1, lines, 3);
    }
    const uint8_t shown = n > 3 ? 3 : n;
    const int16_t top = static_cast<int16_t>(r.y + (r.h - shown * lineH) / 2 + Lang::above(font));
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], static_cast<int16_t>(r.x + r.w / 2),
                       static_cast<int16_t>(top + i * lineH), font);
    }
    tft.setTextDatum(TL_DATUM);
}

/* The choice of sum: four tiles in the launcher's own fills, each with its
 * sign drawn large, its name, and the player's level in it -- beside the
 * name on a wide short tile, under it on a tall one. */
void PencilMathGame::drawPicker(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const PencilMathLayout::Layout l = layoutFor(w, static_cast<int16_t>(tft.height()));
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(tr("What shall we work on?"), w / 2, PencilMathLayout::HEADER_Y + 4, Ui::Type::Text);
    for (uint8_t o = 0; o < CS::OP_COUNT; ++o) {
        const Rect r = PencilMathLayout::pickRect(l, o);
        const uint16_t fill = Ui::tileFill(o);
        const uint16_t onInk = Ui::onFill(fill);
        Ui::drawButton(tft, r, "", fill, Ui::outline(), onInk, false, 2);
        const CS::Op op = static_cast<CS::Op>(o);
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        sign(tft, CC::opSymbol(op), static_cast<int16_t>(r.x + 20), cy, 9, onInk);
        const int16_t tx = static_cast<int16_t>(r.x + 40);
        char sub[CC::TEXT_ROOM * 24];
        snprintf(sub, sizeof(sub), tr("Level %u of %u"), static_cast<unsigned>(levels_[o]),
                 static_cast<unsigned>(CC::levelCount(op)));
        const bool twoLines = r.h >= 50;
        tft.setTextColor(onInk);
        tft.setTextDatum(twoLines ? BL_DATUM : ML_DATUM);
        tft.drawString(tr(CC::opName(op)), tx, static_cast<int16_t>(twoLines ? cy + 4 : cy + 1), Ui::Type::Display);
        tft.setTextColor(Ui::onFillSoft(fill));
        tft.setTextDatum(twoLines ? TL_DATUM : MR_DATUM);
        tft.drawString(sub, twoLines ? tx : static_cast<int16_t>(r.x + r.w - 12),
                       static_cast<int16_t>(twoLines ? cy + 6 : cy + 1), 2);
    }
    tft.setTextDatum(TL_DATUM);
}

/* ------------------------------------------------------------------ render */

void PencilMathGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnSheet_ = false;
    drawnKeys_ = false;
    drawnStrip_ = false;
    drawnHeader_ = false;
    drawnPicker_ = false;
}

void PencilMathGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (phase_ == Phase::Pick) {
        if (!drawnPicker_) {
            drawPicker(host);
            drawnPicker_ = true;
        }
        return;
    }
    if (!drawnHeader_) {
        drawHeader(tft);
        drawnHeader_ = true;
    }
    if (!drawnKeys_) {
        drawKeys(tft);
        drawnKeys_ = true;
    }
    drawSheet(tft, !drawnSheet_);
    drawnSheet_ = true;
    if (!drawnStrip_) {
        drawStrip(tft);
        drawnStrip_ = true;
    }
}
