// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicroPolyGame.h"
#include "engine/Entropy.h"
#include "ui/Lang.h"

using Lang::tr;

/* Deals with a computer player: the sheet that takes the board's place while
 * a deal is haggled over, its input and its drawing. What the computer thinks
 * of an offer is MicroPolyDeal, pure and host-tested; this file only asks it.
 *
 * The sheet opens from a street's card (the secondary button says Deal) on
 * the player's own turn, in a game on this console. Opening and closing it
 * are whole repaints -- the board and the sheet share no pixel -- and inside
 * it each part repaints alone (`dealParts_`). */

namespace {
namespace D = Mp::Deal;

constexpr Rect PARTNER_RECT{6, 34, 196, 26};
constexpr Rect GIVE_RECT{6, 66, 150, 48};
constexpr Rect GET_RECT{164, 66, 150, 48};
constexpr int16_t MONEY_Y = 120;
constexpr int16_t MONEY_H = 28;
constexpr Rect LESS_BIG{6, MONEY_Y, 40, MONEY_H};
constexpr Rect LESS{50, MONEY_Y, 40, MONEY_H};
constexpr Rect MONEY_TEXT{94, MONEY_Y, 132, MONEY_H};
constexpr Rect MORE{230, MONEY_Y, 40, MONEY_H};
constexpr Rect MORE_BIG{274, MONEY_Y, 40, MONEY_H};
constexpr Rect REPLY_RECT{6, 154, 308, 38};
constexpr Rect BACK_RECT{6, 200, 92, 28};
constexpr Rect OFFER_RECT{104, 200, 100, 28};
constexpr Rect AGREE_RECT{210, 200, 104 - Ui::BUTTON_SHADOW_DX, 28};
static_assert(AGREE_RECT.y + AGREE_RECT.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "the deal's buttons fall off the canvas");
static_assert(REPLY_RECT.y + REPLY_RECT.h < BACK_RECT.y, "the reply runs into the buttons");
static_assert(MONEY_Y + MONEY_H + Ui::BUTTON_SHADOW_DY < REPLY_RECT.y, "the money runs into the reply");

enum Part : uint8_t {
    PART_PARTNER = 1, PART_GIVE = 2, PART_GET = 4, PART_MONEY = 8, PART_REPLY = 16, PART_BUTTONS = 32
};

/* The lobby's third chip, beside the two lengths. */
constexpr Rect TEMPER_RECT{214, 94, 96, 26};

constexpr uint8_t TEMPER_MAGIC = 0xD7;
struct TemperBlob {
    uint8_t magic;
    uint8_t temper;
};

uint32_t turnKey(const Mp::State& s) {
    return (static_cast<uint32_t>(s.rolls) << 3) | s.turn;
}

/* "$120", or "$1,250". */
void money(char* out, size_t n, int32_t m) {
    if (m >= 1000) {
        snprintf(out, n, "$%ld,%03ld", static_cast<long>(m / 1000), static_cast<long>(m % 1000));
    } else {
        snprintf(out, n, "$%ld", static_cast<long>(m));
    }
}
}   // namespace

Rect MicroPolyGame::temperRect() { return TEMPER_RECT; }

void MicroPolyGame::loadTemper(AppContext& host) {
    TemperBlob b{};
    host.loadBlob(TEMPER_KEY, &b, sizeof(b));
    temper_ = b.magic == TEMPER_MAGIC && b.temper < D::TEMPERS ? static_cast<D::Temper>(b.temper)
                                                                : D::Temper::Fair;
}

bool MicroPolyGame::partnerRefuses(uint8_t partner) const {
    return refusedKey_ == turnKey(state_) && (refused_ & (1U << partner)) != 0;
}

/* A street on the player's own turn, in a game on this console, with nothing
 * open: another player's -- a computer's or a person's at the same table --
 * or the player's own with somebody still in the game to sell it to. */
bool MicroPolyGame::canDeal(uint8_t q) const {
    if (mode_ != Mode::Local || !ourMove()) return false;
    if (state_.phase != Mp::Phase::Roll && state_.phase != Mp::Phase::After) return false;
    if (q == Mp::NO_SQUARE || !D::tradeable(state_, q)) return false;
    const uint8_t owner = state_.owner[q];
    if (owner == state_.turn) {
        for (uint8_t p = 0; p < state_.players; ++p) {
            if (p != state_.turn && Mp::isAlive(state_, p)) return true;
        }
        return false;
    }
    return owner < state_.players && Mp::isAlive(state_, owner);
}

void MicroPolyGame::newHaggle() {
    haggleRound_ = 0;
    haggleSeed_ = Entropy::below(0xFFFFFFFFU);
    hasCounter_ = false;
    counter_ = 0;
    tableUp_ = false;
    answering_ = Mp::NOBODY;
    if (offer_.partner != Mp::NOBODY && partnerRefuses(offer_.partner)) {
        withSeat(reply_.set(Lang::key("%s: No more deals this turn.")), offer_.partner);
        replyTone_ = 2;
    } else if (partnerIsPerson()) {
        withSeat(reply_.set(Lang::key("Make %s an offer, then pass the console.")), offer_.partner);
        replyTone_ = 0;
    } else {
        withSeat(reply_.set(Lang::key("Make %s an offer.")), offer_.partner);
        replyTone_ = 0;
    }
    dealParts_ |= PART_REPLY | PART_BUTTONS;
}

void MicroPolyGame::openDeal(AppContext& host, uint8_t q) {
    if (!canDeal(q)) {
        host.beepError();
        return;
    }
    if (refusedKey_ != turnKey(state_)) {
        refusedKey_ = turnKey(state_);
        refused_ = 0;
    }
    offer_ = D::Offer{};
    const Mp::Square& sq = Mp::square(q);
    if (state_.owner[q] == state_.turn) {
        offer_.give = q;
        offer_.money = -static_cast<int32_t>(sq.price);
        offer_.partner = Mp::NOBODY;
        cyclePartner();
        offer_.get = Mp::NO_SQUARE;
    } else {
        offer_.partner = state_.owner[q];
        offer_.get = q;
        offer_.money = sq.price;
    }
    dealOpen_ = true;
    newHaggle();
    host.playSound(Sound::Select);
    markFullDirty();
}

void MicroPolyGame::closeDeal() {
    dealOpen_ = false;
    dealParts_ = 0;
    focus_ = Mp::NO_SQUARE;
    card_ = -1;
    markFullDirty();
}

/* The next player still in the game, computer or person, after the one
 * now asked. */
void MicroPolyGame::cyclePartner() {
    const uint8_t from = offer_.partner == Mp::NOBODY ? state_.turn : offer_.partner;
    for (uint8_t step = 1; step <= state_.players; ++step) {
        const uint8_t p = static_cast<uint8_t>((from + step) % state_.players);
        if (p == state_.turn || !Mp::isAlive(state_, p)) continue;
        if (p == offer_.partner) return;
        offer_.partner = p;
        offer_.get = Mp::NO_SQUARE;
        dealParts_ |= PART_PARTNER | PART_GET | PART_MONEY;
        return;
    }
}

namespace {
/* The next street after `from` in board order that `owner` may trade, or
 * NO_SQUARE once round the board -- "no street" is one of the choices. */
uint8_t nextStreet(const Mp::State& s, uint8_t owner, uint8_t from) {
    const uint8_t start = from == Mp::NO_SQUARE ? 0 : static_cast<uint8_t>(from + 1);
    for (uint8_t q = start; q < Mp::SQUARES; ++q) {
        if (s.owner[q] == owner && D::tradeable(s, q)) return q;
    }
    return Mp::NO_SQUARE;
}
}   // namespace

void MicroPolyGame::cycleGive() {
    uint8_t next = nextStreet(state_, state_.turn, offer_.give);
    if (next == Mp::NO_SQUARE && offer_.get == Mp::NO_SQUARE) {
        next = nextStreet(state_, state_.turn, Mp::NO_SQUARE);   // a deal needs a street
    }
    offer_.give = next;
    dealParts_ |= PART_GIVE;
}

void MicroPolyGame::cycleGet() {
    uint8_t next = nextStreet(state_, offer_.partner, offer_.get);
    if (next == Mp::NO_SQUARE && offer_.give == Mp::NO_SQUARE) {
        next = nextStreet(state_, offer_.partner, Mp::NO_SQUARE);
    }
    offer_.get = next;
    dealParts_ |= PART_GET;
}

void MicroPolyGame::stepMoney(AppContext& host, int32_t by) {
    int32_t m = offer_.money + by;
    const int32_t most = state_.cash[state_.turn];
    const int32_t least = -state_.cash[offer_.partner];
    if (m > most) m = most;
    if (m < least) m = least;
    if (m == offer_.money) {
        host.beepError();
        return;
    }
    offer_.money = m;
    host.playSound(Sound::Tap);
    dealParts_ |= PART_MONEY | PART_BUTTONS;
}

void MicroPolyGame::sendOffer(AppContext& host) {
    if (partnerIsPerson()) {
        /* Between people the console is passed: the terms go on the table
         * and the other side answers -- Agree, Counter or No deal. */
        if (!D::valid(state_, offer_)) {
            host.beepError();
            return;
        }
        const uint8_t from = answering_ == Mp::NOBODY ? state_.turn : answering_;
        const uint8_t to = from == state_.turn ? offer_.partner : state_.turn;
        tableUp_ = true;
        tableMoney_ = offer_.money;
        answering_ = to;
        char amount[16];
        money(amount, sizeof(amount), tableMoney_ < 0 ? -tableMoney_ : tableMoney_);
        if (tableMoney_ == 0) {
            withSeat(withSeat(reply_.set(Lang::key("%s offers a swap. %s: your answer?")), from), to);
        } else {
            withSeat(withSeat(reply_.set(Lang::key("%s offers: %s pays %s. %s: your answer?")), from),
                     tableMoney_ > 0 ? state_.turn : offer_.partner);
            withSeat(reply_.name(amount), to);
        }
        replyTone_ = 1;
        host.playSound(Sound::Select);
        dealParts_ |= PART_PARTNER | PART_REPLY | PART_BUTTONS;
        return;
    }
    if (partnerRefuses(offer_.partner)) {
        host.beepError();
        return;
    }
    if (!D::valid(state_, offer_)) {
        host.beepError();
        return;
    }
    const D::Reply r = D::respond(state_, offer_, temper_, haggleRound_, haggleSeed_);
    ++haggleRound_;
    if (r.answer == D::Answer::Yes) {
        settleDeal(host, offer_.money);
        return;
    }
    if (r.answer == D::Answer::Done) {
        refused_ = static_cast<uint8_t>(refused_ | (1U << offer_.partner));
        refusedKey_ = turnKey(state_);
        hasCounter_ = false;
        withSeat(reply_.set(Lang::key("%s: No more deals this turn.")), offer_.partner);
        replyTone_ = 2;
        host.playSound(Sound::Wrong);
        dealParts_ |= PART_REPLY | PART_BUTTONS;
        return;
    }
    counter_ = r.money;
    hasCounter_ = true;
    char amount[16];
    money(amount, sizeof(amount), counter_ < 0 ? -counter_ : counter_);
    /* Whole sentences, so a language words each answer its own way. */
    if (counter_ > 0) {
        reply_.set(r.far ? Lang::key("%s: No way! Deal if you pay %s.")
                         : Lang::key("%s: Not quite. Deal if you pay %s."));
    } else if (counter_ < 0) {
        reply_.set(r.far ? Lang::key("%s: No way! Deal if I pay %s.")
                         : Lang::key("%s: Not quite. Deal if I pay %s."));
    } else {
        reply_.set(r.far ? Lang::key("%s: No way! Deal with no money.")
                         : Lang::key("%s: Not quite. Deal with no money."));
    }
    withSeat(reply_, offer_.partner).name(amount);
    replyTone_ = r.far ? 2 : 1;
    host.playSound(r.far ? Sound::Wrong : Sound::Tap);
    dealParts_ |= PART_REPLY | PART_BUTTONS;
}

/* Agreed, at `m`: the streets and the money move, the news says so, and the
 * board comes back. */
void MicroPolyGame::settleDeal(AppContext& host, int32_t m) {
    D::Offer o = offer_;
    o.money = m;
    if (!D::apply(state_, o)) {
        host.beepError();
        reply_.set(Lang::key("That deal is not possible now."));
        replyTone_ = 2;
        dealParts_ |= PART_REPLY;
        return;
    }
    char amount[16];
    money(amount, sizeof(amount), m < 0 ? -m : m);
    MpSaid line;
    if (o.give != Mp::NO_SQUARE && o.get != Mp::NO_SQUARE) {
        withSeat(line.set(Lang::key("Deal! %s swapped %s for %s.")), state_.turn)
            .word(Mp::square(o.give).shortName)
            .word(Mp::square(o.get).shortName);
    } else if (o.get != Mp::NO_SQUARE) {
        withSeat(withSeat(line.set(Lang::key("Deal! %s bought %s from %s for %s.")), state_.turn)
                     .word(Mp::square(o.get).shortName),
                 o.partner)
            .name(amount);
    } else {
        withSeat(withSeat(line.set(Lang::key("Deal! %s sold %s to %s for %s.")), state_.turn)
                     .word(Mp::square(o.give).shortName),
                 o.partner)
            .name(amount);
    }
    view_ = state_;
    closeDeal();
    message_ = line;
    newsStale_ = true;
    playersStale_ = true;
    host.playSound(Sound::Coin);
    host.pulseRgb(0, 200, 255, 250);
    saveGame(host);
}

void MicroPolyGame::updateDeal(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;
    const int16_t x = touch.x, y = touch.y;
    if (BACK_RECT.contains(x, y, TOUCH_HIT_SLOP / 2)) {
        host.playSound(Sound::Tap);
        if (tableUp_) {
            /* "No deal" from whoever was asked. */
            const uint8_t said = answering_;
            closeDeal();
            withSeat(sayNews(Lang::key("%s said no to the deal.")), said);
            return;
        }
        closeDeal();
        return;
    }
    if (OFFER_RECT.contains(x, y, TOUCH_HIT_SLOP / 2)) {
        sendOffer(host);
        return;
    }
    if (AGREE_RECT.contains(x, y, TOUCH_HIT_SLOP / 2)) {
        if (tableUp_) {
            settleDeal(host, tableMoney_);   // the terms on the table, as offered
            return;
        }
        if (!hasCounter_ || partnerRefuses(offer_.partner)) {
            host.beepError();
            return;
        }
        settleDeal(host, counter_);
        return;
    }
    /* Once terms are on the table only the money is bargained over. */
    if (tableUp_ && (PARTNER_RECT.contains(x, y, 0) || GIVE_RECT.contains(x, y, 0) ||
                     GET_RECT.contains(x, y, 0))) {
        host.beepError();
        return;
    }
    if (PARTNER_RECT.contains(x, y, 0)) {
        const uint8_t was = offer_.partner;
        cyclePartner();
        if (offer_.partner == was) {
            host.beepError();
            return;
        }
        if (offer_.give == Mp::NO_SQUARE) cycleGet();
        host.playSound(Sound::Tap);
        newHaggle();
        return;
    }
    if (GIVE_RECT.contains(x, y, 0)) {
        cycleGive();
        host.playSound(Sound::Tap);
        newHaggle();
        return;
    }
    if (GET_RECT.contains(x, y, 0)) {
        cycleGet();
        host.playSound(Sound::Tap);
        newHaggle();
        return;
    }
    if (LESS_BIG.contains(x, y, 0)) stepMoney(host, -50);
    else if (LESS.contains(x, y, 0)) stepMoney(host, -10);
    else if (MORE.contains(x, y, 0)) stepMoney(host, 10);
    else if (MORE_BIG.contains(x, y, 0)) stepMoney(host, 50);
}

// ---- drawing ---------------------------------------------------------------------------

/* A street box: what it is for, then the street with its colour, or none. */
void MicroPolyGame::drawDealStreet(Ui::Renderer& tft, const Rect& r, const char* label, uint8_t q) const {
    tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    Ui::drawButton(tft, r, "", Ui::panel(), Ui::outline(), Ui::text());
    tft.setTextColor(Ui::muted(), Ui::panel());
    char fit[72];
    Ui::fitInto(tft, label, fit, sizeof(fit), static_cast<int16_t>(r.w - 16), Ui::Type::Caption);
    tft.drawString(fit, r.x + 8, r.y + 5, Ui::Type::Caption);
    if (q == Mp::NO_SQUARE) {
        tft.setTextColor(Ui::muted(), Ui::panel());
        Ui::fitInto(tft, tr("No street"), fit, sizeof(fit), static_cast<int16_t>(r.w - 16), Ui::Type::Text);
        tft.drawString(fit, r.x + 8, r.y + 20, Ui::Type::Text);
        return;
    }
    const Mp::Square& sq = Mp::square(q);
    tft.fillRect(r.x + 8, r.y + 19, 8, 18, groupColour(sq.group));
    tft.setTextColor(Ui::text(), Ui::panel());
    char line[72];
    snprintf(line, sizeof(line), "%s $%u", mpWord(sq.shortName), static_cast<unsigned>(sq.price));
    Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(r.w - 30), Ui::Type::Text);
    tft.drawString(fit, r.x + 22, r.y + 20, Ui::Type::Text);
}

void MicroPolyGame::renderDeal(Ui::Renderer& tft, uint8_t parts) {
    if (parts & PART_PARTNER) {
        const Rect& r = PARTNER_RECT;
        tft.fillRect(r.x, r.y, GAME_CANVAS_WIDTH - r.x, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
        Ui::drawButton(tft, r, "", Ui::panel(), Ui::outline(), Ui::text());
        drawToken(tft, static_cast<int16_t>(r.x + 16), static_cast<int16_t>(r.y + r.h / 2), 7,
                  colour_[offer_.partner % Mp::MAX_PLAYERS]);
        char line[120];
        if (tableUp_) {
            snprintf(line, sizeof(line), tr("%s's answer"), seatLabel(answering_));
        } else {
            snprintf(line, sizeof(line), tr("Deal with %s"), seatLabel(offer_.partner));
        }
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(line, r.x + 30, r.y + r.h / 2 + 1, 2);
        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(Ui::muted(), Ui::bg());
        if (!partnerIsPerson()) {   // a person bargains as they like
            char temper[60];
            snprintf(temper, sizeof(temper), "%s", tr(D::profile(temper_).deals));
            tft.drawString(temper, GAME_CANVAS_WIDTH - 6, r.y + r.h / 2 + 1, 1);
        }
        tft.setTextDatum(TL_DATUM);
    }
    {
        char gives[72], gets[72];
        snprintf(gives, sizeof(gives), tr("%s gives"), seatLabel(state_.turn));
        snprintf(gets, sizeof(gets), tr("%s gets"), seatLabel(state_.turn));
        if (parts & PART_GIVE) drawDealStreet(tft, GIVE_RECT, gives, offer_.give);
        if (parts & PART_GET) drawDealStreet(tft, GET_RECT, gets, offer_.get);
    }
    if (parts & PART_MONEY) {
        tft.fillRect(6, MONEY_Y, 308 + Ui::BUTTON_SHADOW_DX, MONEY_H + Ui::BUTTON_SHADOW_DY, Ui::bg());
        Ui::drawButton(tft, LESS_BIG, "-50", Ui::panel(), Ui::outline(), Ui::text());
        Ui::drawButton(tft, LESS, "-10", Ui::panel(), Ui::outline(), Ui::text());
        Ui::drawButton(tft, MORE, "+10", Ui::panel(), Ui::outline(), Ui::text());
        Ui::drawButton(tft, MORE_BIG, "+50", Ui::panel(), Ui::outline(), Ui::text());
        char amount[16];
        money(amount, sizeof(amount), offer_.money < 0 ? -offer_.money : offer_.money);
        char line[96];
        if (offer_.money > 0) {
            snprintf(line, sizeof(line), tr("%s pays %s"), seatLabel(state_.turn), amount);
        } else if (offer_.money < 0) {
            snprintf(line, sizeof(line), tr("%s pays %s"), seatLabel(offer_.partner), amount);
        } else {
            snprintf(line, sizeof(line), "%s", tr("No money"));
        }
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(line, MONEY_TEXT.x + MONEY_TEXT.w / 2, MONEY_TEXT.y + MONEY_TEXT.h / 2 + 1, 2);
        tft.setTextDatum(TL_DATUM);
    }
    if (parts & PART_REPLY) {
        const Rect& r = REPLY_RECT;
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::surface());
        char reply[240];
        reply_.compose(reply, sizeof(reply), mpWord);
        char lines[2][Ui::WRAP_LINE_MAX];
        uint8_t n = Ui::wrapLines(tft, reply, static_cast<int16_t>(r.w - 12), Ui::Type::Text, lines, 2);
        if (n > 2) n = 2;
        const uint16_t ink = replyTone_ == 2 ? Ui::error() : replyTone_ == 3 ? Ui::success() : Ui::text();
        tft.setTextColor(Ui::readOn(ink, Ui::surface()), Ui::surface());
        for (uint8_t i = 0; i < n; ++i) {
            tft.drawString(lines[i], r.x + 6,
                           static_cast<int16_t>(r.y + 3 + i * max<int16_t>(17, Lang::lineHeight(Ui::Type::Text))), Ui::Type::Text);
        }
    }
    if (parts & PART_BUTTONS) {
        tft.fillRect(0, BACK_RECT.y, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT - BACK_RECT.y, Ui::bg());
        Ui::drawButton(tft, BACK_RECT, tableUp_ ? tr("No deal") : tr("Back"), Ui::panel(), Ui::outline(), Ui::text());
        const bool refuses = partnerRefuses(offer_.partner);
        const bool canOffer = !refuses && D::valid(state_, offer_);
        const char* offerWord = tableUp_ ? tr("Counter") : tr("Offer");
        if (canOffer) {
            Ui::drawButton(tft, OFFER_RECT, offerWord, Ui::success(), Ui::outline(), Ui::onFill(Ui::success()));
        } else {
            Ui::drawPagerButton(tft, OFFER_RECT, offerWord, false);
        }
        D::Offer take = offer_;
        take.money = tableUp_ ? tableMoney_ : counter_;
        const bool agreeable = tableUp_ ? D::valid(state_, take) : hasCounter_ && !refuses && D::valid(state_, take);
        Ui::drawPagerButton(tft, AGREE_RECT, tr("Agree"), agreeable);
    }
}
