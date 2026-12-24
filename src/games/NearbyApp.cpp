// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "NearbyApp.h"

#include <string.h>

#include "engine/NearbyPlay.h"
#include "hal/BleBeacon.h"
#include "hal/Board.h"
#include "ui/Keypad.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr int16_t TOGGLE_H = 30;
constexpr int16_t TOGGLE_TOP = TOP_BAR_HEIGHT + 6;

/* Signal strength as a word rather than a number. A dBm figure invites a player
 * to compare two meaningless negatives; "Near" and "Far" say the thing the
 * number was standing in for. */
const char* proximityText(int8_t rssi) {
    if (rssi >= -55) return tr("Near");
    if (rssi >= -70) return tr("Close");
    return tr("Far");
}

/* Writes "1234" or "1234 pts" into a caller-owned buffer.
 *
 * This returned a String until the ratchet caught it. Two peers on screen is
 * four of these per rebuild, each one a heap block made and freed while the
 * scanner keeps the list churning -- exactly the fragmentation the memory rule
 * in CLAUDE.md is about, and exactly what RowList itself was rewritten to
 * avoid. The buffer belongs to the caller because RowList copies out of it
 * immediately. */
void scoreText(char* out, size_t cap, uint32_t value, const char* unit) {
    if (unit != nullptr && unit[0] != '\0') {
        snprintf(out, cap, "%lu %s", static_cast<unsigned long>(value), tr(unit));
    } else {
        snprintf(out, cap, "%lu", static_cast<unsigned long>(value));
    }
}

/* Longest realistic value is a 10-digit score, a space and a short unit. */
constexpr size_t SCORE_TEXT_CAP = 48;

/* How long a peer's chip reads "Poked" after the press. Comfortably shorter
 * than the poke's own time on air, so the label going back to "Poke" never
 * suggests the poke has stopped when it has not. */
constexpr uint32_t POKED_LABEL_MS = 4000;
}

/* The draft buffer and the storage it lands in must agree, or a name typed to
 * the on-screen limit would be silently truncated on save. */
static_assert(NearbyApp::draftCapacity() == Board::PEER_NAME_MAX,
              "peer name draft buffer must match Board::PEER_NAME_MAX");

const char* NearbyApp::title() const {
    return "Nearby";
}

void NearbyApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_DEVICE_STATUS, "read radio status");
    rows_.clear();
    rowsStale_ = true;
    lastPeerGeneration_ = NearbyPlay::peerGeneration();
    /* Seeded, not left at zero: the periodic refresh below is what keeps the
     * "Listening" row and the proximity words current while nothing arrives,
     * and a zero here would leave it never firing. */
    lastRefreshMs_ = millis();
    scrollOffset_ = 0;
    scrolling_ = false;
    phase_ = Phase::List;
    focusRow_ = -1;
    if (!NearbyPlay::takeFocus(focusId_)) focusId_[0] = '\0';
    markFullDirty();
}

/* Nothing to release: the scan is owned by engine/NearbyPlay and deliberately
 * keeps running when this screen closes -- a notification about somebody
 * beating your score is worth having while you are playing, not only while you
 * are staring at the list. rows_ is a flat member that never allocated. */
void NearbyApp::end(GameHost& host) {
    (void)host;
    rows_.clear();
    rowsStale_ = true;
    scrolling_ = false;
    pokeTargetCount_ = 0;
    pokedId_[0] = '\0';
    phase_ = Phase::List;
    clearDraft();
}

Rect NearbyApp::toggleRect(int16_t screenW) const {
    return Rect{8, TOGGLE_TOP, static_cast<int16_t>(screenW - 16), TOGGLE_H};
}

Rect NearbyApp::contentRect(int16_t screenW, int16_t screenH) const {
    const int16_t top = static_cast<int16_t>(TOGGLE_TOP + TOGGLE_H + 6);
    return Rect{0, top, screenW, static_cast<int16_t>(screenH - top)};
}

void NearbyApp::rebuildRows(GameHost& host) {
    Board& board = host.board();
    rows_.clear();
    pokeTargetCount_ = 0;
    /* Read once per rebuild rather than per peer: it is the actor that
     * matters, not the peer, and this decides whether Name chips exist at
     * all. */
    const bool isAdmin = board.isAdminProfile(board.activeProfile());

    /* Three states, said out loud. An empty list under a switch that reads
     * "On" would look identical whether the radio was off, the feature was
     * off, or nobody was there. */
    if (!board.bleBeaconEnabled()) {
        rows_.addSection("Radio");
        rows_.addRow("Beacon", tr("Off"), Ui::muted());
        rows_.addRow("Turn on in", tr("Settings > Beacon"), Ui::muted());
        rows_.addRow("Then", tr("Settings > Nearby"), Ui::muted());
        rowsStale_ = false;
        return;
    }

    if (!NearbyPlay::enabled()) {
        rows_.addSection("Nearby");
        rows_.addRow("Sharing", tr("Off"), Ui::muted());
        rows_.addRow("Shares", tr("Game open + best score"));
        rows_.addRow("Never shares", tr("Names, profiles"), Ui::success());
        rows_.addRow("You appear as", BleBeacon::configured().deviceId);
        rowsStale_ = false;
        return;
    }

    rows_.addSection("You");
    rows_.addRow("Your tag", BleBeacon::configured().deviceId);
    if (NearbyPlay::active()) {
        rows_.addRow("Listening", tr("Yes"), Ui::success());
    } else if (BleBeacon::unavailable()) {
        rows_.addRow("Listening", tr("Bluetooth unavailable"), Ui::error());
    } else {
        rows_.addRow("Listening", tr("Radio starting"), Ui::warning());
    }

    const uint8_t peers = NearbyPlay::peerCount();
    if (peers == 0) {
        rows_.addSection("Players");
        rows_.addRow("Found", tr("Nobody yet"), Ui::muted());
        rows_.addRow("Range", tr("A few metres"), Ui::muted());
        rowsStale_ = false;
        return;
    }

    for (uint8_t i = 0; i < peers; ++i) {
        const NearbyPlay::PeerView peer = NearbyPlay::peerAt(board, i);
        if (peer.deviceId[0] == '\0') {
            continue;
        }
        /* The section rule starts a fixed 54px in, so a heading longer than
         * about six characters gets struck through. The tag alone is the
         * heading; everything else about the peer is a row.
         *
         * A named peer shows its name there instead, which is the whole point
         * of naming one -- but the tag stays visible as its own row, because
         * the tag is what actually travels and what the other device calls
         * itself. Replacing it entirely would leave nobody able to work out
         * which console "RAVI" is when the label turns out to be on the wrong
         * one. PEER_NAME_MAX is 10 against that ~6 character rule, so a long
         * name is struck through by the rule -- accepted: a truncated name is
         * worse than a decorated one. */
        const char* label = board.peerName(peer.deviceId);
        if (focusId_[0] != '\0' && strncmp(focusId_, peer.deviceId, sizeof(focusId_)) == 0) {
            focusRow_ = rows_.count();
        }
        rows_.addNamed(label != nullptr ? label : peer.deviceId);
        if (label != nullptr) {
            rows_.addRow("Tag", peer.deviceId, Ui::muted());
        }
        rows_.addRow("Distance", proximityText(peer.rssi), Ui::muted());

        /* An idle peer gets the same treatment as a playing one, minus the
         * score rows. This used to `continue` here, which skipped everything
         * below -- including the Poke chip. A console sitting at its launcher
         * is exactly the peer you most want to poke, and it was the only kind
         * that could not be poked. Whatever is added after this point must
         * stay reachable from BOTH paths. */
        if (peer.gameTitle == nullptr) {
            rows_.addRow("Playing", peer.sharing ? tr("Choosing a game") : tr("Not sharing"),
                         Ui::muted());
        } else {
            rows_.addRow("Playing", peer.gameTitle);

            char theirs[SCORE_TEXT_CAP];
            if (peer.haveTheirScore) {
                scoreText(theirs, sizeof(theirs), peer.theirScore, peer.unit);
            } else {
                /* A move or a poke has the score's place on the air. */
                snprintf(theirs, sizeof(theirs), "--");
            }
            rows_.addRow("Their best", theirs, peer.beatsYou ? Ui::warning() : 0);

            char yours[SCORE_TEXT_CAP];
            if (peer.haveOwnScore) {
                scoreText(yours, sizeof(yours), peer.yourScore, peer.unit);
            }
            rows_.addRow("Your best",
                         peer.haveOwnScore ? yours : tr("Not played yet"),
                         peer.haveOwnScore ? 0 : Ui::muted());
            if (peer.beatsYou) {
                rows_.addRow("", tr("They are ahead of you"), Ui::warning());
            }
        }

        /* One chip per peer, carrying the index into pokeTargets_ rather than
         * the peer's position in the live table -- see the comment on that
         * member. Chips stop being added once the array is full; eight peers
         * is already more than the scanner tracks. */
        if (pokeTargetCount_ < MAX_POKE_TARGETS) {
            const bool justPoked = pokedId_[0] != '\0' &&
                strncmp(pokedId_, peer.deviceId, sizeof(pokedId_)) == 0 &&
                millis() - pokedAtMs_ < POKED_LABEL_MS;
            /* The owner's own label, like everything else that names a
             * console. The chip is the one place that still said the tag, and
             * a button reading "Poke A4F2" directly under a heading reading
             * "RAVI" invites exactly the doubt that naming was meant to
             * remove. The tag stays visible as its own row above. */
            const char* who = label != nullptr ? label : peer.deviceId;
            char chipLabel[RowList::LABEL_MAX];
            snprintf(chipLabel, sizeof(chipLabel),
                     justPoked && !pokedWasFind_ ? tr("Poked %s") : tr("Poke %s"), who);
            snprintf(pokeTargets_[pokeTargetCount_], sizeof(pokeTargets_[0]), "%s",
                     peer.deviceId);
            rows_.addAction(chipLabel, static_cast<int8_t>(pokeTargetCount_));
            /* A second chip, because the two are different requests and the
             * difference is audible at the far end. Poke is a nudge for
             * somebody holding their console; Find is for a console nobody can
             * see, and it rings until it is picked up. Neither is admin-only:
             * a young player who has lost the thing is exactly who needs this. */
            snprintf(chipLabel, sizeof(chipLabel),
                     justPoked && pokedWasFind_ ? tr("Finding %s") : tr("Find %s"), who);
            rows_.addAction(chipLabel,
                            static_cast<int8_t>(FIND_ACTION_BASE + pokeTargetCount_));
            /* Naming is admin-only, so a player who cannot use the chip is not
             * shown one. The greyed-out-but-live mistake has been made in
             * Settings already; absent is cleaner than decorative. */
            if (isAdmin) {
                char nameLabel[RowList::LABEL_MAX];
                snprintf(nameLabel, sizeof(nameLabel),
                         label != nullptr ? tr("Rename %s") : tr("Name %s"), peer.deviceId);
                rows_.addAction(nameLabel,
                                static_cast<int8_t>(NAME_ACTION_BASE + pokeTargetCount_));
            }
            ++pokeTargetCount_;
        }
    }

    rowsStale_ = false;
}

void NearbyApp::clearDraft() {
    draft_[0] = '\0';
    draftLen_ = 0;
}

Rect NearbyApp::nameCancelRect(int16_t screenW, int16_t screenH) const {
    return Rect{static_cast<int16_t>((screenW - 52) / 2),
                static_cast<int16_t>(screenH - 30), 52, 22};
}

/* The naming phase. The keyboard's grid, hit testing and drawing all come from
 * ui/Keypad; what lives here is the only part that is about peers -- what OK
 * means, and the fact that an empty name forgets the device rather than
 * storing a blank one. */
void NearbyApp::updateName(GameHost& host, const TouchPoint& touch) {
    Board& board = host.board();
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());

    /* The keyboard came off with the keypad left off: put it back. */
    if (keypad_.lost()) {
        markFullDirty();
    }

    /* A keyboard's character is a press of the keypad key it maps to, and
     * skips the touch tests entirely -- the touch's coordinates are stale on
     * its frame. */
    char ch = Ui::Keypad::fromTyped(hostTypedChar(host));
    if (ch == 0) {
        if (!touch.justPressed) {
            return;
        }
        if (nameCancelRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::List;
            clearDraft();
            rowsStale_ = true;
            markFullDirty();
            return;
        }
        if (keypad_.hidden()) {
            /* A keyboard is typing the name: the keyboard button and OK,
             * beside Cancel, are all there is to press. */
            if (Ui::Typing::toggleRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                keypad_.show();
                markFullDirty();
                return;
            }
            ch = Ui::Typing::acceptRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)
                     ? Ui::Keypad::ACCEPT : 0;
        } else {
            ch = Ui::Keypad::hit(touch.x, touch.y, W, H, Ui::Keypad::FOOTER_BUTTON, keyLower_);
        }
        if (ch == 0) {
            return;
        }
    }
    /* The keyboard is painted only on a full render, so a change of layer
     * asks for one. */
    const bool wasLower = keyLower_;
    if (ch == Ui::Keypad::SHIFT) {
        keyLower_ = !keyLower_;
    } else if (ch == Ui::Keypad::BACKSPACE) {
        if (draftLen_ > 0) {
            draft_[--draftLen_] = '\0';
        }
        if (draftLen_ == 0) keyLower_ = false;
    } else if (ch == Ui::Keypad::ACCEPT) {
        /* An empty draft CLEARS the label, which is why OK is not gated on
         * there being text: without that, a mistyped name would be permanent.
         */
        if (!board.setPeerName(namingId_, draft_)) {
            board.beepError();
            return;
        }
        board.beepOk();
        phase_ = Phase::List;
        clearDraft();
        rowsStale_ = true;
        markFullDirty();
        return;
    } else if (draftLen_ < DRAFT_MAX) {
        draft_[draftLen_++] = ch;
        draft_[draftLen_] = '\0';
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) keyLower_ = true;
    }
    if (keyLower_ != wasLower && !keypad_.hidden()) {
        markFullDirty();
        return;
    }
    markDirty();
}

void NearbyApp::renderName(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());

    if (needsFullRender()) {
        Ui::clear(tft);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::muted(), Ui::bg());
        char heading[96];
        snprintf(heading, sizeof(heading), tr("Name for %s"), namingId_);
        tft.drawString(heading, static_cast<int16_t>(W / 2), 8, Ui::Type::Text);
        Ui::drawButton(tft, nameCancelRect(W, H), tr("Cancel"), Ui::panel(),
                       Ui::outline(), Ui::text(), false, Ui::Type::Caption);
        if (keypad_.hidden()) {
            Ui::Typing::drawHint(tft, W, static_cast<int16_t>(
                Ui::Typing::fieldRect(W, H, 28).y + Ui::Typing::fieldRect(W, H, 28).h + 10));
            Ui::Typing::drawToggle(tft, Ui::Typing::toggleRect(W, H));
            Ui::Typing::drawAccept(tft, Ui::Typing::acceptRect(W, H), tr("OK"));
        } else {
            Ui::Keypad::draw(tft, W, H, Ui::Keypad::FOOTER_BUTTON, keyLower_);
        }
    }

    /* Only the field repaints per keystroke. The keyboard is 39 buttons and
     * redrawing it for every letter is most of a frame budget spent on pixels
     * that did not change. */
    const int16_t fieldW = static_cast<int16_t>(min<int16_t>(240, W - 40));
    /* With the keypad off the field takes its space: larger, mid-panel. */
    const Rect field = keypad_.hidden()
        ? Ui::Typing::fieldRect(W, H, 28)
        : Rect{static_cast<int16_t>((W - fieldW) / 2), 28, fieldW, 30};
    tft.fillRoundRect(field.x, field.y, field.w, field.h, 4, Ui::surface());
    tft.drawRoundRect(field.x, field.y, field.w, field.h, 4, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(MC_DATUM);
    /* An empty draft says what OK will do, rather than showing nothing and
     * leaving "will this clear it, or refuse?" to be discovered. */
    tft.drawString(draftLen_ > 0 ? draft_ : tr("(no name)"),
                   static_cast<int16_t>(W / 2),
                   static_cast<int16_t>(field.y + field.h / 2), Ui::Type::Display);
    tft.setTextDatum(TL_DATUM);
}

void NearbyApp::update(GameHost& host, const TouchPoint& touch) {
    if (phase_ == Phase::Name) {
        updateName(host, touch);
        return;
    }

    /* The peer generation bumps on every advertisement heard, not only when
     * something about a peer changed, so with a few consoles in the room it
     * moves several times a second. Each bump used to rebuild the rows --
     * which looks up this profile's score for every peer -- and wipe and
     * refill the whole list to show the same words. Now a bump is acted on at
     * most every PEER_REFRESH_MS, and the repaint goes through
     * RowList::drawChanged(), which touches only rows whose text moved.
     *
     * That also lets the one-second tick run whatever is on screen. It used to
     * be withheld with no peers, on the grounds that the rows were fixed text,
     * but "Listening" is not: it would sit on "Radio starting" until a peer
     * turned up. An unchanged list now costs a rebuild and no pixels. */
    const uint32_t now = millis();
    const uint32_t generation = NearbyPlay::peerGeneration();
    const uint32_t sinceRefresh = now - lastRefreshMs_;
    if ((generation != lastPeerGeneration_ && sinceRefresh >= PEER_REFRESH_MS) ||
        sinceRefresh >= REFRESH_MS) {
        lastPeerGeneration_ = generation;
        lastRefreshMs_ = now;
        rowsStale_ = true;
        markDirty();
    }

    /* Retire the "Poked" label once it has had its moment. Done here rather
     * than left to the one-second tick so the chip cannot sit reading "Poked"
     * on a screen with no peers left to refresh it. */
    if (pokedId_[0] != '\0' && now - pokedAtMs_ >= POKED_LABEL_MS) {
        pokedId_[0] = '\0';
        rowsStale_ = true;
        markDirty();
    }

    Board& board = host.board();
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());
    const Rect content = contentRect(W, H);

    if (touch.justReleased) {
        scrolling_ = false;
    }

    if (touch.justPressed) {
        if (Rect{0, 0, 42, TOP_BAR_HEIGHT}.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.goHome();
            return;
        }

        if (toggleRect(W).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* The beacon is the master switch, so this control cannot turn
             * itself on past it. Saying no out loud beats a button that
             * silently does nothing. */
            if (!board.bleBeaconEnabled()) {
                board.beepError();
                return;
            }
            if (!host.requireCapability(APP_CAP_DEVICE_SETTINGS, "change nearby sharing")) {
                return;
            }
            NearbyPlay::setEnabled(board, !NearbyPlay::enabled());
            board.beepOk();
            scrollOffset_ = 0;
            rowsStale_ = true;
            /* Not a full repaint: the toggle redraws itself when its state
             * differs from what it drew, and the list's rows change shape, so
             * drawChanged() refills the list. The top bar never changed. */
            markDirty();
            return;
        }

        if (content.contains(touch.x, touch.y)) {
            const int8_t action = rows_.actionAt(touch.x, touch.y);
            if (action >= NAME_ACTION_BASE &&
                action < static_cast<int8_t>(NAME_ACTION_BASE + pokeTargetCount_)) {
                /* Gated HERE, not merely by withholding the chip: a chip is a
                 * drawing decision and enforces nothing on its own, which is
                 * exactly how every greyed-out Settings row stayed live. */
                if (!host.requireCapability(APP_CAP_DEVICE_SETTINGS,
                                            "name a nearby device")) {
                    return;
                }
                const int8_t which = static_cast<int8_t>(action - NAME_ACTION_BASE);
                snprintf(namingId_, sizeof(namingId_), "%s", pokeTargets_[which]);
                const char* existing = board.peerName(namingId_);
                snprintf(draft_, sizeof(draft_), "%s", existing != nullptr ? existing : "");
                draftLen_ = static_cast<uint8_t>(strlen(draft_));
                keyLower_ = draftLen_ > 0;
                phase_ = Phase::Name;
                keypad_.begin();
                markFullDirty();
                return;
            }
            if (action >= FIND_ACTION_BASE &&
                action < static_cast<int8_t>(FIND_ACTION_BASE + pokeTargetCount_)) {
                const int8_t which = static_cast<int8_t>(action - FIND_ACTION_BASE);
                if (NearbyPlay::find(board, pokeTargets_[which])) {
                    snprintf(pokedId_, sizeof(pokedId_), "%s", pokeTargets_[which]);
                    pokedWasFind_ = true;
                    pokedAtMs_ = millis();
                    rowsStale_ = true;
                    markDirty();
                } else {
                    board.beepError();
                }
                return;
            }
            if (action >= 0 && action < static_cast<int8_t>(pokeTargetCount_)) {
                /* NearbyPlay::poke() re-derives the gate itself, so a chip
                 * pressed just as the radio went down is refused there rather
                 * than here. Saying no out loud beats a button that silently
                 * does nothing -- the same rule the sharing toggle follows. */
                if (NearbyPlay::poke(board, pokeTargets_[action])) {
                    snprintf(pokedId_, sizeof(pokedId_), "%s", pokeTargets_[action]);
                    pokedWasFind_ = false;
                    pokedAtMs_ = millis();
                    rowsStale_ = true;
                    markDirty();
                } else {
                    board.beepError();
                }
                return;
            }
        }

        if (content.contains(touch.x, touch.y) && rows_.totalHeight() > content.h) {
            scrolling_ = true;
            scrollAnchorY_ = touch.y;
            scrollStartOffset_ = scrollOffset_;
        }
    } else if (touch.down && scrolling_) {
        scrollOffset_ = static_cast<int16_t>(scrollStartOffset_ - (touch.y - scrollAnchorY_));
        rows_.clampScroll(scrollOffset_, content.h);
        markDirty();
    }
}

void NearbyApp::renderStatic(GameHost& host) {
    if (phase_ == Phase::Name) {
        return;   // renderName() paints the whole phase, chrome included
    }
    Ui::clear(host.display());
    Ui::drawTopBar(host.board(), title());
    drawnToggle_ = false;
}

void NearbyApp::renderDynamic(GameHost& host) {
    if (phase_ == Phase::Name) {
        renderName(host);
        return;
    }
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());

    const bool radioOn = board.bleBeaconEnabled();
    const bool sharing = NearbyPlay::enabled();
    if (!drawnToggle_ || radioOn != drawnRadio_ || sharing != drawnSharing_) {
        char label[96];
        if (!radioOn) {
            snprintf(label, sizeof(label), "%s", tr("Needs Beacon in Settings"));
        } else {
            snprintf(label, sizeof(label), tr("Sharing: %s"), sharing ? tr("On") : tr("Off"));
        }
        const uint16_t fill = !radioOn ? Ui::panel()
                                       : (sharing ? Ui::success() : Ui::panel());
        Ui::drawButton(tft, toggleRect(W), label, fill, Ui::outline(),
                       !radioOn ? Ui::muted() : Ui::inkFor(fill));
        drawnRadio_ = radioOn;
        drawnSharing_ = sharing;
        drawnToggle_ = true;
    }

    const Rect cr = contentRect(W, H);
    if (rowsStale_ || rows_.otherLanguage()) {
        rebuildRows(host);
        /* Opened from an arrivals notice: once, the list starts at the
         * first console it named, where its Name chip is: that console's
         * heading at the top of the list. If the console has gone again
         * the list starts at the top as usual. */
        if (focusId_[0] != '\0') {
            if (focusRow_ >= 0) {
                scrollOffset_ = static_cast<int16_t>(rows_.rowTop(static_cast<uint8_t>(focusRow_)) -
                                                     RowList::PAD_Y);
            }
            focusId_[0] = '\0';
            focusRow_ = -1;
        }
    }
    rows_.clampScroll(scrollOffset_, cr.h);
    /* After a full render the screen under the list was just cleared, so the
     * list must draw whole. Otherwise only what changed: a new distance word
     * or score repaints that row, a peer arriving or leaving changes the
     * layout and refills the list rect (never the top bar), and a refresh
     * that changed nothing draws nothing. */
    if (needsFullRender()) {
        rows_.draw(tft, cr, scrollOffset_);
    } else {
        rows_.drawChanged(tft, cr, scrollOffset_);
    }
}
