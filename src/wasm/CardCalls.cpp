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
    {"screen_w", "i()", &WasmRun::call_screen_w, Kind::AboutTheConsole},
    {"screen_h", "i()", &WasmRun::call_screen_h, Kind::AboutTheConsole},
    {"millis", "i()", &WasmRun::call_millis, Kind::AboutTheConsole},
    {"fill_rect", "v(iiiii)", &WasmRun::call_fill_rect, Kind::Draw},
    {"fill_rects", "v(r12#<4096)", &WasmRun::call_fill_rects, Kind::Draw},
    {"button", "v(iiiiii)", &WasmRun::call_button, Kind::Draw},
    {"line", "v(iiiii)", &WasmRun::call_line, Kind::Draw},
    {"fill_circle", "v(iiii)", &WasmRun::call_fill_circle, Kind::Draw},
    {"blit", "v(iiiir2@)", &WasmRun::call_blit, Kind::Draw},
    {"sprite", "v(iiiir2@i)", &WasmRun::call_sprite, Kind::Draw},
    {"text", "v(iir1#<63iii)", &WasmRun::call_text, Kind::Draw},
    {"touch", "i(w12)", &WasmRun::call_touch, Kind::Input},
    {"keys", "i()", &WasmRun::call_keys, Kind::Input},
    {"log", "v(r1#<64)", &WasmRun::call_log, Kind::Bench},
    {"mark", "v(r1#<19)", &WasmRun::call_mark, Kind::Bench},
    {"file_read", "i(iiw1#<4096)", &WasmRun::call_file_read, Kind::OwnFiles},
    {"store_load", "i(iw1#<512)", &WasmRun::call_store_load, Kind::OwnFiles},
    {"store_save", "v(ir1#<512)", &WasmRun::call_store_save, Kind::OwnFiles},
    {"table_load", "i(w1#<512)", &WasmRun::call_table_load, Kind::OwnFiles},
    {"table_save", "v(ir1#<512)", &WasmRun::call_table_save, Kind::OwnFiles},
    {"table_clear", "v()", &WasmRun::call_table_clear, Kind::OwnFiles},
    {"score_get", "i()", &WasmRun::call_score_get, Kind::OwnFiles},
    {"score_best", "i(ii)", &WasmRun::call_score_best, Kind::OwnFiles},
    {"sound", "v(i)", &WasmRun::call_sound, Kind::Feedback},
    {"light", "v(ii)", &WasmRun::call_light, Kind::Feedback},
    {"random", "i(i)", &WasmRun::call_random, Kind::AboutTheConsole},
    {"go_home", "v()", &WasmRun::call_go_home, Kind::AboutTheConsole},
    {"near_count", "i()", &WasmRun::call_near_count, Kind::Nearby},
    {"near_seat", "i(iw8)", &WasmRun::call_near_seat, Kind::Nearby},
    {"near_label", "v(iiiiii)", &WasmRun::call_near_label, Kind::Nearby},
    {"near_seed", "i(ii)", &WasmRun::call_near_seed, Kind::Nearby},
    {"near_table", "i()", &WasmRun::call_near_table, Kind::Nearby, -1},
    {"near_invite", "i(ii)", &WasmRun::call_near_invite, Kind::Nearby, -1},
    {"near_invite_for_us", "i(w8)", &WasmRun::call_near_invite_for_us, Kind::Nearby},
    {"near_take_join", "i(w8)", &WasmRun::call_near_take_join, Kind::Nearby},
    {"near_publish", "i(iiiii)", &WasmRun::call_near_publish, Kind::Nearby},
    {"near_end", "i(iii)", &WasmRun::call_near_end, Kind::Nearby},
    {"near_stop", "v()", &WasmRun::call_near_stop, Kind::Nearby},
    {"near_stop_later", "v()", &WasmRun::call_near_stop_later, Kind::Nearby},
    {"near_turn_from", "i(iiw8)", &WasmRun::call_near_turn_from, Kind::Nearby},
    {"near_silent_ms", "i(i)", &WasmRun::call_near_silent_ms, Kind::Nearby, -1},
    {"near_away_ms", "i(i)", &WasmRun::call_near_away_ms, Kind::Nearby, -1},
    {"near_fresh_session", "i(ii)", &WasmRun::call_near_fresh_session, Kind::Nearby},
    {"picture", "i(iiiiii)", &WasmRun::call_picture, Kind::Draw},
    {"fill_shapes", "v(r12#<4096)", &WasmRun::call_fill_shapes, Kind::Draw},
};
const size_t COUNT = sizeof(CALLS) / sizeof(CALLS[0]);

namespace {

uint32_t digits(const char*& p) {
    uint32_t n = 0;
    while (*p >= '0' && *p <= '9') n = n * 10 + static_cast<uint32_t>(*p++ - '0');
    return n;
}

/* One side of a picture. Past 16 bits the call draws nothing at all
 * (WasmClip::sane()), so it looks at nothing. */
uint32_t side(int32_t v) { return v > 0 && v <= 32767 ? static_cast<uint32_t>(v) : 0; }

}  // namespace

int plain(const Link& call, char (&out)[PLAIN]) {
    int n = 0;
    out[0] = call.sig[0];
    out[1] = '(';
    for (const char* p = call.sig + 2; *p && n < MOST_NUMBERS; ++p) n += *p == 'i' || *p == 'r' || *p == 'w' || *p == '#';
    memset(out + 2, 'i', static_cast<size_t>(n));
    out[2 + n] = ')';
    out[3 + n] = 0;
    return n;
}

int32_t make(const Link& call, Guest& g, const int32_t* a, bool nearby) {
    int i = 0;
    for (const char* p = call.sig + 2; *p && *p != ')'; ++i) {
        const char way = *p++;
        if (way == 'i') continue;
        const uint32_t at = static_cast<uint32_t>(a[i]);
        uint32_t n = digits(p);
        if (*p == '#') {
            p += 2;
            const int32_t most = static_cast<int32_t>(digits(p)), asked = a[++i];
            n *= static_cast<uint32_t>(asked < 0 ? 0 : asked < most ? asked : most);
        } else if (*p == '@') {
            ++p;
            n *= side(a[i - 2]) * side(a[i - 1]);
        }
        if (n && !(way == 'w' ? g.memory(at, n) != nullptr : g.holds(at, n))) return g.outside();
    }
    if (call.kind == Kind::Nearby && !nearby) return call.no;
    return call.fn(g, a);
}

}  // namespace CardCalls

#endif  // GUME_CARD_GAMES
