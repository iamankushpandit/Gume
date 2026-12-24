// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#if GUME_CARD_GAMES
#include "wasm/WasmApp.h"
#endif

/* What the runtime knows about the screen that is up, for ScreenKind.h's
 * rules. A new screen that asks for the administrator's PIN has to be named
 * here as well as calling PhoneLink::pinJudged(), or a phone's wrong PINs on
 * it start no wait. */
ScreenKind::Facts BrainoApp::screenUp() const {
    ScreenKind::Facts f;
    f.shown = view_ == View::Game;
    f.playable = games_.playable.holds(activeGame_);
#if GUME_CARD_GAMES
    f.cardGame = activeGame_ == &wasmApp() && wasmApp().running();
#endif
    f.asksPin = (activeGame_ == &setup_ && setup_.asksPin()) ||
                (activeGame_ == &games_.profile && games_.profile.asksPin());
    return f;
}
