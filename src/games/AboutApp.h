// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "ui/Ui.h"
#include "AboutPages.h"

class AboutApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void render(GameHost& host) override;

private:
    /* One screen of a page being laid out: a Placer (AboutPages.h) and the
     * text column, and whether this pass draws or only measures. Every page
     * below is written as blocks handed to it, never as rows. */
    struct Flow {
        Ui::Renderer& tft;
        bool draw;
        AboutPages::Placer placer;
        int16_t width;            // the text column, from x = TEXT_X
        int16_t narrowUntil = 0;  // a block whose ink starts above this row...
        int16_t narrowWidth = 0;  // ...is this wide (the intro's mark is beside it)

        Flow(Ui::Renderer& t, bool d, uint8_t first, int16_t bottom);
        int16_t widthAt(int16_t gap, uint8_t font) const;
        /* The page's title, on every screen of it. */
        void heading(const char* text);
        /* Wrapped words in a role; `gap` rows under the block before. */
        void para(const char* text, uint16_t colour, int16_t gap, uint8_t font);
        /* One line that is a value -- a version, a commit, an address -- so
         * it is not broken at a space but fitted, with the mark where cut. */
        void value(const char* text, uint16_t colour, int16_t gap, uint8_t font);
        /* A label for the one line after it: placed only where that line, a
         * `nextGap` under it in `nextFont`, fits too. */
        void label(const char* text, uint16_t colour, int16_t gap, uint8_t font,
                   int16_t nextGap, uint8_t nextFont);
        /* A block of `cells` rows of the caller's own; NOWHERE when it is on
         * another screen, or this pass only measures. */
        int16_t block(int16_t gap, uint8_t font, int16_t cells);
    };

    static constexpr int16_t TEXT_X = 14;
    static constexpr uint8_t MAX_PAGES = 32;

    Rect panelRect(int16_t w, int16_t h) const;
    Rect prevRect(int16_t w, int16_t h) const;
    Rect nextRect(int16_t w, int16_t h) const;
    /* Lays page `page` out from block `first`, drawing it when `draw`; the
     * first block that did not fit, or AboutPages::NONE. */
    uint8_t layOut(Ui::Renderer& tft, Board& board, uint8_t page, uint8_t first, bool draw);
    /* How many screens every page takes now, into screens_, and where the
     * one being read starts. */
    uint8_t measure(Ui::Renderer& tft, Board& board);
    void renderIntro(Flow& f, Board& board);
    void renderGames(Ui::Renderer& tft, int16_t w);
    void drawGameSentence(Ui::Renderer& tft, const char* text, int16_t x, int16_t y,
                          int16_t maxW);
    void renderRadios(Flow& f, Board& board);
    /* Only where phones can join (hal/PhoneLink.h); see PAGE_PHONES in the
     * .cpp. */
    void renderPhones(Flow& f, bool admin);
    /* What System Info's Traffic tab keeps, and the count of it, read from
     * the log. */
    void renderTraffic(Flow& f, Board& board);
    void renderPassword(Flow& f);
    void renderWarranty(Flow& f);
    /* Only reached on a board whose profile wires a BOOT key; see
     * CONTROLS_PAGES in the .cpp. */
    void renderControls(Flow& f);
#if GUME_CARD_GAMES
    void renderCards(Flow& f, Board& board);
#else
    void renderCards(Flow&, Board&) {}
#endif
    /* Only on a board with a module table; see MODULE_PAGES in the .cpp and
     * AboutModules.cpp. */
#if GUME_HAS_ATTAKY_MODULES
    void renderModules(Flow& f);
#else
    void renderModules(Flow&) {}
#endif
    void renderCredits(Flow& f);
    void renderBuild(Flow& f);
    /* Takes the board because every value on it is read from the device --
     * what is installed, what the last check found, whether the check is even
     * switched on. Nothing on this page is a stored sentence. */
    void renderUpdates(Flow& f, Board& board);

    /* The phones page's New code, for the administrator; empty where it is
     * not drawn. As wide as its label needs, and never narrower than this. */
    static constexpr int16_t NEW_CODE_W = 96;
    static constexpr int16_t NEW_CODE_H = 28;
    Rect newCodeRect_{0, 0, 0, 0};

    /* The page and its screen being read, and how many screens each page
     * took when it was last drawn -- which is what Prev, Next and the
     * counter answer from, since that is what the reader saw. */
    uint8_t page_ = 0;
    uint8_t screen_ = 0;
    uint8_t screens_[MAX_PAGES] = {};
};
