// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>
#include "ui/Lang.h"
#include "ui/ListChips.h"
#include "ui/Ui.h"

/* Scrolling label/value list, as used by System Info.
 *
 * ------------------------------------------------------------------------
 * Why this holds char buffers and not String
 * ------------------------------------------------------------------------
 * This device has no garbage collector and a heap it can never compact. The
 * failure mode is not a leak -- there is not one `new` or `malloc` in this
 * firmware -- it is fragmentation: many small allocations of differing sizes,
 * made and freed repeatedly, leave the free space chopped into pieces too
 * small to satisfy a later request. Free heap looks healthy right up until an
 * allocation fails.
 *
 * A list of 48 rows holding two Arduino Strings each, rebuilt on every frame,
 * is close to the worst thing you could do to such a heap: ~96 long-lived
 * allocations released and re-made 27 times a second, interleaved with every
 * transient String the row builders create. Fixed buffers make the whole
 * structure a flat, statically sized member. It allocates nothing, ever, so it
 * cannot fragment anything and there is nothing for a caller to release.
 *
 * The cost is a cap on text length, which is the right trade here: these
 * values are drawn into a ~140px column and were being truncated anyway.
 */
class RowList {
public:
    static constexpr uint8_t MAX_ROWS = 48;
    static constexpr uint8_t LABEL_MAX = 30;   // bytes: a Hindi letter is often two
    static constexpr uint8_t VALUE_MAX = 60;   // ~200px at font 1, in any language
    static constexpr int16_t PAD_X = 6;
    static constexpr int16_t PAD_Y = 6;
    static constexpr int16_t SCROLLBAR_W = 6;

    enum class Kind : uint8_t { Section, Text, Meter, Action, Line };

    struct Row {
        Kind kind = Kind::Text;
        int8_t actionId = -1;
        char label[LABEL_MAX] = {0};
        char value[VALUE_MAX] = {0};
        uint16_t valueColor = 0;
        uint8_t meterPct = 0;
        uint16_t meterColor = 0;
        int16_t height = 16;
    };

    /** Discard the current contents. O(1) -- no deallocation to do. */
    void clear() {
        count_ = 0;
        language_ = Lang::current();
    }

    /** The rows were written in another language than the screens are in now:
     *  the caller builds them again. What a translation's bytes mean belongs
     *  to its language (ui/LangText.h), so old rows are not merely out of
     *  date, they are unreadable. */
    bool otherLanguage() const { return language_ != Lang::current(); }

    /* Where the value column starts, from the list's left edge. 0, the
     * default, is half the width and never less than 92px, which leaves a
     * value about 23 characters at 320px. A list whose values are host names
     * and whose labels are short (System Info's Traffic tab) moves it left.
     * Not reset by clear(): whoever sets it sets it back. */
    void setValueColumn(int16_t fromLeft) { valueColumn_ = fromLeft; }

    /* A heading and a row's label are the firmware's own words, so they are
     * given in English and translated here: addRow("Uptime", ...) is enough,
     * and tools/lang_catalog.py reads the literal from the call. A value is
     * shown as it is given -- it may be a network's name -- so a value that
     * is words goes through Lang::tr() first. A String label is shown as it
     * is, and so is addNamed(): a heading somebody typed. */
    void addSection(const char* title);
    void addNamed(const char* name);
    void addRow(const char* label, const char* value, uint16_t valueColor = 0, int16_t height = 0);
    /* One line of a sentence, the width of the list, shown as given: the
     * caller has translated and wrapped it (Ui::wrapLines()). */
    void addLine(const char* text, uint16_t color = 0);
    void addMeter(uint8_t pct, uint16_t color);
    /* Tappable chip. `actionRect()` reports where the last one landed after a
     * draw; `actionAt()` resolves a touch to the id of whichever chip was hit,
     * which is what a list with one chip per item needs.
     *
     * `id` identifies the chip to the caller and is not drawn. It defaults to
     * -1 so existing single-chip callers are unaffected. The label is shown
     * as given: several carry a console's name. */
    void addAction(const char* label, int8_t id = -1);

    /* String overloads for callers that must build text dynamically. The
     * String is consumed here and never stored, so nothing outlives the call.*/
    void addRow(const char* label, const String& value, uint16_t valueColor = 0, int16_t height = 0) {
        addRow(label, value.c_str(), valueColor, height);
    }
    /* height 0 is the list's own: a line of font 1. */
    void addTextRow(const char* label, const char* value, uint16_t valueColor = 0, int16_t height = 0);
    void addRow(const String& label, const char* value, uint16_t valueColor = 0, int16_t height = 0) {
        addTextRow(label.c_str(), value, valueColor, height);
    }
    void addRow(const String& label, const String& value, uint16_t valueColor = 0, int16_t height = 0) {
        addTextRow(label.c_str(), value.c_str(), valueColor, height);
    }

    uint8_t count() const { return count_; }
    int16_t totalHeight() const;
    /** Where row `index` starts, as a scroll offset: the list's top padding
     * and every row before it. */
    int16_t rowTop(uint8_t index) const;

    /** Clamp `offset` to the scrollable range for a viewport of height h. */
    void clampScroll(int16_t& offset, int16_t viewportH) const;

    /* Draw clipped to `r`. Clipping is not optional: skipping rows that fall
     * wholly outside still lets the row straddling the top edge draw in full,
     * which smears text into whatever chrome sits above. */
    void draw(Ui::Renderer& tft, const Rect& r, int16_t offset);

    /* Draw only the rows that changed since the last draw() or drawChanged().
     *
     * draw() wipes the whole rect, which is right after the screen was cleared
     * and wrong for a list rebuilt from live data: Nearby rebuilt on every
     * beacon it heard, so the panel blanked and refilled several times a second
     * to show the same words. This keeps a hash of what each row last drew. If
     * the layout is unchanged -- same rows, same kinds and heights, same rect,
     * same scroll offset -- only rows whose hash moved are repainted, each over
     * its own strip; otherwise it falls back to draw(). Nothing changed draws
     * nothing.
     *
     * A caller whose screen was cleared underneath the list must call draw(),
     * not this: the hashes describe pixels that are no longer there. */
    void drawChanged(Ui::Renderer& tft, const Rect& r, int16_t offset);

    /** Where the Action chip was last drawn; w == 0 when it is off screen. */
    const Rect& actionRect() const { return actionRect_; }

    /* The id of the action chip under (x, y), or -1 for none. Only what
     * was actually drawn is hit-testable: a chip scrolled out of view has no
     * rect this frame and cannot be pressed, and one the list's edge cuts is
     * pressed on the part that shows (ui/ListChips.h). */
    int8_t actionAt(int16_t x, int16_t y) const;

private:
    Row* next();
    void paint(Ui::Renderer& tft, const Rect& r, int16_t offset, bool full);
    uint32_t layoutHash() const;
    void drawScrollBar(Ui::Renderer& tft, const Rect& r, int16_t totalH, int16_t offset) const;

    /* Hit rects for the action chips drawn in the last frame. Fixed size and a
     * plain member, like everything else here: this class allocates nothing,
     * ever, and a growable list of rects would put the churn back. Eight is
     * more chips than fit on a 240px panel at 22px a row. */
    static constexpr uint8_t MAX_ACTIONS = 8;

    Row rows_[MAX_ROWS];
    uint8_t count_ = 0;
    Lang::Id language_ = Lang::Id::English;
    Rect actionRect_{};
    int16_t valueColumn_ = 0;
    ListChips::Hit actionHits_[MAX_ACTIONS];
    uint8_t actionHitCount_ = 0;

    /* What the panel shows, as of the last paint: one content hash per row,
     * plus the layout, rect and offset they were drawn at. Fixed size, like
     * the rows -- 192 bytes to stop repainting text that did not change. */
    uint32_t drawnHash_[MAX_ROWS] = {};
    uint32_t drawnLayout_ = 0;
    Rect drawnRect_{};
    int16_t drawnOffset_ = 0;
    bool drawnValid_ = false;
};
