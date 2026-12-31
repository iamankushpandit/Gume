// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "GoGame.h"
#include "engine/PeerNames.h"

#include <string.h>

#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

/* The Go lobby: every console in the room and what it is doing, drawn and
 * answered. What a press on a row does -- inviting, accepting, taking an
 * invitation back -- and the game that follows are GoNet.cpp's. */

namespace {

constexpr uint32_t SEATS_REFRESH_MS = 1000;

/* Would a lobby row for `a` read as the one painted for `b`? Everything a
 * row is built from, so a console that starts asking, sits down to a game or
 * is given a name repaints its row -- not only one that arrives or leaves. */
bool sameRow(const NearbySeat& a, const NearbySeat& b) {
    return strcmp(a.deviceId, b.deviceId) == 0 && strcmp(a.name, b.name) == 0 &&
           a.inviting == b.inviting && a.forThisGame == b.forThisGame &&
           (!a.inviting || a.session == b.session) && a.asking == b.asking &&
           a.inGame == b.inGame && strcmp(a.partner, b.partner) == 0 &&
           strcmp(a.partnerName, b.partnerName) == 0;
}

/* A row with nothing to press, so nothing that looks pressable: a plain fill
 * with no outline and no shadow, and muted words. A fill and an outline of
 * one rectangle is also what the d-pad's selector stops on, and it must not
 * stop here. */
void drawPlainRow(Ui::Renderer& tft, const Rect& r, const char* label) {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::surface());
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted(), Ui::surface());
    tft.drawString(Ui::fitted(tft, label, static_cast<int16_t>(r.w - 12), 2), r.x + r.w / 2,
                   r.y + r.h / 2, 2);
    tft.setTextDatum(TL_DATUM);
}

}   // namespace

// ---- the lobby ----------------------------------------------------------------------

GoGame::Row GoGame::rowFor(const NearbySeat& seat) {
    if (seat.inviting && seat.forThisGame) {
        /* The game it offers is written in its session number. One this
         * console cannot play is shown and cannot be accepted. */
        if ((seat.session & SETTING_RULES) >= Go::RULES_COUNT) return Row::NoRules;
        if ((seat.session & SETTING_BIG) != 0 && !BIG_BOARD_AVAILABLE) return Row::TooBig;
        return Row::Invites;
    }
    if (seat.asking) return Row::Asking;
    if (seat.inGame && seat.partner[0] != 0) return Row::Playing;
    /* In a game, and we cannot tell whose -- it may be waiting on this very
     * console -- so it can still be asked: the banner on its screen says
     * somebody is. */
    if (seat.inGame) return Row::PlayBusy;
    return Row::Play;
}

void GoGame::rowLabel(const NearbySeat& seat, Row row, char* out, size_t len) {
    const char* who = PeerNames::of(seat.name, seat.deviceId);
    const char* partner = PeerNames::of(seat.partnerName, seat.partner);
    switch (row) {
        case Row::Invites:
            /* With the game it would be: the answer plays their rules. */
            snprintf(out, len,
                     (seat.session & SETTING_BIG) != 0 ? tr("%s invites you: %s, 19x19")
                                                       : tr("%s invites you: %s"),
                     who, tr(Go::rulesName(static_cast<Go::Rules>(seat.session & SETTING_RULES))));
            break;
        case Row::TooBig:
            snprintf(out, len, tr("%s: 19x19, needs a bigger screen"), who);
            break;
        case Row::NoRules:
            snprintf(out, len, tr("%s: rules this console lacks"), who);
            break;
        case Row::Asking:
            snprintf(out, len, tr("%s is asking %s"), who, partner);
            break;
        case Row::Playing:
            snprintf(out, len, tr("%s is playing %s"), who, partner);
            break;
        case Row::PlayBusy:
            snprintf(out, len, tr("Play %s (in a game)"), who);
            break;
        case Row::Play:
            snprintf(out, len, tr("Play %s"), who);
            break;
    }
}

void GoGame::refreshSeats(AppContext& host) {
    seatsAtMs_ = millis();
    NearbySeat fresh[LOBBY_SEATS];
    uint8_t count = 0;
    const uint8_t n = host.nearbySeatCount();
    /* Whoever is asking us goes first: with more consoles in the room than
     * rows, an invitation must not be the one left off. */
    for (uint8_t pass = 0; pass < 2; ++pass) {
        for (uint8_t i = 0; i < n && count < LOBBY_SEATS; ++i) {
            NearbySeat seat;
            if (!host.nearbySeatAt(i, seat)) continue;
            if ((seat.inviting && seat.forThisGame) != (pass == 0)) continue;
            fresh[count++] = seat;
        }
    }
    bool changed = count != seatCount_;
    for (uint8_t i = 0; !changed && i < count; ++i) {
        changed = !sameRow(fresh[i], seats_[i]);
    }
    for (uint8_t i = 0; i < count; ++i) seats_[i] = fresh[i];
    seatCount_ = count;
    if (changed) {
        lobbyStale_ = true;
        markDirty();
    }
}

void GoGame::updateLobby(AppContext& host, const TouchPoint& touch) {
    if (millis() - seatsAtMs_ >= SEATS_REFRESH_MS) {
        refreshSeats(host);
    }

    if (!touch.justPressed) {
        return;
    }
    if (lobbyNote_ != nullptr) {
        lobbyNote_ = nullptr;   // "A4F2 ended the game" has been read
        lobbyStale_ = true;
        markDirty();
    }
    /* The chips. Rules cycles through all five; Level toggles; Board, where
     * it is shown, toggles. Saved so they come back. */
    const uint8_t chips = BIG_BOARD_AVAILABLE ? 3 : 2;
    for (uint8_t i = 0; i < chips; ++i) {
        if (!lobbyChipRect(i, chips).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        if (i == 0) {
            rules_ = static_cast<Go::Rules>((static_cast<uint8_t>(rules_) + 1) % Go::RULES_COUNT);
        } else if (i == 1) {
            level_ = level_ == Go::Level::Easy ? Go::Level::Medium : Go::Level::Easy;
        } else {
            boardSize_ = boardSize_ > 9 ? 9 : 19;
        }
        host.playSound(Sound::Tap);
        saveChips(host);
        lobbyStale_ = true;
        markDirty();
        return;
    }
    /* The two rows for playing here. Over a game still in the player's save
     * the row of its kind carries that game on, and the other is not drawn
     * as a button and takes no press (renderLobby says why). */
    for (uint8_t row = 0; row < 2; ++row) {
        if (!lobbyRowRect(row).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        const Mode kind = row == 0 ? Mode::Local : Mode::Computer;
        if (shelved_ == kind) {
            resumeShelved(host);
            return;
        }
        if (shelved_ != Mode::Lobby) {
            return;
        }
        host.playSound(Sound::Select);
        newGame(kind);
        saveGame(host);
        return;
    }
    for (uint8_t i = 0; i < seatCount_; ++i) {
        if (lobbyRowRect(static_cast<uint8_t>(i + 2)).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            pressSeat(host, i);
            return;
        }
    }
}

void GoGame::renderLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    /* The chips: board size only where 19x19 is offered, rules, level. Each
     * is a label over a value with a small arrow, and a tap cycles it. */
    const uint8_t chips = BIG_BOARD_AVAILABLE ? 3 : 2;
    const char* labels[3] = {tr("Rules"), tr("Level"), Lang::trc("a game's board", "Board")};
    char values[3][48];
    snprintf(values[0], sizeof(values[0]), "%s", tr(Go::rulesName(rules_)));
    snprintf(values[1], sizeof(values[1]), "%s", level_ == Go::Level::Easy ? tr("Easy") : tr("Medium"));
    snprintf(values[2], sizeof(values[2]), "%s", boardSize_ > 9 ? "19x19" : "9x9");
    for (uint8_t i = 0; i < chips; ++i) {
        Ui::drawChip(tft, lobbyChipRect(i, chips), labels[i], values[i]);
    }

    /* The two rows for playing here. Over a game still in the player's own
     * save, the row of its kind says it carries that game on, and the other
     * is not offered: starting one would write over the game being kept, and
     * a game is only ever given up with End game. */
    static const char* const HERE[2] = {Lang::key("Pass and play"), Lang::key("Play the computer")};
    static const char* const CARRY_ON[2] = {Lang::key("Carry on pass and play"),
                                            Lang::key("Carry on with the computer")};
    for (uint8_t row = 0; row < 2; ++row) {
        const Mode kind = row == 0 ? Mode::Local : Mode::Computer;
        if (shelved_ != Mode::Lobby && shelved_ != kind) {
            drawPlainRow(tft, lobbyRowRect(row), tr(HERE[row]));
            continue;
        }
        Ui::drawButton(tft, lobbyRowRect(row), tr(shelved_ == kind ? CARRY_ON[row] : HERE[row]),
                       Ui::panel(), Ui::outline(), Ui::text());
    }
    Ui::setNextStop(tft, lobbyRowRect(shelved_ == Mode::Computer ? 1 : 0));
    char label[144];   // three times the English, for a translation
    for (uint8_t i = 0; i < seatCount_; ++i) {
        const Rect r = lobbyRowRect(static_cast<uint8_t>(i + 2));
        const Row row = rowFor(seats_[i]);
        rowLabel(seats_[i], row, label, sizeof(label));
        if (rowTakesPress(row)) {
            const bool invites = row == Row::Invites;
            Ui::drawButton(tft, r, label, invites ? Ui::success() : Ui::surface(), Ui::outline(),
                           invites ? Ui::inkFor(Ui::success()) : Ui::text());
            continue;
        }
        drawPlainRow(tft, r, label);   // only says what that console is doing
    }
    /* Why a game just vanished; else a low battery, which outranks the usual
     * note; else what nearby play is and who can switch it on. */
    const bool noted = lobbyNote_ != nullptr;
    const bool low = !noted && seatCount_ > 0 && host.batteryLow();
    char noteText[144];
    if (noted) snprintf(noteText, sizeof(noteText), tr(lobbyNote_), lobbyNoteWho_);
    const char* note = noted            ? noteText
                       : low            ? tr("Battery low: a nearby game may not finish.")
                       : seatCount_ > 0 ? tr("Moves travel by Bluetooth. Anyone near hears them.")
                                        : tr("An administrator can switch Beacon and Nearby on.");
    tft.setTextDatum(BC_DATUM);
    tft.setTextColor(Ui::readOn(noted || low ? Ui::warning() : Ui::muted(), Ui::bg()), Ui::bg());
    const uint8_t font = noted ? 2 : 1;
    const int16_t w = tft.width(), h = tft.height();
    /* One line where it fits, which is landscape; two on portrait's
     * narrower canvas, the second on the line the one would have used. */
    if (tft.textWidth(note, font) <= w - 16) {
        tft.drawString(note, w / 2, h - 4, font);
    } else {
        char lines[2][Ui::WRAP_LINE_MAX];
        const uint8_t n = Ui::wrapLines(tft, note, static_cast<int16_t>(w - 16), font, lines, 2);
        const int16_t lineH = max<int16_t>(font == 1 ? 11 : 17, Lang::lineHeight(font));
        for (uint8_t i = 0; i < n && i < 2; ++i) {
            tft.drawString(lines[i], w / 2, static_cast<int16_t>(h - 4 - (n - 1 - i) * lineH), font);
        }
    }
    tft.setTextDatum(TL_DATUM);
}
