// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HostFit.h"

#include "HostTestEnv.h"

#include "ui/LangText.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace HostFit {

const bool on = HostTestEnv::get("BRAINO_FIT_LOG") != nullptr;
const bool words = HostTestEnv::get("BRAINO_WORDS_LOG") != nullptr;

namespace {

struct Box {
    int32_t x, y, w, h;
    std::string text;
};

std::deque<std::string> s_measured;   // the last few strings asked about
/* How many texts had been drawn when each of s_measured was asked about. */
std::deque<uint32_t> s_measuredAt;
uint32_t s_drawn = 0;
std::vector<Box> s_words;             // words on the panel, oldest first
std::vector<Box> s_outlines;          // outlines on the panel, oldest first
Box s_fill{0, 0, 0, 0, ""};           // the last box filled

/* Words something covers part of, until the frame is over. */
struct Covered {
    Box words;
    int32_t by;
    std::string other;
};
std::vector<Covered> s_covered;
std::map<std::string, int32_t> s_said;   // and by how much, since an app was opened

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
    const auto was = s_said.emplace(std::string(kind) + text + other, by);
    if (!was.second && was.first->second >= by) return;
    was.first->second = by;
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

bool wholly(const Box& a, const Box& b) {
    return a.x <= b.x && a.y <= b.y && a.x + a.w >= b.x + b.w && a.y + a.h >= b.y + b.h;
}

/* Rows (or columns) of `t` that `fill` paints, where it paints some of it
 * and not all: a word cut by what came after it. */
int32_t cutBy(const Box& fill, const Box& t) {
    const int32_t ox = std::min(fill.x + fill.w, t.x + t.w) - std::max(fill.x, t.x);
    const int32_t oy = std::min(fill.y + fill.h, t.y + t.h) - std::max(fill.y, t.y);
    if (ox <= 2 || oy <= 0 || covers(fill, t)) return 0;
    return oy < t.h ? oy : ox;
}

void cover(const Box& t, int32_t by, const std::string& other) {
    for (Covered& c : s_covered) {
        if (c.words.text == t.text && c.words.x == t.x && c.words.y == t.y) {
            if (by > c.by) {
                c.by = by;
                c.other = other;
            }
            return;
        }
    }
    s_covered.push_back(Covered{t, by, other});
}

/* New words that take the place of `t`: the same ones, or others on its row
 * from the same start, end or middle. */
bool inPlaceOf(const Box& me, const Box& t) {
    return t.text == me.text ||
           (std::abs(t.y - me.y) <= 1 && t.h == me.h &&
            (std::abs(t.x - me.x) <= 1 || std::abs(t.x + t.w - me.x - me.w) <= 1 ||
             std::abs(t.x + t.w / 2 - me.x - me.w / 2) <= 1));
}

/* Whether `t` lies across one of the outline's four edges -- a row or a
 * column the outline was drawn along, inside the outline's own span. Words
 * wholly inside it, wholly outside it, or a label in a button are not. */
bool crosses(const Box& o, const Box& t) {
    if (t.w <= 0 || t.h <= 0) return false;
    const bool acrossX = t.x < o.x + o.w && t.x + t.w > o.x;
    const bool acrossY = t.y < o.y + o.h && t.y + t.h > o.y;
    const auto onRow = [&](int32_t row) { return acrossX && t.y <= row && t.y + t.h > row; };
    const auto onCol = [&](int32_t col) { return acrossY && t.x <= col && t.x + t.w > col; };
    return onRow(o.y) || onRow(o.y + o.h - 1) || onCol(o.x) || onCol(o.x + o.w - 1);
}

void checkOutlines(const Box& t, uint8_t font) {
    for (const Box& o : s_outlines) {
        if (crosses(o, t)) {
            say("outline", t.text, font, 0, "");
            return;
        }
    }
}

/* A page counter, "3/19" and nothing else: said every time it is drawn, so
 * a test turning About's pages knows which screen it is on and how many
 * there are, rather than guessing the end from a picture that did not
 * change (tools/about_fit_test.py). */
void noteCounter(const std::string& text) {
    unsigned at = 0, of = 0;
    int read = 0;
    if (std::sscanf(text.c_str(), "%u/%u%n", &at, &of, &read) != 2) return;
    if (read != static_cast<int>(text.size())) return;
    std::printf("[fit] counter %u/%u\n", at, of);
    std::fflush(stdout);
}

}  // namespace

void frameOver() {
    for (const Covered& c : s_covered) say("under", c.words.text, 0, c.by, c.other);
    s_covered.clear();
}

void opened() { s_said.clear(); }

void wordsNow(const char* text) { std::printf("[words] %s\n", shown(text).c_str()); }

void filledNow(int32_t x, int32_t y, int32_t w, int32_t h) {
    const Box box{x, y, w, h, ""};
    for (size_t i = s_outlines.size(); i-- > 0;) {
        if (wholly(box, s_outlines[i])) s_outlines.erase(s_outlines.begin() + static_cast<long>(i));
    }
    for (size_t i = s_covered.size(); i-- > 0;) {
        if (covers(box, s_covered[i].words)) s_covered.erase(s_covered.begin() + static_cast<long>(i));
    }
    for (size_t i = s_words.size(); i-- > 0;) {
        const Box& t = s_words[i];
        if (const int32_t by = cutBy(box, t)) cover(t, by, "");
        /* Most of it gone is gone: a button's corners are round. */
        const int32_t ox = std::min(x + w, t.x + t.w) - std::max(x, t.x);
        const int32_t oy = std::min(y + h, t.y + t.h) - std::max(y, t.y);
        if (covers(box, t) || (ox > 0 && oy > 0 && 2 * ox * oy > t.w * t.h)) {
            s_words.erase(s_words.begin() + static_cast<long>(i));
        }
    }
    if (w >= 12 && h >= 10) s_fill = box;
}

void outlinedNow(int32_t x, int32_t y, int32_t w, int32_t h) {
    s_outlines.push_back(Box{x, y, w, h, ""});
    if (s_outlines.size() > 64) s_outlines.erase(s_outlines.begin());
}

void groundNow(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (s_words.empty()) return;
    /* drawnNow() has just recorded the line being drawn, at its cell; its
     * ground says how tall its ink really is. */
    Box& me = s_words.back();
    const int32_t top = std::min(me.y, y), foot = std::max(me.y + me.h, y + h);
    me.y = top;
    me.h = foot - top;
    const Box ground{x, y, w, h, ""};
    for (size_t i = 0; i + 1 < s_words.size(); ++i) {
        if (const int32_t by = cutBy(ground, s_words[i])) cover(s_words[i], by, me.text);
    }
    checkOutlines(me, 0);
}

void measuredNow(const char* text) {
    if (text == nullptr || *text == '\0' || std::strlen(text) < 2) return;
    if (!s_measured.empty() && s_measured.back() == text) return;
    s_measured.push_back(text);
    s_measuredAt.push_back(s_drawn);
    if (s_measured.size() > 80) {
        s_measured.pop_front();
        s_measuredAt.pop_front();
    }
}

void drawnNow(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
              int32_t clipX, int32_t clipY, int32_t clipW, int32_t clipH) {
    if (text == nullptr || *text == '\0' || w <= 0) return;
    const std::string now = text;
    noteCounter(now);

    /* Ui::fitted() leaves a '.' where it cut, having measured the whole --
     * just now: a whole is looked for among what was measured since the text
     * drawn before last, so that a fitting done ahead of one other draw is
     * still seen. Wrapping a sentence measures longer lines than it draws,
     * and draws other lines in between; a line it draws is not a cut of a
     * longer one measured for another line or row (issue 199: "capital." on
     * the second line of one sentence, after "capitales." in the row above),
     * nor of its own words up to its own full stop ("...a casa." with
     * "...a casa. Amigos" measured to see it did not fit). */
    ++s_drawn;
    if (now.size() > 1 && now.back() == '.') {
        const std::string kept = now.substr(0, now.size() - 1);
        const std::string* all = nullptr;
        for (size_t i = 0; i < s_measured.size(); ++i) {
            const std::string& m = s_measured[i];
            if (s_drawn - s_measuredAt[i] > 2) continue;
            if (m.compare(0, now.size(), now) == 0) continue;   // its own words, to its full stop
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

    /* As far as the panel or its viewport shows it: what is past the edge was
     * said above, and no box drawn later reaches it. */
    const int32_t left = std::max(x, clipX), right = std::min(x + w, clipX + clipW);
    const Box me{left, y, right - left, h, now};
    checkOutlines(me, font);
    for (size_t i = s_covered.size(); i-- > 0;) {
        const Box& t = s_covered[i].words;
        const bool meets = me.x < t.x + t.w && t.x < me.x + me.w && me.y < t.y + t.h && t.y < me.y + me.h;
        if (meets && inPlaceOf(me, t)) s_covered.erase(s_covered.begin() + static_cast<long>(i));
    }
    for (size_t i = s_words.size(); i-- > 0;) {
        const Box t = s_words[i];
        const int32_t ox = std::min(x + w, t.x + t.w) - std::max(x, t.x);
        const int32_t oy = std::min(y + h, t.y + t.h) - std::max(y, t.y);
        if (ox <= 0 || oy <= 0) continue;
        /* The same words, or new words in the same place, replace the old. */
        if (inPlaceOf(me, t)) {
            s_words.erase(s_words.begin() + static_cast<long>(i));
        } else if (ox > 2 && oy > (h > t.h ? t.h : h) / 3) {
            say("over", now, font, ox, t.text);
        }
    }
    s_words.push_back(me);
    if (s_words.size() > 400) s_words.erase(s_words.begin());
}

}  // namespace HostFit
