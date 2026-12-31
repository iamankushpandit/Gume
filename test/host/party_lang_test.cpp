// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of host/src/HostLangUtf8.cpp: what the group games send a
// phone is Lang::tr()'s text turned back into UTF-8, and it must come back
// as exactly the translation that was written. For every entry of every
// lang/*.po, in every language, the Linux and Android tables
// (host/src/HostLangStrings.cpp, HostLangGlyphs.cpp) are asked for it and
// the answer, read back, must equal the msgstr -- Hindi's pre-shaped words
// included, which come back only through the word table tools/gen_lang.py
// writes beside the glyphs. Also: text that is already UTF-8 (a name typed
// on a phone, a "x" sign) passes through untouched. Run by CI through
// tools/run_host_tests.py, from the repository's root; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I host/src test/host/party_lang_test.cpp src/ui/Lang.cpp src/ui/LangText.cpp host/src/HostLangStrings.cpp host/src/HostLangGlyphs.cpp host/src/HostLangUtf8.cpp -o party_lang_test && ./party_lang_test
#include "HostLangUtf8.h"
#include "ui/Lang.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

struct Entry { std::string context, english, text; bool obsolete = false; };

/* A .po string: the quoted pieces of a msgid or msgstr, run together, with
 * C's escapes read. */
static std::string unquote(const std::string& line) {
    std::string out;
    const size_t a = line.find('"'), b = line.rfind('"');
    if (a == std::string::npos || b <= a) return out;
    for (size_t i = a + 1; i < b; ++i) {
        char c = line[i];
        if (c == '\\' && i + 1 < b) {
            c = line[++i];
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
        }
        out += c;
    }
    return out;
}

static std::vector<Entry> readPo(const char* path) {
    std::vector<Entry> out;
    std::ifstream in(path);
    if (!in) return out;
    Entry e;
    std::string* field = nullptr;
    bool any = false;
    auto flush = [&]() {
        if (any && !e.english.empty()) out.push_back(e);
        e = Entry{};
        field = nullptr;
        any = false;
    };
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) {
            flush();
            continue;
        }
        if (line.rfind("#~", 0) == 0) {
            e.obsolete = true;
            continue;
        }
        if (line[0] == '#') continue;
        if (line.rfind("msgctxt ", 0) == 0) {
            field = &e.context;
            *field = unquote(line);
        } else if (line.rfind("msgid ", 0) == 0) {
            field = &e.english;
            *field = unquote(line);
            any = true;
        } else if (line.rfind("msgstr ", 0) == 0) {
            field = &e.text;
            *field = unquote(line);
        } else if (line[0] == '"' && field) {
            *field += unquote(line);
        }
    }
    flush();
    return out;
}

/* What tools/gen_lang.py puts in the tables in place of a typographer's
 * marks (its PLAIN): the panel's fonts have none of them. */
static std::string plain(std::string s) {
    const char* const PAIRS[][2] = {{"\xE2\x80\x99", "'"}, {"\xE2\x80\x98", "'"}, {"\xE2\x80\x9C", "\""},
                                    {"\xE2\x80\x9D", "\""}, {"\xE2\x80\xA6", "..."}, {"\xC2\xA0", " "},
                                    {"\xE2\x80\xAF", " "}};
    for (const auto& p : PAIRS) {
        for (size_t at = s.find(p[0]); at != std::string::npos; at = s.find(p[0], at + std::strlen(p[1]))) {
            s.replace(at, std::strlen(p[0]), p[1]);
        }
    }
    return s;
}

int main() {
    struct Language { Lang::Id id; const char* po; };
    const Language LANGUAGES[] = {{Lang::Id::Spanish, "lang/es.po"},
                                  {Lang::Id::French, "lang/fr.po"},
                                  {Lang::Id::Hindi, "lang/hi.po"},
                                  {Lang::Id::Russian, "lang/ru.po"},
                                  {Lang::Id::Portuguese, "lang/pt.po"}};
    for (const Language& lang : LANGUAGES) {
        const std::vector<Entry> entries = readPo(lang.po);
        CHECK(entries.size() > 100);   // read from the repository's root
        Lang::setCurrent(lang.id);
        int compared = 0, wrong = 0;
        for (const Entry& e : entries) {
            if (e.obsolete || e.text.empty()) continue;
            const char* got = e.context.empty() ? Lang::tr(e.english.c_str())
                                                : Lang::trc(e.context.c_str(), e.english.c_str());
            if (got == e.english.c_str()) continue;   // not in this build's table
            ++compared;
            const std::string back = HostLangUtf8::of(got);
            if (back != plain(e.text)) {
                if (++wrong <= 5) std::printf("  %s: %s\n    want %s\n    got  %s\n", lang.po, e.english.c_str(),
                                              plain(e.text).c_str(), back.c_str());
            }
        }
        std::printf("%s: %d translations read back, %d wrong\n", lang.po, compared, wrong);
        CHECK(compared > 100);
        CHECK(wrong == 0);
    }
    /* UTF-8 already, and plain ASCII: through untouched, whatever the
     * language (the page's codes are not UTF-8's lead bytes). */
    Lang::setCurrent(Lang::Id::Hindi);
    CHECK(HostLangUtf8::of("Ana") == "Ana");
    CHECK(HostLangUtf8::of("7 \xC3\x97 8") == "7 \xC3\x97 8");
    CHECK(HostLangUtf8::of("C\xC3\xB4te d'Ivoire") == "C\xC3\xB4te d'Ivoire");
    CHECK(HostLangUtf8::of("") == "");
    CHECK(HostLangUtf8::of(static_cast<const char*>(nullptr)) == "");
    Lang::setCurrent(Lang::Id::English);
    std::printf("%s: %d checks, %d failed\n", failures ? "FAIL" : "ok", checks, failures);
    return failures ? 1 : 0;
}
