// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/CardCalls.h"

#include <string.h>

namespace CardCalls {

bool Guest::write(uint32_t at, const void* src, uint32_t n) {
    uint8_t* const to = memory(at, n);
    if (to) memcpy(to, src, n);
    return to != nullptr;
}

/* In wasm/braino.h's order: a call's number is its place. */
const Link CALLS[] = {
    {"screen_w", "i()", &WasmRun::call_screen_w},
    {"screen_h", "i()", &WasmRun::call_screen_h},
    {"millis", "i()", &WasmRun::call_millis},
    {"fill_rect", "v(iiiii)", &WasmRun::call_fill_rect},
    {"fill_rects", "v(ii)", &WasmRun::call_fill_rects},
    {"button", "v(iiiiii)", &WasmRun::call_button},
    {"line", "v(iiiii)", &WasmRun::call_line},
    {"fill_circle", "v(iiii)", &WasmRun::call_fill_circle},
    {"blit", "v(iiiii)", &WasmRun::call_blit},
    {"sprite", "v(iiiiii)", &WasmRun::call_sprite},
    {"text", "v(iiiiiii)", &WasmRun::call_text},
    {"touch", "i(i)", &WasmRun::call_touch},
    {"keys", "i()", &WasmRun::call_keys},
    {"log", "v(ii)", &WasmRun::call_log},
    {"mark", "v(ii)", &WasmRun::call_mark},
    {"file_read", "i(iiii)", &WasmRun::call_file_read},
    {"store_load", "i(iii)", &WasmRun::call_store_load},
    {"store_save", "v(iii)", &WasmRun::call_store_save},
    {"console_load", "i(ii)", &WasmRun::call_console_load},
    {"console_save", "v(ii)", &WasmRun::call_console_save},
    {"console_clear", "v()", &WasmRun::call_console_clear},
    {"score_get", "i()", &WasmRun::call_score_get},
    {"score_best", "i(ii)", &WasmRun::call_score_best},
    {"sound", "v(i)", &WasmRun::call_sound},
    {"light", "v(ii)", &WasmRun::call_light},
    {"random", "i(i)", &WasmRun::call_random},
    {"battery_low", "i()", &WasmRun::call_battery_low},
    {"go_home", "v()", &WasmRun::call_go_home},
    {"near_count", "i()", &WasmRun::call_near_count},
    {"near_seat", "i(ii)", &WasmRun::call_near_seat},
    {"near_invite", "i(ii)", &WasmRun::call_near_invite},
    {"near_invite_for_us", "i(i)", &WasmRun::call_near_invite_for_us},
    {"near_take_join", "i(i)", &WasmRun::call_near_take_join},
    {"near_publish", "v(iiiii)", &WasmRun::call_near_publish},
    {"near_end", "v(iii)", &WasmRun::call_near_end},
    {"near_stop", "v()", &WasmRun::call_near_stop},
    {"near_stop_later", "v()", &WasmRun::call_near_stop_later},
    {"near_turn_from", "i(iii)", &WasmRun::call_near_turn_from},
    {"near_silent_ms", "i(i)", &WasmRun::call_near_silent_ms},
    {"near_away_ms", "i(i)", &WasmRun::call_near_away_ms},
    {"near_self", "i(i)", &WasmRun::call_near_self},
    {"near_fresh_session", "i(ii)", &WasmRun::call_near_fresh_session},
    {"picture", "i(iiiiii)", &WasmRun::call_picture},
    {"fill_shapes", "v(ii)", &WasmRun::call_fill_shapes},
};
const size_t COUNT = sizeof(CALLS) / sizeof(CALLS[0]);

}  // namespace CardCalls

#endif  // GUME_CARD_GAMES
