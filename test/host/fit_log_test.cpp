// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the fit log says of words something is drawn over (host/src/HostFit.h),
 * because tools/quiz_fit_test.py passes or fails by it (issue 436):
 *
 *   - words still covered when the frame is over are said, with how much;
 *   - words cleared and written again in the same frame, replaced by others in
 *     their place or painted out whole are not;
 *   - the same words covered by more are said again, by less are not;
 *   - an app opened starts afresh: a cover in one game does not hide one in
 *     the next.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I include -I host -I host/src -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/fit_log_test.cpp host/src/HostFit.cpp src/ui/LangText.cpp host/src/HostLangGlyphs.cpp -o /tmp/fit_log_test && /tmp/fit_log_test
 */

#include <cstdio>
#include <cstdlib>
#include <string>

#include "HostFit.h"

namespace {

int checks = 0, failures = 0;
std::FILE* said = nullptr;

/* A line of words 100 by 20 at (10, y), and a box over its last `rows`. */
void words(const char* text, int32_t y) { HostFit::drawnNow(text, 2, 10, y, 100, 20, 0, 0, 320, 240); }
void overFoot(int32_t y, int32_t rows) { HostFit::filledNow(0, y + 20 - rows, 200, 30); }
void newScreen() {
    HostFit::filledNow(0, 0, 320, 240);
    HostFit::frameOver();
    HostFit::opened();
}

/* What was logged since the last call. HostFit prints on stdout, which is a
 * file while this runs; what this test says itself goes to stderr. */
std::string log() {
    static long read = 0;
    std::fflush(stdout);
    std::string out;
    std::fseek(said, read, SEEK_SET);
    for (int c; (c = std::fgetc(said)) != EOF;) out += static_cast<char>(c);
    read = std::ftell(said);
    return out;
}

void check(const char* what, const std::string& wanted) {
    HostFit::frameOver();
    const std::string got = log();
    ++checks;
    const bool ok = wanted.empty() ? got.empty() : got.find(wanted) != std::string::npos;
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL: %s\n  wanted [%s]\n  logged [%s]\n", what, wanted.c_str(), got.c_str());
}

}   // namespace

int main() {
    const char* path = "fit_log_test.out";
    if (std::freopen(path, "w", stdout) == nullptr || (said = std::fopen(path, "r")) == nullptr) return 1;

    words("Tap the answer", 100);
    overFoot(100, 2);
    check("covered words are said", "under font=0 by=2 \"Tap the answer\"");
    words("Tap the answer", 100);
    overFoot(100, 2);
    check("the same again is not", "");
    words("Tap the answer", 100);
    overFoot(100, 8);
    check("covered by more is said again", "by=8 \"Tap the answer\"");
    words("Tap the answer", 100);
    overFoot(100, 5);
    check("covered by less is not", "");
    HostFit::filledNow(0, 0, 320, 240);
    HostFit::frameOver();
    HostFit::opened();
    words("Tap the answer", 100);
    overFoot(100, 2);
    check("another game says its own", "by=2 \"Tap the answer\"");

    newScreen();
    words("Top level", 40);
    overFoot(40, 8);
    words("Top level", 40);
    check("cleared and written again", "");
    words("Top level", 40);
    overFoot(40, 8);
    words("Top level", 40);
    overFoot(40, 8);
    check("written again and covered again", "by=8 \"Top level\"");

    newScreen();
    words("3 of 10", 40);
    overFoot(40, 8);
    words("4 of 10", 40);
    check("others written in their place", "");
    words("4 of 10", 40);
    overFoot(40, 8);
    words("Other words", 90);
    check("others written elsewhere", "by=8 \"4 of 10\"");
    words("4 of 10", 40);
    overFoot(40, 8);
    HostFit::filledNow(0, 30, 320, 60);
    check("painted out whole", "");

    std::fclose(said);
    std::fflush(stdout);
    std::remove(path);
    std::fprintf(stderr, "%s: %d checks, %d failed\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
