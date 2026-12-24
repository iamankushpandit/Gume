// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Every theme's palette, read out of src/ui/Ui.cpp itself the way
 * tools/check_contrast.py reads it, for the host tests that hold a colour rule
 * to every theme: a theme added there is measured from the commit that adds
 * it. Run the tests from the repository root. */

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

struct Palette {
    std::string name;
    uint16_t bg, bar, barText, surface, panel, text, muted, outline;
    uint16_t success, error, warning, accent;
    uint16_t tile[3];
};

inline std::string readFile(const char* path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::printf("cannot open %s (run from the repository root)\n", path);
        std::exit(1);
    }
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

inline std::string stripComments(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s.compare(i, 2, "/*") == 0) {
            const size_t e = s.find("*/", i + 2);
            i = e == std::string::npos ? s.size() : e + 1;
        } else if (s.compare(i, 2, "//") == 0) {
            const size_t e = s.find('\n', i);
            i = e == std::string::npos ? s.size() : e - 1;
        } else {
            out += s[i];
        }
    }
    return out;
}

/* PALETTES in Ui.cpp: one brace row per theme, its name in the comment that
 * opens the row (as check_contrast.py reads it). */
inline std::vector<Palette> readPalettes() {
    const std::string src = readFile("src/ui/Ui.cpp");
    std::map<std::string, uint16_t> consts;
    const std::regex constRe(R"(constexpr uint16_t (\w+)\s*=\s*(0x[0-9A-Fa-f]+))");
    for (std::sregex_iterator it(src.begin(), src.end(), constRe), end; it != end; ++it) {
        consts[(*it)[1]] = static_cast<uint16_t>(std::stoul((*it)[2], nullptr, 16));
    }
    std::smatch m;
    const std::regex tilesRe(R"(#define TILES_RGB \{([^}]*)\})");
    if (!std::regex_search(src, m, tilesRe)) {
        std::printf("no TILES_RGB in Ui.cpp\n");
        std::exit(1);
    }
    const std::string sharedTiles = m[1];

    const size_t open = src.find("constexpr Palette PALETTES[");
    const size_t start = src.find("= {", open);
    const size_t stop = src.find("\n};", start);
    if (open == std::string::npos || start == std::string::npos || stop == std::string::npos) {
        std::printf("no PALETTES table in Ui.cpp\n");
        std::exit(1);
    }
    const std::string raw = src.substr(start + 3, stop - start - 3);

    std::vector<std::string> names;
    const std::regex nameRe(R"((?://\s*|/\*\s*)([A-Z][A-Za-z ]*?)\s*--)");
    for (std::sregex_iterator it(raw.begin(), raw.end(), nameRe), end; it != end; ++it) {
        names.push_back((*it)[1]);
    }

    const std::string body = stripComments(raw);
    std::vector<std::string> rows;
    int depth = 0;
    std::string cur;
    for (char ch : body) {
        if (ch == '{') {
            if (++depth == 1) {
                cur.clear();
                continue;
            }
        }
        if (ch == '}') {
            if (--depth == 0) {
                rows.push_back(cur);
                continue;
            }
        }
        if (depth >= 1) cur += ch;
    }

    auto value = [&](std::string tok) -> uint16_t {
        tok.erase(0, tok.find_first_not_of(" \t\r\n"));
        tok.erase(tok.find_last_not_of(" \t\r\n") + 1);
        if (tok.rfind("0x", 0) == 0) return static_cast<uint16_t>(std::stoul(tok, nullptr, 16));
        const auto c = consts.find(tok);
        if (c != consts.end()) return c->second;
        std::printf("cannot read palette entry '%s'\n", tok.c_str());
        std::exit(1);
    };

    std::vector<Palette> out;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::string row = rows[i];
        /* The tiles: a brace list, or TILES_RGB. */
        std::string tiles;
        const size_t b0 = row.find('{');
        if (b0 != std::string::npos) {
            const size_t b1 = row.find('}', b0);
            tiles = row.substr(b0 + 1, b1 - b0 - 1);
            row = row.substr(0, b0) + "TILES" + row.substr(b1 + 1);
        } else {
            const size_t t = row.find("TILES_RGB");
            tiles = sharedTiles;
            row = row.substr(0, t) + "TILES" + row.substr(t + 9);
        }
        std::vector<std::string> tok;
        std::stringstream ss(row);
        std::string part;
        while (std::getline(ss, part, ',')) tok.push_back(part);
        if (tok.size() < 13) {
            std::printf("theme %zu: %zu fields, expected 14\n", i, tok.size());
            std::exit(1);
        }
        Palette p;
        p.name = i < names.size() ? names[i] : "theme " + std::to_string(i);
        uint16_t* roles[] = {&p.bg,      &p.bar,    &p.barText, &p.surface, &p.panel,   &p.text,
                             &p.muted,   &p.outline, &p.success, &p.error,  &p.warning, &p.accent};
        for (int r = 0; r < 12; ++r) *roles[r] = value(tok[r]);
        std::stringstream ts(tiles);
        for (int k = 0; k < 3; ++k) {
            std::getline(ts, part, ',');
            p.tile[k] = value(part);
        }
        out.push_back(p);
    }
    return out;
}
