// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

/* The screen in words, for a test that plays Braino in an emulator.
 *
 * One line of JSON whenever the screen's name, its controls or the selected
 * one changes: the line the PC build writes for the same tests
 * (BRAINO_WALK_LOG, host/src/HostInput.cpp), so a test reads both alike. Its
 * shape is stated once, at the top of tools/driver.py. The controls are the
 * ones the d-pad's selector keeps, and where each arrow leads is worked out
 * by the arithmetic it moves by.
 *
 * Only where GUME_SAYS_CONTROLS is set, which is env:qemu's profile and no
 * board's: a player's name is on some screens, and so in this line. Where it
 * goes is the emulator's to say -- it has a serial port for it apart from the
 * console's -- so this file calls one function it does not define, and an
 * image that turned this on by mistake would not link. */

#if GUME_SAYS_CONTROLS

#include <stdarg.h>
#include <string.h>

#include "hal/Watchdog.h"
#include "ui/FocusMath.h"
#include "ui/Lang.h"
#include "ui/LauncherLayout.h"

/* Text for the test, `last` when it ends a line (include/emulator/). */
extern "C" void gumeSayControls(const char* text, size_t length, bool last);

namespace {

Focus::Target s_now[Focus::MAX_TARGETS];
FocusMath::Box s_at[Focus::MAX_TARGETS];
const char* s_named[Focus::MAX_TARGETS];

uint32_t mix(uint32_t hash, const void* bytes, size_t length) {
    const uint8_t* at = static_cast<const uint8_t*>(bytes);
    for (size_t i = 0; i < length; ++i) hash = (hash ^ at[i]) * 16777619u;
    return hash;
}

void say(const char* format, ...) {
    char text[96];
    va_list args;
    va_start(args, format);
    const int length = vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (length > 0) gumeSayControls(text, strlen(text), false);
}

/* Words as JSON. A byte past ASCII is a language's own encoding, not UTF-8,
 * and goes out as \\u00XX, as from the PC build. */
void sayWords(const char* words) {
    for (; *words != '\0'; ++words) {
        const uint8_t c = static_cast<uint8_t>(*words);
        if (c >= 0x80) say("\\u%04x", c);
        else if (c == '"' || c == '\\') say("\\%c", c);
        else if (c >= 0x20 && c < 0x7F) say("%c", c);
    }
}

bool same(const Rect& a, const Rect& b) {
    return a.w > 0 && a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

}  // namespace

void BrainoApp::sayControls() {
    /* The header's controls are the runtime's own rects and not recorded, so
     * they are asked for only where a screen of the runtime's is up. */
    const int count = view_ == View::Game ? selectorTargets(s_now, Focus::MAX_TARGETS)
                                          : Focus::targets(s_now, Focus::MAX_TARGETS);
    const int16_t w = static_cast<int16_t>(renderer_.width());
    const int16_t h = static_cast<int16_t>(renderer_.height());
    const Board::LayoutMode mode = board_.layoutMode();

    /* What each control of a header is, by which rect it is: the names the
     * PC build gives them. */
    const bool home = activeGame_ == &launcher_;
    Rect lock{}, speaker{}, phone{}, rotate{};
    const bool own = !home && activeGame_ != nullptr && activeGame_->headerControls(w, h, lock, speaker);
    if (own) {
        activeGame_->headerPhone(w, h, phone);
        activeGame_->headerRotate(w, h, rotate);
    }
    const struct { Rect at; const char* name; } HEADER[] = {
        {home ? launcher_.nameButton() : Rect{}, "name"},
        {home || own ? Rect{} : LauncherLayout::topBarHomeRect(), "home"},
        {home ? LauncherLayout::lockRect(mode, w) : own ? lock : LauncherLayout::topBarLockRect(w), "lock"},
        {home ? LauncherLayout::speakerRect(mode, w) : own ? speaker : LauncherLayout::topBarSpeakerRect(w), "speaker"},
        {home ? LauncherLayout::phoneRect(mode, w) : own ? phone : LauncherLayout::topBarPhoneRect(w), "phone"},
        {home ? LauncherLayout::rotateRect(mode, w) : own ? rotate : LauncherLayout::topBarRotateRect(w), "rotate"},
        {home ? LauncherLayout::gearRect(mode, w) : own ? Rect{} : LauncherLayout::topBarSettingsRect(w), "gear"},
        {home ? LauncherLayout::searchRect(mode, w) : Rect{}, "search"},
    };

    const char* screen = Watchdog::context();
    if (screen == nullptr) screen = "";
    int selected = -1;
    bool back = false;
    uint32_t hash = mix(2166136261u, screen, strlen(screen));
    for (int i = 0; i < count; ++i) {
        const Focus::Target& t = s_now[i];
        FocusMath::Box& b = s_at[i];
        b.x0 = t.box.x;
        b.y0 = t.box.y;
        b.x1 = static_cast<int16_t>(t.box.x + t.box.w - 1);
        b.y1 = static_cast<int16_t>(t.box.y + t.box.h - 1);
        b.header = t.header;
        s_named[i] = t.said;
        for (const auto& one : HEADER) {
            if (t.header && same(t.box, one.at)) s_named[i] = one.name;
        }
        for (const char* word : {"Back", "Cancel", "Not now", "No deal"}) {
            back = back || strcmp(s_named[i], word) == 0 || strcmp(s_named[i], Lang::tr(word)) == 0;
        }
        if (sel_.on && same(t.box, sel_.sel.box)) selected = i;
        const int16_t numbers[] = {b.x0, b.y0, b.x1, b.y1, static_cast<int16_t>(t.header)};
        hash = mix(hash, numbers, sizeof(numbers));
        hash = mix(hash, s_named[i], strlen(s_named[i]) + 1);
    }
    Focus::ScrollArea list;
    const bool lists = Focus::scrollArea(list);
    /* A new screen after a key: the selector is not on it yet, and will be. */
    const bool placing = view_ == View::Game && sel_.placeDue;
    const int rest[] = {selected, placing, w, h, lists && list.moreAbove, lists && list.moreBelow};
    hash = mix(hash, rest, sizeof(rest));
    static uint32_t last = 0;
    if (hash == last) return;
    last = hash;

    say("[walk] {\"screen\":\"");
    sayWords(screen);
    say("\",\"size\":[%d,%d],\"stage\":0,\"sel\":%d,\"placing\":%d,\"back\":%d,\"more\":[%d,%d],\"boxes\":[",
        w, h, selected, placing, back, lists && list.moreAbove, lists && list.moreBelow);
    for (int i = 0; i < count; ++i) {
        const FocusMath::Box& b = s_at[i];
        const auto vertical = [&](int dy) {
            const int to = FocusMath::step(s_at, count, b, 0, dy);
            return to >= 0 ? to : FocusMath::stepBeyond(s_at, count, b, dy);
        };
        say("%s{\"b\":[%d,%d,%d,%d],\"h\":%d,\"n\":\"", i > 0 ? "," : "", b.x0, b.y0, b.x1, b.y1, b.header);
        sayWords(s_named[i]);
        say("\",\"to\":[%d,%d,%d,%d]}", vertical(-1), vertical(1), FocusMath::step(s_at, count, b, -1, 0),
            FocusMath::step(s_at, count, b, 1, 0));
    }
    gumeSayControls("]}", 2, true);
}

#endif  /* GUME_SAYS_CONTROLS */
