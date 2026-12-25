# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for patch.py: python tools/game_maker/test_patch.py"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import patch  # noqa: E402

SRC = "void A::begin() {\n    score_ = 0;\n}\n\nvoid A::update() {\n    score_ += 2;\n}\n"
FILES = {"A.cpp": SRC, "A.h": "#pragma once\nclass A { int score_; };\n"}


def test_exact():
    ans = "// FILE: A.cpp\n<<<<<<< SEARCH\n    score_ += 2;\n=======\n    score_ += 1;\n>>>>>>> REPLACE\n"
    out, failed = patch.apply(FILES, patch.parse(ans))
    assert not failed and "score_ += 1;" in out["A.cpp"] and "+= 2" not in out["A.cpp"]
    assert out["A.h"] == FILES["A.h"]


def test_reindented_and_no_file():
    ans = "<<<<<<< SEARCH\nvoid A::update() {\nscore_ += 2;\n}\n=======\nvoid A::update() {}\n>>>>>>> REPLACE"
    out, failed = patch.apply(FILES, patch.parse(ans))
    assert not failed, failed
    assert "void A::update() {}\n" in out["A.cpp"]


def test_numbered_search():
    ans = "// FILE: A.cpp\n<<<<<<< SEARCH\n   2|     score_ = 0;\n=======\n    score_ = 5;\n>>>>>>> REPLACE"
    out, failed = patch.apply(FILES, patch.parse(ans))
    assert not failed and "score_ = 5;" in out["A.cpp"]


def test_not_found_and_ambiguous():
    ans = ("// FILE: A.cpp\n<<<<<<< SEARCH\n    lives_--;\n=======\n    lives_ -= 1;\n>>>>>>> REPLACE\n"
           "// FILE: A.cpp\n<<<<<<< SEARCH\n}\n=======\n};\n>>>>>>> REPLACE\n")
    out, failed = patch.apply(FILES, patch.parse(ans))
    assert len(failed) == 2 and out == FILES


def test_named_lines_and_excerpt():
    probs = ["C:/x/src/games/A.cpp:6:12: error: no member", "A.h(2): note"]
    assert patch.named_lines(probs, "A.cpp") == [6]
    assert patch.named_lines(probs, "A.h") == [2]
    text = "\n".join("line %d" % n for n in range(1, 101))
    ex = patch.excerpt(text, [50], context=2)
    assert ex.splitlines() == ["  48| line 48", "  49| line 49", "  50| line 50",
                               "  51| line 51", "  52| line 52"]
    ex = patch.excerpt(text, [10, 90], context=1)
    assert "   ..." in ex and "  90| line 90" in ex


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
