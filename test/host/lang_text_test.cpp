// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of src/ui/LangText.cpp and src/ui/Lang.cpp: how translated
// text is written down, cut and looked up, against the real tables.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/lang_text_test.cpp src/ui/LangText.cpp src/ui/Lang.cpp src/ui/LangStrings.cpp src/ui/LangGlyphs.cpp -o lang_text_test && ./lang_text_test
//
// Every character survives being written and read; text is never cut inside
// one, nor between a Hindi letter and the sign drawn with it, wherever the
// buffer ends; a byte that begins nothing draws nothing and never runs past
// the end; every string of every language can be drawn; a string with no
// translation, and one already translated, come back as they went in; and
// every title has one place in each language's alphabet.

#include "ui/Lang.h"
#include "ui/LangTable.h"
#include "ui/LangText.h"

#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

static int failures = 0;
static long checks = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        ++checks;                                                \
        if (!(cond)) {                                           \
            ++failures;                                          \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);     \
            std::printf(__VA_ARGS__);                            \
            std::printf("\n");                                   \
        }                                                        \
    } while (0)

namespace {

std::vector<uint16_t> read(const char* s) {
    std::vector<uint16_t> out;
    while (*s != '\0') out.push_back(LangText::next(s));
    return out;
}

std::vector<std::string> pool(uint8_t language) {
    std::vector<std::string> out;
    const char* p = LANG_STRINGS[language].pool;
    for (uint16_t i = 0; i < LANG_STRING_COUNT; ++i) {
        out.push_back(p);
        p += out.back().size() + 1;
    }
    return out;
}

bool drawable(uint16_t code) {
    if (code >= 0x20 && code < 0x7F) return true;
    if (code == '\n') return true;
    if (code >= LangText::PRIVATE) return code < LangText::PRIVATE + LANG_PRIVATE_COUNT;
    for (uint16_t i = 0; i < LANG_CODE_COUNT; ++i) {
        if (LANG_CODES[i] == code) return true;
    }
    return false;
}

void writtenAndRead() {
    LangText::setPage(nullptr);
    for (uint32_t code = 1; code < 0xE000u + LangText::PRIVATE_MAX; ++code) {
        if (code >= 0xD800 && code < 0xE000) continue;
        char text[5] = {'x', 'x', 'x', 'x', 'x'};
        LangText::encode(static_cast<uint16_t>(code), text);
        const char* p = text;
        const uint16_t back = LangText::next(p);
        CHECK(back == code && *p == '\0', "%04x came back as %04x", static_cast<unsigned>(code), back);
    }
}

void brokenBytes() {
    /* Whatever the bytes, reading ends, and at the end. */
    uint32_t seed = 12345;
    for (int round = 0; round < 20000; ++round) {
        char text[9];
        for (int i = 0; i < 8; ++i) {
            seed = seed * 1103515245u + 12345u;
            text[i] = static_cast<char>(seed >> 16);
        }
        text[8] = '\0';
        const char* p = text;
        while (*p != '\0') {
            const char* was = p;
            LangText::next(p);
            CHECK(p > was && p <= text + std::strlen(text), "round %d read past the end", round);
        }
    }
    const char* cut = "\303";   // the first half of an e acute
    CHECK(LangText::next(cut) == 0 && *cut == '\0', "half a character drew something");
    CHECK(LangText::plain("Plain, 123") && !LangText::plain("Espa\303\261ol"), "plain()");
}

/* Every length of every translated string: what is kept is whole characters,
 * no Hindi letter is parted from its sign, and nothing longer would have
 * fitted. */
void cuts() {
    for (uint8_t l = 0; l < Lang::COUNT - 1; ++l) {
        LangText::setPage(LANG_STRINGS[l].page);
        for (const std::string& s : pool(l)) {
            const std::vector<uint16_t> whole = read(s.c_str());
            for (size_t room = 0; room <= s.size() + 1; ++room) {
                const size_t n = LangText::safeLength(s.c_str(), room);
                CHECK(n <= room && n <= s.size(), "kept %zu of %zu", n, room);
                const std::string kept = s.substr(0, n);
                const std::vector<uint16_t> got = read(kept.c_str());
                bool same = got.size() <= whole.size();
                for (size_t i = 0; same && i < got.size(); ++i) same = got[i] == whole[i];
                CHECK(same, "language %u: \"%s\" cut at %zu changed a character", l, s.c_str(), room);
                if (same && got.size() < whole.size() && !got.empty()) {
                    const uint16_t last = got.back(), then = whole[got.size()];
                    const auto glue = [](uint16_t c) {
                        return c >= LangText::PRIVATE ? LANG_PRIVATE_GLUE[c - LangText::PRIVATE] : 0;
                    };
                    CHECK(!(glue(last) & LANG_GLUE_AFTER) && !(glue(then) & LANG_GLUE_BEFORE),
                          "language %u: a letter was parted from its sign at %zu", l, room);
                }
            }
            char small[12];
            LangText::copy(small, sizeof(small), s.c_str());
            CHECK(std::strlen(small) == LangText::safeLength(s.c_str(), sizeof(small) - 1), "copy()");
        }
    }
    char none[1] = {'x'};
    LangText::copy(none, 1, "word");
    CHECK(none[0] == '\0', "copy() into one byte");
}

void tables() {
    for (uint16_t i = 1; i < LANG_STRING_COUNT; ++i) {
        CHECK(LANG_HASHES[i - 1] < LANG_HASHES[i], "hash %u is out of order", i);
    }
    for (uint8_t l = 0; l < Lang::COUNT - 1; ++l) {
        LangText::setPage(LANG_STRINGS[l].page);
        const std::vector<std::string> strings = pool(l);
        size_t at = 0;
        for (uint16_t i = 0; i < LANG_STRING_COUNT; ++i) {
            if (i % LANG_BLOCK == 0) {
                CHECK(LANG_STRINGS[l].blocks[i / LANG_BLOCK] == at, "block %u of language %u", i, l);
            }
            at += strings[i].size() + 1;
            for (uint16_t code : read(strings[i].c_str())) {
                CHECK(drawable(code), "language %u: nothing draws %04x in \"%s\"", l, code,
                      strings[i].c_str());
            }
        }
    }
}

void lookups() {
    Lang::setCurrent(Lang::Id::English);
    CHECK(std::strcmp(Lang::tr("Settings"), "Settings") == 0, "English is the source");
    CHECK(!Lang::tall() && Lang::lineHeight(1) == 8 && Lang::lineHeight(2) == 16 &&
              Lang::lineHeight(4) == 26, "English lines are the font's own height");
    for (uint8_t l = 1; l < Lang::COUNT; ++l) {
        const Lang::Id id = static_cast<Lang::Id>(l);
        CHECK(Lang::available(id), "language %u is not in the image", l);
        Lang::setCurrent(id);
        const char* settings = Lang::tr("Settings");
        CHECK(std::strcmp(settings, "Settings") != 0, "%s has no Settings", Lang::englishName(id));
        CHECK(Lang::tr(settings) == settings, "%s: a translation was translated again",
              Lang::englishName(id));
        const char* name = "A NAME SOMEBODY TYPED";
        CHECK(Lang::tr(name) == name, "what has no translation comes back as it was");
        CHECK(Lang::tr(nullptr) == nullptr, "null stays null");
        CHECK(Lang::trc("no such context", "Settings")[0] == 'S', "a context is part of the key");
        /* Every chooser shows every name, whatever language it is drawn in. */
        for (uint8_t other = 0; other < Lang::COUNT; ++other) {
            for (uint16_t code : read(Lang::ownName(static_cast<Lang::Id>(other)))) {
                CHECK(drawable(code), "%s cannot draw the name of language %u",
                      Lang::englishName(id), other);
            }
        }
    }
    Lang::setCurrent(static_cast<Lang::Id>(200));
    CHECK(Lang::current() == Lang::Id::English, "a language nobody has is English");
    Lang::setCurrent(Lang::Id::Hindi);
    CHECK(Lang::tall() && Lang::lineHeight(1) > 8, "Hindi stands taller than the line");
}

void words() {
    char out[8];
    Lang::nthWord("one two three", 0, out, sizeof(out));
    CHECK(std::strcmp(out, "one") == 0, "word 0 was %s", out);
    Lang::nthWord("one two three", 2, out, sizeof(out));
    CHECK(std::strcmp(out, "three") == 0, "word 2 was %s", out);
    Lang::nthWord("one two three", 3, out, sizeof(out));
    CHECK(out[0] == '\0', "past the last was %s", out);
    Lang::nthWord("abcdefghijkl", 0, out, sizeof(out));
    CHECK(std::strcmp(out, "abcdefg") == 0, "a long word was %s", out);
}

void alphabet() {
    /* A few titles that are always there; the tile is found by its place. */
    const char* titles[] = {"Math", "Chess", "Shapes", "Flags", "Settings", "Wi-Fi", "Animals"};
    for (uint8_t l = 1; l < Lang::COUNT; ++l) {
        Lang::setCurrent(static_cast<Lang::Id>(l));
        std::set<int16_t> places;
        for (const char* title : titles) {
            uint16_t letter = 0;
            const int16_t rank = Lang::sortRank(title, letter);
            CHECK(rank >= 0 && rank < 1000, "language %u: \"%s\" has no place", l, title);
            CHECK(letter != 0 && drawable(letter), "language %u: \"%s\" has no letter", l, title);
            CHECK(places.insert(rank).second, "language %u: two titles at %d", l, rank);
        }
        uint16_t letter = 0;
        CHECK(Lang::sortRank("no such title", letter) < 0, "a title nobody has sorts as English");
    }
    Lang::setCurrent(Lang::Id::English);
    uint16_t letter = 0;
    CHECK(Lang::sortRank("Math", letter) < 0, "English sorts by its own letters");
}

}  // namespace

int main() {
    writtenAndRead();
    brokenBytes();
    cuts();
    tables();
    lookups();
    words();
    alphabet();
    std::printf("%ld checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
