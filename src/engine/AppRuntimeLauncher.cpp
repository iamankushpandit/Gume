// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include <string.h>
#include "AppVersion.h"
#include "engine/GroupGames.h"
#include "engine/NearbyPlay.h"
#include "hal/BleBeacon.h"
#include "hal/Clock.h"
#include "hal/Watchdog.h"
#include "ui/GreyRenderer.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/LauncherLayout.h"
#include "ui/Stops.h"
#if GUME_CARD_GAMES
#include "ui/HeaderSigns.h"
#include "wasm/WasmApp.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmShelf.h"
#endif

namespace {
/* What the console says and does, from LauncherLayout's one layout of it
 * (HeaderLayout::layout()): every sign in its column, the time over the
 * battery, the console's ID by the name, and the line between the two parts.
 * Only what is there is drawn. The clock's place is kept for renderClock()'s
 * minute repaint. */
void drawStatusGroup(Ui::Renderer& tft, Board& board, Board::LayoutMode mode, int16_t lW,
                     int16_t& clockX, int16_t& clockY, int16_t& clockW) {
    using namespace HeaderLayout;
    const Layout& L = LauncherLayout::header(mode, lW);
    const uint16_t ground = Ui::surface();
    const uint16_t ink = Ui::inkFor(ground);
    auto rect = [](const Box& b) { return Rect{b.x, b.y, b.w, b.h}; };

    tft.drawFastVLine(L.lineX, L.lineY0, static_cast<int16_t>(L.lineY1 - L.lineY0), Ui::outline());

    if (!L.sign[Check].empty()) {
        Ui::drawSyncBadge(tft, L.sign[Check].cx(), L.sign[Check].cy(), Clock::checked(), ground);
    }
    clockW = tft.textWidth(Clock::timeText(), Ui::Type::Text);
    clockX = L.time.right();
    clockY = static_cast<int16_t>(L.time.cy() + 1);
    if (!L.time.empty()) {
        tft.setTextColor(Ui::text(), ground);
        tft.setTextDatum(MR_DATUM);
        tft.drawString(Clock::timeText(), clockX, clockY, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
    }
    if (!L.sign[Gear].empty()) Ui::drawGearIcon(tft, rect(L.sign[Gear]), ink, ground);
    if (!L.sign[Search].empty()) Ui::drawSearchSign(tft, rect(L.sign[Search]), ground);
#if GUME_CARD_GAMES
    /* Is a card in the slot -- as the console last found it. */
    if (!L.sign[Card].empty()) {
        Ui::drawSdSign(tft, static_cast<int16_t>(L.sign[Card].cx() - Ui::SD_W / 2), L.sign[Card].y,
                       WasmFiles::cardState() > 0, ground);
    }
#endif
    /* The padlock and the speaker, the phone and the rotation lock: drawn
     * here, their presses taken by the runtime before update() sees them. */
    if (!L.sign[Lock].empty()) Ui::drawLockIcon(tft, rect(L.sign[Lock]), ink, ground);
    if (!L.sign[Speaker].empty()) {
        Ui::drawSpeakerIcon(tft, rect(slot(L.sign[Speaker])), !board.soundEnabled(), ground);
    }
    if (!L.sign[Phone].empty()) Ui::drawPhoneIcon(tft, rect(slot(L.sign[Phone])), ground);
    if (!L.sign[Rotate].empty()) {
        Ui::drawRotateIcon(tft, rect(slot(L.sign[Rotate])), !board.autoRotate(), ground);
    }
    if (!L.sign[Wifi].empty()) Ui::drawWifiBadge(tft, L.sign[Wifi].cx(), L.sign[Wifi].cy(), ground);
    if (!L.sign[Bluetooth].empty()) Ui::drawBleBadge(tft, L.sign[Bluetooth].cx(), L.sign[Bluetooth].cy(), ground);
    if (!L.battery.empty()) {
        Ui::drawBatteryBadge(tft, L.battery.cx(), L.battery.cy(), board.getBatteryPercent(), ground,
                             board.batteryCharger() == 1);
    }
    /* This console's ID while the beacon is on the air: an outline and four
     * small letters, to be read out. Outline only, so the d-pad's selector
     * does not take it for a control. */
    if (!L.id.empty() && BleBeacon::active()) {
        const int16_t r = LauncherLayout::nameRadius();
        tft.drawRoundRect(L.id.x, L.id.y, L.id.w, L.id.h, r, LauncherLayout::nameOutline());
        tft.setTextColor(ink, ground);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(BleBeacon::configured().deviceId, L.id.cx(), static_cast<int16_t>(L.id.cy() + 1),
                       Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
    }
}
}


uint8_t BrainoApp::launcherEntryCount() {
    return appVisibleCount(board_);
}

/* Against the live panel, because the portrait grid depends on its size. The
 * launcher's rotation is applied before its begin(), so this is always the
 * orientation the page is about to be drawn in. */
uint8_t BrainoApp::launcherPageSize() {
    return LauncherLayout::pageSize(board_.layoutMode(),
                                    static_cast<int16_t>(renderer_.width()),
                                    static_cast<int16_t>(renderer_.height()));
}

const AppDefinition& BrainoApp::launcherEntry(uint8_t filteredIndex) {
    return appVisibleAt(board_, filteredIndex);
}

bool BrainoApp::cardGameRefused(const AppDefinition& app) {
#if GUME_CARD_GAMES
    if (WasmShelf::mayRun(board_, app, wasmApp().chosen())) return false;
    Serial.printf("[apps] '%s' is a card game this player was not given: not opened\n",
                  WasmShelf::holds(app) ? app.id() : wasmApp().chosen());
    return true;
#else
    (void)app;
    return false;
#endif
}

bool BrainoApp::openCardGameRefused() {
#if GUME_CARD_GAMES
    if (activeApp_ == nullptr || !WasmShelf::runsWasm(*activeApp_)) return false;
    /* On its splash, or on the page that says why it is not played here, it
     * is the game chosen; once begun it has a name of its own. */
    const char* name = activeGame_ == &wasmApp() ? wasmApp().openName() : wasmApp().chosen();
    if (WasmShelf::mayRunFile(board_, name)) return false;
    Serial.printf("[apps] '%s' is a card game this player was not given: not opened\n", name);
    return true;
#else
    return false;
#endif
}

void BrainoApp::openApp(const AppDefinition& app) {
    if (&app == GroupGames::tile()) {
        /* The platform's, drawn over the launcher, so that is where leaving
         * them leads, from the search as well. */
        board_.playSound(Sound::Select);
        if (activeGame_ != &launcher_) goHome();
        GroupGames::open();
        return;
    }
    /* Asked before anything moves: the splash below does not pass through
     * launch(), so this door needs the card-game rule as much as that one. */
    if (cardGameRefused(app)) return;
    /* Opening a tile. This is the console's one confirmation noise and it is
     * deliberately here rather than in launch(): launch() is also how the
     * runtime returns to a screen after a lock or a wake, and a chirp on
     * waking a device that has been in a bag is not a confirmation of
     * anything. */
    board_.playSound(Sound::Select);
#if GUME_CARD_GAMES
    /* SPIKE: a tile of the card's runs its file -- through the splash, like
     * any game. */
    if (WasmShelf::holds(app)) wasmApp().choose(WasmShelf::fileOf(app));
#endif
    /* A game opens on its splash -- here, not in launch(), for the same
     * reason as the chirp: a return to a game after the lock or the saver
     * is not an opening. */
    if (app.isCatalogApp() && app.availableTo(board_) && app.playableHere()) {
        showSplash(app);
        return;
    }
    launch(app);
}

void BrainoApp::launch(const AppDefinition& app) {
    /* Every way into an app comes through here -- a tile, the gear, a button
     * on another screen, the d-pad's selector, a return from the lock -- so
     * this is the one place an admin-only app is refused to anyone else.
     * Hiding the tile and the gear is what the player sees; this is what
     * holds if some route was missed. Nothing changes: the screen that was
     * up stays up. */
    if (!app.availableTo(board_)) {
        Serial.printf("[apps] '%s' is the admin's: not opened for this player\n", app.id());
        return;
    }
    /* A game from a card is the administrator's until given, by any route:
     * a tile, the serial console's `wasm <name>`, a return from the lock. */
    if (cardGameRefused(app)) return;
    if (deferMove(DeferredMove::Launch, &app)) return;
    /* A game this console does not play is never entered, by any route: its
     * dimmed tile, the d-pad's selector, or the way back from sleep to the
     * screen that says so. */
    if (!app.playableHere()) {
        showCompatibility(app);
        return;
    }
    leaveActiveGame();
    proceedInto(app);
}

void BrainoApp::proceedInto(const AppDefinition& app) {
    /* A game this player left with something in it is still in memory:
     * bring it back, or ask, before begin() throws it away. See
     * Game::keepsGame() and AppRuntimeKeep.cpp. */
    switch (keptHow(app)) {
        case Game::Keep::Ask:
            askCarryOn(app);
            return;
        case Game::Keep::Quietly:
            resumeKept(app);
            return;
        case Game::Keep::No:
            break;
    }
    enterApp(app, false, 0);
}

const char* LauncherApp::title() const {
    return "Launcher";
}

void LauncherApp::begin(GameHost& host) {
    host.content().scan();
    clampPage(host);
    markFullDirty();
}

/* The launcher as a picture for the tour, on the page asked for: drawn by the
 * code that draws the real one, so it cannot show anything that is not
 * there. It is not the active screen and takes no press, and it leaves the
 * launcher on the page it was on: the tour can end on Expansions' page, and
 * the launcher opens after it on the one the player had. */
void LauncherApp::drawAsPicture(GameHost& host, uint8_t page) {
    const uint8_t was = page_;
    page_ = page;
    railDown_ = false;
    clampPage(host);
    requestRender();
    picture_ = true;
    render(host);
    picture_ = false;
    clearDirty();
    page_ = was;
}

/* The slot an app's tile is in for the player who is up -- page and place,
 * as render() lays them out -- or -1 if that player has no tile for it. */
int LauncherApp::slotOf(GameHost& host, const char* id) {
    const uint8_t total = host.launcherEntryCount();
    const uint8_t pageSize = host.launcherPageSize();
    buildLetters(host);
    const uint8_t slots = slotCount(total, pageSize);
    for (uint8_t slot = 0; slot < slots; ++slot) {
        const int index = slotEntry(slot, total, pageSize);
        if (index >= 0 && strcmp(host.launcherEntry(static_cast<uint8_t>(index)).id(), id) == 0) {
            return slot;
        }
    }
    return -1;
}

Rect LauncherApp::railBox(GameHost& host) const {
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());
    const Board::LayoutMode mode = host.board().layoutMode();
    return LauncherLayout::railArea(mode, w, h, LauncherLayout::railWidth(mode, w, h, letters_.count));
}

void LauncherApp::clampPage(GameHost& host) {
    const uint8_t pageSize = host.launcherPageSize();
    buildLetters(host);
    const uint8_t pages = max<uint8_t>(1, (slotCount(host.launcherEntryCount(), pageSize) + pageSize - 1) / pageSize);
    if (page_ >= pages) {
        page_ = static_cast<uint8_t>(pages - 1);
    }
}

void LauncherApp::update(GameHost& host, const TouchPoint& touch) {
    /* A finger on the rail scrubs: every letter it passes turns to that
     * letter's page, until it lifts. */
    if (railDown_) {
        if (!touch.down) {
            railDown_ = false;
            return;
        }
        scrubRail(host, touch);
        return;
    }
    if (!touch.justPressed) {
        return;
    }
    Board& board = host.board();
    const int16_t lW = host.display().width();
    const int16_t lH = host.display().height();
    const Board::LayoutMode mode = board.layoutMode();

    /* The name's button is empty until the header has been drawn once. The
     * padlock and the rest of that row are the runtime's, and never get here. */
    const LauncherLayout::Press on = LauncherLayout::pressAt(mode, lW, nameButton(), touch.x, touch.y);
    if (on == LauncherLayout::Press::Name) {
        host.openProfiles();
        return;
    }
    if (on == LauncherLayout::Press::Gear) {
        host.openSettings();
        return;
    }
    if (on == LauncherLayout::Press::Search) {
        host.playSound(Sound::Select);
        host.openSearch();
        return;
    }

    const uint8_t pageSize = host.launcherPageSize();
    buildLetters(host);
    const uint8_t pages = max<uint8_t>(1, (slotCount(host.launcherEntryCount(), pageSize) + pageSize - 1) / pageSize);
    if (LauncherLayout::pagerPrevRect(lW, lH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ > 0) {
        --page_;
        host.playSound(Sound::Tap);
        requestGridPaint();
        return;
    }
    if (LauncherLayout::pagerNextRect(lW, lH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) &&
        page_ + 1 < pages) {
        ++page_;
        host.playSound(Sound::Tap);
        requestGridPaint();
        return;
    }

    if (onSearchStop(host, touch)) {
        host.playSound(Sound::Select);
        host.openSearch();
        return;
    }
    if (scrubRail(host, touch)) {
        railDown_ = true;
        return;
    }

    const uint8_t start = page_ * pageSize;
    const uint8_t count = host.launcherEntryCount();
    const int16_t railW = LauncherLayout::railWidth(mode, lW, lH, letters_.count);
    for (uint8_t slot = 0; slot < pageSize; ++slot) {
        const int index = slotEntry(static_cast<uint8_t>(start + slot), count, pageSize);
        if (index < 0) {
            continue;
        }
        if (LauncherLayout::tileRect(slot, mode, lW, lH, railW).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.openApp(host.launcherEntry(static_cast<uint8_t>(index)));
            return;
        }
    }
}

/* Everything above the tile grid. Extracted from render() so that a change
 * confined to the header -- the clock ticking over, the battery badge, a
 * notification arriving -- repaints the header alone instead of wiping the
 * panel and redrawing every tile with it. See Game::renderChrome().
 *
 * It paints its own background and takes nothing from the caller, so it is
 * correct over a live screen as well as over a freshly cleared one. */
/* The launcher's clock alone, at the minute -- see Game::renderClock(). Only
 * at the same width: the time ends at its sync check and grows to the left, so
 * a narrower one would leave the end of the last one standing. That minute is
 * the header's to repaint. */
bool LauncherApp::renderClock(GameHost& host) {
    Ui::Renderer& tft = host.display();
    if (static_cast<int16_t>(tft.width()) != clockScreenW_ ||
        tft.textWidth(Clock::timeText(), Ui::Type::Text) != clockW_) {
        return false;
    }
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(clockDatum_);
    tft.drawString(Clock::timeText(), clockX_, clockY_, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    return true;
}

void LauncherApp::drawHeader(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t lW = static_cast<int16_t>(tft.width());
    const Board::LayoutMode mode = board.layoutMode();
    const bool tall = (mode == Board::LayoutMode::Vertical);
    const int16_t headerH = LauncherLayout::headerHeight(mode);

    tft.fillRect(0, 0, lW, headerH, Ui::surface());
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(ML_DATUM);

    if (tall) {
        /* Title left, copyright right, on one row.
         *
         * The title used to be centred and the copyright was not drawn at all;
         * squeezed into the 68..78 gap under the badges it was legible but
         * cramped. Sharing the title row is the only placement with real air
         * around it, and it costs the centred title -- worth it, and it now
         * matches both the landscape launcher and the Profiles header.
         *
         * At 240px: "Braino!" at font 4 runs from x=10 to about x=80, the
         * copyright at font 1 is ~108px right-aligned to x=232, so it starts
         * near x=124. Roughly 44px of air between them. That slack is the whole
         * budget -- a longer product name eats it, so re-measure this row before
         * changing BRAINO_PRODUCT_NAME. Nothing else uses y=4..30 in portrait;
         * the rows under the rule begin at y=35. */
        tft.setTextDatum(ML_DATUM);
        /* THE MARK, WITH ITS TRADE MARK SIGN -- not the name in font 4.
         *
         * The wordmark variant is cut to a font-4 heading's height, so the row
         * keeps its geometry, but it is 107px wide against the text's ~84.
         * At 240 that leaves about 7px of air before the copyright, which is
         * right-aligned and about 108px wide. That is the whole budget for
         * this row: re-measure it before putting anything else on it. */
        drawMarkRow(tft, 0);
        drawRule(host);
    } else {
        /* The same mark in landscape, where the copyright sits on its own row
         * underneath. */
        Ui::drawLogo(tft,
                     static_cast<int16_t>(10 + Ui::logoCentre(Ui::Logo::Word)),
                     16, Ui::text(), Ui::Logo::Word);
        Ui::drawCopyright(tft, 10, 38, Ui::muted(), Ui::surface());
    }
    /* What the layout is told before anything of it is drawn: how wide the
     * time, the battery, the name and the ID are now. A change of any of them
     * is a repaint of the header, which is this. */
    {
        LauncherLayout::HeaderMeasures m;
        const char* name = board.shownProfileName(board.activeProfile());
        m.timeW = tft.textWidth(Clock::timeText(), Ui::Type::Text);
        m.batteryW = Ui::batteryBadgeWidth(tft, board.getBatteryPercent());
        m.nameTextW = tft.textWidth(name, Ui::Type::Text);
        m.nameCaptionW = tft.textWidth(name, Ui::Type::Caption);
        m.idW = BleBeacon::active()
                    ? static_cast<int16_t>(tft.textWidth(BleBeacon::configured().deviceId, Ui::Type::Caption) + 8)
                    : 0;
        m.copyrightEnd = static_cast<int16_t>(10 + Ui::copyrightWidth(tft));
        LauncherLayout::setHeaderMeasures(m);
    }
    drawName(host);
    const bool wasInPager = notice_.on == NoticePlace::On::Pager;
    placeNotice(host);
    const bool inPager = notice_.on == NoticePlace::On::Pager;
    if (!inPager && noticeWords(host) != nullptr) drawNotice(host);
    /* The header's gap closed or opened (a longer name, or
     * none of the administrator's gear) and took the notice to the pager row or back. A repaint of the
     * whole screen draws that row anyway. */
    if (inPager != wasInPager && !needsFullRender()) drawPagerMiddle(host);
    drawStatusGroup(tft, board, mode, lW, clockX_, clockY_, clockW_);
    clockScreenW_ = lW;
    clockDatum_ = MR_DATUM;
}

/* The rule under the mark's row in portrait; everything
 * else in the header is under it. Landscape has none. Apart from drawHeader() because the selector's ring crosses it. */
void LauncherApp::drawRule(GameHost& host) {
    if (host.board().layoutMode() != Board::LayoutMode::Vertical) return;
    Ui::Renderer& tft = host.display();
    tft.drawFastHLine(8, 30, static_cast<int16_t>(tft.width() - 16), Ui::shade(Ui::surface(), 150));
}

Rect LauncherApp::nameButton() const { return Rect{nameX_, nameY_, nameW_, nameH_}; }

/* Who is playing, as the button it is: a press on it opens the player picker.
 * Filled like any button, with no shadow, like the signs beside it.
 *
 * TWO FILLS, ONE INSIDE THE OTHER, AND NO OUTLINE DRAWN. A fill and an outline
 * of one rectangle is how a control tells both consoles' selectors that it is
 * one, and both have the name as a control of the header already: drawn that
 * way it would be two stops in one place. */
void LauncherApp::drawName(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const char* name = board.shownProfileName(board.activeProfile());
    const LauncherLayout::NameButton b = LauncherLayout::nameButton(
        board.layoutMode(), static_cast<int16_t>(tft.width()), tft.textWidth(name, Ui::Type::Text),
        tft.textWidth(name, Ui::Type::Caption));
    nameX_ = b.box.x;
    nameY_ = b.box.y;
    nameW_ = b.box.w;
    nameH_ = b.box.h;

    const int16_t r = LauncherLayout::nameRadius();
    const uint16_t fill = Ui::panel();
    const uint16_t ink = Ui::inkFor(fill);
    tft.fillRoundRect(b.box.x, b.box.y, b.box.w, b.box.h, r, LauncherLayout::nameOutline());
    tft.fillRoundRect(b.box.x + 1, b.box.y + 1, b.box.w - 2, b.box.h - 2, r > 0 ? r - 1 : 0, fill);

    /* Whole, whatever the name: the trim is a backstop for a panel too narrow
     * for nine letters at Caption, and there is none. The text paints no
     * ground of its own, which in Hindi reaches past the box. */
    char text[32];
    Ui::shortenInto(tft, name, text, sizeof(text), b.textW, b.font);
    const int16_t cy = static_cast<int16_t>(b.box.y + b.box.h / 2);
    /* Hindi's signs stand over their cell: two rows lower there is a row of
     * the button above them and one below the letters. A name somebody typed
     * is in Latin letters in every language. */
    const int16_t lower = Lang::tall() && !LangText::plain(text) ? 2 : 0;
    tft.setTextColor(ink);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(text, b.textX, cy + lower, b.font);
    tft.setTextDatum(TL_DATUM);
}

/* Kept from the last header paint: the runtime asks every frame. */
bool LauncherApp::noticeRect(GameHost& host, Rect& place) {
    (void)host;
    place = notice_.r;
    return place.w > 0;
}

void LauncherApp::placeNotice(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t lW = static_cast<int16_t>(tft.width());
    const Board::LayoutMode mode = board.layoutMode();
    const int16_t nameEnd = static_cast<int16_t>(nameX_ + nameW_);   // the button just drawn
    const int16_t copyEnd = static_cast<int16_t>(10 + Ui::copyrightWidth(tft));
    notice_ = NoticePlace::launcher(mode == Board::LayoutMode::Vertical, lW,
                                    static_cast<int16_t>(tft.height()),
                                    NoticePlace::leftPartEnd(mode, lW, nameEnd, copyEnd),
                                    static_cast<int16_t>(10 + Ui::logoWidth(Ui::Logo::Word)),
                                    LauncherLayout::groupLeft(mode, lW),
                                    LauncherLayout::headerHeight(mode));
}

/* The notice's place alone: the notice, or what is there without one. */
void LauncherApp::drawNotice(GameHost& host) {
    if (notice_.on == NoticePlace::On::Pager) {
        drawPagerMiddle(host);
        return;
    }
    Ui::Renderer& tft = host.display();
    const Rect& r = notice_.r;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::surface());
    if (const char* words = noticeWords(host)) {
        Ui::drawNoticeBox(tft, r, words);
    } else if (notice_.on == NoticePlace::On::MarkRow) {
        drawMarkRow(tft, r.x);
    }
}

/* Upright, the row with the mark at its left and the copyright at its right;
 * only the copyright where `from` is past the mark. */
void LauncherApp::drawMarkRow(Ui::Renderer& tft, int16_t from) {
    if (from <= 10) {
        Ui::drawLogo(tft, static_cast<int16_t>(10 + Ui::logoCentre(Ui::Logo::Word)), 16,
                     Ui::text(), Ui::Logo::Word);
    }
    Ui::drawCopyright(tft, static_cast<int16_t>(tft.width() - 8 - Ui::copyrightWidth(tft)), 13,
                      Ui::muted(), Ui::surface());
}

bool LauncherApp::renderChrome(GameHost& host) {
    drawHeader(host);
    return true;
}

/* Background and header. Only on a full repaint -- paging does not touch it. */
void LauncherApp::renderStatic(GameHost& host) {
    static_assert(MAX_TILES >= LauncherLayout::MAX_PAGE_SIZE,
                  "slotHasButton_ cannot cover every tile on a page");
    Ui::clear(host.display());
    drawHeader(host);
    /* The panel has just been wiped, so no slot has a frame on it any more. */
    for (uint8_t i = 0; i < MAX_TILES; ++i) {
        slotHasButton_[i] = false;
    }
}

/* The tile grid and the pager. This is what next/previous changes, and it is
 * all next/previous should cost: the header above is left alone.
 *
 * Every tile repaints its own rect opaquely -- Ui::drawButton fills it and the
 * label is drawn with the tile colour as its text background -- so a tile
 * erases the tile that was there. The two things that do NOT self-erase are
 * handled explicitly below: a slot with no entry on it, and the pager. */
void LauncherApp::renderDynamic(GameHost& host) {
    clampPage(host);

    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t lW = static_cast<int16_t>(tft.width());
    const int16_t lH = static_cast<int16_t>(tft.height());
    const Board::LayoutMode mode = board.layoutMode();
    const bool tall = (mode == Board::LayoutMode::Vertical);

    /* Still true here: the runtime clears the dirty flags AFTER render, so
     * this distinguishes "the whole screen was just wiped" from "only the
     * content changed". */
    const bool fullPaint = needsFullRender();

    const uint8_t pageSize = host.launcherPageSize();
    const uint8_t start = page_ * pageSize;
    const uint8_t total = host.launcherEntryCount();
    const LauncherLayout::Grid grid = LauncherLayout::grid(mode, lW, lH);
    buildLetters(host);
    const int16_t railW = LauncherLayout::railWidth(mode, lW, lH, letters_.count);
    /* A subtitle that does not fit across its tile goes onto two lines, in
     * both orientations. Landscape had one line, and on a 320x240 board that
     * cut every subtitle to about thirteen letters with no full stop. */
    const bool wrapSubtitles = true;
    const Styles styles = chooseStyles(host, total);
    Rect cameFromTile{};

    for (uint8_t slot = 0; slot < pageSize; ++slot) {
        const int index = slotEntry(static_cast<uint8_t>(start + slot), total, pageSize);
        if (index < 0) {
            /* Erase, do not skip. This used to `break`, which was correct only
             * because the whole screen had just been cleared. Paging from a
             * full page to a shorter last one now has to take the leftover
             * tiles off itself, or they stay on screen belonging to a page the
             * player is no longer on. */
            /* The erase has to cover the SHADOW as well as the tile.
             * Ui::drawButton draws its shadow at the same size, offset down
             * and right, so it sticks out past the tile's right and bottom
             * edges. Erasing exactly the tile rect left a two-pixel vertical
             * sliver and a three-pixel horizontal one -- a ghost L in every
             * empty slot on a short last page, belonging to a tile from the
             * page before. Derived from the offsets rather than typed, so the
             * two cannot drift. */
            const Rect empty = LauncherLayout::tileRect(slot, mode, lW, lH, railW);
            tft.fillRect(empty.x, empty.y,
                         static_cast<int16_t>(empty.w + Ui::BUTTON_SHADOW_DX),
                         static_cast<int16_t>(empty.h + Ui::BUTTON_SHADOW_DY),
                         Ui::bg());
            if (slot < MAX_TILES) {
                slotHasButton_[slot] = false;
            }
            continue;
        }
        const AppDefinition& entry = host.launcherEntry(static_cast<uint8_t>(index));
        const Rect r = LauncherLayout::tileRect(slot, mode, lW, lH, railW);
        /* From the palette, not from three literals. Every theme that existed
         * before this lists the same three colours, so nothing changed for
         * them -- but a theme made of four shades of green cannot have bright
         * blue, green and red rectangles as the first thing anyone sees. */
        /* A game this console does not play keeps its tile, dimmed: the
         * panel's fill as a grey in place of a tile colour, and everything
         * on it in greys too (GreyRenderer.h). It is still a button --
         * pressing it opens the Compatibility screen. */
        const bool dimmed = !entry.playableHere();
        const uint16_t fill = dimmed ? Grey::of(Ui::panel())
                                     : Ui::tileFill(LauncherLayout::tileFillIndex(slot, grid));
        /* The button itself is invariant across pages -- its rect comes from
         * the slot and its colour from `slot % 3`, neither of which a page
         * change touches. Ui::drawButton pushes TWO full tile areas (a shadow
         * roundrect and the fill) plus a bevel and an outline, so redrawing it
         * to change what is written inside it is about half the cost of paging
         * thrown away.
         *
         * On a full repaint it still has to be drawn. On a content change only
         * the interior is erased -- one plain fillRect inside the border,
         * cheaper than either roundrect -- and the icon and label go back on
         * top. The erase is not optional: glyph widths and icon shapes differ
         * between entries, so drawing the new content over the old leaves
         * fragments of it behind. */
        /* The frame is only reusable if there IS one. A slot that was empty on
         * the page before this holds bare background, so skipping the chrome
         * would leave a square of tile colour with no rounded edge, no border
         * and no shadow -- which is what "the tiles overlap" looks like. The
         * last page is a partial one whenever the app count is not a multiple
         * of the page size, so paging to the end and back is all it takes. */
        /* Nor if the frame there is the other kind: a dimmed tile's frame
         * is in another colour, so it cannot be kept for a bright one. */
        const bool hasFrame = (slot < MAX_TILES) && slotHasButton_[slot] &&
                              slotDimmed_[slot] == dimmed;
        if (fullPaint || !hasFrame) {
            Ui::GreyRenderer frame{tft};
            Ui::Renderer& on = dimmed ? static_cast<Ui::Renderer&>(frame) : tft;
            Ui::drawButton(on, r, "", fill, TFT_DARKGREY, TFT_WHITE);
            if (slot < MAX_TILES) {
                slotHasButton_[slot] = true;
                slotDimmed_[slot] = dimmed;
            }
        } else {
            /* Rounded, and concentric with the frame: the frame's outline is
             * a rounded rect of Ui::cornerRadius(), and a square erase two
             * pixels inside it took the outline's four corner pixels with
             * it on every page turn. Inset by two with a radius two less, it
             * stays two pixels inside the outline all the way round. What
             * the icon or label drew BEYOND this area stays: that is why
             * LauncherIcons.cpp keeps every icon inside its box (rule 3). */
            const int16_t inner = static_cast<int16_t>(
                Ui::cornerRadius() > 2 ? Ui::cornerRadius() - 2 : 0);
            tft.fillRoundRect(static_cast<int16_t>(r.x + 2), static_cast<int16_t>(r.y + 2),
                              static_cast<int16_t>(r.w - 4), static_cast<int16_t>(r.h - 4),
                              inner, fill);
        }

        if (dimmed) {
            Ui::GreyRenderer greys{tft, fill};
            drawTileContents(greys, entry, r, fill, tall, styles.title, styles.sub,
                             wrapSubtitles, styles.wideLines);
        } else {
            drawTileContents(tft, entry, r, fill, tall, styles.title, styles.sub,
                             wrapSubtitles, styles.wideLines);
        }
        if (cameFrom_ != nullptr && strcmp(entry.id(), cameFrom_) == 0) cameFromTile = r;
    }
    /* The game just left, if it is on the page Home shows: playing it again
     * is one OK. On any other page, or on that page come to later, nothing
     * is named and the selector stays where it is -- naming the tile when
     * its page came up took the ring off Next, and the next OK opened the
     * game instead of turning the page. Anywhere else the first tile, as the
     * selector would anyway. */
    if (!picture_) {
        const bool shown = cameFromTile.w > 0 &&
                           (cameFromPage_ == NO_PAGE || cameFromPage_ == page_);
        if (shown) {
            cameFromPage_ = page_;
            Ui::setNextStop(cameFromTile);
        } else {
            cameFrom_ = nullptr;
            Ui::setNextStop(Rect{});
        }
    }

    const uint8_t pages = max<uint8_t>(1, (slotCount(total, pageSize) + pageSize - 1) / pageSize);
    if (pages > 1) {
        Ui::drawPagerButton(tft, LauncherLayout::pagerPrevRect(lW, lH), Lang::tr("Prev"), page_ > 0);
        Ui::drawPagerButton(tft, LauncherLayout::pagerNextRect(lW, lH), Lang::tr("Next"),
                            page_ + 1 < pages);
    }
    drawPagerMiddle(host);
    drawRail(host, railW, pageSize, slotCount(total, pageSize));
    tft.setTextDatum(TL_DATUM);
}

/* Between Prev and Next: the page number, or -- while a notice is up and its
 * place is here (NoticePlace::launcher()) -- the notice. ONE OR THE OTHER,
 * NEVER BOTH. The number used to be cleared with an 80x24 box of its own,
 * narrower and lower than the notice's, so when a notice went the number came
 * back in the middle of what was left of it ("1/9" over the notice's words);
 * and with a single page the notice was not drawn at all. So the slot is
 * cleared whole, whichever it holds. It lies 6px clear of Prev and Next and
 * below the grid, so nothing else is touched. */
void LauncherApp::drawPagerMiddle(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Rect slot = NoticePlace::pagerMiddle(static_cast<int16_t>(tft.width()),
                                               static_cast<int16_t>(tft.height()));
    /* First, because what goes there can be narrower than what was there. */
    tft.fillRect(slot.x, slot.y, slot.w, slot.h, Ui::bg());
    const char* words = noticeWords(host);
    if (notice_.on == NoticePlace::On::Pager && words != nullptr) {
        Ui::drawNoticeBox(tft, slot, words);
        return;
    }
    const uint8_t pageSize = host.launcherPageSize();
    const uint8_t pages = static_cast<uint8_t>(
        (slotCount(host.launcherEntryCount(), pageSize) + pageSize - 1) / pageSize);
    if (pages <= 1) return;
    char pageText[8];
    snprintf(pageText, sizeof(pageText), "%u/%u", page_ + 1, pages);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(pageText, tft.width() / 2, static_cast<int16_t>(slot.y + 14), Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}
