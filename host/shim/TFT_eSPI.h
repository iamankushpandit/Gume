// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* A TFT_eSPI-shaped panel that draws into memory.
 *
 * Board owns one of these exactly as it owns the real driver on a board, so
 * TftRenderer, the HAL and every screen above them run unchanged. Only the
 * calls the firmware makes are here.
 *
 * The pixels live in ONE frame of RGB565, in the landscape orientation of
 * rotation 1 -- the way the host board's panel is "mounted" -- and the host
 * window shows that frame as it stands. Its size is the panel HostPlatform
 * found at start-up (640x480 on the RG40XX V), set when begin() runs; before
 * begin() it is empty and nothing drawn lands anywhere. Coordinates are the
 * firmware's -- the panel over the UI scale, 320x240 on that console -- and
 * every logical pixel is stored as scale x scale real ones, so the frame is at
 * the panel's own resolution.
 *
 * Text is not TFT_eSPI's bitmaps here: it is GNU FreeSans, anti-aliased at
 * the real resolution (src/HostText.h), placed and measured in the bitmap
 * fonts' cells so every screen's layout holds. setRotation() changes how logical
 * coordinates land in it, with the same four transforms Board::pollTouch()
 * undoes for touch, so a portrait screen appears turned on a landscape window
 * exactly as it would on a landscape device.
 *
 * Text uses TFT_eSPI's own font data (fetched with the library at the pinned
 * version, never copied into this tree) and follows its rules where screens
 * depend on them: datum offsets from textWidth() and fontHeight(), fonts 2
 * and 4 limited to ASCII 32..126, a background cell painted when foreground
 * and background differ, and fonts this build does not load -- 6, 7 and 8 --
 * drawing nothing and measuring zero, as they do on the device. */

#include <cstddef>
#include <cstdint>
#include <vector>
#include "WString.h"

#define TFT_BLACK       0x0000
#define TFT_NAVY        0x000F
#define TFT_DARKGREEN   0x03E0
#define TFT_DARKCYAN    0x03EF
#define TFT_MAROON      0x7800
#define TFT_PURPLE      0x780F
#define TFT_OLIVE       0x7BE0
#define TFT_LIGHTGREY   0xD69A
#define TFT_DARKGREY    0x7BEF
#define TFT_BLUE        0x001F
#define TFT_GREEN       0x07E0
#define TFT_CYAN        0x07FF
#define TFT_RED         0xF800
#define TFT_MAGENTA     0xF81F
#define TFT_YELLOW      0xFFE0
#define TFT_WHITE       0xFFFF
#define TFT_ORANGE      0xFDA0
#define TFT_GREENYELLOW 0xB7E0
#define TFT_PINK        0xFE19
#define TFT_BROWN       0x9A60
#define TFT_GOLD        0xFEA0
#define TFT_SILVER      0xC618
#define TFT_SKYBLUE     0x867D
#define TFT_VIOLET      0x915C

#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define CL_DATUM 3
#define MC_DATUM 4
#define CC_DATUM 4
#define MR_DATUM 5
#define CR_DATUM 5
#define BL_DATUM 6
#define BC_DATUM 7
#define BR_DATUM 8
#define L_BASELINE 9
#define C_BASELINE 10
#define R_BASELINE 11

/* This panel keeps a paint clip of its own (setPaintClip() below), which the
 * driver it stands in for does not. Ui::TftRenderer reads this to know which
 * of the two it is drawing through. */
#define TFT_ESPI_PAINT_CLIP 1

/* And it can be told about a line of text ui/LangFont.h draws from its own
 * pictures, which never passes through drawString() below: BRAINO_FIT_LOG
 * (host/src/HostFit.h) has to see every line, not only the plain ones. */
#define TFT_ESPI_NOTES_TEXT 1

class TFT_eSPI {
public:
    TFT_eSPI(int16_t w = 240, int16_t h = 320) { (void)w; (void)h; }

    void init(uint8_t tc = 0) { (void)tc; begin(); }
    void begin(uint8_t tc = 0);
    void setRotation(uint8_t r);
    uint8_t getRotation() const { return rotation_; }
    void invertDisplay(bool invert) { inverted_ = invert; }
    void noteTextMeasured(const char* text);
    void noteTextDrawn(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
                       bool onGround);
    void setTextWrap(bool wrapX, bool wrapY = false) { (void)wrapX; (void)wrapY; }

    /* Panel commands. Sleep In/Out and Display On/Off are the only ones the
     * firmware sends, and the window honours them by going dark. */
    void writecommand(uint8_t c);
    void writedata(uint8_t d) { (void)d; }
    uint8_t readcommand8(uint8_t cmd, uint8_t index = 0) { (void)cmd; (void)index; return 0; }
    uint8_t readcommand(uint8_t cmd) { (void)cmd; return 0; }

    int16_t width() const;
    int16_t height() const;

    void fillScreen(uint32_t color);
    void drawPixel(int32_t x, int32_t y, uint32_t color);
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint32_t color);
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint32_t color);
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color);
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t color);
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
    void drawCircle(int32_t x, int32_t y, int32_t r, uint32_t color);
    void fillCircle(int32_t x, int32_t y, int32_t r, uint32_t color);
    void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                      uint32_t color);
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                      uint32_t color);

    void setTextDatum(uint8_t datum) { textDatum_ = datum; }
    uint8_t getTextDatum() const { return textDatum_; }
    void setTextColor(uint16_t fg) { textFg_ = fg; textBg_ = fg; }
    void setTextColor(uint16_t fg, uint16_t bg, bool bgFill = false) {
        (void)bgFill;
        textFg_ = fg;
        textBg_ = bg;
    }
    void setTextSize(uint8_t size) { textSize_ = size < 1 ? 1 : size; }
    /* Thousandths of the text size: the typeface's letters are drawn at any
     * size, so a stretched game canvas can grow its text with it
     * (PanelArt::setTextZoom). */
    void setTextZoomPermille(uint16_t permille) { zoom_ = permille < 1000 ? 1000 : permille; }
    void setTextFont(uint8_t font) { textFont_ = font; }
    void setTextPadding(uint16_t pad) { (void)pad; }
    int16_t fontHeight(int16_t font) const;
    int16_t fontHeight() const { return fontHeight(textFont_); }
    int16_t textWidth(const char* text, uint8_t font) const;
    int16_t textWidth(const char* text) const { return textWidth(text, textFont_); }
    int16_t textWidth(const String& text, uint8_t font) const { return textWidth(text.c_str(), font); }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font);
    int16_t drawString(const char* text, int32_t x, int32_t y) { return drawString(text, x, y, textFont_); }
    int16_t drawString(const String& text, int32_t x, int32_t y, uint8_t font) {
        return drawString(text.c_str(), x, y, font);
    }
    int16_t drawCentreString(const char* text, int32_t x, int32_t y, uint8_t font);
    int16_t drawChar(uint16_t code, int32_t x, int32_t y, uint8_t font);

    void setViewport(int32_t x, int32_t y, int32_t w, int32_t h, bool vpDatum = true);
    void resetViewport();

    /* A paint clip laid over the viewport, in absolute logical coordinates:
     * no pixel lands outside it. The runtime sets one through
     * Ui::TftRenderer while a notice is up, to keep every painter out of the
     * notice's strip, and once more with the strip alone to redraw what the
     * notice covered.
     *
     * It is kept apart from the viewport on purpose. The controls the d-pad's
     * selector stops on are read off what a screen draws, clipped to the
     * viewport the SCREEN set (a row half scrolled out of its list is pressed
     * where it can be seen). A clip laid over the top for a notice has to
     * hide pixels and nothing else, or redrawing the strip under a notice
     * would leave the selector with only the controls inside that strip.
     *
     * paintClipFrame() gives it in the rotation-1 frame, corners inclusive,
     * for the selector itself, which HostPlatform draws over the frame and
     * keeps inside the clip. False when there is none. */
    void setPaintClip(int32_t x, int32_t y, int32_t w, int32_t h);
    void clearPaintClip();
    bool paintClipFrame(int16_t& x0, int16_t& y0, int16_t& x1, int16_t& y1) const;

    void startWrite() {}
    void endWrite() {}
    void setAddrWindow(int32_t x, int32_t y, int32_t w, int32_t h);
    bool getSwapBytes() const { return swapBytes_; }
    void setSwapBytes(bool swap) { swapBytes_ = swap; }
    void pushPixels(const void* data, uint32_t len);
    void pushColor(uint16_t color);

    /* What the host window shows: (frameWidth() x frameHeight()) times
     * frameScale() each way, row-major, at the panel's real resolution. */
    const uint16_t* frame() const { return frame_.data(); }
    int16_t frameWidth() const { return frameW_; }
    int16_t frameHeight() const { return frameH_; }
    int16_t frameScale() const { return scale_; }

    /* Coverage drawn at the real resolution: `w` x `h` real pixels of alpha,
     * with its top-left at logical (x, y) -- viewport datum and all, as any
     * primitive -- moved by (dx, dy) real pixels. Clipped to the viewport and
     * the paint clip like every other pixel. The product mark
     * (HostLogoArt.cpp) is drawn with it. */
    void blendArt(int32_t x, int32_t y, int32_t dx, int32_t dy, const uint8_t* alpha,
                  int32_t w, int32_t h, uint16_t color);

    /* An arc one logical pixel thick at the real resolution, centred on
     * logical pixel (cx, cy) from `fromDeg` to `toDeg` (0 right, clockwise):
     * PanelArt::drawArc() on the host (HostLogoArt.cpp). */
    void drawArcReal(int32_t cx, int32_t cy, int32_t radius, int32_t fromDeg, int32_t toDeg,
                     uint16_t color);
    /* Moves whenever a pixel is written, so the window is shown again only
     * when there is something new to show. */
    uint32_t frameGeneration() const { return frameGen_; }
    /* How many times the whole screen has been cleared: a screen repainting
     * whole, which is how a game puts up its next question. */
    uint32_t screenClears() const { return screenClears_; }

    /* Where the screen's "Prev" (next=false) or "Next" button is, in the
     * rotation-1 frame, or false when none is showing. The host's page keys
     * press it. Read off the labels as they are drawn, because every pager in
     * the firmware is Ui::drawPagerButton() with those words; forgotten when
     * the screen is cleared, the rotation changes, or something is filled over
     * the label without it being drawn again. */
    bool pagerTarget(bool next, int16_t& fx, int16_t& fy) const;
    /* The button the page-on key presses on a screen with no pager, where the
     * screen says it is (Ui::setPageOn()): the first-time setup's Next, which
     * reads Start on its first page. Not by that word, which another screen
     * may use for something else. */
    bool pageOnTarget(int16_t& fx, int16_t& fy) const;
    /* The middle of the control the screen names as where a person goes next
     * (Ui::setNextStop()), in frame pixels: where the d-pad's selector is put
     * as the screen comes up after keys. */
    bool nextStopTarget(int16_t& fx, int16_t& fy) const;
    /* The screen's own way back -- the button that says Back, Cancel, Not now
     * or No deal -- found and forgotten as the pager's are. */
    bool backTarget(int16_t& fx, int16_t& fy) const;

    /* The scrolling list on screen, in the rotation-1 frame -- what the host's
     * cursor needs to scroll it by dragging, as a finger would. Read off
     * RowList's scroll bar as it is drawn (a 6px track, its outline, and a
     * thumb inside it), which is the only scroll bar the firmware has. False
     * when no list on screen is long enough to have one, and in portrait,
     * where the list's up and down are the frame's left and right. */
    struct ScrollArea {
        int16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // the list, inclusive
        int16_t grabX = 0;                        // a column on the track: no control sits there
        bool moreAbove = false;                   // as the screen is seen
        bool moreBelow = false;
    };
    bool scrollArea(ScrollArea& out) const;

    /* The slider on screen -- Settings' brightness and volume -- in the
     * rotation-1 frame, read off Ui::drawSlider() as it draws: an 8px round
     * track, then a handle of radius 10 outlined on it. It is one of the
     * selector's stops, which left and right move along its track; the
     * firmware never hears of it but as presses on the track. Landscape only,
     * as every screen with a slider is. */
    struct Slider {
        int16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // the stop, inclusive
        int16_t from = 0, to = 0;                 // the handle's travel
        int16_t handle = 0;
    };
    bool slider(Slider& out) const;

    /* Where the header's Settings gear, padlock, speaker or Home is, in the
     * rotation-1 frame, or false when it is not on screen. The host's M, R2
     * and L2 press the first three, and the d-pad's selector can stop on all
     * four. Each is recognised by how Ui draws it (the gear's eight teeth and
     * hub, the padlock's shackle, body and keyhole, the speaker's two cone
     * triangles, Home's roof and body) inside the rect LauncherLayout gives
     * it, in the top bar or the launcher header, and forgotten when that rect
     * is painted over whole. Profile is the launcher's player name, which is
     * a button as wide as the name: two round fills, one in the other, inside
     * the room LauncherLayout::profileRect() gives it, counted only while the
     * launcher's own padlock is drawn beside it: the gear is there for the
     * administrator alone, and every player needs to reach the name. Phone is
     * the phone control, a rounded body with a screen and a button cut out.
     * Rotate is the rotation lock, a ring of two arrows (Ui::drawRotateIcon). */
    enum class Icon : uint8_t { Settings, Lock, Mute, Home, Profile, Phone, Rotate };
    bool iconTarget(Icon icon, int16_t& fx, int16_t& fy) const;

    /* The tab after the selected one in the screen's tab strip, wrapping to
     * the first, in the rotation-1 frame; false when no strip is showing.
     * Read off Ui::drawTab() as it draws: a radius-6 fill, then the 7px fill
     * that squares off its bottom, and the selected tab 4px taller than the
     * rest. The host's M presses it. */
    bool nextTabTarget(int16_t& fx, int16_t& fy) const;

    /* The controls on screen, in the rotation-1 frame, for the host's d-pad
     * selector. A control is a fill and an outline of one rectangle, which is
     * how Ui::drawButton() ends and so every button, launcher tile and keyboard
     * key, a tab in a tab strip, or a header icon iconTarget() can find. Forgotten when the screen is
     * cleared, the rotation changes, or something is filled over its middle. A
     * board drawn as one picture, with the squares worked out from where the
     * finger landed, offers nothing here: the stick's crosshair is the way onto
     * those. */
    struct FocusBox {
        int16_t x0, y0, x1, y1;   // inclusive
        bool header;              // a header icon rather than part of the screen
        const char* label;        // the words on it, or the icon's name: for the log
        /* How it was drawn, for the selector's ring: the outline's corner
         * radius in logical pixels, and the fill and outline colours. Known
         * for a fill and an outline; `drawn` false for a tab, the slider and
         * a header icon, whose colours the ring reads off the frame. */
        int16_t radius = 0;
        uint16_t fill = 0, outline = 0;
        bool drawn = false;
        /* A header control that is a button -- the player's name: its ring
         * goes round it like a glyph's, with `radius`, and runs beside
         * `outline`, which is what it has to be told from. */
        bool edged = false;
    };
    /* The periodic table is 118 squares, and its tabs and header besides. */
    static constexpr int MAX_FOCUS = 160;
    int focusTargets(FocusBox* out, int max) const;
    bool displayOn() const { return displayOn_ && !sleeping_; }
    bool asleep() const { return sleeping_; }
    bool inverted() const { return inverted_; }

private:
    /* Logical (x, y) at the current rotation into the frame, or false when it
     * falls outside the clip. Every pixel the shim writes passes through here,
     * so clipping is exact and per pixel -- which is also what TFT_eSPI's
     * drop-the-whole-glyph-past-the-edge rule reduces to for anything
     * visible. */
    bool toFrame(int32_t x, int32_t y, int32_t& fx, int32_t& fy) const;
    void plot(int32_t x, int32_t y, uint16_t color);
    void span(int32_t x0, int32_t x1, int32_t y, uint16_t color);
    void circleQuarters(int32_t x0, int32_t y0, int32_t r, uint8_t corners, uint16_t color);
    void fillCircleHalves(int32_t x0, int32_t y0, int32_t r, uint8_t sides, int32_t stretch,
                          uint16_t color);
    /* Round and slanted shapes at the real resolution (HostTftShapes.cpp). */
    bool realShapes() const;
    void realCircle(int32_t ax, int32_t ay, int32_t r, bool filled, uint8_t quarters,
                    uint16_t color);
    void realLine(int32_t ax0, int32_t ay0, int32_t ax1, int32_t ay1, uint16_t color);
    void realTriangle(int32_t ax0, int32_t ay0, int32_t ax1, int32_t ay1, int32_t ax2,
                      int32_t ay2, uint16_t color);
    void blockRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
    int32_t ttCapPx(uint8_t font) const;
    int32_t ttWidthPermille(uint8_t font) const;
    int32_t ttAdvance(const char* text, uint8_t font) const;
    int32_t ttDraw(const char* text, int32_t x, int32_t y, uint8_t font, int32_t w, int32_t h);
    void blendReal(int32_t px, int32_t py, uint16_t color, uint8_t a);
    void notePagerLabel(const char* text, int32_t x, int32_t y, int32_t w, int32_t h);
    void forgetMarks();
    void forgetMarksUnder(int32_t x, int32_t y, int32_t w, int32_t h);
    /* fillRect() without noting a control: what the shim's own primitives use
     * underneath, so a rounded fill or a glyph's pixels are not a second fill. */
    void fillRectQuiet(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);

    /* A pager label's centre: logical and absolute (for fills, which arrive
     * in logical coordinates) and in the frame (for the tap). */
    struct PagerMark {
        bool valid = false;
        int32_t lx = 0, ly = 0;
        int16_t fx = 0, fy = 0;
    };
    PagerMark pager_[3];   // [0] Prev, [1] Next, [2] the way back

    /* The scroll bar, in absolute logical coordinates at `rot`. `pending` is
     * a track filled but not yet outlined; the outline confirms it, and the
     * thumb drawn inside it says how far the list has scrolled. */
    struct ScrollMark {
        bool pending = false;
        bool valid = false;
        uint8_t rot = 1;
        int32_t x = 0, y = 0, w = 0, h = 0;      // the track
        int32_t thumbTop = 0, thumbBottom = 0;
    };
    ScrollMark scroll_;
    struct SliderMark {
        bool pending = false;
        bool valid = false;
        uint8_t rot = 1;
        int32_t x = 0, y = 0, w = 0;   // the track, 8 tall
        int32_t handle = 0;
    };
    SliderMark slider_;
    void noteSliderFill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);
    void noteSliderHandle(int32_t x, int32_t y, int32_t r);
    void noteScrollFill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);
    void noteScrollOutline(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);

    /* The icon trackers: up to five places each icon can be (the top bar, the
     * launcher header in landscape, and in portrait, the player picker's
     * own Lock and Mute, and the first-time setup's), with a count of the primitives seen inside each
     * since it was last painted over. Slots are tried in that order, so a
     * place that only resembles an icon cannot win over the real one. */
    enum class Prim : uint8_t { Line, CircleOutline, RoundOutline, RoundFill, CircleFill, Triangle };
    struct IconTrack {
        int32_t x = 0, y = 0, w = 0, h = 0;
        uint8_t count[6] = {0};
        int32_t bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;   // round all its round fills: Profile's button
    };
    static constexpr int ICON_KINDS = 7;
    static constexpr int ICON_SLOTS = 5;
    IconTrack icons_[ICON_KINDS][ICON_SLOTS];
    uint8_t iconsRot_ = 0xFF;
    bool iconsGear_ = false;   // the gear was shown when they were placed: it moves the others
    const IconTrack* iconTrack(Icon icon) const;
    bool iconDrawn(Icon icon, int slot) const;
    void placeIcons();
    void noteIconPrim(Prim prim, int32_t x0, int32_t y0, int32_t x1, int32_t y1);
    void forgetIconsUnder(int32_t x, int32_t y, int32_t w, int32_t h);

    /* Tabs, in absolute logical coordinates. `pendingTab_` is a radius-6 fill
     * waiting for the square-off fill that makes it a tab. */
    struct TabMark {
        bool valid = false;
        uint8_t rot = 1;
        int32_t x = 0, top = 0, w = 0, bottom = 0;
    };
    static constexpr int MAX_TABS = 8;
    TabMark tabs_[MAX_TABS];
    TabMark pendingTab_;
    void noteTabFill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r);
    void noteTabSquare(int32_t x, int32_t y, int32_t w, int32_t h);
    bool textGround_ = false;   // the next fillRect() is a line's own ground
    void logicalToFrame(int32_t x, int32_t y, int16_t& fx, int16_t& fy) const;

    /* Controls, in absolute logical coordinates and in the frame. `focusFill_`
     * is the last round fill, waiting for the outline that makes it a control;
     * `button` says the fill before it was that fill's shadow. */
    struct FocusMark {
        bool valid = false;
        bool button = false;
        int32_t x = 0, y = 0, w = 0, h = 0;
        int16_t fx0 = 0, fy0 = 0, fx1 = 0, fy1 = 0;
        char label[24] = {0};     // the first words drawn inside it
        int16_t radius = 0;       // the outline's corner radius
        uint16_t fill = 0, outline = 0;
    };
    struct FocusFill {
        int32_t x = 0, y = 0, w = 0, h = 0;
        bool shadowed = false;
        uint16_t color = 0;
    };
    FocusMark focus_[MAX_FOCUS];
    FocusFill focusFill_;
    void noteFocusFill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
    void noteFocusOutline(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t color);
    void noteFocusLabel(const char* text, int32_t cx, int32_t cy);
    void forgetFocusUnder(int32_t x, int32_t y, int32_t w, int32_t h);
    void forgetFocus();

    int16_t frameW_ = 0;
    int16_t frameH_ = 0;
    int16_t scale_ = 1;   // real pixels per logical one, each way
    std::vector<uint16_t> frame_;
    /* Per real pixel, for one left partly covered: what it was blended
     * over, in what colour and how much (blendReal()). 0 alpha: solid. */
    std::vector<uint16_t> edgeUnder_;
    std::vector<uint16_t> edgeColour_;
    std::vector<uint8_t> edgeAlpha_;
    std::vector<uint16_t> edgeShape_;   // which shape left it: shape_ when it was drawn
    /* The shape now being drawn, as a hash of what it is and where: the same
     * shape drawn again is a redraw, another shape of the same colour is a
     * neighbour (blendReal()). */
    uint16_t shape_ = 0;
    void beginShape(uint32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f = 0,
                    int32_t g = 0);
    uint32_t frameGen_ = 0;
    uint32_t screenClears_ = 0;
    uint8_t rotation_ = 1;
    bool inverted_ = false;
    bool sleeping_ = false;
    bool displayOn_ = true;
    bool swapBytes_ = false;

    int32_t vpX_ = 0, vpY_ = 0, vpW_ = 0, vpH_ = 0;
    bool vpDatum_ = false;
    bool vpActive_ = false;

    int32_t clipX_ = 0, clipY_ = 0, clipW_ = 0, clipH_ = 0;
    bool clipOn_ = false;

    int32_t winX_ = 0, winY_ = 0, winW_ = 0, winH_ = 0, winAt_ = 0;

    uint8_t textDatum_ = TL_DATUM;
    uint16_t textFg_ = TFT_WHITE;
    uint16_t textBg_ = TFT_WHITE;
    uint8_t textSize_ = 1;
    uint16_t zoom_ = 1000;
    uint8_t textFont_ = 1;
};
