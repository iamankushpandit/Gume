// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HostFit.h"

#include "ui/LangText.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <set>
#include <string>
#include <vector>

namespace HostFit {

const bool on = std::getenv("BRAINO_FIT_LOG") != nullptr;

namespace {

struct Box {
    int32_t x, y, w, h;
    std::string text;
};

std::deque<std::string> s_measured;   // the last few strings asked about
std::vector<Box> s_words;             // words on the panel, oldest first
Box s_fill{0, 0, 0, 0, ""};           // the last box filled
bool s_ownGround = false;             // the next fill is a line's own ground

/* The text as a terminal shows it, and its bytes: a Hindi shape has no
 * letter of its own to print, and tools/lang_fit.py turns the bytes back
 * into the English. */
std::string shown(const char* text) {
    std::string out;
    for (const char* s = text; *s;) {
        const uint16_t c = LangText::next(s);
        if (c == 0) {
            out += '?';
        } else if (c >= LangText::PRIVATE && c < LangText::PRIVATE + LangText::PRIVATE_MAX) {
            out += '*';
        } else if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x800) {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        } else {
            out += static_cast<char>(0xE0 | (c >> 12));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return out;
}

std::string hex(const char* text) {
    std::string out;
    char two[4];
    for (const char* s = text; *s; ++s) {
        std::snprintf(two, sizeof(two), "%02x", static_cast<unsigned char>(*s));
        out += two;
    }
    return out;
}

void say(const char* kind, const std::string& text, uint8_t font, int32_t by,
         const std::string& other) {
    static std::set<std::string> said;
    if (!said.insert(std::string(kind) + text + other).second) return;
    std::printf("[fit] %s font=%u by=%d \"%s\" %s%s%s hex=%s\n", kind, font, by,
                shown(text.c_str()).c_str(), other.empty() ? "" : "/ \"",
                other.empty() ? "" : shown(other.c_str()).c_str(), other.empty() ? "" : "\"",
                hex(text.c_str()).c_str());
    std::fflush(stdout);
}

bool covers(const Box& a, const Box& b) {
    return a.x <= b.x + 1 && a.y <= b.y + 2 && a.x + a.w >= b.x + b.w - 1 &&
           a.y + a.h >= b.y + b.h - 2;
}

}  // namespace

void groundNext() { s_ownGround = true; }

void filledNow(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (s_ownGround) {
        s_ownGround = false;
        return;
    }
    const Box box{x, y, w, h, ""};
    for (size_t i = s_words.size(); i-- > 0;) {
        const Box& t = s_words[i];
        /* Most of it gone is gone: a button's corners are round. */
        const int32_t ox = std::min(x + w, t.x + t.w) - std::max(x, t.x);
        const int32_t oy = std::min(y + h, t.y + t.h) - std::max(y, t.y);
        if (covers(box, t) || (ox > 0 && oy > 0 && 2 * ox * oy > t.w * t.h)) {
            s_words.erase(s_words.begin() + static_cast<long>(i));
        }
    }
    if (w >= 12 && h >= 10) s_fill = box;
}

void measuredNow(const char* text) {
    if (text == nullptr || *text == '\0' || std::strlen(text) < 2) return;
    if (!s_measured.empty() && s_measured.back() == text) return;
    s_measured.push_back(text);
    if (s_measured.size() > 80) s_measured.pop_front();
}

void drawnNow(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
              int32_t clipX, int32_t clipY, int32_t clipW, int32_t clipH) {
    if (text == nullptr || *text == '\0' || w <= 0) return;
    const std::string now = text;

    /* Ui::fitted() leaves a '.' where it cut, having measured the whole. */
    if (now.size() > 1 && now.back() == '.') {
        const std::string kept = now.substr(0, now.size() - 1);
        const std::string* all = nullptr;
        for (const std::string& m : s_measured) {
            if (m.size() > now.size() && m.compare(0, kept.size(), kept) == 0 &&
                (all == nullptr || m.size() > all->size())) {
                all = &m;
            }
        }
        if (all != nullptr) say("cut", *all, font, 0, now);
    }
    /* Ui::shortened() takes one character off at a time and leaves no mark:
     * the measurements before this one are the same words, each a character
     * longer than the next. Wrapping drops whole words, so it is not this. */
    const std::string* whole = nullptr;
    size_t len = now.size();
    for (size_t i = s_measured.size(); i-- > 0;) {
        const std::string& m = s_measured[i];
        if (m == now && whole == nullptr) continue;
        if (m.size() <= len || m.size() > len + 3 || m.compare(0, now.size(), now) != 0) break;
        const char* rest = m.c_str() + len;
        LangText::next(rest);
        if (*rest != '\0') break;
        whole = &m;
        len = m.size();
    }
    if (whole != nullptr) say("short", *whole, font, 0, now);

    if (y + h <= clipY || y >= clipY + clipH) return;   // scrolled out of its list
    if ((x < clipX || x + w > clipX + clipW + 1)) {
        say("edge", now, font, std::max(clipX - x, x + w - clipX - clipW), "");
    }
    const int32_t cx = x + w / 2, cy = y + h / 2;
    if (s_fill.w < clipW - 4 && cx >= s_fill.x && cx < s_fill.x + s_fill.w && cy >= s_fill.y &&
        cy < s_fill.y + s_fill.h && (x < s_fill.x || x + w > s_fill.x + s_fill.w)) {
        say("box", now, font, std::max(s_fill.x - x, x + w - s_fill.x - s_fill.w), "");
    }

    const Box me{x, y, w, h, now};
    for (size_t i = s_words.size(); i-- > 0;) {
        const Box t = s_words[i];
        const int32_t ox = std::min(x + w, t.x + t.w) - std::max(x, t.x);
        const int32_t oy = std::min(y + h, t.y + t.h) - std::max(y, t.y);
        if (ox <= 0 || oy <= 0) continue;
        /* The same words, or new words in the same place, replace the old. */
        const bool same = t.text == now || (std::abs(t.y - y) <= 1 && t.h == h &&
                                            (std::abs(t.x - x) <= 1 || std::abs(t.x + t.w - x - w) <= 1 ||
                                             std::abs(t.x + t.w / 2 - cx) <= 1));
        if (same) {
            s_words.erase(s_words.begin() + static_cast<long>(i));
        } else if (ox > 2 && oy > (h > t.h ? t.h : h) / 3) {
            say("over", now, font, ox, t.text);
        }
    }
    s_words.push_back(me);
    if (s_words.size() > 400) s_words.erase(s_words.begin());
}

}  // namespace HostFit
