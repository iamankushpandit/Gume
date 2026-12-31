// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of host/android/src/ByteFormat.h: snprintf() for a
// translated format, read a byte at a time, as the Android build does it.
//
// Android 7's C library gives up on a format that is not UTF-8 and writes
// nothing, so every translated "Level %u" with a Hindi or Russian letter in
// it came out empty on the Galaxy Tab A (issue 158). glibc reads a format a
// byte at a time, so here its snprintf() is the reference: for every entry
// of every lang/*.po whose English has a conversion, the Linux and Android
// tables are asked for the translation, and ByteFormat::format() must give
// exactly what glibc gives with the same arguments, at full size and cut
// short at every length -- and never an empty line where the English has
// words. Run by CI through tools/run_host_tests.py, from the repository's
// root; by hand:
//   g++ -std=c++17 -O0 -Wall -Wextra -Wno-format-security -Wno-format-nonliteral -I src -I host/src -I host/android/src test/host/byte_format_test.cpp src/ui/Lang.cpp src/ui/LangText.cpp host/src/HostLangStrings.cpp host/src/HostLangGlyphs.cpp -o byte_format_test && ./byte_format_test
#include "ByteFormat.h"
#include "ui/Lang.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

static int failures = 0, checks = 0;
#define CHECK(c, ...)                                                    \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            if (failures <= 40) {                                        \
                std::printf("FAIL line %d: %s: ", __LINE__, #c);         \
                std::printf(__VA_ARGS__);                                \
                std::printf("\n");                                       \
            }                                                            \
        }                                                                \
    } while (0)

static int ours(char* out, size_t size, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = ByteFormat::format(out, size, fmt, ap, std::snprintf);
    va_end(ap);
    return n;
}

struct Entry { std::string context, english; };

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
    Entry e;
    std::string* field = nullptr;
    bool obsolete = false;
    std::string line, ignored;
    auto flush = [&]() {
        if (!obsolete && !e.english.empty()) out.push_back(e);
        e = Entry{};
        field = nullptr;
        obsolete = false;
    };
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) { flush(); continue; }
        if (line.rfind("#~", 0) == 0) { obsolete = true; continue; }
        if (line[0] == '#') continue;
        if (line.rfind("msgctxt ", 0) == 0) { field = &e.context; *field = unquote(line); }
        else if (line.rfind("msgid ", 0) == 0) { field = &e.english; *field = unquote(line); }
        else if (line.rfind("msgstr ", 0) == 0) { field = &ignored; }
        else if (line[0] == '"' && field) *field += unquote(line);
    }
    flush();
    return out;
}

/* The conversions of a format, as the kinds of argument they take:
 * I an int (d i u x c), L a long (with l), S a string, D a double. Empty
 * when the format holds something this test does not pass, or is no format. */
static std::string kinds(const std::string& f) {
    std::string out;
    for (size_t i = 0; i < f.size(); ++i) {
        if (f[i] != '%') continue;
        size_t j = i + 1;
        while (j < f.size() && std::strchr("-+ #0", f[j])) ++j;
        while (j < f.size() && f[j] >= '0' && f[j] <= '9') ++j;
        if (j < f.size() && f[j] == '.') { ++j; while (j < f.size() && f[j] >= '0' && f[j] <= '9') ++j; }
        int longs = 0;
        while (j < f.size() && f[j] == 'l') { ++longs; ++j; }
        if (j >= f.size()) return "?";
        const char c = f[j];
        if (c == '%') { i = j; continue; }
        if (std::strchr("diuxXoc", c)) out += longs ? 'L' : 'I';
        else if (c == 's') out += 'S';
        else if (c == 'f') out += 'D';
        else return "?";   // not a conversion: the line is not used as a format
        i = j;
    }
    return out;
}

static const char* g_hindi = nullptr;

/* Both formatters, every size from nothing to the whole and past it, with the
 * arguments gathered so far. */
template <class... A>
static void compare(const char* label, const char* fmt, A... a) {
    char want[1024], got[1024];
    const int n = std::snprintf(want, sizeof(want), fmt, a...);
    const int m = ours(got, sizeof(got), fmt, a...);
    CHECK(n == m && std::strcmp(want, got) == 0, "%s: \"%s\" glibc %d \"%s\", ours %d \"%s\"", label, fmt, n, want,
          m, got);
    CHECK(m > 0, "%s: \"%s\" came out empty", label, fmt);
    for (int size = 0; size <= n + 1; ++size) {
        char cutWant[1024], cutGot[1024];
        std::memset(cutWant, 'x', sizeof(cutWant));
        std::memset(cutGot, 'x', sizeof(cutGot));
        const int nw = std::snprintf(cutWant, static_cast<size_t>(size), fmt, a...);
        const int ng = ours(cutGot, static_cast<size_t>(size), fmt, a...);
        const bool same = nw == ng && std::memcmp(cutWant, cutGot, static_cast<size_t>(size) + 1) == 0;
        CHECK(same, "%s: \"%s\" cut at %d", label, fmt, size);
    }
}

/* The arguments, one per conversion, of the kind each one reads. */
template <class... A>
static void call(const char* label, const char* fmt, const std::string& k, size_t at, A... a) {
    if constexpr (sizeof...(A) >= 6) {
        compare(label, fmt, a...);
    } else {
        if (at == k.size()) { compare(label, fmt, a...); return; }
        switch (k[at]) {
        case 'I': call(label, fmt, k, at + 1, a..., static_cast<int>(40 + at)); break;
        case 'L': call(label, fmt, k, at + 1, a..., static_cast<long>(123450 + at)); break;
        case 'S': call(label, fmt, k, at + 1, a..., at % 2 ? g_hindi : "Ankle"); break;
        case 'D':   // only ever early in a line; kept there, or the cases multiply past compiling
            if constexpr (sizeof...(A) < 2) call(label, fmt, k, at + 1, a..., 3.25 + at);
            else CHECK(false, "%s: \"%s\" has a double past its second argument", label, fmt);
            break;
        }
    }
}

int main() {
    /* The cases Android lost, and the edges of the reader. */
    Lang::setCurrent(Lang::Id::Hindi);
    g_hindi = Lang::tr("Level %u");
    CHECK(ByteFormat::needed(g_hindi), "Hindi's \"Level %%u\" is not ASCII");
    CHECK(!ByteFormat::needed("Level %u"), "English is ASCII");
    {
        char buf[64];
        CHECK(ours(buf, sizeof(buf), g_hindi, 7u) > 0 && std::strstr(buf, "7"), "the level is there");
        CHECK(ours(buf, sizeof(buf), "\x80%%\xF8\x81 %d%%", -3) == 8 && std::strcmp(buf, "\x80%\xF8\x81 -3%") == 0,
              "percent signs and private bytes: \"%s\"", buf);
        CHECK(ours(buf, sizeof(buf), "\x80 %5.2s|%-4d|%04x|%c", "abc", 9, 255, 'q') > 0 &&
                  std::strcmp(buf, "\x80    ab|9   |00ff|q") == 0,
              "flags, width and precision: \"%s\"", buf);
        CHECK(ours(buf, sizeof(buf), "\x80 %*d|%.*f", 4, 2, 1, 2.25) > 0 && std::strcmp(buf, "\x80    2|2.2") == 0,
              "a width and a precision from the arguments: \"%s\"", buf);
        CHECK(ours(buf, sizeof(buf), "\x80 50%") == 5 && std::strcmp(buf, "\x80 50%") == 0, "a %% at the end");
        CHECK(ours(buf, sizeof(buf), "\x80 %s", static_cast<const char*>(nullptr)) > 0, "a null string");
        CHECK(ours(nullptr, 0, "\x80 %u", 12345u) == 7, "only the length, with no buffer");
    }

    struct Language { Lang::Id id; const char* po; const char* name; };
    const Language LANGUAGES[] = {{Lang::Id::Spanish, "lang/es.po", "Spanish"},
                                  {Lang::Id::French, "lang/fr.po", "French"},
                                  {Lang::Id::Hindi, "lang/hi.po", "Hindi"},
                                  {Lang::Id::Russian, "lang/ru.po", "Russian"},
                                  {Lang::Id::Portuguese, "lang/pt.po", "Portuguese"}};
    int formats = 0, notAscii = 0;
    for (const Language& lang : LANGUAGES) {
        const std::vector<Entry> entries = readPo(lang.po);
        CHECK(!entries.empty(), "%s has entries", lang.po);
        Lang::setCurrent(lang.id);
        for (const Entry& e : entries) {
            const std::string k = kinds(e.english);
            if (k.empty() || k == "?") continue;
            const char* got = e.context.empty() ? Lang::tr(e.english.c_str())
                                                : Lang::trc(e.context.c_str(), e.english.c_str());
            if (got == e.english.c_str()) continue;   // not translated in this build
            if (kinds(got) != k) continue;            // check_lang.py's business, not this test's
            ++formats;
            if (!ByteFormat::needed(got)) continue;   // the library reads it as it always did
            ++notAscii;
            call(lang.name, got, k, 0);
        }
    }
    CHECK(notAscii > 200, "only %d of %d translated formats are not ASCII", notAscii, formats);
    Lang::setCurrent(Lang::Id::English);

    std::printf("byte_format_test: %d formats (%d not ASCII), %d checks, %d failed\n", formats, notAscii, checks,
                failures);
    return failures ? 1 : 0;
}
