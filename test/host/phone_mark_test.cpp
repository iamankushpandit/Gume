// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The wordmark on the phones' page (host/src/PhoneMark.h), cut from the badge
 * as the program embeds it: the picture has to come out in the letters'
 * proportions, and it came out in the badge's, a portrait, with half a brain
 * over a small word. Run from the repository's root, as the runner does:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/phone_mark_test.cpp -o phone_mark_test && ./phone_mark_test
 */

#include "PhoneMark.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

namespace {

int count(const std::string& in, const std::string& what) {
    int n = 0;
    for (size_t at = in.find(what); at != std::string::npos; at = in.find(what, at + 1)) ++n;
    return n;
}

/* The <svg ...> tag alone. */
std::string tagOf(const std::string& svg) {
    const size_t at = svg.find("<svg");
    CHECK(at != std::string::npos);
    const size_t end = svg.find('>', at);
    CHECK(end != std::string::npos);
    return svg.substr(at, end + 1 - at);
}

}   // namespace

int main() {
    std::ifstream file("tools/braino-badge.svg", std::ios::binary);
    CHECK(file.good());
    const std::string badge((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    /* The badge is still what the cut was written for: a portrait, with a
     * licence in front of it that has a '>' of its own. */
    const std::string before = tagOf(badge);
    CHECK(count(before, " width=\"") == 1 && count(before, " height=\"") == 1 && count(before, " viewBox=\"") == 1);
    CHECK(badge.find('>') < badge.find("<svg"));

    const std::string mark = PhoneMark::wordmark(badge);
    const std::string tag = tagOf(mark);
    std::printf("the badge's tag: %s\nthe mark's tag:  %s\n", before.c_str(), tag.c_str());
    CHECK(count(tag, "viewBox=\"") == 1);
    CHECK(count(tag, std::string(" viewBox=\"") + PhoneMark::VIEW + "\"") == 1);
    CHECK(count(tag, "width=") == 0 && count(tag, "height=") == 0);
    CHECK(count(tag, "xmlns=\"http://www.w3.org/2000/svg\"") == 1);

    /* Nothing but the tag is touched: the licence in front of it goes to the
     * phone too, and the artwork behind it is the badge's. */
    CHECK(mark.substr(0, mark.find("<svg")) == badge.substr(0, badge.find("<svg")));
    CHECK(mark.find("GPL-3.0-or-later") < mark.find("<svg"));
    CHECK(mark.substr(mark.find("<svg") + tag.size()) == badge.substr(badge.find("<svg") + before.size()));

    /* The letters' shape: far wider than tall, where the badge is taller. */
    int x = 0, y = 0, w = 0, h = 0;
    CHECK(std::sscanf(PhoneMark::VIEW, "%d %d %d %d", &x, &y, &w, &h) == 4);
    CHECK(w >= 3 * h);

    /* Attributes in any order, on lines of their own, and names that only end
     * in one of the three. */
    CHECK(PhoneMark::wordmark("<svg height=\"9\"\nwidth=\"4\" stroke-width=\"2\"><g width=\"7\"/></svg>") ==
          std::string("<svg viewBox=\"") + PhoneMark::VIEW + "\" \n stroke-width=\"2\"><g width=\"7\"/></svg>");
    CHECK(PhoneMark::wordmark("<svg><g width=\"7\"/></svg>") ==
          std::string("<svg viewBox=\"") + PhoneMark::VIEW + "\"><g width=\"7\"/></svg>");
    CHECK(PhoneMark::wordmark("no picture") == "no picture");

    std::printf("phone_mark_test: all checks passed\n");
    return 0;
}
