// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "engine/NearbyPlay.h"
#include "ui/Lang.h"

/* Notices -- which one is up, where it goes, and when.
 *
 * A low battery, a newer firmware, Nearby and showBenchNotice()'s words can
 * each raise one, and they share one place. They are gathered here rather than
 * spread through the runtime because the thing that actually matters about
 * them is a single decision -- which one wins, and how little of the panel is
 * repainted for it -- and that decision is unreadable when its halves live in
 * different places.
 *
 * Nothing here repaints the screen. A notice goes in the top bar, or in the
 * place a screen without one says it has (Game::noticeRect()), and coming or
 * going repaints that alone. For a screen with neither -- there is none today
 * -- it is a strip along the bottom: arriving paints the strip, and leaving
 * has the screen redraw the strip and no more.
 * See settleNotice().
 */
/* Painted when it first appears and when its words change -- not on every
 * frame, and no longer after every repaint of the screen either, because the
 * screen cannot draw on it. Repainting a strip at 50Hz for five seconds would
 * spend milliseconds a frame redrawing text that has not changed, and the
 * frame budget is 20ms for everything. */
/* The battery warning goes by the percentage -- at or below 15%, escalating
 * at 5% -- and is not raised while the platform says it is charging. An ESP32
 * board has no such verdict to give, so on its charger the warning clears once
 * the reading climbs back over the threshold. */
/* Announce a newer firmware, once a day, to whoever is holding the device.
 *
 * Deliberately not admin-only. The person who can act on this is often not the
 * person playing, and a notice only the admin profile ever sees would be
 * invisible on a console that spends its life logged in as a young player -- which is
 * every console. So the wording carries the instruction instead: it names the
 * version and says who to ask, which is something a young player can act on
 * and an administrator can act on directly.
 *
 * The daily gate and the "have we already said this version" test both live in
 * Board, persisted, because both have to survive a power cycle -- see
 * Board::updateNoticeDue(). Nothing here decides when; it only draws.
 *
 * The string is composed once, when the banner is raised, and not rebuilt per
 * frame: the strip repaints from updateBanner_ for as long as it is up. It
 * measures 36 characters at the longest plausible version, inside the 40 the
 * strip fits at font 2 on a 320px panel, so it does not scroll -- and should
 * not be made to. Scrolling would mean repainting the strip on every frame
 * for five seconds, which is exactly what painting it once exists to avoid. */
void BrainoApp::tickUpdateNotice(uint32_t nowMs) {
    if (updateBannerActive_) {
        if (nowMs - updateBannerShownMs_ >= UPDATE_BANNER_MS) {
            updateBannerActive_ = false;
            requestBannerRepaint();
        }
        return;
    }
    if (!board_.updateNoticeDue()) return;

    composeUpdateNotice();
    updateBannerActive_ = true;
    updateBannerShownMs_ = nowMs;
    board_.markUpdateNoticeShown();
    requestBannerRepaint();
}

void BrainoApp::composeUpdateNotice() {
    snprintf(updateBanner_, sizeof(updateBanner_),
             Lang::tr("%s available - ask admin to update"), board_.latestKnownVersion());
}

/* THE LANGUAGE CHANGED, from Settings, the first set-up or a cable: whoever
 * changed it called Lang::setCurrent() and nothing else, and this is found by
 * looking, once a frame, before the screen draws. Everything on the panel is
 * in the old words, so this is a scene change and earns the full repaint.
 *
 * A composed notice is worse than old: its letters are coded for the language
 * it was written in (ui/LangText.h) and would come out as others. The update
 * notice is written again; the ones from Nearby are news already old, and
 * go. */
void BrainoApp::tickLanguage() {
    if (languageDrawn_ == Lang::current()) return;
    languageDrawn_ = Lang::current();
    composeUpdateNotice();
    NearbyPlay::dropNotices();
    requestBannerRepaint();
    /* The question on the way into a game holds words already put together in
     * the last language. Home asks nothing and loses nothing: the game goes
     * on waiting, and its tile asks again. */
    if (activeGame_ == &carryOn_) {
        goHome();
        return;
    }
    if (activeGame_ != nullptr) activeGame_->requestRender();
}

void BrainoApp::tickBatteryWarning(uint32_t nowMs) {
    if (batteryCheckMs_ != 0 && nowMs - batteryCheckMs_ < BATTERY_CHECK_MS) {
        return;
    }
    batteryCheckMs_ = nowMs;

    /* "Time to charge" on a device the platform says is charging tells the
     * player to do what they have just done. Only where it is told: an ESP32
     * board answers -1 and is warned as before. */
    const bool onCharger = board_.batteryCharger() == 1;
    const uint8_t level = onCharger                  ? 0
                        : board_.isBatteryCritical() ? 2
                        : board_.isBatteryLow()      ? 1
                                                     : 0;

    if (level != batteryWarnLevel_) {
        batteryWarnLevel_ = level;
        /* Crossing a threshold -- in either direction -- restarts the cycle,
         * so going from low to critical says so at once instead of waiting out
         * the repeat interval left over from the milder warning. */
        batteryEverHidden_ = false;
        if (batteryBanner_ != nullptr) {
            batteryBanner_ = nullptr;
            requestBannerRepaint();
        }
    }

    if (level == 0) {
        if (batteryBanner_ != nullptr) {
            batteryBanner_ = nullptr;
            requestBannerRepaint();
        }
        return;
    }

    if (batteryBanner_ != nullptr) {
        if (nowMs - batteryShownMs_ >= BATTERY_BANNER_MS) {
            batteryBanner_ = nullptr;
            batteryHiddenMs_ = nowMs;
            batteryEverHidden_ = true;
            requestBannerRepaint();
        }
        return;
    }

    if (batteryEverHidden_ && nowMs - batteryHiddenMs_ < BATTERY_REPEAT_MS) {
        return;
    }
    batteryBanner_ = (level == 2) ? Lang::key("Battery empty - plug in the charger")
                                  : Lang::key("Battery low - time to charge");
    batteryShownMs_ = nowMs;
    requestBannerRepaint();
}

/* Asking for the notice to be looked at again: one has appeared, changed its
 * words, or gone. Nothing else is asked for.
 *
 * This has asked for less each time it was looked at. First it called
 * requestRender(), so the battery warning wiped the whole panel twice per
 * cycle, once to appear and once to leave, for as long as the cell stayed low.
 * Then it asked for the chrome, because the strip was painted over the header
 * and the header had to come back from underneath it. Now settleNotice()
 * repaints the place the notice is in and nothing else. */
void BrainoApp::requestBannerRepaint() {
    bannerNeedsPaint_ = true;
}

/* Priority order, and it is not arbitrary. A flat battery is about to end the
 * session whatever else is true; an update is a standing condition that will
 * still be there in five seconds; a poke is somebody waiting. The console's
 * own notice goes first only because somebody at a cable has just asked to
 * see it. */
const char* BrainoApp::noticeText() const {
    /* While the console is being set up, only what cannot wait: a newer
     * version and who is in the room are not questions being asked now. */
    if (setupOpen_) {
        return benchNoticeActive_          ? benchNotice_
             : (batteryBanner_ != nullptr) ? Lang::tr(batteryBanner_)
                                           : nullptr;
    }
    return benchNoticeActive_           ? benchNotice_
         : (batteryBanner_ != nullptr)  ? Lang::tr(batteryBanner_)
         : updateBannerActive_          ? updateBanner_
                                        : NearbyPlay::banner();
}

/* Put the notice on the panel, change its words, or take it away. Called once
 * a frame, after the screen has drawn.
 *
 * WHILE A NOTICE IS UP, ITS STRIP IS ITS OWN. There is no framebuffer, so a
 * strip painted over part of a screen is not on top of anything: the next
 * thing the screen draws there replaces it. The answer used to be to paint
 * the notice again after every repaint of the screen, which flickers on any
 * screen that draws often and still loses to a frame drawn outside the loop
 * (launch() draws a new screen's first one itself). So the renderer is given
 * a paint clip that leaves the strip out (Ui::TftRenderer::setPaintClip) for
 * as long as the notice is on the panel. The screen, its chrome, the first
 * frame of a screen just launched and the d-pad's selector all draw as they
 * always do, and none of it lands on the notice. It is painted once, and
 * again only when its words change.
 *
 * TAKING IT AWAY REPAINTS THE STRIP AND NOTHING ELSE. What was under it has to
 * come back, and only the screen knows what that was. So the screen is asked
 * for a full render with the clip turned round -- the strip, and only the
 * strip. The rows that were covered are redrawn and the rest of the panel is
 * not touched, where a plain full repaint would blank all of it every time a
 * notice left. CLAUDE.md's rule is that a full repaint is earned, and a strip
 * going away has not earned one.
 *
 * Returns true when the strip changed hands, in either direction. Whatever is
 * drawn over the screen afterwards -- the d-pad's selector, on a board that
 * draws its own -- has to look again: the control it was on may be under a
 * notice now, or a ring that was cut off at the strip's edge may have the
 * rest of its control back. */
bool BrainoApp::liftStrip() {
    if (!noticeOnPanel_) {
        return false;
    }
    noticeOnPanel_ = false;
    if (activeGame_ == nullptr) {
        renderer_.clearPaintClip();
        return false;
    }
    const Rect strip = Ui::notificationRect(renderer_.width(), renderer_.height());
    renderer_.setPaintClip(strip.x, strip.y, strip.w, strip.h);
    /* The screen's own render has already run this frame and cleared its
     * flags, so nothing it had pending is lost by asking for this one. The
     * header is outside the clip and is not redrawn, which is why
     * chromeNeedsPaint_ is left exactly as it was. */
    activeGame_->requestRender();
    beginScreenPaint();
    activeGame_->render(*this);
    activeGame_->clearDirty();
    renderer_.clearPaintClip();
    return true;
}

bool BrainoApp::settleNotice() {
    const char* text = noticeText();
    const Rect strip = Ui::notificationRect(renderer_.width(), renderer_.height());

    /* A SCREEN WITH A PLACE FOR ONE: the launcher, the player picker and the
     * setup draw no top bar, and each has somewhere with nothing to press
     * (ui/NoticePlace.h). The screen draws it there itself, and coming,
     * changing or going repaints that place alone. */
    Rect place{};
    if (activeGame_ != nullptr && activeGame_->noticeRect(*this, place)) {
        const bool lifted = liftStrip();
        /* No top bar is up, so none is holding a notice. Left set, the bar of
         * the screen before went on taking presses where its title was, over
         * this screen's own controls. */
        topBarNotice_ = nullptr;
        if (text == headerNotice_ && !bannerNeedsPaint_) return lifted;
        const bool shown = headerNotice_ != nullptr || text != nullptr;
        headerNotice_ = text;
        bannerNeedsPaint_ = false;
        if (!shown) return lifted;
        beginScreenPaint();
        activeGame_->drawNotice(*this);
        return true;
    }
    headerNotice_ = nullptr;

    /* ANY SCREEN WITH A TOP BAR: the notice takes the title's place in it
     * (Ui::drawTopBar()), so it covers neither Home and the other controls
     * up there nor anything of the screen below -- a game's options, its
     * answers, its board. Coming or going repaints the bar alone. */
    if (Ui::topBarDraws() != barDrawsSeen_) {
        barDrawsSeen_ = Ui::topBarDraws();
        barScreen_ = activeGame_;
    }
    if (activeGame_ != nullptr && barScreen_ == activeGame_) {
        bool changed = liftStrip();
        if (text != topBarNotice_ || bannerNeedsPaint_) {
            topBarNotice_ = text;
            bannerNeedsPaint_ = false;
            requestChromeRender();
        }
        return changed;
    }
    topBarNotice_ = nullptr;

    /* The bottom strip is left for a screen with no top bar that names no
     * place of its own. There is none today. */
    if (text == nullptr) {
        bannerNeedsPaint_ = false;
        return liftStrip();
    }
    if (noticeOnPanel_ && !bannerNeedsPaint_) {
        return false;
    }
    bannerNeedsPaint_ = false;
    renderer_.clearPaintClip();
    beginScreenPaint();
    Ui::drawNotification(renderer_, text);
    renderer_.setPaintClip(0, 0, strip.w, strip.y);
    noticeOnPanel_ = true;
    return true;
}

/* Whatever was on the panel is about to stop being there: the saver, sleep or
 * the lock screen is taking all of it, or the panel is turning. The notice
 * goes with it, and its clip has to, because a clip left set would keep the
 * saver or the lock screen out of a strip that is nobody's any more. If the
 * notice is still due when a screen is back, settleNotice() paints it again,
 * since it is no longer on the panel. */
void BrainoApp::noticeOffPanel() {
    renderer_.clearPaintClip();
    noticeOnPanel_ = false;
}

/* A press on the notice. Whichever one is showing is put away as if its time
 * had run out, so the battery warning still comes back after its interval for
 * as long as the cell stays low: pressing it is "I have seen this", not "stop
 * telling me". */
/* A press on whichever notice is showing, the strip or the launcher's
 * header. Most are put away. An invitation asks first -- "Play Chess?" in
 * front of that game -- and Join takes the player straight into it, playing
 * the console that asked, with no list to find it in (askJoin()). Only the
 * notice is taken from Nearby here; the invitation itself stays on the air
 * until it is answered in the game or withdrawn. */
void BrainoApp::pressNotice(uint32_t nowMs) {
    if (setupOpen_ || tourOffered_) {
        /* During the setup a notice is only put away: what it would open is
         * another screen. The one offering the tour opens the tour. */
        const bool tour = tourOffered_ && benchNoticeActive_;
        dismissNotice(nowMs);
        if (tour) openSetup(true);
        return;
    }
    char from[5];
    uint8_t gameIndex = 0;
    const bool nearbyUp = !benchNoticeActive_ && batteryBanner_ == nullptr && !updateBannerActive_;
    const bool invite = nearbyUp && NearbyPlay::bannerInvitation(from, gameIndex);
    char arrived[5];
    const bool arrivals = nearbyUp && !invite && NearbyPlay::bannerArrivals(arrived);
    dismissNotice(nowMs);
    /* "0BE1, 7E09 and 2 more are nearby" opens Nearby, on the first of them:
     * the list where the administrator names consoles. Naming stays the
     * administrator's -- Nearby shows the Name chips to nobody else -- and
     * Nearby hidden from this player is not opened, like a hidden game. */
    if (arrivals) {
        const AppDefinition& nearby = appById("nearby");
        if (!nearby.visible(board_) || !nearby.availableTo(board_)) return;
        NearbyPlay::requestFocus(arrived);
        launch(nearby);
        return;
    }
    if (!invite || gameIndex >= playableAppCount()) return;
    const AppDefinition& app = playableAppAt(gameIndex);
    if (!app.visible(board_)) return;   // a game hidden from this player is not offered
    if (!app.playableHere()) return;    // nor one this console does not play
    askJoin(app, from);
}

void BrainoApp::dismissNotice(uint32_t nowMs) {
    if (benchNoticeActive_) {
        benchNoticeActive_ = false;
        tourOffered_ = false;
    } else if (batteryBanner_ != nullptr) {
        batteryBanner_ = nullptr;
        batteryHiddenMs_ = nowMs;
        batteryEverHidden_ = true;
    } else if (updateBannerActive_) {
        updateBannerActive_ = false;
    } else {
        NearbyPlay::dismissBanner(nowMs);
    }
    requestBannerRepaint();
}

/* `notice "<words>"` on the serial console: those words as a notice, for as
 * long as any other. There is no other way to see one when it is wanted -- a
 * battery has to run down, a newer firmware has to exist, another console has
 * to be in the room -- and where a notice lands, how its words fit and how its
 * place comes back when it goes are things to look at on a panel, on every
 * board. Empty words take it down again. */
void BrainoApp::cmdNotice(int, char** argv, Print& out) {
    showBenchNotice(argv[0], BENCH_NOTICE_MS);
    out.println(benchNoticeActive_ ? "ok notice=\"shown\"" : "ok notice=\"cleared\"");
}

void BrainoApp::showBenchNotice(const char* words, uint32_t ms) {
    tourOffered_ = false;   // these words are another notice's
    snprintf(benchNotice_, sizeof(benchNotice_), "%s", words);
    benchNoticeActive_ = benchNotice_[0] != '\0';
    benchNoticeShownMs_ = millis();
    benchNoticeMs_ = ms;
    requestBannerRepaint();
}

void BrainoApp::tickBenchNotice(uint32_t nowMs) {
    if (benchNoticeActive_ && nowMs - benchNoticeShownMs_ >= benchNoticeMs_) {
        benchNoticeActive_ = false;
        tourOffered_ = false;
        requestBannerRepaint();
    }
}
