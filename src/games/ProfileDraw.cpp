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
#include "PlayerBubbles.h"
#include "AppVersion.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/LauncherLayout.h"
#include "ui/NoticePlace.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/Stops.h"

using Lang::tr;

namespace {
/* The pencil that says Edit, inside a round of radius `r`: a barrel at half a
 * right angle and its point, clear of the three rows of the round's edge that
 * the d-pad's selector paints. */
void drawPencil(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint16_t ink, uint16_t ground) {
    const int16_t s = static_cast<int16_t>(r / 2);
    const int16_t t = static_cast<int16_t>((s + 1) / 2);
    const int16_t left = static_cast<int16_t>(cx - s + t), low = static_cast<int16_t>(cy + s - t);
    const int16_t far = static_cast<int16_t>(left + t), high = static_cast<int16_t>(low - t);
    tft.fillTriangle(cx + s - t, cy - s, cx + s, cy - s + t, left, high, ink);
    tft.fillTriangle(cx + s, cy - s + t, left, high, far, low, ink);
    tft.fillTriangle(left, high, far, low, cx - s, cy + s, ink);
    if (r >= 14) tft.drawLine(left, high, far, low, ground);
}

/* Nobody's name may run under the next bubble. In twice where it is the
 * player in use, a pixel along, which is this font's bold. */
void drawUnder(Ui::Renderer& tft, const PlayerBubbles::Place& p, const char* name, uint16_t ink,
               bool bold) {
    char line[40];
    Ui::fitInto(tft, name, line, sizeof(line), static_cast<int16_t>(p.cell.w - (bold ? 1 : 0)),
                Ui::Type::Text);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(ink);
    tft.drawString(line, p.cx, p.nameY, Ui::Type::Text);
    if (bold) tft.drawString(line, p.cx + 1, p.nameY, Ui::Type::Text);
}

/* A fill and an outline of one square whose corners are round all the way:
 * what the selector stops on, and a circle. */
void drawRound(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint16_t fill, uint16_t edge) {
    tft.fillRoundRect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, r, fill);
    tft.drawRoundRect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, r, edge);
}

/* The first letter of a name as written in the current language, so between
 * characters and with a Hindi vowel sign it is drawn with. */
void firstLetter(const char* name, char* out, size_t size) {
    size_t n = 0;
    for (size_t most = 1; n == 0 && name[0] != '\0' && most <= strlen(name); ++most) {
        n = LangText::safeLength(name, most);
    }
    if (n >= size) n = 0;
    memcpy(out, name, n);
    out[n] = '\0';
    if (n == 1 && out[0] >= 'a' && out[0] <= 'z') out[0] = static_cast<char>(out[0] - 'a' + 'A');
}

PlayerBubbles::Tones tonesOf(uint8_t profile) {
    return PlayerBubbles::tones(profile == Board::GUEST_INDEX ? Ui::muted()
                                                              : PlayerBubbles::HUES[profile],
                                Ui::bg());
}

void drawLetter(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, const char* name,
                uint16_t ink) {
    char letter[16];
    firstLetter(name, letter, sizeof(letter));
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink);
    tft.setTextSize(r >= 40 ? 2 : 1);
    /* The font keeps rows under its capitals, twice as many at twice the size. */
    tft.drawString(letter, cx, static_cast<int16_t>(cy + (r >= 40 ? 4 : 1)), Ui::Type::Display);
    tft.setTextSize(1);
}
}   // namespace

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
        Ui::drawSpeakerIcon(tft, s, muted, Ui::bg());
        shownMuted_ = muted;
    }
    const Rect rotate = LauncherLayout::pickerRotateRect(W);
    const bool locked = !board.autoRotate();
    if (rotate.w > 0 && locked != shownLocked_) {
        tft.fillRect(rotate.x, rotate.y, rotate.w, rotate.h, Ui::bg());
        Ui::drawRotateIcon(tft, rotate, locked, Ui::bg());
        shownLocked_ = locked;
    }
    return true;
}

Rect ProfileApp::noticePlace(int16_t W) const {
    switch (phase_) {
        case Phase::Pick:     // 27: the strip is 30 rows
        case Phase::GuestNote:
            return NoticePlace::markRow(
                W, static_cast<int16_t>(10 + Ui::logoWidth(Ui::Logo::Word)), 27);
        case Phase::Menu:
            return NoticePlace::playerMenu(W);
        case Phase::Games:
        case Phase::Look:
            return NoticePlace::playerPage(W);
        case Phase::PinEntry:
            return NoticePlace::pinPage(W);
        default:
            return NoticePlace::playerName(W);
    }
}

bool ProfileApp::noticeRect(GameHost& host, Rect& place) {
    place = noticePlace(static_cast<int16_t>(host.display().width()));
    return true;
}

/* Every phase's title but the picker's and the note about Guest's, whose is
 * the mark. */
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
    const Rect place = noticePlace(W);
    const char* words = picture_ ? nullptr : host.headerNotice();
    if (phase_ == Phase::Pick || phase_ == Phase::GuestNote) {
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

/* The badge at the left of the row Done is on. Its own small rect is cleared
 * first, so a reading that becomes unusable leaves nothing behind; nothing
 * else on the screen is touched. */
void ProfileApp::drawBatterySlot(Ui::Renderer& tft, int16_t W, int16_t H, int8_t percent,
                                 int8_t charger) {
    shownPct_ = percent;
    shownCharger_ = charger;
    /* Its width at 100, the one it always has; 0 on a board with no battery
     * sense, which has no badge. */
    const int16_t badge = Ui::batteryBadgeWidth(tft, 100);
    if (badge <= 0) return;
    const Rect done = doneRect(W, H);
    const int16_t cy = static_cast<int16_t>(done.y + done.h / 2);
    tft.fillRect(9, static_cast<int16_t>(cy - 9), static_cast<int16_t>(badge + 2), 18, Ui::bg());
    Ui::drawBatteryBadge(tft, static_cast<int16_t>(10 + badge / 2), cy, percent, Ui::bg(), charger == 1);
}

void ProfileApp::drawPlayer(GameHost& host, uint8_t place, uint8_t profile, bool inUse) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const PlayerBubbles::Place p = PlayerBubbles::place(
        place, static_cast<int16_t>(tft.width()), static_cast<int16_t>(tft.height()), inUse);
    const PlayerBubbles::Tones tones = tonesOf(profile);
    char name[40];
    strlcpy(name, board.shownProfileName(profile), sizeof(name));
    if (inUse) {
        tft.fillCircle(p.cx, p.cy, p.r + PlayerBubbles::RING + PlayerBubbles::RING_W - 1, tones.fill);
        tft.fillCircle(p.cx, p.cy, p.r + PlayerBubbles::RING - 1, Ui::bg());
    }
    drawRound(tft, p.cx, p.cy, p.r, tones.fill, tones.fill);
    /* The d-pad starts on who played last (issue 157): the bubble's own
     * square, never its pencil. */
    if (inUse && !picture_) {
        Ui::setNextStop(Rect{static_cast<int16_t>(p.cx - p.r), static_cast<int16_t>(p.cy - p.r),
                             static_cast<int16_t>(2 * p.r + 1), static_cast<int16_t>(2 * p.r + 1)});
    }
    drawLetter(tft, p.cx, p.cy, p.r, name, tones.ink);
    drawUnder(tft, p, name, Ui::text(), inUse);
    if (profile == Board::GUEST_INDEX) return;
    drawRound(tft, p.px, p.py, p.pr, Ui::panel(), Ui::seenOn(Ui::muted(), Ui::bg()));
    drawPencil(tft, p.px, p.py, p.pr, Ui::text(), Ui::panel());
    /* The only sign that this one will ask for a PIN, so it has to be seen
     * before the tap and not after. */
    if (board.isAdminProfile(profile)) {
        Ui::drawAdminSign(tft, Rect{static_cast<int16_t>(p.lx - p.lr), static_cast<int16_t>(p.ly - p.lr),
                                    static_cast<int16_t>(2 * p.lr + 1), static_cast<int16_t>(2 * p.lr + 1)},
                          Ui::text(), Ui::bg());
    }
}

void ProfileApp::drawAddPlayer(Ui::Renderer& tft, uint8_t place) {
    const PlayerBubbles::Place p = PlayerBubbles::place(
        place, static_cast<int16_t>(tft.width()), static_cast<int16_t>(tft.height()));
    drawRound(tft, p.cx, p.cy, p.r, Ui::bg(), Ui::seenOn(Ui::muted(), Ui::bg()));
    const int16_t arm = static_cast<int16_t>(p.r * 2 / 5);
    const int16_t thick = static_cast<int16_t>(max<int16_t>(1, p.r / 16));     // each side of the middle
    tft.fillRect(p.cx - arm, p.cy - thick, 2 * arm + 1, 2 * thick + 1, Ui::text());
    tft.fillRect(p.cx - thick, p.cy - arm, 2 * thick + 1, 2 * arm + 1, Ui::text());
    drawUnder(tft, p, tr("Add Player"), Ui::text(), false);
}

/* Guest's own bubble, larger, and what choosing it means. */
void ProfileApp::renderGuestNote(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    drawHeaderStrip(tft, W, H);
    if (host.headerNotice() != nullptr) drawTitle(host);
    const Rect ok = noteOkRect(W, H);
    char lines[3][Ui::WRAP_LINE_MAX];
    const uint8_t n = min<uint8_t>(3, Ui::wrapLines(tft, tr("Guest's scores are not saved."),
                                                    static_cast<int16_t>(W - 24), Ui::Type::Text, lines, 3));
    const int16_t words = static_cast<int16_t>(ok.y - 14 - n * 20);
    const int16_t heading = static_cast<int16_t>(words - 34);
    const int16_t room = static_cast<int16_t>(heading - 10 - 38);
    const int16_t r = static_cast<int16_t>(min<int16_t>(PlayerBubbles::MOST_R, room / 2));
    const int16_t cy = static_cast<int16_t>(38 + room / 2);
    const PlayerBubbles::Tones tones = tonesOf(Board::GUEST_INDEX);
    tft.fillCircle(W / 2, cy, r, tones.fill);       // a picture, not a control
    drawLetter(tft, static_cast<int16_t>(W / 2), cy, r, host.board().shownProfileName(Board::GUEST_INDEX),
               tones.ink);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    char title[96];
    Ui::fitInto(tft, tr("Playing as Guest"), title, sizeof(title), static_cast<int16_t>(W - 16),
                Ui::Type::Display);
    tft.drawString(title, W / 2, heading, Ui::Type::Display);
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], W / 2, words + i * 20, Ui::Type::Text);
    }
    tft.setTextDatum(TL_DATUM);
    Ui::drawButton(tft, ok, tr("OK"), Ui::goFill(), Ui::outline(), Ui::inkFor(Ui::goFill()), false,
                   Ui::Type::Text);
    Ui::setNextStop(ok);
}

void ProfileApp::renderPick(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    drawHeaderStrip(tft, W, H);
    if (!picture_ && host.headerNotice() != nullptr) drawTitle(host);

    /* Lock and Mute, which every other screen has in its top bar. The taps
     * are the runtime's (headerControls()), so nothing here tests them. */
    const Rect lock = LauncherLayout::pickerLockRect(W);
    char ask[96];
    Ui::fitInto(tft, tr("Choose your profile"), ask, sizeof(ask), static_cast<int16_t>(lock.x - 14),
                Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(ask, 10, 33, Ui::Type::Text);
    Ui::drawLockIcon(tft, Ui::signBox(lock), Ui::inkFor(Ui::bg()), Ui::bg());
    if (Board::hasSound()) {
        Ui::drawSpeakerIcon(tft, LauncherLayout::pickerSpeakerRect(W), !board.soundEnabled(),
                            Ui::bg());
        shownMuted_ = !board.soundEnabled();
    }
    Ui::drawPhoneIcon(tft, LauncherLayout::pickerPhoneRect(W), Ui::bg());
    shownLocked_ = !board.autoRotate();
    Ui::drawRotateIcon(tft, LauncherLayout::pickerRotateRect(W), shownLocked_, Ui::bg());

    const uint8_t rows = rowCount(board);
    for (uint8_t place = 0; place < rows; ++place) {
        const uint8_t prof = profileForRow(board, place);
        drawPlayer(host, place, prof, prof == board.activeProfile());
    }
    if (rows < PlayerBubbles::PLACES) drawAddPlayer(tft, rows);

    if (doneShown(board)) {
        Ui::drawButton(tft, doneRect(W, H), tr("Done"), Ui::panel(), Ui::outline(), Ui::text(), false,
                       Ui::Type::Text);
    }
    drawBatterySlot(tft, W, H, board.getBatteryPercent(), board.batteryCharger());
    /* Every bubble and pencil is a stop, however few players there are. */
    Ui::setBoardStops(Rect{0, PlayerBubbles::GRID_TOP, W,
                           static_cast<int16_t>(H - PlayerBubbles::FOOT_H - PlayerBubbles::GRID_TOP)},
                      true);
    tft.setTextDatum(TL_DATUM);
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
 * It has seven phases with different layouts, it carries the admin PIN pad, and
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
    /* The picker and Guest's card name where a key's selector starts; the
     * menu, the PIN pad, a rename and the games list name nothing, so the
     * list's bubble is not taken for one of their controls (issue 157). */
    if (phase_ != Phase::Pick && phase_ != Phase::GuestNote) Ui::setNextStop(Rect{});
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
        Ui::clearBoardStops();
        renderPinDots(host);
        return;
    }
    if (phase_ == Phase::Look) {
        Ui::clearBoardStops();
        renderLook(host);
        return;
    }

    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TC_DATUM);

    if (phase_ == Phase::Pick) {
        renderPick(host);
        return;
    }
    Ui::clearBoardStops();
    if (phase_ == Phase::GuestNote) {
        renderGuestNote(host);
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
