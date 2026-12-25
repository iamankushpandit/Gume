// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* About's pages, and how the words on one are laid down.
 *
 * A page is a subject -- the radios, the password, the credits -- and it
 * takes as many SCREENS as its words need on this panel, in this language:
 * one in English at 320x240, two where a Hindi line, which stands taller than
 * its cell, has used the room up. A page with no screens is not on this
 * console (the phones page where phones cannot join, AboutApp.cpp). The
 * counter at the foot counts screens, so it always says how far through the
 * reader is.
 *
 * The screens are not decided anywhere in advance. Each page's words are a
 * list of blocks -- a line, a paragraph, a row with a button -- that a
 * Placer puts one under the other; the first block that would go past the
 * panel's foot starts the next screen. So nothing on a page names a row: the
 * rows follow from the words and the panel they are on, and no translation
 * can push a line onto the buttons or under the panel's outline again.
 *
 * Pure, so test/host/about_pages_test.cpp can hold it. */

#include <stdint.h>

namespace AboutPages {

/* No block: every block of a page was placed. */
constexpr uint8_t NONE = 0xFF;

/* Where a reader is: a page, and a screen of it, from 0. */
struct Spot {
    uint8_t page;
    uint8_t screen;
};

constexpr bool same(Spot a, Spot b) { return a.page == b.page && a.screen == b.screen; }

/* `screens[p]` is how many screens page p takes now, 0 where it is not
 * shown. Next goes to the next screen of this page, else the first of the
 * next page shown; it answers `at` itself where there is none. */
inline Spot next(Spot at, const uint8_t* screens, uint8_t count) {
    if (at.screen + 1 < screens[at.page]) return Spot{at.page, static_cast<uint8_t>(at.screen + 1)};
    for (uint8_t p = static_cast<uint8_t>(at.page + 1); p < count; ++p) {
        if (screens[p] > 0) return Spot{p, 0};
    }
    return at;
}

/* Prev, the other way: the screen before, else the LAST screen of the page
 * before, so Prev retraces Next exactly. */
inline Spot prev(Spot at, const uint8_t* screens) {
    if (at.screen > 0) return Spot{at.page, static_cast<uint8_t>(at.screen - 1)};
    for (uint8_t p = at.page; p > 0;) {
        --p;
        if (screens[p] > 0) return Spot{p, static_cast<uint8_t>(screens[p] - 1)};
    }
    return at;
}

/* WHICH PAGES, AND WHICH WORDS, ON WHICH CONSOLE.
 *
 * One program runs on consoles that differ -- a television phones can join, a
 * tablet that takes no cards -- so what About says about them is decided from
 * answers asked at run time, here, where test/host/about_pages_test.cpp can
 * give every answer in turn. AboutApp.cpp asks the console and draws. */

/* What this console has that a page is about: phones can join it
 * (hal/PhoneLink.h), and it takes games from a card
 * (WasmFiles::takesCards(), false in a build that runs none). */
struct Console {
    bool phones;
    bool cards;
};

/* What a page is about, for the pages not every console shows. */
enum class About : uint8_t { Anything, Phones, Cards };

constexpr bool shown(About subject, Console console) {
    return subject == About::Phones ? console.phones : subject == About::Cards ? console.cards : true;
}

/* What the Wi-Fi is used for, said in one line. The update check is part of
 * it wherever the clock is kept by the internet: it runs once a day after a
 * sync. With clock sync off nothing is asked at all, a press of Sync
 * included (Board::mayAskInternet()). */
enum class WifiLine : uint8_t {
    Off,                  // clock sync is off
    OffPhones,            // phones; clock sync is off
    Clock,                // the clock alone
    ClockPhones,          // the clock and phones
    ClockUpdates,         // the clock and the daily update check
    ClockPhonesUpdates,   // all three
};

constexpr WifiLine wifiLine(bool clockSync, bool phones, bool updateCheck) {
    return !clockSync ? (phones ? WifiLine::OffPhones : WifiLine::Off)
           : updateCheck ? (phones ? WifiLine::ClockPhonesUpdates : WifiLine::ClockUpdates)
                         : (phones ? WifiLine::ClockPhones : WifiLine::Clock);
}

/* The time-zone lookup goes with the clock: at each start until a zone is
 * picked, and never once one is. With clock sync off nothing is looked up,
 * a press of Sync included, and nothing is said. */
enum class ZoneLine : uint8_t { None, NoLookup, EachStart };

constexpr ZoneLine zoneLine(bool clockSync, bool zoneChosen) {
    return !clockSync ? ZoneLine::None : zoneChosen ? ZoneLine::NoLookup : ZoneLine::EachStart;
}

/* How many screens a reader can reach. */
inline uint16_t total(const uint8_t* screens, uint8_t count) {
    uint16_t n = 0;
    for (uint8_t p = 0; p < count; ++p) n = static_cast<uint16_t>(n + screens[p]);
    return n;
}

/* Where `at` stands among them, counted from 1. */
inline uint16_t ordinal(Spot at, const uint8_t* screens) {
    uint16_t n = 0;
    for (uint8_t p = 0; p < at.page; ++p) n = static_cast<uint16_t>(n + screens[p]);
    return static_cast<uint16_t>(n + at.screen + 1);
}

/* A reader left on a screen that is no longer there -- a page that took two
 * screens takes one now that a line in it changed -- is put on the nearest
 * one that is: the last screen of the same page, or the first page shown. */
inline Spot settle(Spot at, const uint8_t* screens, uint8_t count) {
    if (at.page < count && screens[at.page] > 0) {
        if (at.screen >= screens[at.page]) at.screen = static_cast<uint8_t>(screens[at.page] - 1);
        return at;
    }
    for (uint8_t p = 0; p < count; ++p) {
        if (screens[p] > 0) return Spot{p, 0};
    }
    return Spot{0, 0};
}

/* Lays blocks one under the other on one screen of a page.
 *
 * A block is drawn at a row and covers `cells` rows from it -- its lines'
 * cells and the steps between them. Its letters stand `above` rows over the
 * first cell and `below` rows under the last, which is 0 in a language that
 * keeps inside the font's cell and several in Hindi; and a line paints its
 * ground over all of that. So a block goes `gap` rows under the one before,
 * or further where the two would ink the same rows, and only where its ink
 * ends by `bottom`.
 *
 * Blocks before `first` were on an earlier screen and are not placed. The
 * first block that does not fit, and every one after it, is not placed
 * either; stopped() names it, and the next screen starts from it. A block
 * too tall for any screen is placed alone, so a screen always moves the
 * reader on. */
class Placer {
public:
    static constexpr int16_t NOWHERE = -32768;

    /* `end` is the last row of what is above the first block -- the page's
     * heading -- and `endBelow` how far its letters reach under it. */
    Placer(uint8_t first, int16_t end, int16_t endBelow, int16_t bottom)
        : first_(first), end_(end), endBelow_(endBelow), bottom_(bottom) {}

    /* The row the next block would be drawn at, were it placed. */
    int16_t peek(int16_t gap, int16_t above) const {
        const int16_t clear = static_cast<int16_t>(endBelow_ + above);
        return static_cast<int16_t>(end_ + (gap > clear ? gap : clear));
    }

    /* The row to draw the block at, or NOWHERE when it is not on this screen.
     * `withNext`, when it is not 0, is how far under the block's last row the
     * block after it reaches: a label is placed only where its value fits
     * under it, so the two never end and start two screens. */
    int16_t place(int16_t gap, int16_t above, int16_t cells, int16_t below, int16_t withNext = 0) {
        const uint8_t me = index_;
        if (index_ < NONE - 1) ++index_;
        if (me < first_ || stopped_ != NONE) return NOWHERE;
        const int16_t at = peek(gap, above);
        const int16_t reach = withNext > below ? withNext : below;
        if (placed_ && at + cells + reach > bottom_) {
            stopped_ = me;
            return NOWHERE;
        }
        placed_ = true;
        end_ = static_cast<int16_t>(at + cells);
        endBelow_ = below;
        return at;
    }

    /* The first block that did not fit, or NONE when the page ended here. */
    uint8_t stopped() const { return stopped_; }

private:
    uint8_t first_;
    uint8_t index_ = 0;
    uint8_t stopped_ = NONE;
    bool placed_ = false;
    int16_t end_;
    int16_t endBelow_;
    int16_t bottom_;
};

}  // namespace AboutPages
