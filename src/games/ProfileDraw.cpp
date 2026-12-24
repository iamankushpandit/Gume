// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What Profiles draws: the picker, a player's menu and the games list. The
 * PIN pad, the name keyboard and the theme and saver page draw themselves, in
 * ProfilePin.cpp, ProfileRename.cpp and ProfileLook.cpp. */
#include "ProfileApp.h"
#include "ProfileRename.h"
#include "AppVersion.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/LauncherLayout.h"
#include "ui/NoticePlace.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
/* Small padlock, centred on (cx, cy): a 9x7 body with a shackle arc above it.
 * Drawn from primitives rather than added to LauncherIcons because it is a
 * row badge, not a launcher tile. */
void drawLockBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour) {
    const int16_t bodyW = 9, bodyH = 7;
    const int16_t bx = static_cast<int16_t>(cx - bodyW / 2);
    const int16_t by = static_cast<int16_t>(cy - 1);
    tft.fillRoundRect(bx, by, bodyW, bodyH, 2, colour);
    // Shackle: two uprights and a cap, one pixel in from each body edge.
    tft.drawFastVLine(static_cast<int16_t>(bx + 2), static_cast<int16_t>(by - 4), 4, colour);
    tft.drawFastVLine(static_cast<int16_t>(bx + bodyW - 3), static_cast<int16_t>(by - 4), 4, colour);
    tft.drawFastHLine(static_cast<int16_t>(bx + 2), static_cast<int16_t>(by - 5),
                      static_cast<int16_t>(bodyW - 4), colour);
}
}

bool ProfileApp::renderChrome(GameHost& host) {
    if (phase_ != Phase::Pick) {
        return true;   // nothing of it is on these pages
    }
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    const int8_t pct = board.getBatteryPercent();
    const int8_t charger = board.batteryCharger();
    if (pct != shownPct_ || charger != shownCharger_) {
        drawBatterySlot(tft, W, H, pct, charger);
    }
    const bool muted = !board.soundEnabled();
    if (Board::hasSound() && muted != shownMuted_) {
        const Rect s = LauncherLayout::pickerSpeakerRect(W);
        tft.fillRect(s.x, s.y, s.w, s.h, Ui::bg());
        Ui::drawSpeakerIcon(tft, s, muted, Ui::text());
        shownMuted_ = muted;
    }
    const Rect rotate = LauncherLayout::pickerRotateRect(W);
    const bool locked = !board.autoRotate();
    if (rotate.w > 0 && locked != shownLocked_) {
        tft.fillRect(rotate.x, rotate.y, rotate.w, rotate.h, Ui::bg());
        Ui::drawRotateIcon(tft, rotate, locked, Ui::text(), Ui::bg());
        shownLocked_ = locked;
    }
    return true;
}

Rect ProfileApp::noticePlace(int16_t W, int16_t H) const {
    switch (phase_) {
        case Phase::Pick:     // 27: the strip is 30 rows
            return NoticePlace::markRow(
                W, static_cast<int16_t>(10 + Ui::logoWidth(Ui::Logo::Word)), 27);
        case Phase::Menu:
            return Rect{8, 22, static_cast<int16_t>(W - 16), 34};
        case Phase::Games:
        case Phase::Look:
            return Rect{8, 2, static_cast<int16_t>(gamesBackRect(W).x - 16), 26};
        case Phase::PinEntry: {
            const Rect back = pinCancelRect(W, H);
            const int16_t x = static_cast<int16_t>(back.x + back.w + 8);
            return Rect{x, 2, static_cast<int16_t>(W - 8 - x), 25};
        }
        default:
            return Rect{8, 1, static_cast<int16_t>(W - 16), 25};
    }
}

bool ProfileApp::noticeRect(GameHost& host, Rect& place) {
    place = noticePlace(static_cast<int16_t>(host.display().width()),
                        static_cast<int16_t>(host.display().height()));
    return true;
}

/* Every phase's title but the picker's, whose is the mark. */
void ProfileApp::drawTitleWords(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t mid = static_cast<int16_t>(tft.width() / 2);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TC_DATUM);
    if (phase_ == Phase::Menu) {
        char who[96];
        snprintf(who, sizeof(who), board.isAdminProfile(menuFor_) ? tr("%s (Admin)") : "%s",
                 board.shownProfileName(menuFor_));
        tft.drawString(who, mid, tft.height() > tft.width() ? 28 : 24, Ui::Type::Display);
    } else if (phase_ == Phase::Games) {
        tft.drawString(board.shownProfileName(menuFor_), mid, 8, Ui::Type::Display);
    } else if (phase_ == Phase::Look) {
        tft.drawString(board.profileName(menuFor_), mid, 8, Ui::Type::Display);
    } else if (phase_ == Phase::PinEntry) {
        tft.drawString(tr("Enter Admin PIN"), mid, 6, Ui::Type::Text);
    } else {
        tft.drawString(editing_ == 0xFF ? tr("New player") : tr("Name"), mid, 8, Ui::Type::Text);
    }
}

void ProfileApp::drawTitle(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    const Rect place = noticePlace(W, H);
    const char* words = picture_ ? nullptr : host.headerNotice();
    if (phase_ == Phase::Pick) {
        tft.fillRect(place.x, place.y, place.w, place.h, Ui::surface());
        if (words != nullptr) {
            Ui::drawNoticeBox(tft, place, words);
        } else {
            drawMarkRow(tft, W, place.x);
        }
        return;
    }
    /* All a title can reach but the Back button beside it with its shadow,
     * which is left alone: one box, or two round that button. */
    Rect box[2];
    if (phase_ == Phase::Menu) {
        box[0] = Rect{0, 20, W, 40};
    } else if (phase_ == Phase::PinEntry) {
        const Rect back = pinCancelRect(W, H);
        const int16_t x = static_cast<int16_t>(back.x + back.w + Ui::BUTTON_SHADOW_DX);
        box[0] = Rect{x, 0, static_cast<int16_t>(W - x), 28};
    } else if (phase_ == Phase::Rename) {
        box[0] = Rect{0, 0, W, 27};
    } else {
        const Rect back = gamesBackRect(W);
        const int16_t under = static_cast<int16_t>(back.y + back.h + Ui::BUTTON_SHADOW_DY);
        const int16_t foot = phase_ == Phase::Games ? 46 : 36;   // with the line under it
        box[0] = Rect{0, 0, static_cast<int16_t>(back.x - 1), foot};
        box[1] = Rect{box[0].w, under, static_cast<int16_t>(W - box[0].w),
                      static_cast<int16_t>(foot - under)};
    }
    for (const Rect& r : box) {
        if (r.w <= 0) continue;
        tft.setViewport(r.x, r.y, r.w, r.h, false);
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        if (words == nullptr) {
            drawTitleWords(host);
        } else if (&r == &box[0]) {
            Ui::drawNoticeBox(tft, place, words);
        }
        if (phase_ == Phase::Games) {
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.setTextDatum(TC_DATUM);
            tft.drawString(host.board().isAdminProfile(host.board().activeProfile())
                               ? tr("Tap to show or hide from launcher")
                               : tr("Only the admin can change these"),
                           W / 2, 30, Ui::Type::Caption);
        }
    }
    tft.setTextDatum(TL_DATUM);
    tft.resetViewport();
}

void ProfileApp::drawHeaderStrip(Ui::Renderer& tft, int16_t W, int16_t H) {
    const Rect header = headerRect(W, H);
    tft.fillRect(header.x, header.y, header.w, header.h, Ui::surface());
    drawMarkRow(tft, W, 0);
}

/* Only the copyright where `from` is past the mark. */
void ProfileApp::drawMarkRow(Ui::Renderer& tft, int16_t W, int16_t from) {
    /* The mark rather than the name in font 4 -- the wordmark variant is
     * cut to that height, so the header's geometry does not move. */
    if (from <= 10) {
        Ui::drawLogo(tft,
                     static_cast<int16_t>(10 + Ui::logoCentre(Ui::Logo::Word)),
                     15, Ui::text(), Ui::Logo::Word);
    }
    // The mark is the brand's, the copyright is the author's -- two
    // different facts, and AppVersion.h is where both are spelled.
    Ui::drawCopyright(tft, static_cast<int16_t>(W - 8 - Ui::copyrightWidth(tft)), 11, Ui::muted(),
                      Ui::surface());
}

/* The badge in the gap between Add Player and Done, centred on that row.
 * Its own small rect is cleared first, so a reading that becomes unusable
 * leaves nothing behind; nothing else on the screen is touched. */
void ProfileApp::drawBatterySlot(Ui::Renderer& tft, int16_t W, int16_t H, int8_t percent,
                                 int8_t charger) {
    shownPct_ = percent;
    shownCharger_ = charger;
    const int16_t slot = batterySlot(tft);
    if (slot <= 0) return;
    const Rect add = addRect(W, H, slot);
    const int16_t cy = static_cast<int16_t>(add.y + add.h / 2);
    const int16_t badge = static_cast<int16_t>(slot - 16);
    tft.fillRect(static_cast<int16_t>(W / 2 - badge / 2 - 1), static_cast<int16_t>(cy - 9),
                 static_cast<int16_t>(badge + 2), 18, Ui::bg());
    Ui::drawBatteryBadge(tft, static_cast<int16_t>(W / 2), cy, percent, Ui::bg(), charger == 1);
}

bool ProfileApp::headerControls(int16_t screenW, int16_t screenH, Rect& lock,
                                Rect& speaker) const {
    (void)screenH;
    if (phase_ != Phase::Pick) {
        lock = Rect{};
        speaker = Rect{};
        return true;
    }
    lock = LauncherLayout::pickerLockRect(screenW);
    speaker = LauncherLayout::pickerSpeakerRect(screenW);
    return true;
}

void ProfileApp::headerPhone(int16_t screenW, Rect& phone) const {
    if (phase_ == Phase::Pick) phone = LauncherLayout::pickerPhoneRect(screenW);
}

void ProfileApp::headerRotate(int16_t screenW, Rect& rotate) const {
    if (phase_ == Phase::Pick) rotate = LauncherLayout::pickerRotateRect(screenW);
}

/* PROFILES IS A FULL-REPAINT SCREEN, ON PURPOSE.
 *
 * It has five phases with different layouts, it carries the admin PIN pad, and
 * it is the first screen the device shows at boot -- so a stale row here is
 * worse than anywhere else in the firmware, and there is nothing to be gained
 * for it: nothing on this screen is driven by a timer and nobody is waiting on
 * a tap. Its three partial repaints were a page of the games list scrolling
 * (every row changes), a visibility toggle, and a PIN digit; all three now ask
 * for a full repaint, which is exactly what render() already did for them by
 * opening with Ui::clear().
 *
 * So the split here is a migration onto the base class's methods and not an
 * optimisation -- with ONE exception, the PIN dots, which the audit recorded
 * as a candidate and which has now been done. It is the exception because the
 * cost was paid four times in a row while somebody watched: see the note above
 * renderPinPadChrome(). The other candidate, a single visibility row, is still
 * only recorded. */
void ProfileApp::renderStatic(GameHost& host) {
    Ui::clear(host.display());
    /* The pad's keys, heading and Back do not change while a PIN is typed, so
     * they are painted here, once. Every route into and out of PinEntry asks
     * for a full repaint, which is what makes that safe. */
    if (phase_ == Phase::PinEntry) {
        renderPinPadChrome(host);
    }
}

void ProfileApp::renderDynamic(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());

    if (phase_ == Phase::PinEntry) {
        renderPinDots(host);
        return;
    }
    if (phase_ == Phase::Look) {
        renderLook(host);
        return;
    }

    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TC_DATUM);

    if (phase_ == Phase::Pick) {
        drawHeaderStrip(tft, W, H);
        if (!picture_ && host.headerNotice() != nullptr) drawTitle(host);

        /* Both lines below sit on the background between the header and the
         * first row. They used to overlap each other by a pixel, and in
         * portrait the guest hint ran straight through the top row -- font 2 is
         * 16px tall and font 1 is 8, so the baselines have to be spaced for the
         * font, not eyeballed. Keep the last line clear of rowsTop(). */
        const int16_t promptY = 32;
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        tft.drawString(tr("Who is playing?"), W / 2, promptY, Ui::Type::Text);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("Guest plays without saving scores"),
                       W / 2, static_cast<int16_t>(promptY + 18), Ui::Type::Caption);

        /* Lock and Mute, which every other screen has in its top bar. The taps
         * are the runtime's (headerControls()), so nothing here tests them. */
        Ui::drawLockIcon(tft, LauncherLayout::pickerLockRect(W), Ui::text(), Ui::bg());
        if (Board::hasSound()) {
            Ui::drawSpeakerIcon(tft, LauncherLayout::pickerSpeakerRect(W), !board.soundEnabled(),
                                Ui::text());
            shownMuted_ = !board.soundEnabled();
        }
        Ui::drawPhoneIcon(tft, LauncherLayout::pickerPhoneRect(W), Ui::text(), Ui::bg());
        shownLocked_ = !board.autoRotate();
        Ui::drawRotateIcon(tft, LauncherLayout::pickerRotateRect(W), shownLocked_, Ui::text(),
                           Ui::bg());

        const uint8_t active = board.activeProfile();
        const uint8_t rows = rowCount(board);
        for (uint8_t r = 0; r < rows; ++r) {
            const uint8_t prof = profileForRow(board, r);
            const bool sel = (prof == active);
            const bool guest = (prof == Board::GUEST_INDEX);
            const Rect slot = slotRect(r, W, H);
            Ui::drawButton(tft, slot, board.shownProfileName(prof),
                           sel ? Ui::accent() : (guest ? Ui::surface() : Ui::panel()),
                           Ui::outline(), sel ? Ui::onFill(Ui::accent()) : Ui::text(), false, Ui::Type::Text);

            /* A padlock on the admin's row. This is the only cue in the picker
             * that the row will ask for a PIN, so it has to be visible before
             * the tap, not after. Drawn at the right edge of the slot, clear of
             * the centred name. */
            if (board.isAdminProfile(prof)) {
                drawLockBadge(tft, static_cast<int16_t>(slot.x + slot.w - 14),
                              static_cast<int16_t>(slot.y + slot.h / 2),
                              sel ? Ui::onFill(Ui::accent()) : Ui::muted());
            }

            if (!guest) {
                Ui::drawButton(tft, menuRect(r, W, H), tr("Edit"), Ui::surface(),
                               Ui::outline(), Ui::muted(), false, Ui::Type::Text);
            }
        }

        const bool canAdd = board.playerCount() < Board::MAX_PLAYERS;
        char label[64];
        snprintf(label, sizeof(label), canAdd ? tr("Add Player") : tr("Max %u"),
                 static_cast<unsigned>(Board::MAX_PLAYERS));
        const int16_t slot = batterySlot(tft);
        Ui::drawButton(tft, addRect(W, H, slot), label,
                       canAdd ? Ui::goFill() : Ui::surface(),
                       Ui::outline(), canAdd ? Ui::inkFor(Ui::goFill()) : Ui::muted(), false, Ui::Type::Text);
        Ui::drawButton(tft, doneRect(W, H, slot), tr("Done"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
        drawBatterySlot(tft, W, H, board.getBatteryPercent(), board.batteryCharger());

        tft.setTextDatum(TL_DATUM);
        return;
    }

    if (phase_ == Phase::Menu) {
        /* Two different questions, and conflating them is how Remove ended up
         * available to everyone: whether the profile being edited is the
         * admin, and whether the person doing the editing is. */
        const bool targetIsAdmin = board.isAdminProfile(menuFor_);
        const bool actorIsAdmin  = board.isAdminProfile(board.activeProfile());
        const bool canRemove     = actorIsAdmin && !targetIsAdmin;

        drawTitle(host);
        Ui::drawButton(tft, menuActionRect(0, W, H), tr("Rename"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
        Ui::drawButton(tft, menuActionRect(1, W, H), tr("Games"), Ui::accent(),
                       Ui::outline(), Ui::onFill(Ui::accent()), false, Ui::Type::Text);
        Ui::drawButton(tft, menuActionRect(2, W, H), tr("Remove"),
                       canRemove ? Ui::stopFill() : Ui::surface(),
                       Ui::outline(), canRemove ? Ui::inkFor(Ui::stopFill()) : Ui::muted(),
                       false, Ui::Type::Text);
        Ui::drawButton(tft, menuActionRect(3, W, H), tr("Cancel"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
        const bool lookOn = lookOffered(board);
        Ui::drawButton(tft, menuActionRect(4, W, H), tr("Theme and saver"),
                       lookOn ? Ui::panel() : Ui::surface(), Ui::outline(),
                       lookOn ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        const char* note = targetIsAdmin ? tr("Admin profile cannot be removed")
                         : !actorIsAdmin ? tr("Only the admin can remove a player")
                                         : tr("Removing also clears their scores");
        tft.drawString(note, W / 2, static_cast<int16_t>(H - 20), Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    if (phase_ == Phase::Games) {
        /* Read-only unless the admin is the one looking. The hint line has to
         * say which it is: a checkbox that looks live and does nothing is
         * worse than one that admits it is locked. */
        const bool canEdit = board.isAdminProfile(board.activeProfile());

        drawTitle(host);
        Ui::drawButton(tft, gamesBackRect(W), tr("Back"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);

        const uint8_t visible = visibleGameRows(H);
        for (uint8_t row = 0; row < visible; ++row) {
            const uint8_t gi = gameScroll_ + row;
            if (gi >= listedApps(board)) break;
            const AppDefinition& app = playerChoosableAt(gi);
            const Rect r = gameCheckRect(row, W);
            const bool on = board.gameVisibleFor(app.visibilityKey(), menuFor_,
                                                 app.defaultVisible());
            /* The theme's green, or that green most of the way back to the
             * surface where the list is only being read. */
            const uint16_t tick = canEdit ? Ui::success()
                                          : Ui::mix(Ui::surface(), Ui::success(), 45);
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
            tft.fillRoundRect(r.x + 4, r.y + 6, 16, 16, 3, on ? tick : Ui::panel());
            tft.drawRoundRect(r.x + 4, r.y + 6, 16, 16, 3, Ui::outline());
            if (on) {
                Ui::drawTick(tft, static_cast<int16_t>(r.x + 12), static_cast<int16_t>(r.y + 13),
                             Ui::onFill(tick));
            }
            tft.setTextColor(canEdit ? Ui::text() : Ui::muted(), Ui::surface());
            tft.setTextDatum(ML_DATUM);
            tft.drawString(tr(app.label()), r.x + 28, r.y + r.h / 2, Ui::Type::Text);
        }

        const bool canPrev = gameScroll_ > 0;
        const bool canNext = gameScroll_ + visible < listedApps(board);
        Ui::drawPagerButton(tft, gamesPrevRect(H), tr("Prev"), canPrev);
        Ui::drawPagerButton(tft, gamesNextRect(W, H), tr("Next"), canNext);

        const uint8_t page  = static_cast<uint8_t>(gameScroll_ / visible + 1);
        const uint8_t pages = static_cast<uint8_t>((listedApps(board) + visible - 1) / visible);
        char pager[8];
        snprintf(pager, sizeof(pager), "%u/%u", page, pages);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(pager, W / 2, static_cast<int16_t>(H - 18), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    // ---- rename / create ----
    renderRename(host);
}
